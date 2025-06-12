/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "DashProtocol.h"

#include "ABR.h"
#include "ChunkFlushTrigger.h"
#include "AsyncToSyncChunkAdaptor.h"
#include "DashFileParser.h"
#include "DeliveryPosition.h"
#include "ChunkSendInfoHelper.h"
#include "StreamDataStreamDetailConversion.h"
#include "LabelStreams.h"
#include "IsoBmffFragment.h"
#include "IsoBmffSegmentParser.h"
#include "Base64String.h"
#include "Casts.h"
#include "UriCombine.h"
#include "DashRoutingInfo.h"

using namespace abr::dash;

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

namespace abr {
    static DurationMs quirkSnapThreshold(DurationMs timeUntilSegment1, DurationMs timeUntilSegment2, const ABR_SESSION_CONFIG &sessionConfig);

    DashProtocol::DashProtocol(ABR_SESSION session,
        const ABR_SESSION_CONFIG& sessionConfig,
        BaseDeliveryQueue &deliveryQueue,
        ChunkSegmenterProvider &segmenterProvider,
        BaseBandwidthPolicy &bandwidthPolicy,
        const porting::string& requestUrl,
        const porting::string& actualUrl,
        const porting::vector<char>& document,
        IFragmentRequester& fragmentRequester,
        AsyncBridgeCallbacks& callbacks,
        IDocumentRequester& documentRequester,
        IDelayedEventQueue& eventQueue,
        const porting::string& responseTime)

        : ProtocolCommon(session, sessionConfig, deliveryQueue, segmenterProvider, bandwidthPolicy, requestUrl, actualUrl, callbacks)
        , m_fragmentRequester(fragmentRequester)
        , m_documentRequester(documentRequester)
        , m_eventQueue(eventQueue)
        , m_currentDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING)
        , m_applicableLabelForRefreshSubchannelToConsider("")
        , m_currentApplicablePeriod("")
        , m_SegmentIdForWhichRefreshStreamIsBeingTriggered(0)
        , m_prnState(session)
    {
        LOG_MESSAGE("Constructing DashProtocol with source url " + requestUrl + " and last download location " + actualUrl);

        /// @TODO_TechDebt: m_sourceUrl or m_baseUrl here? change in behaviour for UrlBuilder?
        m_fileParser.reset(new dash::DashFileParser(m_baseUrl.removeFilename(), m_baseUrl.getFileName(), MANIFEST_DASH, 0, 0, sessionConfig._sessionType));
        m_fileParser->parseDocument(document, m_baseUrl, responseTime);
        m_fileParser->setConfiguredSuggestedPresentationDelay(m_sessionConfig._suggestedPresentationDelayInMs);
        m_fileParser->setConfiguredMaximumPresentationDelay(m_sessionConfig._maximumPresentationDelayInMs);
#ifdef BROKEN_VHM_DYNAMIC_MANIFESTS
        m_fileParser->setConfiguredMinimumUpdateDuration(m_sessionConfig._manifestUpdateIntervalFallback);
#endif
        m_ootMpdReloadDelay = ExponentialSequence<int>(1, 1.25, 1000);
        if (m_fileParser->isValid()) {
            m_currentVideoRange = m_fileParser->getSegmentRange("Bitrate/1");
        }
        // Update bandwidth policy and slot
        m_bandwidthPolicy.setIsLive(isDynamicallyUpdating());
        m_slot.setLive(isDynamicallyUpdating());

        createDecryptBuffers();
        m_fileParser->setIfTuningToLatestSegmentAllowedForDashLive(sessionConfig._allowStartDownloadFromLatestSegmentInManifest);
        handleUriFragment(requestUrl);
    }

    DashProtocol::~DashProtocol() {
        LOG_MILESTONE("Destroying DashProtocol");
    }

    void DashProtocol::deliveryModeChanged(const AbsoluteTimeValue currentTime, ABR_DELIVERY_MODE newDeliveryMode) {

        ABR_DELIVERY_MODE oldDeliveryMode = m_currentDeliveryMode;

        if (newDeliveryMode == ABR_DELIVERY_MODE_PAUSED) {
            LOG_LOW("Dash pausing delivery");
            if (oldDeliveryMode != ABR_DELIVERY_MODE_PAUSED &&
                isTrickModeActive()) {
                LOG_LOW("DASH Resetting trick mode state");
                // Queue event to seek to reset trick mode state.
                porting::shared_ptr<ExSeekRequest> resetTrickMode(new ExSeekRequest(0, ABR_POSITION_RELATIVE));
                m_eventQueue.queueEvent(resetTrickMode);
            }
        }

        if (ABR_DELIVERY_MODE_PAUSED == oldDeliveryMode && ABR_DELIVERY_MODE_DELIVERING == newDeliveryMode) {
            LOG_LOW("Dash unpausing Delivery");
            setRetuneType(RETUNE_TO_START_OF_REVIEW_BUFFER);
        }

        m_currentDeliveryMode = newDeliveryMode;
        m_playlistReloadedWhileInResyncMode = false;
        LOG_MILESTONE("DashProtocol::deliveryModeChanged");
        m_firstVideoSegmentDeliveredAfterResync = -1;

        // reset notifications
        m_reviewBufferStarvationNotificationState.initialise();
    }

    void DashProtocolPRNState::init(porting::abr_rand_int seed) {
        m_state = (seed != 0) ? seed : 1;
        porting::abr_rand_r(&m_state);
        LOG_LOW("PRNState: m_state = " + porting::lexical_cast<porting::string>(m_state));

        // Pick one from 32 gradations.
        m_mpdRefreshSlackTargetMs = SLACK_TARGET_MIN + static_cast<int>((SLACK_TARGET_RANGE * (m_state & 0x1F))/0x1F);
        LOG_LOW("PRNState: m_mpdRefreshSlackTargetMs = " + porting::lexical_cast<porting::string>(m_mpdRefreshSlackTargetMs));
    }

    bool DashProtocol::triggerLicenseAcquisition() {
        bool waitForLicense = false;
#ifdef ABR_INTERNAL_DRM_HANDLING
        // Can't do License Acquisition with internal DRM handling
#else
        const porting::vector<porting::vector<unsigned char> >& keyIds = m_fileParser->getContentProtectionKeyIds();
        const porting::vector<porting::vector<char> >& psshBoxes = m_fileParser->getContentProtectionPsshBoxes();
        porting::vector<porting::string> drmSystemIds = m_fileParser->getContentProtectionDrmSystemIds();
        const int preprocessCount = ((!keyIds.empty() || !psshBoxes.empty() || !drmSystemIds.empty()) ? 1 : 0);

        if (preprocessCount > 0) {
            ABR_PREPROCESS_INFO callbackData;
            memset(&callbackData, 0, 1 * sizeof(ABR_PREPROCESS_INFO));
            // Need arrays of data for C API
            porting::vector<char*> drmMetadataEntries;
            porting::vector<int> drmMetadataLengths;
            porting::vector<int> drmMetadataTypes;
            // Translate vectors into C API
            callbackData.streamId = m_streamState[ABR_STREAM_VIDEO].getStreamId();
            callbackData.drmMetadataEntriesCount = static_cast<int>(keyIds.size() + psshBoxes.size() + drmSystemIds.size());
            drmMetadataEntries.resize(callbackData.drmMetadataEntriesCount);
            drmMetadataLengths.resize(callbackData.drmMetadataEntriesCount);
            drmMetadataTypes.resize(callbackData.drmMetadataEntriesCount);
            callbackData.drmMetadataEntries = &drmMetadataEntries[0];
            callbackData.drmMetadataLengths = &drmMetadataLengths[0];
            callbackData.drmMetadataTypes = &drmMetadataTypes[0];

            int entry = 0;
            for (unsigned int i = 0; i < keyIds.size(); ++i, ++entry) {
                callbackData.drmMetadataEntries[entry] = reinterpret_cast<char*>(const_cast<unsigned char*>(&keyIds[i][0]));
                callbackData.drmMetadataLengths[entry] = static_cast<int>(keyIds[i].size());
                callbackData.drmMetadataTypes[entry] = ABR_DRM_METADATA_CENC_KEYID;
            }
            for (unsigned int i = 0; i < psshBoxes.size(); ++i, ++entry) {
                callbackData.drmMetadataEntries[entry] = const_cast<char*>(&psshBoxes[i][0]);
                callbackData.drmMetadataLengths[entry] = static_cast<int>(psshBoxes[i].size());
                callbackData.drmMetadataTypes[entry] = ABR_DRM_METADATA_CENC_PSSH_BOX;
            }
            for (unsigned int i = 0; i < drmSystemIds.size(); ++i, ++entry) {
                callbackData.drmMetadataEntries[entry] = const_cast<char*>(drmSystemIds[i].c_str());
                callbackData.drmMetadataLengths[entry] = static_cast<int>(drmSystemIds[i].length());
                callbackData.drmMetadataTypes[entry] = ABR_DRM_METADATA_CENC_SYSTEM_ID;
            }

            // start license acquisition
            switch (m_callbacks.licenseAcquisition(&callbackData, preprocessCount)) {
            case ABR_LICENSE_ACQUISITION_WAIT:
                waitForLicense = true;
                break;
            case ABR_LICENSE_ACQUISITION_NOT_NEEDED:
            default:
                waitForLicense = false;
                break;
            }
        }
#endif
        return waitForLicense;
    }

    TuneResult DashProtocol::completeTune(const AbsoluteTimeValue currentTime, bool queryOnly) {
        LOG_MILESTONE("Completing TUNE: source url " + static_cast<const porting::string&>(m_sourceUrl) + " and base download location " + static_cast<const porting::string&>(m_baseUrl));
        TuneResult result = TuneFailed;
        m_manifestDownloadStartTime = currentTime;
        m_manifestLastReloadTime = m_manifestDownloadStartTime;

        if (isDynamicallyUpdating() || queryOnly) {
            // Send RefreshSubchannels callback
            if (refreshSubchannels()) {
                // Send refreshStreams callback
                refreshStreams();
                result = TuneComplete;
            }
        } else {
            // Default selection - no call to host made.
            if (setupSubchannels(SKIP_REFRESH_CALLBACK)) {
                setupStreams(SKIP_REFRESH_CALLBACK);
            }
            // The following cause position() to make the effective _refreshStreams and
            // _refreshSubchannels callbacks.
            m_refreshStreamsOnSeek = true;
            m_refreshSubchannelsOnSeek = true;
            result = TuneComplete;
        }

        const ABR_ASSET_TYPE currentAssetType = m_fileParser->getAssetType();
        const DurationMs currentAssetDuration = m_fileParser->getTotalDuration(m_currentPlaylists[ABR_STREAM_VIDEO]);
        // For live, we want to pass the review buffer depth, and for VOD, we want to pass back the entire assetDuration
        DurationMs bufferDepth = currentAssetType == ABR_ASSET_TYPE_LIVE ? m_fileParser->getReviewBufferDepthMs() : currentAssetDuration;
        LOG_LOW("Current Asset Duration: " + porting::lexical_cast<porting::string>(bufferDepth) + " Thumbnail Interval: " + porting::lexical_cast<porting::string>(m_sessionConfig._thumbnailPreferredIntervalMs));
        const bool isTrickSpeedAvailable = true;

        //Get Ad report Event List from All Periods and publish
        porting::vector<ABR_DATE_RANGE_INFO> dateRangeInfo;
        m_fileParser->getEventStreamList(dateRangeInfo,
                                         (ABR_ASSET_TYPE_LIVE == m_sessionConfig._assetTypeHint) ? m_fileParser->getAvailabilityStartTime() : 0);
        logDateRangeInfo("DashTUNE",dateRangeInfo);
        if (m_assetDuration == 0) {
            m_assetDuration = currentAssetDuration;
            m_assetType = currentAssetType;
            m_reviewBufferDepth = bufferDepth;
            ABR_ASSET_INFO assetInfo;
            porting::vector<ABR_SEGMENT_INIT_INFO> rangeInitInfo;
            porting::vector<porting::string> uriList;

            // Get iFrame info for VOD and Growing VOD.
            if ((m_sessionConfig._thumbnailPreferredIntervalMs) && (m_sessionConfig._assetTypeHint != ABR_ASSET_TYPE_LIVE)) {
                // Query Segment range info
                m_fileParser->getIframeSegmentRange(m_currentPlaylists[ABR_STREAM_VIDEO], m_sessionConfig._thumbnailPreferredIntervalMs, currentAssetDuration, rangeInitInfo, uriList, m_iframeSegmentList);
                assetInfo._assetType = m_assetType;
                assetInfo._assetDurationMs = static_cast<unsigned int>(bufferDepth);
                assetInfo._trickModeAvailable = static_cast<unsigned int>(isTrickSpeedAvailable ? 1 : 0);
                assetInfo._dateRangeInfo = (!dateRangeInfo.empty() ? &dateRangeInfo[0] : NULL);
                assetInfo._dateRangeCount = dateRangeInfo.size();
                assetInfo._iframeSegmentList = (!m_iframeSegmentList.empty() ? &m_iframeSegmentList[0] : NULL);
                assetInfo._iframeSegmentCount = m_iframeSegmentList.size();
                assetInfo._iframeSegmentInitList = (!rangeInitInfo.empty() ? &rangeInitInfo[0] : NULL);
                assetInfo._iframeSegmentInitCount = rangeInitInfo.size();
            } else {
                assetInfo._assetType = m_assetType;
                assetInfo._assetDurationMs = static_cast<unsigned int>(bufferDepth);
                assetInfo._trickModeAvailable = static_cast<unsigned int>(isTrickSpeedAvailable ? 1 : 0);
                assetInfo._dateRangeInfo = (!dateRangeInfo.empty() ? &dateRangeInfo[0] : NULL);
                assetInfo._dateRangeCount = dateRangeInfo.size();
                assetInfo._iframeSegmentList = NULL;
                assetInfo._iframeSegmentCount = 0;
                assetInfo._iframeSegmentInitList = NULL;
                assetInfo._iframeSegmentInitCount = 0;
            }

            // first time we got a video playlist after tuning
            m_callbacks.handleStartOfAssetDownload(assetInfo);
        }
        return result;
    }

    void DashProtocol::getIframeDetails(ABR_URI_REQUEST_INFO &uriRequestInfo) {

        porting::vector<porting::string> uriList;
        porting::vector<ABR_URI> uriListRef;
        m_fileParser->getIframeDetails(uriRequestInfo, uriList, uriListRef, m_currentPlaylists[ABR_STREAM_VIDEO], m_iframeSegmentList);

        if(uriListRef.size()) {
            ABR_URI_LIST uriList_out = {&uriListRef[0], uriListRef.size()};
            m_callbacks.handleSegmentUriDetails(&uriList_out);
        }
    }

    TuneResult DashProtocol::beginTune(const AbsoluteTimeValue currentTime) {
        LOG_MILESTONE("Starting TUNE: source url " + static_cast<const porting::string&>(m_sourceUrl) + " and base download location " + static_cast<const porting::string&>(m_baseUrl));
        m_state.tune();
        m_state.cancelComplete();

        m_lastDelivererPosition = DeliveryPosition();

        m_timeAtStartOfSlot = currentTime;
        // reset delivery position
        m_progressSinceDeliveryStartMs = 0;

        TuneResult result = TuneFailed;
        bool success = m_fileParser->isValid();
        if (success) {
            if(isDynamicallyUpdating() && m_fileParser->getMinimumUpdatePeriod("", (ABR_ASSET_TYPE_LIVE != m_sessionConfig._assetTypeHint)) == 0) {
                LOG_ERROR("Dynamic playlist, but update period is 0 or missing - will not refresh manifest!");
            }
            if (triggerLicenseAcquisition()) {
                result = TuneWaitingForLicenseAcquisition;
            } else {
                result = TuneStage1Complete;
            }
        } else {
            LOG_ERROR("Tune: Not a valid DASH Manifest");
        }
        return result;
    }

    void DashProtocol::position(const AbsoluteTimeValue currentTime,
                                SeekPosition seekPosition,
                                const trick_mode::TrickModeConfiguration& trickMode,
                                UtcTimeBounds& seekBounds,
                                bool skipFlush,
                                bool seekToDate) {
        LOG_MILESTONE("Starting POSITION:");
        LOG_MESSAGE("source url " + static_cast<const porting::string&>(m_sourceUrl) + " and base download location " + static_cast<const porting::string&>(m_baseUrl));
        LOG_MESSAGE("target position=" + (seekPosition.isAbsolutePosition() ? seekPosition.getAbsolutePosition().toString() : porting::lexical_cast<porting::string>(seekPosition.getRelativePosition())) +
                        " positioning mode=" + (seekPosition.isAbsolutePosition() ? "UTC" : porting::lexical_cast<porting::string>(seekPosition.getRelativePositionType())) +
                        " trick mode type=" + porting::lexical_cast<porting::string>(trickMode.m_trickModeType) +
                        " trick mode speed=" + porting::lexical_cast<porting::string>(trickMode.m_trickModeSpeedDirection));

        m_seekToDate = seekToDate;

        m_positionState = (NO_POSITION_YET == m_positionState) ? FIRST_POSITION : SUBSEQUENT_POSITION;

        m_reloadingInTrickmode = false;
        m_seekBounds = seekBounds;
        m_state.cancelComplete();

        if (m_reloadInProgress) {
            // getting here indicates a test failed to cancel before calling position()
            // should not be possible for API users to get here!
            LOG_ERROR("Unexpected position() call while MPD reload in progress");
        }
        // ensure any pending state is cancelled - should already have been cleared by cancellation!
        m_pendingNetworkOffPeriod.cancel();
        m_pendingReloadTask.cancel();
        m_reloadInProgress = false;
        m_reloadDownloadActive = false;
        m_bandwidthPolicy.resetEarlyTimeout();

        // Get the current deliverer position, so we can perform relative seeks compared to the most recently delivered segment
        const DeliveryPosition delivererPosition = getDelivererPosition(true);
        m_lastDelivererPosition = delivererPosition;
        DurationMs timeFromStartOfBuffer = 0;
        porting::string label;
        if (!delivererPosition.sequenceId.isDefault()) {
            label = delivererPosition.label;
            if(label.empty()) {
                (void) makeBitrateDecision();
                m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
                label = m_currentPlaylists[ABR_STREAM_VIDEO];
            }
            if(!label.empty()) {
                // we should have accurate information for any segment we have delivered, unless we are close to the review buffer edge?
                (void) m_fileParser->getTimeUntilSegment(label, delivererPosition.sequenceId, timeFromStartOfBuffer);
            }
        }

        if(!skipFlush) {
            // stop playout of old content
            SyncContext context = m_callbacks.newContext();
            m_epochPositionTimeBase.reset();
            flush(context, trickMode);
            // need to wait for flush to complete before accessing the buffer level
            context.waitForCompletion();
        }

        if( m_flushOnlySubtitle == true ){
            m_flushOnlySubtitle = false;
        }

        // check bitrate on seek
        if (!m_state.isTuning()) {
            // start in tune state, so makeBitrateDecision sees this as a channel change
            m_state.tune();
            (void) makeBitrateDecision();
            m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
        }

        m_state.position();
        m_currentTrickModeState = trickMode;
        // set the default value to ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS,post seek it pulls out regular video stream label
        m_fileParser->setDashTrickModeType(ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS);
        if (isTrickModeActive()) {
            m_bandwidthPolicy.setExpectedRequests(3, ABR_TRICK_MODE_TYPE_IFRAME);   // first 500 bytes, remainder of metadata, 1st iframe
        } else {
            m_bandwidthPolicy.setExpectedRequests(1, ABR_TRICK_MODE_TYPE_NONE);   // normal playback, all will be retrieved in one download.
        }

        m_iframeHolder.clear();

        for(porting::list<ABR_STREAM_TYPE>::const_iterator streamType = StreamTypeList.begin(); streamType != StreamTypeList.end(); ++streamType) {
            m_streamState[*streamType].getDownloadableSegment().reset();
            m_streamState[*streamType].getDownloadableSegmentDecrypt().reset();
            m_streamState[*streamType].setCancellingToChangeTarget(false);
        }
        m_streamState[ABR_STREAM_VIDEO].setFirstIframe(true);
        m_mustRaiseEnd = false;
        m_seekPosition = seekPosition;

        if (!isDynamicallyUpdating()) {
            if(m_positionCalc->hasAttainedPosition()){
                m_seekPositionFromStartOfPlaylist = m_positionCalc->calculateCurrentPosition(delivererPosition.timeSinceFlush, timeFromStartOfBuffer, ABR_POSITION_REVIEW_BUFFER_START);
            }
        }
        else {
            m_seekPositionFromStartOfPlaylist = timeFromStartOfBuffer;
        }
        // when we switch from i-frame adaptation stream to normal video stream,seq-id of delivererPosition belongs to i-frame segment sequence id
        // this creates issue during position calculation,to resolve position issue storing "timeFromStartOfBuffer" value
        // "timeFromStartOfBuffer" contains time untill last delivered segment,with this we can re caluclate the sequence id in "getCurrentPosition
        m_timeFromStartOfBuffer = timeFromStartOfBuffer;
        /**
            * In most DASH content, at this point we know everything about the asset - segment count, durations, etc
            * In the case of single segment VOD (SegmentBase) then we don't know details until we get the index segment
            * To ensure positioning has all of the necessary information, the logic is split into 2 phases, with the
            * index downloads taking place in-between
            */
        if (hasNecessaryIndexSegments()) {
            positionPhase2(currentTime);
        } else {
            // start index segment downloads
            startNecessaryIndexSegmentDownloads(PositionPhase2);
        }
    }

    UtcTimeInstant DashProtocol::getManifestStart() {
        UtcTimeInstant manifestStart;   // UTC time of manifest start: for VOD this is availabilityStartTime, for live it is publishTime - reviewBufferDepth
        if(m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
            porting::uint64_t manifestTime = m_fileParser->getPublishTime();
            porting::uint64_t manifestBufferTime = m_fileParser->getReviewBufferDepthMs();
            if(manifestTime != 0 && manifestBufferTime != 0) {
                manifestStart = UtcTimeInstant(manifestTime - manifestBufferTime);
            } else {
                LOG_WARNING("Live manifest does not have publishTime and reviewBufferDepth - cannot identify time for UTC seek");
            }
        } else {
            porting::uint64_t availabilityStart = m_fileParser->getAvailabilityStartTime();
            if(availabilityStart != 0) {
                manifestStart = UtcTimeInstant(availabilityStart);
            } else {
                LOG_WARNING("VOD manifest does not have availabilityStart - cannot identify time for UTC seek");
            }
        }
        return manifestStart;
    }

    /** @brief Wrapper for the finding of snapping threshold. */
    static DurationMs quirkSnapThreshold(DurationMs timeUntilSegment1, DurationMs timeUntilSegment2, const ABR_SESSION_CONFIG &sessionConfig) {
        DurationMs snapThreshold = 0;
        unsigned long pct = sessionConfig._quirks._quirkDashInitialAudioSelectionSnapThresholdPct;
        if (sessionConfig._quirks._quirkDashInitialAudioSelectionSnapThresholdMs > 0) {
            snapThreshold = static_cast<DurationMs>(sessionConfig._quirks._quirkDashInitialAudioSelectionSnapThresholdMs);
        } else if ((pct > 0) && (pct < 100) && (timeUntilSegment2 > timeUntilSegment1)) {
            snapThreshold = ((static_cast<DurationMs>(pct) * (timeUntilSegment2 - timeUntilSegment1)) / 100);
        }
        LOG_LOW("quirkSnapThreshold = " + porting::lexical_cast<porting::string>(snapThreshold) +
                ", pct = " + porting::lexical_cast<porting::string>(pct) +
                ", timeUntilSegment1 = " + porting::lexical_cast<porting::string>(timeUntilSegment1) +
                ", timeUntilSegment2 = " + porting::lexical_cast<porting::string>(timeUntilSegment2));
        return snapThreshold;
    }

    void DashProtocol::positionPhase2(const AbsoluteTimeValue now) {
        bool pendingRefStreams = false, pendingRefSubCh = false;
        bool addAST = (ABR_ASSET_TYPE_LIVE == m_sessionConfig._assetTypeHint);

        // we now have a better idea of the content, update segment duration
        m_bandwidthPolicy.setEstimatedSegmentDuration(m_fileParser->getSegmentLengthMs(m_currentPlaylists[ABR_STREAM_VIDEO]));
        // check if the updates to bandwidthPolicy have changed the target bitrate
        if (makeBitrateDecision()) {
            m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
            if (!hasNecessaryIndexSegments()) {
                LOG_MESSAGE("Delaying POSITION: changing target bitrate after updating segment duration");
                // start index segment downloads
                startNecessaryIndexSegmentDownloads(PositionPhase2);
                // end this positioning call, will return after index segment downloads complete
                return;
            }
        }

        LOG_MESSAGE("Continuing POSITION: " +
                    " target position=" + (m_seekPosition.isAbsolutePosition() ? m_seekPosition.getAbsolutePosition().toString() : porting::lexical_cast<porting::string>(m_seekPosition.getRelativePosition())) +
                    " positioning mode=" + (m_seekPosition.isAbsolutePosition() ? "UTC" : porting::lexical_cast<porting::string>(m_seekPosition.getRelativePositionType())) +
                    " position from start=" + porting::lexical_cast<porting::string>(m_seekPositionFromStartOfPlaylist) +
                    " trick mode type=" + porting::lexical_cast<porting::string>(m_currentTrickModeState.m_trickModeType) +
                    " trick mode speed=" + porting::lexical_cast<porting::string>(m_currentTrickModeState.m_trickModeSpeedDirection));

        const ABR_ASSET_TYPE currentAssetType = m_fileParser->getAssetType();
        UtcTimeInstant manifestStart = getManifestStart();
        const DurationMs currentAssetDuration = m_fileParser->getTotalDuration(m_currentPlaylists[ABR_STREAM_VIDEO]);
        const bool isTrickSpeedAvailable = true;
        // For live, we want to pass the review buffer depth, and for VOD, we want to pass back the entire assetDuration
        DurationMs bufferDepth = currentAssetType == ABR_ASSET_TYPE_LIVE ? m_fileParser->getReviewBufferDepthMs() : currentAssetDuration;
        if (m_assetDuration == 0) {
            m_assetDuration = currentAssetDuration;
            m_assetType = currentAssetType;

            ABR_ASSET_INFO assetInfo = {
                m_assetType,
                static_cast<unsigned int>(bufferDepth),
                static_cast<unsigned int>(isTrickSpeedAvailable ? 1 : 0),
                NULL,
                0,
                NULL,
                0,
                NULL,
                0
            };
            // first time we got a video playlist after tuning
            m_callbacks.handleStartOfAssetDownload(assetInfo);
        } else {
            if (currentAssetType != m_assetType || bufferDepth != m_reviewBufferDepth) {
                // asset type or duration changed after parsing this playlist
                m_assetDuration = currentAssetDuration;
                m_assetType = currentAssetType;

                // Get iframe info for VOD and Growing VOD
                porting::vector<ABR_SEGMENT_INIT_INFO> rangeInitInfo;
                porting::vector<porting::string> uriList;
                if ((m_sessionConfig._thumbnailPreferredIntervalMs) && (ABR_ASSET_TYPE_LIVE != m_sessionConfig._assetTypeHint)) {
                    // Query Segment range info
                    m_fileParser->getIframeSegmentRange(m_currentPlaylists[ABR_STREAM_VIDEO],m_sessionConfig._thumbnailPreferredIntervalMs,currentAssetDuration, rangeInitInfo, uriList, m_iframeSegmentList);

                    LOG_MILESTONE("assetType: " + to_string(m_assetType) + "no. of iframes: " + porting::lexical_cast<porting::string>(m_iframeSegmentList.size()));
                }

                //Get Ad report Event List from All Periods and publish
                porting::vector<ABR_DATE_RANGE_INFO> dateRangeInfo;
                m_fileParser->getEventStreamList(dateRangeInfo, addAST ? m_fileParser->getAvailabilityStartTime() : 0);
                logDateRangeInfo("DashPOS2", dateRangeInfo);
                ABR_ASSET_INFO assetInfo = {
                    m_assetType,
                    static_cast<unsigned int>(bufferDepth),
                    static_cast<unsigned int>(isTrickSpeedAvailable ? 1 : 0),
                    (!dateRangeInfo.empty() ? &dateRangeInfo[0] : NULL),
                    dateRangeInfo.size(),
                    (!m_iframeSegmentList.empty() ? m_iframeSegmentList.data() : NULL),
                    (!m_iframeSegmentList.empty() ? m_iframeSegmentList.size() : 0),
                    (!rangeInitInfo.empty() ? rangeInitInfo.data() : NULL),
                    (!rangeInitInfo.empty() ? rangeInitInfo.size() : 0)
                };
                m_callbacks.handleAssetDetailChange(assetInfo);
            }
        }
        m_reviewBufferDepth = bufferDepth;

        DurationMs lastChunkDuration = 0;
        DurationMs secondFromEndChunkDuration = 0;
        DurationMs thirdFromEndChunkDuration = 0;
        m_fileParser->getLastThreeChunksDurations(m_currentPlaylists[ABR_STREAM_VIDEO], thirdFromEndChunkDuration, secondFromEndChunkDuration, lastChunkDuration);

        if (!isDynamicallyUpdating()) {
            // Calculate the total duration of the VOD asset or the current playlist of LIVE asset
            m_positionCalc->setTotalDuration(currentAssetDuration, lastChunkDuration, manifestStart);
        } else {
            DurationMs livePosition = 0;
            if (currentAssetType == ABR_ASSET_TYPE_LIVE) {
                m_fileParser->getLivePosition(m_currentPlaylists[ABR_STREAM_VIDEO], livePosition, m_bandwidthPolicy);
                // LOG_LOW("(OLD) setLiveTargetBuffer("+porting::lexical_cast<porting::string>(currentAssetDuration)+"-"+porting::lexical_cast<porting::string>(livePosition)+")");
            }
            //If the suggested presentation delay is available, round it down to nearest segment duration and use that to decide which segment
            //to start streaming with. If MPD@suggestedPresentationDelay is not present, fallback to default mechanism of starting 3 segments back
            //from latest segment.
            DurationMs suggestedDelay = m_fileParser->getClippedSuggestedPresentationDelay();
            DurationMs elapsedMsSincePublishTimeInMs = (DurationMs)m_fileParser->getEpochTimeElapsedSinceMpdPublishTime();
            DurationMs averageChunkDuration = (lastChunkDuration + secondFromEndChunkDuration + thirdFromEndChunkDuration)/3;
            if((m_sessionConfig._allowStartDownloadFromLatestSegmentInManifest > 0) && (elapsedMsSincePublishTimeInMs >= (averageChunkDuration/2))) {
                //If we can confirm that epoch time since MPD publish time is greater than 50% of segment duration, then there
                //is very good chance that by the time client has consumed the chunk, we already would have a new MPD with latest
                //segment available. So in this case, start tuning from last segment available in MPD, if the host has indicated
                //that they want this aggressive strategy by setting configuration variable _allowStartDownloadFromLatestSegmentInManifest.
                LOG_MESSAGE("Ensuring that the latest segment in MPD gets downloaded");
                m_positionCalc->setReviewDuration(currentAssetDuration, 0, lastChunkDuration, livePosition, manifestStart);
            } else {
                // defaults to the asset duration in case suggested delay is
                // available but no lastChunkDuration found.
                DurationMs l_gapFromLive = currentAssetDuration;
                if(suggestedDelay <= 0) {
                    // no suggested presentation delay, use 3 segments at end.
                    l_gapFromLive = (thirdFromEndChunkDuration + secondFromEndChunkDuration + lastChunkDuration);
                    LOG_LOW("POS: Using Sum of Last 3 chunks : " + porting::lexical_cast<porting::string>(l_gapFromLive));
                } else if (lastChunkDuration != 0) {
                    // round down suggestDelay to nearest multiple of lastChunkDuration
                    m_fileParser->getOffsetOfSegmentAtTimeShiftEdge(m_currentPlaylists[ABR_STREAM_VIDEO], suggestedDelay, l_gapFromLive, DashFileParser::AggregateOperationsLimit);
                    LOG_LOW("POS: Adjusted suggestedDelay (" + porting::lexical_cast<porting::string>(suggestedDelay) +
                            ") to l_gapFromLive (" + porting::lexical_cast<porting::string>(l_gapFromLive) + ")");
                }
                if (currentAssetType == ABR_ASSET_TYPE_LIVE) {
                    m_bandwidthPolicy.setLiveTargetBuffer(static_cast<DurationMs>(l_gapFromLive));
                }
                m_positionCalc->setReviewDuration(currentAssetDuration, l_gapFromLive, lastChunkDuration, livePosition, manifestStart);
            }
        }
        // Manifest times are now defined, so check against bounds
        issueBoundsNotifications(manifestStart, bufferDepth);

        /* Calculate the new position based on the seek mode; Pass the current position from start of buffer as argument */
        m_positionCalc->requestSeek(m_seekPosition, m_seekPositionFromStartOfPlaylist, m_seekBounds);

        DurationMs videoTimeUntilSegment = 0;
        unsigned long segmentNum[ABR_STREAM_TYPE_MAX] = { 0 };
        DurationMs requestedPosition = m_positionCalc->getRequestedSeekFromPlaylistStart();

        // The time param is relative to playlist (including expired bits of first period) while we expect the index
        // found to be in the span of only active segments.
        DashCommon::ControlFlags lookUpControlFlags = DashCommon::CF_INDICES_REL_PLAYLIST_ACTIVE_ONLY | DashCommon::CF_TIME_REL_PLAYLIST_ACTIVE_ONLY;

        //Content type for video stream is video as per RFC2488
        segmentNum[ABR_STREAM_VIDEO] = m_fileParser->getSegmentIndexForGivenSeekPosition(requestedPosition,
                                                  m_currentPlaylists[ABR_STREAM_VIDEO],
                                                  videoTimeUntilSegment,
                                                  m_trickModeConfig.m_trickModeSpeedDirection,
                                                  0,
                                                  lookUpControlFlags);
        m_positionCalc->attainedSeek(videoTimeUntilSegment, m_seekToDate);
        resetTimeSinceFlushOfCachedPosition();

        const DeliveryPosition delivererPosition = getDelivererPosition(true);
        porting::string label;
        if (!delivererPosition.sequenceId.isDefault()) {
            label = delivererPosition.label;
            if(label.empty()) {
                (void) makeBitrateDecision();
                label = m_subChannel.getLabelledBitrate();
            }
        }

        // Compare two periods:
        // LHS being that of the 0-segment (m_currentApplicablePeriod is unset) or the current applicable period (m_currentApplicablePeriod set).
        // RHS being one segmentNum[ABR_STREAM_VIDEO] maps to (the one that the seek target corresponds to).
        porting::string periodFrom = m_currentApplicablePeriod.empty()
            ? m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[ABR_STREAM_VIDEO], 0)
            : m_currentApplicablePeriod;
        porting::string periodTo = m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[ABR_STREAM_VIDEO], segmentNum[ABR_STREAM_VIDEO]);

        checkTrickModeParameters(segmentNum[ABR_STREAM_VIDEO]);
        if (periodFrom != periodTo) {
            LOG_MESSAGE("Transition from period ("+ periodFrom +") to (" + periodTo + ")");
            pendingRefStreams = true;
            pendingRefSubCh = true;
            m_currentApplicablePeriod = periodTo;
            m_fileParser->updateDefaultVideoAdaptation(&periodTo);
        }
        label = m_applicableLabelForRefreshSubchannelToConsider;

        if (m_refreshSubchannelsOnSeek || pendingRefSubCh) {
            m_applicableLabelForRefreshSubchannelToConsider = label;
            LOG_MESSAGE("Need to refresh subchannels. Refreshing.");
            if (!refreshSubchannels()) {
                LOG_MESSAGE("No subchannels have been selected by host.");
            }
            m_refreshSubchannelsOnSeek = false;
        }

        if (m_refreshStreamsOnSeek || pendingRefStreams) {
            // for segmentbase possible that index file is not downloaded for corresponding bitrate,so in resume scenario
            // to send proper stream details assigning the segment id to ZERO.
            //@todo:to make it work for multiperiod(for segmentbase) ABR client should download all index files before hand/any better design
            m_SegmentIdForWhichRefreshStreamIsBeingTriggered = (m_fileParser->isSegmentbase())?0:static_cast<unsigned long>(segmentNum[ABR_STREAM_VIDEO]);
            LOG_MESSAGE("Need to refresh streams. Refreshing.");
            if (!refreshStreams()) {
                LOG_MESSAGE("Desired streams could not been changed.");
            }
            m_refreshStreamsOnSeek = false;
        }

        // Refresh streams and refresh subchannels can cause another round of index segment fetch needed.
        if (!hasNecessaryIndexSegments()) {
            startNecessaryIndexSegmentDownloads(PositionPhase2);
            return;
        }

        DurationMs audioTimeUntilSegment = 0;
        DurationMs subtitleTimeUntilSegment = 0;
        DurationMs audioSeekOffset = 0;
        DurationMs subtitleSeekOffset = 0;
        bool audioEnabled = false;
        bool subtitleEnabled = false;

        if (!isTrickModeActive()) {
            audioEnabled = !m_currentPlaylists[ABR_STREAM_AUDIO].empty();
            subtitleEnabled = !m_currentPlaylists[ABR_STREAM_SUBTITLE].empty();
        }

        /*
         * 7af79e59a: Change in 2020 driven by discovery that the the time->segment operation
         * returned segment relative to current playlist (and 'active' segments). Detailed
         * comment has been removed.
         *
         * UPDATE (Jan-2022): This needs closer examination in case of multiperiod live. The push from
         * behind is useful only if the single period spans time the first period start to live point (Or if
         * for some reason the tuning is to so far back from the live edge that it ends up on first period
         * of multi-period live MPD). In multiperiod live MPDs, the period start and duration correctly
         * places the tuning point for the different streams since functions like
         * getSegmentIndexForGivenSeekPosition() scan by 'period' duration till seek point is local to a
         * period.
         *
         * As of writing this active segment list is the basis for most operations - but then one is never sure
         * if that would do till the next bug comes up.
         */

        /* publish segment range diagnostic data for VOD/Dynamic MPD when
         * - Audio lang change
         * - VOD manifest download
         * - seek requested etc
         */
        porting::shared_ptr<Chunk> segmentRangeChunk;
        ABR_SEGMENT_RANGE segmentRanges[ABR_STREAM_TYPE_MAX];
        DurationMs downloadElapsedTime = 0;
        memset(segmentRanges, 0, ABR_STREAM_TYPE_MAX * sizeof(ABR_SEGMENT_RANGE));

        for (ActiveMediaPlaylistsLabels::const_iterator item = m_currentPlaylists.begin(); item != m_currentPlaylists.end(); ++item) {
            if (!item->second.empty()) {
                segmentRanges[item->first] = (ABR_SEGMENT_RANGE) m_fileParser->getSegmentRange(item->second);
            }
        }

        if (isDynamicallyUpdating()) {

            DurationMs videoPresentationOffset = static_cast<DurationMs>(m_fileParser->getSegmentPresentationTimeline(m_currentPlaylists[ABR_STREAM_VIDEO], segmentRanges[ABR_STREAM_VIDEO]._start, addAST));
            DurationMs audioPresentationOffset = static_cast<DurationMs>(m_fileParser->getSegmentPresentationTimeline(m_currentPlaylists[ABR_STREAM_AUDIO], segmentRanges[ABR_STREAM_AUDIO]._start, addAST));
            DurationMs subtitlePresentationOffset = static_cast<DurationMs>(m_fileParser->getSegmentPresentationTimeline(m_currentPlaylists[ABR_STREAM_SUBTITLE], segmentRanges[ABR_STREAM_SUBTITLE]._start, addAST));

            if( videoPresentationOffset != audioPresentationOffset){
                audioSeekOffset = audioPresentationOffset - videoPresentationOffset;
            }

            if( videoPresentationOffset != subtitlePresentationOffset){
                subtitleSeekOffset = subtitlePresentationOffset - videoPresentationOffset;
            }

            LOG_MESSAGE(" first segment start(video): "+porting::lexical_cast<porting::string>(videoPresentationOffset)+
                        " first segment start(audio): "+porting::lexical_cast<porting::string>(audioPresentationOffset)+
                        " first segment start(subti): "+porting::lexical_cast<porting::string>(subtitlePresentationOffset));
        }

        if (audioEnabled) {
            DurationMs audioSeekPosMs = requestedPosition;
            DurationMs extraFirstSegOffset = audioSeekOffset;
            if (audioSeekOffset < 0) {
                // This is to have the basic audio seek compensate for extra segments at oldest point in TSW
                // so that there aren't any unnecessary audio segments pulled. Should not affect VOD or growing VOD and
                // times when the there first video segment starts earlier (audioSeekOffset is non-negative).
                audioSeekPosMs -= audioSeekOffset;
                extraFirstSegOffset = 0; // Dont alter audioSeekoffset, we need it down the line.
            }
            segmentNum[ABR_STREAM_AUDIO] = m_fileParser->getSegmentIndexForGivenSeekPosition((uint64_t)audioSeekPosMs,
                                                                                             m_currentPlaylists[ABR_STREAM_AUDIO],
                                                                                             audioTimeUntilSegment,
                                                                                             m_currentTrickModeState.m_trickModeSpeedDirection,
                                                                                             extraFirstSegOffset,
                                                                                             lookUpControlFlags);

            // Snap forward if the selected audio segment has very little overlap with the selected video segment.
            unsigned long audioAbsId = (segmentRanges[ABR_STREAM_AUDIO]._start + segmentNum[ABR_STREAM_AUDIO]);
            if (audioAbsId < segmentRanges[ABR_STREAM_AUDIO]._end) {
                DurationMs pivot = videoTimeUntilSegment - audioSeekOffset;
                DurationMs subtitleTimeUntilAudio_next = 0;

                m_fileParser->getTimeUntilSegment(m_currentPlaylists[ABR_STREAM_AUDIO], audioAbsId + 1, subtitleTimeUntilAudio_next);
                DurationMs snapThreshold = quirkSnapThreshold(audioTimeUntilSegment, subtitleTimeUntilAudio_next, m_sessionConfig);

                LOG_LOW("positionPhase2(AUDIO): 2->1 mod: threshold = " + porting::lexical_cast<porting::string>(snapThreshold)
                        + ", pivot = " + porting::lexical_cast<porting::string>(pivot)
                        + ", TUS_n = " + porting::lexical_cast<porting::string>(audioTimeUntilSegment)
                        + ", TUS_n+1 = " + porting::lexical_cast<porting::string>(subtitleTimeUntilAudio_next));

                if (snapThreshold > 0) { // Snapping enabled via configured quirk values.
                    if ((pivot > audioTimeUntilSegment) && (pivot <= subtitleTimeUntilAudio_next)) { // Video internally bisecting
                        if ((subtitleTimeUntilAudio_next - pivot) < snapThreshold) {                 // Video close-enough to next
                            segmentNum[ABR_STREAM_AUDIO] ++;
                            audioTimeUntilSegment = subtitleTimeUntilAudio_next; // Used for initial hangover
                        }
                    }
                }
            }
            LOG_LOW("positionPhase2(AUDIO): Seek_V = " + porting::lexical_cast<porting::string>(requestedPosition)
                    + ", TUS_V = " + porting::lexical_cast<porting::string>(videoTimeUntilSegment)
                    + ", Seek_A = " + porting::lexical_cast<porting::string>(audioSeekPosMs)
                    + ", TUS_A = " +  porting::lexical_cast<porting::string>(audioTimeUntilSegment)
                    + ", Offset_A = " + porting::lexical_cast<porting::string>(audioSeekOffset)
                    + ", Segment_A = " + porting::lexical_cast<porting::string>(segmentNum[ABR_STREAM_AUDIO]));
        }

        if (subtitleEnabled) {
            DurationMs subtitleSeekPosMs = requestedPosition;
            DurationMs extraFirstSegOffset = subtitleSeekOffset;
            if (subtitleSeekOffset < 0) {
                // This is to have the basic subtitle seek compensate for extra segments at oldest point in TSW
                // so that there aren't any unnecessary subtitle segments pulled. Should not affect VOD or growing VOD and
                // times when the there first video segment starts earlier (subtitleSeekOffset is non-negative).
                subtitleSeekPosMs -= subtitleSeekOffset;
                extraFirstSegOffset = 0; // Dont alter subtitleSeekoffset, we need it down the line.
            }
            segmentNum[ABR_STREAM_SUBTITLE] = m_fileParser->getSegmentIndexForGivenSeekPosition((uint64_t)subtitleSeekPosMs,
                                                                                             m_currentPlaylists[ABR_STREAM_SUBTITLE],
                                                                                             subtitleTimeUntilSegment,
                                                                                             m_currentTrickModeState.m_trickModeSpeedDirection,
                                                                                             extraFirstSegOffset,
                                                                                             lookUpControlFlags);

            // Snap forward if the selected subtitle segment has very little overlap with the selected video segment.
            unsigned long subtitleAbsId = (segmentRanges[ABR_STREAM_SUBTITLE]._start + segmentNum[ABR_STREAM_SUBTITLE]);
            if (subtitleAbsId < segmentRanges[ABR_STREAM_SUBTITLE]._end) {
                DurationMs pivot = videoTimeUntilSegment - subtitleSeekOffset;
                DurationMs subtitleTimeUntilSegment_next = 0;

                m_fileParser->getTimeUntilSegment(m_currentPlaylists[ABR_STREAM_SUBTITLE], subtitleAbsId + 1, subtitleTimeUntilSegment_next);
                DurationMs snapThreshold = quirkSnapThreshold(subtitleTimeUntilSegment, subtitleTimeUntilSegment_next, m_sessionConfig);

                LOG_LOW("positionPhase2(SUBTITLE): 2->1 mod: threshold = " + porting::lexical_cast<porting::string>(snapThreshold)
                        + ", pivot = " + porting::lexical_cast<porting::string>(pivot)
                        + ", TUS_n = " + porting::lexical_cast<porting::string>(subtitleTimeUntilSegment)
                        + ", TUS_n+1 = " + porting::lexical_cast<porting::string>(subtitleTimeUntilSegment_next));

                if (snapThreshold > 0) { // Snapping enabled via configured quirk values.
                    if ((pivot > subtitleTimeUntilSegment) && (pivot <= subtitleTimeUntilSegment_next)) { // Video internally bisecting
                        if ((subtitleTimeUntilSegment_next - pivot) < snapThreshold) {                 // Video close-enough to next
                            segmentNum[ABR_STREAM_SUBTITLE] ++;
                            subtitleTimeUntilSegment = subtitleTimeUntilSegment_next; // Used for initial hangover
                        }
                    }
                }
            }
            LOG_LOW("positionPhase2(SUBTITLE): Seek_V = " + porting::lexical_cast<porting::string>(requestedPosition)
                    + ", TUS_V = " + porting::lexical_cast<porting::string>(videoTimeUntilSegment)
                    + ", Seek_S = " + porting::lexical_cast<porting::string>(subtitleSeekPosMs)
                    + ", TUS_S = " +  porting::lexical_cast<porting::string>(subtitleTimeUntilSegment)
                    + ", Offset_S = " + porting::lexical_cast<porting::string>(subtitleSeekOffset)
                    + ", Segment_S = " + porting::lexical_cast<porting::string>(segmentNum[ABR_STREAM_SUBTITLE]));
        }

        // initialise delivery slot
        segmentRangeChunk = makeCurrentRangeChunk(segmentRanges, ABR_STREAM_TYPE_MAX);
        m_deliveryQueue.publish(segmentRangeChunk);

        ABR_PLAYLIST_STATS playlistStats;
        memset(&playlistStats,0,sizeof(ABR_PLAYLIST_STATS));
        playlistStats._protocol = ABR_PROTOCOL_TYPE_DASH;
        playlistStats._assetType = m_fileParser->getAssetType();
        playlistStats._downloadElapsedTime = static_cast<unsigned long>(downloadElapsedTime);
        playlistStats._attrib._dash._publishTime = static_cast<porting::uint64_t>(m_fileParser->getPublishTime());
        porting::shared_ptr<Chunk> chunk = makePlaylistStatsChunk(playlistStats);
        m_deliveryQueue.publish(chunk);

        if (isDynamicallyUpdating()) {

            LOG_LOW("video segments adjusted "+
                    porting::lexical_cast<porting::string>(segmentNum[ABR_STREAM_VIDEO])+"+(start)"+
                    porting::lexical_cast<porting::string>(segmentRanges[ABR_STREAM_VIDEO]._start));
            segmentNum[ABR_STREAM_VIDEO] += segmentRanges[ABR_STREAM_VIDEO]._start;

            if (audioEnabled) {
                LOG_LOW("audio segments adjusted "+
                        porting::lexical_cast<porting::string>(segmentNum[ABR_STREAM_AUDIO])+"+(start)"+
                        porting::lexical_cast<porting::string>(segmentRanges[ABR_STREAM_AUDIO]._start));
                segmentNum[ABR_STREAM_AUDIO] += segmentRanges[ABR_STREAM_AUDIO]._start;

                if (nudgeSegmentIdOnSkewAtPeriodBoundary(segmentNum, ABR_STREAM_AUDIO)) {
                    m_fileParser->getTimeUntilSegment(m_currentPlaylists[ABR_STREAM_AUDIO], segmentNum[ABR_STREAM_VIDEO], videoTimeUntilSegment);
                    m_fileParser->getTimeUntilSegment(m_currentPlaylists[ABR_STREAM_AUDIO], segmentNum[ABR_STREAM_AUDIO], audioTimeUntilSegment);
                }
            }

            if (subtitleEnabled) {
                LOG_LOW("subtitle segments adjusted " +
                        porting::lexical_cast<porting::string>(segmentNum[ABR_STREAM_SUBTITLE]) + "+(start)" +
                        porting::lexical_cast<porting::string>(segmentRanges[ABR_STREAM_SUBTITLE]._start));
                segmentNum[ABR_STREAM_SUBTITLE] += segmentRanges[ABR_STREAM_SUBTITLE]._start;

                // TODO: KLUDGE(tm): Till the time we get audio/sub hitting range limit to trigger
                // manifest reload and pickup again. We limit it the initial tuning segment number
                // for subtitle to range.
                // BTW, this block is not related to the logic of flat addition of 'start'.
                if (segmentNum[ABR_STREAM_SUBTITLE] > segmentRanges[ABR_STREAM_SUBTITLE]._end) {
                    segmentNum[ABR_STREAM_SUBTITLE] = segmentRanges[ABR_STREAM_SUBTITLE]._end - 1;
                }
            }
            m_epochPositionTimeBase = m_fileParser->getSegmentPresentationTimeline(m_currentPlaylists[ABR_STREAM_VIDEO],
                                                                                          segmentNum[ABR_STREAM_VIDEO],
                                                                                          addAST);
        } else {
            m_epochPositionTimeBase = now; // Fallback.
        }
        const DurationMs videoDuration = m_fileParser->getSegmentDuration(m_currentPlaylists[ABR_STREAM_VIDEO], segmentNum[ABR_STREAM_VIDEO]);
        m_slot.initialise(videoDuration,
                          audioEnabled, audioEnabled ? (audioTimeUntilSegment - videoTimeUntilSegment) + audioSeekOffset : 0,
                          subtitleEnabled, subtitleEnabled ? (subtitleTimeUntilSegment - videoTimeUntilSegment) + subtitleSeekOffset : 0);
        LOG_MESSAGE(
            "TimeUntilSegment: V: " + porting::lexical_cast<porting::string>(videoTimeUntilSegment) +
            ", A: " + porting::lexical_cast<porting::string>(audioTimeUntilSegment) +
            ", S: " + porting::lexical_cast<porting::string>(subtitleTimeUntilSegment) +
            ", SegmentIDs: V: " + porting::lexical_cast<porting::string>(segmentNum[ABR_STREAM_VIDEO]) +
            ", A: " + porting::lexical_cast<porting::string>(segmentNum[ABR_STREAM_AUDIO]) +
            ", S: " + porting::lexical_cast<porting::string>(segmentNum[ABR_STREAM_SUBTITLE]) +
            ", Hangover: A: " + porting::lexical_cast<porting::string>((audioTimeUntilSegment - videoTimeUntilSegment) + audioSeekOffset) +
            ", S: " + porting::lexical_cast<porting::string>((subtitleTimeUntilSegment - videoTimeUntilSegment) + subtitleSeekOffset));

        for (porting::list<ABR_STREAM_TYPE>::const_iterator streamIt = StreamTypeList.begin(); streamIt != StreamTypeList.end(); ++streamIt) {
            setupDownload(*streamIt, m_positionCalc->getRequestedSeekFromPlaylistStart(), segmentNum[*streamIt]);
        }

        m_currentVideoRange = m_fileParser->getSegmentRange(m_currentPlaylists[ABR_STREAM_VIDEO]);

        // raise positioning complete event
        // queue a task in ContentReceiver to start streaming if valid subchannel available
        porting::shared_ptr<EPositionComplete> event(new EPositionComplete());
        event->successful = m_bandwidthPolicy.onValidSubchannel();
        if (!event->successful) {
            porting::auto_ptr<ABR_DOWNLOADED_SEGMENT_STATUS> downloadedSegmentStatus(new ABR_DOWNLOADED_SEGMENT_STATUS);
            populateDownloadedSegmentStatus(downloadedSegmentStatus.get(), 0, ABR_STREAM_VIDEO, 0);
            m_callbacks.handleContentRetrievalErrorEx(ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE, downloadedSegmentStatus.get());
        }
        m_eventQueue.queueEvent(event);
    }

    bool DashProtocol::nudgeSegmentIdOnSkewAtPeriodBoundary(unsigned long (&segmentNum)[ABR_STREAM_TYPE_MAX], ABR_STREAM_TYPE streamType) {
        bool ret = false;
        // Get the current video period Id.
        porting::string videoPeriodId = m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[ABR_STREAM_VIDEO], segmentNum[ABR_STREAM_VIDEO]);
        if(videoPeriodId.empty()) {
            LOG_WARNING("Empty Period ID for the given video segment: " + porting::lexical_cast<porting::string>(segmentNum[ABR_STREAM_VIDEO]));
            return ret;
        }

        // Get the current period Id.
        porting::string incomingSegPeriodID = m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[streamType], segmentNum[streamType]);

        if(videoPeriodId != incomingSegPeriodID) {
            porting::string videoSegPeriodIDPost = m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[ABR_STREAM_VIDEO], segmentNum[ABR_STREAM_VIDEO] + 1);

            porting::uint64_t videoStartTime = m_fileParser->getAbsoluteTimeFromPeriod(videoPeriodId, 0);
            porting::uint64_t otherStreamStartTime = m_fileParser->getAbsoluteTimeFromPeriod(incomingSegPeriodID, 0);

            if((videoStartTime < otherStreamStartTime) && (videoSegPeriodIDPost == incomingSegPeriodID)) {
                LOG_MESSAGE("Incrementing Video seg from: " + porting::lexical_cast<porting::string>(segmentNum[ABR_STREAM_VIDEO]) + " to: " + porting::lexical_cast<porting::string>(segmentNum[ABR_STREAM_VIDEO] + 1));
                segmentNum[ABR_STREAM_VIDEO] += 1;
                ret = true;
            } else if (videoStartTime > otherStreamStartTime) {
                LOG_MESSAGE("Incrementing " + to_string(streamType) + " seg from: " + porting::lexical_cast<porting::string>(segmentNum[streamType]) + " to: " + porting::lexical_cast<porting::string>(segmentNum[streamType] + 1));
                segmentNum[streamType] += 1;
                ret = true;
            }
        } else {
            LOG_MESSAGE("nudgeSegmentIdOnSkewAtPeriodBoundary: Period ID's equal.");
        }

        return ret;
    }

    void DashProtocol::stream(const AbsoluteTimeValue currentTime) {
        LOG_MILESTONE("Starting STREAM: source url " + static_cast<const porting::string&>(m_sourceUrl) + " and base download location " + static_cast<const porting::string&>(m_baseUrl));

        m_state.stream();
        m_state.cancelComplete();

        LOG_LOW("Starting first slot");
        for(porting::list<ABR_STREAM_TYPE>::const_iterator streamIt = StreamTypeList.begin(); streamIt != StreamTypeList.end(); ++streamIt) {
            if(m_slot.canStartDownload(*streamIt)) {
                startNextFragmentDownload(*streamIt, currentTime, m_streamState[*streamIt].getNextDownload().getSegmentId());
            }
        }
    }

    void DashProtocol::cancel(const porting::shared_ptr<StateContext>& ctx) {
        LOG_MILESTONE("Cancelling operations for: " + static_cast<const porting::string&>(m_baseUrl));
        m_state.stop();
        m_state.cancelStarting();

        m_pendingNetworkOffPeriod.cancel();
        m_pendingReloadTask.cancel();
        m_reloadInProgress = false;
        m_reloadDownloadActive = false;

        for(porting::list<ABR_STREAM_TYPE>::const_iterator streamType = StreamTypeList.begin(); streamType != StreamTypeList.end(); ++streamType) {
            if (m_streamState[*streamType].getNextDownloadTask()) {
                m_streamState[*streamType].getNextDownloadTask()->cancel();
            }
            m_streamState[*streamType].getNextDownloadTask().reset();
            m_streamState[*streamType].setCancellingToChangeTarget(false);
        }

        // flush stored data that is pending delivery
        m_slot.flush();

        m_reloadingInTrickmode = false;
        //free the left over partial fragments
        if (!m_partialFragment.empty() && (ctx.get())) {
            TransferContext& tc = ctx->getTransfer(VideoMemoryPool); // download uses video pool
            LOG_LOW("Freeing partially downloaded data");
            tc.m_handle->freeFragmentReverse(m_partialFragment);
            m_partialFragment.clear();
            // we cleared the partial data, need a fresh download to continue
            if (m_downloadMode == PARTIAL_DOWNLOAD_IN_PROGRESS) {
                m_downloadMode = PARTIAL_DOWNLOAD_FIRST_FRAGMENT;
            }
        }
    }

    DurationMs DashProtocol::getDownloadPositionFromStart(MemoryPoolType pool) {
        DurationMs positionFromStart = -1;
        // As dash is one big maifiest, we can trust this function.
        if (!m_fileParser->getTimeUntilSegment(m_streamState.find(MemoryPoolTypeToStreamType(pool))->second.getCurrentDownload().getLabel(),
                            static_cast<unsigned long>(m_streamState.find(MemoryPoolTypeToStreamType(pool))->second.getCurrentDownload().getSegmentId()),
                            positionFromStart)) {
            LOG_ERROR("Failed to find current download in playlist, so couldn't supply a position");
        }
        // TODO, should prob give this the same treatment as HlsProtocol's version, but might not be needed due to ghost periods
        return positionFromStart;
    }

    DurationMs DashProtocol::getCurrentPosition(ABR_POSITION_TYPE mode) {

        // for live, get segment range, total duration, live position
        // take segment id from deliverer, find in range

        DeliveryPosition delivererPosition = getDelivererPosition();
        LOG_LOW("delivery position (" + to_string(mode) + "): "
                + delivererPosition.toString() + ", old = " + m_lastDelivererPosition.toString());

        DashSegmentRange segmentRange = m_fileParser->getSegmentRange(delivererPosition.label);
        if (delivererPosition.sequenceId.isDefault() && 0 == delivererPosition.timeSinceFlush) {
            LOG_MESSAGE("Deliverer has just flushed. Will use the last known position of the Deliverer.");
            delivererPosition = m_lastDelivererPosition;
            // timeSinceFlush must remain 0 though
            delivererPosition.timeSinceFlush = 0;
            // tail gating timeSinceFlush
            m_epochPositionOffset = 0;
            // recalculate the segment id from "m_timeFromStartOfBuffer" value
            if (m_timeFromStartOfBuffer != 0)
            {
                // The time param is relative to playlist (including expired bits of first period) while we expect the index
                // found to be in the span of only active segments.
                DurationMs videoTimeUntilSegment = 0;
                delivererPosition.sequenceId = m_fileParser->getSegmentIndexForGivenSeekPosition(
                                                        m_timeFromStartOfBuffer,
                                                        m_currentPlaylists[ABR_STREAM_VIDEO],
                                                        videoTimeUntilSegment,
                                                        m_currentTrickModeState.m_trickModeSpeedDirection,
                                                        0,
                                                        DashCommon::CF_INDICES_REL_PLAYLIST_ACTIVE_ONLY | DashCommon::CF_TIME_REL_PLAYLIST_ACTIVE_ONLY);

                if (isDynamicallyUpdating()) {
                    LOG_LOW("video segments adjusted "+
                            porting::lexical_cast<porting::string>(delivererPosition.sequenceId)+"+(start)"+
                            porting::lexical_cast<porting::string>(segmentRange.start));
                    delivererPosition.sequenceId += segmentRange.start;
                }
            }
        }
        else {
            if (!delivererPosition.sequenceId.isDefault()) {
                if (m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
                    if (delivererPosition.sequenceId != m_lastDelivererPosition.sequenceId) {
                        DurationMs startOfChunkEpoch =
                            static_cast<DurationMs>(m_fileParser->getSegmentPresentationTimeline(
                                m_currentPlaylists[ABR_STREAM_VIDEO], delivererPosition.sequenceId, true));

                        if (startOfChunkEpoch > m_epochPositionTimeBase) {
                            m_epochPositionTimeBase = startOfChunkEpoch;
                            m_epochPositionOffset = delivererPosition.timeSinceStartOfChunk;
                        }

                        LOG_LOW("Live: segment id changed in deliverer position: base =" + porting::lexical_cast<porting::string>(m_epochPositionTimeBase)
                                + ", offset = " + porting::lexical_cast<porting::string>(m_epochPositionOffset));
                    } else { // sequence id unchanged in buffer manager.
                        if (m_epochPositionOffset < delivererPosition.timeSinceStartOfChunk) {
                            m_epochPositionOffset = delivererPosition.timeSinceStartOfChunk;
                        } else { // Same segment but time from StartOfChunk went back.
                            LOG_LOW("Time since start of chunk has not moved from what I remember, "
                                    + porting::lexical_cast<porting::string>(m_epochPositionOffset)
                                    + ", possibly missing segments.");
                        }
                    }
                } else { // VOD stream, the base is not updated on flush, use the time since flush for offset.
                    m_epochPositionOffset = delivererPosition.timeSinceFlush;
                }
            } // else case: sequence-id is 'unset' - likely due to calls before position(), or processing of missing chunks.
            m_lastDelivererPosition = delivererPosition;
        }

        DurationMs timeFromStartOfBuffer = 0;
        DurationMs livePosition = 0;
        if(!delivererPosition.sequenceId.isDefault() && !delivererPosition.label.empty()) {
            (void) m_fileParser->getTimeUntilSegment(delivererPosition.label, delivererPosition.sequenceId, timeFromStartOfBuffer);
            if (!m_fileParser->getLivePosition(delivererPosition.label, livePosition, m_bandwidthPolicy)) {
                LOG_WARNING("Could not calculate live position. Current position might be wrong.");
            }
            if(delivererPosition.sequenceId < segmentRange.start) {
                // rough estimate of position from before current range, number of segments * average segment duration
                timeFromStartOfBuffer = -m_fileParser->getSegmentLengthMs(delivererPosition.label) * static_cast<DurationMs>(segmentRange.start - delivererPosition.sequenceId);
            }
        }
        //timeFromStartOfBuffer += delivererPosition.timeSinceStartOfChunk;
        if(isTrickModeActive()) {
            /* if iframe adaptation enabled then offset is not required to add
             * just return the timeFromStartOfBuffer
            */
            if (m_fileParser->getDashTrickModeType() == ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS) {
                timeFromStartOfBuffer += m_SampleOffsetOfLastDeliveredIDR;
            }
        } else {
            timeFromStartOfBuffer += delivererPosition.timeSinceStartOfChunk;
        }

        if(m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
            LOG_LOW("Live pos: time from start " + porting::lexical_cast<porting::string>(timeFromStartOfBuffer)
                + " live position " + porting::lexical_cast<porting::string>(livePosition)
                + " segment range: " + porting::lexical_cast<porting::string>(segmentRange.start)
                + " to " + porting::lexical_cast<porting::string>(segmentRange.end)
                + " playing " + porting::lexical_cast<porting::string>(delivererPosition.sequenceId)
                + " on " + delivererPosition.label);
            switch (mode) {
                case ABR_POSITION_REVIEW_BUFFER_START:
                case ABR_POSITION_RESTART:
                    return timeFromStartOfBuffer;
                case ABR_POSITION_END_POINT:
                    if (m_sessionConfig._enableVirtualLivePoint) {
                        return (timeFromStartOfBuffer > livePosition) ? 0 : (timeFromStartOfBuffer - livePosition);
                    } else {
                        return timeFromStartOfBuffer - livePosition;
                    }
                case ABR_POSITION_START_POINT:
                    return delivererPosition.timeSinceAssetChange;
                case ABR_POSITION_EPOCH: {
                    DurationMs epochPosition = delivererPosition.timeSinceAssetChange;
                    if (!m_epochPositionTimeBase.isDefault()) {
                        epochPosition = m_epochPositionTimeBase + m_epochPositionOffset;
                    } else {
                        LOG_ERROR("Epoch base times not available. Giving up - returning time since asset change.");
                    }
                    return epochPosition;
                }
                default:
                    LOG_ERROR("Unsupported position mode, " + to_string(mode) + ", falling back to ABR_POSITION_START_POINT instead.");
                    return delivererPosition.timeSinceAssetChange;
            }
        } else {
            LOG_LOW("VOD pos: time from start " + porting::lexical_cast<porting::string>(timeFromStartOfBuffer));
            if((mode == ABR_POSITION_REVIEW_BUFFER_START)
               ||(mode == ABR_POSITION_RESTART)) {
                return timeFromStartOfBuffer;
            }
        }
        return m_positionCalc->calculateCurrentPosition(delivererPosition.timeSinceFlush, timeFromStartOfBuffer, mode);
    }

    bool DashProtocol::refreshSubchannels() {
        return setupSubchannels(NONE);
    }

    bool DashProtocol::setupSubchannels(enum SetupStreamSelectionQuirks quirks) {
        bool success = false;
        porting::vector<ABR_SUBCHANNEL_DETAIL> subchannelDetails;
        if( !m_applicableLabelForRefreshSubchannelToConsider.empty()) {
            subchannelDetails = m_fileParser->getSubchannelDetails(m_applicableLabelForRefreshSubchannelToConsider);
            m_applicableLabelForRefreshSubchannelToConsider = "";
        } else {
            subchannelDetails = m_fileParser->getSubchannelDetails();
        }

        if (subchannelDetails.empty()) {
            success = false;
            LOG_ERROR("Tune: No subchannels found!");
        } else {
            setLastSubchannelTriedToDownload(subchannelDetails);

            const DurationMs estimatedDuration = m_bandwidthPolicy.getEstimatedSegmentDuration();
            //The estimatedDuration may be zero for HLS content as the media playlist cannot be acquired until the host has been asked to filter them but
            //the duration is only known once the media playlist has been acquired.
            DurationMs blockDurationMs = (estimatedDuration == 0 ? static_cast<DurationMs>(m_sessionConfig._defaultSegmentDurationMs) : estimatedDuration);

            {
                porting::vector<ABR_SUBCHANNEL_DETAIL> subchannelDetailsTemp = subchannelDetails;
                ABR_SUBCHANNEL_DETAIL* subchannelDetail = &subchannelDetailsTemp[0];

                if (SKIP_REFRESH_CALLBACK == quirks) {
                    LOG_LOW("Not calling _refreshSubchannels(), picking all subchannels. Expect _refreshSubchannels() later.")
                    // 'prefer' all the subchannels.
                    porting::vector<ABR_SUBCHANNEL_DETAIL>::iterator iter = subchannelDetails.begin();
                    for (; iter != subchannelDetails.end(); ++iter) {
                        iter->_canBeSelected |= USE_SUBCHANNEL;
                    }
                } else {
                    // make the callback to host for getting actual preference.
                    m_callbacks.refreshSubchannelsCallback(subchannelDetail, static_cast<int>(subchannelDetails.size()), blockDurationMs);
                }

                // copy _canBeSelected from host subchannelDetails and keep all the other fields
                // from the old structure ignoring what the host might have changed
                porting::vector<ABR_SUBCHANNEL_DETAIL>::iterator iter = subchannelDetails.begin();
                porting::vector<ABR_SUBCHANNEL_DETAIL>::iterator iterTemp = subchannelDetailsTemp.begin();
                for (; iterTemp != subchannelDetailsTemp.end(); ++iter, ++iterTemp) {
                    iter->_canBeSelected = iterTemp->_canBeSelected;
                    // check something was selected
                    if((iter->_canBeSelected & USE_SUBCHANNEL) == USE_SUBCHANNEL ||
                       (iter->_canBeSelected & CURRENT_SUBCHANNEL) == CURRENT_SUBCHANNEL) {
                        success = true;
                        // CURRENT_SUBCHANNEL doesn't need to be visible in BandwidthPolicy
                        iter->_canBeSelected = USE_SUBCHANNEL;
                    }
                }
            }

            m_bandwidthPolicy.setSubchannelBitrates(subchannelDetails, true);
            (void) makeBitrateDecision();

            if(success) {
                m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
                LOG_MESSAGE("Selecting Video subchannel " +  m_currentPlaylists[ABR_STREAM_VIDEO]);
            } else {
                /// @todo Loop and retry with smaller blockDurationMs until a subchannel is selected
                LOG_ERROR("Tune: No subchannels selected by Host");
            }
        }

        if (m_refreshSubchannelsOnSeek) {
            setRefreshSubchannelsOnSeek(false);
        }

        return success;
    }

    int DashProtocol::refreshStreams() {
        return setupStreams(NONE);
    }

    int DashProtocol::setupStreams(enum SetupStreamSelectionQuirks quirks) {
        porting::string curAud, curSub;
        int whatsChanged = 0;
        ActiveMediaPlaylistsLabels::iterator existingPlaylist = m_currentPlaylists.find(ABR_STREAM_AUDIO);
        if(existingPlaylist != m_currentPlaylists.end()) {
            curAud = existingPlaylist->second;
            m_currentPlaylists.erase(existingPlaylist);
        }
        existingPlaylist = m_currentPlaylists.find(ABR_STREAM_SUBTITLE);
        if(existingPlaylist != m_currentPlaylists.end()) {
            curSub = existingPlaylist->second;
            m_currentPlaylists.erase(existingPlaylist);
        }

        porting::vector<ExtMediaStreamData> streamInfoFromParser;
        dash::DashRoutingInfo routingInfo = m_fileParser->getRoutingInfo(m_currentPlaylists[ABR_STREAM_VIDEO]);
        m_fileParser->populateStreamDetailOfPeriodToWhichThisSegmentBelongsTo(m_SegmentIdForWhichRefreshStreamIsBeingTriggered, routingInfo, streamInfoFromParser);
        porting::vector<ABR_STREAM_DETAIL> streamDetailsForRefreshing = ExtMediaStreamDataVectorToAbrStreamDetailVector(streamInfoFromParser);

        LOG_LOW("setupStreams(): " + porting::lexical_cast<porting::string>(m_SegmentIdForWhichRefreshStreamIsBeingTriggered)
                + " stream list size = " + porting::lexical_cast<porting::string>(streamDetailsForRefreshing.size()));

        for(porting::vector<ABR_STREAM_DETAIL>::const_iterator it = m_parsedStreamDetails.begin(); it != m_parsedStreamDetails.end(); ++it) {
            streamDetailsForRefreshing.push_back(*it);
        }

        m_streamDetailsProvidedToSegmentParser = false;

        if (streamDetailsForRefreshing.size() > 0) {
            if (SKIP_REFRESH_CALLBACK == quirks) {
                LOG_LOW("Not calling _refreshStreams(), picking first audio only. Expect _refreshStreams() later.")
                for (porting::vector<ABR_STREAM_DETAIL>::iterator iter = streamDetailsForRefreshing.begin();
                     iter != streamDetailsForRefreshing.end(); ++iter) {
                    if (iter->_type == ABR_STREAM_AUDIO) {
                        iter->_isSelected = true;
                        break;
                    }
                }
            } else {
                m_callbacks.refreshStreamsCallback(&streamDetailsForRefreshing[0], static_cast<int>(streamDetailsForRefreshing.size()));
            }

            // Mirror any changes to allStreams back into the streamInfo structure and store it.
            // allStreams and streamInfo should be of the same size.
            porting::vector<ExtMediaStreamData>::iterator iterStreamInfoFromParser = streamInfoFromParser.begin();
            porting::vector<ABR_STREAM_DETAIL>::iterator iterStreamInfoFromStream = m_parsedStreamDetails.begin();

            for (porting::vector<ABR_STREAM_DETAIL>::iterator iterStreamDetailsForRefreshing = streamDetailsForRefreshing.begin();
                (iterStreamDetailsForRefreshing != streamDetailsForRefreshing.end());
                ++iterStreamDetailsForRefreshing)
            {
                LOG_LOW("setupStreams(): id=" +  porting::lexical_cast<porting::string>(iterStreamDetailsForRefreshing->_id)
                        + ", " + to_string(iterStreamDetailsForRefreshing->_type) + ", selected=" + porting::lexical_cast<porting::string>(iterStreamDetailsForRefreshing->_isSelected));
                if(iterStreamInfoFromParser != streamInfoFromParser.end()) {
                    iterStreamInfoFromParser->setName(iterStreamDetailsForRefreshing->_friendlyName);
                    iterStreamInfoFromParser->setId(iterStreamDetailsForRefreshing->_id);
                    iterStreamInfoFromParser->setSelected(iterStreamDetailsForRefreshing->_isSelected == 0 ? false : true);

                    if (iterStreamDetailsForRefreshing->_extendedLang != NULL && iterStreamDetailsForRefreshing->_extendedLang[0] != '\0') {
                        iterStreamInfoFromParser->setLang(iterStreamDetailsForRefreshing->_extendedLang);
                    } else if (iterStreamDetailsForRefreshing->_lang[0] != '\0') {
                        iterStreamInfoFromParser->setLang(iterStreamDetailsForRefreshing->_lang);
                    } else {
                        // MISRA compliance
                    }

                    iterStreamInfoFromParser->setGroupId(iterStreamDetailsForRefreshing->_parentGroup);
                    iterStreamInfoFromParser->setMediaSelectionFlags(iterStreamDetailsForRefreshing->_selectionProperties);
                    iterStreamInfoFromParser->setStreamType(iterStreamDetailsForRefreshing->_type);
                    iterStreamInfoFromParser->setCodec(iterStreamDetailsForRefreshing->_fullCodecName);
                    ++iterStreamInfoFromParser;
                } else {
                    if(iterStreamInfoFromStream != m_parsedStreamDetails.end()) {

                        iterStreamInfoFromStream->_isSelected = iterStreamDetailsForRefreshing->_isSelected;
                        ++iterStreamInfoFromStream;
                    }
                }
            }

            m_refreshStreamsDetails = streamDetailsForRefreshing;
            if(m_streamState[ABR_STREAM_VIDEO].getDownloadableSegment() && !m_refreshStreamsDetails.empty()) {
                LOG_LOW("Updating segment parser stream details");
                porting::vector<ABR_STREAM_DETAIL> details = m_refreshStreamsDetails;
                m_streamState[ABR_STREAM_VIDEO].getDownloadableSegment()->getSegmentParser()->setDetails(details);
                m_streamDetailsProvidedToSegmentParser = true;
            }

            bool selectedAudio = false;
            bool selectedSubtitle = false;
            bool isRecording = m_sessionConfig._sessionType == ABR_SESSION_TYPE_NRTRECORDING;

            m_selectedAudioStreams.clear();
            m_selectedSubtitleStreams.clear();

            for(iterStreamInfoFromParser = streamInfoFromParser.begin(); iterStreamInfoFromParser != streamInfoFromParser.end(); ++iterStreamInfoFromParser) {
                if(iterStreamInfoFromParser->isSelected()) {
                    m_streamState[iterStreamInfoFromParser->getStreamType()].setStreamId(iterStreamInfoFromParser->getId());
                }
                switch(iterStreamInfoFromParser->getStreamType())
                {
                case ABR_STREAM_AUDIO:
                    // For NRTRECORDING we allow multiple subchannels to be selected and we store the
                    // selections in a vector - we only deal with downloading one subchannel of each type
                    // though.
                    if(iterStreamInfoFromParser->isSelected()) {
                        if (!selectedAudio || isRecording) {
                            selectedAudio = true;
                            if(iterStreamInfoFromParser->getUri().absoluteUri.empty()) {
                                LOG_MESSAGE("Selecting Audio " + iterStreamInfoFromParser->getLabel() + " but data is in Video stream");
                            } else {
                                // First selected stream gets assigned to m_currentPlaylists
                                if (m_selectedAudioStreams.empty()) {
                                    m_currentPlaylists[ABR_STREAM_AUDIO] = iterStreamInfoFromParser->getLabel();
                                }
                                m_selectedAudioStreams.push_back(iterStreamInfoFromParser->getLabel());
                                LOG_MESSAGE("Selecting Audio " + m_selectedAudioStreams.back());
                            }
                        }
                    }
                    break;
                case ABR_STREAM_SUBTITLE:
                    if(iterStreamInfoFromParser->isSelected()) {
                        if (!selectedSubtitle || isRecording) {
                            selectedSubtitle = true;
                            // First selected stream gets assigned to m_currentPlaylists
                            if (m_selectedSubtitleStreams.empty()) {
                                m_currentPlaylists[ABR_STREAM_SUBTITLE] = iterStreamInfoFromParser->getLabel();
                            }
                            m_selectedSubtitleStreams.push_back(iterStreamInfoFromParser->getLabel());
                            LOG_MESSAGE("Selecting Subtitle " + m_selectedSubtitleStreams.back());
                        }
                    }
                    break;
                case ABR_STREAM_VIDEO:
                    break;
                default:
                    LOG_ERROR("Unknown stream type");
                    break;
                }
            }
        } else {
            if (SKIP_REFRESH_CALLBACK != quirks) m_callbacks.refreshStreamsCallback(NULL, 0);
        }

        // check for changes in stream selection
        if(m_currentPlaylists.find(ABR_STREAM_AUDIO) == m_currentPlaylists.end()) {
            porting::string emptyUri;
            porting::shared_ptr<Chunk> uriUpdate = makeActiveUriChunk(ABR_STREAM_AUDIO, emptyUri, 0);
            m_deliveryQueue.publish(uriUpdate);
        }
        if(m_currentPlaylists.find(ABR_STREAM_SUBTITLE) == m_currentPlaylists.end()) {
            porting::string emptyUri;
            porting::shared_ptr<Chunk> uriUpdate = makeActiveUriChunk(ABR_STREAM_SUBTITLE, emptyUri, 0);
            m_deliveryQueue.publish(uriUpdate);
        }

        if(curAud != m_currentPlaylists[ABR_STREAM_AUDIO]) {
            whatsChanged |= Audio_Changed;
        }
        if(curSub != m_currentPlaylists[ABR_STREAM_SUBTITLE]) {
            whatsChanged |= Subtitles_Changed;
        }

        if (m_refreshStreamsOnSeek) {
            setRefreshStreamsOnSeek(false);
        }

        return whatsChanged;
    }

    bool DashProtocol::makeBitrateDecision(DurationMs *minimumGapBetweenSlots) {
        bool variantHasChanged = false;
        LOG_LOW("BufferLevel at decision time: " + porting::lexical_cast<porting::string>(m_bandwidthPolicy.getBufferDuration()));
        DurationMs targetInterRequestTime = 0; // it will be used for Panda
        m_subChannel = m_bandwidthPolicy.getSubchannel(m_state.isTuning(), *getSegmentCount(), targetInterRequestTime);
        if(m_currentPlaylists[ABR_STREAM_VIDEO] != m_subChannel.getLabelledBitrate() && !m_state.isTuning()) {
            variantHasChanged = true;
        }
        if(minimumGapBetweenSlots != NULL) {
            *minimumGapBetweenSlots = targetInterRequestTime;
        }
        return variantHasChanged;
    }

    void DashProtocol::startPendingSlot(const AbsoluteTimeValue currentTime) {
        m_pendingNetworkOffPeriod.cancel();
        startOrDelaySlot(currentTime);
    }

    bool DashProtocol::beginAddSubtitles(bool subtitleTransferInProgress) {
        LOG_LOW("Enter beginAddSubtitles: " + (subtitleTransferInProgress ? "transfer in progress" : "no transfers"));

        bool canContinueToFinishSubtitles = true;

        if (m_streamState[ABR_STREAM_SUBTITLE].getNextDownloadTask()) {
            if (m_streamState[ABR_STREAM_SUBTITLE].getNextDownloadTask()->cancel()) {
                // the queued task never executed before we cancelled it
                // act as if it was never queued
                m_streamState[ABR_STREAM_SUBTITLE].setDownloadInProgress(false);
            }
        }
        m_streamState[ABR_STREAM_SUBTITLE].getNextDownloadTask().reset();
        m_pendingNetworkOffPeriod.cancel();

        if (subtitleTransferInProgress
            || m_streamState[ABR_STREAM_SUBTITLE].getDownloadInProgress()) {
            // either the download has already started and subtitleTransferInProgress is true
            // or we have queued a download but it hasn't started yet
            canContinueToFinishSubtitles = false;
        }
        //Flush subtitles
        LOG_LOW("Publishing flush subtitles only chunk");
        m_flushOnlySubtitle = true;
        flush(SyncContext(), m_currentTrickModeState, false, true);

        // prevent new downloads starting
        m_streamState[ABR_STREAM_SUBTITLE].setCancellingToChangeTarget();

        LOG_LOW("Exit beginAddSubtitles: " + (canContinueToFinishSubtitles ? "continuing" : "need to wait for cancelled downloads"));
        return canContinueToFinishSubtitles;
    }

    bool DashProtocol::finishAddSubtitles(DurationMs subCatchup) {
        LOG_LOW("Enter finishAddSubtitles: " + porting::lexical_cast<porting::string>(subCatchup) + "ms");
        bool triggerNext = false;
        DurationMs playbackResumeOffset;

        m_streamState[ABR_STREAM_SUBTITLE].setCancellingToChangeTarget(false);

        ActiveMediaPlaylistsLabels::iterator subtitlePlaylist = m_currentPlaylists.find(ABR_STREAM_SUBTITLE);
        if (subtitlePlaylist != m_currentPlaylists.end() &&
            subtitlePlaylist->second != "") {

            // turn off subtitles to flush any previously downloaded subtitles
            m_slot.toggleSubtitlesSet(false, 0);
            // cancel any pending MPD reload - if we have queued one and not already begun the download
            if (m_reloadInProgress && !m_reloadDownloadActive && m_pendingReloadTask.cancel()) {
                LOG_MESSAGE("Cancelled pending MPD reload task to change subtitles");
                m_reloadInProgress = false;
                m_reloadDownloadActive = false;
            }
            if (m_reloadInProgress || m_reloadDownloadActive) {
                // too late to stop MPD reload, how can we stop it now?
                //
                // How about letting it continue, detect subtitle catchup when MPD recieved (or fails)
                // Once sub catchup ends, detect the MPD reload already in progress and don't start new one?
                LOG_MESSAGE("Pending MPD reload task will wait while subtitles changing");
            }

            unsigned long sub_start = 0; // For use for 'absolute'-izing a relative segment id later.
            unsigned long currentVideoSegment = static_cast<unsigned long>(m_streamState[ABR_STREAM_VIDEO].getCurrentDownload().getSegmentId());
            if(isDynamicallyUpdating() && (ABR_ASSET_TYPE_LIVE == m_sessionConfig._assetTypeHint)){
                /* - Get the position start time of current video  segment being 'downloaded' (!)
                 *   discounting the expired segments (from ghost period or otherwise).
                 * - Remove provided 'catchup' (clipped to current video segment duration) as well as any 'offset' found
                 *   in the times of the first segment in the TSBD.
                 * - Use the time found to fetch the segment id (relative to TSBD) and add the start of range to arrive
                 *   at the target download for subtitle.
                 */
                unsigned long v_start = 0, v_end = 0;
                unsigned long _sub_end_unused;

                m_fileParser->getSegmentRange(sub_start, _sub_end_unused, m_currentPlaylists[ABR_STREAM_SUBTITLE]);
                m_fileParser->getSegmentRange(v_start, v_end, m_currentPlaylists[ABR_STREAM_VIDEO]);

                // TODO: Kludge: Slot has an internal '- target duration' in it.
                // When the video segment 'download' at the edge, the additional hangover of target duration
                // would make too many sub-segments to be attempted.
                // Related commit: 1858fddfa: IPDTH-26388, (See: bullet #1 to the end of the commit message)
                subCatchup -= m_slot.getTargetDurationMs();

                // Negative catchup/positive hangover (param, not hangover) won't make sense.
                if (subCatchup < 0) { subCatchup = 0; }

                // Find time of current video segment relative to the timeshift buffer.
                DurationMs v_startTime = 0;
                m_fileParser->getTimeUntilSegment(m_currentPlaylists[ABR_STREAM_VIDEO], currentVideoSegment, playbackResumeOffset, false);
                m_fileParser->getTimeUntilSegment(m_currentPlaylists[ABR_STREAM_VIDEO], v_start, v_startTime, false);
                playbackResumeOffset -= v_startTime;

                // Remove the catchup bit.
                playbackResumeOffset -= subCatchup;

                // Remove the offset w.r.t video apparent from the start of range.
                DurationMs subtitleOffset = getOffsetFromVideo(ABR_STREAM_SUBTITLE, sub_start, v_start);
                if (subtitleOffset > 0) {
                    // Negative offsets are not needed as when we encoutner the dying period (or single period)
                    // a video that has valid first segment later than first valid sub segment the playbackResumenOffset
                    // already has the difference baked in.
                    playbackResumeOffset -= subtitleOffset;
                }
                LOG_LOW(
                    " videoPlayOffset: "+porting::lexical_cast<porting::string>(playbackResumeOffset)+
                    " subtitleOffset(not applied): "+porting::lexical_cast<porting::string>(subtitleOffset)+
                    " subCatchup(limited): "+porting::lexical_cast<porting::string>(subCatchup)+
                    " currentVideoSegment: "+porting::lexical_cast<porting::string>(currentVideoSegment));
            } else {
                playbackResumeOffset = m_streamState[ABR_STREAM_VIDEO].getCurrentDownload().getTimeFromStartOfPlaylist() - subCatchup;
            }

            // turn on subtitles with catchup
            LOG_LOW("Enabling subtitles with " + porting::lexical_cast<porting::string>(subCatchup) + "ms of catchup");
            m_slot.toggleSubtitlesSet(true, subCatchup);
            setupDownload(ABR_STREAM_SUBTITLE,playbackResumeOffset, DashProtocol::INVALID_SEGMENT);

            if (hasNecessaryIndexSegments()) {
                unsigned long relSegmentId = 0;
                DurationMs timeUntilSegment = 0;

                // find the target segment (relative to the start of range of valid segments)
                relSegmentId = m_fileParser->getSegmentIndexForGivenSeekPosition(
                    (uint64_t)m_streamState[ABR_STREAM_SUBTITLE].getNextDownload().getTimeFromStartOfPlaylist(),
                    subtitlePlaylist->second, timeUntilSegment, m_currentTrickModeState.m_trickModeSpeedDirection, 0,
                    DashCommon::CF_INDICES_REL_PLAYLIST_ACTIVE_ONLY | DashCommon::CF_TIME_REL_PLAYLIST_ACTIVE_ONLY);

                porting::uint64_t segmentId = sub_start + relSegmentId; // Lets make it (the segment id) absolute again.
                if(isDynamicallyUpdating()) {
                    unsigned long segmentNum[ABR_STREAM_TYPE_MAX] = { 0, currentVideoSegment, static_cast<unsigned long>(segmentId) };
                    if(nudgeSegmentIdOnSkewAtPeriodBoundary(segmentNum, ABR_STREAM_SUBTITLE)) {
                        segmentId = segmentNum[ABR_STREAM_SUBTITLE];
                    }
                }
                m_streamState[ABR_STREAM_SUBTITLE].getNextDownload().setSegmentId(segmentId);

                LOG_LOW("Starting segment download for subtitles. segmentId: "+porting::lexical_cast<porting::string>(segmentId)
                        + ", time until segment = " + porting::lexical_cast<porting::string>(timeUntilSegment)
                        + ", segID (rel) = " + porting::lexical_cast<porting::string>(relSegmentId));

                // how to get current time?
                // using time at start of slot instead of getting real current time
                // used in cache of init segments to determine when to discard segments
                // this should be close enough for that usecase and will be updated
                // at the start of the next slot

                startNextFragmentDownload(ABR_STREAM_SUBTITLE, m_timeAtStartOfSlot, segmentId);
            } else {
                // start index segment downloads
                LOG_LOW("Starting index segment download for subtitles");
                startNecessaryIndexSegmentDownloads(m_streamState[ABR_STREAM_SUBTITLE].getNextTask());
            }

            // Need to get only subtitle segment range after choosing subtitle lang.
            porting::shared_ptr<Chunk> segmentRangeChunk;
            ABR_SEGMENT_RANGE segmentRanges[ABR_STREAM_TYPE_MAX];
            memset(segmentRanges, 0, ABR_STREAM_TYPE_MAX * sizeof(ABR_SEGMENT_RANGE));
            if (!m_currentPlaylists[ABR_STREAM_SUBTITLE].empty()) {
                segmentRanges[ABR_STREAM_SUBTITLE] = (ABR_SEGMENT_RANGE) m_fileParser->getSegmentRange(m_currentPlaylists[ABR_STREAM_SUBTITLE]);
            }
            segmentRangeChunk = makeCurrentRangeChunk(segmentRanges, ABR_STREAM_TYPE_MAX);
            m_deliveryQueue.publish(segmentRangeChunk);
        } else {
            // Our subtitle selection has changed, but there is no entry in the current playlists container.
            // Assuming subtitles have been turned off and there is nothing else to do.
            m_slot.toggleSubtitlesSet(false, 0);
            // If all we are waiting for is subtitles, we need to deliver what we've got.
            if (!m_slot.hasBeenDelivered() && m_slot.slotFull()) {
                LOG_MESSAGE("Disabled subtitles, and we have everything else that was required, so delivering slot");
                deliver();
            }
            if(!m_streamState[ABR_STREAM_VIDEO].getDownloadInProgress() &&
               !m_streamState[ABR_STREAM_AUDIO].getDownloadInProgress()) {
                LOG_MESSAGE("Disabled subtitles, and no download in progress, so trigger a new slot");
                triggerNext = true;
            } else {
                LOG_MESSAGE("Disabled subtitles but there is video or audio in the slot, so won't trigger a new slot");
            }
        }
        LOG_LOW("Exit finishAddSubtitles: " + (triggerNext ? "triggering new slot" : "no slot"));
        return triggerNext;
    }

    bool DashProtocol::isEndSlot() {
        bool atEnd = false;
        if (m_slot.isAtEnd() && !isDynamicallyUpdating()) {
            atEnd = true;
        }
        return atEnd;
    }

    void DashProtocol::postEndOfStreamIfAtEnd() {
        if (isEndSlot()) {
            porting::shared_ptr<EEndOfStream> event(new EEndOfStream());
            m_eventQueue.queueEvent(event);
            m_mustRaiseEnd = false;
            m_slot.deliverEnd(m_deliveryQueue);
        }
    }

    void DashProtocol::deliver() {
        if(m_slot.isFirstSlot()) {
            initialiseDelivery();
        }

        // check if we are just trying to catch up after enabling subtitles
        if (!m_slot.inSubtitlesCatchup()) {

            const DurationMs slotDuration = m_slot.getDuration();
            // Only add the pending buffer content if the slot is going to be delivered.
            addPendingBufferContent(slotDuration); // use video duration
            if (slotDuration > 0) {
                // we are delivering, so move on to the next segment
                m_bandwidthPolicy.beginNextSegment();
            }

            if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_currentDeliveryMode &&
                -1 == m_firstVideoSegmentDeliveredAfterResync) {
                m_firstVideoSegmentDeliveredAfterResync = m_slot.getVideoSegmentId();
                LOG_MILESTONE("First Video Delivered after resync: " + porting::lexical_cast<porting::string>(m_firstVideoSegmentDeliveredAfterResync));
            }

            // deliver the data, once the deliverer ingests the data, it will no longer be pending
            m_slot.deliverSlot(m_deliveryQueue, m_progressSinceDeliveryStartMs);
            m_progressSinceDeliveryStartMs += slotDuration;
        } else {
            // deliver the data, once the deliverer ingests the data, it will no longer be pending
            m_slot.deliverSlot(m_deliveryQueue, m_progressSinceDeliveryStartMs);
        }
    }

    void DashProtocol::initialiseDelivery() {
        const DurationMs segmentLengthMs = m_fileParser->getSegmentLengthMs(m_currentPlaylists[ABR_STREAM_VIDEO]);
        const bool m_useLiveErrorHandling = (m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE);

        LOG_LOW("Initialising delivery queue for " + (m_useLiveErrorHandling ? "Live" : "VOD") + " playback with average segment length " + porting::lexical_cast<porting::string>(segmentLengthMs) + "ms");

        m_deliveryQueue.setEstimatedSegmentDuration(segmentLengthMs);
        m_deliveryQueue.setIsLive(m_useLiveErrorHandling);
    }

    void DashProtocol::addPendingBufferContent(const DurationMs segmentDuration) {

        DurationMs chosenDuration = segmentDuration;
        DownloadableSegment::DurationAccuracy chosenAccuracy = DownloadableSegment::PrescribedDuration;
        if (segmentDuration == DownloadableSegment::noAccurateSegmentDuration) {
            const BitsPerSecond actualBitrate =
                m_bandwidthPolicy.getContentBitrate(m_streamState[ABR_STREAM_VIDEO].getDownloadableSegment()->getLabelledBitrate());
            // If we dont have an accurate duration, then work out a good estimate, and use that.
            chosenDuration = m_bandwidthPolicy.calculateDurationMs(actualBitrate, m_streamState[ABR_STREAM_VIDEO].getDownloadableSegment()->getSize());
            chosenAccuracy = DownloadableSegment::EstimatedDuration;
        }
        m_streamState[ABR_STREAM_VIDEO].getDownloadableSegment()->setSegmentDurationMs(chosenDuration, chosenAccuracy);
        m_streamState[ABR_STREAM_VIDEO].getDownloadableSegment()->setIsAlreadyInBuffer(chosenDuration);
        m_bandwidthPolicy.addPendingBufferContent(chosenDuration);

        // Update bandwidth policy
        DurationMs segmentDurationMs;
        m_streamState[ABR_STREAM_VIDEO].getDownloadableSegment()->getSegmentDurationMs(segmentDurationMs);
        m_bandwidthPolicy.setSegmentDurationMs(segmentDurationMs, chosenAccuracy == DownloadableSegment::PrescribedDuration);
    }

    void DashProtocol::documentTransferStarting(const AbsoluteTimeValue startTime, const ABR_STREAM_TYPE streamType) {
        LOG_LOW("Starting manifest transfer");
        m_manifestDownloadStartTime = startTime;
        m_reloadDownloadActive = true;
    }

    void DashProtocol::documentTransferComplete(const AbsoluteTimeValue completionTime,
        const porting::vector<char>& document,
        const ABR_STREAM_TYPE streamType,
        const porting::string& responseTime,
        const porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders)
    {
        m_downloadAfterFreshPlaylist.clear();
        m_pendingReloadTask.cancel();
        m_reloadInProgress = false;
        m_reloadDownloadActive = false;

        DurationMs downloadElapsedTime = completionTime - m_manifestDownloadStartTime;
        ABR_PLAYLIST_STATS playlistStats;
        memset(&playlistStats,0,sizeof(ABR_PLAYLIST_STATS));
        playlistStats._protocol = ABR_PROTOCOL_TYPE_DASH;
        playlistStats._assetType = m_fileParser->getAssetType();
        playlistStats._downloadElapsedTime = static_cast<unsigned long>(downloadElapsedTime);
        playlistStats._attrib._dash._publishTime = static_cast<porting::uint64_t>(m_fileParser->getPublishTime());
        porting::shared_ptr<Chunk> chunk = makePlaylistStatsChunk(playlistStats);
        m_deliveryQueue.publish(chunk);

        if(isDynamicallyUpdating()) {
            bool parsedPlaylist = false;
            ABR_SEGMENT_RANGE segmentRanges[ABR_STREAM_TYPE_MAX];
            porting::shared_ptr<Chunk> segmentRangeChunk;
            memset(segmentRanges, 0, sizeof(ABR_SEGMENT_RANGE) * ABR_STREAM_TYPE_MAX);
            if(m_fileParser->parseDocument(document, m_baseUrl, responseTime, "" , &m_currentApplicablePeriod)) {
                LOG_MILESTONE("Updated with new manifest, publishTime "
                                    + porting::lexical_cast<porting::string>(m_fileParser->getPublishTime())
                                    + ", responseTime " + responseTime
                                    + ", currDwldVidSegId " + porting::lexical_cast<porting::string>(m_streamState[ABR_STREAM_VIDEO].getCurrentDownload().getSegmentId()));
                m_slot.setLive(isDynamicallyUpdating());
                parsedPlaylist = true;
                m_manifestLastReloadTime = m_manifestDownloadStartTime;
                if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_currentDeliveryMode) {
                    m_playlistReloadedWhileInResyncMode = true;
                    LOG_MILESTONE("Updated with new manifest while in resync mode");
                }

                for (ActiveMediaPlaylistsLabels::const_iterator item = m_currentPlaylists.begin(); item != m_currentPlaylists.end(); ++item) {
                    if (!item->second.empty()) {
                        DashSegmentRange range = m_fileParser->getSegmentRange(item->second);
                        segmentRanges[item->first] = (ABR_SEGMENT_RANGE) range;
                        if (item->first == ABR_STREAM_VIDEO) {
                            m_currentVideoRange = range;
                            LOG_MESSAGE("Setting_Active_Video_Segment_Range");
                        }
                    }
                }

                LOG_LOW("Manifest range(s): V: [" + porting::lexical_cast<porting::string>(segmentRanges[ABR_STREAM_VIDEO]._start)
                        + ", " + porting::lexical_cast<porting::string>(segmentRanges[ABR_STREAM_VIDEO]._end) + "], "
                        + "A: [" + porting::lexical_cast<porting::string>(segmentRanges[ABR_STREAM_AUDIO]._start)
                        + ", " + porting::lexical_cast<porting::string>(segmentRanges[ABR_STREAM_AUDIO]._end) + "], "
                        + "S: [" + porting::lexical_cast<porting::string>(segmentRanges[ABR_STREAM_SUBTITLE]._start)
                        + ", " + porting::lexical_cast<porting::string>(segmentRanges[ABR_STREAM_SUBTITLE]._end) + "]");

                segmentRangeChunk = makeCurrentRangeChunk(segmentRanges, ABR_STREAM_TYPE_MAX);
                m_deliveryQueue.publish(segmentRangeChunk);

                const ABR_ASSET_TYPE currentAssetType = m_fileParser->getAssetType();
                const DurationMs currentAssetDuration = m_fileParser->getTotalDuration(m_currentPlaylists[ABR_STREAM_VIDEO]);
                porting::uint64_t availabilityStart = m_fileParser->getAvailabilityStartTime();
                UtcTimeInstant manifestStart = availabilityStart != 0 ? UtcTimeInstant(availabilityStart) : UtcTimeInstant();
                const bool isTrickSpeedAvailable = true;
                DurationMs bufferDepth = currentAssetType == ABR_ASSET_TYPE_LIVE ? m_fileParser->getReviewBufferDepthMs() : currentAssetDuration;
                if(currentAssetType != m_assetType || bufferDepth != m_reviewBufferDepth) {
                    // asset type or duration changed after parsing this playlist
                    m_assetDuration = currentAssetDuration;
                    m_assetType = currentAssetType;

                    //Get iframe info for VOD and Growing VOD
                    porting::vector<ABR_SEGMENT_INIT_INFO> rangeInitInfo;
                    porting::vector<porting::string> uriList;
                    if ((m_sessionConfig._thumbnailPreferredIntervalMs) && (ABR_ASSET_TYPE_LIVE != m_sessionConfig._assetTypeHint)) {
                        // Query Segment range info
                        m_fileParser->getIframeSegmentRange(m_currentPlaylists[ABR_STREAM_VIDEO],m_sessionConfig._thumbnailPreferredIntervalMs,currentAssetDuration, rangeInitInfo, uriList, m_iframeSegmentList);

                        LOG_MILESTONE("assetType: " + to_string(m_assetType) + "no. of iframes: " + porting::lexical_cast<porting::string>(m_iframeSegmentList.size()));
                    }
                    //Get Ad report Event List from All Periods and publish
                    porting::vector<ABR_DATE_RANGE_INFO> dateRangeInfo;
                    m_fileParser->getEventStreamList(dateRangeInfo,
                                                     (ABR_ASSET_TYPE_LIVE == m_sessionConfig._assetTypeHint)
                                                     ? m_fileParser->getAvailabilityStartTime() : 0);
                    logDateRangeInfo("DashDTC",dateRangeInfo);
                    ABR_ASSET_INFO assetInfo = {
                        m_assetType,
                        static_cast<unsigned int>(bufferDepth),
                        static_cast<unsigned int>(isTrickSpeedAvailable ? 1 : 0),
                        (!dateRangeInfo.empty() ? &dateRangeInfo[0] : NULL),
                        dateRangeInfo.size(),
                        (!m_iframeSegmentList.empty() ? m_iframeSegmentList.data() : NULL),
                        (!m_iframeSegmentList.empty() ? m_iframeSegmentList.size() : 0),
                        (!rangeInitInfo.empty() ? rangeInitInfo.data() : NULL),
                        (!rangeInitInfo.empty() ? rangeInitInfo.size() : 0)
                    };
                    m_callbacks.handleAssetDetailChange(assetInfo);
                }
                m_reviewBufferDepth = bufferDepth;
                DurationMs livePosition = 0;
                if(currentAssetType == ABR_ASSET_TYPE_LIVE) {
                    // This can't fail as DASH has all the information in the MPD we just parsed for live content (vod with segment base would be different by we already check this is live)
                    (void) m_fileParser->getLivePosition(m_currentPlaylists[ABR_STREAM_VIDEO], livePosition, m_bandwidthPolicy);
                }

                DurationMs thirdFromEndChunkDuration = 0;
                DurationMs secondFromEndChunkDuration = 0;
                DurationMs lastChunkDuration = 0;
                m_fileParser->getLastThreeChunksDurations(m_currentPlaylists[ABR_STREAM_VIDEO], thirdFromEndChunkDuration, secondFromEndChunkDuration, lastChunkDuration);
                DurationMs suggestedDelay = m_fileParser->getClippedSuggestedPresentationDelay();
                DurationMs elapsedMsSincePublishTimeInMs = (DurationMs)m_fileParser->getEpochTimeElapsedSinceMpdPublishTime();
                DurationMs averageChunkDuration = (lastChunkDuration + secondFromEndChunkDuration + thirdFromEndChunkDuration)/3;
                if((m_sessionConfig._allowStartDownloadFromLatestSegmentInManifest > 0)&& (elapsedMsSincePublishTimeInMs >= (averageChunkDuration/2))) {
                    //If we can confirm that epoch time since MPD publsih time is greater than 50% of segment duration, then there
                    //is very good chance that by the time client has cosumed the chunk, we already would have a new MPD with latest
                    //segment available. So in this case, start tuning from last segment available in MPD, if host has indicated that
                    //they want this aggresive approach by setting _allowStartDownloadFromLatestSegmentInManifest configuration variable.
                    LOG_MESSAGE("Ensuring that latest segment in MPD gets downloaded");
                    m_positionCalc->setReviewDuration(currentAssetDuration, 0, lastChunkDuration, livePosition, manifestStart);
                } else {
                    // defaults to the asset duration in case suggested delay is
                    // available but no lastChunkDuration found.
                    DurationMs l_gapFromLive = currentAssetDuration;
                    if(suggestedDelay <= 0) {
                        // no suggested presentation delay, use 3 segments at end.
                        l_gapFromLive = (thirdFromEndChunkDuration + secondFromEndChunkDuration + lastChunkDuration);
                        LOG_LOW("DTC: Using Sum of Last 3 chunks : " + porting::lexical_cast<porting::string>(l_gapFromLive));
                    } else if (lastChunkDuration != 0) {
                        // Snap to largest duration which is sum of duration whole set of continous segments at the end
                        // of the playlist such that its less than given suggested delay. It was earlier set to largest
                        // integral multiple of the last segment duration which is less than provided suggested delay.
                        m_fileParser->getOffsetOfSegmentAtTimeShiftEdge(m_currentPlaylists[ABR_STREAM_VIDEO], suggestedDelay, l_gapFromLive, DashFileParser::AggregateOperationsLimit);
                        LOG_LOW("DTC: Adjusted suggestedDelay (" + porting::lexical_cast<porting::string>(suggestedDelay)
                                + ") to l_gapFromLive (" + porting::lexical_cast<porting::string>(l_gapFromLive) + ")");
                    }

                    LOG_LOW("livePosition = " + porting::lexical_cast<porting::string>(livePosition)
                            + ", l_gapFromLive = " +  porting::lexical_cast<porting::string>(l_gapFromLive));
                    m_positionCalc->setReviewDuration(currentAssetDuration, l_gapFromLive, lastChunkDuration, livePosition, manifestStart);
                }
            } else {
                LOG_MESSAGE("Failed to parse manifest, will retry shortly");
                // parsing of this manifest failed, clear stored redirection information in case we got redirected to a bad server
                // Consumer routers often redirect to self-help pages
                porting::shared_ptr<EResetRedirection> resetRedirection(new EResetRedirection(m_baseUrl));
                m_eventQueue.queueEvent(resetRedirection);
            }

            PerTypeState& state = m_streamState[streamType];
            Primitive<porting::uint64_t> segmentId = state.getCurrentDownload().getSegmentId();

            if (m_currentDeliveryMode == ABR_DELIVERY_MODE_PAUSED) {
                bool fellOffPlaylist = false;
                if (segmentId < m_currentVideoRange.start) {
                    LOG_MESSAGE("We are in pause. Current segment: " + porting::lexical_cast<porting::string>(segmentId) + " < range start "
                    + porting::lexical_cast<porting::string>(m_currentVideoRange.start) + ", fell off playlist");
                    fellOffPlaylist = true;
                }
                issueReviewBufferNotifications(state.getCurrentDownload().getLabel(), streamType, segmentId, fellOffPlaylist);
            }

            if (m_slot.inSubtitlesCatchup() && !m_slot.hasBeenDelivered()) {
                LOG_MESSAGE("Not continuing after manifest reload because in subtitle catchup");
                return;
            }

            bool dontStartOrDelaySlot = false;
            if (m_reloadingInTrickmode) {
                // We were reloading because we could not get a segment in trickmode playback. Did reloading the manifest help? If not, we must have fallen off the end of the buffer.
                if (needReloadToGetNextFragment(ABR_STREAM_VIDEO, m_streamState[ABR_STREAM_VIDEO].getNextDownload().getSegmentId())) {
                    LOG_MESSAGE("Cannot continue downloading in trickmode even after manifest reload. Must have fallen off the review buffer.");
                    if(m_iframeHolder.empty()) {
                        LOG_MESSAGE("Issuing end of stream.");
                        porting::shared_ptr<EEndOfStream> event(new EEndOfStream());
                        m_eventQueue.queueEvent(event);
                        m_slot.deliverEnd(m_deliveryQueue);
                        dontStartOrDelaySlot = true;
                        m_mustRaiseEnd = false;
                        m_reloadingInTrickmode = false;
                    } else {
                        LOG_MESSAGE("Not issuing end of stream as there are still iframes to be delivered");
                    }
                }
            }

            // after POD/VDCM restart manifest will be generated with new period id and segments will build up
            // slowly like [(0),(0,1),(0,1,2)...]
            // In this scenario doing seeking to ZERO and tuning to 0th segment.
            if (((segmentId != INVALID_SEGMENT) && ((segmentId < m_currentVideoRange.start) || (segmentId > m_currentVideoRange.end)))
                && (m_currentApplicablePeriod != (m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[ABR_STREAM_VIDEO], 0)))) {
                LOG_WARNING("Retune to LIVE because of manifest issue segmentId = " +
                            porting::lexical_cast<porting::string>(segmentId) + " [ " + porting::lexical_cast<porting::string>(m_currentVideoRange.start)
                            + ", " + porting::lexical_cast<porting::string>(m_currentVideoRange.end) + "]");
                m_currentApplicablePeriod = "";
                dontStartOrDelaySlot = true;
                // Queue event to seek to retune to live.
                porting::shared_ptr<ExSeekRequest> reTunetoLive(new ExSeekRequest(0, ABR_POSITION_START_POINT));
                m_eventQueue.queueEvent(reTunetoLive);
            } else {
                LOG_WARNING("NO Retune to LIVE because of manifest issue segmentId = " +
                            porting::lexical_cast<porting::string>(segmentId) + " [ " + porting::lexical_cast<porting::string>(m_currentVideoRange.start)
                            + ", " + porting::lexical_cast<porting::string>(m_currentVideoRange.end) + "]");
            }

            if (!dontStartOrDelaySlot) {
                startOrDelaySlot(completionTime, !parsedPlaylist);
            }
        } else {
            LOG_ERROR("Got unexpected document transfer");
        }
    }

    void DashProtocol::documentTransferFailed(const AbsoluteTimeValue completionTime,
        const ABR_ASYNC_RESULT reason,
        const int statusCode,
        const ABR_STREAM_TYPE streamType)
    {
        m_pendingReloadTask.cancel();
        m_reloadInProgress = false;
        m_reloadDownloadActive = false;

        if (m_slot.inSubtitlesCatchup() && !m_slot.hasBeenDelivered()) {
            LOG_MESSAGE("Not continuing after manifest reload because in subtitle catchup");
            return;
        }

        DurationMs downloadElapsedTime = completionTime - m_manifestDownloadStartTime;
        LOG_LOW("Failed Playlist downloadElapsedTime = " + porting::lexical_cast<porting::string>(downloadElapsedTime));
        ABR_PLAYLIST_STATS playlistStats;
        memset(&playlistStats,0,sizeof(ABR_PLAYLIST_STATS));
        playlistStats._protocol = ABR_PROTOCOL_TYPE_DASH;
        playlistStats._assetType = m_fileParser->getAssetType();
        playlistStats._downloadElapsedTime = static_cast<unsigned long>(downloadElapsedTime);
        playlistStats._attrib._dash._publishTime = static_cast<porting::uint64_t>(m_fileParser->getPublishTime());
        porting::shared_ptr<Chunk> chunk = makePlaylistStatsChunk(playlistStats);
        m_deliveryQueue.publish(chunk);

        if(!m_state.isCancelling() && !m_streamState[streamType].isCancellingToChangeTarget()) {
            const ABR_STATUS sc = ConvertHttpStatusToAbrStatus<true, false>(reason, statusCode);
            // ask host if we should retry
            porting::auto_ptr<ABR_DOWNLOADED_INDEXING_STATUS> downloadStatus(new ABR_DOWNLOADED_INDEXING_STATUS);
            downloadStatus->_documentType = ABR_DOCUMENT_TYPE_MASTER;
            downloadStatus->_statusCode = statusCode;
            downloadStatus->_httpClientResponse = reason;
            strncpy(downloadStatus->_manifestUri, m_streamState[streamType].getDownloadableSegment()->getManifestUri().c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
            if (m_streamState[streamType].getDownloadableSegment()->getManifestUri().size() >= ABR_SEGMENT_INFO_URL_BUFFER_SIZE) {
                LOG_ERROR("Cannot copy full length of manifest url to ABR_DOWNLOADED_SEGMENT_STATUS structure - the url is too long and will be cropped.");
                downloadStatus->_manifestUri[ABR_SEGMENT_INFO_URL_BUFFER_SIZE - 1] = 0; // null-terminate
            }
            downloadStatus->_countOfRetriesSoFar = m_streamState[streamType].getCurrentDownload().getDocRetries();
            RETRIEVAL_ERROR_ACTION indexingError = m_callbacks.handleIndexingRetrievalErrorEx(sc, downloadStatus.get());
            // Try the extended API
            if (indexingError != ABR_RETRIEVAL_ERROR_CALLBACK_UNSET) {
                switch (indexingError)
                {
                    case ABR_RETRY:
                        LOG_MILESTONE("Failed playlist download and application requested retry.  Retrying download next.");
                        m_streamState[streamType].getCurrentDownload().setDocRetries(m_streamState[streamType].getCurrentDownload().getDocRetries() + 1);
                        startOrDelaySlot(completionTime, true);
                        break;
                    case ABR_DONT_RETRY:
                    default:
                        LOG_MILESTONE("Failed playlist download and application didn't request retry.  Waiting for channel change or seek.");
                        // go to seekableidle state
                        m_slot.deliverEnd(m_deliveryQueue);
                        bool seekable = true;
                        bool usePendingSeek = false;
                        m_callbacks.goToIdleState(seekable, usePendingSeek);
                        m_state.cancelStarting();
                        break;
                }
            }
            else if( !isDynamicallyUpdating() || (m_sessionConfig._sessionType == ABR_SESSION_TYPE_NRTRECORDING)) {
                // VOD or NTR recording(HIP)
                m_callbacks.handleStatusNotification(sc);
                RETRIEVAL_ERROR_ACTION retryInstruction = m_callbacks.handleIndexingRetrievalError(sc);
                switch (retryInstruction)
                {
                    case ABR_RETRY:
                        LOG_MILESTONE("Failed playlist download and application requested retry.  Retrying download next.");
                        m_streamState[streamType].getCurrentDownload().setDocRetries(m_streamState[streamType].getCurrentDownload().getDocRetries() + 1);
                        startOrDelaySlot(completionTime, true);
                        break;
                    case ABR_DONT_RETRY:
                    default:
                        LOG_MILESTONE("Failed playlist download and application didn't request retry.  Waiting for channel change or seek.");
                        // go to seekableidle state
                        m_slot.deliverEnd(m_deliveryQueue);
                        bool seekable = true;
                        bool usePendingSeek = false;
                        m_callbacks.goToIdleState(seekable, usePendingSeek);
                        m_state.cancelStarting();
                        break;
                }
            }
            else{
                // Live: this will trigger a reload attempt.
                LOG_WARNING("Manifest reload failed: " + m_baseUrl.toString());
                startOrDelaySlot(completionTime, true);
            }
        } else {
            LOG_LOW("Download of manifest cancelled: " + m_baseUrl.toString());
        }
    }

    void DashProtocol::issueReviewBufferNotifications(const porting::string& label, ABR_STREAM_TYPE streamType, porting::uint64_t targetSegmentId, bool fellOffPlaylist) {
        if (isDynamicallyUpdating() && streamType == ABR_STREAM_VIDEO) {
            if (fellOffPlaylist) {
                if (m_reviewBufferStarvationNotificationState != EXPIRED_NOTIFIED) {
                    m_callbacks.handleReviewBufferExpiring(0);
                    m_reviewBufferStarvationNotificationState = EXPIRED_NOTIFIED;
                }
            } else {
                DurationMs reviewBufferDepthInMs = 0;
                if (!m_fileParser->getTimeUntilSegment(label, static_cast<unsigned long>(targetSegmentId), reviewBufferDepthInMs)) {
                    // Target segment does not appear in the playlist - since we have not fallen off the end of the playlist,
                    // we must be at the live point so the review buffer depth is the total duration of the playlist
                    reviewBufferDepthInMs = m_fileParser->getTotalDuration(label);
                }
                if (reviewBufferDepthInMs <= static_cast<DurationMs>(m_sessionConfig._reviewBufferExpirationNoticeMs)) {
                    // We are within the advanced warning notification period.
                    if (m_reviewBufferStarvationNotificationState == NOT_NOTIFIED) {
                        // Notify advanced warning of starvation.
                        m_callbacks.handleReviewBufferExpiring(reviewBufferDepthInMs);
                        m_reviewBufferStarvationNotificationState = EXPIRING_NOTIFIED;
                    }
                } else {
                    // We are not in review buffer starvation and we are not within the review buffer advanced warning period.
                    m_reviewBufferStarvationNotificationState = NOT_NOTIFIED;
                }
            }
        }
        // check if bounds notifications needed
        UtcTimeInstant manifestStart = getManifestStart();
        if(manifestStart.isValid()) {
            porting::uint64_t reviewBufferDuration = 0;
            if(m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
                reviewBufferDuration = m_fileParser->getReviewBufferDepthMs();
            } else {
                reviewBufferDuration = m_fileParser->getTotalDuration(m_currentPlaylists[ABR_STREAM_VIDEO]);
            }
            UtcTimeInstant manifestEnd(manifestStart() + reviewBufferDuration);
            issueBoundsNotifications(manifestStart, manifestEnd);
        }
    }

    void DashProtocol::startSlot(const AbsoluteTimeValue currentTime) {
        m_timeAtStartOfSlot = currentTime;
        /**
         * In most DASH content, changing bitrates has no effect on what we know about the asset
         * In the case of single segment VOD (SegmentBase) then we don't know details until we get the index segment
         * Defer starting the slot while we download any missing index segments
         */

        // We are about to make a new request. Before we decide whether we are going to download a new segment, or an index,
        // make sure there are no pending download tasks.
        for(porting::list<ABR_STREAM_TYPE>::const_iterator streamType = StreamTypeList.begin(); streamType != StreamTypeList.end(); ++streamType) {
            if (m_streamState[*streamType].getNextDownloadTask()) {
                m_streamState[*streamType].getNextDownloadTask()->cancel();
            }
            m_streamState[*streamType].getNextDownloadTask().reset();
        }

        if (hasNecessaryIndexSegments()) {
            startSlotPhase2(currentTime);
        } else {
            // start index segment downloads
            startNecessaryIndexSegmentDownloads(StartSlot);
        }
    }

    void DashProtocol::startSlotPhase2(const AbsoluteTimeValue currentTime) {
        // for video
        Primitive<DurationMs, 10000> duration;
        porting::uint64_t videoSegmentId = INVALID_SEGMENT;
        if(hasNextFragmentToDownload(ABR_STREAM_VIDEO, videoSegmentId)) {
            if (videoSegmentId != INVALID_SEGMENT) {
                duration = m_fileParser->getSegmentDuration(m_currentPlaylists[ABR_STREAM_VIDEO], static_cast<unsigned long>(videoSegmentId));
            }
        }

        if(duration > 0) {
            LOG_LOW("Starting new slot");
            if (!isEndSlot()) {
                porting::string videoPeriodId;
                porting::uint64_t segmentId = INVALID_SEGMENT;
                bool hasNextVideo = hasNextFragmentToDownload(ABR_STREAM_VIDEO, segmentId);

                if (hasNextVideo) {
                    videoPeriodId = m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[ABR_STREAM_VIDEO], static_cast<unsigned long>(segmentId));
                }
                m_slot.nextSlot(duration, (m_sessionConfig._sessionType == ABR_SESSION_TYPE_NRTRECORDING), videoPeriodId);

                // Process video download and collect video periodID for later use.
                if (m_slot.canStartDownload(ABR_STREAM_VIDEO) && hasNextVideo) {
                    startNextFragmentDownload(ABR_STREAM_VIDEO, currentTime, segmentId);
                } else {
                    videoPeriodId = ""; // Blind to the upcoming period.
                }

                for(porting::list<ABR_STREAM_TYPE>::const_iterator streamIt = StreamTypeList.begin(); streamIt != StreamTypeList.end(); ++streamIt) {
                    if (*streamIt == ABR_STREAM_VIDEO)
                        continue; // Done earlier
                    segmentId = INVALID_SEGMENT;
                    if (m_slot.canStartDownload(*streamIt) && hasNextFragmentToDownload(*streamIt, segmentId)) {
                        porting::string pId = m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[*streamIt], static_cast<unsigned long>(segmentId));
                        // For dynamic manifest "hasNextFragmentToDownload" returns true always,
                        // don't disable the slot for live manifest.
                        // @todo:should enhance support for LIVE multiperiod to take care of downloads of period(X+1) starts after period X.
                        if (isDynamicallyUpdating() || (!videoPeriodId.empty() && (pId == videoPeriodId))) {
                            startNextFragmentDownload(*streamIt, currentTime, segmentId);
                        } else {
                            DurationMs TimeUntilSegment = 0;
                            DurationMs videoTimeUntilSegment = 0;
                            (void) m_fileParser->getTimeUntilSegment(m_currentPlaylists[ABR_STREAM_VIDEO], static_cast<unsigned long>(videoSegmentId), videoTimeUntilSegment);
                            (void) m_fileParser->getTimeUntilSegment(m_currentPlaylists[*streamIt], static_cast<unsigned long>(segmentId), TimeUntilSegment);
                            if(videoTimeUntilSegment > TimeUntilSegment) {
                                startNextFragmentDownload(*streamIt, currentTime, segmentId);
                            }
                            else {
                                LOG_LOW("Disabling " + to_string(*streamIt) + " slot, periodId = '" + pId + "'. Video periodId = '" + videoPeriodId + "'."
                                    + " videoTimeUntilSegment: " + porting::lexical_cast<porting::string>(videoTimeUntilSegment)
                                    + " TimeUntilSegment: " + porting::lexical_cast<porting::string>(TimeUntilSegment));
                                m_slot.disableSlot(*streamIt);
                            }
                        }
                    }
                }
            }
            // if now at end then stop
            postEndOfStreamIfAtEnd();
        }
    }

    porting::string DashProtocol::getSegmentPath(ABR_STREAM_TYPE streamType) {
        return m_streamState[streamType].getDownloadableSegment()->getLoggingId();
    }

    void DashProtocol::determineNextSegment(ABR_STREAM_TYPE streamType, porting::string& streamLabel, porting::uint64_t &nextSegment) {
        LOG_LOW("Determine next segment. Stream Label: " + streamLabel +
                    " Current Segment: " + porting::lexical_cast<porting::string>(nextSegment) +
                    " CappedIframeToDeliver: " + porting::lexical_cast<porting::string>(m_sessionConfig._cappedIframeToDeliver));
        bool moveToNextSegment = true;
        // Initialise to look at selected audio streams
        porting::vector<porting::string>::iterator currentLabel = m_selectedAudioStreams.begin();
        porting::vector<porting::string>* p_selectedStreams = &m_selectedAudioStreams;
        // If we have multiple variants of a stream selected (e.g. for NRTRECORDING session) then
        // we will iterate over all of them here before moving on to the next segment.
        if (streamType == ABR_STREAM_SUBTITLE) {
            currentLabel = m_selectedSubtitleStreams.begin();
            p_selectedStreams = &m_selectedSubtitleStreams;
        }
        if (streamType != ABR_STREAM_VIDEO) {
            // Find which entry in the array we're currently doing
            for (;
                    currentLabel != p_selectedStreams->end();
                    currentLabel++)
            {
                if (*currentLabel == streamLabel) {
                    break;
                }
            }
            // Move the iterator on and set the next label to download
            if (currentLabel == p_selectedStreams->end()) {
                LOG_ERROR("Unable to find current playlist - will fail to download multiple variants for NRTRECORDING");
            } else {
                currentLabel++;
                // If we've looped around all the entries then go back to the first one and
                // move on to the next segment, otherwise stay on the current segment and
                // download the next entry in the list.
                if (currentLabel == p_selectedStreams->end()) {
                    m_currentPlaylists[streamType] = p_selectedStreams->front();
                } else {
                    m_currentPlaylists[streamType] = *currentLabel;
                    moveToNextSegment = false;
                }
                streamLabel = m_currentPlaylists[streamType];
            }
        }

        if (moveToNextSegment) {
            // We should not update m_currentApplicablePeriod here but during trick mode calculations we need to know
            // updated period id. Hence we use a temporary place holder for the job.
            porting::string presentApplicablePeriod = m_currentApplicablePeriod;
            DurationMs timeToSkip = abs(m_currentTrickModeState.m_trickModeSpeedDirection / int(m_sessionConfig._cappedIframeToDeliver));
            if(m_currentTrickModeState.m_trickModeSpeedDirection > 0) {
                checkNextSegment(streamType, nextSegment, m_currentTrickModeState.m_trickModeSpeedDirection, presentApplicablePeriod);
                if (m_currentTrickModeState.m_trickModeSpeedDirection > 1000) {
                    // We may wish to miss out a segment
                    DurationMs nextSegDuration = m_fileParser->getSegmentDuration(streamLabel, static_cast<unsigned long>(nextSegment));
                    while (nextSegDuration != 0 && timeToSkip > nextSegDuration) {
                        checkNextSegment(streamType, nextSegment, m_currentTrickModeState.m_trickModeSpeedDirection, presentApplicablePeriod);
                        timeToSkip -= nextSegDuration;
                        m_dataSkippedMs += nextSegDuration;
                        nextSegDuration = m_fileParser->getSegmentDuration(streamLabel, static_cast<unsigned long>(nextSegment));
                    }
                }
            } else {  // reverse mode
                DashSegmentRange range = m_fileParser->getSegmentRange(streamLabel);

                if(nextSegment > range.start) {
                    checkNextSegment(streamType, nextSegment, m_currentTrickModeState.m_trickModeSpeedDirection, presentApplicablePeriod);
                    if ((m_currentTrickModeState.m_trickModeSpeedDirection < -1000) && (nextSegment != INVALID_SEGMENT)) {
                        // We might need to skip back multiple segments
                        DurationMs nextSegDuration = m_fileParser->getSegmentDuration(streamLabel, static_cast<unsigned long>(nextSegment));
                        while (nextSegDuration != 0 && timeToSkip > nextSegDuration && nextSegment > range.start) {
                            checkNextSegment(streamType, nextSegment, m_currentTrickModeState.m_trickModeSpeedDirection, presentApplicablePeriod);
                            timeToSkip -= nextSegDuration;
                            m_dataSkippedMs += nextSegDuration;
                            nextSegDuration = m_fileParser->getSegmentDuration(streamLabel, static_cast<unsigned long>(nextSegment));
                        }
                    }
                }
                else {
                    nextSegment = INVALID_SEGMENT; //reachedEnd is set to true
                }
            }
        }
    }

    bool DashProtocol::hasNextFragmentToDownload(ABR_STREAM_TYPE streamType, porting::uint64_t &segmentId) {
        bool reachedEnd = false;
        // Set references to improve readability
        PerTypeState& state = m_streamState[streamType];
        porting::string& streamLabel = m_currentPlaylists[streamType];
        LOG_LOW("hasNextFragmentToDownload label for " + to_string(streamType) + " = " + streamLabel);

        if(streamLabel.empty()) {
            reachedEnd = true;
        } else if(m_fileParser->isIndexSegmentReady(streamLabel)) {
            porting::uint64_t nextSegment = state.getCurrentDownload().getSegmentId();
            if(nextSegment == INVALID_SEGMENT) {
                unsigned long tempId = 0;
                m_fileParser->getSegmentByTime(streamLabel, state.getCurrentDownload().getTimeFromStartOfPlaylist(), tempId);
                LOG_LOW("Setting segment by time for " + to_string(streamType));
                nextSegment = tempId;
            } else {
                LOG_LOW("Setting segment relatively for " + to_string(streamType));
                determineNextSegment(streamType, streamLabel, nextSegment);
            }
            reachedEnd = true;

            if (m_fileParser->isPlaylistValid()) {
                DashSegmentRange range = m_fileParser->getSegmentRange(streamLabel);
                // Check next segment based on the playlist's range and the last tuning type
                if (nextSegment < range.start) {
                    moveSegmentAfterFallingOffStartOfRange(nextSegment, range.start, streamType);
                } else if (nextSegment <= range.end) {
                    moveSegmentAfterFallingOffLivePoint(nextSegment, streamType);
                }
                DurationMs segmentPosition = 0;
                if(m_fileParser->getTimeUntilSegment(streamLabel, static_cast<unsigned long>(nextSegment), segmentPosition)) {
                    porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
                    porting::string manifestUri = m_baseUrl;
                    if(!m_fileParser->generateURI(m_baseUrl.removeFilename(), streamLabel,
                                                  static_cast<unsigned long>(nextSegment),
                                                  decryptionKey,
                                                  manifestUri).getAbsoluteUri().empty()) {
                        reachedEnd = false;
                    }
                }
                LOG_LOW("Next segment: " + porting::lexical_cast<porting::string>(nextSegment)
                    + " (" + porting::lexical_cast<porting::string>(segmentPosition) + "ms from start) "
                    + "total duration: " + porting::lexical_cast<porting::string>(m_assetDuration));
                segmentId = nextSegment;
            } else {
                LOG_ERROR("Mpd is invalid, cannot determine next segment.");
            }

            if(reachedEnd) {
                if(isDynamicallyUpdating()) {
                    LOG_LOW("Need to update the manifest to find next segment.");
                    reachedEnd = false;
                } else {
                    LOG_MESSAGE("At end " + streamLabel);
                    m_slot.reachedEnd(streamType);
                    m_mustRaiseEnd = true;
                }
            }
        } else {
            // External index is required but not ready.
            // In order to try downloading it, leave reachEnd flag as false.
            // Although the flag is false by default, ensuring the value here does not hurt.
            reachedEnd = false;
            segmentId = state.getCurrentDownload().getSegmentId();
        }

        return !reachedEnd;
    }

    bool DashProtocol::needReloadToGetNextFragment(ABR_STREAM_TYPE streamType, porting::uint64_t &segmentId) {
        bool needReload = false;
        if(isDynamicallyUpdating() && !m_currentPlaylists[streamType].empty()) {

            porting::uint64_t nextSegment = m_streamState[streamType].getCurrentDownload().getSegmentId();
            if(nextSegment == INVALID_SEGMENT) {
                LOG_LOW("Setting segment by time");
                unsigned long tempId = 0;
                m_fileParser->getSegmentByTime(m_currentPlaylists[streamType], m_streamState[streamType].getCurrentDownload().getTimeFromStartOfPlaylist(), tempId);
                nextSegment = tempId;
            } else {
                LOG_LOW("Setting segment relatively");
                porting::string& streamLabel = m_currentPlaylists[streamType];
                if(streamLabel.empty()) {
                    return true;
                }
                determineNextSegment(streamType, streamLabel, nextSegment);
            }

            unsigned long startSegment;
            unsigned long endSegment;
            if (m_fileParser->isPlaylistValid()) {
                m_fileParser->getSegmentRange(startSegment, endSegment, m_currentPlaylists[streamType]);
                if(nextSegment < startSegment) {
                    moveSegmentAfterFallingOffStartOfRange(nextSegment, startSegment, streamType);
                } else if (nextSegment <= endSegment) {
                    moveSegmentAfterFallingOffLivePoint(nextSegment, streamType);
                }
                LOG_LOW(m_currentPlaylists[streamType] + ": Next segment: " + porting::lexical_cast<porting::string>(nextSegment));
                segmentId = nextSegment;
                porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
                porting::string manifestUri = m_baseUrl;
                if(m_fileParser->generateURI(m_baseUrl.removeFilename(), m_currentPlaylists[streamType], static_cast<unsigned long>(nextSegment), decryptionKey, manifestUri).getAbsoluteUri().empty()) {
                    needReload = true;
                }
            } else {
                LOG_ERROR("Mpd is invalid, cannot determine if reload is needed, assume not.");
            }
        }
        return needReload;
    }

    bool DashProtocol::isDynamicallyUpdating() const {
        return m_fileParser->getAssetType() != ABR_ASSET_TYPE_VOD;
    }

    bool DashProtocol::needInitSegmentDownload(const porting::string &streamLabel,
        const unsigned long fragmentNumber,
        const AbsoluteTimeValue currentTime,
        porting::shared_ptr<porting::vector<char> >& initSegment)
    {
        const ByteRangeUri nextInitURL = m_fileParser->generateInitURI(m_baseUrl.removeFilename(), streamLabel, fragmentNumber);
        if(nextInitURL.getAbsoluteUri().empty()) {
            return false;
        } else {
            return !m_initSegmentCache.retrieve(nextInitURL.getAbsoluteUri(), currentTime, initSegment);
        }
    }

    ByteRange DashProtocol::getNextTMDownloadPortion(const int32_t iFrameIndex, const bool sameSegment) {
        ByteRange byteRange;
        uint64_t byteRangeOffset = 0;
        uint64_t byteRangeLength = 0;

        PerTypeState& state = m_streamState[ABR_STREAM_VIDEO]; // only video in TM


        if((sameSegment) && (m_downloadMode == PARTIAL_DOWNLOAD_IN_PROGRESS) && state.getDownloadableSegmentDecrypt().get()) {
            if(iFrameIndex >= 0) {
                // We may have already downloaded part of this iframe unintentionally... We need to take this into account
                if (m_mdatOffset > m_iFrameEntries[iFrameIndex].m_mdatOffset){
                    byteRangeOffset = m_mdatOffset;
                    byteRangeLength = m_iFrameEntries[iFrameIndex].m_sizeOfIDRSample - (m_mdatOffset - m_iFrameEntries[iFrameIndex].m_mdatOffset);
                } else {
                    byteRangeOffset = m_iFrameEntries[iFrameIndex].m_mdatOffset;
                    byteRangeLength = m_iFrameEntries[iFrameIndex].m_sizeOfIDRSample;
                }
            } else {
                // start from the point we got to
                byteRangeOffset = m_mdatOffset;
                IsoBmffSegmentParser *isoSegParser = reinterpret_cast<IsoBmffSegmentParser *>(state.getDownloadableSegmentDecrypt()->getSegmentParser().get());
                iso14496_12::IsoBmffFragment &bmffPartialFragment = isoSegParser->getFrag();
                uint64_t tmp = bmffPartialFragment.getMoofSize() + sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr) - isoSegParser->getInitSegmentSize();
                byteRangeLength = tmp - byteRangeOffset;
            }
        } else {
            byteRangeLength = m_mdatOffset;
            m_downloadMode = PARTIAL_DOWNLOAD_FIRST_FRAGMENT;
                LOG_MESSAGE("Setting range length " + porting::lexical_cast<porting::string>(byteRangeLength) + " from mdat offset"  + porting::lexical_cast<porting::string>(m_mdatOffset));
        }
        byteRange.setOffset(byteRangeOffset);
        byteRange.setLength(byteRangeLength);
        return byteRange;
    }

    bool DashProtocol::startNextFragmentDownload(ABR_STREAM_TYPE streamType, AbsoluteTimeValue currentTime, porting::uint64_t segmentNum, DurationMs requestDelay) {
        if (!m_state.isCancelling()) {
            LOG_LOW("Starting to download next (" + to_string(streamType) + ") fragment. Segment No: "
                    + porting::lexical_cast<porting::string>(segmentNum) + ", delay = " + porting::lexical_cast<porting::string>(requestDelay));
            // Set references to improve readability
            PerTypeState& state = m_streamState[streamType];
            m_streamDownloadStartTime[streamType] = currentTime;

            if( streamType == ABR_STREAM_VIDEO ) {
                m_bandwidthPolicy.resetEarlyTimeout();
            }
            unsigned long segmentId = static_cast<unsigned long>(segmentNum);
            if(segmentNum == INVALID_SEGMENT) {
                m_fileParser->getSegmentByTime(m_currentPlaylists[streamType], state.getCurrentDownload().getTimeFromStartOfPlaylist(), segmentId);
            }
            if(isDynamicallyUpdating()) {
                unsigned long startSegment;
                unsigned long endSegment;
                porting::uint64_t newSegNum = segmentNum;

                m_fileParser->getSegmentRange(startSegment, endSegment, m_currentPlaylists[streamType]);
                if(segmentId < startSegment) {
                    moveSegmentAfterFallingOffStartOfRange(newSegNum, startSegment, streamType);
                    segmentId = static_cast<unsigned long>(newSegNum);
                } else if(segmentId <= endSegment) {
                    moveSegmentAfterFallingOffLivePoint(newSegNum, streamType);
                    segmentId = static_cast<unsigned long>(newSegNum);
                }
            }

            //Check if the current applicable period is empty string, if yes, this may be first download. So get the period for
            //determined segment and assign it to currently applicable period. We dont need to raise refresh stream callback here
            //because this may have been already raised as part tuning statge.
            if(m_currentApplicablePeriod.empty()) {
                m_currentApplicablePeriod = m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[streamType], segmentId);
                LOG_MESSAGE("For first segment, applicable period is " + m_currentApplicablePeriod);
            } else {
                //This is not first segment download, so now check if for the upcoming segment to be downloaded belongs to
                //a different period.
                porting::string periodIdForNextsegment = m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[streamType], segmentId);
                if((streamType == ABR_STREAM_VIDEO) && (m_currentApplicablePeriod != periodIdForNextsegment)&&(!periodIdForNextsegment.empty())) {
                    LOG_MESSAGE("Current period " + m_currentApplicablePeriod + " is not same as next period " + periodIdForNextsegment);
                    m_fileParser->updateDefaultVideoAdaptation(&periodIdForNextsegment);
                    //refersh subchannel function works mainly with video bit rates, so need
                    //to ensure that we do populate m_applicableLabelForRefreshSubchannelToConsider
                    //with label of video stream.
                    m_applicableLabelForRefreshSubchannelToConsider = m_fileParser->getSegmentLabel(m_currentPlaylists[ABR_STREAM_VIDEO], segmentId, 0 );
                    m_SegmentIdForWhichRefreshStreamIsBeingTriggered = segmentId;
                    m_currentApplicablePeriod = periodIdForNextsegment;
                    refreshSubchannels();
                    bool subtitlesEarlier = !m_currentPlaylists[ABR_STREAM_SUBTITLE].empty();
                    refreshStreams();
                    bool subtitlesNow = !m_currentPlaylists[ABR_STREAM_SUBTITLE].empty();

                    m_slot.setIsEnabled(ABR_STREAM_SUBTITLE, subtitlesNow);
                    LOG_LOW((subtitlesNow ? "Enabling" : "Disabling") +  " ABR_STREAM_SUBTITLE slot, periodId = '" + periodIdForNextsegment + "'");
                    if (!subtitlesEarlier && subtitlesNow)
                        setupDownload(ABR_STREAM_SUBTITLE, state);

                    // Restore the disabled audio slot and setup the download since the period boundary
                    // could have turned it of to ensure that the ultimate deliveries.
                    if (!m_currentPlaylists[ABR_STREAM_AUDIO].empty()) {
                        setupDownload(ABR_STREAM_AUDIO, m_streamState[ABR_STREAM_AUDIO]);
                        LOG_LOW("Enabling ABR_STREAM_AUDIO slot, periodId = '" + periodIdForNextsegment + "' seg=" + porting::lexical_cast<porting::string>(segmentId));
                        m_slot.enableSlot(ABR_STREAM_AUDIO);
                    }
                }
            }
            //At this point, irrespective of whether the segment to be downloaded pertains
            //to next period or not, we have updated stream label. In case of period change
            //refresh stream is already called and m_currentPlaylists is updated with details
            //pertaining to right period. If no period change, business as usual.
            const porting::string& streamLabel = m_currentPlaylists[streamType];
            DurationMs segmentPosition = 0;
            (void) m_fileParser->getTimeUntilSegment(streamLabel, segmentId, segmentPosition);
            state.setNextDownload(PerTypeState::DashSegmentDetails("", segmentId));
            // note that we have not reset the I-frame index here despite replacing the next download object with a new one!
            state.getNextDownload().setTimeFromStartOfPlaylist(segmentPosition);
            // preprocess streamId must be set so that parallel downloads can be distinguished
            state.getNextDownload().setPreprocessInfoStreamID(state.getStreamId());

            porting::shared_ptr<porting::vector<char> > initSegment;

            porting::string UniqueIdString;

            porting::string downloadingLog;

            // Set the streamLabel before any downloads start so that if we are downloading an init segment
            // we can correctly identify it for the stream.
            state.getNextDownload().setLabel(streamLabel);
            if(!m_fileParser->isIndexSegmentReady(streamLabel)) {
                // This is sub-segment VOD and the index is not ready.
                // get SIDX box first.
                state.getNextDownload().setUriDetails(m_fileParser->generateIndexURI(streamLabel));
                state.getNextDownload().setSegmentType(CommonPerTypeState::CommonSegmentDetails::IndexSegment);
                state.getDownloadableSegment().reset();
                state.getDownloadableSegmentDecrypt().reset();
                state.setNextTask(NoTask);
                UniqueIdString.assign("0 " + streamLabel + " INDEX");
                downloadingLog = "Downloading Index Segment @ " + streamLabel + " via " +
                    static_cast<const porting::string&>(state.getNextDownload().getUriDetails().getAbsoluteUri());
            } else if(needInitSegmentDownload(streamLabel, segmentId, currentTime, initSegment)) {
                // get DASH InitSegment
                state.getNextDownload().setUriDetails(m_fileParser->generateInitURI(m_baseUrl.removeFilename(), streamLabel, segmentId));
                state.getNextDownload().setSegmentType(CommonPerTypeState::CommonSegmentDetails::InitSegment);
                state.getDownloadableSegment().reset();
                state.getDownloadableSegmentDecrypt().reset();
                UniqueIdString.assign("0 " + streamLabel + " INIT");
                downloadingLog = "Downloading Init Segment @ " + streamLabel + " via " +
                    static_cast<const porting::string&>(state.getNextDownload().getUriDetails().getAbsoluteUri());
            } else {
                // Get Segment
                porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
                porting::string manifestUri = m_baseUrl;
                bool valid = true;
                ByteRangeUri uri = m_fileParser->generateURI(m_baseUrl.removeFilename(), streamLabel, segmentId, decryptionKey, manifestUri, valid, false);
                state.getNextDownload().setUriDetails(uri);
                state.getNextDownload().isPhantom(!valid);
                /* if the iframe adaptation feature enabled then download the i-frame segments*/
                if (isTrickModeActive() && (m_fileParser->getDashTrickModeType() == ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS)) {
                    LOG_LOW("setting downloadmode as NORMAL_DOWNLOAD for i-frame trick mode");
                    m_downloadMode = NORMAL_DOWNLOAD;
                }
                else if (isTrickModeActive()) {
                    ByteRange range = getNextTMDownloadPortion(state.getNextDownload().getIFrameIndex(),
                                                               ((state.getCurrentDownload().getSegmentId() == segmentId) &&
                                                                (state.getCurrentDownload().getLabel() == streamLabel) &&
                                                                (state.getCurrentDownload().getSegmentType() == CommonPerTypeState::CommonSegmentDetails::MediaSegment)));
                    if (state.getNextDownload().getUriDetails().hasByteRange()) {
                        // This is single segment vod, we need to adjust the original byte ranges, not overwrite them
                        LOG_LOW("Adjusting range request due to single file asset");
                        range.setOffset(range.getOffset() + state.getNextDownload().getUriDetails().getByteRange().getOffset());
                    }
                    state.getNextDownload().setUriDetails(ByteRangeUri(state.getNextDownload().getUriDetails().getUri(), range));

                } else {
                    m_downloadMode = NORMAL_DOWNLOAD;
                }
                // allow if the download mode is NORMAL_DOWNLOAD or PARTIAL_DOWNLOAD_FIRST_FRAGMENT
                // NORMAL_DOWNLOAD ==>For Regular segment download,downloading segments for trick mode using i-frame adaptation stream
                // PARTIAL_DOWNLOAD_FIRST_FRAGMENT -> downloading segments for trick mode using byte range requests
                // below code set up the new objects for the next download
                if ((m_downloadMode == NORMAL_DOWNLOAD) || (m_downloadMode == PARTIAL_DOWNLOAD_FIRST_FRAGMENT)) {
                    state.getNextDownload().setSegmentType(CommonPerTypeState::CommonSegmentDetails::MediaSegment);
                    state.getNextDownload().clearPreprocessInfo();
                    PreprocessInfo& preprocessInfo = const_cast<PreprocessInfo&>(state.getNextDownload().getPreprocessInfo());
                    // Populate PreprocessInfo
                    if(decryptionKey.get() != NULL) {
                        preprocessInfo.setEncryptionMethod(decryptionKey->m_encryptionMethod);
                        preprocessInfo.setIV(decryptionKey->m_initializationVector);
                        preprocessInfo.setPolarity(false); ///@TODO_TechDebt change polarity code here
                        // we just set the sectionInfoFlag for the first piece.
                        // The flags for the next pieces will be set by the fragmentTransferHandler
                        preprocessInfo.applySectionInfoFlag(ABR_FIRST_ENCRYPTED_SECTION);
                        preprocessInfo.setKeyUri(decryptionKey->m_keyUri);
                    }
                    DurationMs fragmentDuration = m_fileParser->getSegmentDuration(streamLabel, segmentId);
                    LOG_LOW("Beginning new fragment, " + to_string(streamType) + ", " + streamLabel
                            + ", segmentId = " + porting::lexical_cast<porting::string>(segmentId)
                            + ", duration = " + porting::lexical_cast<porting::string>(fragmentDuration));
                    BitsPerSecond bitrate = m_subChannel.getLabelledBitrateAsbps();
                    int horizontalRes = m_subChannel.getHorizontalResolution();
                    int verticalRes = m_subChannel.getVerticalResolution();
                    m_bandwidthPolicy.setSegmentDurationMs(fragmentDuration, true);

                    // IsoBmffSegmentSplitter batches multiple audio frames per delivery segment by default.
                    // When _singleAudioFrameSegments config is set true, the batching behaviour is turned off.
                    bool audioBatching = !m_sessionConfig._singleAudioFrameSegments;

                    porting::shared_ptr<SegmentParserBase> segmentParser =
                        SegmentParserBase::factory(
                            m_fileParser->getSegmentPayloadType(streamLabel),
                            initSegment,
                            *m_streamState[streamType].getSegmentParserPersistData(),
                            static_cast<uint32_t>(segmentId),
                            m_segmenterProvider.getSplitter(),
                            false,
                            m_currentTrickModeState,
                            audioBatching);

                    if (!m_streamDetailsProvidedToSegmentParser) {
                        porting::vector<ABR_STREAM_DETAIL> details = m_refreshStreamsDetails;
                        segmentParser->setDetails(details);
                        m_streamDetailsProvidedToSegmentParser = true;
                    }

                    bool isIFrame = isTrickModeActive();
                    bool discontinuity = m_fileParser->isSegmentFirstAfterDiscontinuity(streamLabel, segmentId);
                    abr_uint16_t PesID = static_cast<abr_uint16_t>(state.getNextDownload().getPreprocessInfo().getStreamID());
                    state.resetDownloadableSegment(
                        new DownloadableSegment(getSegmentCount(), state.getNextDownload().getUriDetails(), manifestUri, segmentId,
                            streamLabel, bitrate, segmentParser, decryptionKey, streamType, discontinuity, PesID, isIFrame)
                        );

                    bool addAST = (ABR_ASSET_TYPE_LIVE == m_sessionConfig._assetTypeHint);
                    porting::string currentPeriod = m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[streamType], segmentId);
                    LOG_LOW("periodId for " + porting::lexical_cast<porting::string>(segmentId) + " = '" + currentPeriod + "'.");
                    state.getDownloadableSegment()->setSegmentDurationMs(fragmentDuration, DownloadableSegment::PrescribedDuration);
                    state.getDownloadableSegment()->populateChunkInfo(UtcTimeInstant(), fragmentDuration, bitrate,horizontalRes,verticalRes);
                    state.getDownloadableSegment()->setSegmentStartTime(m_fileParser->getSegmentStartTime(streamLabel,segmentId));
                    state.getDownloadableSegment()->setPeriodIdForThisSegment(currentPeriod);
                    state.getDownloadableSegment()->setSegmentPresentationTimeline(m_fileParser->getSegmentPresentationTimeline(streamLabel, segmentId, addAST));

                    state.getNextDownload().setDuration(fragmentDuration);

                    porting::shared_ptr<SegmentParserBase> segmentParserDecrypt =
                        SegmentParserBase::factory(
                            m_fileParser->getSegmentPayloadType(streamLabel),
                            initSegment,
                            *m_streamState[streamType].getSegmentParserDecryptPersistData(),
                            static_cast<uint32_t>(segmentId),
                            m_segmenterProvider.getSplitter(),
                            false,
                            m_currentTrickModeState,
                            audioBatching);

                    if((!m_partialFragment.empty()) && (m_downloadMode == PARTIAL_DOWNLOAD_LAST_FRAGMENT)) {
                        IsoBmffSegmentParser *isoSegParserDecrypt = reinterpret_cast<IsoBmffSegmentParser *>(segmentParserDecrypt.get());
                        iso14496_12::IsoBmffFragment &bmffFragmentDecrypt = isoSegParserDecrypt->getFrag();
                        for(Fragment::const_iterator f = m_partialFragment.begin(); f != m_partialFragment.end(); ++f) {
                                bmffFragmentDecrypt.addBuffer(f->data, f->dataByteCount);
                        }
                    }

                    state.resetDownloadableSegmentDecrypt(
                        new DownloadableSegment(getSegmentCount(), state.getNextDownload().getUriDetails(), manifestUri, segmentId,
                            streamLabel, bitrate, segmentParserDecrypt, decryptionKey, streamType, discontinuity, PesID, isIFrame)
                        );
                    state.getDownloadableSegmentDecrypt()->setSegmentDurationMs(fragmentDuration, DownloadableSegment::PrescribedDuration);
                    state.getDownloadableSegmentDecrypt()->populateChunkInfo(UtcTimeInstant(), fragmentDuration, bitrate,horizontalRes,verticalRes);
                    state.getDownloadableSegmentDecrypt()->setSegmentStartTime(m_fileParser->getSegmentStartTime(streamLabel,segmentId));
                    state.getDownloadableSegmentDecrypt()->setPeriodIdForThisSegment(currentPeriod);
                    state.getDownloadableSegmentDecrypt()->setSegmentPresentationTimeline(m_fileParser->getSegmentPresentationTimeline(streamLabel, segmentId, addAST));

                    // force disable timeout to step up a bitrate, getSegmentAvailability() > 1
                    getSegmentCount()->setMaxAvailable(LIVE_MAX_CHUNK_USAGE);

                    // set downloadedChunkBitrate
                    if (streamType == ABR_STREAM_VIDEO) {
                        porting::shared_ptr<Chunk> chunk = makeLabelledBitrateUpdateChunk(m_streamState[streamType].getDownloadableSegment()->getLabelledBitrateAsBitsPerSecond());
                        m_deliveryQueue.publish(chunk);
                    }
                }

                downloadingLog = "Downloading " + porting::lexical_cast<porting::string>(segmentId) + " @ " + streamLabel +
                    " via " + static_cast<const porting::string&>(state.getNextDownload().getUriDetails().getAbsoluteUri());

                UniqueIdString = formatUniqueIdString(segmentPosition, streamLabel, segmentId, decryptionKey->m_keyUri.getFileName());

                // Now the first non-init segment will be downloaded
                m_downloadAfterFreshPlaylist.insert(streamType);
            }

            // FIXME: not sure the below line stands up to scrutiny for live...
            if(!state.getNextDownload().getUriDetails().getAbsoluteUri().empty()) {
                if(!downloadingLog.empty()) {
                    LOG_MESSAGE(downloadingLog);
                    LOG_LOW("Phantom = " + porting::lexical_cast<porting::string>(state.getNextDownload().isPhantom())
                            + " for " + porting::lexical_cast<porting::string>(segmentId) + " @ " + streamLabel);
                }
                // restore count of retries if next segment is a retry
                state.getNextDownload().restoreCountOfRetries(state.getCurrentDownload());
                PreprocessInfo preprocessInfo =  state.getNextDownload().getPreprocessInfo();
                preprocessInfo.setReferencePts(0); // force a reference PTS to disable parsing for PTS values
                if (state.getNextDownload().isPhantom()) {
                    if (m_streamState[streamType].getNextDownloadTask()) {
                        m_streamState[streamType].getNextDownloadTask()->cancel();
                    }
                    m_streamState[streamType].getNextDownloadTask().reset();
                    m_streamState[streamType].setDownloadInProgress();
                } else if (requestDelay == 0) {
                    if (m_streamState[streamType].getNextDownloadTask()) {
                        m_streamState[streamType].getNextDownloadTask()->cancel();
                    }
                    m_streamState[streamType].getNextDownloadTask().reset();
                    m_streamState[streamType].setDownloadInProgress();
                    m_fragmentRequester.beginFragmentTransfer(StreamTypeToMemoryPoolType(streamType), state.getNextDownload().getUriDetails(), m_baseUrl, getFragmentProgressNotifier(streamType), preprocessInfo, UniqueIdString);
                    if (ABR_STREAM_VIDEO == streamType && m_streamState[streamType].getDownloadableSegment()) {
                        m_bitrateOfLastVideoSegmentTriedToDownload = m_streamState[streamType].getDownloadableSegment()->getLabelledBitrateAsBitsPerSecond();
                    }

                    if (ABR_ASSET_TYPE_LIVE == m_fileParser->getAssetType() &&
                        m_playlistReloadedWhileInResyncMode &&
                        ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_currentDeliveryMode) {

                        DurationMs livePosition = 0;
                        unsigned long sequenceNoAtlivePoint = 0;
                        if (m_fileParser->getLivePosition(m_currentPlaylists[ABR_STREAM_VIDEO], livePosition, m_bandwidthPolicy, &sequenceNoAtlivePoint) &&
                            m_firstVideoSegmentDeliveredAfterResync != -1 &&
                            m_firstVideoSegmentDeliveredAfterResync <= static_cast<long>(sequenceNoAtlivePoint)) {
                            // Now that we are at the live point, we can let the bridge change the delivery mode
                            // of all the listeners including the deliverer that we're interested in.
                            // Then the deliverer will start sending streamingReady callbacks again.
                            m_callbacks.changeDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING);
                        }
                    }
                } else {
                    m_streamState[streamType].setDownloadInProgress();
                    m_streamState[streamType].setNextDownloadTask(m_fragmentRequester.deferredFragmentTransfer(StreamTypeToMemoryPoolType(streamType), state.getNextDownload().getUriDetails(), m_baseUrl, getFragmentProgressNotifier(streamType), preprocessInfo, requestDelay, UniqueIdString));
                }
                state.setCurrentDownload(state.getNextDownload()); // Now the 'current' download is new.
                if (state.getCurrentDownload().isPhantom()) {
                    HttpHandleWrapper::Ptr handle; // Unused in DashProtocol's fragmentTransferFailed.
                    LOG_LOW("Failing transfer of " + to_string(streamType) + ", chunk # " + porting::lexical_cast<porting::string>(state.getCurrentDownload().getSegmentId()));
                    fragmentTransferFailed(currentTime, handle, ABR_ASYNC_RESULT_CANCELLED, 404, streamType, false);
                }
                return true;
            } else {
                LOG_MESSAGE("At end " + streamLabel);
                m_slot.reachedEnd(streamType);
                return false;
            }
        } else {
            LOG_LOW("Not starting a fragment transfer because we are cancelling.");
            return false;
        }
    }

    void DashProtocol::fragmentTransferStarting(const AbsoluteTimeValue arrivedTime, const ABR_STREAM_TYPE streamType) {
        // If we're starting a VIDEO fragment and it's not an INIT or INDEX segment then we'll tell
        // bandwidth policy so that it can track the inter-request times for the PANDA
        m_streamDownloadStartTime[streamType] = arrivedTime;
        if ((streamType == ABR_STREAM_VIDEO) &&
                (m_streamState[streamType].getCurrentDownload().getSegmentType() == PerTypeState::DashSegmentDetails::MediaSegment)){
            (void) m_bandwidthPolicy.startingSegmentDownload();
        }
    }

    bool DashProtocol::storeInDeliverySlot(const HttpHandleWrapper::Ptr& handle,
        const Fragment& fragment,
        const ABR_STREAM_TYPE streamType,
        const AbsoluteTimeValue completionTime,
        const bool missingData,
        const bool nextSegmentFromDifferentPeriod)
    {
        porting::shared_ptr<DownloadableSegment> downloadableSegment = m_streamState[streamType].getDownloadableSegment();
        bool moreRoomInSlot = false;
        DurationMs duration = 0;
        downloadableSegment->getSegmentDurationMs(duration);
        if (streamType == ABR_STREAM_AUDIO) {
            duration /= static_cast<DurationMs>(m_selectedAudioStreams.size());
        } else if (streamType == ABR_STREAM_SUBTITLE) {
            duration /= static_cast<DurationMs>(m_selectedSubtitleStreams.size());
        }
        if (!missingData) {
            m_streamState[streamType].getDownloadableSegmentDecrypt().reset();
            const bool hasPts = downloadableSegment->hasValidSegmentReferencePts();

            switch(streamType)
            {
            case ABR_STREAM_VIDEO:
            case ABR_STREAM_AUDIO:
                LOG_MESSAGE("Storing " + getSegmentPath(streamType));
                moreRoomInSlot = m_slot.addToSlot(StreamTypeToMemoryPoolType(streamType), duration, downloadableSegment, streamType, handle, fragment, nextSegmentFromDifferentPeriod);
                break;
            case ABR_STREAM_SUBTITLE:
                if(hasPts) {
                    LOG_MESSAGE("Storing with PTS for " + getSegmentPath(streamType));
                } else {
                    LOG_MESSAGE("Storing without PTS for " + getSegmentPath(streamType));
                }
                moreRoomInSlot = m_slot.addToSlot(SubtitleMemoryPool, duration, downloadableSegment, streamType, handle, fragment, nextSegmentFromDifferentPeriod);
                break;
            default:
                LOG_ERROR("Unknown stream type - dropping data");
                handle->freeFragmentReverse(fragment);
                break;
            }
        } else {
            if ( m_sessionConfig._sessionType == ABR_SESSION_TYPE_NRTRECORDING ) {
                LOG_MESSAGE("Storing MISSING entry for fragment " + getSegmentPath(streamType) + " in NRTRECORDING session as data was discarded during download and (should have been) cached externally");
            }
            moreRoomInSlot = m_slot.addMissingSegmentToSlot(streamType, duration, downloadableSegment, nextSegmentFromDifferentPeriod);
        }
        return moreRoomInSlot;
    }

    bool DashProtocol::canNextSlotBeCompletedWithCurrentManifest() {
        bool canCompleteSlot = true;
        if(isDynamicallyUpdating() && m_slot.hasBeenDelivered()) {
            porting::uint64_t videoSegment;
            if(needReloadToGetNextFragment(ABR_STREAM_VIDEO, videoSegment)) {
                canCompleteSlot = false;
            } else {
                DurationMs nextSlotDuration = m_fileParser->getSegmentDuration(m_currentPlaylists[ABR_STREAM_VIDEO], static_cast<unsigned long>(videoSegment));
                DurationMs audioDurationRequired = m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, nextSlotDuration);
                DurationMs subtitleDurationRequired = m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, nextSlotDuration);
                if (canCompleteSlot) {
                    porting::uint64_t audioSegment;
                    if(needReloadToGetNextFragment(ABR_STREAM_AUDIO, audioSegment)) {
                        canCompleteSlot = false;
                    } else {
                        while(canCompleteSlot && audioDurationRequired > 0) {
                            DurationMs nextAudioDuration = m_fileParser->getSegmentDuration(m_currentPlaylists[ABR_STREAM_AUDIO], static_cast<unsigned long>(audioSegment));
                            if(nextAudioDuration == 0) {
                                canCompleteSlot = false;
                            }
                            audioDurationRequired -= nextAudioDuration;
                            ++audioSegment;
                        }
                    }
                }
                if (canCompleteSlot) {
                    porting::uint64_t subtitleSegment;
                    if(needReloadToGetNextFragment(ABR_STREAM_SUBTITLE, subtitleSegment)) {
                        canCompleteSlot = false;
                    } else if(!m_slot.inSubtitlesCatchup()) {
                        while(canCompleteSlot && subtitleDurationRequired > 0) {
                            DurationMs nextSubtitleDuration = m_fileParser->getSegmentDuration(m_currentPlaylists[ABR_STREAM_SUBTITLE], static_cast<unsigned long>(subtitleSegment));
                            if(nextSubtitleDuration == 0) {
                                canCompleteSlot = false;
                            }
                            subtitleDurationRequired -= nextSubtitleDuration;
                            ++subtitleSegment;
                        }
                    } else {
                        // carry on to next slot to get out of subtitles catchup mode
                    }
                }
            }
        }
        // Advances in starOrDelaySlot when this is function is used
        // to time MPD reloads
        if (canCompleteSlot) m_ootMpdReloadDelay.reset();

        return canCompleteSlot;
        // do we have the next video segment information - yes/no
        // if no, can't complete slot without reload
        // how much audio or subtitle data do we need to fill slot, given video duration X ?
        // do we have all the audio or subtitle segment information needed to fill the next slot - yes/no
        // if no, can't complete slot without reload
    }

    DurationMs DashProtocol::timeToManifestReload(const AbsoluteTimeValue now) {
        DurationMs timeUntilNextReload = porting::numeric_limits<DurationMs>::max();
        const DurationMs timeSinceLastManifestReload = now - m_manifestLastReloadTime;
        DurationMs specifiedUpdatePeriod = m_fileParser->getMinimumUpdatePeriod(m_currentPlaylists[ABR_STREAM_VIDEO], (ABR_ASSET_TYPE_LIVE != m_sessionConfig._assetTypeHint));
        DurationMs updatePeriod = specifiedUpdatePeriod;

        if(updatePeriod > 0) {
            DurationMs drift = 0;
            const porting::uint64_t pubTime = m_fileParser->getPublishTime();
            DurationMs deltaPubTime = m_fileParser->getEpochTimeElapsedSinceMpdPublishTime();
            // Range to try lock on to is:             0.....:......:....MUP
            // Target band 1s wide, starts at 1 to 2s        |<-1s->|
            const DurationMs targetDeltaMin = llabs(m_prnState.m_mpdRefreshSlackTargetMs);
            const DurationMs targetDeltaMax = targetDeltaMin + 1000; // Keep targetDeltaMax > targetDeltaMin.

            // Nudge towards bringing the refresh within the [pubTime+targetDeltaMin, pubTime+targetDeltaMax] region.
            // Only when the publish time is behind the current-time/'now' by more than second 
            // or if its ahead (future, due to various errors accumulating). Can get
            // locked up at around deltaPubTime ~ (updatePeriod - 500ms)
            if (deltaPubTime > targetDeltaMax) {
                if ((timeSinceLastManifestReload > 0) && ((updatePeriod - timeSinceLastManifestReload) > 500)) {
                    drift = -500;
                } // else already scheduled tight.
            } else if ((deltaPubTime >= 0) && (deltaPubTime < targetDeltaMin)) {
                drift = 250; // Too close to publish time, nudge forward to within [targetDeltaMin, targetDeltaMax]
            } else if (deltaPubTime < 0) {
                // Negative usually appears when DashMPD uses system time since the parsed response
                // time is unusable (bad or before pub time), avoid any sudden moves, except 'slowing' down a bit.
                drift = 500;
            } else {
                // Too far in the future or in the right region. Smile and wave.
            }

            // Avoid the dance in some of the weird cases - no Publish time, minUpdatePeriod too short (~4 seconds or less).
            if (((targetDeltaMax + 1000) < specifiedUpdatePeriod) && (pubTime > 0)) {
                updatePeriod += drift;
            }

            const bool reloadNeededNow = (timeSinceLastManifestReload >= updatePeriod);
            timeUntilNextReload = (reloadNeededNow ? 0 : (updatePeriod - timeSinceLastManifestReload));
            LOG_MESSAGE("timeToManifestReload: MPD time since last reload=" + porting::lexical_cast<porting::string>(timeSinceLastManifestReload)
                        +"ms, time until next reload=" + porting::lexical_cast<porting::string>(timeUntilNextReload)
                        +" prescribed mup (ms)=" + porting::lexical_cast<porting::string>(specifiedUpdatePeriod)
                        +" modified update period (ms)="+porting::lexical_cast<porting::string>(updatePeriod)
                        +" target band (ms)=["+porting::lexical_cast<porting::string>(targetDeltaMin)
                        +", " + porting::lexical_cast<porting::string>(targetDeltaMax)
                        +"], drift (ms)="+porting::lexical_cast<porting::string>(drift)
                        +" deltaPubTime=" + porting::lexical_cast<porting::string>(deltaPubTime));
        } else {
            LOG_MESSAGE("MPD time since last reload=" + porting::lexical_cast<porting::string>(timeSinceLastManifestReload) +"ms");
        }
        return timeUntilNextReload;
    }

    DurationMs DashProtocol::getMPDOotReloadBufferLevelLowMark(DurationMs timeUntilNextReload)
    {
        DurationMs lowMark = 0;
        DurationMs lowmarkWithSegDurPct = 0;
        const DurationMs minBufferTime = m_fileParser->getMinBufferTime();
        DurationMs segmentDuration = static_cast<DurationMs>(m_streamState[ABR_STREAM_VIDEO].getCurrentDownload().getDuration());

        if((m_sessionConfig._quirks._dashMpdOotReloadBufLowThresholdInMs > 0) ||
            (m_sessionConfig._quirks._dashMpdOotReloadBufLowThresholdInSegDurPercent > 0)) {
            
            lowmarkWithSegDurPct = ((static_cast<DurationMs>(m_sessionConfig._quirks._dashMpdOotReloadBufLowThresholdInSegDurPercent) * segmentDuration) / 100);

            /**
             * If the buffer level after next reload will be less than the configured threshold,
             * then trigger quicker out of turn reload.
             */
            lowMark = static_cast<DurationMs>(porting::max<DurationMs>(
                            m_sessionConfig._quirks._dashMpdOotReloadBufLowThresholdInMs,
                            lowmarkWithSegDurPct)) + timeUntilNextReload;

        }
        else {
            lowMark = minBufferTime;
        }

        LOG_LOW("OotReloadBufferLevelLowMark: lowMark ="
            + porting::lexical_cast<porting::string>(lowMark)
            + ",  BufLowThresholdInMs= "
            + porting::lexical_cast<porting::string>(m_sessionConfig._quirks._dashMpdOotReloadBufLowThresholdInMs)
            + ",  BufLowThresholdInPct= "
            + porting::lexical_cast<porting::string>(lowmarkWithSegDurPct)
            + ", MinBufferTime ="
            + porting::lexical_cast<porting::string>(minBufferTime)
            + ", timeUntilNextReload ="
            + porting::lexical_cast<porting::string>(timeUntilNextReload));

        return lowMark;
    }
    bool DashProtocol::scheduleMpdReloadOrNetworkOffTime(const AbsoluteTimeValue now,
                                         bool manifestDownloadFailed,
                                         const DurationMs bufferLevel,
                                         const DurationMs bufferLimit,
                                         const DurationMs timeSinceLastSlotDelivery) {
        LOG_MESSAGE("scheduleMpdReloadOrNetworkOffTime: " + porting::lexical_cast<porting::string>(now));

        DurationMs timeUntilNextReload = timeToManifestReload(now);
        DurationMs networkOffDelay = 0;
        bool scheduled = false;

        // Criteria ladder for planning on the reload.
        // Live and Growing VOD
        if (isDynamicallyUpdating()) {
            const DurationMs segmentLengthMs = m_fileParser->getSegmentLengthMs(m_currentPlaylists[ABR_STREAM_VIDEO]);
            DurationMs updatePeriod = m_fileParser->getMinimumUpdatePeriod(m_currentPlaylists[ABR_STREAM_VIDEO], (ABR_ASSET_TYPE_LIVE != m_sessionConfig._assetTypeHint));
            if (updatePeriod <= 0) {
                updatePeriod = porting::numeric_limits<DurationMs>::max();
            }
            const DurationMs mpdReloadSlack = updatePeriod / 10;

            if (timeUntilNextReload == 0) {
                timeUntilNextReload = manifestDownloadFailed ? MILLISECONDS_IN_SECOND : 0;
                scheduled = true;
            } else if (isTrickModeActive()) {
                if (needReloadToGetNextFragment(ABR_STREAM_VIDEO, m_streamState[ABR_STREAM_VIDEO].getNextDownload().getSegmentId())) {
                    scheduled = true;
                }
            } else if (!canNextSlotBeCompletedWithCurrentManifest()) {
                // TODO: Update or Remove this later - change is made 'under duress'.
                // Stuff competing with buffer level = this delay (+/- fuzz) + mpd download time + segment download time (+/- fuzz)

                DurationMs lowMark = getMPDOotReloadBufferLevelLowMark(timeUntilNextReload);

                DurationMs outOfTurnReloadTime = timeUntilNextReload;

                if (bufferLevel < lowMark) {
                    outOfTurnReloadTime = porting::min<DurationMs>(timeUntilNextReload, m_ootMpdReloadDelay());
                    LOG_MILESTONE("Triggering Out of Turn Reload: bufferLevel (cur/lowmark) = "
                            + porting::lexical_cast<porting::string>(bufferLevel)
                            + "/" + porting::lexical_cast<porting::string>(lowMark) + ", time to reload (oot/original) ="
                            + porting::lexical_cast<porting::string>(outOfTurnReloadTime) + "/"
                            + porting::lexical_cast<porting::string>(timeUntilNextReload));
                }
                timeUntilNextReload = outOfTurnReloadTime;
                scheduled = true;
            } else if (timeUntilNextReload < mpdReloadSlack && bufferLevel > updatePeriod) {
                scheduled = true;
            } else if ((ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_currentDeliveryMode) && (bufferLevel >= bufferLimit)) {
                scheduled = true;
            } else if ((ABR_DELIVERY_MODE_PAUSED == m_currentDeliveryMode) && (bufferLevel >= segmentLengthMs)) {
                // Note: Waiting for buffer to fill up to target buffer level in case of VOD and growing VOD while paused
                // appears to result in the download buffers getting full (unless the target buffer level has been selected to
                // be below media duration provided by the biggest sized segments anticipated filling the download
                // buffers to the brim). So currently its (level to do MPD reload but no slot) been set to one typical
                // segment's duration.
                scheduled = true;
            }
        }

        // Critieria ladder for possible avoidance of start of slot after we've run through clear need for MPD reloads
        // (by itself, not as alternative to starting slot).
        if (!scheduled) {
            if (m_bandwidthPolicy.isStrategyPandaAlgorithm()) {
                // PANDA
                if (timeSinceLastSlotDelivery < m_minGapBetweenSlots) {
                    networkOffDelay = m_minGapBetweenSlots - timeSinceLastSlotDelivery;
                    LOG_MESSAGE("Target Gap is " + porting::lexical_cast<porting::string>(m_minGapBetweenSlots) +
                        "ms, but only " + porting::lexical_cast<porting::string>(timeSinceLastSlotDelivery) +
                        "ms have elapsed, delaying next download slot for " + porting::lexical_cast<porting::string>(networkOffDelay) + "ms");
                    if (networkOffDelay >= timeUntilNextReload) { // VOD Has huge timeUntilNextReload
                        scheduled = true;
                        networkOffDelay = 0;
                    }
                }
            } else if (bufferLevel > bufferLimit) {
                // Not PANDA: Buffer larger than (30?) bufferLimit seconds
                // delay 500ms longer than necessary to try to drop under buffer limit
                networkOffDelay = bufferLevel - bufferLimit + 500;
                LOG_MESSAGE("Buffer level is " + porting::lexical_cast<porting::string>(bufferLevel) +
                    "ms, delaying next download slot for " + porting::lexical_cast<porting::string>(networkOffDelay) + "ms"
                    + ((m_bandwidthPolicy.getMaximumDelayWithoutTimeout() < networkOffDelay) ? ", this might cause a lower bitrate to be chosen!" : ""));
                if (networkOffDelay >= timeUntilNextReload) { // VOD Has huge timeUntilNextReload
                    scheduled = true;
                    networkOffDelay = 0;
                }
            }
        }

        // Action: Either network delay or manifest reload.
        if (networkOffDelay > 0) {
            // event that results in startSlot() being called in a little while
            porting::shared_ptr<ENetworkOffPeriod> event(new ENetworkOffPeriod());
            m_pendingNetworkOffPeriod = m_eventQueue.queueDelayedEvent(networkOffDelay, event);
        }

        if (scheduled) {
            reloadPlaylist(now, timeUntilNextReload);
        }

        // One of the above 'actions' indicate startOrDelaySlot need not 'start' slot, we've 'delayed' it.
        return (scheduled || (networkOffDelay > 0));
    }

    void DashProtocol::startOrDelaySlot(const AbsoluteTimeValue now, bool manifestDownloadFailed) {
        LOG_MESSAGE("startOrDelaySlot: " + porting::lexical_cast<porting::string>(now));

        // prefer to reload instead of starting a download if we should reload within this slack period, otherwise the segment downloads will delay the regular reload
        const DurationMs timeSinceLastSlotDelivery = porting::max<DurationMs>(0, saturating_cast<DurationMs>(now - m_timeAtStartOfSlot));
        const DurationMs minBufferTime = m_fileParser->getMinBufferTime();
        const DurationMs bufferLevel = m_bandwidthPolicy.getBufferDuration();

        DurationMs bufferLimit = static_cast<DurationMs>(m_sessionConfig._selection._transitionPoints._maxBufferMs);

        if ((ABR_ASSET_TYPE_LIVE == m_fileParser->getAssetType()) && (ABR_ASSET_TYPE_LIVE == m_sessionConfig._assetTypeHint)
            && (m_fileParser->getSuggestedPresentationDelay())) {
            // In case regular LIVE (sliding window) with *some* MPD@suggestedPresentationdelay signalled,
            // set the target level to SPD + minBufferTime (dont ask).
            bufferLimit = m_fileParser->getSuggestedPresentationDelay() + minBufferTime;
        }

        if (m_reloadInProgress) {
            if (m_slot.inSubtitlesCatchup() && !m_slot.hasBeenDelivered()) {
                LOG_ASSERT_ALWAYS("Broken - not starting slot due to reload already in progress but also in subtitles catchup")
            } else {
                LOG_MESSAGE("Not starting slot as waiting for manifest reload");
            }
            return;
        }

        if (m_state.isCancelling()) {
            LOG_LOW("Not starting slot as cancelling");
            return;
        }

        // Check and act for delays from manifest reload or network off time.
        if (!scheduleMpdReloadOrNetworkOffTime(now, manifestDownloadFailed, bufferLevel, bufferLimit, timeSinceLastSlotDelivery)) {
            // No 'delay'-s introduced.
            if (isTrickModeActive()) {
                if (hasNextFragmentToDownload(ABR_STREAM_VIDEO, m_streamState[ABR_STREAM_VIDEO].getNextDownload().getSegmentId())) {
                    // do another download.
                    startNextFragmentDownload(ABR_STREAM_VIDEO, now, m_streamState[ABR_STREAM_VIDEO].getNextDownload().getSegmentId());
                }
            } else {
                /// FIXME: if the buffer level is not falling, don't start the slot,
                /// - Part of the above FIXME is done in scheduleMpdReload() by way of continuing manifest reloads while in PAUSE
                if (m_bandwidthPolicy.isStrategyPandaAlgorithm()) {
                    // PANDA
                    if(timeSinceLastSlotDelivery >= m_minGapBetweenSlots) {
                        LOG_LOW("Target Gap is " + porting::lexical_cast<porting::string>(m_minGapBetweenSlots) +
                            "ms, but "  + porting::lexical_cast<porting::string>(timeSinceLastSlotDelivery) +
                            "ms have elapsed");
                        startSlot(now);
                    }
                } else {
                    // Not-PANDA
                    if (bufferLevel <= bufferLimit) {
                        // Buffer too low
                        startSlot(now);
                    }
                }
            }
        }
    }

    void DashProtocol::reloadPlaylist(const AbsoluteTimeValue now, const DurationMs delay) {
        IDocumentRequesterProgressNotificator* notifier = getDocumentProgressNotifier(ABR_STREAM_VIDEO);
        if(notifier != NULL) {
            const porting::vector<porting::string>& urls = m_fileParser->getManifestRefreshUrls();
            if (!urls.empty()) {
                m_baseUrl = Uri(UriCombine::concatenateURIs(m_baseUrl.toString(), urls.back()));
            }
            UriPair source = make_pair(m_baseUrl, m_baseUrl);
            m_reloadInProgress = true;
            if(delay <= 0) {
                // reload now
                LOG_MESSAGE("Requesting manifest reload");
                m_documentRequester.reloadPlaylist(VideoMemoryPool, source, m_baseUrl, notifier);
            } else {
                // get reload time
                LOG_MESSAGE("Requesting delayed manifest reload in " + porting::lexical_cast<porting::string>(delay) + "ms");
                // reload in future
                // store pending task
                m_pendingReloadTask = m_documentRequester.delayReloadPlaylist(VideoMemoryPool, now + delay, source, m_baseUrl, notifier);
                // when cancelled, cancel reload task
            }
        } else {
            LOG_ERROR("Unknown stream type - not reloading playlist");
        }
    }

    void DashProtocol::streamingFragmentTransferComplete(const AbsoluteTimeValue arrivedTime,
        const HttpHandleWrapper::Ptr& handle,
        const Fragment& fragment,
        const ABR_STREAM_TYPE streamType,
        const bool missingData)
    {
        bool nextSegmentFromDifferentPeriod = isTheNextSegmentFromDifferentPeriod(streamType);
        bool moreRoomInSlot = storeInDeliverySlot(handle, fragment, streamType, arrivedTime, missingData, nextSegmentFromDifferentPeriod);

        if(!moreRoomInSlot) {
            // Can't put more from this stream in the slot
            if(m_slot.slotFull()) {
                if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_currentDeliveryMode &&
                    -1 == m_firstVideoSegmentDeliveredAfterResync &&
                    m_slot.missingSegmentExistsInSlot()) {

                    m_slot.flush();
                    LOG_LOW("Flush the slot with missing segment instead of delivering it while at re-sync delivery mode");
                }
                else {
                    deliver();
                }
                // Gap requested by PANDA between download starts, non-PANDA BandwidthPolicy sets this to 0
                DurationMs minGapBetweenSlots = 0;
                if(makeBitrateDecision(&minGapBetweenSlots)) {
                    // selected variant has been changed, use the subchannel label
                    m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
                }

                if (!isEndSlot()) {
                    m_minGapBetweenSlots = minGapBetweenSlots;
                    startOrDelaySlot(arrivedTime);
                } else {
                    postEndOfStreamIfAtEnd();
                }
            } else {
                // wait for other downloads to fill slot
            }
        } else {
            // Can put some more from this stream in the slot
            porting::uint64_t segmentId = INVALID_SEGMENT;
            bool startedNextFragmentDownload= false;
            if (hasNextFragmentToDownload(streamType, segmentId)) {
                startedNextFragmentDownload = startNextFragmentDownload(streamType, arrivedTime, segmentId);
                LOG_LOW("startNextFragmentDownload(" + to_string(streamType) + ", " +
                        porting::lexical_cast<porting::string>(arrivedTime) + ", " +
                        porting::lexical_cast<porting::string>(segmentId) +
                        ") = " + porting::lexical_cast<porting::string>(startedNextFragmentDownload));
            }

            if (!startedNextFragmentDownload && !m_state.isCancelling()) {
                // no more to download, check for end of stream
                if(m_slot.slotFull()) {
                    if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_currentDeliveryMode &&
                        -1 == m_firstVideoSegmentDeliveredAfterResync &&
                        m_slot.missingSegmentExistsInSlot()) {

                        m_slot.flush();
                        LOG_LOW("Flush the slot with missing segment instead of delivering it while at re-sync delivery mode");
                    }
                    else {
                        deliver();
                    }
                    if(!isEndSlot()) {
                        m_minGapBetweenSlots = 0;
                        // This will mark the slot as complete, which means it can then be delivered followed by an EOS notification
                        startOrDelaySlot(arrivedTime);
                    } else {
                        postEndOfStreamIfAtEnd();
                    }
                } else {
                    postEndOfStreamIfAtEnd(); // post an end of stream notification, if needed
                }
            }
        }
    }

    void DashProtocol::populateDownloadedSegmentStatus(ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo, const int statusCode, const ABR_STREAM_TYPE streamType, int mediaSegment) {
        memset(downloadStatusInfo, 0, sizeof(ABR_DOWNLOADED_SEGMENT_STATUS)); // we can only populate some values in DASH, so make sure everything else is empty.

        porting::string segmentUrl = static_cast<const porting::string&>(m_streamState[streamType].getCurrentDownload().getUriDetails().getAbsoluteUri());
        if (segmentUrl.size() >= ABR_SEGMENT_INFO_URL_BUFFER_SIZE) {
            LOG_ERROR("Cannot copy full length of segment url to ABR_DOWNLOADED_SEGMENT_STATUS structure - the url is too long and will be cropped.");
            strncpy(downloadStatusInfo->_segmentURL, segmentUrl.c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE-1);
            downloadStatusInfo->_segmentURL[ABR_SEGMENT_INFO_URL_BUFFER_SIZE-1] = 0;
        } else {
            strncpy(downloadStatusInfo->_segmentURL, segmentUrl.c_str(), segmentUrl.size());
            downloadStatusInfo->_segmentURL[segmentUrl.size()] = 0;
        }

        porting::string manifestUri = m_baseUrl.toString();
        if (manifestUri.size() >= ABR_SEGMENT_INFO_URL_BUFFER_SIZE) {
            LOG_ERROR("Cannot copy full length of manifest uri to ABR_DOWNLOADED_SEGMENT_STATUS structure - the uri is too long and will be cropped.");
            strncpy(downloadStatusInfo->_manifestUri, manifestUri.c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE-1);
            downloadStatusInfo->_manifestUri[ABR_SEGMENT_INFO_URL_BUFFER_SIZE-1] = 0;
        } else {
            strncpy(downloadStatusInfo->_manifestUri, manifestUri.c_str(), manifestUri.size());
            downloadStatusInfo->_manifestUri[manifestUri.size()] = 0;
        }
        // mediaSegment: 1 = Media, 0 = Init
        if (mediaSegment == 1) {
            // Media segment, set segment details
            downloadStatusInfo->_sequenceNumber = static_cast<unsigned int>(m_streamState[streamType].getCurrentDownload().getSegmentId());
            downloadStatusInfo->_segmentDuration = static_cast<unsigned long>(m_streamState[streamType].getCurrentDownload().getDuration());
            downloadStatusInfo->_segmentSize = m_bandwidthPolicy.getCurrentBitrateEstimatedSegmentSizeBytes();
        } else {
            // Init or Index segment, no sequence number or duration to use
        }
        if (m_streamState[streamType].getDownloadableSegment().get()) {
            downloadStatusInfo->_bitrate = m_streamState[streamType].getDownloadableSegment()->getSegmentInfo()._bitrate;
        }
        downloadStatusInfo->_statusCode = statusCode;
        downloadStatusInfo->_streamType = streamType;
        downloadStatusInfo->_mediaSegment = mediaSegment;
        downloadStatusInfo->_countOfRetriesSoFar = m_streamState[streamType].getCurrentDownload().getCountOfRetries();
    }

    void DashProtocol::fragmentTransferComplete(const AbsoluteTimeValue arrivedTime,
        const HttpHandleWrapper::Ptr& handle,
        const Fragment& fragment,
        const ABR_STREAM_TYPE streamType,
        const BitsPerSecond transferRate,
        const BitsPerSecond xBitrate,
        const Padding& padding,
        crypt::InitializationVector ivOverride,
        bool httpDiscontinuityRaised)
    {
        PerTypeState& state = m_streamState[streamType];
        porting::string& streamLabel = m_currentPlaylists[streamType];
        bool forward = m_currentTrickModeState.m_trickModeSpeedDirection > 0;
        state.setDownloadInProgress(false);

        size_t downloadSize = 0;
        for(Fragment::const_iterator f = fragment.begin(); f != fragment.end(); ++f) {
            downloadSize += f->dataByteCount;
        }
        m_totalDownloadSize += downloadSize;

        if (streamType == ABR_STREAM_VIDEO) {
            m_bandwidthPolicy.finishedSegmentDownload();
        }
        DurationMs downloadElapsedTime = arrivedTime - m_streamDownloadStartTime[streamType];
        porting::shared_ptr<Chunk> chunk = makeDownloadElapsedTimePerStreamChunk(streamType, downloadElapsedTime);
        m_deliveryQueue.publish(chunk);

        if (state.getDownloadableSegmentDecrypt().get() != NULL) {
            IsoBmffSegmentParser* isoSegParser = reinterpret_cast<IsoBmffSegmentParser*>(state.getDownloadableSegmentDecrypt()->getSegmentParser().get());
            if (isoSegParser != NULL) {
                // make sure we record any incremental parsing as complete so it will not be revert if the next request fails
                isoSegParser->finaliseIncremental();
            }
        }

        switch(state.getCurrentDownload().getSegmentType()) {
        case PerTypeState::DashSegmentDetails::IndexSegment:
            {
                if (streamLabel != state.getCurrentDownload().getLabel()) {
                    LOG_MESSAGE("streamType " + porting::lexical_cast<porting::string>(streamType) +
                            " label changed from \"" + state.getCurrentDownload().getLabel() +
                            "\" to \"" + streamLabel +
                            "\" - Index mismatch so freeing index segment without processing")
                } else {
                    // store segment
                    porting::shared_ptr<porting::vector<char> > indexSegment(new porting::vector<char>());
                    indexSegment->reserve(downloadSize);
                    for(Fragment::const_iterator f = fragment.begin(); f != fragment.end(); ++f) {
                        size_t startPoint = indexSegment->size();
                        indexSegment->resize(startPoint + f->dataByteCount);
                        memcpy(&((*indexSegment)[startPoint]), f->data, f->dataByteCount);
                    }
                    m_bandwidthPolicy.notifyIndexSize(static_cast<int>(indexSegment->size()));
                    // Deliver the copied index segment to the target SegmentInfo
                    LOG_MESSAGE("Setting index segment for " + streamLabel);
                    bool indexProcessed = m_fileParser->setIndexSegment(streamLabel, indexSegment);
                    if(!indexProcessed) {
                        // setIndexSegment returns false when the indexSegment is invalid.
                        const ABR_STATUS sc = ABR_STATUS_POINTER_FILE_CORRUPT;
                        m_callbacks.handleStatusNotification(sc);

                        // ask host if we should retry

                        // The extended content retrieval callback hasn't been implemented for DASH.
                        // But the host may have provided it in place of the original so we better handle that.
                        porting::auto_ptr<ABR_DOWNLOADED_SEGMENT_STATUS> downloadedSegmentStatus(new ABR_DOWNLOADED_SEGMENT_STATUS);
                        populateDownloadedSegmentStatus(downloadedSegmentStatus.get(), 0, streamType, 0);
                        RETRIEVAL_ERROR_ACTION retryInstruction = m_callbacks.handleContentRetrievalErrorEx(sc, downloadedSegmentStatus.get());

                        if (retryInstruction == ABR_RETRIEVAL_ERROR_CALLBACK_UNSET) {
                            // call the un-extended version of the callback
                            retryInstruction = m_callbacks.handleContentRetrievalError(sc);
                        }

                        switch(retryInstruction)
                        {
                            case ABR_RETRY:
                                LOG_MILESTONE("Failed downloading index segment and application requested retry. Retrying download.");
                                m_streamState[streamType].getCurrentDownload().increaseCountOfRetries();
                                break;
                            case ABR_DONT_RETRY:
                            default:
                                LOG_MILESTONE("Failed downloading index segment and application didn't request retry. Waiting for channel change or seek.");
                                // go to seekable idle state
                                m_callbacks.goToIdleState(true, false);
                                m_state.cancelStarting();
                                break;
                        }
                    }
                }
                handle->freeFragmentReverse(fragment);
                if(!m_state.isCancelling() && !m_streamState[streamType].isCancellingToChangeTarget()) {
                    NextTaskAfterIndexDownload task = state.getNextTask();
                    state.setNextTask(NoTask);
                    switch (task)
                    {
                    case PositionPhase2:
                        if (hasNecessaryIndexSegments()) {
                            positionPhase2(arrivedTime);
                        }
                        break;
                    case StartSlot:
                        if (hasNecessaryIndexSegments()) {
                            startSlotPhase2(arrivedTime);
                        }
                        break;
                    case NoTask:
                    default:
                        // trigger more downloads for this type
                        startNextFragmentDownload(streamType, arrivedTime, state.getCurrentDownload().getSegmentId());
                        break;
                    }
                }
                break;
            }
        case PerTypeState::DashSegmentDetails::InitSegment:
            {
                // store segment
                porting::shared_ptr<porting::vector<char> > initSegment(new porting::vector<char>());
                initSegment->reserve(downloadSize);

                for(Fragment::const_iterator f = fragment.begin(); f != fragment.end(); ++f) {
                    size_t startPoint = initSegment->size();
                    initSegment->resize(startPoint + f->dataByteCount);
                    memcpy(&((*initSegment)[startPoint]), f->data, f->dataByteCount);
                }
                handle->freeFragmentReverse(fragment);
                //parse the init fragment for sanity check
                iso14496_12::IsoBmffFragment fragData;
                if (initSegment->size() > 0) {
                    fragData.addBuffer(reinterpret_cast<uint8_t*>(&((*initSegment)[0])), initSegment->size());
                }
                if (false == fragData.parseFragment())
                {
                    LOG_ERROR("[Init Segment] parsing init fragment failed");
                    porting::shared_ptr<EResetRedirection> resetRedirection(new EResetRedirection(m_streamState[streamType].getCurrentDownload().getUriDetails().getAbsoluteUri()));
                    m_eventQueue.queueEvent(resetRedirection);
                    fragmentTransferFailed(arrivedTime, handle, ABR_ASYNC_RESULT_SERVER_UNREACHABLE, 200, streamType);
                }
                else
                {
                    m_bandwidthPolicy.notifyInitSize(static_cast<int>(initSegment->size()));
                    InitSegment::InitSegmentEntry initSegmentEntry;
                    initSegmentEntry.labelledBitrate = state.getCurrentDownload().getLabel();
                    initSegmentEntry.lastUseTime = arrivedTime;
                    initSegmentEntry.initSegment = initSegment;
                    LOG_MESSAGE("[Init Segment] download init file success, cache it, bytes " +
                        porting::lexical_cast<porting::string>(
                        (initSegmentEntry.initSegment)->size()));
                    m_initSegmentCache.cache(state.getCurrentDownload().getUriDetails().getAbsoluteUri(), initSegmentEntry);
                    LOG_MESSAGE("[Init Segment] number entries " + porting::lexical_cast<porting::string>(m_initSegmentCache.count()));
                    // get next download uri
                    // start download
                    if(!m_state.isCancelling() && !m_streamState[streamType].isCancellingToChangeTarget()) {
                        // trigger more downloads for this type
                        startNextFragmentDownload(streamType, arrivedTime, state.getCurrentDownload().getSegmentId());
                    }

                }
                break;
            }
        case PerTypeState::DashSegmentDetails::MediaSegment:
            {
                if(m_downloadMode == NORMAL_DOWNLOAD) {
                    if( state.getDownloadableSegmentDecrypt().get() != NULL && downloadSize > 0 ) {
                        IsoBmffSegmentParser *isoSegParser = reinterpret_cast<IsoBmffSegmentParser*>(state.getDownloadableSegmentDecrypt()->getSegmentParser().get());
                        if( isoSegParser != NULL && isoSegParser->getSegmentPayloadType() == ISO_BMFF_BOX_PAYLOAD ) {
                            iso14496_12::IsoBmffFragment& bmffFragment = isoSegParser->getFrag();
                            if( bmffFragment.parseFragment() == false ) {
                                LOG_ERROR("Parsing of downloaded media segment has failed!");
                                handle->freeFragmentReverse(fragment);
                                porting::shared_ptr<EResetRedirection> resetRedirection(new EResetRedirection(m_streamState[streamType].getCurrentDownload().getUriDetails().getAbsoluteUri()));
                                m_eventQueue.queueEvent(resetRedirection);
                                fragmentTransferFailed(arrivedTime, handle, ABR_ASYNC_RESULT_SERVER_UNREACHABLE, 200, streamType);
                                return;
                            }
                            else
                            {
                                if (streamType == ABR_STREAM_VIDEO) {
                                    porting::shared_ptr<iso14496_12::DashTimedMetadata> timedMetaData = bmffFragment.getEmsgsAsDataRangeInfoList();;

                                    if (timedMetaData.get() != NULL && timedMetaData->m_dateRangeData.size() > 0) {
                                        m_streamState[streamType].getDownloadableSegment()->setDateRangeInfo(&timedMetaData->m_dateRangeData[0], timedMetaData->m_dateRangeData.size(), timedMetaData);
                                        logDateRangeInfo("Emsg",timedMetaData->m_dateRangeData);
                                    }
                                }
                            }
                        }
                    }
                }
                if(( m_flushOnlySubtitle  == true )&&(streamType == ABR_STREAM_SUBTITLE )) {
                    m_flushOnlySubtitle = false;
                    LOG_MESSAGE("Setting discontinuity for first segment post flush for subtitle");
                    state.getDownloadableSegment()->setFirstSegmentAfterInternalDiscontinuity();
                }
                if ((m_downloadMode == NORMAL_DOWNLOAD) && (m_fileParser->getDashTrickModeType() == ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS)) {
                    m_partialFragment.clear();
                } else if(m_downloadMode == NORMAL_DOWNLOAD) {
                    m_partialFragment.clear();
                    m_iframeDeliveryMarker = 0;
                    m_iframeHolder.clear();
                } else if(m_downloadMode == PARTIAL_DOWNLOAD_FIRST_FRAGMENT || m_downloadMode == PARTIAL_DOWNLOAD_IN_PROGRESS) {
                    if(m_downloadMode == PARTIAL_DOWNLOAD_FIRST_FRAGMENT) {
                        m_partialFragment.clear();
                    }
                    m_iFrameEntries.clear();
                    state.getNextDownload().setIFrameIndex(-1);
                    IsoBmffSegmentParser *isoSegParser = reinterpret_cast<IsoBmffSegmentParser *>(state.getDownloadableSegmentDecrypt()->getSegmentParser().get());
                    iso14496_12::IsoBmffFragment &bmffPartialFragment = isoSegParser->getFrag();
                    if( m_downloadMode == PARTIAL_DOWNLOAD_IN_PROGRESS ) {
                        if( bmffPartialFragment.parseFragment() == false ) {
                            LOG_ERROR("Parsing of downloaded IDR picture has failed!");
                            //In case thie non Bmff segment is caused because router passing a redirected
                            //page, reset the redirection.
                            handle->freeFragmentReverse(fragment);
                            porting::shared_ptr<EResetRedirection> resetRedirection(new EResetRedirection(m_streamState[streamType].getCurrentDownload().getUriDetails().getAbsoluteUri()));
                            m_eventQueue.queueEvent(resetRedirection);
                            fragmentTransferFailed(arrivedTime, handle, ABR_ASYNC_RESULT_SERVER_UNREACHABLE, 200, streamType);
                            return;
                        }
                    }
                    m_downloadMode = PARTIAL_DOWNLOAD_IN_PROGRESS;
                    // This contains the total number and all offsets
                    bmffPartialFragment.getIDRDetails(m_iFrameEntries);
                    porting::vector<iso14496_12::SampleEntry> samps;
                    // This contains the actual complete samples that we have available
                    bmffPartialFragment.getAvailableSamples(samps);
                    if(isoSegParser->hasAllMetadata() && !m_iFrameEntries.empty()) {
                        int iframesPerSegmentMax = static_cast<int>(m_iFrameEntries.size()); //initiliaze to max iframe per segment;
                        int iframesIndexToDownload = 0;
                        GetMaxIframesPerSegmentInTrickMode(static_cast <int>(samps.size()),iframesIndexToDownload, iframesPerSegmentMax);
                        LOG_LOW("iframesIndexToDownload = " + porting::lexical_cast<porting::string>(iframesIndexToDownload));
                        state.getNextDownload().setIFrameIndex(static_cast<int32_t>(iframesIndexToDownload));
                        if(iframesPerSegmentMax == state.getNextDownload().getIFrameIndex()) {
                            m_downloadMode = PARTIAL_DOWNLOAD_LAST_FRAGMENT;
                        }
                    }
                }

                for(Fragment::const_iterator f = fragment.begin(); f != fragment.end(); ++f) {
                    m_partialFragment.push_back(*f);
                }

                if (m_state.isCancelling()) {
                    // Must not start any new downloads, discard current download
                    // Current download must have finished before it could be aborted
                    handle->freeFragmentReverse(m_partialFragment);
                    m_partialFragment.clear();
                } else if (m_downloadMode == PARTIAL_DOWNLOAD_LAST_FRAGMENT && m_callbacks.delivererIsUnpaced()) {
                    // We have now downloaded an entire segment's worth of iframes
                    //store in new fangled container

                    AsyncToSyncChunkAdaptor::prepareBuffer(handle, m_partialFragment, state.getDownloadableSegmentDecrypt());
                    m_iframeHolder.push_back(state.getDownloadableSegmentDecrypt());
                    m_partialFragment.clear();

                    bool manifestInsufficient = false;

                    //see if we can do another download
                    if (isTrickModeActive()) {
                        if (needReloadToGetNextFragment(ABR_STREAM_VIDEO, m_streamState[ABR_STREAM_VIDEO].getNextDownload().getSegmentId())
                                || timeToManifestReload(arrivedTime) == 0) {

                            if (!forward && (static_cast<long>(m_streamState[ABR_STREAM_VIDEO].getNextDownload().getSegmentId()) <= static_cast<long>(m_currentVideoRange.start))) {
                                LOG_WARNING("Reached Begin of file in rewind trick mode - no need to reload");
                            } else {
                                manifestInsufficient = true;
                                m_reloadingInTrickmode = true;
                                reloadPlaylist(arrivedTime);
                            }
                        }
                    }

                    m_bandwidthPolicy.beginNextSegment();
                    DurationMs targetInterRequestTime = 0; // it will be used for Panda
                    m_subChannel = m_bandwidthPolicy.getSubchannel(m_state.isTuning(), *getSegmentCount(), targetInterRequestTime);
                    m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();

                    if (!manifestInsufficient && !m_streamState[streamType].isCancellingToChangeTarget()) {
                        // not already reloading the manifest
                        if(hasNextFragmentToDownload(streamType, state.getNextDownload().getSegmentId())) {
                            DurationMs nextRequestDelayMs = 0;

                            if (isTrickModeActive() &&
                                (1000 < abs(m_currentTrickModeState.m_trickModeSpeedDirection)))
                            {
                                // Dont store more than 5 seconds worth of iframes. If we get beyond that, delay the next retrieval
                                unsigned long  targetSize = m_sessionConfig._cappedIframeToDeliver * 5u;

                                if (m_iframeHolder.size() >= targetSize)
                                {
                                    DurationMs unitDelayMs = MILLISECONDS_IN_SECOND / (static_cast<DurationMs>(m_sessionConfig._cappedIframeToDeliver));
                                    nextRequestDelayMs = static_cast<DurationMs>(m_iframeHolder.size() - targetSize) * unitDelayMs;
                                }
                            }
                            //do another download.
                            startNextFragmentDownload(streamType, arrivedTime, state.getNextDownload().getSegmentId(), nextRequestDelayMs);
                        } else {
                            startOrDelaySlot(arrivedTime);
                        }
                    }

                    // attempt a dispatch straight away
                    dispatchFrame(handle, arrivedTime);
                }
                else if ((m_downloadMode == NORMAL_DOWNLOAD) && (m_fileParser->getDashTrickModeType() == ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS)) {
                    DurationMs nextRequestDelayMs = 0;
                    DurationMs elapsedTimeMs = arrivedTime - m_iframeDeliveryMarker;
                    // caluclate the delay for the next request
                    nextRequestDelayMs = elapsedTimeMs < m_minDelayBetweenIframesMs? (m_minDelayBetweenIframesMs - elapsedTimeMs) : 0;
                    LOG_LOW("iframe nextRequestDelayMs = " + porting::lexical_cast<porting::string>(nextRequestDelayMs));
                    bool manifestInsufficient = false;
                    AsyncToSyncChunkAdaptor::prepareBuffer(handle, m_partialFragment, state.getDownloadableSegmentDecrypt());
                    m_iframeHolder.push_back(state.getDownloadableSegmentDecrypt());
                    m_partialFragment.clear();

                    //see if we can do another download
                    if (isTrickModeActive()) {
                        if (needReloadToGetNextFragment(ABR_STREAM_VIDEO, m_streamState[ABR_STREAM_VIDEO].getNextDownload().getSegmentId())
                                || timeToManifestReload(arrivedTime) == 0) {

                            if (!forward && (static_cast<long>(m_streamState[ABR_STREAM_VIDEO].getNextDownload().getSegmentId()) <= static_cast<long>(m_currentVideoRange.start))) {
                                LOG_WARNING("Reached Begin of file in rewind trick mode - no need to reload");
                            } else {
                                manifestInsufficient = true;
                                m_reloadingInTrickmode = true;
                                reloadPlaylist(arrivedTime);
                            }
                        }
                    }
                    m_bandwidthPolicy.beginNextSegment();
                    DurationMs targetInterRequestTime = 0; // it will be used for Panda
                    m_subChannel = m_bandwidthPolicy.getSubchannel(m_state.isTuning(), *getSegmentCount(), targetInterRequestTime);
                    m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();

                    if (!manifestInsufficient && !m_streamState[streamType].isCancellingToChangeTarget()) {
                        //see if we can do another download,
                        if (hasNextFragmentToDownload(streamType,state.getNextDownload().getSegmentId())) {
                            //do another download.
                            startNextFragmentDownload(streamType, arrivedTime,state.getNextDownload().getSegmentId(), nextRequestDelayMs);
                        } else {
                            startOrDelaySlot(arrivedTime);
                        }
                    }
                    // dispatch the frame,if there is no segment download raise EndOfStream
                    dispatchFrameUsingIframeStream(handle, arrivedTime);
                }
                else if (m_downloadMode == NORMAL_DOWNLOAD) {
                    // store in delivery slot
                    // see if we can deliver yet
                    m_slot.padding[streamType] = padding;

                    // Update video fragment labelled bitrate
                    if(streamType == ABR_STREAM_VIDEO && xBitrate > 0) {
                        LOG_MESSAGE("Updating labelled bitrate to " + porting::lexical_cast<porting::string>(xBitrate) + " from X-Bitrate header");
                        state.getDownloadableSegment()->updateLabelledBitrateAsBitsPerSecond(xBitrate);
                    }
                    {
                        chunk = makeAcquiredBytesUpdateChunk(m_totalDownloadSize);
                        m_deliveryQueue.publish(chunk);
                    }

                    if(streamType == ABR_STREAM_VIDEO) {
                        chunk = makeObservedBitrateUpdateChunk(transferRate);
                        m_deliveryQueue.publish(chunk);
                    }
                    if(m_state.isStreaming() && !m_streamState[streamType].isCancellingToChangeTarget()) {
                        streamingFragmentTransferComplete(arrivedTime, handle, m_partialFragment, streamType,
                               ( m_sessionConfig._sessionType == ABR_SESSION_TYPE_NRTRECORDING ));
                    } else {
                        handle->freeFragmentReverse(m_partialFragment);
                    }
                    m_partialFragment.clear();
                } else {
                    if (!m_streamState[streamType].isCancellingToChangeTarget()) {
                        // trigger more downloads for this type
                        startNextFragmentDownload(streamType, arrivedTime, state.getCurrentDownload().getSegmentId());
                    }
                }
                break;
            }
        default:
            {
                LOG_ERROR("Unsupported segment type");
                break;
            }
        }
    }

    void DashProtocol::GetMaxIframesPerSegmentInTrickMode(int availableSampleSize,int &iframesIndexToDownload,int &iframesPerSegmentMax){
        int iframesPerSegmentMin = 1; //initiliaze to 1 as atleast 1 iframe download is requried.
        DurationMs segDuration = 0;

        int iframeSelectionGap = static_cast<int >(abs(m_currentTrickModeState.m_trickModeSpeedDirection)/m_sessionConfig._cappedIframeToDeliver);
        m_streamState[ABR_STREAM_VIDEO].getDownloadableSegmentDecrypt()->getSegmentDurationMs(segDuration);

        LOG_LOW("iframeSelectionGap = " + porting::lexical_cast<porting::string>(iframeSelectionGap) +
            " segDuration = " + porting::lexical_cast<porting::string>(segDuration));

        /* To get minimum number of iframes from current segment, check segmentduration and iframeSelectionGap ratio.
         * In high trick speed when speed > (segmentduration*2) then ratio will be less then or equal to 1 which means download only 1 iframe.
         * for example if segment duration = 6sec and number of iframe in segment 6 and cappedIframeToDeliver = 4
         * speed(2000) - 12 iframes, speed(4000) - 6 Iframes, speed(8000) - 3 Iframes ,
         * speed(16000)- 1 iframe  and speed(32000)- 1 iframe , speed(64000)- 1 iframe
         * for example if segment duration = 4sec and number of iframe in segment 6 and cappedIframeToDeliver = 4
         * speed(2000) - 8 iframes, speed(4000) - 4 Iframes, speed(8000) - 2 Iframes ,
         * speed(16000)- 1 iframe  and speed(32000)- 1 iframe , speed(64000)- 1 iframe
        */
        iframesPerSegmentMin = porting::max(iframesPerSegmentMin,static_cast <int>(segDuration / iframeSelectionGap));

        LOG_LOW("iframesPerSegmentMin = " + porting::lexical_cast<porting::string>(iframesPerSegmentMin) +
            " iframesPerSegmentMax = " + porting::lexical_cast<porting::string>(iframesPerSegmentMax));

        // As of now considering only 1 Iframe for download which is applicable to (speed > segmentduration*2)
        if(iframesPerSegmentMin == 1){
            iframesIndexToDownload = availableSampleSize < iframesPerSegmentMin ? availableSampleSize:iframesPerSegmentMin;
            iframesPerSegmentMax = iframesPerSegmentMin;
        }
        else{
            //if calulcated minimum iframe count is greater then total iframes in segment then reset iframesPerSegmentMin to iframesPerSegmentMax
            iframesIndexToDownload = availableSampleSize < iframesPerSegmentMax ? availableSampleSize:iframesPerSegmentMax;
        }
    }

    void DashProtocol::fragmentTransferFailed(const AbsoluteTimeValue completionTime, const HttpHandleWrapper::Ptr& handle, const ABR_ASYNC_RESULT reason, const int statusCode, const ABR_STREAM_TYPE streamType, bool fragmentSizeIssue) {
        /// FIXME: does this handle index segment download failures?
        bool lastFragmentTimedOut = false;
        bool earlyTimeOut = false; // Not a 2xx network time out.
        bool moveToNextSegment = true;
        DurationMs nextRequestDelay = 0;
        PerTypeState& state = m_streamState[streamType];
        bool issuedEndOfStream = false;
        state.setDownloadInProgress(false);
        bool freeAnyPartialData = true;
        bool segmentNotFoundOnLive = (isDynamicallyUpdating() && statusCode == 404);
        if(fragmentSizeIssue) {
            LOG_WARNING("Fragments payload's size greater than calulated threshold with respect to max buffer size hence an internal cancellation was issued for this fragment.");
        }

        DurationMs downloadElapsedTime = completionTime - m_streamDownloadStartTime[streamType];
        LOG_LOW("Failed streamType: " + to_string(streamType)+ " downloadElapsedTime = " + porting::lexical_cast<porting::string>(downloadElapsedTime));
        porting::shared_ptr<Chunk> chunk = makeDownloadElapsedTimePerStreamChunk(streamType, downloadElapsedTime);
        m_deliveryQueue.publish(chunk);

        if (streamType == ABR_STREAM_VIDEO) {
            m_bandwidthPolicy.finishedSegmentDownload();
        }

        if (!state.isCancellingToChangeTarget() && !m_state.isCancelling()) {

            switch (reason) {
            case ABR_ASYNC_RESULT_COMPLETE:
            case ABR_ASYNC_RESULT_CANCELLED:
                //Bandwidth policy code return early timeout as true for audio segment also,
                //if for corresponding video segment early timeout is returned as true. But for
                //audio it may not very useful for retry on account of early timeout. So ensuring that
                //ABR client retries only for video segment on account of early timeout.
                //No point checking for early timeout if status indicates that content is not available for any reason.
                if ((m_bandwidthPolicy.wasEarlyTimeout()) && (streamType == ABR_STREAM_VIDEO) && (statusCode < 300)) {
                    m_bandwidthPolicy.notifyTimeout();
                    LOG_LOW("Current position is not updated because cancellation reason was early timeout.");
                    moveToNextSegment = false;
                    lastFragmentTimedOut = true;
                    earlyTimeOut = true;
                }
                else {
                    //So for live segment timeout, set lastFragmentTimedOut to true
                    if (statusCode < 300) {
                        // got an OK response but still cancelled, timeout?
                        lastFragmentTimedOut = true;
                        if (streamType == ABR_STREAM_VIDEO) {
                            // make sure BandwidthPolicy acts as if it timed-out the request itself
                            m_bandwidthPolicy.externallyTriggeredTimeout();
                        }
                        // retry the segment if MPD\@type is "static" or
                        // MPD\@type is "dynamic" and _assetTypeHint is not LIVE(i.e for RESTART/CDVR)
                        if (!isDynamicallyUpdating() ||
                            (isDynamicallyUpdating() && (m_sessionConfig._assetTypeHint != ABR_ASSET_TYPE_LIVE))) {
                            LOG_LOW("Current position is not being updated for DASH VOD, cancellation reason is timeout.");
                            moveToNextSegment = false;
                        }
                    }

                    // If this is an init segment failure don't advance the segmentId later. We don't want to move on, and we don't want to attempt delivery
                    if (state.getCurrentDownload().getSegmentType() != PerTypeState::DashSegmentDetails::MediaSegment) {
                        moveToNextSegment = false;
                        // No need to take any more action. As the buffer drains our normal logic will make us change
                        // representation and try for other init segments/content segments.
                    }
                    else if (segmentNotFoundOnLive) {
                        if (isTrickModeActive()) {
                            moveToNextSegment = false;
                            issuedEndOfStream = true;

                            if (!m_callbacks.delivererIsUnpaced()) {
                                LOG_MESSAGE("404 on live channel while in trickmode. Probably fell off the review buffer. Issuing EndOFStream notification.");
                                porting::shared_ptr<EEndOfStream> event(new EEndOfStream());
                                m_eventQueue.queueEvent(event);
                                m_slot.deliverEnd(m_deliveryQueue);
                                m_mustRaiseEnd = false;
                            }
                            else {
                                m_mustRaiseEnd = true;
                            }
                        }
                        else {
                            // - IPDTH-26815 made video not limited by retry cap (and only by subchannel ladder).
                            // - Sub-hole fix made it retry (not move to next seg) only for real (non phantom)
                            //   downloads.
                            if ((((streamType == ABR_STREAM_VIDEO) && !m_bandwidthPolicy.isLowestBitrate())
                                 || ((streamType != ABR_STREAM_VIDEO) && (state.getCurrentDownload().getCountOfRetries() < 3)))
                                && (!state.getCurrentDownload().isPhantom()))
                            {
                                state.getCurrentDownload().increaseCountOfRetries();
                                moveToNextSegment = false;
                            }
                        }
                    }
                    else if (m_fileParser->getAssetType() != ABR_ASSET_TYPE_LIVE && statusCode == 502) {
                        LOG_MESSAGE("502 on non-live channel, network unavailable, backing off before retrying");
                        moveToNextSegment = false;
                        nextRequestDelay = MILLISECONDS_IN_SECOND;
                    }
                }
                break;
            case ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE:
            case ABR_ASYNC_RESULT_SERVER_UNREACHABLE:
            case ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED:
            case ABR_ASYNC_RESULT_PROXY_UNREACHABLE:
            default:
                // Current position remains the same giving the opportunity to try again
                moveToNextSegment = false;
                nextRequestDelay = MILLISECONDS_IN_SECOND;
                break;
            }

            //We will back off before the next try. So long as that still leaves us
            //with some form of buffer remaining, it is worth trying the same segment again.
            const DurationMs MinimumBufferDurationForRetries = MILLISECONDS_IN_SECOND;
            //If the decision aboout whether to move to next segemnt is false, let's check if buffer depth
            //is less than MILLISECONDS_IN_SECOND. If if it is less, than it is better to move to next segment
            //download. This is currently done only for live, as Astro wants to retry for segments on VOD.
            if ((state.getCurrentDownload().getSegmentType() == PerTypeState::DashSegmentDetails::MediaSegment)
                && (m_bandwidthPolicy.getBufferDuration() < MinimumBufferDurationForRetries)
                && isDynamicallyUpdating()
                && ( state.getCurrentDownload().getCountOfRetries() > 0)
                && m_sessionConfig._assetTypeHint == ABR_ASSET_TYPE_LIVE) {
                moveToNextSegment = true;
            }

            RETRIEVAL_ERROR_ACTION retryInstruction = ABR_DONT_RETRY;
            const ABR_STATUS sc = ConvertHttpStatusToAbrStatus<false>(reason, statusCode);

            if (!state.getCurrentDownload().isPhantom()) {
                // Call m_callbacks.handleContentRetrievalErrorEx if it is set, otherwise call m_callbacks.handleContentRetrievalError conditionally...
                // The extended content retrieval callback hasn't been implemented for DASH.
                // But the host may have provided it in place of the original so we better handle that.
                porting::auto_ptr<ABR_DOWNLOADED_SEGMENT_STATUS> downloadedSegmentStatus(new ABR_DOWNLOADED_SEGMENT_STATUS);
                populateDownloadedSegmentStatus(downloadedSegmentStatus.get(), statusCode, streamType, state.getCurrentDownload().getSegmentType() == PerTypeState::DashSegmentDetails::MediaSegment ? 1 : 0);
                retryInstruction = m_callbacks.handleContentRetrievalErrorEx(sc, downloadedSegmentStatus.get());
            }

            if (!lastFragmentTimedOut || (retryInstruction != ABR_RETRIEVAL_ERROR_CALLBACK_UNSET)) {

                bool carryOnRegardless = false;
                if ((retryInstruction != ABR_RETRIEVAL_ERROR_CALLBACK_UNSET)
                    && (!state.getCurrentDownload().isPhantom())) { // Phantom - no point in asking (or is there ?)
                    // Extended callback exists, unconditionally notify host and act on instructions
                    carryOnRegardless = false;
                    m_callbacks.handleStatusNotification(sc);
                }
                else {
                    // If we're not calling back the host to see if we should retry then we will carry on regardless.
                    carryOnRegardless = true;
                    if (!isDynamicallyUpdating()) {
                        // If the handleContentRetrievalErrorEx is not registered we only call back the error handler for certain
                        // error conditions for VOD
                        if ((state.getCurrentDownload().getSegmentType() != PerTypeState::DashSegmentDetails::MediaSegment) ||
                            (sc != ABR_STATUS_NOT_A_PROBLEM && sc != ABR_STATUS_OBJECT_NOT_AVAILABLE && sc != ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT)) {
                            m_callbacks.handleStatusNotification(sc);

                            // ask host if we should retry
                            // call the un-extended version of the callback
                            retryInstruction = m_callbacks.handleContentRetrievalError(sc);
                            carryOnRegardless = false;
                        }
                    }
                }
                if (!carryOnRegardless) {
                    // asked host and got instructions to retry or stop
                    // if both handleContentRetrievalErrorEx and handleContentRetrievalError callbacks
                    // are unset then we do not retry
                    switch (retryInstruction)
                    {
                    case ABR_RETRY:
                        LOG_MILESTONE("Failed segment download and application requested retry. Retrying download next.");
                        // If we are in trickmodes, we are going to retry the download portion that failed, so dont clear the partial fragment buffer
                        freeAnyPartialData = false;
                        if (!segmentNotFoundOnLive) {
                            state.getCurrentDownload().increaseCountOfRetries();
                        }
                        break;
                    case ABR_DONT_RETRY:
                    default:
                        LOG_MILESTONE("Failed segment download and application didn't request retry. Waiting for channel change or seek.");
                        // go to seekable idle state
                        if (isStreaming()) {
                            m_slot.deliverEnd(m_deliveryQueue);
                        }
                        m_callbacks.goToIdleState(true, false);
                        m_state.cancelStarting();
                        break;
                    }
                }
            }

            if (freeAnyPartialData && !m_partialFragment.empty()) {
                LOG_LOW("Freeing partially downloaded data");
                handle->freeFragmentReverse(m_partialFragment);
                m_partialFragment.clear();
                // we cleared the partial data, need a fresh download to continue
                if (m_downloadMode == PARTIAL_DOWNLOAD_IN_PROGRESS) {
                    m_downloadMode = PARTIAL_DOWNLOAD_FIRST_FRAGMENT;
                }
            }
            if (!freeAnyPartialData && state.getDownloadableSegmentDecrypt().get()) {
                IsoBmffSegmentParser* isoSegParser = reinterpret_cast<IsoBmffSegmentParser*>(state.getDownloadableSegmentDecrypt()->getSegmentParser().get());
                if (isoSegParser != NULL) {
                    // revert any parseIncremental calls - removes references to the failed download data
                    isoSegParser->resetIncremental();
                }
            }

            if (!m_state.isCancelling() && !issuedEndOfStream) {
                if (streamType == ABR_STREAM_VIDEO && !segmentNotFoundOnLive) {
                    if (makeBitrateDecision()) {
                        // selected variant has been changed, use the subchannel label
                        m_currentPlaylists[streamType] = m_subChannel.getLabelledBitrate();
                        // There is a slight problem here if we need to download the index segment for the new bitrate
                        // We should start an index segment download and come back to this logic later
                        // C++11 lamba expressions would make this much easier :-(
                    }
                }
                if ((m_downloadMode == NORMAL_DOWNLOAD) && (m_fileParser->getDashTrickModeType() != ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS)) {
                    nextRequestDelay = MILLISECONDS_IN_SECOND;

                    // Drop-bitrate-on-404-on-live dept.
                    if (segmentNotFoundOnLive && !moveToNextSegment && streamType == ABR_STREAM_VIDEO) {
                        m_subChannel = m_bandwidthPolicy.dropDownOneBitrate();
                        m_currentPlaylists[streamType] = m_subChannel.getLabelledBitrate();
                        nextRequestDelay = 0;

                        LOG_MESSAGE("Retrying download Segment no: " +
                                    porting::lexical_cast<porting::string>(state.getCurrentDownload().getSegmentId()) +
                                    " with bandwidth: " +
                                    porting::lexical_cast<porting::string>(m_currentPlaylists[streamType]) +
                                    (" if 404 on live"));
                    }
                    // Early-timeout to avoid starvation does not factor in the default 1 second delay.
                    if (lastFragmentTimedOut && earlyTimeOut && (!moveToNextSegment)) {
                        nextRequestDelay = 0;
                    }
                    // todo: check and trigger MPD reload instead of next segment download
                    if (moveToNextSegment && m_currentDeliveryMode != ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC) {
                        LOG_MESSAGE("Add missing chunk for segment no: " +
                                    porting::lexical_cast<porting::string>(state.getCurrentDownload().getSegmentId())+
                                    " Streamtype: " + porting::lexical_cast<porting::string>(streamType));
                        streamingFragmentTransferComplete(completionTime, handle, m_partialFragment, streamType, true);
                    } else {
                        startNextFragmentDownload(streamType, completionTime,
                                                 state.getCurrentDownload().getSegmentId(),
                                                 nextRequestDelay);
                    }
                } else {
                    // some form of trickmode download
                    // do not want to use streamingFragmentTransferComplete() as it will think we are using slot mechanism and trickmode does not use it
                    if (moveToNextSegment) {
                        porting::uint64_t segmentId = INVALID_SEGMENT;
                        if (hasNextFragmentToDownload(streamType, segmentId)) {
                            // trigger more downloads for this type
                            startNextFragmentDownload(streamType, completionTime, segmentId, nextRequestDelay);
                        } else {
                            if (needReloadToGetNextFragment(streamType, segmentId)
                                || timeToManifestReload(completionTime) == 0) {
                                m_reloadingInTrickmode = true;
                                reloadPlaylist(completionTime);
                            } else {
                                if (m_iframeHolder.empty() && m_mustRaiseEnd) {
                                    porting::shared_ptr<EEndOfStream> event(new EEndOfStream());
                                    m_eventQueue.queueEvent(event);
                                    m_slot.deliverEnd(m_deliveryQueue);
                                    m_mustRaiseEnd = false;
                                }
                            }
                        }
                    } else {
                        startNextFragmentDownload(streamType, completionTime, state.getCurrentDownload().getSegmentId(), nextRequestDelay);
                    }
                }
            }
        } else {

            // Download was cancelled - if we have some partially downloaded data we want to ensure it's cleared up
            if (!m_partialFragment.empty()) {
                LOG_LOW("Freeing partially downloaded data");
                handle->freeFragmentReverse(m_partialFragment);
                m_partialFragment.clear();
            }

            if (state.isCancellingToChangeTarget()) {
                LOG_LOW("Download of fragment cancelled to switch targets");
            }
            else {
                LOG_LOW("Download of fragment cancelled due to state machine doesn't want new download requests");
            }
        }
    }

    bool DashProtocol::requestUpdatesObservedTransferRate(const ABR_STREAM_TYPE streamType) const {
        // index or init segment downloads don't count for transfer rate calculations
        bool isMediaSegment = (m_streamState.find(streamType)->second.getCurrentDownload().getSegmentType() == PerTypeState::DashSegmentDetails::MediaSegment);
        return (streamType == ABR_STREAM_VIDEO) && isMediaSegment;
    }

    bool DashProtocol::handleNextPiece(const AbsoluteTimeValue arrivedTime,
        const PreprocessInfo& preProcessingInfo,
        const Pts90KHzValue referencePts,
        const ABR_STREAM_TYPE streamType,
        const int preprocessResult)
    {
        porting::shared_ptr<DownloadableSegment> downloadableSegment = m_streamState[streamType].getDownloadableSegment();
        if(!downloadableSegment->isPreprocessInfoReady()) {
            PreprocessInfo info = preProcessingInfo;
            // referencePts has been set to 0 earlier to disable parsing for PTS values.
            // However it needs to be undefined in order to take a value during the content parsing later.
            info.setReferencePts(ABR_PTS_90_KHZ_UNDEFINED);
            info.setStreamID(downloadableSegment->getPesID());
            downloadableSegment->setPreprocessInfo(info);
            downloadableSegment->setPreprocessResult(preprocessResult);
        }
        return !m_state.isCancelling();
    }

    void DashProtocol::addStreamDetails(const porting::vector<ABR_STREAM_DETAIL>& streamDetails) {
#ifdef ABR_ASYNC_WANT_PARSED_STREAM_DETAILS_IN_REFRESH_STREAMS
        bool detailsChanged = false;

        if(streamDetails.size() != m_parsedStreamDetails.size()) {
            detailsChanged = true;
        }
        if(!detailsChanged) {
            for(porting::vector<ABR_STREAM_DETAIL>::const_iterator itNew = streamDetails.begin(); itNew != streamDetails.end(); ++itNew) {
                bool matched = false;
                for(porting::vector<ABR_STREAM_DETAIL>::const_iterator itOld = m_parsedStreamDetails.begin(); itOld != m_parsedStreamDetails.end(); ++itOld) {
                    if((itOld->_id == itNew->_id) && (itOld->_type == itNew->_type)) {
                        matched = true;
                        break;
                    }
                }
                if(!matched) {
                    detailsChanged = true;
                    break;
                }
            }
        }
        if(detailsChanged) {
            LOG_LOW("Updating details from within stream");
            m_parsedStreamDetails = streamDetails;
            refreshStreams();
        }
#else
        // force segmenter to have stream details
        if(m_streamState[ABR_STREAM_VIDEO].getDownloadableSegment() && !streamDetails.empty()) {
            LOG_LOW("Updating segment parser stream details");
            porting::vector<ABR_STREAM_DETAIL> details = streamDetails;
            for(porting::vector<ABR_STREAM_DETAIL>::iterator it = details.begin(); it != details.end(); ++it) {
                it->_isSelected = USE_STREAM;
            }
            m_streamState[ABR_STREAM_VIDEO].getDownloadableSegment()->getSegmentParser()->setDetails(details);
            m_streamDetailsProvidedToSegmentParser = true;
        }
#endif
    }

    void DashProtocol::preParseProcess(TransferContext& tc, PreprocessContext& newBlock) {
        if (newBlock.m_block.data != NULL) {
            const ABR_STREAM_TYPE streamType = MemoryPoolTypeToStreamType(tc.m_pool);
            PerTypeState& state = m_streamState[streamType];
            if (state.getCurrentDownload().getSegmentType() == PerTypeState::DashSegmentDetails::MediaSegment) {
                // For NRT recording we will just throw the data away, since the assumption is that the client
                // will already have cached the (encrypted) fragment data
                if ( m_sessionConfig._sessionType == ABR_SESSION_TYPE_NRTRECORDING ) {
                    Fragment partialFragment;
                    partialFragment.push_back(newBlock.m_block);
                    tc.m_handle->freeFragmentReverse(partialFragment);
                } else {

                    porting::shared_ptr<SegmentParserBase> segmentParser = state.getDownloadableSegmentDecrypt()->getSegmentParser();
                    ABR_CHUNK_INFO aci;
                    memset(&aci, 0, sizeof(aci));
                    bool isValid = false;
                    segmentParser->parseIncremental(newBlock.m_block, aci, isValid);

                    // If there's no preprocess callback registered there's no point in us doing anything here since we'll just be
                    // generating a ton of messages that will result in a NOP...
                    if(m_sessionConfig._didHostPassPreprocessAsyncCbfn)
                    {
                        // Get PSSH data from the MPD
                        const porting::vector<porting::vector<char> >& mpdPsshBoxes = m_fileParser->getContentProtectionPsshBoxes(state.getCurrentDownload().getLabel());

                        porting::vector<iso14496_12::SampleEntry> entries;
                        size_t startNo = segmentParser->getAvailableSamples(entries);
                        size_t sampleCount = 0;
                        for (porting::vector<iso14496_12::SampleEntry>::iterator sampleIter = entries.begin(); sampleIter != entries.end(); ++sampleIter) {
                            // If there is a key id, we can assume it is encrypted
                            if (!sampleIter->keyId.empty()) {
                                ++sampleCount;
                                if (sampleCount <= startNo) {
                                    // These samples have already been queued
                                    continue;
                                }

                                // Create a preprocess context, the buffer with all the relevant data. The actual buffer will be composed later.
                                PreprocessContext ppc(tc.m_pool);
                                ppc.m_id = state.getCurrentDownload().getPreprocessInfo().getStreamID();
                                ppc.m_notificator = getFragmentProgressNotifier(streamType);
                                ppc.m_preProcessingInfo.setStreamID(state.getCurrentDownload().getPreprocessInfo().getStreamID());
                                ppc.m_preProcessingInfo.setEncryptionMethod(state.getCurrentDownload().getPreprocessInfo().getEncryptionMethod());
                                ppc.m_preProcessingInfo.setReferencePts(0); // force a reference PTS to disable parsing for PTS values

                                if (sampleIter->sencSample.m_initializationVector.size() < 16) {
                                    // AES-CTR mode should have an 8 byte IV, we add 8 zeros as the initial counter value
                                    // If we ever need to split this preprocessing info we will need to adjust the IV at the split point
                                    crypt::InitializationVector ivPlusCounter = sampleIter->sencSample.m_initializationVector;
                                    ivPlusCounter.reserve(16);
                                    while (ivPlusCounter.size() < 16) {
                                        ivPlusCounter.push_back(0);
                                    }
                                    ppc.m_preProcessingInfo.setIV(ivPlusCounter);
                                } else {
                                    ppc.m_preProcessingInfo.setIV(sampleIter->sencSample.m_initializationVector);
                                }
                                ppc.m_preProcessingInfo.setCsmLicense(newBlock.m_preProcessingInfo.getCsmLicense());
                                ppc.m_preProcessingInfo.applySectionInfoFlag(ABR_FIRST_ENCRYPTED_SECTION);

                                ++startNo;
                                ppc.m_sampleNo = static_cast<int>(startNo);

                                ppc.m_preProcessingInfo.setKid(&sampleIter->keyId[0], sampleIter->keyId.size());

                                // MPD PSSH boxes, if present, override any PSSH boxes in the segments
                                if (!mpdPsshBoxes.empty()) {
                                    ppc.m_preProcessingInfo.copyPsshBoxes(mpdPsshBoxes);
                                } else {
                                    ppc.m_preProcessingInfo.borrowPsshBoxes(sampleIter->psshBoxes);
                                }
                                tc.m_pendingPreprocessCalls.push_back(ppc);
                            }
                        }
                        if(!tc.m_pendingPreprocessCalls.empty() && state.getCurrentDownload().isDecryptedSegment() != true) {
                            state.getCurrentDownload().setDecryptedSegment(true);
                        }
                    }
                }
            }
        }
    }

    void DashProtocol::prepareDecryptBuffer(PreprocessContext& ppc) {
        const ABR_STREAM_TYPE streamType = MemoryPoolTypeToStreamType(ppc.m_pool);
        PerTypeState& state = m_streamState[streamType];
        unsigned char* decryptBufferStart = 0;
        unsigned int decryptBufferLen = 0;
        if( m_sessionConfig._didHostPassPreprocessAsyncCbfn == false || streamType == ABR_STREAM_SUBTITLE) {
            // LOG_LOW("No point gathering encrypted samples to unified chunk, as either preprocess callback is not passed or the stream type is subtitle");
            return;
        }

        if (streamType == ABR_STREAM_VIDEO) {
            decryptBufferStart = m_videoDecryptBuffer;
            decryptBufferLen = m_decryptVideoBufferSize;
        } else {
            // Must be audio stream (safe assumption for now, right?
            decryptBufferStart = m_audioDecryptBuffer;
            decryptBufferLen = m_decryptAudioBufferSize;
        }

        porting::shared_ptr<SegmentParserBase> segmentParser = state.getDownloadableSegmentDecrypt()->getSegmentParser();
        porting::vector<iso14496_12::SampleEntry> entries;
        segmentParser->getAvailableSamples(entries);
        const unsigned long bytesAdded = assembleEncryptedBuffer(decryptBufferStart, decryptBufferLen, entries.at(ppc.m_sampleNo - 1));
        if(bytesAdded > 0) {
            ppc.m_block.data = decryptBufferStart;
        }
        ppc.m_block.dataByteCount = bytesAdded; // regardless of success, set the length, i.e. zero if failed.
    }

    void DashProtocol::replaceBuffer(PreprocessContext& ppc) {
        const ABR_STREAM_TYPE streamType = MemoryPoolTypeToStreamType(ppc.m_pool);
        PerTypeState& state = m_streamState[streamType];
        porting::shared_ptr<SegmentParserBase> segmentParser = state.getDownloadableSegmentDecrypt()->getSegmentParser();
        porting::vector<iso14496_12::SampleEntry> entries;
        if( m_sessionConfig._didHostPassPreprocessAsyncCbfn == false || streamType == ABR_STREAM_SUBTITLE) {
            LOG_MESSAGE("No point scattering samples to original positions  as either preprocess callback is not passed or the stream type is subtitle");
            return;
        }
        segmentParser->getAvailableSamples(entries);
        LOG_ASSERT(ppc.m_block.dataByteCount != 0, "No point replacing an empty buffer");
        if (ppc.m_block.dataByteCount != reassembleDecryptedStream(ppc.m_block.data, ppc.m_block.dataByteCount, entries.at(ppc.m_sampleNo - 1))) {
            LOG_WARNING("Not all encrypted data was sucessfully replaced");
        }
    }

    void DashProtocol::preParseProcessFinal(TransferContext& tc, const Fragment& fragment, const porting::shared_ptr<CsmLicense>& csmLicense) {
       const ABR_STREAM_TYPE streamType = MemoryPoolTypeToStreamType(tc.m_pool);
        {
            PerTypeState& state = m_streamState[streamType];
            if (state.getCurrentDownload().getSegmentType() == PerTypeState::DashSegmentDetails::MediaSegment
                && !state.getCurrentDownload().isDecryptedSegment()) {
                    tc.m_preprocessContext.m_preProcessingInfo.setCsmLicense(csmLicense);
                    preParseProcess(tc, tc.m_preprocessContext);
                    tc.m_preprocessContext = PreprocessContext(tc.m_pool);
            }
            if(!tc.m_pendingPreprocessCalls.empty()) {
                tc.m_pendingPreprocessCalls.back().m_preProcessingInfo.applySectionInfoFlag(ABR_LAST_ENCRYPTED_SECTION);
            }

            if ((state.getCurrentDownload().getSegmentType() == PerTypeState::DashSegmentDetails::MediaSegment) &&
                (streamType == ABR_STREAM_VIDEO)) {
                porting::shared_ptr<SegmentParserBase> segmentParser = state.getDownloadableSegmentDecrypt()->getSegmentParser();
                IsoBmffSegmentParser *isoSegParser = reinterpret_cast<IsoBmffSegmentParser *>(segmentParser.get());

                iso14496_12::IsoBmffFragment &bmffFragment = isoSegParser->getFrag();

                if((!m_mdatOffset) && (bmffFragment.m_mdatOffset != 0)) {
                    m_mdatOffset = bmffFragment.m_mdatOffset;
                    unsigned int initSegmentSize = isoSegParser->getInitSegmentSize();
                    m_mdatOffset -= initSegmentSize;
                }
            }
        }
    }

    unsigned long DashProtocol::assembleEncryptedBuffer(unsigned char* intermediateBuffer, unsigned long bufLen, const iso14496_12::SampleEntry& sample) {
        unsigned long bytesAdded = 0;
        unsigned char* bufferPos = intermediateBuffer;
        iso14496_12::ScatterCursor sc = sample.sampleSC;
        if (sc.getLength() <= bufLen) {
            for(porting::vector<iso23001_7::SencSubSampleEntry>::const_iterator entryIter = sample.sencSample._entries.begin();
                entryIter != sample.sencSample._entries.end(); ++entryIter) {
                LOG_LOW("Decrypting clear: " + porting::lexical_cast<porting::string>(entryIter->_bytesOfClearData)
                    + " enc: " + porting::lexical_cast<porting::string>(entryIter->_bytesOfEncryptedData));
                    // Move the scatter cursor along the number of bytes that are to be left clear
                    sc.move(entryIter->_bytesOfClearData);
                    // Copy the amount of bytes that are to be decrypted
                    size_t bytesToCopy = entryIter->_bytesOfEncryptedData;
                    while (bytesToCopy > 0) {
                        iso14496_12::ScatterListEntry sle = sc.getContiguousBlock(bytesToCopy);
                        if (sle.m_basePointer != NULL && sle.m_length > 0) {
                            memcpy(bufferPos, sle.m_basePointer, static_cast<size_t>(sle.m_length));
                            bytesToCopy -= static_cast<size_t>(sle.m_length);
                            bufferPos += static_cast<size_t>(sle.m_length);
                            bytesAdded += static_cast<size_t>(sle.m_length);
                            sc.move(sle.m_length);
                        } else{
                            LOG_ERROR("failed to get contiguous block from scatter cursor, not decrypting " + porting::lexical_cast<porting::string>(bytesToCopy) + " bytes");
                            bytesToCopy = 0;
                        }
                    }
            }
        } else {
            LOG_ERROR("Entire sample must be passed back, but intermediate buffer (" + porting::lexical_cast<porting::string>(bufLen)
                + "b) is too small for sample (" + porting::lexical_cast<porting::string>(sc.getLength()) + "b). Leaving encrypted.");
            LOG_ASSERT_ALWAYS("Decrypt buffer not big enough to satisfy request.");
        }
        return bytesAdded;
    }

    unsigned long DashProtocol::reassembleDecryptedStream(unsigned char* intermediateBuffer, unsigned long bufLen, const iso14496_12::SampleEntry& sample) {
        unsigned long bytesAdded = 0;
        unsigned char* bufferPos = intermediateBuffer;
        iso14496_12::ScatterCursor sc = sample.sampleSC;
        for(porting::vector<iso23001_7::SencSubSampleEntry>::const_iterator entryIter = sample.sencSample._entries.begin();
            entryIter != sample.sencSample._entries.end(); ++entryIter)
        {
            // Move the scatter cursor along the number of bytes that are to be left clear
            sc.move(entryIter->_bytesOfClearData);
            size_t bytesToCopy = entryIter->_bytesOfEncryptedData;
            while (bytesToCopy > 0) {
                iso14496_12::ScatterListEntry sle = sc.getContiguousBlock(bytesToCopy);
                if (sle.m_basePointer != NULL && sle.m_length > 0) {
                    memcpy(const_cast<uint8_t*>(sle.m_basePointer), bufferPos, static_cast<size_t>(sle.m_length));
                    bytesAdded += static_cast<size_t>(sle.m_length);
                    bytesToCopy -= static_cast<size_t>(sle.m_length);
                    bufferPos += static_cast<size_t>(sle.m_length);
                    sc.move(sle.m_length);
                } else {
                    LOG_ERROR("failed to get contiguous block from scatter cursor, not using " + porting::lexical_cast<porting::string>(bytesToCopy) + " bytes");
                    bytesToCopy = 0;
                }
            }
        }
        return bytesAdded;
    }

    bool DashProtocol::hasNecessaryIndexSegments() {
        bool result = true;
        for (porting::list<ABR_STREAM_TYPE>::const_iterator streamIt = StreamTypeList.begin(); streamIt != StreamTypeList.end(); ++streamIt) {
            if (!m_currentPlaylists[*streamIt].empty()) {
                if (!m_fileParser->isIndexSegmentReady(m_currentPlaylists[*streamIt])) {
                    result = false;
                    break;
                }
            }
        }
        return result;
    }

    void DashProtocol::startNecessaryIndexSegmentDownloads(NextTaskAfterIndexDownload task) {
        if (!m_state.isCancelling()) {
            LOG_LOW("Starting to download index fragment.");
            for (porting::list<ABR_STREAM_TYPE>::const_iterator streamIt = StreamTypeList.begin(); streamIt != StreamTypeList.end(); ++streamIt) {
                const porting::string& streamLabel = m_currentPlaylists[*streamIt];
                if (!streamLabel.empty()) {
                    if (!m_fileParser->isIndexSegmentReady(streamLabel)) {
                        PerTypeState& state = m_streamState[*streamIt];

                        state.setNextDownload(PerTypeState::DashSegmentDetails("", state.getCurrentDownload().getSegmentId()));
                        state.getNextDownload().setTimeFromStartOfPlaylist(state.getCurrentDownload().getTimeFromStartOfPlaylist());

                        // preprocess streamId must be set so that parallel downloads can be distinguished
                        state.getNextDownload().setPreprocessInfoStreamID(state.getStreamId());
                        // This is sub-segment VOD and the index is not ready.
                        // get SIDX box first.
                        state.getNextDownload().setUriDetails(m_fileParser->generateIndexURI(streamLabel));
                        // restore count of retries if next segment is a retry
                        state.getNextDownload().restoreCountOfRetries(state.getCurrentDownload());
                        state.getNextDownload().setSegmentType(CommonPerTypeState::CommonSegmentDetails::IndexSegment);
                        state.getDownloadableSegment().reset();
                        state.getDownloadableSegmentDecrypt().reset();
                        LOG_MESSAGE("Downloading Index Segment @ " + streamLabel + " via " +
                            static_cast<const porting::string&>(state.getNextDownload().getUriDetails().getAbsoluteUri()));

                        PreprocessInfo preprocessInfo = state.getNextDownload().getPreprocessInfo();
                        preprocessInfo.setReferencePts(0); // force a reference PTS to disable parsing for PTS values

                        porting::string UniqueIdString("0 " + streamLabel + " INDEX");
                        m_fragmentRequester.beginFragmentTransfer(StreamTypeToMemoryPoolType(*streamIt), state.getNextDownload().getUriDetails(), m_baseUrl, getFragmentProgressNotifier(*streamIt), preprocessInfo, UniqueIdString);

                        state.getNextDownload().setLabel(streamLabel);
                        state.setCurrentDownload(state.getNextDownload());

                        state.setNextTask(task);
                    }
                }
            }
        } else {
            LOG_MESSAGE("Not downloading an index fragment because we are cancelling.");
        }
    }

    void DashProtocol::dispatchFrameUsingIframeStream(const HttpHandleWrapper::Ptr& handle, const AbsoluteTimeValue arrivedTime) {
        DurationMs elapsedTimeMs = arrivedTime - m_iframeDeliveryMarker;
        int entryNumber = 0;
        bool raiseEndIfDone = false;
        const bool forward = m_currentTrickModeState.m_trickModeSpeedDirection > 0;

        LOG_MESSAGE("elapsedTimeMs = " + porting::lexical_cast<porting::string>(elapsedTimeMs));
        // creates the chunk with  1st I-frame and publish it
        if (!m_iframeHolder.empty()) {
            porting::vector<iso14496_12::SampleEntry> entries;
            DurationMs segDur = 0;
            const int speed = abs(m_currentTrickModeState.m_trickModeSpeedDirection);
            m_iframeHolder.front()->getSegmentDurationMs(segDur);
            m_iframeHolder.front()->getSegmentParser()->getAvailableSamples(entries);
            const int framesPerSegment = static_cast<int>(entries.size());
            if (!forward && (static_cast<long>(m_iframeHolder.front()->getSegmentId()) <= static_cast<long>(m_currentVideoRange.start))) {
                raiseEndIfDone = true;
            }

            if(framesPerSegment == 0) {
                // A check to prevent crashes on those occasions when incoming segment metadata is incomplete
                // due to which samples are not available.
                LOG_ERROR("No samples within the segment to deliver.");
                m_mustRaiseEnd = m_mustRaiseEnd || raiseEndIfDone;
                doneWithSegment();
            } else{
                double millisecondsPerFrame = static_cast<double>(segDur) / framesPerSegment;
                DurationMs calculatedDelay = 0;

                if(speed != 0){
                  calculatedDelay = static_cast<DurationMs>(millisecondsPerFrame / (speed/MILLISECONDS_IN_SECOND));
                }

                const DurationMs delayUntilNextDelivery = porting::max(m_minDelayBetweenIframesMs,calculatedDelay);
                LOG_LOW("framesPerSegment = " + porting::lexical_cast<porting::string>(framesPerSegment) +
                    " millisecondsPerFrame = " + porting::lexical_cast<porting::string>(millisecondsPerFrame) +
                    " delayUntilNextDelivery = " + porting::lexical_cast<porting::string>(delayUntilNextDelivery));

                if (elapsedTimeMs >= delayUntilNextDelivery) {
                    m_iframeDeliveryMarker = arrivedTime;
                    m_dataSkippedMs = 0;
                    iso14496_12::SampleEntry sampToSend = entries.at(entryNumber);
                    HttpCallbackAdaptor* adaptor = handle->getAdaptor();
                    Fragment f;
                    uint64_t remainingBytes = sampToSend.sampleSC.getRemainingBytes();
                    while (remainingBytes > 0) {
                        ScatterListEntry sle = sampToSend.sampleSC.getContiguousBlock();
                        ABR_HTTP_TRANSFER_PIECE piece;
                        piece.data = const_cast<uint8_t*>(sle.m_basePointer);
                        piece.dataByteCount = static_cast<size_t>(sle.m_length);
                        // if the memory is actually contiguous, treat it as such
                        if (handle->isCircular() && !f.empty() && piece.data == f.back().data + f.back().dataByteCount) {
                            f.back().dataByteCount += piece.dataByteCount;
                        } else {
                            f.push_back(piece);
                        }
                        sampToSend.sampleSC.move(sle.m_length);
                        remainingBytes = sampToSend.sampleSC.getRemainingBytes();
                    }

                    porting::shared_ptr<DeliveryData> data = adaptor->addData(handle, f, true);
                    porting::shared_ptr<DownloadableSegment> downloadableSegment = m_iframeHolder.front();
                    if(m_streamState[ABR_STREAM_VIDEO].isFirstIframe()) {
                        downloadableSegment->setIsFirst();
                    }
                    m_streamState[ABR_STREAM_VIDEO].setFirstIframe(false);

                    porting::shared_ptr<Chunk> chunk(
                        new Chunk(downloadableSegment,
                        Chunk::VIDEO_IFRAME,
                        Chunk::REQUIRES_PACING,
                        data->getCyclicObjectData(),
                        adaptor,
                        0,
                        1000000,
                        entryNumber,
                        segDur,
                        isTheNextSegmentFromDifferentPeriod(ABR_STREAM_VIDEO)
                                ? ABR_STREAM_INFO_LAST_OF_A_PERIOD
                                : ABR_STREAM_INFO_CLEAR_FLAGS));

                    // Check if this iframe is the first thing ever to be delivered, if so we need to mark it as such
                    if (!m_slot.haveDeliveredVideo()) {
                        chunk->getDownloadableSegment()->setIsFirst();
                        m_slot.notifyIframeDelivery();
                    }

                    chunk->split();
                    m_deliveryQueue.publish(chunk);
                    LOG_LOW("Sent iframe segment.");
                    /*
                        This case is applicable to restart service,
                        During reverse trickmode if no more iframes to deliver and segment 0 already delivered
                        then can raise End of Stream instead of doing the same after manifest reload complete,
                        because manifest reload itself is not required for restart service.
                    */
                    m_mustRaiseEnd = m_mustRaiseEnd || raiseEndIfDone;
                    doneWithSegment();
                } else if (m_state.isStreaming() && isTrickModeActive() && !m_iframeHolder.empty()) {
                    //Not ready to dispatch yet, create a deferred event until the right time
                    DurationMs timeToDelay = delayUntilNextDelivery - elapsedTimeMs;
                    LOG_LOW("Not ready for next iframe, timeToDelay = " + porting::lexical_cast<porting::string>(timeToDelay));
                    porting::shared_ptr<EDispatchFrame> dispatchEvent(new EDispatchFrame(handle));
                    m_eventQueue.queueDelayedEvent(timeToDelay, dispatchEvent);
                }
            }
        }
    }

    void DashProtocol::dispatchFrame(const HttpHandleWrapper::Ptr& handle, const AbsoluteTimeValue arrivedTime) {
        porting::vector<iso14496_12::SampleEntry> entries;
        int framesPerSegment = 0;
        const bool forward = m_currentTrickModeState.m_trickModeSpeedDirection > 0;
        bool raiseEndIfDone = false;

        if(!m_iframeHolder.empty()) {
            m_iframeHolder.front()->getSegmentParser()->getAvailableSamples(entries);
            framesPerSegment = static_cast<int>(entries.size());
            if (!forward && (static_cast<long>(m_iframeHolder.front()->getSegmentId()) <= static_cast<long>(m_currentVideoRange.start))) {
                raiseEndIfDone = true;
            }
        }

        if((framesPerSegment == 0) && (!m_iframeHolder.empty())){
            // A check to prevent crashes on those occasions when incoming segment metadata is incomplete
            // due to which samples are not available.
            LOG_ERROR("No samples within the segment to deliver.");
            m_mustRaiseEnd = m_mustRaiseEnd || raiseEndIfDone;
            doneWithSegment();
        } else if ((m_fileParser->getDashTrickModeType() == ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS)) {
            // using the same Event "EDispatchFrame" event for i-frame adaptation also,so
            // re route them to dispatchFrameUsingIframeStream
            LOG_LOW("routing the request to dispatchFrameUsingIframeStream");
            dispatchFrameUsingIframeStream(handle, arrivedTime);
        } else if (!m_iframeHolder.empty()) {
            // Check if we still think we should dispatch a frame
            const int speed = abs(m_currentTrickModeState.m_trickModeSpeedDirection);
            DurationMs timeToDelay = 0;
            const DurationMs elapsedTimeMs = arrivedTime - m_iframeDeliveryMarker;
            const DurationMs progressMadeMs = elapsedTimeMs * (speed/1000);
            DurationMs segDur = 0;
            m_iframeHolder.front()->getSegmentDurationMs(segDur);
            double millisecondsPerFrame = static_cast<double>(segDur) / framesPerSegment;

            int iframesPerSegment = 1; //initiliaze to 1 as minumum 1 iframe need to be delivered per downloaded segment.
            int iframeSelectionGap = static_cast<int >(abs(m_currentTrickModeState.m_trickModeSpeedDirection)/m_sessionConfig._cappedIframeToDeliver);
            iframesPerSegment = porting::max(iframesPerSegment,static_cast <int>(segDur / iframeSelectionGap));
            LOG_LOW("iframeSelectionGap= " + porting::lexical_cast<porting::string>(iframeSelectionGap)+
                " iframesPerSegment= " + porting::lexical_cast<porting::string>(iframesPerSegment));

            const DurationMs delayUntilNextDelivery = porting::max(m_minDelayBetweenIframesMs, static_cast<DurationMs>(millisecondsPerFrame / (speed/MILLISECONDS_IN_SECOND)));

            // Check if we have satisfied the minimum delivery time
            uint32_t sampleOffset = 0;
            if (elapsedTimeMs >= delayUntilNextDelivery ) {
                DurationMs durationUntilFrameMs = 0;
                // get the iframe to deliver. Note if this is the very start of trick modes, take the very first frame
                LOG_LOW("Before calling getNextIframeNo, offset is " + porting::lexical_cast<porting::string>(m_iframeOffset) + " m_iframeDeliveryMarker is " + porting::lexical_cast<porting::string>(m_iframeDeliveryMarker) + " arrivedTime is " + porting::lexical_cast<porting::string>(arrivedTime) + " elapsedTimeMs is " + porting::lexical_cast<porting::string>(elapsedTimeMs) + " progressMadeMs is " + porting::lexical_cast<porting::string>(progressMadeMs) + " Offset being passed is " + porting::lexical_cast<porting::string>(m_iframeOffset));
                int entryNumber =
                  m_iframeHolder.front()->getSegmentParser()->getNextIframeNo(
                    m_iframeOffset,
                    m_iframeDeliveryMarker == 0 ? static_cast<DurationMs>(m_iframeDeliveryMarker) : progressMadeMs - m_dataSkippedMs,
                    forward,
                    durationUntilFrameMs, sampleOffset, true);

                //if 1 iframe per segment to be delivered then use only 1st entry. this is applicable to high trick speed like speed > segment duration*2
                if(iframesPerSegment == 1){
                    entryNumber = 0;
                }
                LOG_LOW("Iframe entryNumber=" + porting::lexical_cast<porting::string>(entryNumber));
                if (entryNumber >= 0 && entryNumber < framesPerSegment) {
                    m_iframeDeliveryMarker = arrivedTime;
                    m_dataSkippedMs = 0;
                    iso14496_12::SampleEntry sampToSend = entries.at(entryNumber);
                    m_SampleOffsetOfLastDeliveredIDR = sampleOffset;
                    HttpCallbackAdaptor* adaptor = handle->getAdaptor();
                    Fragment f;
                    uint64_t remainingBytes = sampToSend.sampleSC.getRemainingBytes();
                    while (remainingBytes > 0) {
                        ScatterListEntry sle = sampToSend.sampleSC.getContiguousBlock();
                        ABR_HTTP_TRANSFER_PIECE piece;
                        piece.data = const_cast<uint8_t*>(sle.m_basePointer);
                        piece.dataByteCount = static_cast<size_t>(sle.m_length);
                        // if the memory is actually contiguous, treat it as such
                        if (handle->isCircular() && !f.empty() && piece.data == f.back().data + f.back().dataByteCount) {
                            f.back().dataByteCount += piece.dataByteCount;
                        } else {
                            f.push_back(piece);
                        }
                        sampToSend.sampleSC.move(sle.m_length);
                        remainingBytes = sampToSend.sampleSC.getRemainingBytes();
                    }

                    porting::shared_ptr<DeliveryData> data = adaptor->addData(handle, f, true);
                    porting::shared_ptr<DownloadableSegment> downloadableSegment = m_iframeHolder.front();
                    if(m_streamState[ABR_STREAM_VIDEO].isFirstIframe()) {
                        downloadableSegment->setIsFirst();
                    }
                    m_streamState[ABR_STREAM_VIDEO].setFirstIframe(false);

                    porting::shared_ptr<Chunk> chunk(
                        new Chunk(downloadableSegment,
                        Chunk::VIDEO_IFRAME,
                        Chunk::REQUIRES_PACING,
                        data->getCyclicObjectData(),
                        adaptor,
                        0,
                        1000000,
                        entryNumber,
                        sampleOffset,
                        isTheNextSegmentFromDifferentPeriod(ABR_STREAM_VIDEO)
                                  ? ABR_STREAM_INFO_LAST_OF_A_PERIOD
                                  : ABR_STREAM_INFO_CLEAR_FLAGS));

                    // Check if this iframe is the first thing ever to be delivered, if so we need to mark it as such
                    if (!m_slot.haveDeliveredVideo()) {
                        chunk->getDownloadableSegment()->setIsFirst();
                        m_slot.notifyIframeDelivery();
                    }
                    chunk->split();
                    m_deliveryQueue.publish(chunk);
                    // If the frame we dispatched was the first/last (depending on direction) we can assume we are done with this segment
                    if ((forward && entryNumber == static_cast<int>(entries.size()-1))
                        || (!forward && entryNumber == 0)) {
                        LOG_LOW("Sent final iframe from this segment.");
                        /*
                            This case is applicable to restart service,
                            During reverse trickmode if no more iframes to deliver and segment 0 already delivered
                            then can raise End of Stream instead of doing the same after manifest reload complete,
                            because manifest reload itself is not required for restart service.
                        */
                        m_mustRaiseEnd = m_mustRaiseEnd || raiseEndIfDone;
                        doneWithSegment();
                    } else {
                        timeToDelay = delayUntilNextDelivery;
                    }
                } else {
                    LOG_LOW("No more iframes in this segment.");
                    m_SampleOffsetOfLastDeliveredIDR = 0;
                    m_mustRaiseEnd = m_mustRaiseEnd || raiseEndIfDone;
                    doneWithSegment();
                }
            } else {
                timeToDelay = delayUntilNextDelivery - elapsedTimeMs;
                LOG_LOW("Not ready for next iframe, timeToDelay = " + porting::lexical_cast<porting::string>(timeToDelay));
            }

            //If still in TM, and still in state streaming
            //add a new (delayed) eventQueue item
            if (m_state.isStreaming() &&
                isTrickModeActive() &&
                timeToDelay != 0) {
                porting::shared_ptr<EDispatchFrame> dispatchEvent(new EDispatchFrame(handle));
                m_eventQueue.queueDelayedEvent(timeToDelay, dispatchEvent);
            }
        }
    }

    void DashProtocol::doneWithSegment() {
        DurationMs segDur = 0;
        m_iframeHolder.front()->getSegmentDurationMs(segDur);
        m_dataSkippedMs += static_cast<DurationMs>(segDur);
        m_iframeHolder.pop_front();
        m_iframeOffset = 0;
        if (m_iframeHolder.empty() && m_mustRaiseEnd) {
            porting::shared_ptr<EEndOfStream> event(new EEndOfStream());
            m_eventQueue.queueEvent(event);
            m_slot.deliverEnd(m_deliveryQueue);
            m_mustRaiseEnd = false;
        }
    }

    /*
     * if number of video and audio segments are different, get the difference in duration
     */
    DurationMs DashProtocol::getOffsetFromVideo(ABR_STREAM_TYPE streamType, unsigned long index, unsigned long videoIndex) {
        DurationMs videoPresentationOffset = 0;
        DurationMs presentationOffset = 0;
        bool addAST = (ABR_ASSET_TYPE_LIVE == m_sessionConfig._assetTypeHint);
        videoPresentationOffset = m_fileParser->getSegmentPresentationTimeline(
                                                        m_currentPlaylists[ABR_STREAM_VIDEO],
                                                        videoIndex,
                                                        addAST);
        presentationOffset = m_fileParser->getSegmentPresentationTimeline(
                                                        m_currentPlaylists[streamType],
                                                        index,
                                                        addAST);
        return (presentationOffset - videoPresentationOffset);

    }

    void DashProtocol::setLastSubchannelTriedToDownload(porting::vector<ABR_SUBCHANNEL_DETAIL>& subchannelDetails) {

        for (size_t i = 0; i < subchannelDetails.size(); ++i) {
            subchannelDetails[i]._canBeSelected = USE_SUBCHANNEL;

            if (subchannelDetails[i]._bitrateBps == static_cast<unsigned long>(m_bitrateOfLastVideoSegmentTriedToDownload)) {
                subchannelDetails[i]._canBeSelected = CURRENT_SUBCHANNEL;
            }
        }
    }

    void DashProtocol::moveSegmentAfterFallingOffStartOfRange(porting::uint64_t& nextSegment, unsigned long segmentAtStartOfRange, ABR_STREAM_TYPE streamType) {
        LOG_LOW("Next segment was " + porting::lexical_cast<porting::string>(nextSegment) + " but fell off start of playlist for " + to_string(streamType));
        if (isDynamicallyUpdating()) {
            // TODO: check retune types.
            porting::shared_ptr<ExSeekRequest> reTunetoLive(new ExSeekRequest(0, ABR_POSITION_START_POINT));
            m_eventQueue.queueEvent(reTunetoLive);
            LOG_LOW("Re-positioning to live.");
        } else {
            nextSegment = segmentAtStartOfRange;
            LOG_LOW("Moving to segment " + porting::lexical_cast<porting::string>(nextSegment));
        }
    }

    void DashProtocol::moveSegmentAfterFallingOffLivePoint(porting::uint64_t& nextSegment, ABR_STREAM_TYPE streamType) {
        LOG_LOW("m_retuneType:"+porting::lexical_cast<porting::string>(m_retuneType));
        if (RETUNE_TO_LIVE_POINT == m_retuneType && isDynamicallyUpdating() && (m_downloadAfterFreshPlaylist.find(streamType) == m_downloadAfterFreshPlaylist.end()))
        {
            DurationMs livePosition = 0;
            unsigned long sequenceNoAtlivePoint = 0;
            if (m_fileParser->getLivePosition(m_currentPlaylists[streamType], livePosition, m_bandwidthPolicy, &sequenceNoAtlivePoint) &&
                nextSegment < sequenceNoAtlivePoint) {
                // History:
                // - The ABR client's download point behind due to different reasons (they have to be individually taken up).
                // - The skip forward was done the when the playback falls behind the live position (not the edge).
                // - This was updated to consider another threshold instead of the live position, vis. half the
                //   TSB/sliding window.
                // - This was further updated to deal with a skew between different streams.
                // - Seeing more 'falling off' for just one stream - next step would have been to 'sync-up' all three but
                //   that is what seek to live point gives us.

                DurationMs timeUntilNextSegment = 0;
                m_fileParser->getTimeUntilSegment(m_currentPlaylists[streamType], static_cast<unsigned long>(nextSegment), timeUntilNextSegment);

                DurationMs diffBetweenNextAndLive  = (livePosition-timeUntilNextSegment);
                DurationMs timeShiftbufferDepth = m_fileParser->getTimeShiftBufferDepthMs();
                LOG_LOW(" seq:"+porting::lexical_cast<porting::string>(nextSegment)+
                        " seq_live:"+porting::lexical_cast<porting::string>(sequenceNoAtlivePoint)+
                        " livePosition:"+porting::lexical_cast<porting::string>(livePosition)+
                        " timeUntilNextSegment:"+porting::lexical_cast<porting::string>(timeUntilNextSegment)+
                        " diffBetweenNextAndLive:"+porting::lexical_cast<porting::string>(diffBetweenNextAndLive)+
                        " timeShiftbufferDepth: " + porting::lexical_cast<porting::string>(timeShiftbufferDepth));

                // skipping the segment causes the A/V freeze during smooth playback,
                // skip the segments only if maximum gap between download point and suggestedLivePosition
                // more than 50% of timeShiftbufferDepth or
                // if audio segment duration is not align with video segment duration e.g.
                // video segment duration is 6 sec but audio segments duration are 5973 ms,6016 ms,5974ms etc.
                // then diffBetweenNextAndLive from selected segment will be closer (29870 ms or 30080) to 50% of buffer depth(30000) instead of just 50%
                // so adjustment of +/-150ms (experimental value) will help to decide correct audio segment.
                DurationMs adjustment = diffBetweenNextAndLive - (timeShiftbufferDepth / 2) ;
                if ((( -150 < adjustment ) && ( 150 > adjustment )) || ( diffBetweenNextAndLive >= ( timeShiftbufferDepth/2))) {
                    LOG_LOW("Next segment was " + porting::lexical_cast<porting::string>(nextSegment)
                            + " but fell off live point for " + to_string(streamType) + ", retuning. Would have moved to "
                            + porting::lexical_cast<porting::string>(sequenceNoAtlivePoint));
                    // nextSegment = sequenceNoAtlivePoint;
                    // Queue event to seek to retune to live.
                    porting::shared_ptr<ExSeekRequest> reTunetoLive(new ExSeekRequest(0, ABR_POSITION_START_POINT));
                    m_eventQueue.queueEvent(reTunetoLive);
                }
            }
        }
    }

    void DashProtocol::findRetuneType() {
        DurationMs livePosition = 0;
        if (isDynamicallyUpdating() &&
                m_fileParser->getLivePosition(
                        m_currentPlaylists[ABR_STREAM_VIDEO],
                        livePosition,
                        m_bandwidthPolicy)) {
            DashSegmentRange range = m_fileParser->getSegmentRange(m_currentPlaylists[ABR_STREAM_VIDEO]);
            DurationMs timeUntilFirstAvailableSegment = 0;
            if (range.start > 0) {
                m_fileParser->getTimeUntilSegment(m_currentPlaylists[ABR_STREAM_VIDEO], range.start, timeUntilFirstAvailableSegment);
            }
            LOG_LOW(
                "timeUntilFirstAvailableSegment:" + porting::lexical_cast<porting::string>(timeUntilFirstAvailableSegment) +
                " livePosition:" + porting::lexical_cast<porting::string>(livePosition) +
                " final livePosition:" + porting::lexical_cast<porting::string>(livePosition - timeUntilFirstAvailableSegment));
            setRetuneType(livePosition - timeUntilFirstAvailableSegment);
        }
    }

    porting::string DashProtocol::formatUniqueIdString(DurationMs segmentPosition, porting::string streamLabel, unsigned long segmentId, porting::string keyFileName)
    {
        // Our unique ID string is just a concatenation of the various input strings and numbers...

        porting::string idString = porting::lexical_cast<porting::string>(segmentPosition) + " "
            + streamLabel + " "
            + porting::lexical_cast<porting::string>(segmentId) + " "
            + keyFileName;

        LOG_LOW("Creating ID string " + idString + " for segment download");

        return idString;
    }

    bool DashProtocol::isTheNextSegmentFromDifferentPeriod(ABR_STREAM_TYPE streamType, uint64_t segmentId, uint64_t nextSegmentId)
    {
        using porting::lexical_cast; using porting::string;
        uint64_t current = segmentId, next = nextSegmentId;
        bool differentPeriods = false;

        if (m_currentPlaylists[streamType].empty()) {
            // No fruit
            return differentPeriods;
        }

        porting::list<porting::shared_ptr<DownloadableSegment> >::iterator nextInHolder = m_iframeHolder.begin();

        if (INVALID_SEGMENT == current) {
            // Use the 'current' download's segment id.
            current = m_streamState[streamType].getCurrentDownload().getSegmentId();

            // In I-Frame TM, use involve frame dispatch states in finding the 'current' (when segementId param is not passed).
            if (m_currentTrickModeState.m_trickModeType == ABR_TRICK_MODE_TYPE_IFRAME) {
                if (nextInHolder != m_iframeHolder.end()) {
                    current = (*nextInHolder)->getSegmentId();
                }
            }
        }

        if (INVALID_SEGMENT == next) {
            // Consider succeeding or preceeding one as the 'next'
            next = current + ((m_currentTrickModeState.m_trickModeSpeedDirection >= 0) ? 1 : -1);

            // In I-Frame TM, involve frame dispatch states in finding the 'next'.
            if (m_currentTrickModeState.m_trickModeType == ABR_TRICK_MODE_TYPE_IFRAME) {
                // Use next download as the 'default' in case iframe segment queue turns out to be useless.
                next = m_streamState[streamType].getNextDownload().getSegmentId();

                int index = 0;
                // Check for presence of a second element in iframe queue and use its ID as the 'next'
                for (; (nextInHolder != m_iframeHolder.end()) && (index < 1); nextInHolder ++, index++);

                if ((index > 0) && (nextInHolder != m_iframeHolder.end()))
                {
                    // Peeking into the iframe segment queue (we need the second one).
                    next = (*nextInHolder)->getSegmentId();
                }
            }
        }

        string p1 = m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[streamType], static_cast<unsigned long>(current));
        string p2 = m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[streamType], static_cast<unsigned long>(next));
        differentPeriods = !p1.empty() && !p2.empty() && (p1 != p2);
        LOG_MESSAGE("For stream type " + to_string(streamType)
                    + " segment #" + lexical_cast<string>(current) + ((INVALID_SEGMENT == segmentId) ? " (current download)" : "")
                    + " and segment #" + lexical_cast<string>(next) + + ((INVALID_SEGMENT == nextSegmentId) ? " (next)" : " (specified)")
                    + " pertain to " + (differentPeriods ? "different" : "same") + " periods, " + p1 + " and " + p2);
        return differentPeriods;
    }

    void DashProtocol::checkTrickModeParameters(unsigned long &segmentNum) {
        if ((m_sessionConfig._abrDashTrickModeType == ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS) &&
            isTrickModeActive()){

            m_fileParser->setDashTrickModeType(ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS);
            porting::string checkLabel;
            unsigned long segmentNumIFrame = 0;
            DurationMs videoTimeUntilSegment = 0;
            segmentNumIFrame = m_fileParser->getSegmentIndexForGivenSeekPosition(
                                                                    m_positionCalc->getRequestedSeekFromPlaylistStart(),
                                                                    m_currentPlaylists[ABR_STREAM_VIDEO],
                                                                    videoTimeUntilSegment);
            checkLabel = m_fileParser->getSegmentLabel(checkLabel, segmentNumIFrame, 0 );

            if(m_fileParser->checkForIframeAdaptationSet(checkLabel)) {
                LOG_MESSAGE("IFrame Adaptation set stream label: " + checkLabel + " for IFrame segment number: " +
                            porting::lexical_cast<porting::string>(segmentNumIFrame) +
                            " corresponding video segment number: " + porting::lexical_cast<porting::string>(segmentNum));
                segmentNum = segmentNumIFrame;
                m_applicableLabelForRefreshSubchannelToConsider = checkLabel;
            } else {
                m_fileParser->setDashTrickModeType(ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS);
                LOG_MESSAGE("Disabled IFrame trick mode.");
                m_applicableLabelForRefreshSubchannelToConsider = m_fileParser->getSegmentLabel(m_currentPlaylists[ABR_STREAM_VIDEO], segmentNum, 0 );
            }
        } else {
            m_applicableLabelForRefreshSubchannelToConsider = m_fileParser->getSegmentLabel(m_currentPlaylists[ABR_STREAM_VIDEO], segmentNum, 0 );
        }
    }

    porting::pair<porting::uint64_t, bool> DashProtocol::advanceSegmentId(ABR_STREAM_TYPE streamType,
                                                     porting::uint64_t nextPossibleSegmentId,
                                                     int trickSpeedDirection,
                                                     porting::string& currentApplicablePeriod,
                                                     porting::string& periodIdForNextSegment)
    {
        if (currentApplicablePeriod == periodIdForNextSegment) {
            return porting::pair<porting::uint64_t, bool>(nextPossibleSegmentId, false);
        }

        porting::uint64_t targetSegment = nextPossibleSegmentId;
        porting::string targetPeriodID = periodIdForNextSegment;
        int skipCount = 0;

        while (true) {
            // Ask Host repeatedly till you get a continue or end up outside the segment range.
            ABR_PERIOD_TRANSITION_OPTION action = m_callbacks.handlePeriodTransition(streamType, currentApplicablePeriod, targetPeriodID);

            if (action == ABR_PERIOD_TRANSITION_SKIP) {
                unsigned long skippedTarget = (unsigned long)(-1);
                LOG_LOW("handlePeriodTransition('"+ currentApplicablePeriod +"','" + targetPeriodID + "') = SKIP");
                m_fileParser->getSegmentIndexSkippingPeriods(m_currentPlaylists[streamType], static_cast<unsigned long>(targetSegment), 1,
                                                             (trickSpeedDirection > 0), skippedTarget, targetPeriodID);
                if (skippedTarget != (unsigned long)(-1)) {
                    LOG_LOW("Skipped for " + to_string(streamType) + " to segment="
                            + porting::lexical_cast<porting::string>(skippedTarget) + " Period ("+targetPeriodID+")");
                    targetSegment = skippedTarget;
                } else {
                    LOG_WARNING("Could not skip one period when asked (from segment="
                                + porting::lexical_cast<porting::string>(targetSegment)
                                + "), possibly end of stream.");
                    targetSegment = INVALID_SEGMENT;
                    break;
                }
                skipCount ++;
            } else {
                LOG_LOW("handlePeriodTransition('"+ currentApplicablePeriod +"','" + targetPeriodID + "') = CONTINUE");
                break;
            }
        }
        periodIdForNextSegment = targetPeriodID;
        return porting::pair<porting::uint64_t, bool>(targetSegment, skipCount > 0);
    }

    void DashProtocol::checkNextSegment(ABR_STREAM_TYPE streamType, porting::uint64_t &nextSegment, int trickSpeedDirection, porting::string& currentApplicablePeriod) {
        porting::uint64_t nextPossibleSegmentID = nextSegment + (trickSpeedDirection < 0 ? -1 : +1);
        LOG_LOW("checkNextSegment: finding next segment for " + porting::lexical_cast<porting::string>(nextSegment));

        if (isTrickModeActive()) {
            porting::string periodIdForNextsegment = m_fileParser->getPeriodIdForTheSegment(m_currentPlaylists[streamType], static_cast<unsigned long>(nextPossibleSegmentID));

            // In case of one or more skip, the resulting segment ID can be used as-is. So second element in the pair, which
            // indicates if *any* skipping happened, is used to by-pass the finer positioning that follows.
            // This bit will almost definitely be updated to support i-frame only adaptation-set based trickmode *and* skipping.
            porting::pair<porting::uint64_t, bool> skipRes = advanceSegmentId(streamType, nextPossibleSegmentID, trickSpeedDirection,
                                                                              currentApplicablePeriod, periodIdForNextsegment);
            nextPossibleSegmentID = skipRes.first;

            if (nextPossibleSegmentID != INVALID_SEGMENT
                && (! skipRes.second)
                // Depending upon the adaptation set choosen in the current period, we might have no period number.
                && ((currentApplicablePeriod != periodIdForNextsegment) || periodIdForNextsegment.empty())
                && ((m_fileParser->getNumberOfPeriods() > 1)
                    && (m_sessionConfig._abrDashTrickModeType == ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS))) {
                LOG_MESSAGE("Period Jump from " + m_currentApplicablePeriod + " to " + periodIdForNextsegment + " Next possible segment no: " +
                                                porting::lexical_cast<porting::string>(nextPossibleSegmentID));
                DurationMs currentPosition = 0;
                // Case when the adjacent period has IFrame adaptation set.
                if ((m_fileParser->getDashTrickModeType() ==  ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS) && !periodIdForNextsegment.empty()) {
                    porting::string streamLabel;
                    streamLabel = m_fileParser->getSegmentLabel(streamLabel, static_cast<unsigned long>(nextPossibleSegmentID), 0 );
                    if(m_fileParser->checkForIframeAdaptationSet(streamLabel)) {
                        nextSegment = nextPossibleSegmentID;
                        currentApplicablePeriod = periodIdForNextsegment;
                        LOG_LOW("checkNextSegment: setting nextSgment to " + porting::lexical_cast<porting::string>(nextSegment));
                        return;
                    }
                }
                porting::string streamLabel = m_currentPlaylists[streamType];
                streamLabel = m_fileParser->getSegmentLabel(streamLabel, static_cast<unsigned long>(nextSegment), 0 );
                porting::uint64_t currentSegmentDuration = m_fileParser->getSegmentDuration(streamLabel, static_cast<unsigned long>(nextSegment));
                m_fileParser->getTimeUntilSegment(streamLabel, static_cast<unsigned long>(nextSegment), currentPosition);
                ABR_DASH_TRICKMODE_TYPE dashTrickModeType = m_fileParser->getDashTrickModeType() == ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS ?
                                                            ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS : ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS;
                m_fileParser->setDashTrickModeType(dashTrickModeType);

                if(nextPossibleSegmentID != 0) {
                    DurationMs videoTimeUntilSegment = 0;
                    porting::uint64_t newPosition = 0;
                    if(trickSpeedDirection < 0) {
                        unsigned long segmentNumIFrame = m_fileParser->getSegmentIndexForGivenSeekPosition(currentPosition,
                                                                                             m_currentPlaylists[ABR_STREAM_VIDEO],
                                                                                             videoTimeUntilSegment);
                        porting::string checkLabel;
                        DurationMs prevSegDuration = m_fileParser->getSegmentDuration(checkLabel, segmentNumIFrame - 1);
                        newPosition = currentPosition - prevSegDuration;
                        LOG_LOW("Rewind. Prev Segment duration: " + porting::lexical_cast<porting::string>(prevSegDuration));
                    } else {
                        newPosition = currentPosition + currentSegmentDuration;
                        LOG_LOW("Forward. Current Segment duration: " + porting::lexical_cast<porting::string>(currentSegmentDuration));
                    }
                    nextSegment = m_fileParser->getSegmentIndexForGivenSeekPosition(newPosition,
                                                                                    m_currentPlaylists[ABR_STREAM_VIDEO],
                                                                                    videoTimeUntilSegment);
                    if (!periodIdForNextsegment.empty()) {
                        currentApplicablePeriod = periodIdForNextsegment;
                    } else {
                        porting::string nextSegmentStreamLabel;
                        nextSegmentStreamLabel = m_fileParser->getSegmentLabel(nextSegmentStreamLabel, static_cast<unsigned long>(nextSegment), 0 );
                        periodIdForNextsegment = m_fileParser->getPeriodIdForTheSegment(nextSegmentStreamLabel, static_cast<unsigned long>(nextSegment));
                        currentApplicablePeriod = periodIdForNextsegment;
                    }
                    LOG_LOW("checkNextSegment: setting nextSgment to " + porting::lexical_cast<porting::string>(nextSegment));
                    return;
                }
            }
        }

        nextSegment = nextPossibleSegmentID;
        LOG_LOW("checkNextSegment: setting nextSgment to " + porting::lexical_cast<porting::string>(nextSegment));
    }

    void DashProtocol::setupDownload(ABR_STREAM_TYPE streamType, const DurationMs& timeFromStartOfPlaylist, porting::uint64_t segmentId)
    {
        m_streamState[streamType].setCurrentDownload(DashProtocol::PerTypeState::DashSegmentDetails());
        m_streamState[streamType].setNextDownload(DashProtocol::PerTypeState::DashSegmentDetails());
        if (!m_currentPlaylists[streamType].empty()) {
            m_streamState[streamType].getNextDownload().setTimeFromStartOfPlaylist(timeFromStartOfPlaylist);
            m_streamState[streamType].getNextDownload().setSegmentId(segmentId);
            m_streamState[streamType].setCurrentDownload(m_streamState[streamType].getNextDownload());
        }
    }

    void DashProtocol::setupDownload(ABR_STREAM_TYPE streamType, DashProtocol::PerTypeState &state) {
        setupDownload(streamType, state.getCurrentDownload().getTimeFromStartOfPlaylist(), state.getCurrentDownload().getSegmentId());
    }

    void DashProtocol::handleUriFragment(const porting::string& requestUrl)
    {
        char* timeString = NULL;
        porting::string timeAnchorPeriod;
        porting::uint64_t timeAnchorTimeInMilliSecs = 0;

        size_t fragmentStart = requestUrl.find("#", 0);
        if(requestUrl.npos != fragmentStart)
        {
            fragmentStart++;
            porting::string fragment = requestUrl.substr(fragmentStart, requestUrl.npos);
            int n = static_cast<int>(fragment.length());
            char fragment_str[n+1];

            strcpy(fragment_str, fragment.c_str());
            char *ptr = strtok(fragment_str, "&");
            while(ptr !=NULL){
                // Check for Period info
                if(NULL != strstr(ptr, "period=")){
                    timeAnchorPeriod = ptr + strlen("period=");
                }
                //Check if time is specified as t=npt: (normal play time).
                else if(NULL != strstr(ptr, "t=npt:")){
                    timeString = ptr + strlen("t=npt:");
                }
                //Check if time is specified without npt string.
                else if(NULL != strstr(ptr, "t=")){
                    timeString = ptr + strlen("t=");
                }
                else{/*Empty*/}
                ptr = strtok(NULL, "&");
            }

            if(NULL != timeString)
            {
                /*Now convert the time string into milliseconds.
                Time could be represented in following formats. Parsing works for all the below formats
                Please refer https://www.w3.org/TR/media-frags/#naming-time

                t=npt:120.5  //seconds only
                t=npt:02:30 //minutes and seconds
                t=npt:2:02:30 //hours, minutes and seconds
                t=120.5
                t=02:30
                t=2:02:30
                */

                std::vector <std::string> tokens;

                ptr = strtok(timeString, ":");
                while(ptr !=NULL){
                    tokens.push_back(ptr);
                    ptr = strtok(NULL, ":");
                }

                int i = 0, idx;
                for(std::vector<std::string>::reverse_iterator it = tokens.rbegin(); it != tokens.rend(); it++,i++)                {
                    idx = static_cast<int>(tokens.size()) - 1 - static_cast<int>(it - tokens.rbegin());
                    if(i==0)                    {
                        double seconds = strtod(tokens[idx].c_str(), NULL);
                        timeAnchorTimeInMilliSecs = static_cast<porting::uint64_t>(seconds*1000);
                    }
                    else if(i==1)                    {
                        unsigned long int minutes = strtol(tokens[idx].c_str(), NULL,10);
                        timeAnchorTimeInMilliSecs += (minutes*60*1000);
                    }
                    else if(i==2)                    {
                        unsigned long int hours = strtol(tokens[idx].c_str(), NULL,10);
                        timeAnchorTimeInMilliSecs += (hours*3600*1000);
                    }
                    else{/*Empty*/}
                }
            }

            porting::uint64_t seekPosition = 0;
            if(!timeAnchorPeriod.empty()){ /*If period id is mentioned create seek request only if period is found*/
                seekPosition = m_fileParser->getAbsoluteTimeFromPeriod(timeAnchorPeriod, timeAnchorTimeInMilliSecs);
                porting::shared_ptr<ExSeekRequest> event(new ExSeekRequest(seekPosition, ABR_POSITION_START_POINT));
                m_eventQueue.queueEvent(event);
            }
            else{ /*If period id is not mentioned in fragment, Seek to specified time from start*/
                seekPosition = timeAnchorTimeInMilliSecs;
                porting::shared_ptr<ExSeekRequest> event(new ExSeekRequest(seekPosition, ABR_POSITION_START_POINT));
                m_eventQueue.queueEvent(event);
            }
            LOG_MESSAGE("Time Anchor fragment found in URI. Seeking to position: " + porting::lexical_cast<porting::string>(seekPosition));
        }

    }
} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_DASH_MPD_SUPPORT

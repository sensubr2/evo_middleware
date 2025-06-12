/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "HlsProtocol.h"

#include <stdlib.h> // for abs()

#include "LabelStreams.h"
#include "DownloadableSegment.h"
#include "SyncContextFactory.h"
#include "AsyncToSyncChunkAdaptor.h"
#include "TimedWorkQueue.h"
#include "TSPacket.h"
#include "Casts.h"

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

namespace abr {

#if defined(__GNUC__) || (defined(_MSC_VER) && (_MSC_VER >= 1900))
    // GCC (and C++ standard?) require INVALID_SEGMENT to be defined somewhere if we want to use it in this file, otherwise linking fails with undefined value
    // VS accepts it as a compile time only value, otherwise linking fails with multiply-defined values
    const porting::uint64_t CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT;
#endif

    HlsProtocol::HlsProtocol(ABR_SESSION session,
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
                             , m_pendingDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING)
                             , m_lastSegmentRetryInstruction(ABR_DONT_RETRY)
    {
        LOG_MESSAGE("Constructing HlsProtocol with source url " + requestUrl + " and last download location " + actualUrl);

        /// TODO_TechDebt: m_sourceUrl or m_baseUrl here? change in behaviour for UrlBuilder?
        Uri basePath = m_baseUrl.removeFilename();
        m_fileParser.reset(new m3u8::M3u8FileParser(basePath, m_baseUrl.getFileName(), MANIFEST_M3U8, 0, 0, sessionConfig._sessionType));

        m_streamState[ABR_STREAM_VIDEO] = PerTypeState(ABR_STREAM_VIDEO);
        m_streamState[ABR_STREAM_AUDIO] = PerTypeState(ABR_STREAM_AUDIO);
        m_streamState[ABR_STREAM_SUBTITLE] = PerTypeState(ABR_STREAM_SUBTITLE);

        createDecryptBuffers();

        m_dateRanges.reset(new m3u8::DateRanges);

        (void)m_fileParser->parseDocument(m_dateRanges, document, m_baseUrl, responseTime, "");
        m_maxIframetoDeliver =  static_cast<unsigned int>(m_sessionConfig._cappedIframeToDeliver);
        m_demux.reset(new iso13818_1::SimpleTsDemux(&m_picFinder, &m_pesFinder));
        m_targetSeekPosition = -1;
    }

    HlsProtocol::~HlsProtocol() {
        LOG_MILESTONE("Destroying HlsProtocol");
    }

    void HlsProtocol::reloadMasterPlaylist(const AbsoluteTimeValue currentTime,
                                           const porting::string& requestUrl,
                                           const porting::string& actualUrl,
                                           const porting::vector<char>& document,
                                           const porting::string& responseTime)
    {
        LOG_MILESTONE("Reloading HlsProtocol: source url " + static_cast<const porting::string&>(m_sourceUrl) + " from new location " + static_cast<const porting::string&>(requestUrl));

        m_sourceUrl = Uri(requestUrl);
        m_baseUrl = Uri(actualUrl); // new actual url

        // Set the stream states to "SWITCH_PLAYLIST" so that we know to locate the
        // same position in the new subchannel playlists.
        // clear reload state, since the number of segments in the playlist may have changed
        // If the reload of the master playlist was triggered by a CDN change for an A/V
        // component transfer then we want to set ChangingLabelSameFragment to be true so
        // that we go on to the next fragment, whereas if this was triggered by a CDN change
        // for a playlist download then we want to set ChangingLabelSameFragment to FALSE so
        // that we don't attempt to download the same fragment twice.
        if (m_streamState[ABR_STREAM_VIDEO].getFlowState() != PerTypeState::SWITCH_PLAYLIST) {
            m_streamState[ABR_STREAM_VIDEO].setFlowState(PerTypeState::SWITCH_PLAYLIST);
            m_streamState[ABR_STREAM_VIDEO].setChangingLabelSameFragment(true);
        }
        m_streamState[ABR_STREAM_VIDEO].resetPlaylistReloadState();

        if (m_streamState[ABR_STREAM_AUDIO].getFlowState() != PerTypeState::SWITCH_PLAYLIST) {
            m_streamState[ABR_STREAM_AUDIO].setFlowState(PerTypeState::SWITCH_PLAYLIST);
            m_streamState[ABR_STREAM_AUDIO].setChangingLabelSameFragment(true);
        }
        m_streamState[ABR_STREAM_AUDIO].resetPlaylistReloadState();

        if (m_streamState[ABR_STREAM_SUBTITLE].getFlowState() != PerTypeState::SWITCH_PLAYLIST) {
            m_streamState[ABR_STREAM_SUBTITLE].setFlowState(PerTypeState::SWITCH_PLAYLIST);
            m_streamState[ABR_STREAM_SUBTITLE].setChangingLabelSameFragment(true);
        }
        m_streamState[ABR_STREAM_SUBTITLE].resetPlaylistReloadState();

        Uri basePath = m_baseUrl.removeFilename();
        m_fileParser.reset(new m3u8::M3u8FileParser(basePath, m_baseUrl.getFileName(), MANIFEST_M3U8, 0, 0, m_sessionConfig._sessionType));

        // Re-parse the document
        if (!m_fileParser->parseDocument(m_dateRanges, document, m_baseUrl, responseTime, ""))
        {
            // parsing of this playlist failed
            LOG_ERROR("Reload Master Playlist is broken!");
        }

        // Force reload of all subchannels
        m_fileParser->forceReloadAfterMasterPlaylistReload();

        (void)refreshSubchannels();
        (void)refreshStreams();

        // Complete the cancel before attempting to start the new document transfers
        m_state.cancelComplete();

        LOG_MESSAGE("Position: Starting playlist downloads");
        bool startedTransfer = false;
        startedTransfer = startPlaylistDownloadsForActiveStreams(currentTime);

        if(m_positionCalc->hasTargetPositionFromPlaylistStart()) {
            // see if there are any streams we can start fragment downloads for
            if(startFragmentDownloadsForActiveStreams(currentTime)) {
                startedTransfer = true;
            }
        }

        if(!startedTransfer) {
            LOG_ERROR("Reload Master Playlist isn't doing anything!");
            // This is fatal to playback!
            LOG_ERROR("Reload Master Playlist is broken!");

            // go to seekableidle state
            m_slot.deliverEnd(m_deliveryQueue);
            m_callbacks.goToIdleState(true);
        }
    }

    void HlsProtocol::deliveryModeChanged(const AbsoluteTimeValue currentTime, ABR_DELIVERY_MODE newDeliveryMode) {
        const ABR_DELIVERY_MODE oldDeliveryMode = m_pendingDeliveryMode;
        m_pendingDeliveryMode = newDeliveryMode;
        if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_pendingDeliveryMode) {
            // We need to change the delivery mode to resync immediately as there might
            // not be a reload or a download in this case in order for the mode to change.
            checkDeliveryMode();
        }
        if(newDeliveryMode == ABR_DELIVERY_MODE_PAUSED) {
            LOG_LOW("Hls Pausing Delivery");
            // takes effect next time we start a slot
            if(oldDeliveryMode != ABR_DELIVERY_MODE_PAUSED && isTrickModeActive()) {
                // Queue event to seek to reset trick mode state.
                porting::shared_ptr<ExSeekRequest> resetTrickMode(new ExSeekRequest(0, ABR_POSITION_RELATIVE));
                m_eventQueue.queueEvent(resetTrickMode);
            }
            if (m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
                m_isAtVLP = false;
            }
        }
        if(oldDeliveryMode == ABR_DELIVERY_MODE_PAUSED) {
            LOG_LOW("Hls Unpausing Delivery");
            setRetuneType(RETUNE_TO_START_OF_REVIEW_BUFFER);
            // takes effect next time we start a slot
            if(m_state.isStreaming()) {
                // if we are streaming and we were paused we should be downloading playlists periodically
                // attempt to abort queued playlist reloads and get on with downloading segments straight away
                int numActive = 0;
                int numTransfering = 0;
                for(porting::list<ABR_STREAM_TYPE>::const_iterator streamIt = StreamTypeList.begin(); streamIt != StreamTypeList.end(); ++streamIt) {
                    PerTypeState& state = m_streamState[*streamIt];
                    if(state.getFlowState() != PerTypeState::INACTIVE_STREAM) {
                        ++numActive;
                        if(state.isActivePlaylistTransfer()) {
                            LOG_LOW(to_string(*streamIt) + ": Playlist transfer currently active");
                            ++numTransfering;
                        } else if (state.hasPendingReloadTask()) {
                            LOG_LOW(to_string(*streamIt) + ": Pending task found");
                            // said we had an active transfer but it was a lie, really a pending reload
                            /// @TODO_TechDebt activePlaylistTransfer and pendingReloadTask are confusing and difficult to use, refactor
                            if (!state.cancelPendingReloadTask()) {
                                ++numTransfering;
                                LOG_LOW(to_string(*streamIt) + ": Too late to cancel pending playlist reload");
                            } else {
                                // cancelled
                                LOG_LOW(to_string(*streamIt) + ": Cancelled pending playlist reload");
                            }
                        } else if(state.isActiveFragmentTransfer()) {
                            // might be doing a deferred fragment transfer, but currently only delays 500ms and only happens after a failed download
                            // unlikely to be happening while paused
                            LOG_LOW(to_string(*streamIt) + ": Fragment transfer currently active");
                            ++numTransfering;
                        } else {
                            // not doing much
                        }
                    }
                }

                if(m_pendingNetworkOffPeriod) {
                    if(!m_pendingNetworkOffPeriod->cancel()) {
                        ++numTransfering;
                    }
                    m_pendingNetworkOffPeriod.reset();
                }

                if(numTransfering == 0 && numActive > 0) {
                    LOG_MESSAGE("Restarting downloads due to unpause request");
                    if (!m_slot.hasBeenDelivered()) {
                        LOG_MESSAGE("Rewinding incomplete slot");
                        // undo whatever processing was being done so the slot can be retried
                        // This assumes the first download location for each stream is where the slot started
                        // will not work as expected if we didn't try to download anything for a stream,
                        // or if the target position changed after the first download attempt
                        // Falls back to using the same segment we last downloaded
                        // Potential for a/v sync problems?
                        for (porting::list<ABR_STREAM_TYPE>::const_iterator streamIt = StreamTypeList.begin(); streamIt != StreamTypeList.end(); ++streamIt) {
                            PerTypeState& state = m_streamState[*streamIt];
                            if (state.getFlowState() != PerTypeState::INACTIVE_STREAM) {
                                state.setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_SEQUENCE_ID);
                                if (state.getFirstDownloadOfSlot().getSegmentId() != CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT) {
                                    if (state.getFirstDownloadOfSlot().getSegmentId() != state.getCurrentDownload().getSegmentId()) {
                                        LOG_MESSAGE(to_string(*streamIt) + ": Last segment download was: " + state.getCurrentDownload().getUriDetails().getAbsoluteUri().toString() + " but rewinding to " + state.getFirstDownloadOfSlot().getUriDetails().getAbsoluteUri().toString());
                                    } else {
                                        LOG_MESSAGE(to_string(*streamIt) + ": Last segment download rewinding to " + state.getCurrentDownload().getUriDetails().getAbsoluteUri().toString());
                                    }
                                    state.getNextDownload().setSegmentId(state.getFirstDownloadOfSlot().getSegmentId());
                                } else {
                                    LOG_MESSAGE(to_string(*streamIt) + ": Last segment download rewinding to " + state.getCurrentDownload().getUriDetails().getAbsoluteUri().toString());
                                    //If the current downloaded segment Id is invalid, there is no point setting that as next downloaded Id.
                                    //This can happen for case where subtitle is enabled while in paused state. So effectively there is no current
                                    //download details. In such case, let's get the target Segment Id by time, instead of by segment Id, because in
                                    //case of subtitle enabling, target time would be already set.
                                    if( state.getCurrentDownload().getSegmentId() == CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT ) {
                                        LOG_MESSAGE("Setting the flow state to locate by time as current segment is invalid")
                                        state.setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_TIME);
                                    } else {
                                        state.getNextDownload().setSegmentId(state.getCurrentDownload().getSegmentId());
                                    }
                                }
                                state.getNextDownload().setTargetSegmentPts(ABR_PTS_90_KHZ_UNDEFINED);
                                state.getLastSuccessfulDownload().setActualSegmentPts(ABR_PTS_90_KHZ_UNDEFINED);
                                state.setFragmentDownloadDelay(0);
                            }
                        }
                    }
                    startSlot(currentTime);
                }
            } else {
                LOG_LOW("Not streaming - unpause will take effect later");
            }
        }
    }

    void HlsProtocol::getIframeDetails(ABR_URI_REQUEST_INFO &uriRequestInfo) {
        LOG_WARNING("HLS - Not Implemented");
    }

    DurationMs HlsProtocol::getDownloadPositionFromStart(MemoryPoolType pool) {

        PerTypeState& state = m_streamState[MemoryPoolTypeToStreamType(pool)];

        // If we're downloading a byte range from the Uri then we may have downloaded
        // more data than specified in the manifest file in order to fetch IV data so
        // we need to take account of that here (removing it from the Uri details) in
        // order to be able to match the downloaded Uri byte range with that specified
        // in the manifest.
        ByteRangeUri uri = state.getCurrentDownload().getUriDetails();
        if (isTrickModeActive()) {
            if (state.getCurrentDownload().getPreprocessInfo().getEncryptionMethod() == crypt::ENCRYPTION_METHOD_AES_128) {
                PartialData& partialData(state.getCurrentDownload().getPreprocessInfo().getPartialData());
                ByteRange range(state.getCurrentDownload().getUriDetails().getByteRange());
                // Take the padding off the length
                range.setLength(range.getLength() - partialData.getPadding().getFront() - partialData.getPadding().getRear());
                // Take the padding from the Offset
                range.setOffset(range.getOffset() + partialData.getPadding().getFront());
                // Set the padding to 0
                range.setPadding(0);

                // Update the uri we're going to use for our query with the shortened range
                // so that it will match with the range in the manifest.
                uri.setByteRange(range);
            }
        }

        DurationMs positionFromStart = -1;
        if ((m_fileParser->getAssetType() != ABR_ASSET_TYPE_LIVE) ||
                // In trickmodes (live and otherwise) we don't track the amount of data delivered in
                // the deliverySlot class so we will just get the position from the fragment's position
                // within the manifest.
                (isTrickModeActive())) {
            if (!m_fileParser->getPositionByFragmentUriDetails(state.getCurrentDownload().getLabel(),
                uri,
                positionFromStart)) {
                LOG_ERROR("Failed to find current download in playlist, so couldn't supply a position");
                return 0;
            } else {
                return positionFromStart;
            }
        } else {

            if (!m_fileParser->getPositionByFragmentUriDetails(state.getCurrentDownload().getLabel(),
                uri,
                positionFromStart)) {
                LOG_ERROR("Failed to find current download in playlist, so couldn't supply a position");
            } else if (!state.durationFromStartBeenSet()) {
                LOG_MESSAGE("DurationFromStartatStart was unset, so setting to " + porting::lexical_cast<porting::string>(positionFromStart));
                state.setDurationFromStartAtStart(positionFromStart);
            }

            return state.getDurationFromStartAtStart() + m_slot.getTotalDelivered(MemoryPoolTypeToStreamType(pool));
        }
    }

    DurationMs HlsProtocol::getCurrentPosition(ABR_POSITION_TYPE mode) {

        // for live, get segment range, total duration, live position
        // take segment id from deliverer, find in range
        // if >= live position, then at end point (virtual only)
        // if not in range ?
        // if playlists have different ranges?

        DeliveryPosition delivererPosition = getDelivererPosition();
        if (delivererPosition.sequenceId.isDefault() && 0 == delivererPosition.timeSinceFlush) {
            LOG_MESSAGE("Deliverer has just flushed. Will use the last known position of the Deliverer.");
            delivererPosition = m_lastDelivererPosition;
            // timeSinceFlush must remain 0 though
            delivererPosition.timeSinceFlush = 0;
        } else {
            m_lastDelivererPosition = delivererPosition;
        }

        DurationMs timeFromStartOfBuffer = 0;
        DurationMs livePosition = 0;
        DurationMs timeFromStartOfBufferInitialSeek = 0;
        unsigned long start = 0, end = 0;

        if(!delivererPosition.sequenceId.isDefault() && !m_currentLoadedVideoPlaylist.empty()) {
            if (m_currentLoadedVideoPlaylist != delivererPosition.label) {
                // For Live content we want to use the freshest playlist so that the position is still reasonablely accurate
                LOG_MESSAGE("Getting segment position using latest playlist: " + m_currentLoadedVideoPlaylist +
                            ", instead of originating playlist for segment " + porting::lexical_cast<porting::string>(delivererPosition.sequenceId) +
                            " which was: " + delivererPosition.label);
            }
            (void) m_fileParser->getTimeUntilSegment(m_currentLoadedVideoPlaylist, delivererPosition.sequenceId, timeFromStartOfBuffer);
            if (!m_fileParser->getLivePosition(m_currentLoadedVideoPlaylist, livePosition, m_bandwidthPolicy)) {
                LOG_WARNING("Could not calculate live position. Current position might be wrong.");
            }
            m_fileParser->getSegmentRange(start, end, m_currentLoadedVideoPlaylist);
            if(delivererPosition.sequenceId < start) {
                // rough estimate of position from before current range, number of segments * average segment duration
                timeFromStartOfBuffer = -m_fileParser->getSegmentLengthMs(m_currentLoadedVideoPlaylist) * (static_cast<DurationMs>(start - delivererPosition.sequenceId));
            }

            porting::uint64_t segmentId = m_streamState[ABR_STREAM_VIDEO].getFirstSegmentId();
            if(segmentId != CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT) {
                (void) m_fileParser->getTimeUntilSegment(m_currentLoadedVideoPlaylist, static_cast<unsigned long>(segmentId), timeFromStartOfBufferInitialSeek);
            }
        }
        timeFromStartOfBuffer += delivererPosition.timeSinceStartOfChunk;

        if(m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
            if(mode == ABR_POSITION_REVIEW_BUFFER_START) {
                return timeFromStartOfBuffer;
            } else if(mode == ABR_POSITION_END_POINT) {
                if(m_sessionConfig._enableVirtualLivePoint) {
                    DurationMs calculatedPosition = (timeFromStartOfBuffer >= livePosition) ? 0 : (timeFromStartOfBuffer - livePosition);
                    if (m_isAtVLP) {
                        if (calculatedPosition > -m_fileParser->getSegmentLengthMs(m_currentPlaylists[ABR_STREAM_VIDEO])) {
                            // if calculated position is negative, but no more than 1 segment's duration behind live,
                            // return 0, as this is a small discrepancy we do not need to report
                            return 0;
                        } else {
                            return calculatedPosition;
                        }
                    } else {
                        return calculatedPosition;
                    }
                } else {
                    return timeFromStartOfBuffer - livePosition;
                }
            } else if(mode == ABR_POSITION_START_POINT) {
                return delivererPosition.timeSinceAssetChange;
            }
        }

        // add to attained position
        // convert to current mode
        return m_positionCalc->calculateCurrentPosition(delivererPosition.timeSinceFlush, timeFromStartOfBuffer, mode);
    }

    TuneResult HlsProtocol::completeTune(const AbsoluteTimeValue currentTime, bool queryOnly) {
        LOG_MILESTONE("Completing TUNE: source url " + static_cast<const porting::string&>(m_sourceUrl) + " and base download location " + static_cast<const porting::string&>(m_baseUrl));
        // Send RefreshSubchannels callback
        TuneResult result = TuneFailed;
        if (refreshSubchannels()) {
            // Send refreshStreams callback
            (void)refreshStreams();
            result = TuneComplete;
            /// @todo: send second refreshStreams callback once we know the average segment duration
        }
        return result;
    }

    TuneResult HlsProtocol::beginTune(const AbsoluteTimeValue currentTime) {
        LOG_MILESTONE("Starting TUNE: source url " + static_cast<const porting::string&>(m_sourceUrl) + " and base download location " + static_cast<const porting::string&>(m_baseUrl));
        m_state.tune();
        m_state.cancelComplete();

        checkDeliveryMode(true);

        m_initialTuneTime = currentTime;
        m_timeAtStartOfSlot = currentTime; // Initialise the slot time with a reasonable default, better than zero

        // reset delivery position
        m_progressSinceDeliveryStartMs = 0;

        bool success = m_fileParser->isValid();
        if (success) {
            // As a result of the initial integration of alternate/variant streams, we are deliberately going to limit the scope of the parsing to the master playlist
            // and require that it is fully populated with the available streams. On desktop, this is all that is required now that the PSI will always be encrypted.
            // As there hasn't been a STB integration yet, we can consider whether PSI parsing is required as a separate (reactive) story.

            // Update tune time in bandwidth policy

            m3u8::MediaPlaylistsUris playlists;
            m_fileParser->getPlaylistsUrls(playlists);
            // Deactivate all the available media playlists
            m_M3u8Timeline.deactivateInactiveMediaPlaylists(playlists);

            for(porting::list<ABR_STREAM_TYPE>::const_iterator streamIt = StreamTypeList.begin(); streamIt != StreamTypeList.end(); ++streamIt) {
                porting::string emptyUri;
                porting::shared_ptr<Chunk> uriUpdate = makeActiveUriChunk(*streamIt, emptyUri, 0);
                m_deliveryQueue.publish(uriUpdate);

                deactivateStream(m_streamState[*streamIt]);
            }

            m_parsedStreamDetails.clear();
            m_segmentParserPersistData.reset();
        } else {
            LOG_ERROR("Tune: Not a valid M3U8 playlist");
        }
        return success ? TuneStage1Complete : TuneFailed;
    }

    void HlsProtocol::initialiseTunePosition(SeekPosition seekPosition, bool skipFlush, const trick_mode::TrickModeConfiguration &tmc) {
        if(!skipFlush) {
            // stop playout of old content
            SyncContext context = m_callbacks.newContext();
            flush(context,tmc, true); // asset change
            // need to wait for flush to complete before accessing the buffer level
            context.waitForCompletion();
            // reset acquired byte count to zero for stats reporting
            m_totalDownloadSize = 0;
            m_assetDuration = 0;
            {
                porting::shared_ptr<Chunk> chunk = makeAcquiredBytesResetChunk();
                m_deliveryQueue.publish(chunk);
            }
            m_streamState[ABR_STREAM_VIDEO].unsetDurationFromStartAtStart();
            m_streamState[ABR_STREAM_AUDIO].unsetDurationFromStartAtStart();
            m_streamState[ABR_STREAM_SUBTITLE].unsetDurationFromStartAtStart();
        } else {
            /// @TODO do we need to support initial tune without flushing?
            // do we need to flush, is there anything in the deliverer yet?
        }
        m_deliveryPositionForLastSeek = DeliveryPosition();
        m_lastDelivererPosition = DeliveryPosition();

        // reset calculator, force reload
        m_positionCalc.reset(new PositioningCalculator(*this));

        m_slot.reset();

        m_positionCalc->requestSeek(seekPosition, 0, m_seekBounds);

        deactivateStream(m_streamState[ABR_STREAM_VIDEO]);
        deactivateStream(m_streamState[ABR_STREAM_AUDIO]);
        deactivateStream(m_streamState[ABR_STREAM_SUBTITLE]);

        initialiseForPositioning();
    }

    void HlsProtocol::initialiseSeekPosition(SeekPosition seekPosition, bool skipFlush, const trick_mode::TrickModeConfiguration &tmc) {

        // get the current playback position so relative seeks can be performed
        // TODO_TechDebt: is sequence id good enough? can we get which label we used as well? (yes, delivererPosition.label)
        // What if the label is for a stale playlist?

        if (m_targetSeekPosition != -1) {
            // There is already a seek pending. If the new seek request is relative to the current position, we can combine the two requests.
            if (!seekPosition.isAbsolutePosition() && seekPosition.getRelativePositionType() == ABR_POSITION_RELATIVE) {
                SeekPosition temp(m_targetSeekPosition, ABR_POSITION_START_POINT);
                temp.increaseRelativePosition(seekPosition.getRelativePosition());
                seekPosition = temp;
                LOG_MESSAGE("Combining the new seek request with an unfinished seek. Will be seeking to " + porting::lexical_cast<porting::string>(seekPosition.getRelativePosition()) + " from start.");
            }
        }

        const DeliveryPosition delivererPosition = getDelivererPosition(true); // in positioning state
        DurationMs timeFromStartOfBuffer = 0;
        const Primitive<unsigned long, static_cast<unsigned long>(-1)> sequenceId = delivererPosition.sequenceId;
        const DurationMs timeSinceFlush = delivererPosition.timeSinceFlush;
        if(!sequenceId.isDefault() && !m_currentLoadedVideoPlaylist.empty()) {
            if (m_currentLoadedVideoPlaylist != delivererPosition.label) {
                // For Live content we want to use the freshest playlist so that the position is still reasonablely accurate
                LOG_WARNING("Getting segment position using latest playlist: " + m_currentLoadedVideoPlaylist +
                            ", instead of originating playlist for segment " + porting::lexical_cast<porting::string>(sequenceId) +
                            " which was: " + delivererPosition.label);
            }
            (void) m_fileParser->getTimeUntilSegment(m_currentLoadedVideoPlaylist, sequenceId, timeFromStartOfBuffer);
        }
        DurationMs timeFromStart = 0;
        if(m_positionCalc->hasAttainedPosition()) {
            timeFromStart = m_positionCalc->calculateCurrentPosition(timeSinceFlush, timeFromStartOfBuffer, ABR_POSITION_REVIEW_BUFFER_START);
            if (m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
                m_isAtVLP = timeFromStart == m_positionCalc->getVLP() ? true : false;
            }
        }
        m_deliveryPositionForLastSeek = delivererPosition;
        m_lastDelivererPosition = delivererPosition;

        // If trick mode state has changed
        if (m_fileParser->isTrickSpeedModeEnabled() != (tmc.m_trickModeType == ABR_TRICK_MODE_TYPE_IFRAME)) {
            // we do this after determining the target time from start so that we get the position using the playlist we downloaded the content with
            // we probably don't have the playlist we are switching to, so can not position with it yet.
            m_fileParser->setTrickSpeedOption(tmc.m_trickModeType == ABR_TRICK_MODE_TYPE_IFRAME);
            m_currentTrickModeState = tmc;
            m_isFirstSegmentAfterTrickModeEnabled = true;
            (void)refreshSubchannels();

            (void)refreshStreams();
            //RefreshSubchannels will have set the video stream, but we want this to be set later so that a change will be recognised.
            deactivateStream(m_streamState[ABR_STREAM_VIDEO]);
            // clear reload state, since the number of segments in the playlist may have changed
            m_streamState[ABR_STREAM_VIDEO].resetPlaylistReloadState();

            LOG_MESSAGE("Switched trickmode, repositioning to " + porting::lexical_cast<porting::string>(timeFromStart));
        } else if(tmc.m_trickModeSpeedDirection != m_currentTrickModeState.m_trickModeSpeedDirection) {
            m_currentTrickModeState = tmc;
            m_isFirstSegmentAfterTrickModeEnabled = true;
            LOG_MESSAGE("Changing trickmode rate, repositioning to " + porting::lexical_cast<porting::string>(timeFromStart));
        } else {
            // not doing trick modes
        }

        m3u8::MediaPlaylistsUris playlists;
        m_fileParser->getPlaylistsUrls(playlists);
        // Deactivate all the available media playlists
        m_M3u8Timeline.deactivateInactiveMediaPlaylists(playlists);

        if(!skipFlush) {
            // stop playout of old content
            SyncContext context = m_callbacks.newContext();
            flush(context, tmc);
            // need to wait for flush to complete before accessing the buffer level
            context.waitForCompletion();

            // reset acquired byte count to zero for stats reporting
            m_totalDownloadSize = 0;
            {
                porting::shared_ptr<Chunk> chunk = makeAcquiredBytesResetChunk();
                m_deliveryQueue.publish(chunk);
            }

            if(m_fileParser->getAssetType() != ABR_ASSET_TYPE_VOD) {
                // reset calculator, force reload
                m_positionCalc.reset(new PositioningCalculator(*this));
            }
            m_streamState[ABR_STREAM_VIDEO].unsetDurationFromStartAtStart();
            m_streamState[ABR_STREAM_AUDIO].unsetDurationFromStartAtStart();
            m_streamState[ABR_STREAM_SUBTITLE].unsetDurationFromStartAtStart();
        }

        m_slot.reset();

        bool requiresPlaylistReload = false;
        if(m_positionCalc->getTotalDuration() == 0) {
            requiresPlaylistReload = true;
        }

        m_targetSeekPosition = m_positionCalc->requestSeek(seekPosition, timeFromStart, m_seekBounds);

        if (m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
            if (tmc.m_trickModeType == ABR_TRICK_MODE_TYPE_IFRAME) {
                m_isAtVLP = false;
            } else {
                m_isAtVLP = m_positionCalc->getRequestedSeekFromPlaylistStart() == m_positionCalc->getVLP() ? true : false;
            }
        }

        (void) makeBitrateDecision();

        bool variantChanged = true;
        if(!m_currentPlaylists[ABR_STREAM_VIDEO].empty() && m_currentPlaylists[ABR_STREAM_VIDEO] == m_subChannel.getLabelledBitrate()) {
            variantChanged = false;
        }
        if(variantChanged) {
            // variant changed
            requiresPlaylistReload = true;
        }

        m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();

        if(m_currentPlaylists[ABR_STREAM_VIDEO].empty()) {
            LOG_ERROR("No Video subchannel selected, not going to work!");
            deactivateStream(m_streamState[ABR_STREAM_VIDEO]);
        }

        if(requiresPlaylistReload) {
            LOG_MESSAGE("Positioning will reload playlists");
            deactivateStream(m_streamState[ABR_STREAM_VIDEO]);
            deactivateStream(m_streamState[ABR_STREAM_AUDIO]);
            deactivateStream(m_streamState[ABR_STREAM_SUBTITLE]);
        } else {
            LOG_MESSAGE("Positioning will reuse stored playlists");
            // forget about previous downloads!
            m_streamState[ABR_STREAM_VIDEO].setChangingLabelSameFragment(false);
            m_streamState[ABR_STREAM_VIDEO].setJustGotPlaylist(false);
            m_streamState[ABR_STREAM_VIDEO].setLastSuccessfulDownload(PerTypeState::HlsSegmentDetails());
            m_streamState[ABR_STREAM_VIDEO].setCurrentDownload(PerTypeState::HlsSegmentDetails());
            m_streamState[ABR_STREAM_VIDEO].setNextDownload(PerTypeState::HlsSegmentDetails());
            m_streamState[ABR_STREAM_VIDEO].setCancellingToChangeTarget(false);
            if (m_streamState[ABR_STREAM_VIDEO].getFlowState() != PerTypeState::INACTIVE_STREAM) {
                m_streamState[ABR_STREAM_VIDEO].setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_TIME);
            }

            m_streamState[ABR_STREAM_AUDIO].setChangingLabelSameFragment(false);
            m_streamState[ABR_STREAM_AUDIO].setJustGotPlaylist(false);
            m_streamState[ABR_STREAM_AUDIO].setLastSuccessfulDownload(PerTypeState::HlsSegmentDetails());
            m_streamState[ABR_STREAM_AUDIO].setCurrentDownload(PerTypeState::HlsSegmentDetails());
            m_streamState[ABR_STREAM_AUDIO].setNextDownload(PerTypeState::HlsSegmentDetails());
            m_streamState[ABR_STREAM_AUDIO].setCancellingToChangeTarget(false);
            if (m_streamState[ABR_STREAM_AUDIO].getFlowState() != PerTypeState::INACTIVE_STREAM) {
                m_streamState[ABR_STREAM_AUDIO].setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_TIME);
            }

            m_streamState[ABR_STREAM_SUBTITLE].setChangingLabelSameFragment(false);
            m_streamState[ABR_STREAM_SUBTITLE].setJustGotPlaylist(false);
            m_streamState[ABR_STREAM_SUBTITLE].setLastSuccessfulDownload(PerTypeState::HlsSegmentDetails());
            m_streamState[ABR_STREAM_SUBTITLE].setCurrentDownload(PerTypeState::HlsSegmentDetails());
            m_streamState[ABR_STREAM_SUBTITLE].setNextDownload(PerTypeState::HlsSegmentDetails());
            m_streamState[ABR_STREAM_SUBTITLE].setCancellingToChangeTarget(false);
            if (m_streamState[ABR_STREAM_SUBTITLE].getFlowState() != PerTypeState::INACTIVE_STREAM) {
                m_streamState[ABR_STREAM_SUBTITLE].setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_TIME);
            }
        }
        initialiseForPositioning();
    }

    void HlsProtocol::initialiseForPositioning() {
        // initialise with rough values for now

        m_slot.initialise(m_fileParser->getTargetDuration(), false, 0, false, 0);
        for(ActiveMediaPlaylistsLabels::const_iterator playlistsIter = m_currentPlaylists.begin(); playlistsIter != m_currentPlaylists.end(); ++playlistsIter) {
            if(!playlistsIter->second.empty()) {
                UriPair uri = m_fileParser->getPlaylistUrl(playlistsIter->second);
                if(!uri.absoluteUri.empty()) {
                    m_slot.enableSlot(playlistsIter->first);

                    m_M3u8Timeline.activateSelectedMediaPlaylist(uri.absoluteUri);
                    // Resets the playlist position and the direction of the next fragment of the presentation timeline
                    m_M3u8Timeline.resetPresentationTimeline(uri.absoluteUri);
                }
            }
        }
    }

    bool HlsProtocol::hasAllPlaylists(const AbsoluteTimeValue currentTime) {
        bool gotPlaylists = true;
        for(ActiveMediaPlaylistsLabels::const_iterator playlistsIter = m_currentPlaylists.begin(); playlistsIter != m_currentPlaylists.end(); ++playlistsIter) {
            PerTypeState& state = m_streamState[playlistsIter->first];
            if(!playlistsIter->second.empty()) {
                if(!state.getPlaylistReloadState().loadedOnce()) {
                    gotPlaylists = false;
                }
                if(!m_fileParser->isPlaylistValid(playlistsIter->second)) {
                    gotPlaylists = false;
                }
            } else {
                deactivateStream(state);
            }
        }
        return gotPlaylists;
    }

    bool HlsProtocol::isPlaylistReloadNeeded(const AbsoluteTimeValue currentTime,
                                             ABR_STREAM_TYPE streamType,
                                             bool retrying,
                                             bool noFutureReloads,
                                             AbsoluteTimeValue& nextReloadTime,
                                             DurationMs& timeSinceLastReload)
    {
        PerTypeState& state = m_streamState[streamType];
        const porting::string& label = state.getNextFragmentLabel();
        PlaylistReloadState& reloadState = state.getPlaylistReloadState();
        bool doReload = false;
        nextReloadTime = currentTime;
        timeSinceLastReload = reloadState.getTimeSinceLastLoadStarted(currentTime);
        if(!reloadState.loadedOnce() || !m_fileParser->hasPlaylistBeenLoaded(label)) {
             if(reloadState.loadAttemptedOnce()) {
                 LOG_MESSAGE("RELOAD: Retrying first load for " + label);
             } else {
                 timeSinceLastReload = 1000000;
                 LOG_MESSAGE("RELOAD: Need first load for " + label);
             }
             doReload = true;
        } else {
            if(isDynamicallyUpdating()) {
                ReloadFixedCadenceHelper reloader(m_initialTuneTime, state.getTargetDuration());
                /*
                Use the default cadence (wait target_duration) unless we are retrying a playlist download or
                the last reload was unchanged (unless we changed bitrate, want to keep default cadence).
                */
                if(retrying || (!reloadState.lastReloadChangedLabel() && !reloadState.lastReloadHadNewSegmentRange())) {
                    nextReloadTime = reloader.getNextRetryTime(reloadState.getLastTimeLoadStarted());
                } else {
                    nextReloadTime = reloader.getNextReloadTime(reloadState.getLastTimeLoadStarted());
                }
                LOG_MESSAGE("RELOAD: last successfully loaded at " + porting::lexical_cast<porting::string>(reloadState.getLastTimeSuccessfulLoadStarted()) +
                    ", now " + porting::lexical_cast<porting::string>(currentTime) +
                    ", next reload " + porting::lexical_cast<porting::string>(nextReloadTime));
                if(noFutureReloads) {
                    if(static_cast<DurationMs>(currentTime - nextReloadTime) >= 0) {
                        doReload = true;
                    }
                } else {
                    doReload = true;
                }
            }
        }
        return doReload;
    }

    bool HlsProtocol::startPlaylistDownloadsForActiveStreams(const AbsoluteTimeValue currentTime) {
        bool startedTransfer = false;
        for(ActiveMediaPlaylistsLabels::const_iterator playlistsIter = m_currentPlaylists.begin(); playlistsIter != m_currentPlaylists.end(); ++playlistsIter) {
            if(!playlistsIter->second.empty()) {
                PerTypeState& state = m_streamState[playlistsIter->first];
                // Activate it

                UriPair uri = m_fileParser->getPlaylistUrl(playlistsIter->second);

                if(!uri.absoluteUri.empty()) {
                    bool forceReload = false;
                    if(PerTypeState::INACTIVE_STREAM == state.getFlowState()) {
                        activateStream(state, playlistsIter->second);
                        forceReload = true;
                    } else if (PerTypeState::SWITCH_PLAYLIST != state.getFlowState()) {// leave the flowstate in SWITCH_PLAYLIST
                        state.setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_TIME);
                        state.setInitialisedPosition(false);
                    } else {
                        /* Intentionally empty */
                    }

                    AbsoluteTimeValue nextReloadTime;
                    DurationMs timeSinceLastReload;
                    if(!forceReload) {
                        forceReload = isPlaylistReloadNeeded(currentTime, playlistsIter->first, false, false, nextReloadTime, timeSinceLastReload);
                    } else {
                        nextReloadTime = currentTime;
                        timeSinceLastReload = 1000000;
                    }

                    if(forceReload) {
                        LOG_MESSAGE("Positioning getting playlist for " + playlistsIter->second);
                        // Begin the media playlist transfer
                        beginDocumentTransfer(currentTime, playlistsIter->second, playlistsIter->first);
                        startedTransfer = true;
                    }
                } else {
                    if(uri.absoluteUri.empty()) {
                        LOG_LOW("No Uri available (in video stream?) for playlist: " + playlistsIter->second);
                    }
                    deactivateStream(state);
                }
            }
        }
        return startedTransfer;
    }

    bool HlsProtocol::startFragmentDownloadsForActiveStreams(const AbsoluteTimeValue currentTime) {
        bool startedTransfer = false;

        for(ActiveMediaPlaylistsLabels::const_iterator playlistsIter = m_currentPlaylists.begin(); playlistsIter != m_currentPlaylists.end(); ++playlistsIter) {
            if(!playlistsIter->second.empty()) {
                PerTypeState& state = m_streamState[playlistsIter->first];
                // Activate it
                UriPair uri = m_fileParser->getPlaylistUrl(playlistsIter->second);

                if(!uri.absoluteUri.empty()) {
                    if(PerTypeState::INACTIVE_STREAM == state.getFlowState()) {
                        activateStream(state, playlistsIter->second);
                    }

                    if (PerTypeState::SWITCH_PLAYLIST != state.getFlowState()) {
                        // Don't reset initialisedPosition flag when flowstate is SWITCH_PLAYLIST
                        state.setInitialisedPosition(false);
                    } else {
                    }

                    if(!state.isActivePlaylistTransfer()) {
                        state.setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_TIME);
                        state.setTargetTimeFromPlaylistStart(m_positionCalc->getRequestedSeekFromPlaylistStart());
                        LOG_MESSAGE("Positioning using target position: " + porting::lexical_cast<porting::string>(state.getTargetTimeFromPlaylistStart()) + "ms from start");

                        unsigned long startChunk = -1;
                        unsigned long endChunk = -1;
                        m_fileParser->getSegmentRange(startChunk, endChunk, playlistsIter->second);

                        if(state.getPlaylistReloadState().loadedOnce()) {
                            afterSeekAlreadyHadPlaylist(state, currentTime, playlistsIter->second, startChunk, endChunk);
                        } else {
                            gotPlaylist(state, currentTime, playlistsIter->second, startChunk, endChunk);
                        }
                        if(!state.isActivePlaylistTransfer() && !state.isActiveFragmentTransfer()) {
                            LOG_WARNING("Not starting positioning fragment transfer for playlist: " + playlistsIter->second);
                        } else {
                            startedTransfer = true;
                        }
                    }
                }
            }
        }
        return startedTransfer;
    }

    void HlsProtocol::position(const AbsoluteTimeValue currentTime,
                               SeekPosition seekPosition,
                               const trick_mode::TrickModeConfiguration& trickMode,
                               UtcTimeBounds& seekBounds,
                               bool skipFlush,
                               bool seekToDate) {

         LOG_MILESTONE("Starting POSITION: source url " + static_cast<const porting::string&>(m_sourceUrl) + " and base download location " + static_cast<const porting::string&>(m_baseUrl) +
                      " target position=" + (seekPosition.isAbsolutePosition() ? seekPosition.getAbsolutePosition().toString() : porting::lexical_cast<porting::string>(seekPosition.getRelativePosition())) +
                      " positioning mode=" + (seekPosition.isAbsolutePosition() ? "UTC" : porting::lexical_cast<porting::string>(seekPosition.getRelativePositionType())) +
                      " trick mode type=" + porting::lexical_cast<porting::string>(trickMode.m_trickModeType) +
                      " trick mode speed=" + porting::lexical_cast<porting::string>(trickMode.m_trickModeSpeedDirection));

        m_seekToDate = seekToDate;

        if (m_refreshSubchannelsOnSeek) {
            LOG_MESSAGE("Need to refresh subchannels. Refreshing.");
            if (!refreshSubchannels()) {
                LOG_MESSAGE("No subchannels have been selected by host.");
            }
        }

        if (m_refreshStreamsOnSeek) {
            LOG_MESSAGE("Need to refresh streams. Refreshing.");
            if (!refreshStreams()) {
                LOG_MESSAGE("Desired streams could not been changed.");
            }
        }

        m_positionState = (NO_POSITION_YET == m_positionState) ? FIRST_POSITION : SUBSEQUENT_POSITION;

        m_seekBounds = seekBounds;
        m_state.cancelComplete();
        checkDeliveryMode(true);
        m_streamsChanged = false;
        m_lastSegmentRetryInstruction = ABR_DONT_RETRY;
        m_bandwidthPolicy.resetEarlyTimeout();

        // Once an IV has been overridden, never revert back to originals regardless of seeking
        // Tempted to leave this here commented out to be clear it's by design and not a bug...
        // m_ivOverride.clear();

        m_positionCalc->resetStartOffset();

        if(m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
            // must have already loaded the video playlist once - since we know this is live playback
            // possible that we have out of sync audio or subtitles playlists, check when we last loaded them
            // since everything is relative to video playlist, make sure it is the most recently updated playlist
            if(m_streamState[ABR_STREAM_AUDIO].getFlowState() != PerTypeState::INACTIVE_STREAM) {
                if(!m_streamState[ABR_STREAM_AUDIO].getPlaylistReloadState().loadedOnce()
                    || m_streamState[ABR_STREAM_VIDEO].getPlaylistReloadState().getLastTimeReloaded() < m_streamState[ABR_STREAM_AUDIO].getPlaylistReloadState().getLastTimeReloaded()) {
                    // reset calculator, force reload
                    m_positionCalc.reset(new PositioningCalculator(*this));
                    LOG_MESSAGE("Forcing Video playlist reload because it is older than audio playlist");
                }
            }
            if(m_streamState[ABR_STREAM_SUBTITLE].getFlowState() != PerTypeState::INACTIVE_STREAM) {
                if(!m_streamState[ABR_STREAM_SUBTITLE].getPlaylistReloadState().loadedOnce ()
                    || m_streamState[ABR_STREAM_VIDEO].getPlaylistReloadState().getLastTimeReloaded() < m_streamState[ABR_STREAM_SUBTITLE].getPlaylistReloadState().getLastTimeReloaded()) {
                    // reset calculator, force reload
                    m_positionCalc.reset(new PositioningCalculator(*this));
                    LOG_MESSAGE("Forcing Video playlist reload because it is older than subtitle playlist");
                }
            }
        }

        if( m_flushOnlySubtitle == true ){
            m_flushOnlySubtitle = false;
        }

        if(m_state.isTuning()) {
            // optimise for initial tune
            // no relative positioning - current position is 0
            // start all playlist transfers
            initialiseTunePosition(seekPosition, skipFlush, trickMode);

        } else {
            // some kind of seek
            // relative positioning is available

            // start in tune state, so makeBitrateDecision sees this as a channel change
            m_state.tune();

            // possible ways to get here
            // 1. initial tune, everything is set to default, only master playlist loaded
            // 2. seek with flush, may have multiple playlists already - but not all of the current selection
            // 3. seek without flush - only for falling off sliding window / live playlists
            // 4. switching stream selection, seek to current position
            // for vod, if we have the playlist already we can skip reloading it
            // for live, if we are changing bitrates, we must force the playlist to reload before continuing, avoid stale playlist data
            // for growing vod, reload playlist if position from end?
            // for live, seek relative to review buffer start or live point don't need to reload playlist?
            // for live, for falling off sliding window, only detect when loading playlist so don't need second reload

            // need to do:
            // a) reset seek position
            // b) if VOD and already have all playlists, then recalculate seek from previous playlist information
            // c) if need a new playlist, then get new playlist(s)
            // d) once all playlists arrived, start segment downloads? - need video playlist to determine seek point

            // flag - false while waiting for another playlist, true once we have seen all playlists and can do a seek?

            initialiseSeekPosition(seekPosition, skipFlush, trickMode);
        }
        // selected bitrate for positioning, now we can start
        m_state.position();

        if(!skipFlush) {
            m_currentLoadedVideoPlaylist.clear();
        }

        bool canDoSegmentDownloads = false;
        if(hasAllPlaylists(currentTime)) {
            // get the duration information from the current video playlist
            updateDurationAndCalculateSeekPosition();
            // start downloads from seek position
            canDoSegmentDownloads = true;
        } else {
            // trigger playlist downloads
            canDoSegmentDownloads = false;
        }

        bool startedTransfer = false;
        if(canDoSegmentDownloads) {
            LOG_MESSAGE("Position: Starting fragment downloads immediately");
            startedTransfer = startFragmentDownloadsForActiveStreams(currentTime);
        } else {
            LOG_MESSAGE("Position: Starting playlist downloads");
            startedTransfer = startPlaylistDownloadsForActiveStreams(currentTime);

            if(m_positionCalc->hasTargetPositionFromPlaylistStart()) {
                // see if there are any streams we can start fragment downloads for
                if(startFragmentDownloadsForActiveStreams(currentTime)) {
                    startedTransfer = true;
                }
            }
        }

        if(!startedTransfer) {
            LOG_ERROR("Position isn't doing anything!");
            // This is fatal to playback!
            LOG_ERROR("Positioning is broken!");

            // go to seekableidle state
            m_slot.deliverEnd(m_deliveryQueue);
            m_callbacks.goToIdleState(true);
            m_state.cancelStarting();
        }
        m_currentTrickModeState = trickMode;
        m_streamState[ABR_STREAM_VIDEO].setFirstIframe(true);
    }

    void HlsProtocol::deliver() {
        if(m_slot.isFirstSlot()) {
            initialiseDelivery();
        }
        const DurationMs slotDuration = m_slot.getDuration();
        if(slotDuration > 0) {
            // we are delivering, so move on to the next segment
            m_bandwidthPolicy.beginNextSegment();
        }
        // Only add the pending buffer content if the slot is going to be delivered.
        addPendingBufferContent(slotDuration); // use video duration

        // Record that there is at least one delivered slot after resync
        if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_activeDeliveryMode &&
            -1 == m_firstVideoSegmentDeliveredAfterResync) {
            m_firstVideoSegmentDeliveredAfterResync = m_slot.getVideoSegmentId();
        }

        // deliver the data, once the deliverer ingests the data, it will no longer be pending
        m_slot.deliverSlot(m_deliveryQueue, m_progressSinceDeliveryStartMs);
        m_progressSinceDeliveryStartMs += slotDuration;
    }

    void HlsProtocol::stream(const AbsoluteTimeValue currentTime) {
        LOG_MILESTONE("Starting STREAM: source url " + static_cast<const porting::string&>(m_sourceUrl) + " and base download location " + static_cast<const porting::string&>(m_baseUrl));

        m_state.stream();
        m_state.cancelComplete();

        // check if positioning left us with a full slot
        if(m_slot.slotFull()) {
            deliver();
            startSlot(currentTime);
        } else {
            for(porting::list<ABR_STREAM_TYPE>::const_iterator streamType = StreamTypeList.begin(); streamType != StreamTypeList.end(); ++streamType) {
                if(m_slot.canStartDownload(*streamType) && !m_streamState[*streamType].isActiveFragmentTransfer()) {
                    startNextFragmentDownload(*streamType, currentTime);
                }
            }
        }
    }

    void HlsProtocol::cancel(const porting::shared_ptr<StateContext>& ctx) {
        LOG_MILESTONE("Cancelling operations for: " + static_cast<const porting::string&>(m_baseUrl));
        m_state.stop();
        m_state.cancelStarting();

        m_afterPlaylistReloadStartSlot = false;

        if(m_pendingNetworkOffPeriod) {
            m_pendingNetworkOffPeriod->cancel();
            m_pendingNetworkOffPeriod.reset();
        }

        bool detectedFailedPlaylistReload = false;
        for(porting::list<ABR_STREAM_TYPE>::const_iterator streamType = StreamTypeList.begin(); streamType != StreamTypeList.end(); ++streamType) {
            m_streamState[*streamType].cancelPendingReloadTask();
            m_streamState[*streamType].setActiveFragmentTransfer(false);
            if (m_streamState[*streamType].getPlaylistReloadState().loadedOnce()) {
                DurationMs timeBetweenSuccessfulAndLatestPlaylistReload = m_streamState[*streamType].getPlaylistReloadState().getTimeSinceLastSuccessfulLoadStarted(m_streamState[*streamType].getPlaylistReloadState().getLastTimeLoadStarted());
                if (timeBetweenSuccessfulAndLatestPlaylistReload > 0) {
                    // load started since last attempt
                    LOG_LOW("Detected recent failed playlist reload for " + to_string(*streamType) + " " + porting::lexical_cast<porting::string>(timeBetweenSuccessfulAndLatestPlaylistReload) + "ms since successful reload");
                    detectedFailedPlaylistReload = true;
                }
            }
            m_streamState[*streamType].setActivePlaylistTransfer(false);
            m_streamState[*streamType].setCancellingToChangeTarget(false);
            m_streamState[*streamType].setJustGotPlaylist(false);
            m_streamState[*streamType].resetFirstSlotDownload();
        }
        if (detectedFailedPlaylistReload) {
            // at least one of the playlists was attempting to reload but failed to get an updated playlist
            // reset all details so we can fetch new playlists for all streams, instead of allowing a (potentially) stale playlist to be used
            for (porting::list<ABR_STREAM_TYPE>::const_iterator streamType = StreamTypeList.begin(); streamType != StreamTypeList.end(); ++streamType) {
                m_streamState[*streamType].resetPlaylistReloadState();
            }
        }
        // flush stored data that is pending delivery
        m_slot.flush();
        m_cancelledVideoReloadTask = false;

        m_iframeHolder.clear();
        m_iframeDeliveryMarker = 0;
    }

    void HlsProtocol::activateStream(PerTypeState& state, const porting::string& label) {
        LOG_LOW("Activating stream: " + label);
        if(state.getFlowState() != PerTypeState::INACTIVE_STREAM) {
            LOG_ERROR("Stream " + to_string(state.getStreamType()) + " already active");
        }
        if(state.isActiveFragmentTransfer()) {
            /// @TODO error, stop transfer first
            // If we try to activate a stream but we think it is already downloading a fragment or playlist then something has gone wrong, either we have lost track of downloads or lost track of active state.
            LOG_ERROR("Stream has active fragment transfer");
        }
        if(state.isActivePlaylistTransfer()) {
            /// @TODO error, stop transfer first?
            // If we try to activate a stream but we think it is already downloading a fragment or playlist then something has gone wrong, either we have lost track of downloads or lost track of active state.
            LOG_ERROR("Stream has active playlist transfer");
        }
        state.reset(label, PerTypeState::PLAYLIST_LOCATE_BY_TIME);
        state.getDownloadableSegment().reset();
        // FIXME: Should we move this into state.reset()? reset is also used
        // in deactivateStream though where we don't setFragmentDownloadDelay
        state.setFragmentDownloadDelay(0);
    }

    void HlsProtocol::deactivateStream(PerTypeState& state) {
        if(state.isActiveFragmentTransfer()) {
            /// @TODO error, stop transfer first
            // If we try to deactivate a stream but we think it is downloading a fragment or playlist then something has gone wrong, either we have lost track of downloads or lost track of active state.
            LOG_ERROR("Stream has active fragment transfer");
        }
        if(state.isActivePlaylistTransfer()) {
            /// @TODO error, stop transfer first?
            // If we try to deactivate a stream but we think it is downloading a fragment or playlist then something has gone wrong, either we have lost track of downloads or lost track of active state.
            LOG_ERROR("Stream has active playlist transfer");
        }

        state.reset("", PerTypeState::INACTIVE_STREAM);
        state.setInitialisedPosition(false);
    }

    void HlsProtocol::initialiseVodPositionForStream(PerTypeState& state) {
        if(state.isInitialisedPosition()) {
            LOG_ERROR("Already initialised position for " + state.getNextFragmentLabel());
        } else {
            state.setInitialisedPosition(true);
            state.setAssetType(m_fileParser->getAssetType());
            state.setTargetTimeFromPlaylistStart(m_positionCalc->getRequestedSeekFromPlaylistStart());
            LOG_MESSAGE("Initial VOD position: " + porting::lexical_cast<porting::string>(state.getTargetTimeFromPlaylistStart()) +
                        "ms from start for " + state.getNextFragmentLabel());
        }
    }

    void HlsProtocol::initialiseLivePositionForStream(PerTypeState& state) {
        if(state.isInitialisedPosition()) {
            LOG_ERROR("Already initialised position for " + state.getNextFragmentLabel());
        } else {
            const Primitive<unsigned long, static_cast<unsigned long>(-1)> sequenceId = m_deliveryPositionForLastSeek.sequenceId;

            if(sequenceId != SegmentCount::LAST_SEGMENT_NOT_SET) {
                DurationMs timeUntilSegment = 0;

                // Only do additional live point adjustments for positions that came from relative seek requests
                if (!m_positionCalc->hasTargetPositionFromAbsoluteSeek()) {
                    if(m_fileParser->getTimeUntilSegment(state.getNextFragmentLabel(), sequenceId, timeUntilSegment)) {
                        m_positionCalc->setNewPositionFromPlaylistStart(timeUntilSegment);
                    } else {
                        m_positionCalc->setNewPositionFromPlaylistStart(0);
                    }
                }
            }

            state.setInitialisedPosition(true);
            state.setAssetType(m_fileParser->getAssetType());
            state.setTargetTimeFromPlaylistStart(m_positionCalc->getRequestedSeekFromPlaylistStart());
            if (m_positionCalc->getRequestedSeekFromPlaylistStart() == m_positionCalc->getVLP()) {
                m_isAtVLP = true;
            } else {
                m_isAtVLP = false;
            }

            LOG_MESSAGE("Initial Live position: " + porting::lexical_cast<porting::string>(state.getTargetTimeFromPlaylistStart()) +
                        "ms from start for " + state.getNextFragmentLabel());
        }
    }

    void HlsProtocol::issueReviewBufferNotifications(const porting::string& label, ABR_STREAM_TYPE streamType, porting::uint64_t targetSegmentId, bool fellOffPlaylist) {
        if (isDynamicallyUpdating() && streamType == ABR_STREAM_VIDEO) {
            if(fellOffPlaylist) {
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
                        m_callbacks.handleReviewBufferExpiring(static_cast<unsigned long>(reviewBufferDepthInMs));
                        m_reviewBufferStarvationNotificationState = EXPIRING_NOTIFIED;
                    }
                } else {
                    // We are not in review buffer starvation and we are not within the review buffer advanced warning period.
                    m_reviewBufferStarvationNotificationState = NOT_NOTIFIED;
                }
            }
        }
        UtcTimeInstant start;
        UtcTimeInstant end;
        m_fileParser->getUtcSegmentRange(start, end, m_currentPlaylists[ABR_STREAM_VIDEO]);
        issueBoundsNotifications(start, end);
    }

    void HlsProtocol::startNextDownloadAfterPlaylist(PerTypeState& state, AbsoluteTimeValue loadTime, const porting::string& label, bool triggerSegmentDownload) {
        if(state.getPlaylistReloadState().lastReloadHadNewSegmentRange()) {
            LOG_LOW("RELOAD: playlist reload had new segment range " + label);
            // get segment
            setupNextDownload(state, loadTime, label);
        } else if(triggerSegmentDownload) {
            LOG_LOW("RELOAD: playlist reload had same segment range, but next segment is available in " + label);
            // get segment
            setupNextDownload(state, loadTime, label);
        } else {
            const DurationMs MinimumReloadDelay = 1000;
            LOG_PROD_LOW("RELOAD: playlist reload had same segment range " + label);
            ReloadFixedCadenceHelper reloader(m_initialTuneTime, m_fileParser->getTargetDuration());

            const DurationMs bufferDuration = m_bandwidthPolicy.getBufferDuration();
            const DurationMs maxDelay = m_bandwidthPolicy.getMaximumDelayWithoutTimeout();
            if(bufferDuration > reloader.getRetryCadence() && maxDelay > reloader.getRetryCadence()) {
                LOG_LOW("RELOAD: buffer duration > reload cadence: ( " + porting::lexical_cast<porting::string>(bufferDuration) + " > " + porting::lexical_cast<porting::string>(reloader.getRetryCadence()) + " )");
                if(ABR_STREAM_VIDEO == state.getStreamType() && makeBitrateDecision()) {
                    LOG_MESSAGE("RELOAD: Changing variant from " + m_currentPlaylists[ABR_STREAM_VIDEO] + " to " + m_subChannel.getLabelledBitrate() + " while reloading");
                    m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
                    // change of bitrate will force new download of playlist
                    setupNextDownload(state, loadTime, m_currentPlaylists[ABR_STREAM_VIDEO]);
                } else {
                    LOG_MESSAGE("RELOAD: Attempting to reload " + state.getNextFragmentLabel() +
                                " with delay of " + porting::lexical_cast<porting::string>(reloader.getRetryCadence()));
                    DurationMs timeSinceLastReload = state.getPlaylistReloadState().getTimeSinceLastLoadStarted(loadTime);
                    AbsoluteTimeValue reloadTime = reloader.getNextRetryTime(loadTime);
                    reloadPlaylistIfNeeded(loadTime, label, state.getStreamType(), false, false, reloadTime, timeSinceLastReload);
                }
            } else {
                if(maxDelay > MinimumReloadDelay) {
                    LOG_MESSAGE("RELOAD: Attempting to reload " + state.getNextFragmentLabel() + " with delay of " + porting::lexical_cast<porting::string>(maxDelay));
                    DurationMs timeSinceLastReload = state.getPlaylistReloadState().getTimeSinceLastLoadStarted(loadTime);
                    AbsoluteTimeValue reloadTime = loadTime + maxDelay;
                    reloadPlaylistIfNeeded(loadTime, label, state.getStreamType(), false, false, reloadTime, timeSinceLastReload);
                } else {
                    if(ABR_STREAM_VIDEO == state.getStreamType() && dropDownOneBitrate()) {
                        LOG_MESSAGE("RELOAD: Changing variant from " + m_currentPlaylists[ABR_STREAM_VIDEO] + " to " + m_subChannel.getLabelledBitrate() + " while reloading");
                        m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
                        // change of bitrate will force new download of playlist
                        setupNextDownload(state, loadTime, m_currentPlaylists[ABR_STREAM_VIDEO]);
                    } else {
                        LOG_MESSAGE("RELOAD: Attempting to reload " + state.getNextFragmentLabel() +
                                    " with minimum delay of " + porting::lexical_cast<porting::string>(MinimumReloadDelay));
                        DurationMs timeSinceLastReload = state.getPlaylistReloadState().getTimeSinceLastLoadStarted(loadTime);
                        AbsoluteTimeValue reloadTime = loadTime + MinimumReloadDelay;
                        reloadPlaylistIfNeeded(loadTime, label, state.getStreamType(), false, false, reloadTime, timeSinceLastReload);
                    }
                }
            }
        }
    }

    void HlsProtocol::gotPlaylist(PerTypeState& state, AbsoluteTimeValue loadTime, const porting::string& label, unsigned long start, unsigned long end) {

        state.setJustGotPlaylist(true);

        if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_activeDeliveryMode) {
            m_playlistReloadedWhileInResyncMode = true;
        }

        // if first playlist load, set live/vod flags
        // else check if still live or switch to vod, error on vod to live
        if(!state.isInitialisedPosition()) {
            if(m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
                initialiseLivePositionForStream(state);
            } else {
                initialiseVodPositionForStream(state);
            }
        } else {
            if(state.getAssetType() != m_fileParser->getAssetType()) {
                if(state.getAssetType() == ABR_ASSET_TYPE_GROWING_VOD && m_fileParser->getAssetType() == ABR_ASSET_TYPE_VOD) {
                    // switched from growing vod to vod
                } else {
                    // error, asset type changed
                    LOG_ERROR("Unexpected asset type change for " + state.getNextFragmentLabel());
                }
            }
        }

        // if first playlist, find starting point for downloads
        // if update of same labelled playlist, find previous segment, get next playlist
        // if switch to different labelled playlist, find same segment as before
        //    if want same fragment, get that one, otherwise get next one
        // if wanted segment is after current end segment and dynamic playlist, trigger reload
        // otherwise at end?
        state.getPlaylistReloadState().reloaded(loadTime, label);
        state.getPlaylistReloadState().updateSegmentRange(start, end);

        state.setActivePlaylistTransfer(false);

        NextAction nextAction = NEXT_ACTION_SEGMENT_DOWNLOAD;
        ABR_POSITION_TYPE retuneMode = ABR_POSITION_START_POINT;
        porting::uint64_t targetSegmentId = findNextSegmentToDownload(state, nextAction, retuneMode);


        if(m_activeDeliveryMode != ABR_DELIVERY_MODE_PAUSED) {
            // might have entered paused mode, if so we will skip downloading more segments
            checkDeliveryMode();
        }

        if (m_sessionConfig._sessionType == ABR_SESSION_TYPE_NRTRECORDING) {
            issueReviewBufferNotifications(label, state.getStreamType(), targetSegmentId, m_fallenOffPlaylist);
        }

        if (NEXT_ACTION_PLAYLIST_RELOAD == nextAction && isTrickModeActive()) {
            // just got a playlist, still want to reload, in trickmode
            // must have fallen off edge of playlist, stop so Host can switch back to live
            LOG_LOW("Target segment unavailable after reload in trickmode, ending downloads for " + label);
            nextAction = NEXT_ACTION_REACHED_END;
        }

        if (NEXT_ACTION_REACHED_END == nextAction) {
            // Playlist reloaded, and we discovered we have reached the end of the playlist
            handleStreamReachingEnd(state);
            if (m_afterPlaylistReloadStartSlot) {
                // We were waiting for the video playlist to reload
                // startSlot will handle this for us
                startSlot(loadTime);
            } else {
                if (m_slot.slotFull()) {
                    deliver();
                }
                postEndOfStreamIfAtEnd();
            }
        } else {

            if (m_activeDeliveryMode == ABR_DELIVERY_MODE_PAUSED) {
                if (state.getPlaylistReloadState().lastReloadHadNewSegmentRange()) {
                    LOG_LOW("RELOAD: playlist reload had new segment range " + label);
                } else if (NEXT_ACTION_SEGMENT_DOWNLOAD == nextAction) {
                    LOG_PROD_LOW("RELOAD: playlist reload had same segment range " + label);
                }

                issueReviewBufferNotifications(label, state.getStreamType(), targetSegmentId, m_fallenOffPlaylist);

                int numActive = 0;
                for (porting::list<ABR_STREAM_TYPE>::const_iterator streamIt = StreamTypeList.begin(); streamIt != StreamTypeList.end(); ++streamIt) {
                    if (m_streamState[*streamIt].isActivePlaylistTransfer() || m_streamState[*streamIt].isActiveFragmentTransfer()) {
                        ++numActive;
                    }
                }
                if (m_state.isStreaming()) {
                    if (numActive == 0) {
                        startSlot(loadTime);
                    } else {
                        LOG_LOW("Paused but not starting slot as another stream is active");
                    }
                } else {
                    LOG_LOW("Paused but not streaming, continuing with positioning downloads");
                    startNextDownloadAfterPlaylist(state, loadTime, label, NEXT_ACTION_SEGMENT_DOWNLOAD == nextAction);
                }
            } else if (m_afterPlaylistReloadStartSlot) {
                if (state.getPlaylistReloadState().lastReloadHadNewSegmentRange()) {
                    LOG_LOW("Slot: playlist reload had new segment range " + label);
                } else if (NEXT_ACTION_SEGMENT_DOWNLOAD == nextAction) {
                    LOG_LOW("Slot: playlist reload had same segment range, but next segment is available in " + label);
                } else {
                    LOG_LOW("Slot: playlist reload had same segment range " + label);
                    if (m_slot.inSubtitlesCatchup()) {
                        LOG_MESSAGE("Playlist didnt update, triggering subs download");
                        beginDocumentTransfer(0, m_currentPlaylists.find(ABR_STREAM_SUBTITLE)->second, ABR_STREAM_SUBTITLE);
                        m_cancelledVideoReloadTask = true;
                        // ensure new deferred video doc download is not scheduled
                        return; // guess this is enough?
                    }
                }
                if (m_state.isStreaming()) {
                    startSlot(loadTime);
                } else {
                    LOG_ERROR("Should start slot but not streaming");
                    startNextDownloadAfterPlaylist(state, loadTime, label, NEXT_ACTION_SEGMENT_DOWNLOAD == nextAction);
                }
            } else {
                startNextDownloadAfterPlaylist(state, loadTime, label, NEXT_ACTION_SEGMENT_DOWNLOAD == nextAction);
            }
        }
    }

    bool HlsProtocol::dropDownOneBitrate() {
        bool variantHasChanged = false;
        m_subChannel = m_bandwidthPolicy.dropDownOneBitrate();
        if(m_currentPlaylists[ABR_STREAM_VIDEO] != m_subChannel.getLabelledBitrate()) {
            variantHasChanged = true;
        }
        return variantHasChanged;
    }

    void HlsProtocol::afterSeekAlreadyHadPlaylist(PerTypeState& state, AbsoluteTimeValue loadTime, const porting::string& label, unsigned long start, unsigned long end) {

        // if first playlist load, set live/vod flags
        // else check if still live or switch to vod, error on vod to live

        if(!state.isInitialisedPosition()) {
            if(m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
                initialiseLivePositionForStream(state);
            } else {
                initialiseVodPositionForStream(state);
            }
        } else {
            if(state.getAssetType() != m_fileParser->getAssetType()) {
                if(ABR_ASSET_TYPE_GROWING_VOD  == state.getAssetType() && ABR_ASSET_TYPE_VOD == m_fileParser->getAssetType()) {
                    // switched from growing vod to vod
                } else {
                    // error, asset type changed
                    LOG_ERROR("Unexpected asset type change for " + state.getNextFragmentLabel());
                }
            }
        }

        state.setActivePlaylistTransfer(false);
        setupNextDownload(state, loadTime, label);
    }

    porting::uint64_t HlsProtocol::findNextSegmentToDownload(const PerTypeState& state, NextAction& nextAction, ABR_POSITION_TYPE& retuneMode) {
        porting::uint64_t targetSegmentId = CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT;
        int iframeSkipValue = getIframeSkipPositionWhileTrickPlay();

        switch (state.getFlowState())
        {
        case PerTypeState::PLAYLIST_LOCATE_BY_TIME:
        {
            LOG_LOW("Selecting segment by time");
            // find starting point based on targetTimeFromPlaylistStart
            unsigned long segmentId;
            m_fileParser->getSegmentByTime(state.getNextFragmentLabel(), state.getTargetTimeFromPlaylistStart(), segmentId);
            if (segmentId != (unsigned long)CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT) {
                targetSegmentId = segmentId;
                if (m_slot.needExtraSubtitlesHangover() && state.getStreamType() == ABR_STREAM_SUBTITLE) {
                    DurationMs timeFromStartOfPlaylist = 0;
                    // No need to check return value here, as we just got targetSegmentId from getSegmentByTime()
                    (void) m_fileParser->getTimeUntilSegment(state.getNextFragmentLabel(), static_cast<unsigned long>(targetSegmentId), timeFromStartOfPlaylist);
                    DurationMs playlistGranularityAdjustment = state.getTargetTimeFromPlaylistStart() - timeFromStartOfPlaylist;
                    // When enabling subtitles during playback, we want to start the subtitle download at the point the video playback has reached, but if the subtitle segment is much larger than the video segment
                    // then we must ignore the earlier parts of the subtitle segment and ensure that the next subtitle segment download starts roughly where it would if we had subtitles enabled at tune time
                    LOG_LOW("Adjusting subtitles hangover due to playlist duration differences: " + porting::lexical_cast<porting::string>(-playlistGranularityAdjustment));
                    m_slot.addSubtitlesHangover(-playlistGranularityAdjustment);
                }

                if (isTrickModeActive() && m_isFirstSegmentAfterTrickModeEnabled) {
                    DurationMs timeFromStartOfPlaylist = 0;
                    DurationMs timeFromStartOfPlaylistAdjusted = 0;
                    (void) m_fileParser->getTimeUntilSegment(m_currentLoadedVideoPlaylist, static_cast<unsigned long>(targetSegmentId), timeFromStartOfPlaylist);
                    // adjust in direction of trick mode
                    targetSegmentId += (m_currentTrickModeState.m_trickModeSpeedDirection > 0) ? 1 : -1;
                    (void) m_fileParser->getTimeUntilSegment(m_currentLoadedVideoPlaylist, static_cast<unsigned long>(targetSegmentId), timeFromStartOfPlaylistAdjusted);

                    const DurationMs offsetOriginal = state.getTargetTimeFromPlaylistStart() - timeFromStartOfPlaylist;
                    const DurationMs offsetAdjusted = state.getTargetTimeFromPlaylistStart() - timeFromStartOfPlaylistAdjusted;
                    // see if the adjustment is better for reaching the target position
                    const bool useAdjusted = llabs(offsetAdjusted) < llabs(offsetOriginal);
                    LOG_LOW("Adjustment changed delta error from " + porting::lexical_cast<porting::string>(offsetOriginal)
                        + " to " + porting::lexical_cast<porting::string>(offsetAdjusted)
                        + ", prefer " + (useAdjusted ? "adjusted" : "original"));

                    if (!useAdjusted) {
                        targetSegmentId = segmentId;
                    }
                    else {
                        LOG_MESSAGE("Adjusted start segment due to trick mode, was " + porting::lexical_cast<porting::string>(segmentId));
                    }
                }
            } else {
                // just don't download anything.
                // Stream Will be marked later as being at the end for vod or needing to reload for live.
            }
        }
        break;
        case PerTypeState::PLAYLIST_LOCATE_BY_SEQUENCE_ID:
        {
            LOG_LOW("Selecting segment by sequence id");
            targetSegmentId = state.getNextDownload().getSegmentId();
        }
        break;
        case PerTypeState::SWITCH_PLAYLIST:
        {
            LOG_LOW("Selecting segment after playlist switch");
            // want to track if segment ids appear to match between different bitrates
            // use a branch prediction style algorithm?
            // at the moment, tries to detect matches based on segment ids being near to previous segment
            bool foundSegment = false;
            unsigned long segmentId;
            unsigned long currentDownloadSegmentId = static_cast<unsigned long>(state.getCurrentDownload().getSegmentId());


            // Is our current segment id still inside the known valid range?
            if (currentDownloadSegmentId >= state.getPlaylistReloadState().getRangeStart() &&
                currentDownloadSegmentId <= state.getPlaylistReloadState().getRangeEnd()) {
                segmentId = currentDownloadSegmentId;
                /// @todo insert discontinuity adjustments here?
                foundSegment = true;
            }
            else {
                LOG_LOW("Target segment id is not in new playlist");
            }

            if (!foundSegment) {
                if (isDynamicallyUpdating()
                    && (state.getPlaylistReloadState().getTimeBetweensSuccessfulLoads() > 0)
                    && (state.getPlaylistReloadState().getTimeBetweensSuccessfulLoads() > state.getCurrentDownload().getTimeFromStartOfPlaylist()))
                {
                    // segment we were using before we started to switch playlist was X seconds away from the end of the playlist, when we reloaded a playlist the time before this one
                    // on this reload (presumably with a different bitrate) we can't find the same segment id.
                    // If more than X seconds elapsed between last time we had a playlist (to originally choose the segment for previous bitrate) then it is not surprising it is not here
                    // to ensure proper A/V sync we need to retune to live point, set targetSegmentId to eventually reach retune code.
                    LOG_MESSAGE("Playlist doesn't include previous download " + porting::lexical_cast<porting::string>(currentDownloadSegmentId)
                        + " but enough time (" + porting::lexical_cast<porting::string>(state.getPlaylistReloadState().getTimeBetweensSuccessfulLoads()) + "ms) has elapsed for us to fall off");
                    targetSegmentId = currentDownloadSegmentId;
                } else {

                    m_fileParser->getSegmentByTime(state.getNextFragmentLabel(), state.getCurrentDownload().getTimeFromStartOfPlaylist(), segmentId);
                    if (segmentId != (unsigned long)CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT) {
                        if ((currentDownloadSegmentId != CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT) && ((segmentId == (currentDownloadSegmentId - 1)) ||
                            (segmentId == (currentDownloadSegmentId + 1)))) {
                            // segment we think we want is one segment id off from target segment id, assume we really want the same segment id?
                            LOG_MESSAGE("Playlist says use " + porting::lexical_cast<porting::string>(segmentId) +
                                " but trying " + porting::lexical_cast<porting::string>(currentDownloadSegmentId) + " based on sequence id");
                            segmentId = currentDownloadSegmentId;
                        }
                        foundSegment = true;
                    }
                }
            }
            if (foundSegment) {
                if (!state.changingLabelSameFragment()) {
                    if (m_currentTrickModeState.m_trickModeSpeedDirection > 0) {
                        // Increase targetSegmentId. When it gets bigger than rangeEnd,
                        // playback will stop.
                        if (iframeSkipValue == 0) {
                            segmentId += 1;
                        } else {
                            segmentId += iframeSkipValue;
                        }
                    } else if (m_currentTrickModeState.m_trickModeSpeedDirection < 0) {
                        if (targetSegmentId > state.getPlaylistReloadState().getRangeStart()) {
                            // Decrease targetSegmentId if it is larger than the minimum sequence number
                            if (iframeSkipValue == 0) {
                                segmentId--;
                            } else {
                                segmentId -= iframeSkipValue;
                            }
                        }
                    }
                }
                targetSegmentId = segmentId;
            } else {
                // leave it as INVALID_SEGMENT
            }
        }
        break;
        case PerTypeState::NEXT_FRAGMENT:
        {
            LOG_LOW("Selecting segment by moving to next");
            targetSegmentId = state.getCurrentDownload().getSegmentId();
            if (m_currentTrickModeState.m_trickModeSpeedDirection > 0) {
                // Increase targetSegmentId. When it gets bigger than rangeEnd,
                // playback will stop

                if (iframeSkipValue == 0) {
                    targetSegmentId++;
                }
                else {
                    targetSegmentId += iframeSkipValue;
                }
            }
            else if (m_currentTrickModeState.m_trickModeSpeedDirection < 0) {
                if (targetSegmentId > state.getPlaylistReloadState().getRangeStart()) {
                    // Decrease targetSegmentId if it is larger than the minimum sequence number

                    if (iframeSkipValue == 0) {
                        targetSegmentId--;
                    }
                    else {
                        targetSegmentId -= iframeSkipValue;
                    }
                }
                else {
                    // As targetSegmentId cannot be smaller than the minimum sequence number,
                    // set it to be INVALID_SEGMENT and then it will be treated as "end of stream"
                    targetSegmentId = CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT;
                }
            }
            else {
                // Direction can't be 0 but if it happens keep the current segment ID
            }
        }
        break;
        case PerTypeState::END_OF_PLAYLIST:
        default:
            // shouldn't get here
            break;
        };


        LOG_MESSAGE("Target is " + porting::lexical_cast<porting::string>(targetSegmentId));
        bool backwardPlaylist = state.lastPlaylistGoesBackwards();
        // adjust behaviour for range in playlist, except if we are in trick modes, as jumping multiple segments is perfectly normal at high speeds, which can result in going past the end
        if (!isTrickModeActive() &&
            targetSegmentId != CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT &&
            (targetSegmentId < state.getPlaylistReloadState().getRangeStart() ||
            targetSegmentId > (state.getPlaylistReloadState().getRangeEnd() + 1)) &&
            !backwardPlaylist) { // if last playlist goes backwards, we'll always reload the playlist

            m_fallenOffPlaylist = true;
            // fallen off back or front of playlist
            // need to resync across streams
            // need to post event to stop current downloads and resync/position
            LOG_MESSAGE("Target " + porting::lexical_cast<porting::string>(targetSegmentId) + " is not within playlist range: "
                        + porting::lexical_cast<porting::string>(state.getPlaylistReloadState().getRangeStart()) + " - " +
                        porting::lexical_cast<porting::string>(state.getPlaylistReloadState().getRangeEnd()));
            // if this is the main stream (v/v&a), we should retune, if this is a complementary stream, correct position and retry
            if (state.getStreamType() == ABR_STREAM_VIDEO) {
                if(m_sessionConfig._sessionType != ABR_SESSION_TYPE_NRTRECORDING &&
                   m_sessionConfig._disableRetune != true) {
                    nextAction = NEXT_ACTION_RETUNE;
                    retuneMode = (RETUNE_TO_START_OF_REVIEW_BUFFER == m_retuneType) ? ABR_POSITION_REVIEW_BUFFER_START : ABR_POSITION_START_POINT;
                } else {
                    if (m_sessionConfig._disableRetune == true) {
                        LOG_MILESTONE("disableRetune");
                    }
                    nextAction = NEXT_ACTION_PLAYLIST_RELOAD;
                }
            } else {
                LOG_MESSAGE("Not retuning as this is not the major stream. Re-adjusting request to be within range");
                nextAction = NEXT_ACTION_SEGMENT_DOWNLOAD;
                if (targetSegmentId < state.getPlaylistReloadState().getRangeStart()) {
                    targetSegmentId = state.getPlaylistReloadState().getRangeStart();
                } else {
                    targetSegmentId = state.getPlaylistReloadState().getRangeEnd() + 1;
                }
            }
        } else if (targetSegmentId != CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT &&
            targetSegmentId >= state.getPlaylistReloadState().getRangeStart() &&
            targetSegmentId <= state.getPlaylistReloadState().getRangeEnd() &&
            !backwardPlaylist) {

            m_fallenOffPlaylist = false;
            nextAction = NEXT_ACTION_SEGMENT_DOWNLOAD;
            // segment is in new playlist but we may have to re-tune to live if we were tuned to live before
            if (RETUNE_TO_LIVE_POINT == m_retuneType &&
                state.justGotPlaylist() &&
                isDynamicallyUpdating() &&
                !m_slot.inSubtitlesCatchup() &&
                state.getStreamType() != ABR_STREAM_SUBTITLE &&
                m_sessionConfig._sessionType == ABR_SESSION_TYPE_PLAYBACK) { // This check is not really needed as in a non-playback mode retune type should not be RETUNE_TO_LIVE_POINT. But the check makes sense, so might as well leave it.

                DurationMs livePosition = 0;
                unsigned long sequenceNoAtLivePoint = 0;
                if (m_fileParser->getLivePosition(m_currentPlaylists[state.getStreamType()], livePosition, m_bandwidthPolicy, &sequenceNoAtLivePoint) &&
                    targetSegmentId < sequenceNoAtLivePoint && m_currentTrickModeState.m_trickModeSpeedDirection > 0 &&
                    m_sessionConfig._disableRetune != true) {
                    // Just after a playlist reload next segment is before the live point.
                    // We'll check outside this function if we should re-tune to the live point.
                    nextAction = NEXT_ACTION_RETUNE;
                    retuneMode = ABR_POSITION_START_POINT;
                } else {
                    if (m_sessionConfig._disableRetune == true) {
                        LOG_MILESTONE("disableRetune");
                    }
                }
            }
        } else {
            if(backwardPlaylist) {
                m_fallenOffPlaylist = true;
            } else {
                m_fallenOffPlaylist = false;
            }

            if (m_fileParser->isDynamicallyUpdating() && 
                  (!isTrickModeActive() &&
                   (!backwardPlaylist ||
                    (backwardPlaylist && ABR_SESSION_TYPE_NRTRECORDING == m_sessionConfig._sessionType) ||
                    (backwardPlaylist && m_sessionConfig._sessionType != ABR_SESSION_TYPE_NRTRECORDING && state.getReloadRetryCountForNonNRT() < 10)))) {

                    nextAction = NEXT_ACTION_PLAYLIST_RELOAD;
            } else {
                // In trickmodes: Delivery of acquired segments should NOT be actively stopped here (on the download thread)
                // Because that causes any undelivered segments to be discarded as soon as all segment downloads complete.
                // This is particularly noticeable when in FF/RW x30 when single iframes (8 seconds apart) are being downloaded.
                // Just set nextAction here (when trickmode downloads reach end of asset) to allow undelivered iframes to be delivered.
                nextAction = NEXT_ACTION_REACHED_END;
            }
        }

        return targetSegmentId;
    }

    bool HlsProtocol::setupNextDownload(PerTypeState& state, AbsoluteTimeValue loadTime, const porting::string& label, const bool retryRequested) {
        static const DurationMs DelayAfterFailedTransfer = 500;
        // on first download, find segment in current playlist based on seek position

        // while positioning, adjust next segment based on PTS

        // when playlist is updated
        //   try to find same segment in new playlist
        // if same playlist label as before, use fragment uri
        // if different label, use position from start of playlist - may be inaccurate for live
        // if within on sequence id of previous fragment, assume sequence ids are aligned and use that
        // final adjustment based on PTS once download starts, with large margin for error

        // if same label and uri is not in new playlist, go to start of playlist (live) or end (vod)

        // when at live point, current uri is in playlist but no segments afterwards
        //     need to reload playlist

        // also reload based on cadence, target duration

        bool startedSegmentDownload = false;


        state.cancelPendingReloadTask();

        if(m_pendingNetworkOffPeriod) {
            // make sure there is no pending download event
            m_pendingNetworkOffPeriod->cancel();
            m_pendingNetworkOffPeriod.reset();
        }

        // we will back off before the next try. So long as that still leaves us with some form of buffer remaining, it is worth trying the same segment again.
        const DurationMs MinimumBufferDurationForRetries = DelayAfterFailedTransfer * 2;

        bool changedVariant = false;
        if(state.getNextFragmentLabel() != label) {
            if((state.getFragmentTransferFailureCount() > 0) && ((m_bandwidthPolicy.getBufferDuration() > MinimumBufferDurationForRetries)
                || (m_assetType != ABR_ASSET_TYPE_LIVE && state.getLastFragmentDownloadHttpStatusCode() == 502))) {
                if(PerTypeState::NEXT_FRAGMENT == state.getFlowState()) {
                    // if retrying, keep looking for same fragment
                    state.setChangingLabelSameFragment(true);
                }
            }
            // changed representation
            const UriPair oldPlaylistUrl = m_fileParser->getPlaylistUrl(state.getNextFragmentLabel());

            if(PerTypeState::PLAYLIST_LOCATE_BY_TIME == state.getFlowState()) {
                // if locating a specific fragment, don't use SWITCH_PLAYLIST logic
                LOG_MESSAGE("Using variant " + label + " instead of " + state.getNextFragmentLabel());
            } else {
                state.setFlowState(PerTypeState::SWITCH_PLAYLIST);
                LOG_MESSAGE("Changing variant from " + state.getNextFragmentLabel() + " to " + label + (state.changingLabelSameFragment() ? " (Staying on same fragment)" : ""));
            }
            state.setNextFragmentLabel(label);
            changedVariant = true;

            if (!oldPlaylistUrl.absoluteUri.empty() && isDynamicallyUpdating()) {
                // forget old playlist redirection when we switch bitrates
                porting::shared_ptr<EResetRedirection> resetRedirection(new EResetRedirection(oldPlaylistUrl));
                m_eventQueue.queueEvent(resetRedirection);
            }
        }

        // Playlist reload options and timings
        bool reloadRequest = false;
        AbsoluteTimeValue nextReloadTime = loadTime;
        DurationMs timeSinceLastReload = 0;
        // Decide if we should reload the playlist, may be ignored if we are changing variant or haven't fetched this playlist yet
        if (state.getFragmentTransferFailureCount() != 1) {
            // either this is first time we are trying this segment, or it has failed multiple times
            if (!state.justGotPlaylist()) {
                // see if we should reload the playlist instead of downloading a segment
                // we could decide here to reload the playlist in the future, and so trigger a delayed reload
                reloadRequest = isPlaylistReloadNeeded(loadTime, state.getStreamType(), false, true, nextReloadTime, timeSinceLastReload);
            } else {
                // last thing we did was download a playlist for this stream, so try to download a segment before we retry playlist again
                if (m_state.isStreaming()) {
                    // we might still decide to reload the playlist if we are at the live point, and so we still want to determine the required delays
                    // we ignore the decision to reload so we can ensure we consider the segment download first
                    // this call will update the "nextReloadTime" and "timeSinceLastReload" even if we ignore the result
                    if (isPlaylistReloadNeeded(loadTime, state.getStreamType(), false, true, nextReloadTime, timeSinceLastReload)) {
                        // want to make some progress towards downloading segments instead of playlists
                        LOG_MESSAGE("Just got playlist, ignoring reload request - attempting to fetch segment");
                    } else {
                        // no playlist reload needed, continue with segment download
                    }
                } else {
                    // not streaming, so not expecting to reload the playlist
                }
            }
        } else {
            // never attempt a playlist reload after first segment download failure
            // retry the segment download
        }
        // make sure we have loaded the playlist
        const bool playlistNotLoaded = !m_fileParser->hasPlaylistBeenLoaded(label);
        if(playlistNotLoaded || (changedVariant && isDynamicallyUpdating())) {
            if (playlistNotLoaded) {
                LOG_MESSAGE("Forcing first load of playlist: " + label);
            } else {
                LOG_MESSAGE("Forcing reload for change of variant with dynamic playlist");
            }
            state.setFragmentDownloadDelay(0);
            beginDocumentTransfer(loadTime, label, state.getStreamType());
        } else if(reloadRequest) {
            LOG_MESSAGE("Doing reload instead of download");
            // if we are not already changing variant, make a bitrate decision
            // needs state machine here to avoid downloading same playlist twice for vod content?
            if((ABR_STREAM_VIDEO == state.getStreamType()) && !changedVariant && makeBitrateDecision()) {
                LOG_MESSAGE("Changing variant from " + m_currentPlaylists[ABR_STREAM_VIDEO] + " to " + m_subChannel.getLabelledBitrate() + " while reloading");
                m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
                state.setNextFragmentLabel(m_currentPlaylists[ABR_STREAM_VIDEO]);

                state.setFragmentDownloadDelay(0);
                beginDocumentTransfer(loadTime, state.getNextFragmentLabel(), state.getStreamType());
            } else {
                LOG_MESSAGE("Attempting to reload " + state.getNextFragmentLabel());
                reloadPlaylistIfNeeded(loadTime, label, state.getStreamType(), false, changedVariant, nextReloadTime, timeSinceLastReload);
            }
        } else {
            const bool wasWaitingAtLivePoint = state.waitingAtLivePoint();

            unsigned long start, end;
            m_fileParser->getSegmentRange(start, end, label);
            if(state.getPlaylistReloadState().getRangeStart() != start || state.getPlaylistReloadState().getRangeEnd() != end) {
                // should never get here, implies stale state!
                LOG_ERROR("Parser Range: [ " + porting::lexical_cast<porting::string>(start) + ", "
                    + porting::lexical_cast<porting::string>(end) + " ] doesn't match current reload state (stale state?) [ "
                    + porting::lexical_cast<porting::string>(state.getPlaylistReloadState().getRangeStart()) + ", "
                    + porting::lexical_cast<porting::string>(state.getPlaylistReloadState().getRangeEnd()) + " ]");
            }

            // We only early timeout if we think there is another rep that can complete in time, so we do not want to move on if this is an early timeout.
            // early timeout flag is not cleared until we successfully download a segment, so this can mask other failure causes, like network errors
            const bool wasEarlyTimeout = (state.getFragmentTransferFailureCount() == 1) && m_bandwidthPolicy.wasEarlyTimeout();
            if(!wasEarlyTimeout && state.getFragmentTransferFailureCount() > 0) {
                if (!state.justGotPlaylist()) {
                    // need to be able to defer the download, to avoid spamming retry attempts!
                    // no need to delay if we have reloaded a playlist
                    // no need to delay if the failure was due to a cancel triggered to switch speeds
                    state.setFragmentDownloadDelay(DelayAfterFailedTransfer);
                }
                // Check if the buffer has enough data to try again
                if (m_bandwidthPolicy.getBufferDuration() > MinimumBufferDurationForRetries || m_lastSegmentRetryInstruction == ABR_RETRY) {
                    if (PerTypeState::NEXT_FRAGMENT == state.getFlowState() || m_lastSegmentRetryInstruction == ABR_RETRY) {
                        // peek at the pending delivery mode
                        const ABR_DELIVERY_MODE newDeliveryMode = m_pendingDeliveryMode;
                        if (newDeliveryMode == ABR_DELIVERY_MODE_PAUSED) {
                            // would change to paused mode, but stuck downloading this chunk
                            if (m_assetType != ABR_ASSET_TYPE_LIVE && state.getLastFragmentDownloadHttpStatusCode() == 502) {
                                LOG_MESSAGE("Want to pause delivery but network unavailable so retry download of " + static_cast<const porting::string&>(state.getCurrentDownload().getUriDetails().getAbsoluteUri()) +
                                    " by force");
                                state.setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_SEQUENCE_ID);
                                state.getNextDownload().setSegmentId(state.getCurrentDownload().getSegmentId());
                                state.setFragmentDownloadDelay(m_fileParser->getTargetDuration());
                            } else {
                                LOG_MESSAGE("Not retrying download of " + static_cast<const porting::string&>(state.getCurrentDownload().getUriDetails().getAbsoluteUri()) + " about to switch to paused mode");
                            }
                        } else {
                            // If we 404'd the playlist will help determine whether we want to move on, if the network was unavailable, we can retry
                            if (state.getLastFragmentDownloadHttpStatusCode() == 404
                                && state.getCurrentDownload().getSegmentId() < state.getPlaylistReloadState().getRangeEnd()) {
                                LOG_MESSAGE("Moving on, as next segment is available in playlist");
                                // set to move on, findNextSegmentToDownload wont let it if its the last in the playlist
                                state.setFlowState(PerTypeState::NEXT_FRAGMENT);
                                if (retryRequested) {
                                    // If the retry was requested by the host, apply a delay of target duration.
                                    state.setFragmentDownloadDelay(m_fileParser->getTargetDuration());
                                } else {
                                    state.setFragmentDownloadDelay(0);
                                }
                            } else {
                                LOG_MESSAGE("Retrying download of " + static_cast<const porting::string&>(state.getCurrentDownload().getUriDetails().getAbsoluteUri()) +
                                    " either by force, or while buffer level is good (" + porting::lexical_cast<porting::string>(m_bandwidthPolicy.getBufferDuration()) + ")");
                                state.setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_SEQUENCE_ID);
                                state.getNextDownload().setSegmentId(state.getCurrentDownload().getSegmentId());
                            }
                        }
                    }
                } else {
                    if (m_state.isStreaming()) {
                        if (m_assetType == ABR_ASSET_TYPE_LIVE) {
                            LOG_MESSAGE("Moving on, as buffer level has reached " + porting::lexical_cast<porting::string>(m_bandwidthPolicy.getBufferDuration()));
                            // set to move on, findNextSegmentToDownload wont let it if its the last in the playlist
                            state.setFlowState(PerTypeState::NEXT_FRAGMENT);
                        } else {
                            if (state.getLastFragmentDownloadHttpStatusCode() == 502) {
                                LOG_MESSAGE("Retrying download of " + static_cast<const porting::string&>(state.getCurrentDownload().getUriDetails().getAbsoluteUri()) +
                                    " by force");
                                state.setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_SEQUENCE_ID);
                                state.getNextDownload().setSegmentId(state.getCurrentDownload().getSegmentId());
                            }
                        }
                    }
                }
            }

            LOG_MESSAGE("State: " + state.getFlowStateString() + " label: " + label
                + " range [ " + porting::lexical_cast<porting::string>(state.getPlaylistReloadState().getRangeStart()) + ", "
                + porting::lexical_cast<porting::string>(state.getPlaylistReloadState().getRangeEnd())
                + " ] last id: " + porting::lexical_cast<porting::string>(state.getCurrentDownload().getSegmentId()) +
                " next id: " + porting::lexical_cast<porting::string>(state.getNextDownload().getSegmentId()) +
                " delay: " + porting::lexical_cast<porting::string>(state.getFragmentDownloadDelay()));

            NextAction nextAction = NEXT_ACTION_SEGMENT_DOWNLOAD;
            ABR_POSITION_TYPE retuneMode = ABR_POSITION_START_POINT;
            porting::uint64_t targetSegmentId = findNextSegmentToDownload(state, nextAction, retuneMode);

            state.setWaitingAtLivePoint(nextAction == NEXT_ACTION_PLAYLIST_RELOAD);

            porting::shared_ptr<ExSeekRequest> playlistResyncNeeded;
            switch(nextAction) {
            case NEXT_ACTION_RETUNE:
                // trigger a retune, since we should only be able to fall off the playlist in live playback
                // this should retune to the live point or continue from the first segment of the playlist.
                if (m_state.isStreaming() && m_bandwidthPolicy.getBufferDuration() <= 0) {
                    LOG_MESSAGE("Internally triggering a seek to resync to playlist while buffer is empty");
                    m_bandwidthPolicy.notifyInternalSeek();
                }
                playlistResyncNeeded.reset(new ExSeekRequest(0, retuneMode));

                // we discovered a problem with target and this playlist,
                // make sure other playlists are also reloaded and we don't use stale versions
                m_fileParser->forceReloadOfOtherPlaylists(label);

                // Flush only if we are not in trick speed and fell off the playlist
                if (!isTrickModeActive() && m_fallenOffPlaylist) {
                    // will flush!
                } else {
                    playlistResyncNeeded->skipFlush();
                }
                m_eventQueue.queueEvent(playlistResyncNeeded);
                // Reset as we are retuning.
                state.setFragmentTransferFailureCount(0);
                m_slot.resetFailureCount(state.getStreamType());
                LOG_PROD_WARNING("Will re-tune to " + ((retuneMode == ABR_POSITION_REVIEW_BUFFER_START) ? "the start of the review buffer" : "the live point"));
                break;

            case NEXT_ACTION_REACHED_END:
                LOG_MESSAGE("Reached the end of playlist");
                handleStreamReachingEnd(state);
                if (m_slot.slotFull()) {
                    deliver();
                    startSlot(loadTime);
                }
                break;
            case NEXT_ACTION_SEGMENT_DOWNLOAD:
                LOG_MESSAGE("Will download segment " + porting::lexical_cast<porting::string>(targetSegmentId));
                state.setChangingLabelSameFragment(false);
                if (PerTypeState::HlsSegmentDetails::InitSegment != state.getNextDownload().getSegmentType()) {
                    state.setNextDownload(PerTypeState::HlsSegmentDetails(label, targetSegmentId));
                }

                if((state.getFragmentTransferFailureCount() > 0) &&
                   (state.getNextDownload().getSegmentId() != state.getCurrentDownload().getSegmentId())) {
                    if (m_state.isStreaming()) {
                        // we only add the missing data if we have started streaming - check finishedWithFailedSegment() implementation doesn't change!
                        LOG_WARNING("Need to add " + porting::lexical_cast<porting::string>(state.getCurrentDownload().getDuration()) + "ms of missing data");
                    } else {
                        LOG_MESSAGE("Skipping over " + porting::lexical_cast<porting::string>(state.getCurrentDownload().getDuration()) + "ms of data");
                    }
                    // since we are moving on, invalidate the target PTS value so we don't try looking for this segment again
                    state.getLastSuccessfulDownload().setActualSegmentPts(ABR_PTS_90_KHZ_UNDEFINED);
                    state.setFragmentTransferFailureCount(0);
                    startedSegmentDownload = finishedWithFailedSegment(state, loadTime, wasWaitingAtLivePoint, reloadRequest, changedVariant, nextReloadTime, timeSinceLastReload);
                } else {
                    startedSegmentDownload = doNextDownload(state, loadTime, wasWaitingAtLivePoint, reloadRequest, changedVariant, nextReloadTime, timeSinceLastReload);
                }
                break;
            case NEXT_ACTION_PLAYLIST_RELOAD:
                state.getNextDownload().setSegmentId(targetSegmentId);
                if (state.getFragmentTransferFailureCount() > 0 && m_bandwidthPolicy.getBufferDuration() < MinimumBufferDurationForRetries) {
                    // If we get here, we are both almost out of buffer, and also have no more segments available in our currently downloaded playlist.
                    // finishedWithFailedSegment will publish missing data, then re-determine that there are no more segments to download, and trigger a playlist reload
                    LOG_MESSAGE("we are at the live point and our buffer is depleted, assuming the network is lost/unusable. Publishing missing data");
                    state.getLastSuccessfulDownload().setActualSegmentPts(ABR_PTS_90_KHZ_UNDEFINED);
                    state.setFragmentTransferFailureCount(0);
                    m_slot.resetFailureCount(state.getStreamType());
                    startedSegmentDownload = finishedWithFailedSegment(state, loadTime, wasWaitingAtLivePoint, reloadRequest, changedVariant, nextReloadTime, timeSinceLastReload);
                } else {
                    LOG_MESSAGE("Will reload the playlist");
                    doPlaylistReload(state, loadTime, wasWaitingAtLivePoint, reloadRequest, changedVariant, nextReloadTime, timeSinceLastReload);
                }
                break;
            case NEXT_ACTION_DO_NOTHING:
            default:
                LOG_ERROR("Not doing anything for " + label);
                break;
            };
        }
        return startedSegmentDownload;
    }

    void HlsProtocol::doPlaylistReload(PerTypeState &state, const AbsoluteTimeValue now, const bool wasWaitingAtLivePoint, const bool reloadRequest, const bool changedVariant, const AbsoluteTimeValue nextReloadTime, const DurationMs timeSinceLastReload) {
        if(state.waitingAtLivePoint()) {
            if(wasWaitingAtLivePoint) {
                LOG_MESSAGE("Was at live point, still at live point, looking for " + porting::lexical_cast<porting::string>(state.getNextDownload().getSegmentId()));
            } else {
                LOG_MESSAGE("Reached live point, looking for " + porting::lexical_cast<porting::string>(state.getNextDownload().getSegmentId()) +
                            ", want playlist reload for " + state.getNextFragmentLabel());
            }
        }
        if(state.getNextDownload().getSegmentId() != CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT) {
            state.setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_SEQUENCE_ID);
        }
        bool changedVariantHere = changedVariant;
        bool reloadRequestHere = reloadRequest;
        if((ABR_STREAM_VIDEO == state.getStreamType()) && !changedVariant && makeBitrateDecision()) {
            LOG_MESSAGE("Attempting to reload and change variant from " + m_currentPlaylists[ABR_STREAM_VIDEO] + " to " + m_subChannel.getLabelledBitrate() + " while reloading");
            m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
            changedVariantHere = true;
            reloadRequestHere = true;
            state.setNextFragmentLabel(m_currentPlaylists[ABR_STREAM_VIDEO]);
        } else {
            LOG_MESSAGE("Attempting to reload " + state.getNextFragmentLabel());
        }

        reloadPlaylistIfNeeded(now, state.getNextFragmentLabel(), state.getStreamType(), reloadRequestHere, changedVariantHere, nextReloadTime, timeSinceLastReload);
    }

    bool HlsProtocol::doNextDownload(PerTypeState &state, const AbsoluteTimeValue now, const bool wasWaitingAtLivePoint, const bool reloadRequest,
                                    const bool changedVariant, const AbsoluteTimeValue nextReloadTime, const DurationMs timeSinceLastReload) {

        state.setDecryptedSegment(false);

        bool startedSegmentDownload = false;
        // Find the next fragment to download
        m3u8::CurrentPosition nextFragmentPosition;
        ByteRangeUri uriDetails, mediaInitSectionUriDetails;
        generateURI(state.getNextDownload(), state.getStreamType(), nextFragmentPosition, uriDetails, mediaInitSectionUriDetails);
        state.getNextDownload().setTimeFromStartOfPlaylist(nextFragmentPosition.playlistPosition);

        porting::shared_ptr<porting::vector<char> > initSegment;
        bool initSegmentIsAvailable = m_initSegmentCache.retrieve(mediaInitSectionUriDetails.getAbsoluteUri(), now, initSegment);
        if(mediaInitSectionUriDetails.getAbsoluteUri().empty() ||
           (!mediaInitSectionUriDetails.getAbsoluteUri().empty() && initSegmentIsAvailable)) {
            state.getNextDownload().setUriDetails(uriDetails);
            state.getNextDownload().restoreCountOfRetries(state.getCurrentDownload());
            state.getNextDownload().setSegmentType(PerTypeState::HlsSegmentDetails::MediaSegment);

            // In generateURI function, uri and preprocessInfo is fully configured.
            // Now we can check if the transfer target is encrypted byte-range

            if (isTrickModeActive()) {
                if (state.getNextDownload().getPreprocessInfo().getEncryptionMethod() == crypt::ENCRYPTION_METHOD_AES_128) {
                    if (state.getNextDownload().getUriDetails().hasByteRange()) {
                        // calculate front margin and back margin.
                        //    16 bytes boundary : |        |        |        |     ....       |        |
                        // 1. Byte range        :               ###################################
                        // 2. Front margin      :          #####
                        // 3. Back margin       :                                                  ####
                        // 4. IV                : #########
                        // 5. Data to download  : #####################################################
                        // 6. Data to decrypt   :          ############################################
                        // 7. Data to deliver   :               ###################################
                        /// FIXME: adjust offset to start of chunk to download PAT/PMT for first I-frame?
                        PartialData& partialData(state.getNextDownload().getPreprocessInfo().getPartialData());
                        ByteRange range = partialData.set(abr::crypt::AES_128_CYPHER_BLOCK_LENGTH, state.getNextDownload().getUriDetails().getByteRange());
                        state.getNextDownload().getUriDetails().setByteRange(range);
                    }
                }
            }
            if (state.getNextDownload().getUriDetails().getAbsoluteUri().empty()) {
                LOG_MESSAGE("Want to get " + porting::lexical_cast<porting::string>(state.getNextDownload().getSegmentId()) + ", but need playlist reload");
                doPlaylistReload(state, now, wasWaitingAtLivePoint, reloadRequest, changedVariant, nextReloadTime, timeSinceLastReload);
            }
            else {
                if (wasWaitingAtLivePoint) {
                    LOG_MESSAGE("Was at live point, now downloading, found " + porting::lexical_cast<porting::string>(state.getNextDownload().getSegmentId()));
                }

                if (CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT == state.getFirstSegmentId()) {
                    state.setFirstSegmentId(state.getNextDownload().getSegmentId());
                }

                // next download will use the next segment id
                state.setFlowState(PerTypeState::NEXT_FRAGMENT);
                state.setWaitingAtLivePoint(false);
                if (state.getNextDownload().getSegmentId() == state.getPlaylistReloadState().getRangeEnd() && isDynamicallyUpdating()) {
                    state.setWaitingAtLivePoint(true);
                }

               if (m_state.isPositioning()) {
                    m_slot.updateDuration(state.getStreamType(), state.getNextDownload().getDuration());
                }
                state.getNextDownload().setActualSegmentPts(ABR_PTS_90_KHZ_UNDEFINED);

                if (shouldUseTargetPts(state)) {
                    state.getNextDownload().setTargetSegmentPts((iso13818_1::PCR(state.getLastSuccessfulDownload().getActualSegmentPts(), 0) +
                        iso13818_1::PCR().fromMilliseconds(state.getLastSuccessfulDownload().getDuration())).getBase());
                    LOG_LOW("Setting target PTS to " + porting::lexical_cast<porting::string>(state.getNextDownload().getTargetSegmentPts())
                            + " based on last download pts " + porting::lexical_cast<porting::string>(state.getLastSuccessfulDownload().getActualSegmentPts())
                            + " and duration " + porting::lexical_cast<porting::string>(state.getLastSuccessfulDownload().getDuration()));
                }
                else {
                    state.getNextDownload().setTargetSegmentPts(ABR_PTS_90_KHZ_UNDEFINED);
                }
                startedSegmentDownload = true;
            }
        }
        else {
            // we'll read init section from the specified location in EXT-X-MAP tag
            state.getNextDownload().setUriDetails(mediaInitSectionUriDetails);
            state.getNextDownload().restoreCountOfRetries(state.getCurrentDownload());
            state.getNextDownload().setSegmentType(PerTypeState::HlsSegmentDetails::InitSegment);
            startedSegmentDownload = true;
        }

        if (startedSegmentDownload && m_playlistReloadedWhileInResyncMode && isDynamicallyUpdating() &&
            ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_activeDeliveryMode) {

            DurationMs livePosition = 0;
            unsigned long mediaSequenceNo = 0;
            if(m_fileParser->getLivePosition(m_currentPlaylists[ABR_STREAM_VIDEO], livePosition, m_bandwidthPolicy, &mediaSequenceNo) &&
               m_firstVideoSegmentDeliveredAfterResync != -1 &&
               m_firstVideoSegmentDeliveredAfterResync <= static_cast<long>(mediaSequenceNo)) {
                // Now that we are at the live point, we can let the bridge change the delivery mode
                // of all the listeners including the deliverer that we're interested in.
                // Then the deliverer will start sending streamingReady callbacks again.
                m_callbacks.changeDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING);
                checkDeliveryMode(); // to update the m_ActiveDeliveryMode
            }
        }

        if (startedSegmentDownload) {
            state.setCurrentDownload(state.getNextDownload());
            // delay the download until we are no longer above the capped buffer level... UNLESS we are doing a sub catchup!
            if (state.getFragmentDownloadDelay() == 0 && !m_slot.inSubtitlesCatchup()) {
                if (isTrickModeActive()) {
                    // Dont store more than 5 seconds worth of iframes. If we get beyond that, delay the next retrieval
                    unsigned long  targetSize = m_sessionConfig._cappedIframeToDeliver * 5u;

                    if (m_iframeHolder.size() >= targetSize) {
                        DurationMs unitDelayMs = MILLISECONDS_IN_SECOND / (static_cast<DurationMs>(m_sessionConfig._cappedIframeToDeliver));
                        const DurationMs delay = static_cast<DurationMs>(m_iframeHolder.size() - targetSize) * unitDelayMs;
                        state.setFragmentDownloadDelay(porting::max(delay, DurationMs(0)));
                    }
                } else {
                    const DurationMs delay = m_bandwidthPolicy.getBufferDuration() - static_cast<DurationMs>(m_sessionConfig._selection._transitionPoints._maxBufferMs);
                    state.setFragmentDownloadDelay(porting::max(delay, DurationMs(0)));
                }
            }
            beginSegmentTransfer(state.getStreamType(), state.getCurrentDownload(), state.getFragmentDownloadDelay(), initSegment);
            state.setFragmentDownloadDelay(0);
            // Segment transfer started. Regardless the result the next download won't follow a playlist reload
            state.setJustGotPlaylist(false);
        }
        return startedSegmentDownload;
    }

    bool HlsProtocol::shouldUseTargetPts(PerTypeState &state) {
        return
            // Because the first Pts in a subtitle segment occurs only at the point of the first subtitle being displayed (which could be any time)
            // it cannot be relied upon to estimate the the target pts of the next segment.
            state.getStreamType() != ABR_STREAM_SUBTITLE
            // Should not use targetPTS for trick modes, as there may be a large gap between chosen iframes
            && !isTrickModeActive()
            // Was there a useful PTS on the previous download to compare to?
            && state.getLastSuccessfulDownload().getActualSegmentPts() != ABR_PTS_90_KHZ_UNDEFINED
            // The last segment has playable data
            && state.getLastSuccessfulDownload().getDuration() > 0
            // there is not a discontinuity between the previous and next segments
            && !m_fileParser->isMediaSourceFirstAfterDiscontinuity(state.getNextFragmentLabel(), saturating_cast<unsigned long>(state.getNextDownload().getSegmentId()));
    }

    void HlsProtocol::beginSegmentTransfer(ABR_STREAM_TYPE streamType, PerTypeState::HlsSegmentDetails& segmentDetails,
        const DurationMs delayBeforeTransfer, porting::shared_ptr<porting::vector<char> > initSegment) {

        LOG_MESSAGE("Downloading " + porting::lexical_cast<porting::string>(segmentDetails.getSegmentId()) + " @ " + segmentDetails.getLabel()
            + " via " + static_cast<const porting::string&>(segmentDetails.getUriDetails().getAbsoluteUri()) +
            (delayBeforeTransfer > 0 ? porting::string(" after ") + porting::lexical_cast<porting::string>(delayBeforeTransfer) + " ms" : porting::string()));
        beginFragmentTransfer(segmentDetails.getUriDetails(),
            m_fileParser->getPlaylistUrl(segmentDetails.getLabel()).absoluteUri,
            streamType,
            segmentDetails.getPreprocessInfo(),
            static_cast<unsigned long>(segmentDetails.getSegmentId()),
            segmentDetails.getDuration(),
            segmentDetails.getUtcAsEpochMs(),
            delayBeforeTransfer,
            initSegment);
    }

    void HlsProtocol::updateDurationAndCalculateSeekPosition() {
        UtcTimeInstant start;
        UtcTimeInstant end;
        DurationMs totalDuration = m_fileParser->getTotalDuration(m_currentPlaylists[ABR_STREAM_VIDEO]);

        porting::vector<DurationMs> chunksDurations;
        m_fileParser->getThreeTargetDurations(m_currentPlaylists[ABR_STREAM_VIDEO], chunksDurations);
        m_fileParser->getUtcSegmentRange(start, end, m_currentPlaylists[ABR_STREAM_VIDEO]);

        if(!isDynamicallyUpdating()) {
            // Set the total duration of the VOD asset or the current playlist of LIVE asset
            m_positionCalc->setTotalDuration(totalDuration, chunksDurations.front(), start);
        } else {
            const DurationMs accumulatedTargetDuration = std::accumulate(chunksDurations.begin(), chunksDurations.end(), 0);
            const DurationMs distanceFromLive = m_bandwidthPolicy.notifyDistanceFromLiveForValidation(accumulatedTargetDuration);
            if (distanceFromLive > accumulatedTargetDuration) {
                LOG_WARNING("Overriding default distance from live due to configuration options!");
                m_fileParser->overrideDistanceFromLive(distanceFromLive);
                m_bandwidthPolicy.setLiveTargetBuffer(porting::min(distanceFromLive, static_cast<DurationMs>(m_sessionConfig._selection._transitionPoints._maxBufferMs)));
            }
            DurationMs livePosition = 0;
            if(m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
                if (!m_fileParser->getLivePosition(m_currentPlaylists[ABR_STREAM_VIDEO], livePosition, m_bandwidthPolicy)) {
                    LOG_WARNING("Could not calculate live position. Current position might be wrong.");
                }
            }


            m_positionCalc->setReviewDuration(totalDuration, distanceFromLive, chunksDurations.front(), livePosition, start);
        }
        issueBoundsNotifications(start, end);
    }

    void HlsProtocol::documentTransferStarting(const AbsoluteTimeValue startTime,
                                               const ABR_STREAM_TYPE streamType) {
        porting::string label = m_currentPlaylists[streamType];
        PerTypeState& state = m_streamState[streamType];
        state.setActivePlaylistTransfer(true);
        LOG_LOW("Starting transfer for " + label);

        // No longer pending
        if(state.hasPendingReloadTask()) {
            LOG_LOW("Clearing pending task, as transfer is now active");
            state.pendingTaskActioned();
        }

        state.getPlaylistReloadState().loadStarted(startTime);
    }

    void HlsProtocol::documentTransferComplete(const AbsoluteTimeValue completionTime,
                                               const porting::vector<char>& document,
                                               const ABR_STREAM_TYPE streamType,
                                               const porting::string& responseTime,
                                               const porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders)
    {
        porting::string label = m_currentPlaylists[streamType];
        m_streamState[streamType].setActivePlaylistTransfer(false);

        {
            const Uri mediaPlaylistUrl = m_fileParser->getPlaylistUrl(label).absoluteUri; // should use UriPair for redirect support
            if(!mediaPlaylistUrl.empty()) {
                // Parse the document
                m_dateRanges->clear();
                if(m_fileParser->parseDocument(m_dateRanges, document, mediaPlaylistUrl, "", label) && m_fileParser->isPlaylistValid(label)) {
                    // capture target duration for this stream type
                    m_streamState[streamType].setTargetDuration(m_fileParser->getTargetDuration());

                    const bool alreadyGotTargetPosition = m_positionCalc->hasTargetPositionFromPlaylistStart();
                    if(streamType == ABR_STREAM_VIDEO) {

                        notifyHostIfPlaylistGoesBackwards(streamType, label);

                        m_currentLoadedVideoPlaylist = label;

                        // Update bandwidth policy and slot
                        m_bandwidthPolicy.setIsLive(isDynamicallyUpdating());
                        m_slot.setLive(isDynamicallyUpdating());
                        if (isDynamicallyUpdating()) {
                            DurationMs livePosition = 0;
                            DurationMs totalDuration = m_fileParser->getTotalDuration(label);
                            if(m_fileParser->getLivePosition(label, livePosition, m_bandwidthPolicy)) {
                                m_bandwidthPolicy.setLiveTargetBuffer(totalDuration - livePosition);
                            }
                        }
                        if(!alreadyGotTargetPosition) {
                            // first time we load the playlist, update the bandwidth policy with the average segment duration for this content
                            // recalculates deadlines for channel change
                            m_bandwidthPolicy.setEstimatedSegmentDuration(m_fileParser->getSegmentLengthMs(label));
                            // should also trigger subchannel selection callback now and change bitrate?

                            DurationMs startOffset = 0;
                            if(m_fileParser->getStartOffsetMs(startOffset)) {
                                m_positionCalc->setStartOffset(startOffset);
                            }
                        }

                        // Calculate seek position from the start of playlist and update the re-tune type
                        updateDurationAndCalculateSeekPosition();

                        const ABR_ASSET_TYPE currentAssetType = m_fileParser->getAssetType();
                        const DurationMs currentAssetDuration = m_fileParser->getTotalDuration(label);
                        if(m_assetDuration == 0) {
                            m_assetDuration = currentAssetDuration;
                            m_assetType = currentAssetType;
                            const bool isTrickSpeedAvailable = (m_fileParser->getRepresentationsSize(true) != 0);
                            ABR_ASSET_INFO assetInfo = {
                                m_assetType,
                                static_cast<unsigned int>(m_assetDuration),
                                static_cast<unsigned int>(isTrickSpeedAvailable ? 1 : 0),
                                NULL,
                                0,
                                NULL,
                                0
                            };
                            // first time we got a video playlist after tuning
                            m_callbacks.handleStartOfAssetDownload(assetInfo);
                        } else {
                            if (currentAssetType != m_assetType && currentAssetType == ABR_ASSET_TYPE_VOD) {
                                LOG_LOW("Forcing VOD playlist reload after switch from Growing VOD");
                                m_fileParser->forceReloadAfterSwitchToVod();
                            }

                            if(currentAssetType != m_assetType || currentAssetDuration != m_assetDuration) {
                                m_assetDuration = currentAssetDuration;
                                m_assetType = currentAssetType;
                                const bool isTrickSpeedAvailable = (m_fileParser->getRepresentationsSize(true) != 0);
                                ABR_ASSET_INFO assetInfo = {
                                    m_assetType,
                                    static_cast<unsigned int>(m_assetDuration),
                                    static_cast<unsigned int>(isTrickSpeedAvailable ? 1 : 0),
                                    NULL,
                                    0,
                                    NULL,
                                    0
                                };
                                // asset type or duration changed after parsing this playlist
                                m_callbacks.handleAssetDetailChange(assetInfo);
                            }
                        }
                    } else {
                        const ABR_ASSET_TYPE currentAssetType = m_fileParser->getAssetType();
                        if (currentAssetType != m_assetType && m_assetType == ABR_ASSET_TYPE_VOD) {
                            LOG_WARNING("Non-VOD playlist seen after VIDEO switched to VOD");
                        }
                    }

                    if (!m_streamState[streamType].isCancellingToChangeTarget()) {
                        if (!alreadyGotTargetPosition) {
                            if (m_positionCalc->hasTargetPositionFromPlaylistStart()) {
                                // after updating estimated segment duration, check subchannel selection
                                (void)refreshSubchannels();
                                LOG_MILESTONE("Found target seek position from playlist");
                                startFragmentDownloadsForActiveStreams(completionTime);
                            } else {
                                LOG_MESSAGE("Waiting for other playlists to discover target seek position");
                            }
                        } else {
                            unsigned long startChunk;
                            unsigned long endChunk;
                            m_fileParser->getSegmentRange(startChunk, endChunk, label);
                            gotPlaylist(m_streamState[streamType], completionTime, label, startChunk, endChunk);
                        }
                    } else {
                        LOG_MESSAGE("Got playlist but stream is cancelling");
                    }
                } else {
                    // parsing of this playlist failed, clear stored redirection information in case we got redirected to a bad server
                    // Consumer routers often redirect to self-help pages
                    porting::shared_ptr<EResetRedirection> resetRedirection(new EResetRedirection(mediaPlaylistUrl));
                    m_eventQueue.queueEvent(resetRedirection);

                    documentParsingFailed(completionTime, streamType);
                }
            } else {
                // not sure how we could end up in this state, unlikely to continue working
                // playlist lineup has changed while we were downloading this playlist
                LOG_ASSERT_ALWAYS("Unable to find playlist url for label '" + label + "'");
            }

            // Send the custom private headers
            if (customPrivateHeaders) {
                for (porting::vector<porting::pair<porting::string, porting::string> >::const_iterator customHeaderIt = customPrivateHeaders->begin(); customHeaderIt != customPrivateHeaders->end(); ++customHeaderIt) {
                    porting::shared_ptr<Chunk> privateHeaderUpdate = makePrivateHeaderChunk(streamType, customHeaderIt->first, customHeaderIt->second);
                    m_deliveryQueue.publish(privateHeaderUpdate);
                }
            }
        }
    }

    void HlsProtocol::documentParsingFailed(const AbsoluteTimeValue completionTime,
                                            const ABR_STREAM_TYPE streamType)
    {
        porting::string playlistLabel = m_currentPlaylists[streamType];
        LOG_WARNING("Parsing of playlist " + playlistLabel + " failed. We will try to reload once.");

        AbsoluteTimeValue nextReloadTime;
        DurationMs timeSinceLastReload;
        (void) isPlaylistReloadNeeded(completionTime, streamType, false, false, nextReloadTime, timeSinceLastReload);
        bool reloadWillStart = false;
        reloadPlaylistIfNeeded(completionTime, playlistLabel, streamType, true, false, nextReloadTime, timeSinceLastReload, true, &reloadWillStart);
        if (!reloadWillStart) {
            // Reload hasn't happened, probably because we already tried to reload this playlist, and it is still corrupted.
            // Let's ask the host if we should continue trying to reload this playlist. If not, give up and go to idle state.

            if (!m_state.isCancelling() && !m_streamState[streamType].isCancellingToChangeTarget()) {
                // record time of reload failure, so a minimum gap between reload attempts can be maintained
                m_streamState[streamType].getPlaylistReloadState().reloadFailed(completionTime);
                m_streamState[streamType].setActivePlaylistTransfer(false);
                bool retryPlaylist = false;

                if (!isDynamicallyUpdating() || m_sessionConfig._sessionType == ABR_SESSION_TYPE_NRTRECORDING) {
                    // ask host if we should retry
                    const ABR_STATUS errorStatus = m_fileParser->getParsingErrorStatus();
                    m_callbacks.handleStatusNotification(errorStatus);

                    RETRIEVAL_ERROR_ACTION retryDecision = m_callbacks.handleIndexingRetrievalError(errorStatus);
                    if (retryDecision == ABR_RETRIEVAL_ERROR_CALLBACK_UNSET) {
                        // try the extended one
                        unsigned long first = 0, last = 0;
                        m_fileParser->getSegmentRange(first, last, playlistLabel, true); // request previous playlist
                        porting::auto_ptr<ABR_DOWNLOADED_INDEXING_STATUS> downloadStatus(new ABR_DOWNLOADED_INDEXING_STATUS);
                        populateDownloadStatus(downloadStatus, 200, streamType, ABR_ASYNC_RESULT_COMPLETE,
                                               UtcTimeInstant(), UtcTimeInstant(), UtcTimeInstant(),
                                               static_cast<unsigned int>(first), static_cast<unsigned int>(last), m_fileParser->getMediaSequenceOfLastPlaylist());
                        retryDecision = m_callbacks.handleIndexingRetrievalErrorEx(errorStatus, downloadStatus.get());
                    }
                    switch(retryDecision) {
                    case ABR_RETRY:
                        LOG_MILESTONE("Failed to parse VOD playlist and application requested to reload playlist.");
                        retryPlaylist = true;
                        m_streamState[streamType].getCurrentDownload().setDocRetries(m_streamState[streamType].getCurrentDownload().getDocRetries() + 1);
                        break;
                    case ABR_DONT_RETRY:
                    default:
                        LOG_MILESTONE("Failed to parse VOD playlist and application didn't request reload. Waiting for channel change or seek.");
                        retryPlaylist = false;
                        // go to seekableidle state
                        m_slot.deliverEnd(m_deliveryQueue);
                        m_callbacks.goToIdleState(true, false);
                        m_state.cancelStarting();
                        break;
                    }
                } else { // live / growing VOD
                    retryPlaylist = true;
                }

                if (retryPlaylist) {
                    bool changedVariant = false;
                    if (streamType == ABR_STREAM_VIDEO) {
                        const unsigned long playlistRetryLimit = 2;
                        if(m_streamState[streamType].getPlaylistReloadState().getFailCount() >= playlistRetryLimit) {
                            // not getting anywhere with the playlist for this bitrate - try another
                            changedVariant = dropDownOneBitrate();
                        } else {
                            changedVariant = makeBitrateDecision();
                        }
                        if (changedVariant) {
                            LOG_MESSAGE("Changing variant from " + playlistLabel + " to " + m_subChannel.getLabelledBitrate() + " while playlist download failed");
                            // selected variant has been changed, use the subchannel label
                            playlistLabel = m_subChannel.getLabelledBitrate();
                            m_currentPlaylists[streamType] = playlistLabel;
                            m_streamState[streamType].setNextFragmentLabel(playlistLabel);
                        }
                    }

                    PerTypeState& state = m_streamState[streamType];
                    nextReloadTime = completionTime;
                    timeSinceLastReload = state.getPlaylistReloadState().getTimeSinceLastLoadStarted(completionTime);
                    bool reloadImmediately = true;
                    if(!changedVariant) {
                        reloadImmediately = isPlaylistReloadNeeded(completionTime, streamType, true, true, nextReloadTime, timeSinceLastReload);
                    }
                    reloadPlaylistIfNeeded(completionTime, playlistLabel, streamType, reloadImmediately, changedVariant, nextReloadTime, timeSinceLastReload);
                }
            } else {
                LOG_LOW("We are in a cancelling state, so not reloading.");
                // record time of reload failure, so a minimum gap between reload attempts can be maintained
                m_streamState[streamType].getPlaylistReloadState().reloadFailed(completionTime);
                m_streamState[streamType].setActivePlaylistTransfer(false);
            }
        }
    }

    bool HlsProtocol::positioningCanContinueAfterDocumentTransferError(const ABR_ASYNC_RESULT reason, const int statusCode, const ABR_STREAM_TYPE streamType) {
        bool positioningCanContinue = false;
        if (reason == ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE || statusCode == 502) {
            LOG_MESSAGE("Detected network unavailable during positioning playlist request");
            positioningCanContinue = true;
        }
        return positioningCanContinue;
    }

    void HlsProtocol::documentTransferFailed(const AbsoluteTimeValue completionTime,
                                             const ABR_ASYNC_RESULT reason,
                                             const int statusCode,
                                             const ABR_STREAM_TYPE streamType)
    {
        porting::string playlistLabel = m_currentPlaylists[streamType];
        m_streamState[streamType].setActivePlaylistTransfer(false);

        if (m_streamState[streamType].isCancellingToChangeTarget()) {
            LOG_LOW("Download of playlist cancelled to switch targets: " + playlistLabel);
            return;
        }
        if(!m_state.isCancelling()) {
            LOG_LOW("Download of playlist failed: " + playlistLabel);

            // record time of reload failure, so a minimum gap between reload attempts can be maintained
            m_streamState[streamType].getPlaylistReloadState().reloadFailed(completionTime);
            bool retryPlaylist = false;
            const ABR_STATUS sc = ConvertHttpStatusToAbrStatus<true, false>(reason, statusCode);

            // try the extended callback
            porting::auto_ptr<ABR_DOWNLOADED_INDEXING_STATUS> downloadStatus(new ABR_DOWNLOADED_INDEXING_STATUS);
            populateDownloadStatus(downloadStatus, statusCode, streamType, reason, UtcTimeInstant(), UtcTimeInstant(), UtcTimeInstant(), -1, -1, -1);
            RETRIEVAL_ERROR_ACTION action = m_callbacks.handleIndexingRetrievalErrorEx(sc, downloadStatus.get());
            if (action != ABR_RETRIEVAL_ERROR_CALLBACK_UNSET) {
                switch (action)
                {
                case ABR_RETRY:
                    LOG_MILESTONE("Failed playlist download and application requested retry.  Retrying download next.");
                    retryPlaylist = true;
                    m_streamState[streamType].getCurrentDownload().setDocRetries(m_streamState[streamType].getCurrentDownload().getDocRetries() + 1);
                    break;
                case ABR_DONT_RETRY:
                default:
                    LOG_MILESTONE("Failed playlist download and application didn't request retry.  Waiting for channel change or seek.");
                    retryPlaylist = false;
                    // go to seekableidle state
                    m_slot.deliverEnd(m_deliveryQueue);
                    m_callbacks.goToIdleState(true, false);
                    m_state.cancelStarting();
                    break;
                }
            }
            else if( !isDynamicallyUpdating() || (m_sessionConfig._sessionType == ABR_SESSION_TYPE_NRTRECORDING)) {
                // VOD or NTR recording(HIP)

                m_callbacks.handleStatusNotification(sc);
                // ask host if we should retry
                RETRIEVAL_ERROR_ACTION retryInstruction = m_callbacks.handleIndexingRetrievalError(sc);
                if (retryInstruction != ABR_RETRIEVAL_ERROR_CALLBACK_UNSET)
                    switch (retryInstruction)
                    {
                        case ABR_RETRY:
                            LOG_MILESTONE("Failed playlist download and application requested retry.  Retrying download next.");
                            retryPlaylist = true;
                            m_streamState[streamType].getCurrentDownload().setDocRetries(m_streamState[streamType].getCurrentDownload().getDocRetries() + 1);
                            break;
                        case ABR_DONT_RETRY:
                        default:
                            LOG_MILESTONE("Failed playlist download and application didn't request retry.  Waiting for channel change or seek.");
                            retryPlaylist = false;
                            // go to seekableidle state
                            m_slot.deliverEnd(m_deliveryQueue);
                            m_callbacks.goToIdleState(true, false);
                            m_state.cancelStarting();
                            break;
                    }
            } else {
                // live / growing VOD
                // retry request
                retryPlaylist = true;
            }

            if(retryPlaylist) {
                bool changedVariant = false;
                if(streamType == ABR_STREAM_VIDEO) {
                    if(makeBitrateDecision()) {
                        LOG_MESSAGE("RELOAD: Changing variant from " + playlistLabel + " to " + m_subChannel.getLabelledBitrate() + " while playlist download failed");
                        // selected variant has been changed, use the subchannel label
                        playlistLabel = m_subChannel.getLabelledBitrate();
                        m_currentPlaylists[streamType] = playlistLabel;
                        m_streamState[streamType].setNextFragmentLabel(playlistLabel);
                        changedVariant = true;
                    }
                }

                PerTypeState& state = m_streamState[streamType];
                AbsoluteTimeValue nextReloadTime = completionTime;
                DurationMs timeSinceLastReload = state.getPlaylistReloadState().getTimeSinceLastLoadStarted(completionTime);
                bool reloadImmediately = true;
                if(!changedVariant) {
                    reloadImmediately = isPlaylistReloadNeeded(completionTime, streamType, true, true, nextReloadTime, timeSinceLastReload);
                }
                reloadPlaylistIfNeeded(completionTime, playlistLabel, streamType, reloadImmediately, changedVariant, nextReloadTime, timeSinceLastReload);
            }
        } else {
            LOG_LOW("Download of playlist cancelled: " + playlistLabel);
            // record time of reload failure, so a minimum gap between reload attempts can be maintained
            m_streamState[streamType].getPlaylistReloadState().reloadFailed(completionTime);
        }
    }

    void HlsProtocol::generateURI(PerTypeState::HlsSegmentDetails& segment,
                                  const ABR_STREAM_TYPE streamType,
                                  m3u8::CurrentPosition& fragmentPosition,
                                  ByteRangeUri& nextFragmentUri,
                                  ByteRangeUri& mediaInitSectionUri) {
        porting::string manifestUri;
        porting::shared_ptr<crypt::DecryptionKey> decryptionKey;
        int streamId = 0;

        DurationMs segmentDuration;
        UtcTimeInstant segmentUtcAsEpochMs;
        m_fileParser->generateURI(segment.getLabel(), static_cast<unsigned long>(segment.getSegmentId()),
                                  decryptionKey, manifestUri, segmentDuration, segmentUtcAsEpochMs,
                                  streamId, fragmentPosition, nextFragmentUri, mediaInitSectionUri);
        segment.setDuration(segmentDuration);
        segment.setUtcAsEpochMs(segmentUtcAsEpochMs);

        if(streamType == ABR_STREAM_VIDEO) {
            // Video stream is not reported through RefreshStreams callback, so host expects video stream to have Id 0
            // this matches the behaviour of BufferReceiver, where the main video segments had stream id 0
            streamId = 0;
        }

        if (segment.getDuration() <= 0) {
            // can't have a zero duration segment, 0 is used to signal no segment details available
            segment.setDuration(1);
        }

        if(!nextFragmentUri.getAbsoluteUri().empty()) {
            // Populate PreprocessInfo
            if(decryptionKey.get() != NULL) {
                PreprocessInfo& preprocessInfo = segment.getPreprocessInfo();
                preprocessInfo.setEncryptionMethod(decryptionKey->m_encryptionMethod);
                preprocessInfo.setIV(m_ivOverride.empty()? decryptionKey->m_initializationVector :m_ivOverride);
                preprocessInfo.setPolarity(isUriKeyOdd(decryptionKey->m_keyUri));
                preprocessInfo.setKeyTags(decryptionKey->m_keyTagStrings);
                // we just set the sectionInfoFlag for the first piece.
                // The flags for the next pieces will be set by the fragmentTransferHandler
                preprocessInfo.applySectionInfoFlag(ABR_FIRST_ENCRYPTED_SECTION);
                preprocessInfo.setStreamID(streamId);
                preprocessInfo.setKeyUri(decryptionKey->m_keyUri);
            }
        }
        Uri url(manifestUri);
        // Set the pending presentation timeline of this media playlist with the new fragment that is going to be requested
        m_M3u8Timeline.setPendingPosition(url, fragmentPosition, segment.getDuration(), m3u8::DIRECTION_NEXT);
    }

    void HlsProtocol::beginDocumentTransfer(const AbsoluteTimeValue currentTime, const porting::string& label, const ABR_STREAM_TYPE streamType) {
        if(!m_state.isCancelling()) {
            porting::uint16_t streamId = 0;
            UriPair source = m_fileParser->getPlaylistUrlAndStreamId(label, streamId);
            LOG_MESSAGE("Requesting playlist for " + label);

            if(streamType == ABR_STREAM_VIDEO) {
                streamId = 0;
            }
            porting::shared_ptr<Chunk> uriUpdate = makeActiveUriChunk(streamType, source.absoluteUri, streamId);
            m_deliveryQueue.publish(uriUpdate);

            PerTypeState& state = m_streamState[streamType];
            state.setActivePlaylistTransfer(true);
            IDocumentRequesterProgressNotificator* notifier = getDocumentProgressNotifier(streamType);
            if(notifier != NULL) {
                m_documentRequester.beginDocumentTransfer(StreamTypeToMemoryPoolType(streamType), source, m_baseUrl, notifier);
            } else {
                LOG_ERROR("Unknown stream type - not starting document transfer");
            }
        } else {
            LOG_LOW("Not starting document transfer because we are cancelling");
        }
    }

    void HlsProtocol::reloadPlaylistIfNeeded(const AbsoluteTimeValue currentTime,
                                             const porting::string& label,
                                             const ABR_STREAM_TYPE streamType,
                                             const bool reloadRequested,
                                             const bool changingVariant,
                                             AbsoluteTimeValue nextReloadTime,
                                             DurationMs timeSinceLastReload,
                                             bool reloadAfterCorruptedPlaylist,
                                             bool *hasReloadStarted) {
        bool reloadWillStart = false;
        if(!m_state.isCancelling()) {
            porting::uint16_t streamId = 0;
            UriPair source = m_fileParser->getPlaylistUrlAndStreamId(label, streamId);
            if (reloadAfterCorruptedPlaylist && source.absoluteUri.toString() == m_streamState[streamType].getLastDownloadedPlaylistUri()) {
                LOG_MESSAGE("We already tried reloading this playlist.");
            } else {
                bool reloadWillStartImmediately = reloadRequested;
                // cancel previous reload task if still active
                m_streamState[streamType].cancelPendingReloadTask();

                if(streamType == ABR_STREAM_VIDEO) {
                    streamId = 0;
                }
                porting::shared_ptr<Chunk> uriUpdate = makeActiveUriChunk(streamType, source.absoluteUri, streamId);
                m_deliveryQueue.publish(uriUpdate);

                const DurationMs MinimumReloadGap = m_streamState[streamType].lastPlaylistGoesBackwards() ? m_streamState[ABR_STREAM_VIDEO].getTargetDuration()/2 : 500;
                if(reloadAfterCorruptedPlaylist || (reloadRequested && !changingVariant && timeSinceLastReload < MinimumReloadGap) ) {
                    LOG_WARNING("Forcing minimum reload gap of " + porting::lexical_cast<porting::string>(MinimumReloadGap) + "ms for playlist " + label);
                    reloadWillStartImmediately = false;
                    nextReloadTime = currentTime + MinimumReloadGap - timeSinceLastReload;
                }
                if(static_cast<DurationMs>(nextReloadTime - currentTime) <= 0) {
                    // don't delay, reload now
                    reloadWillStartImmediately = true;
                }
                reloadWillStart = true;
                forceReloadPlaylist(currentTime, label, streamType, nextReloadTime, reloadWillStartImmediately, &source);
            }
        } else {
            LOG_LOW("Not reloading playlist because we are cancelling");
            // this transfer event should be ignored by the cancelling state anyway, but we want to move on to the next state, which might not ignore it
        }

        if (!reloadWillStart) {
            LOG_MESSAGE("Reload for " + label + " will not start.");
        }

        if (hasReloadStarted) {
            *hasReloadStarted = reloadWillStart;
        }
    }

    void HlsProtocol::forceReloadPlaylist(const AbsoluteTimeValue currentTime,
                                          const porting::string& label,
                                          const ABR_STREAM_TYPE streamType,
                                          AbsoluteTimeValue nextReloadTime,
                                          bool reloadWillStartImmediately,
                                          UriPair *source) {
        IDocumentRequesterProgressNotificator* notifier = getDocumentProgressNotifier(streamType);
        if (notifier && source) {
            m_streamState[streamType].setFragmentDownloadDelay(0);
            if(reloadWillStartImmediately) {
                // reload now
                LOG_MESSAGE("Requesting playlist reload for " + label);
                // This will trigger almost straight away, so mark it as in flight so that it wont be cancelled or missed if a pause comes through straight away
                m_streamState[streamType].setActivePlaylistTransfer(true);
                m_documentRequester.reloadPlaylist(StreamTypeToMemoryPoolType(streamType), *source, m_baseUrl, notifier);
            } else {
                // get reload time
                LOG_MESSAGE("Requesting delayed playlist reload in " + porting::lexical_cast<porting::string>(nextReloadTime - currentTime) + "ms for " + label);
                // reload in future
                // store pending task
                m_streamState[streamType].setPendingReloadTask(m_documentRequester.delayReloadPlaylist(StreamTypeToMemoryPoolType(streamType), nextReloadTime, *source, m_baseUrl, notifier));
                // when cancelled, cancel reload task
            }
            m_streamState[streamType].setLastDownloadedPlaylistUri(source->absoluteUri);
        } else {
            LOG_ERROR("Unknown stream type or missing source uri - not reloading playlist.");
        }
    }

    void HlsProtocol::beginFragmentTransfer(const ByteRangeUri& fragmentUrl,
                                            const Uri& parentPlaylist,
                                            const ABR_STREAM_TYPE streamType,
                                            const PreprocessInfo& preprocessInfo,
                                            const unsigned long fragmentNumber,
                                            const DurationMs fragmentDuration,
                                            const UtcTimeInstant& utcAsEpochMs,
                                            const DurationMs delayBeforeTransfer,
                                            porting::shared_ptr<porting::vector<char> > initSegment) {
        {
            porting::string labelledBitrate = m_currentPlaylists[streamType];
            BitsPerSecond bitrate = 0;
            int horizontalRes = 0;
            int verticalRes = 0;
            bool isIFrame = false;
            SEGMENT_PAYLOAD_TYPE segmentType;

            /* For now we check the extension of the segment to decide if it's fMP4. This might not be
             * enough as the content might not use any extension. Only way to reliably know the format
             * would be to decide after we've downloaded the first few bytes.
             */
            if ("mp4" == fragmentUrl.getAbsoluteUri().getExtension() || "m4s" == fragmentUrl.getAbsoluteUri().getExtension()) {
                if (ABR_STREAM_VIDEO == streamType) {
                    isIFrame = isTrickModeActive();
                    bitrate = m_subChannel.getLabelledBitrateAsbps();
                    horizontalRes = m_subChannel.getHorizontalResolution();
                    verticalRes = m_subChannel.getVerticalResolution();
                    m_bandwidthPolicy.setSegmentDurationMs(fragmentDuration, true);
                }
                segmentType = ISO_BMFF_BOX_PAYLOAD;
            }
            else {
                switch (streamType)
                {
                case ABR_STREAM_AUDIO:
                    segmentType = AUDIO_PAYLOAD;
                    break;
                case ABR_STREAM_SUBTITLE:
                    segmentType = SUBTITLE_TEXT;
                    break;
                case ABR_STREAM_VIDEO:
                    isIFrame = isTrickModeActive();
                    bitrate = m_subChannel.getLabelledBitrateAsbps();
                    horizontalRes = m_subChannel.getHorizontalResolution();
                    verticalRes = m_subChannel.getVerticalResolution();
                    m_bandwidthPolicy.setSegmentDurationMs(fragmentDuration, true);
                    segmentType = TS_PAYLOAD;
                    break;
                default:
                    segmentType = TS_PAYLOAD;
                    break;
                }
            }

            // reset persist data if we are in resync state, so the psiChangedFlag can be set again
            if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_activeDeliveryMode && -1 == m_firstVideoSegmentDeliveredAfterResync) {
                m_segmentParserPersistData.reset();
            }

            porting::shared_ptr<SegmentParserBase> segmentParser =
                SegmentParserBase::factory(
                    segmentType,
                    initSegment,
                    m_segmentParserPersistData,
                    0,
                    m_segmenterProvider.getSplitter(),
                    (m_sessionConfig._metadataParsingControl & ABR_METADATA_PARSE_ID3_HEADER_STRIPPED) == ABR_METADATA_PARSE_ID3_HEADER_STRIPPED,
                    m_currentTrickModeState);

            porting::shared_ptr<crypt::DecryptionKey> decryptKey;
            const abr_uint16_t PesID = static_cast<abr_uint16_t>(preprocessInfo.getStreamID());

            // force disable timeout to step up a bitrate, getSegmentAvailability() > 1
            getSegmentCount()->setMaxAvailable(LIVE_MAX_CHUNK_USAGE);

            int skippedFrames = getIframeSkipPositionWhileTrickPlay();
            if (skippedFrames <= 0) {
                skippedFrames = 1;
            }

            m_streamState[streamType].resetDownloadableSegment(
                new DownloadableSegment(getSegmentCount(),
                fragmentUrl,
                parentPlaylist,
                fragmentNumber,
                labelledBitrate,
                bitrate,
                segmentParser,
                decryptKey,
                streamType,
                m_fileParser->isMediaSourceFirstAfterDiscontinuity(labelledBitrate, fragmentNumber),
                PesID,
                isIFrame,
                skippedFrames)
            );

            // Check to indicate whether a VOD asset is at the end of the stream, if yes pass on the metadata to the segment.
            // Indication that the segment is the last one is useful in addong End Of Chunk indication in certain scenarios.
            if((fragmentNumber == m_streamState[streamType].getPlaylistReloadState().getRangeEnd()) && (m_streamState[streamType].getAssetType() == ABR_ASSET_TYPE_VOD)) {
                m_streamState[streamType].getDownloadableSegment()->setIsLast();
            }
            if (!m_callbacks.delivererIsUnpaced()) {
                // paced deliverer wants real duration
                // can account for skipped frames using PCR changes?
                skippedFrames = 1;
            } else {
                // with unpaced deliverer we multiply the fragment duration by the number of skipped frames
                // this allows the pacing of the I-frames to reflect the frames we skipped entirely
            }

            m_streamState[streamType].getDownloadableSegment()->setSegmentDurationMs(fragmentDuration, DownloadableSegment::PrescribedDuration);
            m_streamState[streamType].getDownloadableSegment()->populateChunkInfo(utcAsEpochMs, fragmentDuration, bitrate, horizontalRes, verticalRes);
            if (m_assetType != ABR_ASSET_TYPE_LIVE) {
                // expose the absolute position of this segment within the playlist to external users - VOD only, live has no absolute position!
                // note that this is slightly different to the DASH meaning of Segment Start Time!
                // used here to help synchronise webvtt subtitle segment playout with video in the presence of discontinuities and overlapping PTS ranges
                m_streamState[streamType].getDownloadableSegment()->setSegmentStartTime(m_streamState[streamType].getCurrentDownload().getTimeFromStartOfPlaylist());
            }
            if (!m_dateRanges->empty()) {
                m_fileParser->parseDateRanges(m_dateRanges, utcAsEpochMs, fragmentDuration, m_streamState[streamType].getDownloadableSegment());
            }
        }

        if(!m_state.isCancelling()) {
            m_streamState[streamType].setActiveFragmentTransfer(true);

            // set downloadedChunkBitrate
            if(streamType == ABR_STREAM_VIDEO) {
                porting::shared_ptr<Chunk> chunk = makeLabelledBitrateUpdateChunk(m_streamState[streamType].getDownloadableSegment()->getLabelledBitrateAsBitsPerSecond());
                m_deliveryQueue.publish(chunk);
            }

            IFragmentRequesterProgressNotificator *notifier = getFragmentProgressNotifier(streamType);
            if(notifier != NULL) {
                if(delayBeforeTransfer == 0) {
                    m_fragmentRequester.beginFragmentTransfer(StreamTypeToMemoryPoolType(streamType), fragmentUrl, parentPlaylist, notifier, preprocessInfo);
                    if (ABR_STREAM_VIDEO == streamType && m_streamState[streamType].getDownloadableSegment()) {
                        m_bitrateOfLastVideoSegmentTriedToDownload = m_streamState[streamType].getDownloadableSegment()->getLabelledBitrateAsBitsPerSecond();
                    }
                } else {
                    m_streamState[streamType].setPendingReloadTask(m_fragmentRequester.deferredFragmentTransfer(StreamTypeToMemoryPoolType(streamType), fragmentUrl, parentPlaylist, notifier, preprocessInfo, delayBeforeTransfer));
                }
            } else {
                LOG_ERROR("Invalid stream type - failed to kickoff fragment transfer");
            }
        } else {
            LOG_LOW("Not starting fragment transfer because we are cancelling");
            // this transfer event should be ignored by the cancelling state anyway, but we want to move on to the next state, which might not ignore it
        }
    }

    void HlsProtocol::finishedPositioning() {
        m_targetSeekPosition = -1;

        // stop triggering new downloads
        // downloads that complete before streaming start signal get added to delivery slot

        // record attained seek position
        DurationMs timeFromStart = -1;
        if(!m_fileParser->getTimeUntilSegment(m_currentPlaylists[ABR_STREAM_VIDEO],
            m_streamState[ABR_STREAM_VIDEO].getDownloadableSegment()->getSegmentId(),
            timeFromStart)) {
                timeFromStart = -1;
        }

        m_positionCalc->attainedSeek(timeFromStart, m_seekToDate);
        resetTimeSinceFlushOfCachedPosition();

        // raise positioning complete event
        // queue a task in ContentReceiver to start streaming
        porting::shared_ptr<EPositionComplete> event(new EPositionComplete());
        event->successful = true;
        m_eventQueue.queueEvent(event);

        // ...
        // on streaming start:
        // if slot already full, then deliver it
        // next download complete will check if slot is full, now in streaming mode
    }

    bool HlsProtocol::gotSegmentPts(PerTypeState& state, ABR_PTS_90_KHZ actualPts) {
        bool continueTransfer = true;
        if(ABR_PTS_90_KHZ_UNDEFINED == state.getCurrentDownload().getActualSegmentPts() && actualPts != ABR_PTS_90_KHZ_UNDEFINED) {
            if(state.getCurrentDownload().getTargetSegmentPts() != ABR_PTS_90_KHZ_UNDEFINED) {
                // compare expected and actual pts
                // see if better match
                // stop this download and try better match
                // only while streaming, not positioning

                iso13818_1::PCR refPtsVal(actualPts, 0);
                iso13818_1::PCR expectPtsVal(state.getCurrentDownload().getTargetSegmentPts(), 0);
                DurationMs diff = static_cast<DurationMs>((refPtsVal - expectPtsVal).toMilliseconds());
                LOG_LOW("Difference between expected (" + expectPtsVal.toHexString() + ") and achieved (" + refPtsVal.toHexString() + ") PTS is " + porting::lexical_cast<porting::string>(diff) + "ms");
                // accept values within 25% of chunk duration from expected value?
                DurationMs segmentDuration;
                state.getDownloadableSegment()->getSegmentDurationMs(segmentDuration);
                if(llabs(diff) > segmentDuration / 4) {
                    LOG_WARNING("Fuzzy PTS match failed, looking for better match");
                    // using new pts knowledge and previous playlist download, can we do better?
                    // if so, stop current download

                    // I have a segment uri and PTS value, and a target PTS value
                    // want to find new segment uri where duration difference is roughly same as pts diff

                    // if want later chunk and at end, wait for reload?

                    unsigned long segment = state.getDownloadableSegment()->getSegmentId();
                    DurationMs currentPos;
                    (void) m_fileParser->getTimeUntilSegment(state.getCurrentDownload().getLabel(), segment, currentPos);
                    DurationMs targetPos = currentPos - diff;
                    unsigned long newSegment = segment;
                    m_fileParser->getSegmentByTime(state.getCurrentDownload().getLabel(), targetPos, newSegment);
                    if (newSegment != (unsigned long)CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT) {
                        // if discontinuity between these two points then no better match?
                        if(newSegment != segment) {

                            bool foundDiscontinuity = false;
                            if(newSegment > segment) {
                                for(unsigned long i = segment + 1; i <= newSegment; ++i) {
                                    if(m_fileParser->isMediaSourceFirstAfterDiscontinuity(state.getNextFragmentLabel(), i)) {
                                        foundDiscontinuity = true;
                                        break;
                                    }
                                }
                            } else {
                                for(unsigned long i = newSegment + 1; i <= segment; ++i) {
                                    if(m_fileParser->isMediaSourceFirstAfterDiscontinuity(state.getNextFragmentLabel(), i)) {
                                        foundDiscontinuity = true;
                                        break;
                                    }
                                }
                            }
                            if(foundDiscontinuity) {
                                LOG_MESSAGE("PTS indicates better match, but disconitinuity signalled between " + porting::lexical_cast<porting::string>(segment) + " and " + porting::lexical_cast<porting::string>(newSegment));
                            } else {
                                // allow going forward, but not backward
                                if (newSegment <= segment) {
                                    LOG_MESSAGE("Segment " + porting::lexical_cast<porting::string>(newSegment)+ " is a better match than " + porting::lexical_cast<porting::string>(segment) + ", but we should not go backwards. Ignoring.");
                                } else {
                                    LOG_MESSAGE("Segment " + porting::lexical_cast<porting::string>(newSegment)+ " is a better match than " + porting::lexical_cast<porting::string>(segment));
                                    continueTransfer = false;
                                    state.getNextDownload().setSegmentId(newSegment);
                                    state.setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_SEQUENCE_ID);
                                }
                            }
                        } else {
                            LOG_MESSAGE("No better segment than " + porting::lexical_cast<porting::string>(segment));
                        }
                        // once the download stops, we will retry with the new location
                    } else {
                        if(diff < 0) {
                            if(llabs(state.getCurrentDownload().getDuration() + diff) < 100) {
                                LOG_MESSAGE("Want next segment, need reload - based on PTS for " + porting::lexical_cast<porting::string>(segment));
                                continueTransfer = false;
                                state.getNextDownload().setSegmentId(state.getCurrentDownload().getSegmentId() + 1);
                                state.setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_SEQUENCE_ID);
                            } else {
                                LOG_MESSAGE("Want next segment, but unavailable - based on PTS for " + porting::lexical_cast<porting::string>(segment));
                            }
                        } else {
                            LOG_MESSAGE("Want previous segment, but unavailable - based on PTS for " + porting::lexical_cast<porting::string>(segment));
                        }
                    }
                }
            }
            state.getCurrentDownload().setActualSegmentPts(actualPts);
        }
        return continueTransfer;
    }

    bool HlsProtocol::handleNextPiece(const AbsoluteTimeValue arrivedTime,
                                      const PreprocessInfo& preProcessingInfo,
                                      const Pts90KHzValue referencePts,
                                      const ABR_STREAM_TYPE streamType,
                                      const int preprocessResult)
    {
        porting::shared_ptr<DownloadableSegment> downloadableSegment = m_streamState[streamType].getDownloadableSegment();
        if(!downloadableSegment->isPreprocessInfoReady()) {
            PreprocessInfo info = preProcessingInfo;
            if(referencePts.pts != ABR_PTS_90_KHZ_UNDEFINED) {
                LOG_LOW("Setting PTS = " + porting::lexical_cast<porting::string>(referencePts.pts) + " for " + downloadableSegment->getLoggingId());
                info.setReferencePts(referencePts.pts);
            }
            info.setStreamID(downloadableSegment->getPesID());
            downloadableSegment->setPreprocessInfo(info);
            downloadableSegment->setPreprocessResult(preprocessResult);
        }

        // Check synchronisation
        bool continueTransfer = true;
        bool afterDiscontinuity = m_fileParser->isMediaSourceFirstAfterDiscontinuity(m_streamState[streamType].getCurrentDownload().getLabel(),
            saturating_cast<unsigned long>(m_streamState[streamType].getCurrentDownload().getSegmentId()));

        // record segment PTS if it's not known
        m_slot.addPts(streamType, referencePts, m_state.isPositioning(), afterDiscontinuity);

        if(m_state.isPositioning()) {

            if(ABR_PTS_90_KHZ_UNDEFINED == m_streamState[streamType].getCurrentDownload().getActualSegmentPts()) {
                m_streamState[streamType].getCurrentDownload().setActualSegmentPts(referencePts.pts);
            }
            if(m_slot.finishedPositioning()) {
                finishedPositioning();
            } else {
                if(m_state.isCancelling()) {
                    continueTransfer = false;
                } else {
                    continueTransfer = m_slot.continueTransfer(streamType);
                }
            }
        } else {
            if(m_state.isCancelling()) {
                continueTransfer = false;
            } else {
                continueTransfer = gotSegmentPts(m_streamState[streamType], referencePts.pts);
            }
        }
        if (!continueTransfer) {
            // reset, we want a new start point
            m_streamState[streamType].unsetDurationFromStartAtStart();
        }
        return continueTransfer;
    }

    bool HlsProtocol::canGetNext(ABR_STREAM_TYPE streamType) {
        bool hasNext = false;
        PerTypeState& state = m_streamState[streamType];
        if(state.getPlaylistReloadState().getRangeEnd() > state.getCurrentDownload().getSegmentId()) {
            hasNext = true;
        }
        if(isDynamicallyUpdating()) {
            hasNext = true;
        }
        return hasNext;
    }
    bool HlsProtocol::canGetPrevious(ABR_STREAM_TYPE streamType) {
        bool hasPrevious = false;
        PerTypeState& state = m_streamState[streamType];
        if(state.getPlaylistReloadState().getRangeStart() < state.getCurrentDownload().getSegmentId()) {
            hasPrevious = true;
        }
        return hasPrevious;
    }

    bool HlsProtocol::startNextFragmentDownload(ABR_STREAM_TYPE streamType, AbsoluteTimeValue currentTime, DurationMs targetPosition, bool retryRequested) {

        porting::string playlistLabel = m_currentPlaylists[streamType];
        if( streamType == ABR_STREAM_VIDEO ) {
            m_bandwidthPolicy.resetEarlyTimeout();
        }

        // glue to link M3u8Timeline position to PerTypeState position while positioning
        // After positioning has finished the M3u8Timeline is not used
        if(m_state.isPositioning()) {
            Uri playlistUri = m_fileParser->getPlaylistUrl(playlistLabel).absoluteUri;
            m3u8::CurrentPosition currentPosition = m_M3u8Timeline.getCurrentPosition(playlistUri);
            if(targetPosition != m3u8::INVALID_POSITION) {
                currentPosition.playlistPosition = targetPosition;
            }
            unsigned long segmentNum = static_cast<unsigned long>(m_streamState[streamType].getCurrentDownload().getSegmentId());
            if(currentPosition.playlistPosition != m3u8::INVALID_POSITION) {
                m_fileParser->getSegmentByTime(playlistLabel, currentPosition.playlistPosition, segmentNum);
                if (segmentNum == (unsigned long)CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT) {
                    LOG_WARNING("Failed to get segment from position?");
                }
            }

            if(segmentNum != CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT) {
                switch(m_M3u8Timeline.getNextFragmentDirection(playlistUri))
                {
                case m3u8::DIRECTION_PREVIOUS:
                    m_streamState[streamType].setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_SEQUENCE_ID);
                    m_streamState[streamType].getNextDownload().setSegmentId((segmentNum > 0) ? segmentNum - 1 : 0);
                    break;
                case m3u8::DIRECTION_NONE:
                    m_streamState[streamType].setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_SEQUENCE_ID);
                    m_streamState[streamType].getNextDownload().setSegmentId(segmentNum);
                    break;
                case m3u8::DIRECTION_NEXT:
                default:
                    m_streamState[streamType].setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_SEQUENCE_ID);
                    m_streamState[streamType].getNextDownload().setSegmentId(segmentNum + 1);
                };
            } else {
                LOG_LOW("Next segment is invalid");
                m_streamState[streamType].getNextDownload().setSegmentId(CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT);
            }

            LOG_MESSAGE("Positioning: targeting segment " + porting::lexical_cast<porting::string>(m_streamState[streamType].getNextDownload().getSegmentId())
                + " because of requested position " + porting::lexical_cast<porting::string>(currentPosition.playlistPosition) + "ms");
        } else {
            if(targetPosition != m3u8::INVALID_POSITION) {
                m_streamState[streamType].setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_TIME);
                m_streamState[streamType].setTargetTimeFromPlaylistStart(targetPosition);
            }
        }

        return setupNextDownload(m_streamState[streamType], currentTime, playlistLabel, retryRequested);
    }

    bool HlsProtocol::hasNextFragmentToDownload(ABR_STREAM_TYPE streamType) {
        NextAction nextAction = NEXT_ACTION_SEGMENT_DOWNLOAD;
        if (m_streamState[streamType].getFlowState() != PerTypeState::INACTIVE_STREAM &&
            m_streamState[streamType].getFlowState() != PerTypeState::END_OF_PLAYLIST) {
            ABR_POSITION_TYPE retuneMode = ABR_POSITION_START_POINT;
            (void)findNextSegmentToDownload(m_streamState[streamType], nextAction, retuneMode);

            if (NEXT_ACTION_REACHED_END == nextAction) {
                handleStreamReachingEnd(m_streamState[streamType]);
            }
        } else {
            // not active or already at end, nothing to do
            nextAction = NEXT_ACTION_REACHED_END;
        }

        return !(NEXT_ACTION_REACHED_END == nextAction);
    }

    void HlsProtocol::handleStreamReachingEnd(PerTypeState& state) {
        state.setFlowState(PerTypeState::END_OF_PLAYLIST);
        state.setFragmentDownloadDelay(0);
        LOG_MESSAGE("At end " + state.getNextFragmentLabel());
        m_slot.disableSlot(state.getStreamType());
        m_slot.reachedEnd(state.getStreamType());
    }

    bool HlsProtocol::isEndSlot() {
        bool atEnd = false;
        if (m_slot.isAtEnd() && (!isDynamicallyUpdating() || isTrickModeActive())) {
            atEnd = true;
        }
        return atEnd;
    }

    void HlsProtocol::postEndOfStreamIfAtEnd() {
        if (isEndSlot()) {
            if (m_iframeHolder.empty()) {
                porting::shared_ptr<EEndOfStream> event(new EEndOfStream());
                m_eventQueue.queueEvent(event);
                m_slot.deliverEnd(m_deliveryQueue);
            } else {
                LOG_MESSAGE("Not issuing end of stream as there are still iframes to be delivered");
            }
        }
    }

    void HlsProtocol::checkDeliveryMode(bool force) {
        // m_pendingDeliveryMode is not thread-safe, make a copy in case it changes
        const ABR_DELIVERY_MODE newDeliveryMode = m_pendingDeliveryMode;
        if(newDeliveryMode != m_activeDeliveryMode) {
            bool acceptNewMode = true;
            if(!force && newDeliveryMode == ABR_DELIVERY_MODE_PAUSED) {
                const DurationMs bufferLevel = m_bandwidthPolicy.getBufferDuration();
                const DurationMs targetDuration = m_slot.getTargetDurationMs();
                if(bufferLevel < targetDuration) {
                    LOG_MESSAGE("Delaying accepting paused delivery mode because buffer is relatively low: " +
                                porting::lexical_cast<porting::string>(bufferLevel) + " < " +
                                porting::lexical_cast<porting::string>(targetDuration));
                    acceptNewMode = false;
                }
            }

            if(acceptNewMode) {
                LOG_LOW("Applying new delivery mode: " + porting::lexical_cast<porting::string>(newDeliveryMode));
                m_activeDeliveryMode = newDeliveryMode;
                m_playlistReloadedWhileInResyncMode = false;
                m_firstVideoSegmentDeliveredAfterResync = -1;

                // reset notifications
                m_reviewBufferStarvationNotificationState.initialise();
                if (newDeliveryMode == ABR_DELIVERY_MODE_PAUSED) {
                    setRetuneType(RETUNE_TO_START_OF_REVIEW_BUFFER);
                }
            }
        }
    }

    void HlsProtocol::startSlot(const AbsoluteTimeValue currentTime) {
        if (!m_afterPlaylistReloadStartSlot) {
            m_timeAtStartOfSlot = currentTime;
        }
        m_lastSegmentRetryInstruction = ABR_DONT_RETRY;
        m_afterPlaylistReloadStartSlot = false;
        m_delayAfterDownload = 0;
        checkDeliveryMode();
        const DurationMs maxBufferDuration = static_cast<DurationMs>(m_sessionConfig._selection._transitionPoints._maxBufferMs);
        m_streamState[ABR_STREAM_VIDEO].resetFirstSlotDownload();
        m_streamState[ABR_STREAM_AUDIO].resetFirstSlotDownload();
        m_streamState[ABR_STREAM_SUBTITLE].resetFirstSlotDownload();

        if (m_state.isCancelling()) {
            LOG_LOW("Not starting slot as cancelling");
            return;
        }

        if ((m_activeDeliveryMode == ABR_DELIVERY_MODE_PAUSED &&
             m_bandwidthPolicy.getBufferDuration() + m_deliveryQueue.getEstimatedSegmentDuration() >= maxBufferDuration) ||

            (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_activeDeliveryMode &&
             m_bandwidthPolicy.getBufferDuration() >= maxBufferDuration)) {

            LOG_LOW("Just reloading playlists either because we're paused or the buffer level is too high for segment downloads!");
            AbsoluteTimeValue localNextReloadTime;
            DurationMs localTimeSinceLastReload;
            if (!m_currentPlaylists[ABR_STREAM_VIDEO].empty() && isPlaylistReloadNeeded(currentTime, ABR_STREAM_VIDEO, false, false, localNextReloadTime, localTimeSinceLastReload)) {
                reloadPlaylistIfNeeded(currentTime, m_currentPlaylists[ABR_STREAM_VIDEO], ABR_STREAM_VIDEO, false, false, localNextReloadTime, localTimeSinceLastReload);
            }
            if (!m_currentPlaylists[ABR_STREAM_AUDIO].empty() && isPlaylistReloadNeeded(currentTime, ABR_STREAM_AUDIO, false, false, localNextReloadTime, localTimeSinceLastReload)) {
                reloadPlaylistIfNeeded(currentTime, m_currentPlaylists[ABR_STREAM_AUDIO], ABR_STREAM_AUDIO, false, false, localNextReloadTime, localTimeSinceLastReload);
            }
            if (!m_currentPlaylists[ABR_STREAM_SUBTITLE].empty() && isPlaylistReloadNeeded(currentTime, ABR_STREAM_SUBTITLE, false, false, localNextReloadTime, localTimeSinceLastReload)) {
                reloadPlaylistIfNeeded(currentTime, m_currentPlaylists[ABR_STREAM_SUBTITLE], ABR_STREAM_SUBTITLE, false, false, localNextReloadTime, localTimeSinceLastReload);
            }
        } else if (m_bandwidthPolicy.getBufferDuration() >= maxBufferDuration) {
            // We're not paused, but our buffer level is still too high, back off for a bit
            const DurationMs delay = 1000;
            LOG_MESSAGE("Buffer level is too high, delaying next download slot for " + porting::lexical_cast<porting::string>(delay) + "ms");
            porting::shared_ptr<ENetworkOffPeriod> event(new ENetworkOffPeriod());
            m_pendingNetworkOffPeriod = m_eventQueue.queueDelayedEvent(delay, event);
        } else {

            LOG_LOW("Checking for video segment availability before slot starts");

            DurationMs duration = 0;
            if(hasNextFragmentToDownload(ABR_STREAM_VIDEO)) {
                // start video download and new slot (or stop if at end)
                if(startNextFragmentDownload(ABR_STREAM_VIDEO, currentTime)) {
                    duration = m_streamState[ABR_STREAM_VIDEO].getCurrentDownload().getDuration();
                } else {
                    LOG_LOW("Not starting slot until video playlist updates");
                    m_afterPlaylistReloadStartSlot = true;
                }
            } else {
                // increment duration so audio or subtitles can finish
                duration = 10000;
            }

            if(duration > 0) {
                LOG_LOW("Starting new slot");

                if(!isEndSlot()) {
                    m_slot.nextSlot(duration);

                    // then check if audio or subtitles need more downloads in this slot and try to start them
                    if(m_slot.canStartDownload(ABR_STREAM_AUDIO)) {
                        startNextFragmentDownload(ABR_STREAM_AUDIO, currentTime);
                    } else {
                        if(hasNextFragmentToDownload(ABR_STREAM_AUDIO)) {
                            LOG_LOW("Not downloading audio for this slot");
                        }
                    }
                    if(m_slot.canStartDownload(ABR_STREAM_SUBTITLE)) {
                        startNextFragmentDownload(ABR_STREAM_SUBTITLE, currentTime);
                    } else {
                        if(hasNextFragmentToDownload(ABR_STREAM_SUBTITLE)) {
                            LOG_LOW("Not downloading subtitles for this slot");
                        }
                    }
                }
                // if now at end then stop
                postEndOfStreamIfAtEnd();
            } else {
                if(!m_afterPlaylistReloadStartSlot) {
                    LOG_LOW("Not starting slot until video playlist updates - forcing reload");
                    AbsoluteTimeValue nextReloadTime;
                    DurationMs timeSinceLastReload;
                    bool reloadRequested = isPlaylistReloadNeeded(currentTime, ABR_STREAM_VIDEO, false, false, nextReloadTime, timeSinceLastReload);
                    m_afterPlaylistReloadStartSlot = true;
                    reloadPlaylistIfNeeded(currentTime, m_currentPlaylists[ABR_STREAM_VIDEO], ABR_STREAM_VIDEO, reloadRequested, false, nextReloadTime, timeSinceLastReload);
                }
            }
        }
    }

    porting::string HlsProtocol::getSegmentPath(ABR_STREAM_TYPE streamType) {
        porting::string path = "no segment";
        if (m_streamState[streamType].getDownloadableSegment()) {
            path = m_streamState[streamType].getDownloadableSegment()->getLoggingId();
        }
        return path;
    }

    bool HlsProtocol::storeInDeliverySlot(const HttpHandleWrapper::Ptr& handle,
                                          const Fragment& fragment,
                                          const ABR_STREAM_TYPE streamType,
                                          const AbsoluteTimeValue completionTime) {
        porting::shared_ptr<DownloadableSegment> downloadableSegment = m_streamState[streamType].getDownloadableSegment();
        bool moreRoomInSlot = false;
        DurationMs duration = 0;
        downloadableSegment->getSegmentDurationMs(duration);

        const bool hasPts = downloadableSegment->hasValidSegmentReferencePts();
        switch(streamType)
        {
            case ABR_STREAM_AUDIO:
                if (hasPts) {
                    LOG_MESSAGE("Storing with PTS for " + getSegmentPath(streamType));
                }
                else {
                    LOG_WARNING("Storing without PTS for " + getSegmentPath(streamType));
                }
                // Does this stream have higher granularity?
                DurationNanos segDurNanos;

                if (m_fileParser->getNanoSecondAccurateSegmentDuration(m_streamState[streamType].getNextFragmentLabel(),
                    static_cast<int>(downloadableSegment->getSegmentId()), segDurNanos)) {
                    moreRoomInSlot = m_slot.addAudioWithNanoSecPrecision(segDurNanos, downloadableSegment, handle, fragment);
                }
                else {
                    moreRoomInSlot = m_slot.addToSlot(StreamTypeToMemoryPoolType(streamType), duration, downloadableSegment, streamType, handle, fragment);
                }
                break;

            case ABR_STREAM_VIDEO:
                if(hasPts) {
                    LOG_MESSAGE("Storing with PTS for " + getSegmentPath(streamType));
                } else {
                    LOG_WARNING("Storing without PTS for " + getSegmentPath(streamType));
                }
                moreRoomInSlot = m_slot.addToSlot(StreamTypeToMemoryPoolType(streamType), duration, downloadableSegment, streamType, handle, fragment);
                break;
            case ABR_STREAM_SUBTITLE:
                if(hasPts) {
                    LOG_MESSAGE("Storing with PTS for " + getSegmentPath(streamType));
                    moreRoomInSlot = m_slot.addToSlot(SubtitleMemoryPool, duration, downloadableSegment, streamType, handle, fragment);
                } else {
                    LOG_WARNING("Dropping subtitle because no PTS for " + getSegmentPath(streamType));
                    handle->freeFragmentReverse(fragment);
                    moreRoomInSlot = m_slot.addMissingSegmentToSlot(streamType, duration, downloadableSegment);
                }
                if (m_slot.inSubtitlesCatchup() && !moreRoomInSlot && m_cancelledVideoReloadTask) {
                    m_cancelledVideoReloadTask = false;
                }
                break;
            default:
                LOG_ERROR("Unknown stream type - dropping data");
                handle->freeFragmentReverse(fragment);
                break;
        }
        return moreRoomInSlot;
    }

    void HlsProtocol::initialiseDelivery() {
        const DurationMs segmentLengthMs = m_fileParser->getSegmentLengthMs(m_currentPlaylists[ABR_STREAM_VIDEO]);
        const bool m_useLiveErrorHandling = (m_assetType == ABR_ASSET_TYPE_LIVE);

        LOG_LOW("Initialising delivery queue for " + (m_useLiveErrorHandling ? "Live" : "VOD") + " playback with average segment length " + porting::lexical_cast<porting::string>(segmentLengthMs) + "ms");

        m_deliveryQueue.setEstimatedSegmentDuration(segmentLengthMs);
        m_deliveryQueue.setIsLive(m_useLiveErrorHandling);
    }

    void HlsProtocol::streamingFragmentTransferComplete(const AbsoluteTimeValue arrivedTime,
                                                        const HttpHandleWrapper::Ptr& handle,
                                                        const Fragment& fragment,
                                                        const ABR_STREAM_TYPE streamType) {

        Uri streamPlaylist = m_fileParser->getPlaylistUrl(m_currentPlaylists[streamType]).absoluteUri;

        bool moreRoomInSlot = storeInDeliverySlot(handle, fragment, streamType, arrivedTime);

        // Update the timeline with the pending position
        m_M3u8Timeline.updateCurrentPosition(streamPlaylist);

        // Get the current position in the playlist
        m3u8::CurrentPosition currentPosition = m_M3u8Timeline.getCurrentPosition(streamPlaylist);

        if(!moreRoomInSlot) {
            // Can't put more from this stream in the slot
            if(m_slot.slotFull()) {
                LOG_LOW("Finished all downloads - now delivering");
                // everyone has finished, we can deliver this slot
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

                    if (streamType == ABR_STREAM_VIDEO) {
                        m_bandwidthPolicy.setFlowTransitionPointFromAVGap(findFlowTransitionPoint(fragment));
                    }

                    // Gap requested by PANDA between download starts, non-PANDA BandwidthPolicy sets this to 0
                    DurationMs minGapBetweenSlots = 0;
                    if (makeBitrateDecision(&minGapBetweenSlots)) {
                        // selected variant has been changed, use the subchannel label
                        m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
                    }

                    if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_activeDeliveryMode &&
                        -1 == m_firstVideoSegmentDeliveredAfterResync) {
                        m_firstVideoSegmentDeliveredAfterResync = m_slot.getVideoSegmentId();
                    }
                    m_slot.deliverSlot(m_deliveryQueue, m_progressSinceDeliveryStartMs);

                    m_progressSinceDeliveryStartMs += slotDuration;
                    m_isFirstSegmentAfterTrickModeEnabled = false;

                } else {
                    // slot was created just to handle fetching subtitle data to fill up the delivery buffer
                    m_slot.deliverSlot(m_deliveryQueue, m_progressSinceDeliveryStartMs);
                }

                if(!isEndSlot()) {
                    const DurationMs MaxBufferDuration =  static_cast<DurationMs>(m_sessionConfig._selection._transitionPoints._maxBufferMs);
                    const DurationMs bufferLevel = m_bandwidthPolicy.getBufferDuration();
                    const DurationMs averageSlotDuration = m_streamState[ABR_STREAM_VIDEO].getTargetDuration();//m_bandwidthPolicy.getEstimatedSegmentDuration();
                    const DurationMs bufferLimit = (averageSlotDuration > MaxBufferDuration) ? 0 : (MaxBufferDuration - averageSlotDuration);

                    if(m_bandwidthPolicy.isStrategyPandaAlgorithm()) {
                        // PANDA

                        // We should never get a negative elapsed time, but it has been seen (clock troubles?) so if it happens cap it to zero,
                        // impact should be buffer gets a tad low, instead of buffer drains and we back off for hours.
                        const DurationMs timeElapsedSinceLastStartOfSlot = porting::max<DurationMs>(0, saturating_cast<DurationMs>(arrivedTime - m_timeAtStartOfSlot));
                        if (bufferLevel >= MaxBufferDuration && m_activeDeliveryMode != ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC) {
                            const DurationMs delay = 1000;
                            LOG_MESSAGE("Buffer level is too high, delaying next download slot for " + porting::lexical_cast<porting::string>(delay) + "ms");
                            porting::shared_ptr<ENetworkOffPeriod> event(new ENetworkOffPeriod());
                            m_pendingNetworkOffPeriod = m_eventQueue.queueDelayedEvent(delay, event);

                        } else if(timeElapsedSinceLastStartOfSlot < m_delayAfterDownload) {
                            const DurationMs delay = m_delayAfterDownload - timeElapsedSinceLastStartOfSlot;
                            LOG_MESSAGE("Target Gap is " + porting::lexical_cast<porting::string>(m_delayAfterDownload) +
                                "ms, but only "  + porting::lexical_cast<porting::string>(timeElapsedSinceLastStartOfSlot) +
                                "ms have elapsed, delaying next download slot for " + porting::lexical_cast<porting::string>(delay) + "ms");
                            // event that results in startSlot() being called in a little while
                            porting::shared_ptr<ENetworkOffPeriod> event(new ENetworkOffPeriod());
                            m_pendingNetworkOffPeriod = m_eventQueue.queueDelayedEvent(delay, event);
                        } else {
                            LOG_LOW("Target Gap is " + porting::lexical_cast<porting::string>(m_delayAfterDownload) +
                                "ms, but "  + porting::lexical_cast<porting::string>(timeElapsedSinceLastStartOfSlot) +
                                "ms have elapsed");
                            startSlot(arrivedTime);
                        }
                    } else if(bufferLevel <= bufferLimit) {
                        // Buffer too low
                        startSlot(arrivedTime);
                    } else {
                        // Buffer larger than 30 seconds, not PANDA
                        // delay 500ms longer than necessary to try to drop under buffer limit
                        const DurationMs delay = bufferLevel - bufferLimit + 500;
                        LOG_MESSAGE("Buffer level is " + porting::lexical_cast<porting::string>(bufferLevel) +
                            "ms, delaying next download slot for " + porting::lexical_cast<porting::string>(delay) + "ms"
                            + ((m_bandwidthPolicy.getMaximumDelayWithoutTimeout() < delay) ? ", this might cause a lower bitrate to be chosen!" : ""));
                        // event that results in startSlot() being called in a little while
                        porting::shared_ptr<ENetworkOffPeriod> event(new ENetworkOffPeriod());
                        m_pendingNetworkOffPeriod = m_eventQueue.queueDelayedEvent(delay, event);
                    }
                } else {
                    postEndOfStreamIfAtEnd();
                }
            } else {
                // wait for other downloads to fill slot
                LOG_LOW("Finished downloads for " + to_string(streamType) + " - waiting for other streams");
            }
        } else {
            // Can put some more from this stream in the slot
            if(hasNextFragmentToDownload(streamType)) {
                // trigger more downloads for this type
                startNextFragmentDownload(streamType, arrivedTime);
            } else {
                // no more to download, check for end of stream
                if(m_slot.slotFull()) {
                    deliver();
                }
                postEndOfStreamIfAtEnd();
            }
        }
    }

    void HlsProtocol::fragmentTransferStarting(const AbsoluteTimeValue arrivedTime, const ABR_STREAM_TYPE streamType) {
        if (streamType == ABR_STREAM_VIDEO) {
            const DurationMs timeElapsedSinceLastStartOfSlot = porting::max<DurationMs>(0, saturating_cast<DurationMs>(arrivedTime - m_timeAtStartOfSlot));
            const DurationMs pandaDelay = m_bandwidthPolicy.startingSegmentDownload();
            m_delayAfterDownload = timeElapsedSinceLastStartOfSlot + pandaDelay;
            LOG_LOW("Starting segment download: time from slot start " + porting::lexical_cast<porting::string>(timeElapsedSinceLastStartOfSlot)
                    + " Panda delay " + porting::lexical_cast<porting::string>(pandaDelay)
                    + " delay after download " + porting::lexical_cast<porting::string>(m_delayAfterDownload))
        }
    }

    bool HlsProtocol::finishedWithFailedSegment(PerTypeState &state, const AbsoluteTimeValue now, const bool wasWaitingAtLivePoint, const bool reloadRequest, const bool changedVariant, const AbsoluteTimeValue nextReloadTime, const DurationMs timeSinceLastReload) {
        bool startedSegmentDownload = false;
        if(m_state.isStreaming()) {
            LOG_MESSAGE("Finishing with segment " + porting::lexical_cast<porting::string>(state.getCurrentDownload().getSegmentId()));
            bool moreRoomInSlot = m_slot.addMissingSegmentToSlot(state.getStreamType(), state.getCurrentDownload().getDuration(), state.getDownloadableSegment());

            if(!moreRoomInSlot) {
                if(m_slot.slotFull()) {
                    if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_activeDeliveryMode &&
                        -1 == m_firstVideoSegmentDeliveredAfterResync &&
                        m_slot.missingSegmentExistsInSlot()) {

                        m_slot.flush();
                        LOG_LOW("Flush the slot with missing segment instead of delivering it while at re-sync delivery mode");
                    }
                    else {
                        deliver();
                    }

                    // @TODO_TechDebt this is startSlot() but customised for being called when finishing with a segment
                    // does it really need custom logic?

                    m_timeAtStartOfSlot = now;
                    const DurationMs maxBufferDuration = static_cast<DurationMs>(m_sessionConfig._selection._transitionPoints._maxBufferMs);

                    m_streamState[ABR_STREAM_VIDEO].resetFirstSlotDownload();
                    m_streamState[ABR_STREAM_AUDIO].resetFirstSlotDownload();
                    m_streamState[ABR_STREAM_SUBTITLE].resetFirstSlotDownload();

                    checkDeliveryMode();
                    if(m_activeDeliveryMode == ABR_DELIVERY_MODE_PAUSED &&
                        m_bandwidthPolicy.getBufferDuration() >= maxBufferDuration) {
                        LOG_LOW("Starting new slot after skipping segment");
                        LOG_LOW("Attempting to reload playlists because paused!");
                        AbsoluteTimeValue localNextReloadTime;
                        DurationMs localTimeSinceLastReload;
                        if(!m_currentPlaylists[ABR_STREAM_VIDEO].empty() && isPlaylistReloadNeeded(now, ABR_STREAM_VIDEO, false, false, localNextReloadTime, localTimeSinceLastReload)) {
                            reloadPlaylistIfNeeded(now, m_currentPlaylists[ABR_STREAM_VIDEO], ABR_STREAM_VIDEO, false, false, localNextReloadTime, localTimeSinceLastReload);
                        }
                        if(!m_currentPlaylists[ABR_STREAM_AUDIO].empty() && isPlaylistReloadNeeded(now, ABR_STREAM_AUDIO, false, false, localNextReloadTime, localTimeSinceLastReload)) {
                            reloadPlaylistIfNeeded(now, m_currentPlaylists[ABR_STREAM_AUDIO], ABR_STREAM_AUDIO, false, false, localNextReloadTime, localTimeSinceLastReload);
                        }
                        if(!m_currentPlaylists[ABR_STREAM_SUBTITLE].empty() && isPlaylistReloadNeeded(now, ABR_STREAM_SUBTITLE, false, false, localNextReloadTime, localTimeSinceLastReload)) {
                            reloadPlaylistIfNeeded(now, m_currentPlaylists[ABR_STREAM_SUBTITLE], ABR_STREAM_SUBTITLE, false, false, localNextReloadTime, localTimeSinceLastReload);
                        }
                    } else {

                        LOG_LOW("Checking for video segment availability before slot starts, after skipping segment");

                        if(makeBitrateDecision()) {
                            LOG_MESSAGE("Changed bitrate from " + m_currentPlaylists[ABR_STREAM_VIDEO] + " to " + m_subChannel.getLabelledBitrate());
                            m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
                        }

                        DurationMs duration = 0;
                        if(ABR_STREAM_VIDEO == state.getStreamType()) {
                            bool localChangedVariant = changedVariant;
                            const porting::string& label = m_currentPlaylists[ABR_STREAM_VIDEO];
                            if(state.getNextFragmentLabel() != label) {
                                // this would normally be handled by setupNextDownload, but this function is being called from there
                                // do the work here to switch playlists
                                state.setFlowState(PerTypeState::SWITCH_PLAYLIST);
                                LOG_MESSAGE("Changing variant from " + state.getNextFragmentLabel() + " to " + label + ", after skipping segment");
                                state.setNextFragmentLabel(label);
                                state.getNextDownload().setLabel(label);
                                localChangedVariant = true;
                            }

                            if(doNextDownload(state, now, wasWaitingAtLivePoint, reloadRequest, localChangedVariant, nextReloadTime, timeSinceLastReload)) {
                                duration = state.getCurrentDownload().getDuration();
                                startedSegmentDownload = true;
                            } else {
                                LOG_LOW("Not starting slot until video playlist updates");
                                m_afterPlaylistReloadStartSlot = true;
                            }
                        } else {
                            if(hasNextFragmentToDownload(ABR_STREAM_VIDEO)) {
                                // start video download and new slot (or stop if at end)
                                if(startNextFragmentDownload(ABR_STREAM_VIDEO, now)) {
                                    duration = m_streamState[ABR_STREAM_VIDEO].getCurrentDownload().getDuration();
                                    startedSegmentDownload = true;
                                } else {
                                    LOG_LOW("Not starting slot until video playlist updates");
                                    m_afterPlaylistReloadStartSlot = true;
                                }
                            } else {
                                // increment duration so audio or subtitles can finish
                                duration = 10000;
                            }
                        }

                        if(duration > 0) {
                            LOG_LOW("Starting new slot, after skipping segment");

                            if(!isEndSlot()) {
                                m_slot.nextSlot(duration);

                                // then check if audio or subtitles need more downloads in this slot and try to start them
                                if(ABR_STREAM_AUDIO == state.getStreamType()) {
                                    doNextDownload(state, now, wasWaitingAtLivePoint, reloadRequest, changedVariant, nextReloadTime, timeSinceLastReload);
                                } else {
                                    if(m_slot.canStartDownload(ABR_STREAM_AUDIO)) {
                                        startNextFragmentDownload(ABR_STREAM_AUDIO, now);
                                    } else {
                                        if(hasNextFragmentToDownload(ABR_STREAM_AUDIO)) {
                                            LOG_LOW("Not downloading audio for this slot");
                                        }
                                    }
                                }
                                if(ABR_STREAM_SUBTITLE == state.getStreamType()) {
                                    doNextDownload(state, now, wasWaitingAtLivePoint, reloadRequest, changedVariant, nextReloadTime, timeSinceLastReload);
                                } else {
                                    if(m_slot.canStartDownload(ABR_STREAM_SUBTITLE)) {
                                        startNextFragmentDownload(ABR_STREAM_SUBTITLE, now);
                                    } else {
                                        if(hasNextFragmentToDownload(ABR_STREAM_SUBTITLE)) {
                                            LOG_LOW("Not downloading subtitles for this slot");
                                        }
                                    }
                                }
                            }
                            // if now at end then stop
                            postEndOfStreamIfAtEnd();
                        } else {
                            if(!m_afterPlaylistReloadStartSlot) {
                                LOG_LOW("Not starting slot until video playlist updates - forcing reload");
                                AbsoluteTimeValue localNextReloadTime;
                                DurationMs localTimeSinceLastReload;
                                bool reloadRequested = isPlaylistReloadNeeded(now, ABR_STREAM_VIDEO, false, false, localNextReloadTime, localTimeSinceLastReload);
                                m_afterPlaylistReloadStartSlot = true;
                                reloadPlaylistIfNeeded(now, m_currentPlaylists[ABR_STREAM_VIDEO], ABR_STREAM_VIDEO, reloadRequested, false, localNextReloadTime, localTimeSinceLastReload);
                            }
                        }
                     }
                } else {
                    // This stream is full, but other streams need to provide data to fill the slot
                    if(!hasNextFragmentToDownload(state.getStreamType())) {
                        LOG_LOW("Reached end but waiting for other streams before finishing");
                    }
                }
            } else {
                // this stream has not filled the slot, check if there is more to do
                if(hasNextFragmentToDownload(state.getStreamType())) {
                    // trigger more downloads for this type
                    startedSegmentDownload = doNextDownload(state, now, wasWaitingAtLivePoint, reloadRequest, changedVariant, nextReloadTime, timeSinceLastReload);
                } else {
                    // no more to download, check for end of stream
                    if(m_slot.slotFull()) {
                        if (ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC == m_activeDeliveryMode &&
                            -1 == m_firstVideoSegmentDeliveredAfterResync &&
                            m_slot.missingSegmentExistsInSlot()) {

                            m_slot.flush();
                            LOG_LOW("Flush the slot with missing segment instead of delivering it while at re-sync delivery mode");
                        }
                        else {
                            deliver();
                        }
                    }
                    postEndOfStreamIfAtEnd();
                }
            }
        } else {
            // not streaming, not slots, just download
            startedSegmentDownload = doNextDownload(state, now, wasWaitingAtLivePoint, reloadRequest, changedVariant, nextReloadTime, timeSinceLastReload);
        }
        return startedSegmentDownload;
    }

    void HlsProtocol::startPendingSlot(const AbsoluteTimeValue arrivedTime) {
        if(m_pendingNetworkOffPeriod) {
            m_pendingNetworkOffPeriod->cancel();
            m_pendingNetworkOffPeriod.reset();
        }
        if(m_state.isStreaming()) {
            if (!m_bandwidthPolicy.isStrategyPandaAlgorithm()) {
                if (makeBitrateDecision()) {
                    LOG_MESSAGE("Changed bitrate from " + m_currentPlaylists[ABR_STREAM_VIDEO] + " to " + m_subChannel.getLabelledBitrate() + " after waiting for slot to start");
                    m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
                }
            }
            startSlot(arrivedTime);
        }
    }

    void HlsProtocol::startNextPositioningDownloads(const AbsoluteTimeValue arrivedTime, const bool retryRequested) {
        // uses M3u8Timeline to determine next segment to use based on PTS direction
        // unless we have Subtitles without PTS values
        bool startedNewDownload = false;
        const int MaximumNumberOfPositioningAttempts = 4;

        DurationMs videoDuration = 0;
        DurationMs audioDuration = 0;
        DurationMs subtitleDuration = 0;
        iso13818_1::PCR videoPts = m_slot.getPtsAndDuration(ABR_STREAM_VIDEO, videoDuration);
        iso13818_1::PCR audioPts = m_slot.getPtsAndDuration(ABR_STREAM_AUDIO, audioDuration);
        iso13818_1::PCR subtitlePts = m_slot.getPtsAndDuration(ABR_STREAM_SUBTITLE, subtitleDuration);

        if(videoPts.isValid()) {
            Uri videoPlaylist = m_fileParser->getPlaylistUrl(m_currentPlaylists[ABR_STREAM_VIDEO]).absoluteUri;

            if(!m_slot.downloadInProgress(ABR_STREAM_VIDEO)) {
                LOG_MESSAGE("Syncing using " + getSegmentPath(ABR_STREAM_VIDEO) + " with PTS=" + videoPts.toHexString());
            }
            m_M3u8Timeline.setVideoPts(videoPlaylist, videoPts);
            m_M3u8Timeline.markMediaAsSynced(videoPlaylist);
            Uri audioPlaylist = m_fileParser->getPlaylistUrl(m_currentPlaylists[ABR_STREAM_AUDIO]).absoluteUri;
            if(audioPts.isValid() &&m_M3u8Timeline.isExtMediaPtsSynced(
                audioPlaylist,
                videoPlaylist,
                audioPts,
                ABR_STREAM_AUDIO))
            {
                LOG_MESSAGE("Synced audio using " + getSegmentPath(ABR_STREAM_AUDIO) + " with PTS=" + audioPts.toHexString());
            }
            else if (!audioPlaylist.empty()) { // if audio is enabled, try to resync again
                if(!m_slot.downloadInProgress(ABR_STREAM_AUDIO)) {
                    LOG_MESSAGE("Failed to sync audio using " + getSegmentPath(ABR_STREAM_AUDIO) + " with PTS=" + audioPts.toHexString());

                    m_slot.resetSlot(ABR_STREAM_AUDIO);

                    if(m_slot.getAttemptCount(ABR_STREAM_AUDIO) >= MaximumNumberOfPositioningAttempts) {
                        LOG_MESSAGE("Giving up and claiming synced");
                        m_M3u8Timeline.markMediaAsSynced(audioPlaylist);
                        m_M3u8Timeline.setNextFragmentDirection(audioPlaylist, m3u8::DIRECTION_NONE);

                        m_slot.forceSync(ABR_STREAM_AUDIO);
                        // start download from target seek position
                        startedNewDownload = startNextFragmentDownload(ABR_STREAM_AUDIO, arrivedTime, m_positionCalc->getRequestedSeekFromPlaylistStart());
                    } else {
                        startedNewDownload = startNextFragmentDownload(ABR_STREAM_AUDIO, arrivedTime);
                    }

                    if(m_slot.finishedPositioning()) {
                        finishedPositioning();
                    }
                } else {
                    // wait for download to complete and try algorithm again
                }
            }


            if(subtitlePts.isValid()) {
                Uri subtitlePlaylist = m_fileParser->getPlaylistUrl(m_currentPlaylists[ABR_STREAM_SUBTITLE]).absoluteUri;
                if(m_M3u8Timeline.isExtMediaPtsSynced(
                    subtitlePlaylist,
                    videoPlaylist,
                    subtitlePts,
                    ABR_STREAM_SUBTITLE))
                {
                    LOG_MESSAGE("Synced subtitle using " + getSegmentPath(ABR_STREAM_SUBTITLE) + " with PTS=" + subtitlePts.toHexString());
                } else {
                    if(!m_slot.downloadInProgress(ABR_STREAM_SUBTITLE)) {
                        LOG_MESSAGE("Failed to sync subtitle using " + getSegmentPath(ABR_STREAM_SUBTITLE) + " with PTS=" + subtitlePts.toHexString());
                        m_slot.resetSlot(ABR_STREAM_SUBTITLE);
                        m_slot.incrementFailureCount(ABR_STREAM_SUBTITLE);
                        if(m_slot.getAttemptCount(ABR_STREAM_SUBTITLE) >= MaximumNumberOfPositioningAttempts) {
                            LOG_MESSAGE("Giving up and claiming synced");
                            m_M3u8Timeline.markMediaAsSynced(subtitlePlaylist);
                            m_M3u8Timeline.setNextFragmentDirection(subtitlePlaylist, m3u8::DIRECTION_NONE);

                            m_slot.forceSync(ABR_STREAM_SUBTITLE);
                            // start download from target seek position
                            startedNewDownload = startNextFragmentDownload(ABR_STREAM_SUBTITLE, arrivedTime, m_positionCalc->getRequestedSeekFromPlaylistStart());
                        } else {
                            startedNewDownload = startNextFragmentDownload(ABR_STREAM_SUBTITLE, arrivedTime);
                        }

                        if(m_slot.finishedPositioning()) {
                            finishedPositioning();
                        }
                    } else {
                        // wait for download to complete and try algorithm again
                    }
                }
            } else {
                if(!m_slot.downloadInProgress(ABR_STREAM_SUBTITLE)) {
                    if(!m_currentPlaylists[ABR_STREAM_SUBTITLE].empty()) {
                        // handle content without PTS
                        Uri subtitlePlaylist = m_fileParser->getPlaylistUrl(m_currentPlaylists[ABR_STREAM_SUBTITLE]).absoluteUri;
                        LOG_MESSAGE("Failed to sync subtitle using " + getSegmentPath(ABR_STREAM_SUBTITLE) + " - no PTS");
                        m_slot.incrementFailureCount(ABR_STREAM_SUBTITLE);
                        m_slot.resetSlot(ABR_STREAM_SUBTITLE);

                        switch(m_slot.getAttemptCount(ABR_STREAM_SUBTITLE))
                        {
                        case 2:
                            LOG_MESSAGE("Trying next segment");
                            m_M3u8Timeline.setNextFragmentDirection(subtitlePlaylist, m3u8::DIRECTION_NEXT);
                            break;
                        case 3:
                            LOG_MESSAGE("Trying previous segment");
                            m_M3u8Timeline.setNextFragmentDirection(subtitlePlaylist, m3u8::DIRECTION_PREVIOUS);
                            break;
                        case MaximumNumberOfPositioningAttempts:
                        default:
                            LOG_MESSAGE("Giving up and claiming synced");
                            m_M3u8Timeline.markMediaAsSynced(subtitlePlaylist);
                            m_M3u8Timeline.setNextFragmentDirection(subtitlePlaylist, m3u8::DIRECTION_NONE);

                            m_slot.forceSync(ABR_STREAM_SUBTITLE);
                            break;
                        }
                        // start download from target seek position
                        startedNewDownload = startNextFragmentDownload(ABR_STREAM_SUBTITLE, arrivedTime, m_positionCalc->getRequestedSeekFromPlaylistStart());

                        if(m_slot.finishedPositioning()) {
                            finishedPositioning();
                        }
                    }
                }
            }
        } else {
            // no video PTS, broken content or audio only?
            // probably timed out, retry download?
            if(!m_slot.downloadInProgress(ABR_STREAM_VIDEO)) {
                bool needNewDownload = true;
                if(0 == m_streamState[ABR_STREAM_VIDEO].getFragmentTransferFailureCount()) {
                    if(!m_slot.downloadInProgress(ABR_STREAM_AUDIO) && !m_slot.downloadInProgress(ABR_STREAM_SUBTITLE)) {
                        // download completed but has no PTS, if we are only doing video then this can work but is problematic
                        // common cause is ComponentTests not including preprocessing callback
                        if(m_currentPlaylists[ABR_STREAM_AUDIO].empty() && m_currentPlaylists[ABR_STREAM_SUBTITLE].empty()) {
                            LOG_ERROR("No video PTS for positioning, giving up and claiming sync");
                            // fake PTS value to allow positioning to complete
                            m_slot.addPts(ABR_STREAM_VIDEO, Pts90KHzValue(0, PTS_UNKNOWN));
                        } else {
                            if(m_fileParser->getAssetType() == ABR_ASSET_TYPE_LIVE) {
                                LOG_ERROR("No video PTS for positioning - audio or subtitles active - stuck!");
                            } else {
                                LOG_ERROR("No PTS for positioning, giving up and claiming sync");

                                if(m_slot.downloadNeeded(ABR_STREAM_AUDIO)) {
                                    porting::vector<ABR_HTTP_TRANSFER_PIECE> emptyFragment;
                                    HttpHandleWrapper::Ptr emptyHandle;
                                    m_slot.completedDownload(ABR_STREAM_AUDIO, m_streamState[ABR_STREAM_AUDIO].getDownloadableSegment(), emptyHandle, emptyFragment);
                                }
                                if(!m_currentPlaylists[ABR_STREAM_AUDIO].empty()) {
                                    m_slot.addPts(ABR_STREAM_AUDIO, Pts90KHzValue(0, PTS_UNKNOWN));
                                }

                                if(m_slot.downloadNeeded(ABR_STREAM_SUBTITLE)) {
                                    porting::vector<ABR_HTTP_TRANSFER_PIECE> emptyFragment;
                                    HttpHandleWrapper::Ptr emptyHandle;
                                    m_slot.completedDownload(ABR_STREAM_SUBTITLE, m_streamState[ABR_STREAM_SUBTITLE].getDownloadableSegment(), emptyHandle, emptyFragment);
                                }
                                if(!m_currentPlaylists[ABR_STREAM_SUBTITLE].empty()) {
                                    m_slot.addPts(ABR_STREAM_SUBTITLE, Pts90KHzValue(0, PTS_UNKNOWN));
                                }

                                m_slot.addPts(ABR_STREAM_VIDEO, Pts90KHzValue(0, PTS_UNKNOWN));
                            }
                        }

                        if(m_slot.finishedPositioning()) {
                            finishedPositioning();
                            // once the positioning complete event is processed the next download will start,
                            // we want to use the current download as the first delivered chunk, so we don't need to download again
                            needNewDownload = false;
                        } else {
                            // mark as failed
                            m_slot.failedDownload(ABR_STREAM_VIDEO);
                            m_slot.resetSlot(ABR_STREAM_VIDEO);
                        }
                    } else {
                        // wait for other downloads to finish
                        needNewDownload = false;
                    }
                } else {
                    if (m_streamState[ABR_STREAM_VIDEO].getFragmentTransferFailureCount() < 2) {
                        LOG_ERROR("Positioning video download failed, retrying same download");
                        m_streamState[ABR_STREAM_VIDEO].setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_TIME);
                    } else {
                        LOG_ERROR("Positioning video download failed, trying next segment");
                        // adjust the target position to account for this failure
                        m_streamState[ABR_STREAM_VIDEO].setTargetTimeFromPlaylistStart(m_streamState[ABR_STREAM_VIDEO].getTargetTimeFromPlaylistStart() + m_streamState[ABR_STREAM_VIDEO].getCurrentDownload().getDuration());
                    }
                    m_slot.resetSlot(ABR_STREAM_VIDEO);
                }

                if(makeBitrateDecision()) {
                    // selected variant has been changed, use the subchannel label
                    m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
                }

                if(needNewDownload) {
                    if (!setupNextDownload(m_streamState[ABR_STREAM_VIDEO], arrivedTime, m_currentPlaylists[ABR_STREAM_VIDEO], retryRequested) && !m_streamState[ABR_STREAM_VIDEO].isActivePlaylistTransfer()
                        && !m_streamState[ABR_STREAM_VIDEO].hasPendingReloadTask()) {
                        // didn't start a segment download or a playlist download
                        LOG_ERROR("Positioning video download failed, stopping");
                        // couldn't start the download!
                        porting::shared_ptr<EPositionComplete> event(new EPositionComplete());
                        event->successful = false;
                        m_eventQueue.queueEvent(event);
                    } else {
                        if (m_streamState[ABR_STREAM_VIDEO].hasPendingReloadTask()) {
                            LOG_LOW("There is a pending reload task, so we are not stopping.");
                        }
                        startedNewDownload = true;
                    }
                }
            }
        }
        if (!startedNewDownload) {
            LOG_WARNING("Not started new positioning download");
        }
    }

    void HlsProtocol::fragmentTransferComplete(const AbsoluteTimeValue arrivedTime,
                                               const HttpHandleWrapper::Ptr& handle,
                                               const Fragment& fragment,
                                               const ABR_STREAM_TYPE streamType,
                                               const BitsPerSecond transferRate,
                                               const BitsPerSecond xBitrate,
                                               const Padding& padding,
                                               crypt::InitializationVector ivOverride,
                                               bool httpDiscontinuityRaised) {
        if (m_bandwidthPolicy.getFirstSubchannelLabel().compare(m_streamState[streamType].getCurrentDownload().getLabel()) == 0) {
            // We downloaded first bitrate OK, tell bandwidth policy that it is OK to use it for channel change
            m_bandwidthPolicy.setFirstBitrateOk();
        }
        PerTypeState& state = m_streamState[streamType];
        m_slot.padding[streamType] = padding;
        state.setActiveFragmentTransfer(false);
        state.setLastSuccessfulDownload(state.getCurrentDownload());
        state.setFragmentTransferFailureCount(0);
        state.setLastFragmentDownloadStatus(ABR_STATUS_NOT_A_PROBLEM, 200, ABR_ASYNC_RESULT_COMPLETE);
        size_t downloadSize = 0;
        for (Fragment::const_iterator f = fragment.begin(); f != fragment.end(); ++f) {
            downloadSize += f->dataByteCount;
        }
        m_totalDownloadSize += downloadSize;

        if (httpDiscontinuityRaised) {
            state.getDownloadableSegment()->setFirstSegmentAfterDiscontinuity();
        }
        if (!ivOverride.empty()) {
            m_ivOverride = ivOverride;
        }

        if (streamType == ABR_STREAM_VIDEO) {
            m_bandwidthPolicy.finishedSegmentDownload();
        }

        switch (state.getCurrentDownload().getSegmentType()) {
        case PerTypeState::HlsSegmentDetails::MediaSegment:
        {
            if(( m_flushOnlySubtitle  == true )&&(streamType == ABR_STREAM_SUBTITLE )) {
                m_flushOnlySubtitle = false;
                LOG_MESSAGE("Setting discontinuity for first segment post flush for subtitle");
                state.getDownloadableSegment()->setFirstSegmentAfterInternalDiscontinuity();
            }
            // Update video fragment labelled bitrate
            if(streamType == ABR_STREAM_VIDEO && xBitrate > 0) {
                LOG_MESSAGE("Updating labelled bitrate to " + porting::lexical_cast<porting::string>(xBitrate) + " from X-Bitrate header");
                state.getDownloadableSegment()->updateLabelledBitrateAsBitsPerSecond(xBitrate);
            }
            {
                porting::shared_ptr<Chunk> chunk = makeAcquiredBytesUpdateChunk(m_totalDownloadSize);
                m_deliveryQueue.publish(chunk);
            }
            if(streamType == ABR_STREAM_VIDEO) {
                porting::shared_ptr<Chunk> chunk = makeObservedBitrateUpdateChunk(transferRate);
                m_deliveryQueue.publish(chunk);
            }
            if (state.isCancellingToChangeTarget()) {
                LOG_MESSAGE("Download completed while cancelling this type, freeing data");
                handle->freeFragmentReverse(fragment);
                // expect finishAddSubtitles call next
            } else {
                if (m_state.isStreaming()) {
                    if (isTrickModeActive() && m_callbacks.delivererIsUnpaced()) {
                        AsyncToSyncChunkAdaptor::prepareBuffer(handle, fragment, state.getDownloadableSegment());
                        state.getDownloadableSegment()->trimBuffer(padding);
                        m_iframeHolder.push_back(state.getDownloadableSegment());
                        dispatchFrame(handle, arrivedTime);
                        //see if we can do another download,
                        if (hasNextFragmentToDownload(streamType)) {
                            //do another download.
                            startNextFragmentDownload(streamType, arrivedTime);
                        } else {
                            if (!isEndSlot()) {
                                setupNextDownload(m_streamState[streamType], arrivedTime, m_currentPlaylists[streamType]);
                            } else {
                                postEndOfStreamIfAtEnd();
                            }
                        }
                    } else {
                        m_iframeDeliveryMarker = 0;
                        m_iframeHolder.clear();
                        streamingFragmentTransferComplete(arrivedTime, handle, fragment, streamType);
                    }
                } else {
                    Uri streamPlaylist = m_fileParser->getPlaylistUrl(m_currentPlaylists[streamType]).absoluteUri;

                    if (m_state.isPositioning()) {
                        // Update the timeline with the pending position
                        m_M3u8Timeline.updateCurrentPosition(streamPlaylist);

                        if (m_slot.completedDownload(streamType, m_streamState[streamType].getDownloadableSegment(), handle, fragment)) {
                            startNextPositioningDownloads(arrivedTime);
                        }
                    } else {
                        if (m_state.isCancelling()) {
                            LOG_MESSAGE("Download completed while cancelling, freeing data");
                        } else {
                            // what could this be?
                            LOG_WARNING("Received fragment transfer complete but not streaming or positioning?");
                        }
                        /// @TODO: fragment completed before positioning finished, need to handle this
                        // Also need to improve positioning generally to handle PTS values arriving at different times
                        //  for now, just free it and download the next segment, once positioning completes we will start delivering segments
                        handle->freeFragmentReverse(fragment);

                        // Update the timeline with the pending position
                        m_M3u8Timeline.updateCurrentPosition(streamPlaylist);
                        // trigger more downloads for this type
                        startNextFragmentDownload(streamType, arrivedTime);
                    }
                }
            }
            break;
        }
        case PerTypeState::HlsSegmentDetails::InitSegment:
        {
            // store segment
            porting::shared_ptr<porting::vector<char> > initSegment(new porting::vector<char>());
            initSegment->reserve(downloadSize);

            for (Fragment::const_iterator f = fragment.begin(); f != fragment.end(); ++f) {
                size_t startPoint = initSegment->size();
                initSegment->resize(startPoint + f->dataByteCount);
                memcpy(&((*initSegment)[startPoint]), f->data, f->dataByteCount);
            }
            handle->freeFragmentReverse(fragment);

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
            if (!m_state.isCancelling() && !state.isCancellingToChangeTarget()) {
                // trigger more downloads for this type
                startNextFragmentDownload(streamType, arrivedTime);
            }
            break;
        }
        case PerTypeState::HlsSegmentDetails::IndexSegment:
        default:
            LOG_ERROR("Invalid segment type for HlsProtocol");
            break;
        }
    }

    void HlsProtocol::populateDownloadedSegmentStatus(ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo, const int statusCode, const ABR_STREAM_TYPE streamType) {
        PerTypeState::HlsSegmentDetails &currentDownload = m_streamState[streamType].getCurrentDownload();

        porting::string segmentUrl = m_streamState[streamType].getDownloadableSegment()->getAbsolutePath();
        if (segmentUrl.size() >= ABR_SEGMENT_INFO_URL_BUFFER_SIZE) {
            LOG_ERROR("Cannot copy full length of segment url to ABR_DOWNLOADED_SEGMENT_STATUS structure - the url is too long and will be cropped.");
            strncpy(downloadStatusInfo->_segmentURL, segmentUrl.c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE-1);
            downloadStatusInfo->_segmentURL[ABR_SEGMENT_INFO_URL_BUFFER_SIZE-1] = 0;
        } else {
            strncpy(downloadStatusInfo->_segmentURL, segmentUrl.c_str(), segmentUrl.size());
            downloadStatusInfo->_segmentURL[segmentUrl.size()] = 0;
        }

        porting::string manifestUri = m_streamState[streamType].getDownloadableSegment()->getManifestUri();
        if (manifestUri.size() >= ABR_SEGMENT_INFO_URL_BUFFER_SIZE) {
            LOG_ERROR("Cannot copy full length of manifest uri to ABR_DOWNLOADED_SEGMENT_STATUS structure - the uri is too long and will be cropped.");
            strncpy(downloadStatusInfo->_manifestUri, manifestUri.c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE-1);
            downloadStatusInfo->_manifestUri[ABR_SEGMENT_INFO_URL_BUFFER_SIZE-1] = 0;
        } else {
            strncpy(downloadStatusInfo->_manifestUri, manifestUri.c_str(), manifestUri.size());
            downloadStatusInfo->_manifestUri[manifestUri.size()] = 0;
        }

        downloadStatusInfo->_streamType = streamType;
        downloadStatusInfo->_sequenceNumber = (unsigned int)currentDownload.getSegmentId();
        downloadStatusInfo->_segmentDuration = static_cast<unsigned long>(currentDownload.getDuration());
        downloadStatusInfo->_programDateTime = m_streamState[streamType].getDownloadableSegment()->getSegmentInfo()._programDateTime;
        downloadStatusInfo->_statusCode = statusCode;
        downloadStatusInfo->_countOfRetriesSoFar = currentDownload.getCountOfRetries();
        downloadStatusInfo->_startByteOffset = currentDownload.getUriDetails().getByteRange().getOffset();
        downloadStatusInfo->_segmentSize = m_bandwidthPolicy.getCurrentBitrateEstimatedSegmentSizeBytes();
        downloadStatusInfo->_dateRangeInfo = m_streamState[streamType].getDownloadableSegment()->getSegmentInfo()._dateRangeInfo;
        downloadStatusInfo->_dateRangeCount = m_streamState[streamType].getDownloadableSegment()->getSegmentInfo()._dateRangeCount;
        downloadStatusInfo->_bitrate = m_streamState[streamType].getDownloadableSegment()->getSegmentInfo()._bitrate;
        downloadStatusInfo->_mediaSegment = 1;
    }

    void HlsProtocol::populateDownloadStatus(porting::auto_ptr<ABR_DOWNLOADED_INDEXING_STATUS>& downloadStatus,
                                             const int statusCode,
                                             const ABR_STREAM_TYPE streamType,
                                             const int httpClientResponse,
                                             const UtcTimeInstant& lastDownloadedSegmentPDT,
                                             const UtcTimeInstant& currentPlaylistPDTRangeStart,
                                             const UtcTimeInstant& currentPlaylistPDTRangeEnd,
                                             const unsigned int lastSequenceNumberStart,
                                             const unsigned int lastSequenceNumberEnd,
                                             const unsigned int currentSequenceNumberStart) {

        downloadStatus->_documentType = ABR_DOCUMENT_TYPE_MEDIA;
        downloadStatus->_streamType = streamType;
        downloadStatus->_statusCode = statusCode;
        downloadStatus->_httpClientResponse = httpClientResponse;

        strncpy(downloadStatus->_manifestUri, m_streamState[streamType].getLastDownloadedPlaylistUri().c_str(), ABR_SEGMENT_INFO_URL_BUFFER_SIZE);
        if (m_streamState[streamType].getLastDownloadedPlaylistUri().size() >= ABR_SEGMENT_INFO_URL_BUFFER_SIZE) {
            LOG_ERROR("Cannot copy full length of playlist url to ABR_DOWNLOADED_SEGMENT_STATUS structure - the url is too long and will be cropped.");
            downloadStatus->_manifestUri[ABR_SEGMENT_INFO_URL_BUFFER_SIZE - 1] = 0; // null-terminate
        }

        downloadStatus->_countOfRetriesSoFar = m_streamState[streamType].getCurrentDownload().getDocRetries();

        downloadStatus->_lastDownloadedSegmentPDT =  static_cast<uint64_t>(lastDownloadedSegmentPDT());
        downloadStatus->_currentPlaylistPDTRangeStart = static_cast<uint64_t>(currentPlaylistPDTRangeStart());
        downloadStatus->_currentPlaylistPDTRangeEnd = static_cast<uint64_t>(currentPlaylistPDTRangeEnd());
        downloadStatus->_lastSequenceNumberStart = lastSequenceNumberStart;
        downloadStatus->_lastSequenceNumberEnd = lastSequenceNumberEnd;
        downloadStatus->_currentSequenceNumberStart = currentSequenceNumberStart;
    }

    void HlsProtocol::fragmentTransferFailed(const AbsoluteTimeValue completionTime, const HttpHandleWrapper::Ptr& handle, const ABR_ASYNC_RESULT reason, const int statusCode, const ABR_STREAM_TYPE streamType, bool fragmentSizeIssue) {
        if (reason == ABR_ASYNC_RESULT_CANCELLED && statusCode > 0 && statusCode < 300) { // Timeout
            if (m_bandwidthPolicy.getFirstSubchannelLabel().compare(m_streamState[streamType].getCurrentDownload().getLabel()) == 0) {
                // If the first bitrate timed out, tell bandwidth policy not to switch to it on channel change
                m_bandwidthPolicy.setFirstBitrateBad();
            }
        }
        Uri streamPlaylist = m_fileParser->getPlaylistUrl(m_currentPlaylists[streamType]).absoluteUri;
        m_streamState[streamType].setActiveFragmentTransfer(false);
        m_streamState[streamType].getCurrentDownload().setTargetSegmentPts(ABR_PTS_90_KHZ_UNDEFINED);
        porting::string label = m_streamState[streamType].getCurrentDownload().getLabel();
        ByteRangeUri uri = m_streamState[streamType].getCurrentDownload().getUriDetails();
        bool lastFragmentTimedOut = false;

        if (streamType == ABR_STREAM_VIDEO) {
            m_bandwidthPolicy.finishedSegmentDownload();
        }

        if (m_streamState[streamType].isCancellingToChangeTarget()) {
            LOG_LOW("Download of fragment cancelled to switch targets: " + streamPlaylist.toString());
            m_streamState[streamType].setFragmentTransferFailureCount(0);
            return;
        }

        if(m_state.isCancelling()) {
            LOG_LOW("Download of fragment cancelled due to state machine doesn't want new download requests");
            m_streamState[streamType].setFragmentTransferFailureCount(0);
            return;
        }

        // If the transfer didn't fail because we intentionally cancelled it (to change target or speed etc.) then
        // we will increment our failure counts.
        m_streamState[streamType].setFragmentTransferFailureCount(m_streamState[streamType].getFragmentTransferFailureCount() + 1);
        m_slot.incrementFailureCount(streamType);

        switch(reason) {
        case ABR_ASYNC_RESULT_COMPLETE:
        case ABR_ASYNC_RESULT_CANCELLED:
            //Ensuring that early timeout logic gets used only for video segment.
            if((m_bandwidthPolicy.wasEarlyTimeout())&&(streamType ==  ABR_STREAM_VIDEO)) {
                m_bandwidthPolicy.notifyTimeout();
                LOG_LOW("Current position is not updated because cancellation reason was early timeout.");
                m_streamState[streamType].setChangingLabelSameFragment(true);
                lastFragmentTimedOut = true;
            } else {
                m_M3u8Timeline.updateCurrentPosition(streamPlaylist);
                if(statusCode < 300) {
                    // got an OK response but still cancelled, timeout?
                    lastFragmentTimedOut = true;
                    if (streamType == ABR_STREAM_VIDEO) {
                        // make sure BandwidthPolicy acts as if it timed-out the request itself
                        m_bandwidthPolicy.externallyTriggeredTimeout();
                    }
                }
            }
            break;
        case ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE:
        case ABR_ASYNC_RESULT_SERVER_UNREACHABLE:
        case ABR_ASYNC_RESULT_DNS_LOOKUP_FAILED:
        case ABR_ASYNC_RESULT_PROXY_UNREACHABLE:
        default:
            // Current position remains the same giving the opportunity to try again
            break;
        }
        PerTypeState& state = m_streamState[streamType];
        ABR_STATUS sc = ConvertHttpStatusToAbrStatus<false>(reason, statusCode);
        state.setLastFragmentDownloadStatus(sc, statusCode, reason);

        // call the extended error retrieval callback here with a pre-populated info structure.
        porting::auto_ptr<ABR_DOWNLOADED_SEGMENT_STATUS> downloadedSegmentStatus(new ABR_DOWNLOADED_SEGMENT_STATUS);
        populateDownloadedSegmentStatus(downloadedSegmentStatus.get(), statusCode, streamType);
        m_lastSegmentRetryInstruction = m_callbacks.handleContentRetrievalErrorEx(sc, downloadedSegmentStatus.get());
        // act on the response the handleContentRetrievalErrorEx callback if it has been set by the host system.
        bool retryRequested = false;
        if (m_lastSegmentRetryInstruction != ABR_RETRIEVAL_ERROR_CALLBACK_UNSET) {
            m_callbacks.handleStatusNotification(sc);
            switch (m_lastSegmentRetryInstruction)
            {
            case ABR_RETRY:
                LOG_MILESTONE("Failed download and application requested retry. Retrying download next.");
                retryRequested = true;
                m_streamState[streamType].getCurrentDownload().increaseCountOfRetries();
                break;
            case ABR_DONT_RETRY:
            default:
                LOG_MILESTONE("Failed download and application didn't request retry. Waiting for channel change or seek.");
                // go to seekableidle state
                m_slot.deliverEnd(m_deliveryQueue);
                m_callbacks.goToIdleState(true, false);
                m_state.cancelStarting();
                break;
            }
        } else { // Otherwise use the non-extended version of the handleContentRetrievalError callback
            // (only for some cases in VOD).
            if(!isDynamicallyUpdating()) {
                // VOD
                if(!lastFragmentTimedOut) {
                    if((PerTypeState::HlsSegmentDetails::InitSegment == state.getCurrentDownload().getSegmentType()) ||
                        (sc != ABR_STATUS_NOT_A_PROBLEM && sc != ABR_STATUS_OBJECT_NOT_AVAILABLE && sc != ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT)) {
                        m_callbacks.handleStatusNotification(sc);
                        // ask host if we should retry
                        m_lastSegmentRetryInstruction = m_callbacks.handleContentRetrievalError(sc);
                        switch (m_lastSegmentRetryInstruction)
                        {
                        case ABR_RETRY:
                            LOG_MILESTONE("Failed segment download and application requested retry.  Retrying download next.");
                            m_streamState[streamType].getCurrentDownload().increaseCountOfRetries();
                            break;
                        case ABR_DONT_RETRY:
                        default:
                            LOG_MILESTONE("Failed segment download and application didn't request retry.  Waiting for channel change or seek.");
                            // go to seekableidle state
                            m_slot.deliverEnd(m_deliveryQueue);
                            m_callbacks.goToIdleState(true, false);
                            m_state.cancelStarting();
                            break;
                        }
                    }
                }
            }
        }

        if(!lastFragmentTimedOut) {
            // if we did not time out, then there was an error getting the segment, and we should not look for the same PTS
            m_streamState[streamType].getLastSuccessfulDownload().setActualSegmentPts(ABR_PTS_90_KHZ_UNDEFINED);
        }

        if(!m_state.isCancelling()) {
            if(m_state.isPositioning()) {
                // Resets the playlist position and the direction of the next fragment of the presentation timeline
                m_M3u8Timeline.resetPresentationTimeline(streamPlaylist);

                const bool networkingError = (reason == ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE) || (statusCode == 502);
                if (networkingError) {
                    LOG_MESSAGE("Retrying positioning download");
                    startNextFragmentDownload(streamType, completionTime, m3u8::INVALID_POSITION, retryRequested);
                } else if (m_slot.failedDownload(streamType)) {
                    // implies this download was the last active one
                    // can start a new round of downloads
                    // or can give up if made too many attempts
                    startNextPositioningDownloads(completionTime, retryRequested);
                } else {
                    // implies this was not the last active download
                    // expect another download will retry for us
                    LOG_WARNING("NOT retrying positioning download");
                }
            } else {
                if(streamType == ABR_STREAM_VIDEO) {
                    if(!(fragmentSizeIssue)) {
                        if(makeBitrateDecision() || (m_streamState[streamType].getFragmentTransferFailureCount() > 3  && dropDownOneBitrate()) ) {
                            // selected variant has been changed, use the subchannel label
                            m_currentPlaylists[streamType] = m_subChannel.getLabelledBitrate();
                        }
                    } else {
                        // This situation will arise only when a requested segment cannot be accomodated within the maximum buffer size.
                        // Rather than waiting for the eventual timeout we can look for try requesting a variant with a lesser bitrate
                        // whose size can be accomodated in the buffer. This situation will not arise due to free space in buffer not being
                        // avialable.
                        dropDownOneBitrate();
                        m_currentPlaylists[streamType] = m_subChannel.getLabelledBitrate();
                        LOG_MESSAGE("Dropping variant bitrate by one to " + m_subChannel.getLabelledBitrate());
                    }
                }
                /// @TODO needs to use delivery slot here?
                startNextFragmentDownload(streamType, completionTime);
            }
        }
    }

    bool HlsProtocol::refreshSubchannels() {

        bool success = false;
        porting::vector<ABR_SUBCHANNEL_DETAIL> subchannelDetails = m_fileParser->getSubchannelDetails();

        if (subchannelDetails.empty()) {
            success = false;
            LOG_ERROR("Tune: No subchannels found!");
        } else {
            setLastSubchannelTriedToDownload(subchannelDetails);

            const DurationMs estimatedDuration = m_bandwidthPolicy.getEstimatedSegmentDuration();
            //The estimatedDuration may be zero for HLS content as the media playlist cannot be acquired until the host has been asked to filter them but
            //the duration is only known once the media playlist has been acquired.
            const DurationMs blockDurationMs = (estimatedDuration == 0 ? static_cast<DurationMs>(m_sessionConfig._defaultSegmentDurationMs) : estimatedDuration);
            {
                porting::vector<ABR_SUBCHANNEL_DETAIL> subchannelDetailsTemp = subchannelDetails;
                ABR_SUBCHANNEL_DETAIL* subchannelDetail = &subchannelDetailsTemp[0];

                // make the callback
                LOG_LOW("Calling RefreshSubchannels");
                m_callbacks.refreshSubchannelsCallback(subchannelDetail, static_cast<int>(subchannelDetails.size()), blockDurationMs);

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

            m_bandwidthPolicy.setSubchannelBitrates(subchannelDetails, false);
            (void) makeBitrateDecision();

            if(success) {
                m_currentPlaylists[ABR_STREAM_VIDEO] = m_subChannel.getLabelledBitrate();
                m_M3u8Timeline.activateSelectedMediaPlaylist(m_fileParser->getPlaylistUrl(m_currentPlaylists[ABR_STREAM_VIDEO]).absoluteUri);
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

    void HlsProtocol::addStreamDetails(const porting::vector<ABR_STREAM_DETAIL>& streamDetails) {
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
            (void)refreshStreams();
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
        }
#endif
    }

    int HlsProtocol::refreshStreams() {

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
        m_fileParser->populateStreamDetails(streamInfoFromParser);

        porting::vector<ABR_STREAM_DETAIL> streamDetailsForRefreshing = ExtMediaStreamDataVectorToAbrStreamDetailVector(streamInfoFromParser);
        m_fileParser->populateVideoStreamDetails(streamDetailsForRefreshing);

        for(porting::vector<ABR_STREAM_DETAIL>::const_iterator it = m_parsedStreamDetails.begin(); it != m_parsedStreamDetails.end(); ++it) {
            streamDetailsForRefreshing.push_back(*it);
        }

        if (!streamDetailsForRefreshing.empty()) {
            m_callbacks.refreshStreamsCallback(&streamDetailsForRefreshing[0], static_cast<int>(streamDetailsForRefreshing.size()));

            // Mirror any changes to allStreams back into the streamInfo structure and store it.
            // allStreams and streamInfo should be of the same size.
            porting::vector<ExtMediaStreamData>::iterator iterStreamInfoFromParser = streamInfoFromParser.begin();
            porting::vector<ABR_STREAM_DETAIL>::iterator iterStreamInfoFromStream = m_parsedStreamDetails.begin();

            for (porting::vector<ABR_STREAM_DETAIL>::iterator iterStreamDetailsForRefreshing = streamDetailsForRefreshing.begin();
                (iterStreamDetailsForRefreshing != streamDetailsForRefreshing.end());
                ++iterStreamDetailsForRefreshing)
            {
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
            m_refreshedStreams = streamInfoFromParser;

            if(m_streamState[ABR_STREAM_VIDEO].getDownloadableSegment() && !m_parsedStreamDetails.empty()) {
                LOG_LOW("Updating segment parser stream details");
                porting::vector<ABR_STREAM_DETAIL> details = m_parsedStreamDetails;
                m_streamState[ABR_STREAM_VIDEO].getDownloadableSegment()->getSegmentParser()->setDetails(details);
            }

            bool selectedAudio = false;
            bool selectedSubtitle = false;

            for(iterStreamInfoFromParser = m_refreshedStreams.begin(); iterStreamInfoFromParser != m_refreshedStreams.end(); ++iterStreamInfoFromParser) {

                switch(iterStreamInfoFromParser->getStreamType())
                {
                case ABR_STREAM_AUDIO:
                    if(!selectedAudio && iterStreamInfoFromParser->isSelected()) {
                        selectedAudio = true;
                        if(iterStreamInfoFromParser->getUri().absoluteUri.empty()) {
                            LOG_MESSAGE("Selecting Audio " + iterStreamInfoFromParser->getLabel() + " but data is in Video stream");
                        } else {
                            m_currentPlaylists[ABR_STREAM_AUDIO] = iterStreamInfoFromParser->getLabel();
                            LOG_MESSAGE("Selecting Audio " + m_currentPlaylists[ABR_STREAM_AUDIO]);
                            m_M3u8Timeline.activateSelectedMediaPlaylist(m_fileParser->getPlaylistUrl(m_currentPlaylists[ABR_STREAM_AUDIO]).absoluteUri);
                        }
                    }
                    break;
                case ABR_STREAM_SUBTITLE:
                    if(!selectedSubtitle && iterStreamInfoFromParser->isSelected()) {
                        selectedSubtitle = true;
                        m_currentPlaylists[ABR_STREAM_SUBTITLE] = iterStreamInfoFromParser->getLabel();
                        LOG_MESSAGE("Selecting Subtitle " + m_currentPlaylists[ABR_STREAM_SUBTITLE]);
                        m_M3u8Timeline.activateSelectedMediaPlaylist(m_fileParser->getPlaylistUrl(m_currentPlaylists[ABR_STREAM_SUBTITLE]).absoluteUri);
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
            m_callbacks.refreshStreamsCallback(NULL, 0);
        }

        // check for changes in stream selection
        if(m_currentPlaylists.find(ABR_STREAM_AUDIO) == m_currentPlaylists.end()) {
            deactivateStream(m_streamState[ABR_STREAM_AUDIO]);

            porting::string emptyUri;
            porting::shared_ptr<Chunk> uriUpdate = makeActiveUriChunk(ABR_STREAM_AUDIO, emptyUri, 0);
            m_deliveryQueue.publish(uriUpdate);
        }
        if(m_currentPlaylists.find(ABR_STREAM_SUBTITLE) == m_currentPlaylists.end()) {
            deactivateStream(m_streamState[ABR_STREAM_SUBTITLE]);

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

        m_streamsChanged = (whatsChanged != 0);

        if (m_refreshStreamsOnSeek) {
            setRefreshStreamsOnSeek(false);
        }

        return whatsChanged;
    }

    bool HlsProtocol::isAllExtMediaSynced() {
        if(m_state.isStreaming()) {
            return true; // must be synced since we are streaming
        } else if(m_state.isPositioning()) {
            return m_slot.synchronised();
        } else {
            return false; // not streaming or positioning, can't be synced
        }
    }

    void HlsProtocol::addPendingBufferContent(const DurationMs segmentDuration) {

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

    bool HlsProtocol::makeBitrateDecision(DurationMs *minimumGapBetweenSlots) {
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

    bool HlsProtocol::isUriKeyOdd(Uri uriKey) const {
        // a URI key that begins with "81" has an odd polarity
        porting::string odd_polarity("81");
        porting::string uri = static_cast<const porting::string &>(uriKey);
        size_t pos = uri.rfind('/');
        return uri.substr(pos + 1, 2) == odd_polarity;
    }

    bool HlsProtocol::isDynamicallyUpdating() const {
        return m_fileParser->isDynamicallyUpdating();
    }

    bool HlsProtocol::beginAddSubtitles(bool subtitleTransferInProgress) {
        /*
        Here we prevent any new downloads and indicate if we need to wait
        for any downloads to finish before we move on to finishAddSubtitles()
        */

        LOG_LOW("Enter beginAddSubtitles: " + (subtitleTransferInProgress ? "transfer in progress" : "no transfers"));
        bool canContinueToFinishSubtitles = true;
        //Cancel any pending jobs
        const bool cancelledQueuedJob = m_streamState[ABR_STREAM_SUBTITLE].cancelPendingReloadTask();
        // If we have begun a transfer it may not have taken effect yet
        // eg queued EStartTransfer after call to change subtitles
        // we want to wait for that call to be actioned after which we can move on
        const bool transferQueued = !cancelledQueuedJob &&
            (m_streamState[ABR_STREAM_SUBTITLE].isActiveFragmentTransfer()
                || m_streamState[ABR_STREAM_SUBTITLE].isActivePlaylistTransfer());

        if (subtitleTransferInProgress || transferQueued) {
            canContinueToFinishSubtitles = false;
        }
        //Flush subtitles
        LOG_LOW("Publishing flush subtitles only chunk");
        m_flushOnlySubtitle = true;
        flush(SyncContext(), m_currentTrickModeState, false, true);

        // stop new subtitle downloads starting
        m_streamState[ABR_STREAM_SUBTITLE].setCancellingToChangeTarget();

        LOG_LOW("Exit beginAddSubtitles: " + (canContinueToFinishSubtitles ? "continuing" : "need to wait for cancelled downloads"));
        return canContinueToFinishSubtitles;
    }
    bool HlsProtocol::finishAddSubtitles(DurationMs subCatchup) {
        /*
        Any subtitle downloads have now finished so we can now move on to
        starting new downloads (if necessary)
        */
        LOG_LOW("Enter finishAddSubtitles: " + porting::lexical_cast<porting::string>(subCatchup) + "ms");
        bool triggerNextSlot = false;
        m_streamState[ABR_STREAM_SUBTITLE].setCancellingToChangeTarget(false);

        ActiveMediaPlaylistsLabels::iterator subtitlePlaylist = m_currentPlaylists.find(ABR_STREAM_SUBTITLE);
        if (subtitlePlaylist != m_currentPlaylists.end() &&
            subtitlePlaylist->second != "") {
            // Stop off period
            if (m_pendingNetworkOffPeriod) {
                LOG_LOW("interrupting off period to kick off subtitle download");
                m_pendingNetworkOffPeriod->cancel();
                m_pendingNetworkOffPeriod.reset();
            } else {
                LOG_LOW("starting new subtitle download");
            }

            if (!m_streamState[ABR_STREAM_VIDEO].isActiveTransfer()) {
                if (m_streamState[ABR_STREAM_VIDEO].cancelPendingReloadTask()) {
                    LOG_MESSAGE("Cancelled pending video reload task to catch up subtitles");
                    m_cancelledVideoReloadTask = true;
                }
                else {
                    LOG_MESSAGE("No pending video reload task, catching up on subtitles");
                }
            }
            if (m_cancelledVideoReloadTask || !m_afterPlaylistReloadStartSlot) {

                // A delivery slot is not due to be created soon, so kick off the process ourselves.
                LOG_LOW("No Starting of slot scheduled, beginning transfer which will initiate this");
                beginDocumentTransfer(0, subtitlePlaylist->second, ABR_STREAM_SUBTITLE);
            }
            DurationMs targetCatchup = subCatchup;
            // target subtitles to same place video is at, go back by the size of the download buffer
            DurationMs subtitleStartPoint = m_streamState[ABR_STREAM_VIDEO].getLastSuccessfulDownload().getTimeFromStartOfPlaylist() - subCatchup;
            if (m_streamState[ABR_STREAM_VIDEO].getAssetType() == ABR_ASSET_TYPE_VOD) {
                // in VOD we can safely get to the same point as the video, since we are most likely to be
                // about halfway through a segment period when subtitles are enabled, add an offset to pick
                // the next segment if possible - this is slightly better at picking segments aligned with the video
                // in live we must be more pessimistic to avoid running ahead of the video, but it would be better
                // to make a decision after seeing the playlist and automatically handling reaching the subtitle live edge before the video live edge
                subtitleStartPoint += m_streamState[ABR_STREAM_VIDEO].getLastSuccessfulDownload().getDuration() / 2;
            }
            if (subtitleStartPoint < 0) {
                subtitleStartPoint = 0;
            }
            targetCatchup = m_streamState[ABR_STREAM_VIDEO].getLastSuccessfulDownload().getTimeFromStartOfPlaylist() - subtitleStartPoint;
            PerTypeState& subTypeRef = m_streamState.find(ABR_STREAM_SUBTITLE)->second;
            subTypeRef.setFlowState(PerTypeState::PLAYLIST_LOCATE_BY_TIME);
            // will try to catch up to the current download point based on the segment downloaded last
            // @todo what about failing downloads?
            // @todo doesn't quite align segment downloads, should readjust once we get a segment?
            subTypeRef.setTargetTimeFromPlaylistStart(subtitleStartPoint);
            LOG_LOW("New subtitle download targeting " + porting::lexical_cast<porting::string>(subTypeRef.getTargetTimeFromPlaylistStart()));
            subTypeRef.setNextFragmentLabel(subtitlePlaylist->second);
            subTypeRef.setInitialisedPosition(true);
            subTypeRef.setAssetType(m_streamState[ABR_STREAM_VIDEO].getAssetType());

            // turn off subtitles to flush any previously downloaded subtitles
            m_slot.toggleSubtitlesSet(false, 0);
            // turn on subtitles with catchup
            LOG_LOW("Enabling subtitles with " + porting::lexical_cast<porting::string>(targetCatchup) + "ms of catchup");
            m_slot.toggleSubtitlesSet(true, targetCatchup);

        } else {
            // Our subtitle selection has changed, but there is no entry in the current playlists container.
            // Assuming subtitles have been turned off and there is nothing else to do.
            // Disable subtitles in the slot.
            m_slot.toggleSubtitlesSet(false, 0);

            if (!m_slot.hasBeenDelivered() && m_slot.slotFull()) {
                //If there is at least video in the slot, we need to deliver what we've got.
                LOG_MESSAGE("Disabled subtitles, and we have everything else that was required, so delivering slot");
                deliver();
                triggerNextSlot = true;
            } else if(m_slot.slotIsEmpty() &&
                      !m_streamState[ABR_STREAM_VIDEO].isActiveTransfer() &&
                      !m_streamState[ABR_STREAM_AUDIO].isActiveTransfer()) {
                // there are no downloads in progress - probably because they were delayed
                LOG_MESSAGE("Disabled subtitles, there was no video or audio in the slot and no active video/audio downloads. Trigger a new slot");
                triggerNextSlot = true;
            } else {
                LOG_MESSAGE("Disabled subtitles but there is video or audio in the slot, so won't trigger a new slot");
            }
            if(triggerNextSlot) {
                m_streamState[ABR_STREAM_VIDEO].cancelPendingReloadTask();
                m_streamState[ABR_STREAM_AUDIO].cancelPendingReloadTask();
                m_streamState[ABR_STREAM_SUBTITLE].cancelPendingReloadTask();
            }
        }
        m_streamState[ABR_STREAM_SUBTITLE].setFragmentTransferFailureCount(0);
        LOG_LOW("Exit finishAddSubtitles: " + (triggerNextSlot ? "triggering new slot" : "no slot"));
        return triggerNextSlot;
    }

    void HlsProtocol::extractEncryptedNals(const ABR_HTTP_TRANSFER_PIECE& piece) {
        if (piece.dataByteCount % 188 != 0) {
            LOG_ERROR("Transfer piece length is not divisible by 188!");
        }
        abr::porting::vector<ABR_H264_NAL> allNals;

        // Divide data into packets and pass it to SimpleTsDemux.
        for (unsigned int i = 0; i < piece.dataByteCount; i += 188) {
            unsigned char* pData = &piece.data[i];
            const iso13818_1::TSPacket pkt(pData);
            (*m_demux)(pkt);

            while (m_picFinder.hasCompleteAccessUnit()) {
                iso14996_10::PICTURE* pic = m_picFinder.getLastAccessUnit();
                allNals.clear();
                deliverer::demux::populateNalVector(pic->m_nals, allNals);

                unsigned int byteCount = 1; // NAL unit with length <= 48 is unencrypted and can be ignored. H264PictureFinder calculates nal length without nalTypeByte, so starting with 1 here.
                for (abr::porting::vector<ABR_H264_NAL>::iterator it = allNals.begin(); it != allNals.end(); ++it) {
                    byteCount = 0;
                    for (unsigned int j = 0; j < it->_dataCount; j++) {
                        byteCount += static_cast<unsigned int>(it->_data[j]._dataLength);
                    }
                    if (byteCount > 48) {
                        if ( ABR_GET_NAL_TYPE(it->_nalTypeByte) == 1 || ABR_GET_NAL_TYPE(it->_nalTypeByte) == 5 ) {
                            ENCRYPTED_NAL nal(*it);
                            m_encryptedNals.push_back(nal);
                        }
                    }
                }

                delete pic;
            }
        }
    }

    void HlsProtocol::preParseProcess(TransferContext& tc, PreprocessContext& newBlock) {

        const ABR_STREAM_TYPE streamType = MemoryPoolTypeToStreamType(tc.m_pool);
        if (PerTypeState::HlsSegmentDetails::InitSegment == m_streamState[streamType].getCurrentDownload().getSegmentType()) {
            // If current segment is InitSegment, skip further processing.
            return;
        }

        if (newBlock.m_preProcessingInfo.getEncryptionMethod() != crypt::ENCRYPTION_METHOD_SAMPLE_AES) { // We will handle sample encryption when we receive a whole fragment
            if (tc.m_handle->isCircular()) {
                // Is there any data from the previous fragment that needs to be processed first?
                //NOTE: There is an assumption that if there is any data left from a previous fragment that this and the current fragment will be contiguous in memory
                if (tc.m_preprocessContext.m_block.data != NULL) {
                    if (newBlock.m_block.data == tc.m_preprocessContext.m_block.data + tc.m_preprocessContext.m_block.dataByteCount) {
                        newBlock.m_block.data = tc.m_preprocessContext.m_block.data;
                        newBlock.m_block.dataByteCount += tc.m_preprocessContext.m_block.dataByteCount;
                        // IV should be from old portion
                        newBlock.m_preProcessingInfo.clone(tc.m_preprocessContext.m_preProcessingInfo);
                    } else {
                        tc.m_pendingPreprocessCalls.push_back(tc.m_preprocessContext);
                    }
                    tc.m_preprocessContext = PreprocessContext(newBlock.m_pool);
                }
                unsigned int minStep = static_cast<unsigned int>(m_sessionConfig._decrypt._blockSizeMin);
                // If the minimum block size is not a multiple of the step size, increase it so that it is.
                if (minStep % m_sessionConfig._decrypt._blockSizeStep != 0) {
                    minStep = static_cast<unsigned int>(minStep + (m_sessionConfig._decrypt._blockSizeStep - (minStep % m_sessionConfig._decrypt._blockSizeStep)));
                }

                if (newBlock.m_block.dataByteCount < minStep) {
                    // Needs to be aggregated with the next fragment
                    tc.m_preprocessContext = newBlock;
                } else {
                    tc.m_pendingPreprocessCalls.push_back(newBlock);
                    unsigned int trimSize = 0;
                    do {
                        trimSize = 0;
                        if (tc.m_pendingPreprocessCalls.back().m_block.dataByteCount > m_sessionConfig._decrypt._blockSizeMax) {
                            trimSize = static_cast<unsigned int>(tc.m_pendingPreprocessCalls.back().m_block.dataByteCount - m_sessionConfig._decrypt._blockSizeMax);
                        }
                        if ((tc.m_pendingPreprocessCalls.back().m_block.dataByteCount - trimSize) % minStep != 0) {
                            trimSize = static_cast<unsigned int>(trimSize + (tc.m_pendingPreprocessCalls.back().m_block.dataByteCount - trimSize) % minStep);
                        }
                        PreprocessContext p = trimForPreprocess(tc, trimSize);
                        if (p.m_block.dataByteCount >= minStep) {
                            tc.m_pendingPreprocessCalls.push_back(p);
                        } else if (p.m_block.dataByteCount != 0){
                            // Is there something left? This also needs to be aggregated with the next Fragment (of this stream type)
                            tc.m_preprocessContext = p;
                        } else {
                            //MISRA compliance
                        }
                    } while (trimSize >= minStep);
                }
            } else {
                tc.m_pendingPreprocessCalls.push_back(newBlock);
            }
        }
    }

    void HlsProtocol::preParseProcessFinal(TransferContext& tc, const Fragment& fragment, const porting::shared_ptr<CsmLicense>& csmLicense) {

        const ABR_STREAM_TYPE streamType = MemoryPoolTypeToStreamType(tc.m_pool);
        if (PerTypeState::HlsSegmentDetails::InitSegment == m_streamState[streamType].getCurrentDownload().getSegmentType()) {
            // If current segment is InitSegment, skip further processing.
            return;
        }

        if (!fragment.empty() && !m_streamState[streamType].getDecryptedSegment()) {
            const PreprocessInfo* ppi = &m_streamState[streamType].getCurrentDownload().getPreprocessInfo();
            if (ppi->getEncryptionMethod() == crypt::ENCRYPTION_METHOD_SAMPLE_AES) {
                m_encryptedNals.clear();
                if (streamType == ABR_STREAM_VIDEO) {
                    StreamAnalysisData m_streamAnalysisData;
                    bool pmtIsDiscovered = false;
                    bool pidsSet = false;
                    for (porting::vector<ABR_HTTP_TRANSFER_PIECE>::const_iterator fragmentIt = fragment.begin(); fragmentIt != fragment.end(); ++fragmentIt) {
                        if (!pmtIsDiscovered) {
                            m_streamAnalysisData.analyse(fragmentIt->data, fragmentIt->dataByteCount);
                            pmtIsDiscovered = m_streamAnalysisData.isPmtDiscovered();
                        }
                        if (!pidsSet && pmtIsDiscovered) {
                            ABR_CIRCULAR_BUFFER_ENTRY cbEntry;
                            cbEntry.p_buff = reinterpret_cast<char *>(fragmentIt->data);
                            cbEntry.buff_length = fragmentIt->dataByteCount;
                            cbEntry.p_buff_aux = NULL;
                            cbEntry.buff_aux_length = 0;
                            ContiguousBuffer cb(cbEntry);
                            const iso13818_1::PMT firstPmt(reinterpret_cast<unsigned char*>(&cb[m_streamAnalysisData.getPmtByteOffset()]));

                            abr::porting::vector<ABR_STREAM_DETAIL> streamDetails;
                            firstPmt.parsePmt(streamDetails, static_cast<int>(m_streamAnalysisData.getBytesAnalysed()));
                            abr_uint16_t videoPid = 0;
                            abr_uint16_t audioPid = 0;
                            if (!streamDetails.empty()) {
                                for (porting::vector<ABR_STREAM_DETAIL>::const_iterator streamDetailIt = streamDetails.begin(); streamDetailIt != streamDetails.end(); ++streamDetailIt) {
                                    if (streamDetailIt->_type == ABR_STREAM_VIDEO) {
                                        videoPid = streamDetailIt->_id;
                                    } else if (streamDetailIt->_type == ABR_STREAM_AUDIO) {
                                        audioPid = streamDetailIt->_id;
                                    } else {
                                        // left empty on purpose
                                    }
                                }
                            }

                            if (videoPid == 0) {
                                LOG_WARNING("Video pid not found.");
                            } else {
                                m_demux->setPids(videoPid, audioPid);
                                pidsSet = true;
                            }

                            //Divide all data into packets
                            size_t byteCount = 0;
                            //calculate integer number of packets provided (ignore partials)
                            const size_t tsPacketAligned = iso13818_1::roundDownToPacketSize(fragmentIt->dataByteCount);
                            for (; (byteCount < tsPacketAligned); byteCount += iso13818_1::TS_PACKET_SIZE) {
                                iso13818_1::TSPacket pkt(&fragmentIt->data[byteCount]);

                                if(!pkt.checkSyncByte()) {
                                    break; // Not a TS Packet!
                                }

                                unsigned short pmtPid = m_streamAnalysisData.getPmtPid();
                                unsigned short pid = pkt.getPID();
                                if (pid == pmtPid) {
                                    ABR_CIRCULAR_BUFFER_ENTRY cbEntryPmt;
                                    cbEntryPmt.p_buff = reinterpret_cast<char *>(fragmentIt->data);
                                    cbEntryPmt.buff_length = fragmentIt->dataByteCount;
                                    cbEntryPmt.p_buff_aux = NULL;
                                    cbEntryPmt.buff_aux_length = 0;
                                    ContiguousBuffer cbPmt(cbEntryPmt);
                                    iso13818_1::PMT pmt(reinterpret_cast<unsigned char*>(&cbPmt[byteCount]));
                                    if (!pmt.replaceSampleEncryptionStreamType()) {
                                        LOG_WARNING("Could not replace encryption type in the pmt.");
                                    }
                                }
                            }
                        }
                    }
                    for (porting::vector<ABR_HTTP_TRANSFER_PIECE>::const_iterator fragmentIt = fragment.begin(); fragmentIt != fragment.end(); ++fragmentIt) {
                        extractEncryptedNals(*fragmentIt);
                    }
                    for (unsigned int i = 0; i < m_encryptedNals.size(); i++) {
                        PreprocessContext ppc(tc.m_pool);
                        ppc.m_id = ppi->getStreamID();
                        ppc.m_notificator = getFragmentProgressNotifier(streamType);
                        ppc.m_preProcessingInfo.setStreamID(ppi->getStreamID());
                        ppc.m_preProcessingInfo.setEncryptionMethod(ppi->getEncryptionMethod());
                        ppc.m_preProcessingInfo.setIV(ppi->getIV());
                        ppc.m_preProcessingInfo.applySectionInfoFlag(ABR_FIRST_ENCRYPTED_SECTION);
                        ppc.m_preProcessingInfo.setKeyUri(ppi->getKeyUri());
                        // copy Key tags and license info
                        ppc.m_preProcessingInfo.cloneDrmMetadata(*ppi);

                        // The last section is marked as "last" as well so that we end the transfer - but it should not be delivered for decryption with "last" flag set because we have no encryption padding to remove.
                        if (i == m_encryptedNals.size() -1) {
                            ppc.m_preProcessingInfo.applySectionInfoFlag(ABR_LAST_ENCRYPTED_SECTION);
                            ppc.m_preProcessingInfo.getPartialData().set(16, ByteRange()); // as PartialData is available, the flag will be removed just before making the preprocessing call
                        }
                        tc.m_pendingPreprocessCalls.push_back(ppc);
                    }
                } else { // must be sample-encrypted audio?
                }
            }
        }
        if(!tc.m_pendingPreprocessCalls.empty() && !m_streamState[streamType].getDecryptedSegment()) {
            m_streamState[streamType].setDecryptedSegment(true);
        }
    }


    unsigned long HlsProtocol::assembleEncryptedBuffer(unsigned char* intermediateBuffer, const unsigned int bufLen, encryptedPortions* portions) {
        portions->clear();

        unsigned int decryptBufferOffset = 0;

        if (!m_encryptedNals.empty()) {
            ENCRYPTED_NAL* firstEncryptedNal = NULL;

            for (unsigned int i = 0; i < m_encryptedNals.size() && firstEncryptedNal == NULL; i++) {
                if (!m_encryptedNals.at(i)._decrypted) { // This nal has not yet been processed
                    firstEncryptedNal = &m_encryptedNals.at(i);
                }
            }

            if (firstEncryptedNal != NULL) {
                unsigned int nalLength = 1; // H264PictureFinder calculates nal length without nalTypeByte, so starting with 1 here.
                for (unsigned int i = 0; i < firstEncryptedNal->_dataCount; i++) {
                    nalLength += static_cast<unsigned int>(firstEncryptedNal->_data[i]._dataLength);
                }
                if (nalLength > 48) {
                    removeEmulationPreventionByte(firstEncryptedNal, intermediateBuffer, bufLen);

                    abr::ScatterCursor cursor;
                    for (unsigned int i = 0; i < firstEncryptedNal->_dataCount; i++) {
                        cursor.addBuffer(firstEncryptedNal->_data[i]._data, firstEncryptedNal->_data[i]._dataLength);
                    }

                    unsigned int payloadPortionOffset = 31; // We need to skip the first 31 bytes (unencrypted_leader).
                    if (cursor.getRemainingBytes() > payloadPortionOffset + encryptedBlockSize) {
                        cursor.move(payloadPortionOffset);
                        bool bufferTooShort = false;

                        while (cursor.getRemainingBytes() >= encryptedBlockSize && !bufferTooShort) {
                            if ( (bufLen - decryptBufferOffset) < encryptedBlockSize) {
                                bufferTooShort = true;
                                LOG_ERROR("The buffer provided for decryption is not big enough.");
                            } else { // copy the next 16 bytes, this is the encrypted portion
                                unsigned int copiedLength = 0;
                                unsigned int thisPortionLength = 0;
                                unsigned int cursorOffset = static_cast<unsigned int>(cursor.getIndex());

                                unsigned int j = 0;
                                unsigned int i = 0;

                                while (copiedLength < encryptedBlockSize && j < firstEncryptedNal->_dataCount) {
                                    for ( ; j < firstEncryptedNal->_dataCount && i < cursorOffset; j++) {
                                        if (i + firstEncryptedNal->_data[j]._dataLength <= cursorOffset) {
                                            i += static_cast<unsigned int>(firstEncryptedNal->_data[j]._dataLength);
                                        } else {
                                            break;
                                        }
                                    }

                                    ENCRYPTED_PORTION encryptedPortion;

                                    encryptedPortion._data = &firstEncryptedNal->_data[j]._data[cursorOffset - i];

                                    thisPortionLength = porting::min(static_cast<unsigned int>(firstEncryptedNal->_data[j]._dataLength - (cursorOffset - i)), encryptedBlockSize - copiedLength);
                                    encryptedPortion._dataLength = thisPortionLength;
                                    copiedLength += thisPortionLength;

                                    portions->push_back(encryptedPortion);

                                    for (unsigned int k = 0; k < thisPortionLength; k++, decryptBufferOffset++) {
                                        intermediateBuffer[decryptBufferOffset] = cursor.get8();
                                        cursorOffset++;
                                    }
                                }

                                if (cursor.getRemainingBytes() <= 144) { // there will be no more encrypted data in this NAL
                                    break;
                                } else {
                                    cursor.move(porting::min(144, static_cast<int>(cursor.getRemainingBytes())));
                                }
                            }
                        }
                        firstEncryptedNal->_decrypted = true; // Mark this nal as processed
                    } else {
                        LOG_WARNING("The NAL in the encrypted NAL queue is too short and not encrypted.");
                    }
                } else {
                    LOG_WARNING("The NAL in the encrypted NAL queue is not encrypted.");
                }
            } else {
                LOG_WARNING("No NALs in the encrypted NAL queue. Cannot assemble buffer.");
            }
        } else {
            LOG_WARNING("No unprocessed NALs in the encrypted NAL queue. Cannot assemble buffer.");
        }

        return decryptBufferOffset;
    }

    void HlsProtocol::prepareDecryptBuffer(PreprocessContext& ppc) {
        if (ppc.m_preProcessingInfo.getEncryptionMethod() == crypt::ENCRYPTION_METHOD_SAMPLE_AES) {
            LOG_MESSAGE("Preparing to decrypt sample encrypted content.");
            const ABR_STREAM_TYPE streamType = MemoryPoolTypeToStreamType(ppc.m_pool);
            unsigned char* decryptBufferStart = 0;
            unsigned long bytesAdded = 0;
            if (streamType == ABR_STREAM_VIDEO) {
                decryptBufferStart = m_videoDecryptBuffer;
                bytesAdded = assembleEncryptedBuffer(decryptBufferStart, m_decryptVideoBufferSize, &m_encryptedPortionsVideo);
            } else {
                // Must be audio stream (safe assumption for now, right?)
                decryptBufferStart = m_audioDecryptBuffer;
                bytesAdded = assembleEncryptedBuffer(decryptBufferStart, m_decryptAudioBufferSize, &m_encryptedPortionsAudio);
            }
            if (bytesAdded > 0) {
                ppc.m_block.data = decryptBufferStart;
            }
            ppc.m_block.dataByteCount = bytesAdded; // regardless of success, set the length, i.e. zero if failed.
        }
    }

    void HlsProtocol::replaceBuffer(PreprocessContext& ppc) {
        if (ppc.m_pool == VideoMemoryPool) {
            unsigned int bufferOffset = 0;
            for (porting::vector<ENCRYPTED_PORTION>::const_iterator portionIt = m_encryptedPortionsVideo.begin(); portionIt != m_encryptedPortionsVideo.end(); ++portionIt) {
                for (unsigned int j = 0; j < portionIt->_dataLength && bufferOffset < m_decryptVideoBufferSize; j++) {
                    portionIt->_data[j] = m_videoDecryptBuffer[bufferOffset];
                    bufferOffset++;
                }
            }
            m_encryptedPortionsVideo.clear();
        } else { // FIXME: add audio here
        }
    }

    PreprocessContext HlsProtocol::trimForPreprocess(TransferContext& context, int trimSize) {
        // we need to split this into multiple preprocess portions.
        PreprocessContext p(context.m_pendingPreprocessCalls.back());
        ABR_HTTP_TRANSFER_PIECE& origDataBlock = context.m_pendingPreprocessCalls.back().m_block;
        origDataBlock.dataByteCount -= trimSize;

        if(origDataBlock.dataByteCount >= abr::crypt::AES_128_CYPHER_BLOCK_LENGTH) {
            const unsigned long offsetFromEnd = (origDataBlock.dataByteCount - abr::crypt::AES_128_CYPHER_BLOCK_LENGTH);
            p.m_preProcessingInfo.setIV(origDataBlock.data + offsetFromEnd, abr::crypt::AES_128_CYPHER_BLOCK_LENGTH);
        } else {
            LOG_ERROR("Not enough data to get IV for next fragment");
        }
        // update sectionInfo flags
        if (context.m_pendingPreprocessCalls.back().m_preProcessingInfo.isLastEncryptedSection()) {
            if (context.m_pendingPreprocessCalls.back().m_preProcessingInfo.isFirstEncryptedSection()) {
                // splitting combined FIRST | LAST block
                // clear all flags
                context.m_pendingPreprocessCalls.back().m_preProcessingInfo.applySectionInfoFlag(ABR_CLEAR_FLAGS_ENCRYPTED_SECTION);
                p.m_preProcessingInfo.applySectionInfoFlag(ABR_CLEAR_FLAGS_ENCRYPTED_SECTION);
                // previous block is first, current block is last
                context.m_pendingPreprocessCalls.back().m_preProcessingInfo.applySectionInfoFlag(ABR_FIRST_ENCRYPTED_SECTION);
                p.m_preProcessingInfo.applySectionInfoFlag(ABR_LAST_ENCRYPTED_SECTION);
            } else {
                // splitting LAST block
                // previous becomes MIDDLE
                context.m_pendingPreprocessCalls.back().m_preProcessingInfo.applySectionInfoFlag(ABR_MIDDLE_ENCRYPTED_SECTION);
            }
        } else {
            // splitting FIRST or MIDDLE block
            // current becomes MIDDLE
            p.m_preProcessingInfo.applySectionInfoFlag(ABR_MIDDLE_ENCRYPTED_SECTION);
        }

        p.m_block.data += origDataBlock.dataByteCount;
        p.m_block.dataByteCount = trimSize;
        return p;
    }

    /*
     *-------------------------------------------------------------------------
     *  In order to take account of fractional Iframe durations that are skipped
     *  for each Iframe delivered we need to round away from zero
     *  if segmentLengthMs > 0
     *  skip = ceil(abs(TrickSpeed))/(segmentLengthMs*m_maxIframetoDeliver)
     *  i.e.
     *  TrickSpeed = 2000, segmentLengthMs = 1001, m_maxIframetoDeliver = 2
     *  skip = (2000)/(1001*2)=>(2000/2002)=> 1 (rounded up)
     *-------------------------------------------------------------------------
     *  TrickSpeed = 4000, segmentLengthMs = 502, m_maxIframetoDeliver = 2
     *  skip = (4000)/(502*2)=>(4000/1004)=> 4 (rounded up)
     *-------------------------------------------------------------------------
     *  TrickSpeed = 4000, segmentLengthMs = 1502, m_maxIframetoDeliver = 1
     *  skip = (4000)/(1502*1)=>(4000/1502)=> 3 (rounded up)
     *-------------------------------------------------------------------------
     */
    int HlsProtocol::getIframeSkipPositionWhileTrickPlay() {
        int iframeSkipValue = 0;
        if (isTrickModeActive()) {
            const DurationMs segmentLengthMs = m_fileParser->getSegmentLengthMs(m_currentPlaylists[ABR_STREAM_VIDEO]);

            LOG_MESSAGE("segmentLengthMs= " + porting::lexical_cast<porting::string>(segmentLengthMs) +
                        " trickspeed= " + porting::lexical_cast<porting::string>(m_currentTrickModeState.m_trickModeSpeedDirection) +
                        " m_maxIframetoDeliver= " + porting::lexical_cast<porting::string>(m_maxIframetoDeliver));

            if ((m_maxIframetoDeliver > 0) && (segmentLengthMs > 0)) {
                iframeSkipValue  = static_cast<int>(abs(m_currentTrickModeState.m_trickModeSpeedDirection) / (m_maxIframetoDeliver*segmentLengthMs));

                if ( (abs(m_currentTrickModeState.m_trickModeSpeedDirection) % (m_maxIframetoDeliver*segmentLengthMs)) != 0) {
                    // not exact multiple, so division rounded down, add 1 to round up
                    iframeSkipValue   += 1;
                }
            }

            LOG_MESSAGE("iframeSkipValue= " + porting::lexical_cast<porting::string>(iframeSkipValue));
        }
        return iframeSkipValue;
    }

    void HlsProtocol::removeEmulationPreventionByte(ENCRYPTED_NAL* nal, unsigned char* buffer, const unsigned int bufLen) {
        if (nal->_dataCount > 0) {
            unsigned char prev1 = 0xFF;
            unsigned char prev2 = 0xFF;
            unsigned char prev3 = 0xFF;
            unsigned char current = 0xFF;
            unsigned int bufCounter = 0;
            unsigned int paddingCounter = 0;
            bool bufferTooSmall = false;

            for (unsigned int i = 0; i < nal->_dataCount; i++) {
                for (unsigned int j = 0; j < nal->_data[i]._dataLength && !bufferTooSmall; j++) {
                    current = nal->_data[i]._data[j];
                    if (prev1 == 0x00 && prev2 == 0x00 && prev3 == 0x03 && current <= 0x03) {
                        if (bufCounter > 0) {
                            bufCounter--;
                            paddingCounter++;
                        }
                    }
                    buffer[bufCounter] = current;
                    if (bufCounter + 1 < bufLen) {
                        bufCounter++;
                    } else {
                        bufferTooSmall = true;
                    }
                    prev1 = prev2;
                    prev2 = prev3;
                    prev3 = current;
                }
            }

            if (bufferTooSmall) {
                LOG_MESSAGE("The buffer passed for emulation prevention removal is too small. Nothing was done.");
            } else {
                for (unsigned int i = 0; i < paddingCounter && !bufferTooSmall; i++) {
                    buffer[bufCounter] = 0x00;
                    if (bufCounter + 1 < bufLen) {
                        bufCounter++;
                    } else {
                        bufferTooSmall = true;
                    }
                }

                unsigned int copyCounter = 0;
                for (unsigned int i = 0; i < nal->_dataCount; i++) {
                    for (unsigned int j = 0; j < nal->_data[i]._dataLength && copyCounter <= bufCounter; j++) {
                        nal->_data[i]._data[j] = buffer[copyCounter];
                        copyCounter++;
                    }
                }
            }
        } else {
            LOG_MESSAGE("Empty nal was passed for emulation prevention removal. Nothing was done.");
        }
    }

    void HlsProtocol::dispatchFrame(const HttpHandleWrapper::Ptr& handle, const AbsoluteTimeValue arrivedTime) {
        // If we've not yet delivered an Iframe after our speed change / positioning then we will set the
        // delivery marker to be near the arrived time that we don't calculate ridiculous delay offsets
        if ((m_iframeDeliveryMarker == 0) && (arrivedTime >= static_cast<AbsoluteTimeValue>(m_minDelayBetweenIframesMs))) {
            m_iframeDeliveryMarker = arrivedTime - m_minDelayBetweenIframesMs;
        }
        // Check if we still think we should dispatch a frame
        const int speed = abs(m_currentTrickModeState.m_trickModeSpeedDirection);
        DurationMs elapsedTimeMs = arrivedTime - m_iframeDeliveryMarker;
        DurationMs progressMadeMs = elapsedTimeMs * (speed/1000);
        if (elapsedTimeMs >= m_minDelayBetweenIframesMs && !m_iframeHolder.empty()) {
            porting::shared_ptr<DownloadableSegment> segPtr = m_iframeHolder.front();
            DurationMs duration = 0;
            segPtr->getSegmentDurationMs(duration);
            // Take into account any skipped frames as well
            duration *= segPtr->getIframeSkipCountWhileTrickPlay();
            // We want to avoid delivering more Iframes than our capped maximum per
            // second so we may want to drop one (or more) Iframe if the next is a better fit
            // for where we should be...

            // If this Iframe is earlier than progressMadeMs, check what the difference is.
            if (duration < progressMadeMs) {
                porting::list<porting::shared_ptr<DownloadableSegment> >::iterator bestFitSeg = m_iframeHolder.begin();

                DurationMs early = ((progressMadeMs - duration)*1000)/speed;
                DurationMs bestFitDuration = duration;

                // Iterate through the iframes to find the closest one to progressMadeMs - need to skip over the
                // front of the list of course since we've already taken that duration into account.
                porting::list<porting::shared_ptr<DownloadableSegment> >::iterator iframeHolder_it = m_iframeHolder.begin();
                iframeHolder_it++;
                for ( ;
                        iframeHolder_it != m_iframeHolder.end();
                        iframeHolder_it++) {
                    segPtr = *iframeHolder_it;
                    DurationMs tmp;
                    segPtr->getSegmentDurationMs(tmp);
                    duration += (tmp * segPtr->getIframeSkipCountWhileTrickPlay());
                    if (duration < progressMadeMs) {
                        // Still early, but less early so we'll choose this Iframe
                        early = ((progressMadeMs - duration)*1000)/speed;
                        bestFitDuration = duration;
                        bestFitSeg = iframeHolder_it;
                    } else {
                        // Passed progressMadeMs so we can stop iterating now - if this
                        // segment is nearer we will choose it
                        if (early > ((duration - progressMadeMs)*1000)/speed)
                        {
                            bestFitDuration = duration;
                            bestFitSeg = iframeHolder_it;
                        }
                        break;
                    }
                }

                // If we've chosen a different segment as being the best fit we need to
                // erase our iframes up to that point.
                if (bestFitSeg != m_iframeHolder.begin()) {
                    m_iframeHolder.erase(m_iframeHolder.begin(), bestFitSeg);
                }
                duration = bestFitDuration;
            }
            DurationMs extra = 0;
            if (duration != progressMadeMs) {
                extra = ((duration - progressMadeMs)*1000)/speed;
                LOG_MESSAGE("Delivering " + porting::lexical_cast<porting::string>(duration) + "ms of I-frames after "
                + porting::lexical_cast<porting::string>(elapsedTimeMs) + "ms elapsed "
                + porting::lexical_cast<porting::string>(extra) + "ms adjustment made");
            }

            m_iframeDeliveryMarker = arrivedTime + extra;
            porting::shared_ptr<DownloadableSegment> downloadableSegment = m_iframeHolder.front();
            if(m_streamState[ABR_STREAM_VIDEO].isFirstIframe()) {
                downloadableSegment->setIsFirst();
            }
            m_streamState[ABR_STREAM_VIDEO].setFirstIframe(false);

            porting::shared_ptr<Chunk> chunk(
                new Chunk(downloadableSegment,
                Chunk::VIDEO_IFRAME,
                Chunk::REQUIRES_PACING,
                *m_iframeHolder.front()->getBuffer(),
                NULL,
                0,
                1000000));
            chunk->split();
            m_deliveryQueue.publish(chunk);
            m_iframeHolder.pop_front();
        } else if (m_state.isStreaming() && isTrickModeActive() && !m_iframeHolder.empty()) {
            //Not ready to dispatch yet, create a deferred event until the right time
            porting::shared_ptr<EDispatchFrame> dispatchEvent(new EDispatchFrame(handle));
            m_eventQueue.queueDelayedEvent(m_minDelayBetweenIframesMs - elapsedTimeMs, dispatchEvent);
        }

        if (m_iframeHolder.empty()) {
            postEndOfStreamIfAtEnd();
        }
    }
    iso13818_1::PCR HlsProtocol::findFlowTransitionPoint(const Fragment& fragment){
        iso13818_1::PCR        video_pts;
        iso13818_1::PCR        audio_pts;
        iso13818_1::PCR        avGap;

        LOG_LOW("Number of Fragment pieces=" + porting::lexical_cast<porting::string>(fragment.size()));

        //This is a trivial search assuming that there is a single video PID.
        //It doesn't search the PSI but just searches for the correct streamType
        //in the PES header stream ID.
        if(fragment.size() > 0){
            if(fragment[0].data != NULL) {
                const unsigned long maxLength = iso13818_1::roundDownToPacketSize(fragment[0].dataByteCount);
                if(maxLength > 0 && maxLength <= fragment[0].dataByteCount) {
                    for(unsigned long x = 0; x < maxLength && (!video_pts.isValid() || !audio_pts.isValid()); x += iso13818_1::TS_PACKET_SIZE) {
                        const iso13818_1::TSPacket p(fragment[0].data + x);
                        unsigned short len = 0;
                        unsigned char stream_Type = 0;
                        iso13818_1::PCR pts;
                        if(!p.checkSyncByte()) {
                            LOG_LOW("TsSegment has bad sync byte, can't find flow transition point");
                            break;
                        }
                        if(p.parsePesHeader(&len, &stream_Type, &pts))
                        {
                            if(stream_Type == iso13818_1::STREAM_TYPE_VIDEO && pts.isValid()) {
                                //adjust the position by the same offset as the correction from the originalPcr
                                video_pts = pts ;
                                LOG_LOW("video packet");
                            }
                            else if(stream_Type == iso13818_1::STREAM_TYPE_AUDIO && pts.isValid()) {
                                //adjust the position by the same offset as the correction from the originalPcr
                                audio_pts = pts ;
                                LOG_LOW("Audio packet");
                            }
                        }
                    }
                }
                else {
                    LOG_LOW("TsSegment has bad length " + porting::lexical_cast<porting::string>(fragment[0].dataByteCount) + ", not a multiple of " + porting::lexical_cast<porting::string>(iso13818_1::TS_PACKET_SIZE));
                }
            }
        }
        if(video_pts.isValid() && audio_pts.isValid()){
            avGap = (audio_pts > video_pts)?(audio_pts - video_pts) : (video_pts - audio_pts);
            LOG_LOW("avGap= " + porting::lexical_cast<porting::string>(avGap.toMilliseconds()) + " ms of data");
        }

        if ((fragment.size() > 1)&&(!avGap.isValid())){
            if(fragment[1].data != NULL) {
                const unsigned long maxLength = iso13818_1::roundDownToPacketSize(fragment[1].dataByteCount);
                if(maxLength > 0 && maxLength <= fragment[1].dataByteCount) {
                    for(unsigned long x = 0; x < maxLength && (!video_pts.isValid() || !audio_pts.isValid()); x += iso13818_1::TS_PACKET_SIZE) {
                        const iso13818_1::TSPacket p(fragment[1].data + x);
                        unsigned short len = 0;
                        unsigned char stream_Type = 0;
                        iso13818_1::PCR pts;
                        if(!p.checkSyncByte()) {
                            LOG_LOW("TsSegment has bad sync byte, can't find flow transition point");
                            break;
                        }
                        if(p.parsePesHeader(&len, &stream_Type, &pts))
                        {
                            if(stream_Type == iso13818_1::STREAM_TYPE_VIDEO && pts.isValid()) {
                                //adjust the position by the same offset as the correction from the originalPcr
                                video_pts = pts ;
                                LOG_LOW("video packet");
                            }
                            else if(stream_Type == iso13818_1::STREAM_TYPE_AUDIO && pts.isValid()) {
                                //adjust the position by the same offset as the correction from the originalPcr
                                audio_pts = pts ;
                                LOG_LOW("Audio packet");
                            }
                        }
                    }
                } else {
                    LOG_LOW("TsSegment has bad length " + porting::lexical_cast<porting::string>(fragment[1].dataByteCount) + ", not a multiple of " + porting::lexical_cast<porting::string>(iso13818_1::TS_PACKET_SIZE));
                }
                if(video_pts.isValid() && audio_pts.isValid()){
                    avGap = (audio_pts > video_pts)?(audio_pts - video_pts) : (video_pts - audio_pts);
                    LOG_LOW("avGap= " + porting::lexical_cast<porting::string>(avGap.toMilliseconds()) + " ms of data");
                }
            }
        }
        return avGap;
    }

    void HlsProtocol::setLastSubchannelTriedToDownload(porting::vector<ABR_SUBCHANNEL_DETAIL>& subchannelDetails) {

        for (size_t i = 0; i < subchannelDetails.size(); ++i) {
            subchannelDetails[i]._canBeSelected = USE_SUBCHANNEL;

            if (subchannelDetails[i]._bitrateBps == static_cast<unsigned long>(m_bitrateOfLastVideoSegmentTriedToDownload)) {
                subchannelDetails[i]._canBeSelected = CURRENT_SUBCHANNEL;
            }
        }
    }

    void HlsProtocol::findRetuneType() {
        DurationMs livePosition = 0;
        if (isDynamicallyUpdating() && m_fileParser->getLivePosition(m_currentPlaylists[ABR_STREAM_VIDEO], livePosition, m_bandwidthPolicy)) {
            setRetuneType(livePosition);
        }
    }

    void HlsProtocol::notifyHostIfPlaylistGoesBackwards(const ABR_STREAM_TYPE streamType, const porting::string& label) {
        UtcTimeInstant start;
        UtcTimeInstant end;
        m_fileParser->getUtcSegmentRange(start, end, m_currentPlaylists[ABR_STREAM_VIDEO]);
        UtcTimeInstant currentSegmentTime = m_streamState[streamType].getCurrentDownload().getUtcAsEpochMs();
        if(end.isValid() && currentSegmentTime.isValid() && end < currentSegmentTime) {
            m_streamState[streamType].setLastPlaylistGoesBackwards(true);
            if(ABR_SESSION_TYPE_NRTRECORDING == m_sessionConfig._sessionType) {
                m_fileParser->ignoreLastPlaylist(true); // in non NRT case, last playlist is ignored anyway
            }
            if(m_sessionConfig._sessionType != ABR_SESSION_TYPE_NRTRECORDING && m_fallenOffPlaylist) {
                m_streamState[streamType].setReloadRetryCountForNonNRT(+m_streamState[streamType].getReloadRetryCountForNonNRT() + 1);
            }
            porting::auto_ptr<ABR_DOWNLOADED_INDEXING_STATUS> downloadStatus(new ABR_DOWNLOADED_INDEXING_STATUS);
            populateDownloadStatus(downloadStatus, 200, streamType, ABR_ASYNC_RESULT_COMPLETE, currentSegmentTime, start, end, -1, -1, -1);
            RETRIEVAL_ERROR_ACTION retry = m_callbacks.handleIndexingRetrievalErrorEx(ABR_STATUS_PLAYLIST_LAST_SEGMENT_PDT_REGRESSION, downloadStatus.get());
            // act on the response the handleContentRetrievalErrorEx callback if it has been set by the host system.
            if (retry != ABR_RETRIEVAL_ERROR_CALLBACK_UNSET) {
                // m_callbacks.handleStatusNotification(ABR_STATUS_BACKWARDS_PLAYLIST); // Do we need this?
                switch (retry)
                {
                case ABR_RETRY:
                    LOG_MILESTONE("Playlist goes backwards and application requested retry.");
                    break;
                case ABR_DONT_RETRY:
                default:
                    LOG_MILESTONE("Playlist goes backwards and application didn't request retry. Waiting for channel change or seek.");
                    // go to SeekableIdle state
                    m_slot.deliverEnd(m_deliveryQueue);
                    m_callbacks.goToIdleState(true, false);
                    m_state.cancelStarting();
                    break;
                }
            }
        } else {
            m_streamState[streamType].setLastPlaylistGoesBackwards(false);
            if(m_sessionConfig._sessionType != ABR_SESSION_TYPE_NRTRECORDING) {
                m_streamState[streamType].setReloadRetryCountForNonNRT(0);
            } else {
                m_fileParser->ignoreLastPlaylist(false); // in non NRT case, last playlist is ignored anyway
            }
        }
    }

    iso13818_1::PCR HlsProtocol::getPtsValue(MemoryPoolType pool, const unsigned char* dataBlock, size_t dataLen, iso13818_1::PCR& firstPTS, porting::vector<ABR_STREAM_DETAIL> &streamDetails, const bool isVod) {
        unsigned char* l_dataBlock = const_cast<unsigned char*>(dataBlock);
        PerTypeState& state = m_streamState[MemoryPoolTypeToStreamType(pool)];

        // If we're downloading a byte range from the Uri then we may have downloaded
        // more data than specified in the manifest file in order to fetch IV data so
        // we need to take account of that here (removing it from the Uri details) in
        // order to be able to correctly parse the TS packet
        ByteRangeUri uri = state.getCurrentDownload().getUriDetails();
        if (isTrickModeActive()) {
            if (state.getCurrentDownload().getPreprocessInfo().getEncryptionMethod() == crypt::ENCRYPTION_METHOD_AES_128) {

                PartialData& partialData(state.getCurrentDownload().getPreprocessInfo().getPartialData());

                // Adjust the dataBlock to remove the padding at the front
                l_dataBlock += partialData.getPadding().getFront();
                // Adjust the length to remove front and rear padding
                dataLen -= (partialData.getPadding().getFront() + partialData.getPadding().getRear());
            }
        }


        return ProtocolCommon::getPtsValue(pool, l_dataBlock, dataLen, firstPTS, streamDetails, isVod);
    }

}// namespace abr // LCOV_EXCL_LINE

#endif

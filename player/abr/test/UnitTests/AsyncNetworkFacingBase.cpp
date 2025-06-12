/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "GtestHelper.h"
#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include "AsyncNetworkFacingBase.h"
#include "AsyncNetworkFacingTestHelper.h"
#include "AsyncCallbackHelper.h"
#include "PCR.h"
#include "ContentActions.h"
#include "ContentState.h"

namespace abr {
    namespace test {

        void logClockTick(AbsoluteTimeValue now) {
             if(now % 1000 == 0) {
                 LOG_MILESTONE("Clock reached " + abr::porting::lexical_cast<abr::porting::string>(now));
             }
        }
        void nullClockTick(AbsoluteTimeValue now) {
            // alternative to logClockTick that does nothing
        }

        AsyncNetworkFacingBase::AsyncNetworkFacingBase(ISessionData& sessionData, EventExecutor& eventExecutor)
            : m_session(sessionData.getSession())
            , m_callbackBridge(m_abrCallbacks, eventExecutor)
            , m_executor(eventExecutor)
            , m_deliveryClock(eventExecutor)
            , m_bandwidthPolicy(eventExecutor, m_deliveryClock, *sessionData.getSessionConfig(), m_abrCallbacks)
            , m_deliveryQueue(m_bandwidthPolicy, m_abrCallbacks, m_abrCallbacks)
            , m_chunkSegmenter(iso13818_1::PCR(0))
            , m_auSegmenter(iso13818_1::PCR(0))
            , m_activeSegmenter(NULL)
            , m_director(sessionData, m_deliveryQueue, *this, m_bandwidthPolicy, m_bandwidthPolicy, m_callbackBridge)
            , m_onTick(nullClockTick)
        {
            SessionLogGuard logGuard(m_session);
            m_bandwidthPolicy.setIsUnpaced(true);
            m_deliveryQueue.setDeliveryPositionStorageInterface(m_callbackBridge.getDeliveryPositionStorageInterface());

            m_auSegmenter.setDemuxType(::abr::deliverer::demux::ChunkTsDemux::CHUNK_PES_DEMUX);

            using namespace ::testing;
            // End-of-Data calback ends the test
            ON_CALL(m_abrCallbacks, handleEndOfData())
                .WillByDefault(Invoke(this, &AsyncNetworkFacingBase::markTestComplete));
            // Concreate implementation of these callbacks to handle PTS syncing
            ON_CALL(m_abrCallbacks, refreshSubchannelsCallback(_,_,_))
                .WillByDefault(Invoke(this, &AsyncNetworkFacingBase::refreshSubchannelsCallback));
            ON_CALL(m_abrCallbacks, refreshStreamsCallback(_,_))
                .WillByDefault(Invoke(this, &AsyncNetworkFacingBase::refreshStreamsCallback));
            ON_CALL(m_abrCallbacks, preProcessAsync(_,_,_,_,_,_))
                .WillByDefault(Invoke(this, &AsyncNetworkFacingBase::preProcessAsync));
        }
        AsyncNetworkFacingBase::~AsyncNetworkFacingBase() {
        }

        void AsyncNetworkFacingBase::SetUp(HttpAsyncDownloadClient& client) {
            SessionLogGuard logGuard(m_session);
            LOG_MILESTONE("Session SetUp");
            // Setup fake http links
            m_director.linkHttpHandleToPool(abr::HttpHandleWrapper::create(client, VideoMemoryPool, 1, 0), VideoMemoryPool);
            m_director.linkHttpHandleToPool(abr::HttpHandleWrapper::create(client, AudioMemoryPool, 1, 0), AudioMemoryPool);
            m_director.linkHttpHandleToPool(abr::HttpHandleWrapper::create(client, SubtitleMemoryPool, 1, 0), SubtitleMemoryPool);
        }
        void AsyncNetworkFacingBase::TearDown(EventExecutor& eventExecutor) {
            SessionLogGuard logGuard(m_session);
            LOG_MILESTONE("Session TearDown");
            // Ensure state machine is shut down
            {
                abr::porting::shared_ptr<abr::ExGracefulStop> stop = abr::ExGracefulStop::makeShutdownRequest(m_abrCallbacks);
                handleEvent(*stop);
                eventExecutor.executeEvents();
            }
            // Run simulation on a bit to allow the stop request to terminate any in-progress downloads and clean up.
            // After switching to shutdown state we must allow the final graceful stop to complete.
            DurationMs shutdownTimeout = 1000;
            while (!m_director.getState()->isShutdownComplete()) {
                eventExecutor.step();
                eventExecutor.executeEvents();
                if (--shutdownTimeout <= 0) {
                    // shouldn't take more than 1 second to stop
                    LOG_ERROR("Shutdown took too long to process");
                    break;
                }
            }
            // discard any remaining events
            if (eventExecutor.flushEvents()) {
                LOG_ERROR("Some queued events discarded at end of test");
            }

            m_director.linkHttpHandleToPool(abr::HttpHandleWrapper::Ptr(), VideoMemoryPool);
            m_director.linkHttpHandleToPool(abr::HttpHandleWrapper::Ptr(), AudioMemoryPool);
            m_director.linkHttpHandleToPool(abr::HttpHandleWrapper::Ptr(), SubtitleMemoryPool);
        }

        void AsyncNetworkFacingBase::SetTestAssetType(AssetType type) {
            SessionLogGuard logGuard(m_session);
            switch(type)
            {
            case HLS:
                m_activeSegmenter = &m_chunkSegmenter;
                break;
            case DASH:
                m_activeSegmenter = &m_auSegmenter;
                break;
            default:
                LOG_ERROR("Unknown asset type");
                break;
            }
        }

        void AsyncNetworkFacingBase::SetDeliveryQueueFirstChunkValidation(bool enabled) {
            m_deliveryQueue.enableValidationOfFirstChunk(enabled);
        }

        void AsyncNetworkFacingBase::beforeRun() {
            SessionLogGuard logGuard(m_session);
            ASSERT_NE(m_activeSegmenter, static_cast<ChunkSegmenter*>(NULL));
            ASSERT_FALSE(HasFatalFailure());
            ASSERT_FALSE(m_testComplete);
            m_backgroundThread.start();
            LOG_MILESTONE("Starting Test Run");
        }

        void AsyncNetworkFacingBase::afterRun() {
            SessionLogGuard logGuard(m_session);
            EXPECT_TRUE(m_testComplete);
            m_backgroundThread.shutdown();

            // Any expectations that fail after we have completed the test can be ignored
            ::testing::Mock::VerifyAndClearExpectations(&m_abrCallbacks);
        }

        void AsyncNetworkFacingBase::markTestComplete() {
            SessionLogGuard logGuard(m_session);
            LOG_MILESTONE("Marking Test as Complete");
            m_testComplete = true;
        }

        bool AsyncNetworkFacingBase::reachedEndOfStream() {
            SessionLogGuard logGuard(m_session);
            return m_deliveryQueue.reachedEndOfStream();
        }

        void AsyncNetworkFacingBase::doTriggerEvent() {
            LOG_MILESTONE("Calling the next trigger by call event");
            m_executor.executeNextCallEvent();
        }

        void AsyncNetworkFacingBase::step(const AbsoluteTimeValue now, MockTestCallbacks& mockTestCallbacks) {
            SessionLogGuard logGuard(m_session);
            if (m_deliveryMode == ABR_DELIVERY_MODE_DELIVERING) {
                if (now % 100 == 0) {
                    // every 100 milliseconds, reduce buffer by 100 ms
                    m_deliveryQueue.updateBufferLevel(-100);
                }
            }
            if(now % 150 == 0) {
                // every 150 milliseconds, ingest any queued chunks
                if(m_deliveryQueue.hasChunks()) {
                    m_deliveryQueue.ingestNextChunk(now, mockTestCallbacks);
                }
            }

            if(now % 1000 == 0) {
                // every second, report stats
                m_deliveryQueue.exposeStats();
                m_onTick(now);
            }
        }

        MockAbrCallbacks& AsyncNetworkFacingBase::MockCallback() {
            return m_abrCallbacks;
        }

        void AsyncNetworkFacingBase::setStreamPts(ABR_STREAM_TYPE type, ABR_PTS_90_KHZ pts) {
            SessionLogGuard logGuard(m_session);
            m_ptsProvider.setStreamPts(type, pts);
        }

        void AsyncNetworkFacingBase::setStreamSelection(ABR_STREAM_TYPE type, const std::string& language) {
            SessionLogGuard logGuard(m_session);
            m_streamSelectionLanguage.insert(type, language);
        }

        void AsyncNetworkFacingBase::handleEvent(::abr::Event& e) {
            SessionLogGuard logGuard(m_session);
            porting::auto_ptr<Action> nextTask = m_director.dispatchEvent(e);
            if(nextTask.get() != NULL) {
                (*nextTask)(&m_callbackBridge);
            }
        }

        void AsyncNetworkFacingBase::setDeliveryMode(ABR_DELIVERY_MODE mode) {
            SessionLogGuard logGuard(m_session);
            m_deliveryMode = mode;
        }

        ChunkSegmenter& AsyncNetworkFacingBase::getSplitter() { return *m_activeSegmenter; }

        void AsyncNetworkFacingBase::restoreSession(BitsPerSecond bitrate) {
            SessionLogGuard logGuard(m_session);
            LOG_MILESTONE("Restoring BandwidthPolicy Session " + porting::lexical_cast<porting::string>(bitrate));

            ABR_SERIALISE_SESSION_TYPE sessionType = ABR_SERIALISE_SESSION_TYPE_HLS;
            abr_uint32_t state = static_cast<abr_uint32_t>(ABR_SELECTION_STATE_BUFFER_FILL);

            int len = BandwidthPolicy::MIN_SERIALIZATION_BUFF_SIZE;
            char buffer[BandwidthPolicy::MIN_SERIALIZATION_BUFF_SIZE] = "";
            memcpy(buffer, &sessionType, sizeof(ABR_SERIALISE_SESSION_TYPE));
            memcpy(buffer + sizeof(ABR_SERIALISE_SESSION_TYPE), &state, sizeof(abr_uint32_t));
            memcpy(buffer + sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(abr_uint32_t), &bitrate, sizeof(BitsPerSecond));

            ABR_SERIALISE_SESSION_RETURNS res = m_bandwidthPolicy.restoreSessionStatus(buffer, &len);
            ASSERT_EQ(res, ABR_SERIALISE_SESSION_SUCCESS);
        }

        void AsyncNetworkFacingBase::refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs) {
            SessionLogGuard logGuard(m_session);
            m_ptsProvider.addStreamMapping(0, ABR_STREAM_VIDEO);
        }

        void AsyncNetworkFacingBase::refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) {
            SessionLogGuard logGuard(m_session);
            LOG_MILESTONE("Refresh streams: target audio '" + m_streamSelectionLanguage[ABR_STREAM_AUDIO]
                + "' target subtitle '" + m_streamSelectionLanguage[ABR_STREAM_SUBTITLE] + "'");
            for(int i = 0; i < noOfStreams; ++i) {
                streams[i]._isSelected = IGNORE_STREAM;
                std::string language;
                if (streams[i]._lang[0] != '\0') {
                    language = streams[i]._lang;
                }
                if (streams[i]._extendedLang != NULL && streams[i]._extendedLang[0] != '\0') {
                    language = streams[i]._extendedLang;
                }

                m_ptsProvider.addStreamMapping(streams[i]._id, streams[i]._type);

                const std::string& targetLanguage = m_streamSelectionLanguage[streams[i]._type];
                if (!targetLanguage.empty() && (language == targetLanguage)) {
                    streams[i]._isSelected = USE_STREAM;
                }
            }
        }

        int AsyncNetworkFacingBase::preProcessAsync(const ABR_PREPROCESS_INFO *const preProcessInfo,
            const unsigned char *const sourceData,
            unsigned char *const intermediateBuffer,
            unsigned char *const destinationBuffer,
            const unsigned long dataLength,
            ABR_PREPROCESS_RESULT *const result)
        {
            SessionLogGuard logGuard(m_session);
            // ChunkPreprocessor has code to defend against a null ABR_PREPROCESS_INFO pointer
            // Is that necessary here? Lets hope not
            LOG_MESSAGE("Preprocess call stream " + porting::lexical_cast<porting::string>(preProcessInfo->streamId) + " with " + EncryptionFlags::toString(static_cast<ABR_ENCRYPTION_FLAGS>(preProcessInfo->sectionInfoFlag)));
            ABR_PTS_90_KHZ pts = m_ptsProvider.getStreamPts(preProcessInfo->streamId);
            if(pts != ABR_PTS_90_KHZ_UNDEFINED) {
                porting::shared_ptr<EPreprocessComplete> event(new EPreprocessComplete);
                event->initialise(preProcessInfo, dataLength);
                event->setStatus(ABR_PREPROCESS_RESULT_SUCCESS, PREPROCESSING_SUCCESSFUL);
                event->setReferencePts(pts);

                const DurationMs delay = m_ptsProvider.getDelay();
                if(delay == 0) {
                    m_callbackBridge.queueEvent(event);
                } else {
                    m_callbackBridge.queueDelayedEvent(delay, event);
                }

                return PREPROCESSING_SUCCESSFUL;
            } else {
                return PREPROCESSING_NOT_DONE;
            }
        }

        void PreprocessPtsProvider::addStreamMapping(porting::uint16_t id, ABR_STREAM_TYPE type) {
            m_streamTypeMap[id] = type;
        }
        void PreprocessPtsProvider::setStreamPts(ABR_STREAM_TYPE type, ABR_PTS_90_KHZ pts) {
            m_streamLastPts[type] = pts;
        }

        ABR_PTS_90_KHZ PreprocessPtsProvider::getStreamPts(porting::uint16_t id) const {
            ABR_PTS_90_KHZ pts = ABR_PTS_90_KHZ_UNDEFINED;
            porting::map<porting::uint16_t, ABR_STREAM_TYPE>::const_iterator type = m_streamTypeMap.find(id);
            if(type != m_streamTypeMap.end()) {
                porting::map<ABR_STREAM_TYPE, ABR_PTS_90_KHZ>::const_iterator it = m_streamLastPts.find(type->second);
                if(it != m_streamLastPts.end()) {
                    pts = it->second;
                }
            }
            return pts;
        }
        DurationMs PreprocessPtsProvider::getDelay() const { return m_preprocessDelay; }

        void setupWebServerForHlsVOD(WebServerBase& webServer,
            const HlsPlaylistGenerator& generator,
            const HlsPlaylistGenerator::AssetEncryptionState encryptionState,
            const porting::vector<BitsPerSecond>& bitrateProfiles,
            const BitsPerSecond audioStreamBitrate,
            const porting::vector<porting::string>& audioLanguages,
            const bool firstAudioLanguageinVideoStream,
            const porting::vector<porting::string>& subtitleLanguages,
            const unsigned int firstSegmentId,
            const unsigned int numberOfSegments,
            const porting::vector<DurationNanos>& segmentDuration,
            const porting::vector<DurationNanos>& audioSegmentDuration,
            const porting::vector<DurationNanos>& subtitleSegmentDuration,
            const bool useSameTargetDurationForAllStreams,
            const iso13818_1::PCR firstPtsValue,
            const iso13818_1::PCR firstAudioPtsValue,
            const iso13818_1::PCR firstSubtitlePtsValue)
        {
            webServer << generator.getMasterPlaylistUri() << StaticContent( generator.makeMasterPlaylist(bitrateProfiles, audioLanguages, subtitleLanguages, firstAudioLanguageinVideoStream));

            DurationMs maxDuration = 0;
            for (porting::vector<DurationNanos>::const_iterator it = segmentDuration.begin(); it != segmentDuration.end(); ++it) {
                const DurationMs d = abr::DurationHelpers::nanosToMillis(*it);
                if (d > maxDuration) {
                    maxDuration = d;
                }
            }
            // convert max duration to seconds,  round up to next integer value
            const unsigned int targetDuration = static_cast<unsigned int>((maxDuration + 999) / 1000);

            DurationMs maxAudioDuration = 0;
            for (porting::vector<DurationNanos>::const_iterator it = audioSegmentDuration.begin(); it != audioSegmentDuration.end(); ++it) {
                const DurationMs d = abr::DurationHelpers::nanosToMillis(*it);
                if (d > maxAudioDuration) {
                    maxAudioDuration = d;
                }
            }
            // convert max duration to seconds,  round up to next integer value
            const unsigned int targetAudioDuration = static_cast<unsigned int>((maxAudioDuration + 999) / 1000);

            DurationMs maxSubtitleDuration = 0;
            for (porting::vector<DurationNanos>::const_iterator it = subtitleSegmentDuration.begin(); it != subtitleSegmentDuration.end(); ++it) {
                const DurationMs d = abr::DurationHelpers::nanosToMillis(*it);
                if (d > maxSubtitleDuration) {
                    maxSubtitleDuration = d;
                }
            }
            // convert max duration to seconds,  round up to next integer value
            const unsigned int targetSubtitleDuration = static_cast<unsigned int>((maxSubtitleDuration + 999) / 1000);

            const unsigned int maxTargetDuration = std::max(targetDuration, std::max(targetAudioDuration, targetSubtitleDuration));

            for(porting::vector<BitsPerSecond>::const_iterator bitrate = bitrateProfiles.begin(); bitrate != bitrateProfiles.end(); ++bitrate) {

                webServer << generator.getVideoPlaylistUri(*bitrate)
                    << StaticContent( generator.makePlaylist(ABR_STREAM_VIDEO, numberOfSegments, segmentDuration, (*bitrate - audioStreamBitrate), (useSameTargetDurationForAllStreams ? maxTargetDuration : targetDuration), encryptionState, firstSegmentId));

                if(generator.isSingleFileAsset()) {
                    DurationNanos totalDuration = 0;
                    for(unsigned int counter = 0; counter < numberOfSegments; ++counter) {
                        const DurationNanos duration = segmentDuration[counter % segmentDuration.size()];
                        totalDuration += duration;
                    }
                    const abr_uint64_t totalLength = generator.getTotalAssetSize(numberOfSegments, segmentDuration, (*bitrate - audioStreamBitrate));
                    const iso13818_1::PCR pts = firstPtsValue;
                    webServer << generator.getVideoSegmentUriPair(0, *bitrate)
                        << TsContent(DurationAndLength(abr::DurationHelpers::nanosToMillis(totalDuration), totalLength), pts.getBase());
                } else {
                    DurationNanos accumulatedDuration = 0;
                    for(unsigned int counter = 0; counter < numberOfSegments; ++counter) {
                        const unsigned int seqId = firstSegmentId + counter;
                        const DurationNanos duration = segmentDuration[counter % segmentDuration.size()];
                        const iso13818_1::PCR pts = firstPtsValue + iso13818_1::PCR().fromMilliseconds(abr::DurationHelpers::nanosToMillis(accumulatedDuration));
                        webServer << generator.getVideoSegmentUriPair(seqId, *bitrate)
                            << TsContent(DurationAndBitrate(abr::DurationHelpers::nanosToMillis(duration), *bitrate - audioStreamBitrate), pts.getBase());
                        accumulatedDuration += duration;
                    }
                }
            }

            DurationNanos assetDuration = 0;
            for (unsigned int counter = 0; counter < numberOfSegments; ++counter) {
                assetDuration += segmentDuration[counter % segmentDuration.size()];
            }
            unsigned int numberOfAudioSegments = 0;
            while (assetDuration > 0) {
                assetDuration -= audioSegmentDuration[numberOfAudioSegments++ % audioSegmentDuration.size()];
            }

            for(porting::vector<porting::string>::const_iterator language = audioLanguages.begin(); language != audioLanguages.end(); ++language) {
                // if the first audio language is in the video stream, then we don't need a separate audio segment for it
                if(!firstAudioLanguageinVideoStream || language != audioLanguages.begin()) {
                    webServer << generator.getAudioPlaylistUri(*language, false)
                        << StaticContent( generator.makePlaylist(ABR_STREAM_AUDIO, numberOfAudioSegments, audioSegmentDuration, audioStreamBitrate, (useSameTargetDurationForAllStreams ? maxTargetDuration : targetAudioDuration), encryptionState, firstSegmentId));

                    if(generator.isSingleFileAsset()) {
                        DurationNanos totalDuration = 0;
                        for(unsigned int counter = 0; counter < numberOfAudioSegments; ++counter) {
                            const DurationNanos duration = audioSegmentDuration[counter % audioSegmentDuration.size()];
                            totalDuration += duration;
                        }
                        const abr_uint64_t totalLength = generator.getTotalAssetSize(numberOfAudioSegments, audioSegmentDuration, audioStreamBitrate);
                        const iso13818_1::PCR pts = (firstAudioPtsValue.isValid() ? firstAudioPtsValue : firstPtsValue);
                        webServer << generator.getAudioSegmentUriPair(0, audioStreamBitrate, *language)
                            << AacContent(DurationAndLength(abr::DurationHelpers::nanosToMillis(totalDuration), totalLength), pts.getBase());
                    } else {
                        DurationNanos accumulatedDuration = 0;
                        for(unsigned int counter = 0; counter < numberOfAudioSegments; ++counter) {
                            const unsigned int seqId = firstSegmentId + counter;
                            const DurationNanos duration = audioSegmentDuration[counter % audioSegmentDuration.size()];
                            const iso13818_1::PCR pts = (firstAudioPtsValue.isValid() ? firstAudioPtsValue : firstPtsValue) + iso13818_1::PCR().fromMilliseconds(abr::DurationHelpers::nanosToMillis(accumulatedDuration));
                            webServer << generator.getAudioSegmentUriPair(seqId, audioStreamBitrate, *language)
                                << AacContent(DurationAndBitrate(abr::DurationHelpers::nanosToMillis(duration), audioStreamBitrate), pts.getBase());
                            accumulatedDuration += duration;
                        }
                    }
                }
            }

            assetDuration = 0;
            for (unsigned int counter = 0; counter < numberOfSegments; ++counter) {
                assetDuration += segmentDuration[counter % segmentDuration.size()];
            }
            unsigned int numberOfSubtitleSegments = 0;
            while (assetDuration > 0) {
                assetDuration -= subtitleSegmentDuration[numberOfSubtitleSegments++ % subtitleSegmentDuration.size()];
            }

            for(porting::vector<porting::string>::const_iterator language = subtitleLanguages.begin(); language != subtitleLanguages.end(); ++language) {
                const BitsPerSecond SubtitleBitrate = 1000;

                webServer << generator.getSubtitlePlaylistUri(*language)
                    << StaticContent( generator.makePlaylist(ABR_STREAM_SUBTITLE, numberOfSubtitleSegments, subtitleSegmentDuration, SubtitleBitrate, (useSameTargetDurationForAllStreams ? maxTargetDuration : targetSubtitleDuration), encryptionState, firstSegmentId));

                if(generator.isSingleFileAsset()) {
                    const DurationNanos duration = calculateDuration(generator.getTotalAssetSize(numberOfSubtitleSegments, subtitleSegmentDuration, SubtitleBitrate), SubtitleBitrate);
                    const iso13818_1::PCR pts = (firstSubtitlePtsValue.isValid() ? firstSubtitlePtsValue : firstPtsValue);
                    webServer << generator.getSubtitleSegmentUriPair(0, *language)
                        << WebVTTContent(abr::DurationHelpers::nanosToMillis(duration), pts.getBase(), 0);
                } else {
                    DurationNanos accumulatedDuration = 0;
                    for(unsigned int counter = 0; counter < numberOfSubtitleSegments; ++counter) {
                        const unsigned int seqId = firstSegmentId + counter;
                        const DurationNanos duration = subtitleSegmentDuration[counter % subtitleSegmentDuration.size()];
                        const iso13818_1::PCR pts = (firstSubtitlePtsValue.isValid() ? firstSubtitlePtsValue : firstPtsValue) + iso13818_1::PCR().fromMilliseconds(abr::DurationHelpers::nanosToMillis(accumulatedDuration));
                        webServer << generator.getSubtitleSegmentUriPair(seqId, *language)
                            << WebVTTContent(abr::DurationHelpers::nanosToMillis(duration), pts.getBase(), abr::DurationHelpers::nanosToMillis(accumulatedDuration));
                        accumulatedDuration += duration;
                    }
                }
            }
        }

        void setupWebServerForHlsLive(WebServerBase& webServer,
                                  const HlsPlaylistGenerator& generator,
                                  const porting::vector<BitsPerSecond>& bitrateProfiles,
                                  const BitsPerSecond audioStreamBitrate,
                                  const porting::vector<porting::string>& audioLanguages,
                                  const bool firstAudioLanguageinVideoStream,
                                  const porting::vector<porting::string>& subtitleLanguages,
                                  const unsigned int firstSegmentId,
                                  const unsigned int numberOfSegments,
                                  const porting::vector<DurationNanos>& segmentDuration,
                                  const porting::vector<DurationNanos>& audioSegmentDuration,
                                  const porting::vector<DurationNanos>& subtitleSegmentDuration,
                                  const bool useSameTargetDurationForAllStreams,
                                  const iso13818_1::PCR firstPtsValue,
                                  const iso13818_1::PCR firstAudioPtsValue,
                                  const iso13818_1::PCR firstSubtitlePtsValue,
                                  const DurationMs updatePlaylistDuration,
                                  const AbsoluteTimeValue playlistStartDateTime)
        {
            webServer << generator.getMasterPlaylistUri() << StaticContent( generator.makeMasterPlaylist(bitrateProfiles, audioLanguages, subtitleLanguages, firstAudioLanguageinVideoStream));

            DurationMs maxDuration = 0;
            for(porting::vector<DurationNanos>::const_iterator it = segmentDuration.begin(); it != segmentDuration.end(); ++it) {
                const DurationMs d = abr::DurationHelpers::nanosToMillis(*it);
                if(d > maxDuration) {
                    maxDuration = d;
                }
            }
            // convert max duration to seconds,  round up to next integer value
            const unsigned int targetDuration = static_cast<unsigned int>((maxDuration + 999)/1000);

            DurationMs maxAudioDuration = 0;
            for (porting::vector<DurationNanos>::const_iterator it = audioSegmentDuration.begin(); it != audioSegmentDuration.end(); ++it) {
                const DurationMs d = abr::DurationHelpers::nanosToMillis(*it);
                if (d > maxAudioDuration) {
                    maxAudioDuration = d;
                }
            }
            // convert max duration to seconds,  round up to next integer value
            const unsigned int targetAudioDuration = static_cast<unsigned int>((maxAudioDuration + 999) / 1000);

            DurationMs maxSubtitleDuration = 0;
            for (porting::vector<DurationNanos>::const_iterator it = subtitleSegmentDuration.begin(); it != subtitleSegmentDuration.end(); ++it) {
                const DurationMs d = abr::DurationHelpers::nanosToMillis(*it);
                if (d > maxSubtitleDuration) {
                    maxSubtitleDuration = d;
                }
            }
            // convert max duration to seconds,  round up to next integer value
            const unsigned int targetSubtitleDuration = static_cast<unsigned int>((maxSubtitleDuration + 999) / 1000);

            const unsigned int maxTargetDuration = std::max(targetDuration, std::max(targetAudioDuration, targetSubtitleDuration));

            for(porting::vector<BitsPerSecond>::const_iterator bitrate = bitrateProfiles.begin(); bitrate != bitrateProfiles.end(); ++bitrate) {

                webServer << generator.getVideoPlaylistUri(*bitrate)
                    << DynamicContent( new DynamicPlaylistBlob(generator, ABR_STREAM_VIDEO, numberOfSegments, segmentDuration, (useSameTargetDurationForAllStreams ? maxTargetDuration : targetDuration), firstSegmentId, *bitrate - audioStreamBitrate, updatePlaylistDuration, playlistStartDateTime));

                webServer << generator.getVideoBaseUri(*bitrate)
                    << DynamicContent( new DynamicTSBlob(generator, numberOfSegments, segmentDuration, firstSegmentId, *bitrate, audioStreamBitrate, firstPtsValue));
            }

            DurationNanos assetDuration = 0;
            for (unsigned int counter = 0; counter < numberOfSegments; ++counter) {
                assetDuration += segmentDuration[counter % segmentDuration.size()];
            }
            unsigned int numberOfAudioSegments = 0;
            while (assetDuration > 0) {
                assetDuration -= audioSegmentDuration[numberOfAudioSegments++ % audioSegmentDuration.size()];
            }

            for(porting::vector<porting::string>::const_iterator language = audioLanguages.begin(); language != audioLanguages.end(); ++language) {
                // if the first audio language is in the video stream, then we don't need a separate audio segment for it
                if(!firstAudioLanguageinVideoStream || language != audioLanguages.begin()) {
                    webServer << generator.getAudioPlaylistUri(*language, false)
                        << DynamicContent( new DynamicPlaylistBlob(generator, ABR_STREAM_AUDIO, numberOfAudioSegments, audioSegmentDuration, (useSameTargetDurationForAllStreams ? maxTargetDuration : targetAudioDuration), firstSegmentId, audioStreamBitrate, updatePlaylistDuration));

                    webServer << generator.getAudioBaseUri(*language)
                        << DynamicContent( new DynamicAacBlob(generator, numberOfAudioSegments, audioSegmentDuration, firstSegmentId, *language, audioStreamBitrate, firstAudioPtsValue.isValid()? firstAudioPtsValue : firstPtsValue));
                }
            }

            assetDuration = 0;
            for (unsigned int counter = 0; counter < numberOfSegments; ++counter) {
                assetDuration += segmentDuration[counter % segmentDuration.size()];
            }
            unsigned int numberOfSubtitleSegments = 0;
            while (assetDuration > 0) {
                assetDuration -= subtitleSegmentDuration[numberOfSubtitleSegments++ % subtitleSegmentDuration.size()];
            }
            for(porting::vector<porting::string>::const_iterator language = subtitleLanguages.begin(); language != subtitleLanguages.end(); ++language) {

                webServer << generator.getSubtitlePlaylistUri(*language)
                    << DynamicContent( new DynamicPlaylistBlob(generator, ABR_STREAM_SUBTITLE, numberOfSubtitleSegments, subtitleSegmentDuration, (useSameTargetDurationForAllStreams ? maxTargetDuration : targetSubtitleDuration), firstSegmentId, 1000, updatePlaylistDuration));

                webServer << generator.getSubtitleBaseUri(*language)
                        << DynamicContent( new DynamicWebVTTBlob(generator, numberOfSubtitleSegments, subtitleSegmentDuration, firstSegmentId, *language, firstSubtitlePtsValue.isValid() ? firstSubtitlePtsValue : firstPtsValue));
            }
        }

        void setupWebServerForHlsGrowingVod(WebServerBase& webServer,
                                      const HlsPlaylistGenerator& generator,
                                      const porting::vector<BitsPerSecond>& bitrateProfiles,
                                      const BitsPerSecond audioStreamBitrate,
                                      const porting::vector<porting::string>& audioLanguages,
                                      const bool firstAudioLanguageinVideoStream,
                                      const porting::vector<porting::string>& subtitleLanguages,
                                      const unsigned int firstSegmentId,
                                      const unsigned int numberOfSegments,
                                      const porting::vector<DurationNanos>& segmentDuration,
                                      const porting::vector<DurationNanos>& audioSegmentDuration,
                                      const porting::vector<DurationNanos>& subtitleSegmentDuration,
                                      const bool useSameTargetDurationForAllStreams,
                                      const iso13818_1::PCR firstPtsValue,
                                      const iso13818_1::PCR firstAudioPtsValue,
                                      const iso13818_1::PCR firstSubtitlePtsValue,
                                      const DurationMs updatePlaylistDuration)
        {
            webServer << generator.getMasterPlaylistUri() << StaticContent(generator.makeMasterPlaylist(bitrateProfiles, audioLanguages, subtitleLanguages, firstAudioLanguageinVideoStream));

            DurationMs maxDuration = 0;
            for (porting::vector<DurationMs>::const_iterator it = segmentDuration.begin(); it != segmentDuration.end(); ++it) {
                const DurationMs d = abr::DurationHelpers::nanosToMillis(*it);
                if (d > maxDuration) {
                    maxDuration = d;
                }
            }
            // convert max duration to seconds,  round up to next integer value
            const unsigned int targetDuration = static_cast<unsigned int>((maxDuration + 999) / 1000);

            DurationMs maxAudioDuration = 0;
            for (porting::vector<DurationMs>::const_iterator it = audioSegmentDuration.begin(); it != audioSegmentDuration.end(); ++it) {
                const DurationMs d = abr::DurationHelpers::nanosToMillis(*it);
                if (d > maxAudioDuration) {
                    maxAudioDuration = d;
                }
            }
            // convert max duration to seconds,  round up to next integer value
            const unsigned int targetAudioDuration = static_cast<unsigned int>((maxAudioDuration + 999) / 1000);

            DurationMs maxSubtitleDuration = 0;
            for (porting::vector<DurationMs>::const_iterator it = subtitleSegmentDuration.begin(); it != subtitleSegmentDuration.end(); ++it) {
                const DurationMs d = abr::DurationHelpers::nanosToMillis(*it);
                if (d > maxSubtitleDuration) {
                    maxSubtitleDuration = d;
                }
            }
            // convert max duration to seconds,  round up to next integer value
            const unsigned int targetSubtitleDuration = static_cast<unsigned int>((maxSubtitleDuration + 999) / 1000);

            const unsigned int maxTargetDuration = std::max(targetDuration, std::max(targetAudioDuration, targetSubtitleDuration));

            for (porting::vector<BitsPerSecond>::const_iterator bitrate = bitrateProfiles.begin(); bitrate != bitrateProfiles.end(); ++bitrate) {

                webServer << generator.getVideoPlaylistUri(*bitrate)
                    << DynamicContent(new DynamicPlaylistBlob(generator, ABR_STREAM_VIDEO, numberOfSegments, segmentDuration, (useSameTargetDurationForAllStreams ? maxTargetDuration : targetDuration), firstSegmentId, *bitrate - audioStreamBitrate, updatePlaylistDuration));

                DurationNanos accumulatedDuration = 0;
                for (unsigned int counter = 0; counter < generator.getMaximumSize(); ++counter) {
                    const unsigned int seqId = firstSegmentId + counter;
                    const DurationNanos duration = segmentDuration[counter % segmentDuration.size()];
                    const iso13818_1::PCR pts = firstPtsValue + iso13818_1::PCR().fromMilliseconds(abr::DurationHelpers::nanosToMillis(accumulatedDuration));
                    webServer << generator.getVideoSegmentUriPair(seqId, *bitrate)
                        << TsContent(DurationAndBitrate(abr::DurationHelpers::nanosToMillis(duration), *bitrate - audioStreamBitrate), pts.getBase());
                    accumulatedDuration += duration;
                }
            }

            DurationNanos assetDuration = 0;
            for (unsigned int counter = 0; counter < numberOfSegments; ++counter) {
                assetDuration += segmentDuration[counter % segmentDuration.size()];
            }
            unsigned int numberOfAudioSegments = 0;
            while (assetDuration > 0) {
                assetDuration -= audioSegmentDuration[numberOfAudioSegments++ % audioSegmentDuration.size()];
            }

            for (porting::vector<porting::string>::const_iterator language = audioLanguages.begin(); language != audioLanguages.end(); ++language) {
                // if the first audio language is in the video stream, then we don't need a separate audio segment for it
                if (!firstAudioLanguageinVideoStream || language != audioLanguages.begin()) {
                    webServer << generator.getAudioPlaylistUri(*language, false)
                        << DynamicContent(new DynamicPlaylistBlob(generator, ABR_STREAM_AUDIO, numberOfAudioSegments, audioSegmentDuration, (useSameTargetDurationForAllStreams ? maxTargetDuration : targetAudioDuration), firstSegmentId, audioStreamBitrate, updatePlaylistDuration));

                    DurationNanos accumulatedDuration = 0;
                    for (unsigned int counter = 0; counter < generator.getMaximumSize(); ++counter) {
                        const unsigned int seqId = firstSegmentId + counter;
                        const DurationNanos duration = audioSegmentDuration[counter % audioSegmentDuration.size()];
                        const iso13818_1::PCR pts = (firstAudioPtsValue.isValid() ? firstAudioPtsValue : firstPtsValue) + iso13818_1::PCR().fromMilliseconds(abr::DurationHelpers::nanosToMillis(accumulatedDuration));
                        webServer << generator.getAudioSegmentUriPair(seqId, audioStreamBitrate, *language)
                            << AacContent(DurationAndBitrate(abr::DurationHelpers::nanosToMillis(duration), audioStreamBitrate), pts.getBase());
                        accumulatedDuration += duration;
                    }
                }
            }

            assetDuration = 0;
            for (unsigned int counter = 0; counter < numberOfSegments; ++counter) {
                assetDuration += segmentDuration[counter % segmentDuration.size()];
            }
            unsigned int numberOfSubtitleSegments = 0;
            while (assetDuration > 0) {
                assetDuration -= subtitleSegmentDuration[numberOfSubtitleSegments++ % subtitleSegmentDuration.size()];
            }
            for (porting::vector<porting::string>::const_iterator language = subtitleLanguages.begin(); language != subtitleLanguages.end(); ++language) {

                webServer << generator.getSubtitlePlaylistUri(*language)
                    << DynamicContent(new DynamicPlaylistBlob(generator, ABR_STREAM_SUBTITLE, numberOfSubtitleSegments, subtitleSegmentDuration, (useSameTargetDurationForAllStreams ? maxTargetDuration : targetSubtitleDuration), firstSegmentId, 1000, updatePlaylistDuration));

                DurationNanos accumulatedDuration = 0;
                for (unsigned int counter = 0; counter < numberOfSubtitleSegments; ++counter) {
                    const unsigned int seqId = firstSegmentId + counter;
                    const DurationNanos duration = subtitleSegmentDuration[counter % subtitleSegmentDuration.size()];
                    webServer << generator.getSubtitleSegmentUriPair(seqId, *language)
                        << WebVTTContent(abr::DurationHelpers::nanosToMillis(duration), (firstSubtitlePtsValue.isValid() ? firstSubtitlePtsValue : firstPtsValue).getBase(), abr::DurationHelpers::nanosToMillis(accumulatedDuration));
                    accumulatedDuration += duration;
                }
            }
        }

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
        void setupWebServerForDashVOD(WebServerBase& webServer,
                                  const DashPlaylistGenerator& generator,
                                  const porting::vector<BitsPerSecond>& bitrateProfiles,
                                  const BitsPerSecond audioStreamBitrate,
                                  const porting::vector<porting::string>& audioLanguages,
                                  const porting::vector<porting::string>& subtitleLanguages,
                                  const unsigned int firstSegmentId,
                                  const unsigned int numberOfSegments,
                                  const porting::vector<DurationNanos>& segmentDuration,
                                  const iso13818_1::PCR firstPtsValue,
                                  const iso13818_1::PCR firstAudioPtsValue,
                                  const iso13818_1::PCR firstSubtitlePtsValue)
        {
            porting::vector<BitsPerSecond> audioBitrates;
            audioBitrates.push_back(audioStreamBitrate);
            webServer << generator.getManifestUri() << StaticContent( generator.makeManifest(bitrateProfiles, audioLanguages, audioBitrates, subtitleLanguages, numberOfSegments, segmentDuration, firstSegmentId));

            DurationMs maxDuration = 0;
            for(porting::vector<DurationMs>::const_iterator it = segmentDuration.begin(); it != segmentDuration.end(); ++it) {
                const DurationMs d = abr::DurationHelpers::nanosToMillis(*it);
                if(d > maxDuration) {
                    maxDuration = d;
                }
            }
            // convert max duration to seconds,  round up to next integer value
            //const int targetDuration = ((maxDuration + 999)/1000);

            for(porting::vector<BitsPerSecond>::const_iterator bitrate = bitrateProfiles.begin(); bitrate != bitrateProfiles.end(); ++bitrate) {

                //init segment
                webServer << generator.getInitUriPair(porting::string("video_"), porting::string(), *bitrate) << IsoBmffInitContent(ABR_STREAM_VIDEO);

                DurationNanos accumulatedDuration = 0;
                for(unsigned int counter = 0; counter < numberOfSegments; ++counter) {
                    const unsigned int seqId = firstSegmentId + counter;
                    const DurationNanos duration = segmentDuration[counter % segmentDuration.size()];
                    const iso13818_1::PCR pts = firstPtsValue + iso13818_1::PCR().fromMilliseconds(abr::DurationHelpers::nanosToMillis(accumulatedDuration));
                    webServer << generator.getVideoSegmentUriPair(seqId, *bitrate)
                        << IsoBmffSegContent(DurationAndBitrate(abr::DurationHelpers::nanosToMillis(duration), *bitrate), pts.getBase(), ABR_STREAM_VIDEO);
                    accumulatedDuration += duration;
                }
            }

            for(porting::vector<porting::string>::const_iterator language = audioLanguages.begin(); language != audioLanguages.end(); ++language) {
                DurationNanos accumulatedDuration = 0;

                //init segment
                webServer << generator.getInitUriPair(porting::string("audio_"), *language, audioStreamBitrate) << IsoBmffInitContent(ABR_STREAM_AUDIO);
                for(unsigned int counter = 0; counter < numberOfSegments; ++counter) {
                    const unsigned int seqId = firstSegmentId + counter;
                    const DurationNanos duration = segmentDuration[counter % segmentDuration.size()];
                    const iso13818_1::PCR pts = (firstAudioPtsValue.isValid() ? firstAudioPtsValue : firstPtsValue) + iso13818_1::PCR().fromMilliseconds(abr::DurationHelpers::nanosToMillis(accumulatedDuration));
                    webServer << generator.getAudioSegmentUriPair(seqId, audioStreamBitrate, *language)
                        << IsoBmffSegContent(DurationAndBitrate(abr::DurationHelpers::nanosToMillis(duration), audioStreamBitrate), pts.getBase(), ABR_STREAM_AUDIO);
                    accumulatedDuration += duration;
                }
            }

            for(porting::vector<porting::string>::const_iterator language = subtitleLanguages.begin(); language != subtitleLanguages.end(); ++language) {

                DurationNanos accumulatedDuration = 0;
                for(unsigned int counter = 0; counter < numberOfSegments; ++counter) {
                    const unsigned int seqId = firstSegmentId + counter;
                    const DurationNanos duration = segmentDuration[counter % segmentDuration.size()];
                    webServer << generator.getSubtitleSegmentUriPair(seqId, *language)
                        << WebVTTContent(abr::DurationHelpers::nanosToMillis(duration), (firstSubtitlePtsValue.isValid() ? firstSubtitlePtsValue : firstPtsValue).getBase(), abr::DurationHelpers::nanosToMillis(accumulatedDuration));
                    accumulatedDuration += duration;
                }
            }
        }

        void setupWebServerForDashLive(WebServerBase& webServer,
                                      const DashPlaylistGenerator& generator,
                                      const porting::vector<BitsPerSecond>& bitrateProfiles,
                                      const BitsPerSecond audioStreamBitrate,
                                      const porting::vector<porting::string>& audioLanguages,
                                      const porting::vector<porting::string>& subtitleLanguages,
                                      const unsigned int firstSegmentId,
                                      const unsigned int numberOfSegments,
                                      const porting::vector<DurationNanos>& segmentDuration,
                                      const iso13818_1::PCR firstPtsValue,
                                      const iso13818_1::PCR firstAudioPtsValue,
                                      const iso13818_1::PCR firstSubtitlePtsValue)
        {
            porting::vector<BitsPerSecond> audioBitrates;
            audioBitrates.push_back(audioStreamBitrate);
            webServer << generator.getManifestUri() << DynamicContent(
                new DynamicManifestBlob(generator, bitrateProfiles, audioLanguages, audioBitrates, subtitleLanguages, numberOfSegments, segmentDuration, firstSegmentId));

            DurationMs maxDuration = 0;
            for (porting::vector<DurationMs>::const_iterator it = segmentDuration.begin(); it != segmentDuration.end(); ++it) {
                const DurationMs d = abr::DurationHelpers::nanosToMillis(*it);
                if (d > maxDuration) {
                    maxDuration = d;
                }
            }

            for (porting::vector<BitsPerSecond>::const_iterator bitrate = bitrateProfiles.begin(); bitrate != bitrateProfiles.end(); ++bitrate) {

                //init segment
                webServer << generator.getInitUriPair(porting::string("video_"), porting::string(), *bitrate) << IsoBmffInitContent(ABR_STREAM_VIDEO);

                webServer << generator.getVideoBaseUri(*bitrate)
                    << DynamicContent(new DynamicIsoBmffSegBlob(generator, ABR_STREAM_VIDEO, numberOfSegments, segmentDuration, firstSegmentId, *bitrate, porting::string(), firstPtsValue));
            }

            for (porting::vector<porting::string>::const_iterator language = audioLanguages.begin(); language != audioLanguages.end(); ++language) {

                //init segment
                webServer << generator.getInitUriPair(porting::string("audio_"), *language, audioStreamBitrate) << IsoBmffInitContent(ABR_STREAM_AUDIO);

                webServer << generator.getAudioBaseUri(*language)
                    << DynamicContent(new DynamicIsoBmffSegBlob(generator, ABR_STREAM_AUDIO, numberOfSegments, segmentDuration, firstSegmentId, audioStreamBitrate, *language, firstAudioPtsValue.isValid() ? firstAudioPtsValue : firstPtsValue));
            }

            for (porting::vector<porting::string>::const_iterator language = subtitleLanguages.begin(); language != subtitleLanguages.end(); ++language) {
                // using raw webvtt instead of ttml in iso-bmff segments - does that affect client behaviour?
                webServer << generator.getSubtitleBaseUri(*language)
                    << DynamicContent(new DynamicWebVTTBlob(generator, numberOfSegments, segmentDuration, firstSegmentId, *language, firstSubtitlePtsValue.isValid() ? firstSubtitlePtsValue : firstPtsValue));
            }
        }
#endif // ABR_ENABLE_DASH_MPD_SUPPORT
    } // namespace test
} // namespace abr

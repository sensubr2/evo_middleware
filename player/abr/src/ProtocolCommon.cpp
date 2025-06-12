/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ProtocolCommon.h"
#include "ChunkFlushTrigger.h"
#include "ChunkCsmLicense.h"
#include "ChunkSegmenter.h"
#include "SubtitleSegmentParser.h"

namespace abr {

    ProtocolCommon::ProtocolCommon(ABR_SESSION session, const ABR_SESSION_CONFIG& sessionConfig, BaseDeliveryQueue &deliveryQueue, ChunkSegmenterProvider &segmenterProvider, BaseBandwidthPolicy& bandwidthPolicy, const porting::string& requestUrl, const porting::string& actualUrl, AsyncBridgeCallbacks& callbacks)
        : Protocol(session, sessionConfig, deliveryQueue, segmenterProvider, bandwidthPolicy, requestUrl, actualUrl, callbacks)
        , m_segmentCount(new SegmentCount(0, LIVE_MAX_CHUNK_USAGE, SegmentCount::LAST_SEGMENT_NOT_SET))
        , m_positionCalc(new PositioningCalculator(*this))
        , m_minDelayBetweenIframesMs(1000 / static_cast<DurationMs>(sessionConfig._cappedIframeToDeliver))
        , m_slot(*this)
    {
        // Initialize the progress notificators
        m_videoFragmentProgressNotificator = getNewFragmentProgressNotificator(ABR_STREAM_VIDEO);
        m_audioFragmentProgressNotificator = getNewFragmentProgressNotificator(ABR_STREAM_AUDIO);
        m_subtitleFragmentProgressNotificator = getNewFragmentProgressNotificator(ABR_STREAM_SUBTITLE);
        m_videoDocumentProgressNotificator = getNewDocumentProgressNotificator(ABR_STREAM_VIDEO);
        m_audioDocumentProgressNotificator = getNewDocumentProgressNotificator(ABR_STREAM_AUDIO);
        m_subtitleDocumentProgressNotificator = getNewDocumentProgressNotificator(ABR_STREAM_SUBTITLE);

        m_videoDecryptBuffer = NULL;
        m_audioDecryptBuffer = NULL;
        m_decryptVideoBufferSize = 0;
        m_decryptAudioBufferSize = 0;

        m_deliveryPositionStorage = callbacks.getDeliveryPositionStorageInterface();
    }

    ProtocolCommon::~ProtocolCommon() {
        m_state.cancelStarting();
        // clear the active playlist uri
        for(porting::list<ABR_STREAM_TYPE>::const_iterator streamIt = StreamTypeList.begin(); streamIt != StreamTypeList.end(); ++streamIt) {
            porting::string emptyUri;
            porting::shared_ptr<Chunk> uriUpdate = makeActiveUriChunk(*streamIt, emptyUri, 0);
            m_deliveryQueue.publish(uriUpdate);
        }
        // reset acquired byte count to zero for stats reporting
        m_totalDownloadSize = 0;
        {
            porting::shared_ptr<Chunk> chunk = makeAcquiredBytesResetChunk();
            m_deliveryQueue.publish(chunk);
        }
        // flush deliverer since there will be no more data from us - must be an asset change as we are going away
        flush(m_callbacks.newContext(), trick_mode::TrickModeConfiguration(), true);
        if (m_sessionConfig._decrypt._drm_decrypt_buffer == NULL && m_sessionConfig._didHostPassPreprocessAsyncCbfn == true) {
            LOG_MILESTONE("Free intermediate buffers our own on the heap");
            delete[] m_videoDecryptBuffer;
            delete[] m_audioDecryptBuffer;
        }
        LOG_MILESTONE("Protocol destroyed");
    }

    void ProtocolCommon::createDecryptBuffers() {
        // If the host application has given us a decryption buffer half it for A/V.
        if(m_sessionConfig._didHostPassPreprocessAsyncCbfn == true){
            if (m_sessionConfig._decrypt._drm_decrypt_buffer != NULL) {
                m_videoDecryptBuffer = m_sessionConfig._decrypt._drm_decrypt_buffer;

                /*
                 * We are using separate video and audio decrypt buffer size, if _drm_decrypt_video_buffer_len is greater than 0
                 * and should be less than _drm_decrypt_buffer_len.
                 * Otherwise decrypt buffer size is used equally for both buffers
                 */
                if((m_sessionConfig._decrypt._drm_decrypt_video_buffer_len > 0) &&
                    (m_sessionConfig._decrypt._drm_decrypt_video_buffer_len < m_sessionConfig._decrypt._drm_decrypt_buffer_len)) {
                    /* Video Decrypt Buffer Size */
                    m_decryptVideoBufferSize = static_cast<unsigned int>(m_sessionConfig._decrypt._drm_decrypt_video_buffer_len);
                    /* Pointer for Audio Decrypt Buffer */
                    m_audioDecryptBuffer = m_sessionConfig._decrypt._drm_decrypt_buffer + m_decryptVideoBufferSize;
                    /* Audio Decrypt Buffer Size */
                    m_decryptAudioBufferSize = static_cast<unsigned int>(m_sessionConfig._decrypt._drm_decrypt_buffer_len) - m_decryptVideoBufferSize;
                    LOG_MILESTONE("Intermediate separate buffer sizes were provided for both video and audio");
                }
                else {
                    /* Existing and default size for both video & audio buffer size, if _drm_decrypt_video_buffer_len is 0 */
                    m_decryptVideoBufferSize = static_cast<unsigned int>(m_sessionConfig._decrypt._drm_decrypt_buffer_len / 2);
                    m_audioDecryptBuffer = m_sessionConfig._decrypt._drm_decrypt_buffer + m_decryptVideoBufferSize;

                    m_decryptAudioBufferSize = m_decryptVideoBufferSize;
                    LOG_MILESTONE("Intermediate same buffer size were provided for both audio and video");
                }
            } else {
                LOG_MILESTONE("intermediate buffers were not provided. Creating our own on the heap");
                m_decryptVideoBufferSize = 1024 * 1024;
                m_decryptAudioBufferSize = m_decryptVideoBufferSize;
                m_videoDecryptBuffer = new unsigned char[m_decryptVideoBufferSize];
                m_audioDecryptBuffer = new unsigned char[m_decryptAudioBufferSize];
            }
        }
        else{
            LOG_MILESTONE("Intermediate buffers are not required by Host");
        }
    }

    IDocumentRequesterProgressNotificator* ProtocolCommon::getDocumentProgressNotifier(const ABR_STREAM_TYPE streamType) {
        IDocumentRequesterProgressNotificator* notifier = NULL;
        switch(streamType) {
        case ABR_STREAM_VIDEO :
            notifier = m_videoDocumentProgressNotificator.get();
            break;
        case ABR_STREAM_AUDIO :
            notifier = m_audioDocumentProgressNotificator.get();
            break;
        case ABR_STREAM_SUBTITLE :
            notifier = m_subtitleDocumentProgressNotificator.get();
            break;
        default:
            LOG_ERROR("Unknown stream type");
            break;
        }
        return notifier;
    }

    IFragmentRequesterProgressNotificator* ProtocolCommon::getFragmentProgressNotifier(const ABR_STREAM_TYPE streamType) {
        IFragmentRequesterProgressNotificator* notifier = NULL;
        switch(streamType) {
        case ABR_STREAM_VIDEO :
            notifier = m_videoFragmentProgressNotificator.get();
            break;
        case ABR_STREAM_AUDIO :
            notifier = m_audioFragmentProgressNotificator.get();
            break;
        case ABR_STREAM_SUBTITLE :
            notifier = m_subtitleFragmentProgressNotificator.get();
            break;
        default:
            LOG_ERROR("Unknown stream type");
            break;
        }
        return notifier;
    }

    porting::auto_ptr<IFragmentRequesterProgressNotificator> ProtocolCommon::getNewFragmentProgressNotificator(const ABR_STREAM_TYPE streamType) {

        class FragmentNotificator : public IFragmentRequesterProgressNotificator, public Allocatable {
        public:
            FragmentNotificator(ProtocolCommon& protocol, const ABR_STREAM_TYPE _streamType)
                : self(protocol),
                m_streamType(_streamType) {
            };
            virtual porting::shared_ptr<SegmentCount> getSegmentCount() const {
                return self.getSegmentCount();
            }

            virtual bool requestUpdatesObservedTransferRate() const { return self.requestUpdatesObservedTransferRate(m_streamType); }

            virtual DurationMs requestFixedTimeoutDuration() const { return self.requestFixedTimeoutDuration(m_streamType); }

            virtual void fragmentTransferStarting(const AbsoluteTimeValue arrivedTime) {
                self.fragmentTransferStarting(arrivedTime, m_streamType);
            }

            virtual bool handleNextPiece(const AbsoluteTimeValue arrivedTime, const PreprocessInfo& preProcessingInfo, const Pts90KHzValue referencePts, const int preprocessResult) {

                return self.handleNextPiece(arrivedTime, preProcessingInfo, referencePts, m_streamType, preprocessResult);
            }

            virtual void fragmentTransferComplete(const AbsoluteTimeValue arrivedTime,
                const HttpHandleWrapper::Ptr& handle,
                const Fragment& fragment,
                const BitsPerSecond transferRate,
                const BitsPerSecond xBitrate,
                const Padding& padding,
                const porting::shared_ptr<CsmLicense>& csmLicense,
                crypt::InitializationVector ivOverride,
                bool httpDiscontinuityRaised)
            {
                self.handleCsmLicence(arrivedTime, m_streamType, csmLicense);
                self.fragmentTransferComplete(arrivedTime, handle, fragment, m_streamType, transferRate, xBitrate, padding, ivOverride, httpDiscontinuityRaised);
            }

            virtual void fragmentTransferFailed(const AbsoluteTimeValue completionTime,
                const HttpHandleWrapper::Ptr& handle,
                ABR_ASYNC_RESULT reason,
                int statusCode,
                const porting::shared_ptr<CsmLicense>& csmLicense,
                bool fragmentSizeIssue)
            {
                self.handleCsmLicence(completionTime, m_streamType, csmLicense);
                self.fragmentTransferFailed(completionTime, handle, reason, statusCode, m_streamType, fragmentSizeIssue);
            }

            virtual void addStreamDetails(const porting::vector<ABR_STREAM_DETAIL>& streamDetails) {
                self.addStreamDetails(streamDetails);
            }

        private:
            ProtocolCommon& self;
            ABR_STREAM_TYPE m_streamType;
        };
        return porting::auto_ptr<IFragmentRequesterProgressNotificator>(new FragmentNotificator(*this, streamType));
    }

    porting::auto_ptr<IDocumentRequesterProgressNotificator> ProtocolCommon::getNewDocumentProgressNotificator(const ABR_STREAM_TYPE streamType) {

        class DocumentNotificator : public IDocumentRequesterProgressNotificator, public Allocatable {
        public:
            DocumentNotificator(ProtocolCommon& protocol, const ABR_STREAM_TYPE _streamType)
                : self(protocol),
                m_streamType(_streamType) {
            }
            virtual void documentTransferStarting(const AbsoluteTimeValue startTime) {
                self.documentTransferStarting(startTime, m_streamType);
            }
            virtual void documentTransferComplete(const AbsoluteTimeValue completionTime, const porting::vector<char>& document, const porting::string& responseTime, const porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders) {
                self.documentTransferComplete(completionTime, document, m_streamType, responseTime, customPrivateHeaders);
            }
            virtual void documentTransferFailed(const AbsoluteTimeValue completionTime, ABR_ASYNC_RESULT reason, int statusCode) {
                self.documentTransferFailed(completionTime, reason, statusCode, m_streamType);
            }
        private:
            ProtocolCommon& self;
            ABR_STREAM_TYPE m_streamType;
        };
        return porting::auto_ptr<IDocumentRequesterProgressNotificator>(new DocumentNotificator(*this, streamType));
    }

    DurationMs ProtocolCommon::getAttainedSeekPosition(ABR_POSITION_TYPE& mode, ABR_SEEK_BOUNDARY_CLIPPING& clipping) {
        return m_positionCalc->getAttainedSeekPosition(mode, clipping);
    }

    void ProtocolCommon::seekComplete(const ABR_SEEK_BOUNDARY_CLIPPING clipping, const DurationMs attainedSeekPosition) {
        m_callbacks.seekComplete(clipping, attainedSeekPosition);
    }

    void ProtocolCommon::issueBoundsNotifications(const UtcTimeInstant& start, const UtcTimeInstant& end) {
        if(start.isValid() && m_seekBounds.m_start.isValid()) {
            if(m_seekBounds.m_start < start) {
                LOG_MESSAGE("Unreachable lower seek bound");
                m_callbacks.handleStatusNotification(ABR_STATUS_EVENT_EXPIRED);
            } else if(m_seekBounds.m_start > end) {
                LOG_MESSAGE("Bounds set beyond end of playlist");
                m_callbacks.handleStatusNotification(ABR_STATUS_UNSUPPORTED_SEEK_OPERATION);
            }
        }
    }

    void ProtocolCommon::flush(SyncContext context, const trick_mode::TrickModeConfiguration &tmc, bool assetChange, bool subtitleFlush) {
        porting::shared_ptr<DownloadableSegment> downloadableSegment(
            new DownloadableSegment(porting::shared_ptr<SegmentCount>(new SegmentCount(0, 0, 0)))
            );

        porting::shared_ptr<Chunk> flushChunk(
            new ChunkFlushTrigger(downloadableSegment,
            (subtitleFlush ? Chunk::FLUSH_SUBS_ONLY :
            (assetChange ? Chunk::ASSET_CHANGE : Chunk::FLUSH)),
            context,
            Chunk::NOTIFICATION_ONLY,
            tmc
            ));
        if(!assetChange) {
            // ask for deliverer position
            DeliveryPosition delivererPositon = queryDelivererPosition();
            if(!delivererPositon.sequenceId.isDefault() ||
               (delivererPositon.sequenceId.isDefault() && m_deliveryPositionAtLastFlush.sequenceId.isDefault())) {
                LOG_MESSAGE("Updating delivery position at last flush");
                m_deliveryPositionAtLastFlush = delivererPositon;
            }
            // send flush to deliverer after we've received and store the current position as deliverer flush will reset it
            m_deliveryQueue.publish(flushChunk);
        } else {
            m_deliveryQueue.publish(flushChunk);
            if (assetChange) {
                m_deliveryPositionAtLastFlush = DeliveryPosition();
                // at this point timeSinceFlush should not be reset as it's used in position calculations
            }
        }
        if (subtitleFlush) {
            // not a full flush, don't use position at flush
            if (m_callbacks.delivererIsUnpaced() && m_sessionConfig._flushCapabilities == ABR_SESSION_CONFIG::FlushAllMedia) {
                // in this case, with unpaced deliverer by only flushing everything, the subtitle flush is really a full flush
                // @todo we should change the subtitle logic completely to do a reposition in this case
            }
        }
    }

    DeliveryPosition ProtocolCommon::queryDelivererPosition() {
        if (m_deliveryPositionStorage != NULL) {
            LOG_MESSAGE("Asking Deliverer for current playback position - using shared state");
            return m_deliveryPositionStorage->getDeliveryPosition();
        } else {
            // Should be impossible to get here, except in tests that have incomplete callback implementations
            LOG_ASSERT_ALWAYS("Unable to query delivery position");
            return DeliveryPosition();
        }
    }

    DeliveryPosition ProtocolCommon::getDelivererPosition(const bool inPositioningState) {
        DeliveryPosition delivererPosition = queryDelivererPosition();

        if(delivererPosition.sequenceId.isDefault() && inPositioningState) {
            LOG_MESSAGE("At positioning - Using cached playback position from last flush");
            delivererPosition = m_deliveryPositionAtLastFlush;
        }
        LOG_MESSAGE("Deliverer reported current playback position is " + porting::lexical_cast<porting::string>(delivererPosition.timeSinceAssetChange)
            + "ms, " + porting::lexical_cast<porting::string>(delivererPosition.timeSinceStartOfChunk)
            + "ms from start of last chunk, "
            + "time since last flush " + porting::lexical_cast<porting::string>(delivererPosition.timeSinceFlush)
            + (delivererPosition.sequenceId.isDefault() ? "ms" : "ms, last id was " + porting::lexical_cast<porting::string>(delivererPosition.sequenceId)));
        return delivererPosition;
    }

    void ProtocolCommon::handleCsmLicence(const AbsoluteTimeValue completionTime, const ABR_STREAM_TYPE streamType, const porting::shared_ptr<CsmLicense>& csmLicense) {
        porting::shared_ptr<Chunk> chunk(new ChunkCsmLicense(csmLicense, streamType));
        m_deliveryQueue.publish(chunk);
    }

    DurationMs ProtocolCommon::minTimeBetweenIframes() const {
        return m_minDelayBetweenIframesMs;
    }

    void ProtocolCommon::setRetuneType(RetuneType retuneType) {
        m_retuneType = retuneType;
    }

    void ProtocolCommon::setRetuneType(DurationMs livePosition) {
        if (m_sessionConfig._sessionType != ABR_SESSION_TYPE_PLAYBACK) {
            m_retuneType = RETUNE_TO_START_OF_REVIEW_BUFFER;
        } else if (FIRST_POSITION == m_positionState && m_positionCalc->getRequestedSeekFromPlaylistStart() == livePosition) {
            m_retuneType = RETUNE_TO_LIVE_POINT;
        } else {
            if (m_positionCalc->getRequestedSeekFromPlaylistStart() >= livePosition) {
                m_retuneType = RETUNE_TO_LIVE_POINT;
            } else {
                m_retuneType = RETUNE_TO_START_OF_REVIEW_BUFFER;
            }
        }
    }

    void ProtocolCommon::setRefreshStreamsOnSeek(bool refresh) {
        m_refreshStreamsOnSeek = refresh;
    }

    void ProtocolCommon::setRefreshSubchannelsOnSeek(bool refresh) {
        m_refreshSubchannelsOnSeek = refresh;
    }

    void ProtocolCommon::resetTimeSinceFlushOfCachedPosition() {
        m_deliveryPositionAtLastFlush.timeSinceFlush = 0;
    }

    bool ProtocolCommon::isTrickModeActive() const {
        return (m_currentTrickModeState.m_trickModeType != ABR_TRICK_MODE_TYPE_NONE);
    }

    iso13818_1::PCR ProtocolCommon::getPtsValue(MemoryPoolType pool, const unsigned char* dataBlock, size_t dataLen, iso13818_1::PCR& firstPTS, porting::vector<ABR_STREAM_DETAIL> &streamDetails, const bool isVod) {
        SEGMENT_PAYLOAD_TYPE type = TS_PAYLOAD;
        if(pool == AudioMemoryPool) {
            type = AUDIO_PAYLOAD;
        }
        if(pool == SubtitleMemoryPool) {
            type = SUBTITLE_TEXT;
        }
        porting::shared_ptr<porting::vector<char> > initSeg;
        SegmentParserPersistContainer persist;
        class tempSegmenter : public ChunkSegmenter
        {
            virtual void generateSegments(Chunk &chunk) {}
            virtual bool usesSoftwareDemux() { return true; }
            virtual porting::string getSegmenterName() const { return "TempSegmenter"; };
        };
        tempSegmenter segmenter;
        porting::shared_ptr<SegmentParserBase> parser = SegmentParserBase::factory(type, initSeg, persist, 0, segmenter, false, trick_mode::TrickModeConfiguration());

        iso13818_1::PCR ptsValue;
        ABR_CHUNK_INFO segmentInfo = {0};
        segmentInfo._firstPTS = ABR_PTS_90_KHZ_UNDEFINED;
        segmentInfo._info.referencePts = ABR_PTS_90_KHZ_UNDEFINED;
        bool isValid = true;

        switch(pool) {
        case VideoMemoryPool:
        {
            ABR_CIRCULAR_BUFFER_ENTRY entry = {0};
            entry.p_buff = const_cast<char*>(reinterpret_cast<const char*>(dataBlock));
            entry.buff_length = dataLen;

            parser->parse(entry, segmentInfo, isValid, true);

            if(parser->availabilityHasChanged()) {
                streamDetails = parser->getDetails();
            }
        }
        break;
        case SubtitleMemoryPool:
        {
            ScatterCursor sc;
            sc.addBuffer(dataBlock, dataLen);
            bool cueIsValid = false;
            static_cast<SubtitleSegmentParser*>(parser.get())->parse(sc, segmentInfo, isValid, cueIsValid, true);
            if(!isVod) {
                // only for live and growning vod, take into account cueIsValid
                isValid &= cueIsValid;
            }
        }
        break;
        case AudioMemoryPool:
        {
            ScatterCursor sc;
            sc.addBuffer(dataBlock, dataLen);
            parser->parse(sc, segmentInfo, isValid, true);
        }
            break;
        default:
            break;
        };

        if(isValid) {
            firstPTS = iso13818_1::PCR(segmentInfo._firstPTS, 0);
            ptsValue = iso13818_1::PCR(segmentInfo._info.referencePts, 0);
        }

        if ( NULL != segmentInfo._ecmLengths )
        {
            delete[] segmentInfo._ecmLengths;
        }
        if ( NULL != segmentInfo._ecms )
        {
            delete[] segmentInfo._ecms;
        }
        return ptsValue;
    }


} // namespace abr // LCOV_EXCL_LINE

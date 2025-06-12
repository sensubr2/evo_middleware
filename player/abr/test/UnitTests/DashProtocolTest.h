/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef DASHPROTOCOLTEST_H
#define DASHPROTOCOLTEST_H

#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "MockCallbacks.h"

#include "DashProtocol.h"
#include "DashFileParser.h"
#include "HlsProtocolTest.h" // for reuse
#include "AsyncCallbackHelper.h"
#include "IsoBmffSegmentParser.h"
#include "ChunkTsDemux.h"

namespace abr {

    class DashProtocolTestDeliveryQueue : public NullDeliveryQueue {
        DeliveryPositionStorageInterface* m_dpsi;
        void updatePosition() {
            if (m_dpsi != NULL) {
                DeliveryPosition position;
                position.timeSinceAssetChange = m_currentPositionSinceAssetChange;
                position.timeSinceFlush = m_currentPositionSinceFlush;
                position.timeSinceStartOfChunk = m_currentPositionSinceChunkStart;
                position.sequenceId = m_currentVideoSegmentId;
                position.label = m_latestLabel;
                m_dpsi->setDeliveryPosition(position);
            }
        }
    public:
        porting::vector<iso13818_1::PCR> chunksPcrs;

        DashProtocolTestDeliveryQueue() : m_dpsi(NULL) {}

        void setDeliveryPositionStorageInterface(DeliveryPositionStorageInterface* dpsi) {
            m_dpsi = dpsi;
        }

        virtual void publish(porting::shared_ptr<Chunk> &chunk) {
            if (!chunk->isSendInfoType()) {
                chunksPcrs.push_back(chunk->getReferencePcr());
            }

            if (chunk->isSendInfoType()) {
                if (chunk->isSendStatsType()) {
                    // report statistics
                } else if (chunk->isCsmLicenseType()) {
                    // license to deliver
                } else {
                    // delivery mode change
                }
            } else if (chunk->isFlushTrigger()) {
                // Retrieve the flushing chunk specifics
                SyncContext flushContext = static_cast<ChunkFlushTrigger*>(chunk.get())->getFlushContext();
                flushContext.notifyComplete();
                if(!chunk->isSubOnlyFlush()) {
                    if(chunk->getChunkType() == Chunk::ASSET_CHANGE) {
                        m_currentPositionSinceAssetChange = 0;
                    }
                    m_currentPositionSinceFlush = 0;
                    m_currentVideoSegmentId.initialise();
                    updatePosition();
                    m_videoEndReceived = false;
                }
            } else {
                switch (chunk->getChunkType()) {
                case Chunk::SEGMENT_VIDEO_END:
                    m_videoEndReceived = true;
                case Chunk::MISSING_VIDEO:
                    m_currentVideoSegmentId = chunk->getSegmentId();
                    updatePosition();
                    break;
                case Chunk::SEGMENT_SUBTITLE:
                    m_firstSubtitleChunkReceived = true;
                    break;
                case Chunk::SEGMENT_AUDIO:
                    m_firstAudioChunkReceived = true;
                    break;
                default:
                    break;
                }
            }
        }
        void setCurrentPosition(DurationMs sinceAssetChange, DurationMs sinceFlush, DurationMs sinceChunkStart) {
            m_currentPositionSinceAssetChange = sinceAssetChange;
            m_currentPositionSinceFlush = sinceFlush;
            m_currentPositionSinceChunkStart = sinceChunkStart;
            updatePosition();
        }
        void setCurrentSegmentIdAndLabel(unsigned long id,const porting::string& label) {
            m_currentVideoSegmentId = id;
            m_latestLabel = label;
            updatePosition();
        }
        bool hasFirstSubtitleChunkReceived() const {
            return m_firstSubtitleChunkReceived;
        }
        bool hasFirstAudioChunkReceived() const {
            return m_firstAudioChunkReceived;
        }
        bool hasVideoEndReceived() const {
            return m_videoEndReceived;
        }
    private:
        Primitive<DurationMs> m_currentPositionSinceAssetChange;
        Primitive<DurationMs> m_currentPositionSinceFlush;
        Primitive<DurationMs> m_currentPositionSinceChunkStart;
        Primitive<unsigned long, -1> m_currentVideoSegmentId;
        Primitive<bool, false> m_firstSubtitleChunkReceived;
        Primitive<bool, false> m_firstAudioChunkReceived;
        Primitive<bool, false> m_videoEndReceived;
        porting::string m_latestLabel;
    };

    class DashProtocolTestChunkSegmenter : public NullChunkSegmenter
    {
        iso13818_1::PCR refPcr;
    public:
        DashProtocolTestChunkSegmenter() : refPcr(0) {}
        virtual void generateSegments(Chunk &chunk) {
            DurationMs duration = 0;
            chunk.getDownloadableSegment()->getSegmentDurationMs(duration);
            refPcr += iso13818_1::PCR().fromMilliseconds(duration);
            chunk.setReferencePcr(refPcr);
        }
    };

    class DashProtocolTestChunkSegmenterProvider : public NullChunkSegmenterProvider {
        DashProtocolTestChunkSegmenter segmenter;
    public:
        virtual ChunkSegmenter &getSplitter() { return segmenter; }
    };

    class NullAsyncBridgeUnpacedWithLicenseCallback : public NullAsyncBridge {
        DeliveryPositionStorage m_deliveryPosition;

#ifndef ABR_INTERNAL_DRM_HANDLING
    public:
        struct TestPreProcessInfo {
            int drmMetadataEntriesCount;
            porting::vector<int> vDrmMetadataTypes;
            porting::vector<int> vDrmMetadataLengths;
            porting::vector<porting::vector<char> > vDrmMetadataEntries;
            porting::vector<porting::string> vDrmSystemIds;
        };

        virtual ABR_LICENSE_ACQUISITION_STATUS licenseAcquisition(const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreProcessInfo) {
            // copy the whole structure for future checks
            for(int i = 0; i < numberOfPreProcessInfo; ++i) {
                m_vPreProcessInfo.push_back(TestPreProcessInfo());
                m_vPreProcessInfo[i].drmMetadataEntriesCount = preProcessInfo[i].drmMetadataEntriesCount;
                if(preProcessInfo[i].drmMetadataTypes != NULL) {
                    m_vPreProcessInfo[i].vDrmMetadataTypes.insert(m_vPreProcessInfo[i].vDrmMetadataTypes.end(), &preProcessInfo[i].drmMetadataTypes[0], &preProcessInfo[i].drmMetadataTypes[0] + preProcessInfo[i].drmMetadataEntriesCount);
                }
                if(preProcessInfo[i].drmMetadataLengths != NULL) {
                    m_vPreProcessInfo[i].vDrmMetadataLengths.insert(m_vPreProcessInfo[i].vDrmMetadataLengths.end(), &preProcessInfo[i].drmMetadataLengths[0], &preProcessInfo[i].drmMetadataLengths[0] + preProcessInfo[i].drmMetadataEntriesCount);
                }
                for(int j = 0; j < preProcessInfo[i].drmMetadataEntriesCount; ++j) {
                    if(preProcessInfo[i].drmMetadataTypes[j] == ABR_DRM_METADATA_CENC_KEYID || preProcessInfo[i].drmMetadataTypes[j] == ABR_DRM_METADATA_CENC_PSSH_BOX) {
                        porting::vector<char> entry;
                        entry.insert(entry.begin(), &preProcessInfo[i].drmMetadataEntries[j][0], &preProcessInfo[i].drmMetadataEntries[j][0] + preProcessInfo[i].drmMetadataLengths[j]);
                        m_vPreProcessInfo[i].vDrmMetadataEntries.push_back(entry);
                    } else if( preProcessInfo[i].drmMetadataTypes[j] == ABR_DRM_METADATA_CENC_SYSTEM_ID ) {
                        m_vPreProcessInfo[i].vDrmSystemIds.push_back(preProcessInfo[i].drmMetadataEntries[j]);
                    }
                }
            }
            return ABR_LICENSE_ACQUISITION_NOT_NEEDED;
        }
    protected:
        int m_numberOfPreProcessInfo;
        porting::vector<TestPreProcessInfo> m_vPreProcessInfo;
#endif

    public:
        virtual bool delivererIsUnpaced() { return true; }

        virtual DeliveryPositionStorageInterface* getDeliveryPositionStorageInterface() {
            return &m_deliveryPosition;
        }
    };

    class DashProtocolTest : public ::testing::Test
    , public FragmentRequestCounter
    , public NullAsyncBridgeUnpacedWithLicenseCallback
    , public DocumentRequestCounter
    , public NullEventQueue
    , public DashProtocolTestDeliveryQueue
    , public NullBaseBandwidthPolicy
    , public NullTimeoutPolicy
    , public DashProtocolTestChunkSegmenterProvider {
    public:

        ::testing::NiceMock<MockAbrCallbacks> m_abrCallbacks;

        DashProtocolTest()
            : m_systemCounter(0)
            , m_deliveryClock(m_systemCounter)
            , m_bandwidthPolicy(m_systemCounter, m_deliveryClock, m_config, m_abrCallbacks) {

            m_httpHandles[ABR_STREAM_VIDEO] = HttpHandleWrapper::create(m_httpDownloadClient, VideoMemoryPool, 10000000, 0);
            m_httpHandles[ABR_STREAM_AUDIO] = HttpHandleWrapper::create(m_httpDownloadClient, AudioMemoryPool, 10000000, 0);
            m_httpHandles[ABR_STREAM_SUBTITLE] = HttpHandleWrapper::create(m_httpDownloadClient, SubtitleMemoryPool, 10000000, 0);
            // Initializing state context
            m_stateCtx.reset(new StateContext(m_config, *this, m_segmenterProvider, *this, *this, *this));
            m_stateCtx->getTransfer(VideoMemoryPool).m_handle = m_httpHandles[ABR_STREAM_VIDEO] ;
            m_stateCtx->getTransfer(AudioMemoryPool).m_handle = m_httpHandles[ABR_STREAM_AUDIO];
            m_stateCtx->getTransfer(SubtitleMemoryPool).m_handle =  m_httpHandles[ABR_STREAM_SUBTITLE];

            setDeliveryPositionStorageInterface(getDeliveryPositionStorageInterface());
        }

        ~DashProtocolTest() {
            m_httpHandles.clear();
        }

        virtual void SetUp();

        void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams);
        void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs);
        void setDlOffset(DashProtocol & p, uint64_t x) {p.m_mdatOffset = x;}
        void setupIframeOffsets(DashProtocol& p);
        ByteRange call_getNextTMDownloadPortion(DashProtocol& p, int32_t iframeIdx, bool sameSeg);

        //get next iframe index and max number of iframes to be downloaded from a current segment based on speed, segment size and available sample count.
        void call_getPerSegmentIframeCountDuringTrickmode(DashProtocol& p,int samplecount, int &iframesIndex,int &iframemax);

        void setDownloadMode(DashProtocol& p, DashProtocol::DownloadMode d) {p.m_downloadMode = d;}
        void byteRangeTrickModeSetup(DashProtocol& p) {
                    porting::shared_ptr<porting::vector<char> > spVec(new porting::vector<char>);
                    spVec->push_back('c');
                    porting::shared_ptr<SegmentCount> segCount(new SegmentCount(0, 4, 4));
                    SegmentParserPersistContainer container;
                    deliverer::demux::ChunkTsDemux demux(iso13818_1::PCR(0));
                    porting::shared_ptr<SegmentParserBase> segmentParser(
                        new IsoBmffSegmentParser(spVec, demux));
                    porting::shared_ptr<SegmentParserBase> segmentParserDecrypt =
                    SegmentParserBase::factory(
                    ISO_BMFF_BOX_PAYLOAD,
                    spVec,
                    container,
                    1ul,
                    segmentParser->getSplitter(),
                    false,
                    trick_mode::TrickModeConfiguration());
                    p.m_streamState[ABR_STREAM_VIDEO].resetDownloadableSegmentDecrypt(new DownloadableSegment(segCount ,ByteRangeUri(),"", 1ul,
                            "1000", 1000000, segmentParserDecrypt, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_VIDEO, false ,0, true));
        }

        Primitive<ReviewBufferExpiryNotificationState> getBufferStarvationNotificationState(porting::auto_ptr<DashProtocol>& protocol);

        void documentTransferComplete(porting::auto_ptr<DashProtocol>& protocol,
                                        const AbsoluteTimeValue completionTime,
                                        const porting::vector<char>& document,
                                        const ABR_STREAM_TYPE streamType,
                                        const porting::string& responseTime,
                                        const porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeader);

        void determineNextSegment(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType, porting::string& streamLabel, porting::uint64_t &nextSegment);

        bool hasNextFragmentToDownload(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType, porting::uint64_t &segmentId);

        void setupStateFor_isTheNextSegmentFromDifferentPeriod(porting::auto_ptr<DashProtocol>& protocol,
                                                               ABR_STREAM_TYPE streamType,
                                                               porting::vector<int>& ifSegQueue,
                                                               int currentDownload,
                                                               int nextDownload);
        bool isTheNextSegmentFromDifferentPeriod(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE a, uint64_t b=DashProtocol::INVALID_SEGMENT, uint64_t c=DashProtocol::INVALID_SEGMENT);

        bool needReloadToGetAudioOrSubtitle(porting::auto_ptr<DashProtocol>& protocol);

        bool startNextFragmentDownload(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType,
            AbsoluteTimeValue currentTime, porting::uint64_t segmentNum, DurationMs requestDelay = 0);

        void fragmentTransferComplete(porting::auto_ptr<DashProtocol>& protocol, const AbsoluteTimeValue arrivedTime,
            const HttpHandleWrapper::Ptr& handle, const Fragment& fragment, const ABR_STREAM_TYPE streamType, const BitsPerSecond transferRate,
            const BitsPerSecond xBitrate, const Padding& padding, crypt::InitializationVector ivOverride, bool httpDiscontinuityRaised);

        void fragmentTransferComplete(porting::auto_ptr<DashProtocol>& protocol, const HttpHandleWrapper::Ptr& handle,
            const Fragment& fragment, const ABR_STREAM_TYPE streamType, const BitsPerSecond bitRateCommon = 64000);

        bool handleNextPiece(porting::auto_ptr<DashProtocol>& protocol, const AbsoluteTimeValue arrivedTime, const PreprocessInfo& preProcessingInfo,
            const ABR_PTS_90_KHZ referencePts, const ABR_STREAM_TYPE streamType, const int preprocessResult);

        void positionPhase2(porting::auto_ptr<DashProtocol>& protocol, const AbsoluteTimeValue now);

        void streamingFragmentTransferComplete(porting::auto_ptr<DashProtocol>& protocol, const AbsoluteTimeValue arrivedTime,
            const HttpHandleWrapper::Ptr& handle, const Fragment& fragment, const ABR_STREAM_TYPE streamType, const bool missingData);

        void postEndOfStreamIfAtEnd(porting::auto_ptr<DashProtocol>& protocol);
        const ABR_CHUNK_INFO& getSegmentInfo(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType = ABR_STREAM_VIDEO);

        void removeStreamLabel(porting::auto_ptr<DashProtocol>& protocol, const ABR_STREAM_TYPE streamType);

        void setStreamLabel(porting::auto_ptr<DashProtocol>& protocol, const ABR_STREAM_TYPE streamType, const porting::string& label);

        porting::string getStreamLabel(porting::auto_ptr<DashProtocol>& protocol, const ABR_STREAM_TYPE streamType);

        RetuneType getRetuneType(porting::auto_ptr<DashProtocol>& protocol);

        void setRetuneType(porting::auto_ptr<DashProtocol>& protocol, RetuneType retuneType);

        virtual void handleStartOfAssetDownload(ABR_ASSET_INFO assetInfo);
        virtual void handleAssetDetailChange(ABR_ASSET_INFO assetInfo);
        virtual void handleSegmentUriDetails(const ABR_URI_LIST* uriList);

        virtual ABR_PERIOD_TRANSITION_OPTION handlePeriodTransition(const ABR_STREAM_TYPE streamType, const porting::string& previousPeriodId, const porting::string& periodId);

        bool isEndSlot(porting::auto_ptr<DashProtocol>& protocol);

#ifndef ABR_INTERNAL_DRM_HANDLING
        void checkLicenseAcquisitionCallbackResults(const porting::vector<TestPreProcessInfo>& expectedPreProcessInfo);
#endif

        const DurationMs getSeekPositionFromStartOfPlaylist(porting::auto_ptr<DashProtocol>& protocol) const;

        void flush(porting::auto_ptr<DashProtocol>& protocol);

        bool isIndexSegmentReady(porting::auto_ptr<DashProtocol>& protocol, porting::string &streamLabel);
        uint64_t getAvailabilityStartTime(porting::auto_ptr<DashProtocol>& protocol);

        porting::string getCurrentDownloadStreamLabel(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType);
        porting::uint64_t getCurrentDownloadSegmentId(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType);
        void setCurrentDownloadSegmentId(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType, porting::uint64_t segmentId);
        void fragmentTransferFailed(porting::auto_ptr<DashProtocol>& protocol, const AbsoluteTimeValue time, const HttpHandleWrapper::Ptr& handle, const ABR_ASYNC_RESULT result, const int code, const ABR_STREAM_TYPE stream);
        size_t getNumberOfPartialFragments(porting::auto_ptr<DashProtocol>& protocol);
        Fragment readFragmentFromFile(porting::string filePath, unsigned int offset, unsigned int size);

        bool hasNecessaryIndexSegments(porting::auto_ptr<DashProtocol>& protocol);

        porting::auto_ptr<DashProtocol> makeProtocol(const porting::string &testMpd, enum ABR_SESSION_TYPE sessionType, const porting::string responseTime="");
        void setNumberOfRetries(porting::auto_ptr<DashProtocol>& protocol, unsigned int Count);
        int getNumberOfRetries(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType);
        bool isSlotEnabled(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType);
        bool slotHasMissingData(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType);
        DurationNanos getHangoverNanos(porting::auto_ptr<DashProtocol>& protocol, ABR_STREAM_TYPE streamType);
        void doReloadPlaylist(porting::auto_ptr<DashProtocol>& protocol, const AbsoluteTimeValue now, const DurationMs delay);
        void doDocumentTransferComplete(porting::auto_ptr<DashProtocol>& protocol, const porting::string &mpdPath);
        void doDocumentTransferComplete(porting::auto_ptr<DashProtocol>& protocol, const porting::string &mpdPath, UtcTimeInstant& responseTime);
        DurationMs getMinimumUpdatePeriod(porting::auto_ptr<DashProtocol>& protocol);
        bool canNextSlotBeCompletedWithCurrentManifest(porting::auto_ptr<DashProtocol>& protocol);

        void executeEncodedSteps(porting::auto_ptr<DashProtocol> &protocol,
                                 const porting::string &sequence,
                                 const porting::vector<porting::string> &mpd_files,
                                 const UtcTimeInstant l_instant_start);

    protected:
        ConfigStruct m_config;
        SystemCounter m_systemCounter;
        deliverer::DeliveryClock m_deliveryClock;
        BandwidthPolicy m_bandwidthPolicy;

        // Postfix expression made of vector of strings for e.g:
        // ["type","audio","lang","eng","and","type","sub","or"]
        // selects english audio and first subtitle.
        porting::vector<porting::string> m_streamSelectorRpn;
        
        AllocatingDummyAsyncDownloadClient m_httpDownloadClient;
        porting::map<ABR_STREAM_TYPE, HttpHandleWrapper::Ptr> m_httpHandles;
        porting::vector<abr_uint16_t> m_stream_ids; // Vector of stream id's, to make sure the parser gives us unique ones.
        ABR_ASSET_TYPE m_assetType;
        DurationMs m_assetDurationMs;
        unsigned int m_trickModeAvailable;
        bool m_refreshStreamCallbackIsCalled;
        bool m_refreshSubchannelCallbackIsCalled;
        porting::vector<ABR_SUBCHANNEL_DETAIL> m_refreshSubchannelsResult;
        porting::vector<ABR_STREAM_DETAIL> m_refreshStreamsResult;
        NullChunkSegmenterProvider m_segmenterProvider;
        porting::shared_ptr<StateContext> m_stateCtx;
        porting::map<porting::string, ABR_PERIOD_TRANSITION_OPTION> m_periodSkipResponses;
        unsigned int m_periodTransitionCallCount;
        porting::vector<ABR_SEGMENT_INIT_INFO> m_segmentRange;
        porting::vector<porting::string> m_initUrlList;
        unsigned int m_uriListCount;
        porting::vector<ABR_IFRAME_SEGMENT_INFO> m_iframeSegmentList;
    };
} // abr

#endif

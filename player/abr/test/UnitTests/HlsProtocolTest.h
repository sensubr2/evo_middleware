/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef HLSPROTOCOLTEST_H
#define HLSPROTOCOLTEST_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "MockCallbacks.h"

#include "HlsProtocol.h"
#include "M3u8FileParser.h"
#include "AsyncCallbackHelper.h"
#include "DeliveryPosition.h"
#include "DeliveryClock.h"
#include "ChunkSendInfo.h"

namespace abr {

class FragmentRequestCounter: public IFragmentRequester {
public:
    virtual void beginFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
                IFragmentRequesterProgressNotificator* requesterProgressNotificator,
                const PreprocessInfo& preprocessInfo,
                porting::string referenceId)
    {
        m_preprocessInfo.clone(preprocessInfo);
        switch(pool) {
        case VideoMemoryPool:
            m_videoSegmentUri = source;
            m_videoTransfers++;
            m_videoFragmentTransferRequested = true;
            break;
        case AudioMemoryPool:
            m_audioSegmentUri = source;
            m_audioTransfers++;
            m_audioFragmentTransferRequested = true;
            break;
        case SubtitleMemoryPool:
            m_subtitleSegmentUri = source;
            m_subtitleTransfers++;
            m_subtitleFragmentTransferRequested = true;
            break;
        default:
            LOG_ASSERT_ALWAYS("Unknown pool type");
            break;
        }
    }

    virtual porting::shared_ptr<CancellableWorkFunctor> deferredFragmentTransfer(MemoryPoolType pool, const ByteRangeUri& source, const Uri& parent,
        IFragmentRequesterProgressNotificator* requesterProgressNotificator,
        const PreprocessInfo& preprocessInfo, const DurationMs delayBeforeTransfer,
        porting::string referenceId)
    {
        m_preprocessInfo.clone(preprocessInfo);
        switch(pool) {
        case VideoMemoryPool:
            m_videoSegmentUri = source;
            m_videoTransfers++;
            m_videoFragmentTransferRequested = true;
            break;
        case AudioMemoryPool:
            m_audioSegmentUri = source;
            m_audioTransfers++;
            m_audioFragmentTransferRequested = true;
            break;
        case SubtitleMemoryPool:
            m_subtitleSegmentUri = source;
            m_subtitleTransfers++;
            m_subtitleFragmentTransferRequested = true;
            break;
        default:
            LOG_ASSERT_ALWAYS("Unknown pool type");
            break;
        }
        return porting::shared_ptr<CancellableWorkFunctor>(new TestCancellableWorkFunctor());
    }

    bool fragmentTransfersRequested(ABR_STREAM_TYPE streamType) {
        bool requested = false;
        if(streamType == ABR_STREAM_VIDEO) {
            requested = m_videoFragmentTransferRequested;
            m_videoFragmentTransferRequested = false;
        }
        if(streamType == ABR_STREAM_AUDIO) {
            requested = m_audioFragmentTransferRequested;
            m_audioFragmentTransferRequested = false;
        }
        if(streamType == ABR_STREAM_SUBTITLE) {
            requested = m_subtitleFragmentTransferRequested;
            m_subtitleFragmentTransferRequested = false;
        }
        return requested;
    }
protected:
    PreprocessInfo m_preprocessInfo;

    ByteRangeUri m_videoSegmentUri;
    ByteRangeUri m_audioSegmentUri;
    ByteRangeUri m_subtitleSegmentUri;

    Primitive<int, 0> m_videoTransfers;
    Primitive<int, 0> m_audioTransfers;
    Primitive<int, 0> m_subtitleTransfers;

    Primitive<bool, false> m_videoFragmentTransferRequested;
    Primitive<bool, false> m_audioFragmentTransferRequested;
    Primitive<bool, false> m_subtitleFragmentTransferRequested;
};

class DocumentRequestCounter: public IDocumentRequester {
public:
    virtual void beginDocumentTransfer(MemoryPoolType pool, const UriPair& source,  const Uri& parent,
        IDocumentRequesterProgressNotificator* requesterProgressNotificator) {

        if(pool == VideoMemoryPool) {
            m_videoDocumentTransfers++;
            m_videoDocumentUri = source;
            m_videoDocumentTransferRequested = true;
        }
        if(pool == AudioMemoryPool) {
            m_audioDocumentTransfers++;
            m_audioDocumentUri = source;
            m_audioDocumentTransferRequested = true;
        }
        if(pool == SubtitleMemoryPool) {
            m_subtitleDocumentTransfers++;
            m_subtitleDocumentUri = source;
            m_subtitleDocumentTransferRequested = true;
        }
    }

    virtual void reloadPlaylist(MemoryPoolType pool, const UriPair& source, const Uri& parent,
        IDocumentRequesterProgressNotificator* requesterProgressNotificator) {
        // reload and document transfer are the same to the tests
        beginDocumentTransfer(pool, source, parent, NULL);
    }

    virtual porting::shared_ptr<CancellableWorkFunctor> delayReloadPlaylist(MemoryPoolType pool, AbsoluteTimeValue reloadTime,
                const UriPair& source, const Uri& parent, IDocumentRequesterProgressNotificator* requesterProgressNotificator) {
        // reload and document transfer are the same to the tests
        m_reloadTime = reloadTime;
        beginDocumentTransfer(pool, source, parent, NULL);
        return porting::shared_ptr<CancellableWorkFunctor>(new TestCancellableWorkFunctor());
    }

    // Return the playlist reload time.
    AbsoluteTimeValue getReloadTime()
    {
        return m_reloadTime;
    }

    bool documentTransfersChanged(ABR_STREAM_TYPE streamType) {
        bool changed = false;
        if(streamType == ABR_STREAM_VIDEO) {
            changed = m_videoDocumentTransfers != m_lastCheckedVideoDocumentTransfers;
            m_lastCheckedVideoDocumentTransfers = m_videoDocumentTransfers;
        }
        if(streamType == ABR_STREAM_AUDIO) {
            changed = m_audioDocumentTransfers != m_lastCheckedAudioDocumentTransfers;
            m_lastCheckedAudioDocumentTransfers = m_audioDocumentTransfers;
        }
        if(streamType == ABR_STREAM_SUBTITLE) {
            changed = m_subtitleDocumentTransfers != m_lastCheckedSubtitleDocumentTransfers;
            m_lastCheckedSubtitleDocumentTransfers = m_subtitleDocumentTransfers;
        }
        return changed;
    }

    bool documentTransfersRequested(ABR_STREAM_TYPE streamType) {
        bool requested = false;
        if(streamType == ABR_STREAM_VIDEO) {
            requested = m_videoDocumentTransferRequested;
            m_videoDocumentTransferRequested = false;
        }
        if(streamType == ABR_STREAM_AUDIO) {
            requested = m_audioDocumentTransferRequested;
            m_audioDocumentTransferRequested = false;
        }
        if(streamType == ABR_STREAM_SUBTITLE) {
            requested = m_subtitleDocumentTransferRequested;
            m_subtitleDocumentTransferRequested = false;
        }
        return requested;
    }

protected:
    Primitive<AbsoluteTimeValue> m_reloadTime;

    UriPair m_videoDocumentUri;
    UriPair m_audioDocumentUri;
    UriPair m_subtitleDocumentUri;

    Primitive<int, 0> m_videoDocumentTransfers;
    Primitive<int, 0> m_audioDocumentTransfers;
    Primitive<int, 0> m_subtitleDocumentTransfers;

    Primitive<int, 0> m_lastCheckedVideoDocumentTransfers;
    Primitive<int, 0> m_lastCheckedAudioDocumentTransfers;
    Primitive<int, 0> m_lastCheckedSubtitleDocumentTransfers;

    Primitive<bool, false> m_videoDocumentTransferRequested;
    Primitive<bool, false> m_audioDocumentTransferRequested;
    Primitive<bool, false> m_subtitleDocumentTransferRequested;
};

class HlsTestDeliveryQueue : public NullDeliveryQueue {
private:
    BandwidthPolicy& m_bandwidthPolicy;
    Primitive<bool, false> m_firstChunkReceived;
    Primitive<bool, false> m_firstSubtitleChunkReceived;
    Primitive<bool, false> m_firstAudioChunkReceived;
    Primitive<bool, false> m_segmentVideoEndReceived;
    Primitive<DurationMs> m_currentPositionSinceAssetChange;
    Primitive<DurationMs> m_currentPositionSinceFlush;
    Primitive<DurationMs> m_currentPositionSinceChunkStart;
    Primitive<unsigned long, -1> m_currentChunkId;

    DeliveryPositionStorageInterface* m_dpsi;
    void updatePosition() {
        if (m_dpsi != NULL) {
            DeliveryPosition position;
            position.timeSinceAssetChange = m_currentPositionSinceAssetChange;
            position.timeSinceFlush = m_currentPositionSinceFlush;
            position.timeSinceStartOfChunk = m_currentPositionSinceChunkStart;
            position.sequenceId = m_currentChunkId;
            m_dpsi->setDeliveryPosition(position);
        }
    }
public:
    HlsTestDeliveryQueue(BandwidthPolicy &bandwidthPolicy)
        : m_bandwidthPolicy(bandwidthPolicy)
        , m_dpsi(NULL)
    {
    }

    void setDeliveryPositionStorageInterface(DeliveryPositionStorageInterface* dpsi) {
        m_dpsi = dpsi;
    }

    virtual void publish(porting::shared_ptr<Chunk> &chunk) {
        if(chunk->isFlushTrigger()) {
            if(chunk->isSubOnlyFlush()) {
                porting::list< porting::shared_ptr<Chunk> > tmpList;
                for (porting::list< porting::shared_ptr<Chunk> >::iterator iter = m_chunks.begin(); iter != m_chunks.end(); ++iter) {
                    if(iter->get()->getChunkType() != Chunk::SEGMENT_SUBTITLE) {
                        tmpList.push_back(*iter);
                    }
                }
                m_chunks.clear();
                m_chunks = tmpList;
                tmpList.clear();
                for (porting::list< porting::shared_ptr<Chunk> >::iterator iter = m_ingestedChunks.begin(); iter != m_ingestedChunks.end(); ++iter) {
                    if(iter->get()->getChunkType() != Chunk::SEGMENT_SUBTITLE) {
                        tmpList.push_back(*iter);
                    }
                }
                m_ingestedChunks.clear();
                m_ingestedChunks = tmpList;
            } else {
                // Retrieve the flushing chunk specifics
                SyncContext flushContext = static_cast<ChunkFlushTrigger*>(chunk.get())->getFlushContext();
                m_bandwidthPolicy.resetBufferDurationMs();
                if(chunk->getChunkType() == Chunk::ASSET_CHANGE) {
                    m_currentPositionSinceAssetChange = 0;
                }
                m_currentPositionSinceFlush = 0;
                m_currentChunkId.initialise();
                updatePosition();
                flushContext.notifyComplete();

                m_chunks.clear();
                m_ingestedChunks.clear();
                m_firstChunkReceived = false;
            }
        } else if(chunk->isSendInfoType()) {
                porting::shared_ptr<ChunkSendInfo>& infoChunk = reinterpret_cast<porting::shared_ptr<ChunkSendInfo>& >(chunk);
                if (infoChunk->hasPrivateHeader()) {
                    m_chunks.push_back(chunk);
                    m_firstChunkReceived = true;
                }
        } else {
            switch (chunk->getChunkType()) {
            case Chunk::SEGMENT_VIDEO_END:
                m_currentChunkId = chunk->getSegmentId();
                updatePosition();
                m_segmentVideoEndReceived = true;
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
            m_chunks.push_back(chunk);
            m_firstChunkReceived = true;
        }
    }

    void setCurrentPosition(DurationMs sinceAssetChange, DurationMs sinceFlush, DurationMs sinceChunkStart) {
        m_currentPositionSinceAssetChange = sinceAssetChange;
        m_currentPositionSinceFlush = sinceFlush;
        m_currentPositionSinceChunkStart = sinceChunkStart;
        updatePosition();
    }
    void setCurrentSegmentId(unsigned long id) {
        m_currentChunkId = id;
        updatePosition();
    }
    bool hasFirstChunkReceived() const {
        return m_firstChunkReceived;
    }
    bool hasFirstSubtitleChunkReceived() const {
        return m_firstSubtitleChunkReceived;
    }
    bool hasFirstAudioChunkReceived() const {
        return m_firstAudioChunkReceived;
    }
    bool hasSegmentVideoEndReceived() const {
        return m_segmentVideoEndReceived;
    }
    typedef porting::list< porting::shared_ptr<Chunk> > ChunkList;
    ChunkList m_chunks;
    ChunkList m_ingestedChunks;

    size_t getTotalIngestedCount() const { return m_chunks.size() + m_ingestedChunks.size(); }
    size_t getChunksCount() const { return m_chunks.size(); }
};

class HlsProtocolTestAsyncBridge : public NullAsyncBridge {
protected:
    ABR_DELIVERY_MODE m_protocolDeliveryMode;
    Primitive<RETRIEVAL_ERROR_ACTION, ABR_RETRIEVAL_ERROR_CALLBACK_UNSET> m_retryActionOnError;
    DeliveryPositionStorage m_deliveryPosition;
public:
    virtual void changeDeliveryMode(const ABR_DELIVERY_MODE newDeliveryMode) {
        m_protocolDeliveryMode = newDeliveryMode;
    }
    virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo) { 
        return m_retryActionOnError;
    }
    virtual DeliveryPositionStorageInterface* getDeliveryPositionStorageInterface() { return &m_deliveryPosition; }
};

class HlsProtocolTest
    : public ::testing::Test
    , public FragmentRequestCounter
    , public HlsProtocolTestAsyncBridge
    , public DocumentRequestCounter
    , public NullEventQueue
    , public HlsTestDeliveryQueue
    , public NullChunkSegmenterProvider
{
    ::testing::NiceMock<MockAbrCallbacks> m_abrCallbacks;
public:
    HlsProtocolTest(const int startBehaviour = 0, const int tarTuneTime = 0);
    ~HlsProtocolTest();
    virtual void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs);
    virtual void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams);
    virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const ABR_STATUS abrStatus);
    virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus);
    virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_INDEXING_STATUS *downloadStatusInfo);
    virtual void handleStartOfAssetDownload(ABR_ASSET_INFO assetInfo);
    virtual void handleAssetDetailChange(ABR_ASSET_INFO assetInfo);
    virtual void handleEndOfAssetDownload();
    virtual void handleReviewBufferExpiring(const DurationMs expiringInMs);
    virtual void goToIdleState(bool seekable, bool usePendingSeek = true);

    virtual AbsoluteTimeValue getCurrentTime() const { return m_liveClock; }
protected:
    porting::auto_ptr<HlsProtocol> initialiseAndTune(const porting::string& masterUrl, const porting::string& masterPlaylistDocument);
    void deliverPlaylist(porting::auto_ptr<HlsProtocol>& protocol, const porting::string& playlist, ABR_STREAM_TYPE streamType,
                         bool expectedIsLive, DurationMs expectedSegmentDuration,
                         porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders);
    bool deliverSegment(porting::auto_ptr<HlsProtocol>& protocol, ABR_PTS_90_KHZ referencePts, ABR_STREAM_TYPE streamType);
    porting::auto_ptr<HlsProtocol> tuneAndDeliverPlaylist(const porting::string& masterPlaylist, porting::string& mediaPlaylist);

    void finishSegment(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType, const Padding& padding = DummyPadding);
    void cancelSegment(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType, bool fragmentSizeIssue = false);
    void missingSegment(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType);
    void unavailableSegment(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType);
    void missingPlaylist(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType);

    void dispatchFrame(porting::auto_ptr<HlsProtocol>& protocol);

    void checkReloadRequired(porting::auto_ptr<HlsProtocol>& protocol,
                             const AbsoluteTimeValue currentTime,
                             const porting::string& label,
                             const ABR_STREAM_TYPE streamType,
                             const bool gotSameRangeAndRetrying,
                             const bool expectedResult,
                             const AbsoluteTimeValue &expectedNextReloadTime,
                             const DurationMs& expectedTimeSinceLastReload,
                             const AbsoluteTimeValue& expectedReloadTime,
                             const int expectedPlaylistTransfers);

    void checkDelayedReload(AbsoluteTimeValue expectedDelayedReloadTime);
    void addEncryptedNal(porting::auto_ptr<HlsProtocol>& protocol, ENCRYPTED_NAL nal);
    void clearEncryptedNals(porting::auto_ptr<HlsProtocol>& protocol);
    void extractEncryptedNals(porting::auto_ptr<HlsProtocol>& protocol, const ABR_HTTP_TRANSFER_PIECE& piece);
    SEGMENT_PAYLOAD_TYPE getSegmentParserPayloadType(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType);
    const ABR_CHUNK_INFO& getSegmentInfo(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType) const;
    const ABR_DELIVERY_MODE& getActiveDeliveryMode(porting::auto_ptr<HlsProtocol>& protocol) const;
    porting::vector<ENCRYPTED_NAL>* getEncryptedNals(porting::auto_ptr<HlsProtocol>& protocol);
    encryptedPortions* getEncryptedPortionsVideo(porting::auto_ptr<HlsProtocol>& protocol);
    void setDemuxPids(porting::auto_ptr<HlsProtocol>& protocol, const unsigned short videoPid, const unsigned short audioPid);
    void setVideoBuffer(porting::auto_ptr<HlsProtocol>& protocol, unsigned char* buffer);
    void incrementLiveClock(DurationMs increase = 500);
    void jumpLiveClock(AbsoluteTimeValue newTime);
    void ingestNextChunk();
    const RetuneType getRetuneType(porting::auto_ptr<HlsProtocol>& protocol) const;
    void setRetryActionOnError(const RETRIEVAL_ERROR_ACTION retryActionOnError);
    const bool lastPlaylistGoesBackwards(porting::auto_ptr<HlsProtocol>& protocol, const ABR_STREAM_TYPE streamType) const;
    const unsigned int getReloadRetryCountForNonNRT(porting::auto_ptr<HlsProtocol>& protocol, const ABR_STREAM_TYPE streamType) const;
    void flush(porting::auto_ptr<HlsProtocol>& protocol);
    const DeliveryPosition getDeliveryPositionForLastSeek(porting::auto_ptr<HlsProtocol>& protocol) const;
    const DeliveryPosition getDeliveryPositionAtLastFlush(porting::auto_ptr<HlsProtocol>& protocol) const;
    bool shouldTimeoutEarlyToAvoidStarvation(const DurationMs elapsedTransferTime, const DurationMs totalTimeout, const BitsPerSecond estimatedTransferRate, const DurationMs estimatedTimeRemainingMs);
    void updateCurrentPlaylist(porting::auto_ptr<HlsProtocol>& protocol, porting::string& bitrate);

    ConfigStruct m_config;
    Primitive<DurationMs, 3000> m_tuneBlockDuration;
    porting::vector<ABR_SUBCHANNEL_DETAIL> m_refreshSubchannelsResult;
    porting::vector<porting::string> m_refreshSubchannelsResultNames;
    DurationMs m_refreshSubchannelsResultBlockDuration;
    unsigned long m_currentlyUsedSubchannel;

    AllocatingDummyAsyncDownloadClient m_httpDownloadClient;
    porting::map<ABR_STREAM_TYPE, HttpHandleWrapper::Ptr> m_httpHandles;

    porting::vector<porting::pair<abr_uint16_t, ABR_STREAM_TYPE> > m_refreshStreamsResult;

    porting::map<ABR_STREAM_TYPE, abr_uint16_t> m_selectedStreamIds;

    Primitive<bool> m_seenStartOfAssetDownload;
    Primitive<bool> m_seenChangeOfAssetDetail;
    Primitive<bool> m_seenEndOfAssetDownload;
    Primitive<ABR_ASSET_TYPE> m_assetType;
    Primitive<DurationMs> m_assetDuration;
    Primitive<unsigned int> m_trickModeAvailable;

    Primitive<bool> m_seenFirstSegment;
    Primitive<bool> m_seenLastSegment;

    Primitive<bool> m_selectAllSubchannels;

    SystemCounter m_systemCounter;
    deliverer::DeliveryClock m_deliveryClock;
    BandwidthPolicy m_bandwidthPolicy;

    AbsoluteTimeValue m_liveClock;

    porting::string m_targetLanguage;
    // Flag to select default streams if no stream matches the target language
    Primitive<bool, true> m_selectDefaultStreams;

    Primitive<bool> m_seenReviewBufferExpiry;
    Primitive<DurationMs> m_lastReviewBufferExpiry;
    Primitive<bool, false> m_goneToIdleState;

    Primitive<ABR_STATUS, ABR_STATUS_NOT_A_PROBLEM> m_contentRetrievalError;
    Primitive<ABR_STATUS, ABR_STATUS_NOT_A_PROBLEM> m_indexingRetrievalError;
    ABR_DOWNLOADED_INDEXING_STATUS m_indexingDownloadStatusInfo;
    porting::shared_ptr<StateContext> m_dummyCtx;
};

class HlsProtocolTestWithTuneTime : public HlsProtocolTest {
public:
    HlsProtocolTestWithTuneTime() {
        m_config.config._selection._tune._targetDeadlineMs = 2000;
    }
};

class HlsProtocolTestWithUnpacedDelivery : public HlsProtocolTest {
public:
    HlsProtocolTestWithUnpacedDelivery() {
    }

    virtual bool delivererIsUnpaced() { return true; }
};

class HlsProtocolTest_startFromFirst : public HlsProtocolTest {
public:
    HlsProtocolTest_startFromFirst()
    : HlsProtocolTest(ABR_CHOOSE_FIRST_BITRATE) {
    }

    virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo) {
        return ABR_RETRY; 
    }
};

class HlsProtocolTest_startFromFirstWithTuneTime : public HlsProtocolTest {
public:
    HlsProtocolTest_startFromFirstWithTuneTime()
        : HlsProtocolTest(ABR_CHOOSE_FIRST_BITRATE, 2000) {
    }

    virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS* downloadStatusInfo) {
        return ABR_RETRY;
    }
};

} // namespace abr

#endif

#endif

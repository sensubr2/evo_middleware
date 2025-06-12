/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef MOCKCALLBACKS_H
#define MOCKCALLBACKS_H

#include "GtestHelper.h"
#include "gmock/gmock.h"

#include "ConsumerCallback.h"

#ifdef WIN32
// Disable warning C4373: previous versions of the compiler did not override when parameters only differed by const/volatile qualifiers
#pragma warning( push )
#pragma warning( disable : 4373  )
#endif

namespace abr {
    /**
     * GMocked callback class mocking the main callbacks inside ABR code
     */
    struct MockAbrCallbacks : public ReceiverCallback, public PreprocessorCallback, public DelivererCallback
    {
        // ConsumerStatusCallback
        MOCK_METHOD1(handleStatusNotification, void(const ABR_STATUS status));
        MOCK_METHOD1(handleStatistics, void(ABR_FEEDBACK_DETAIL &feedback));
        MOCK_METHOD2(checkUrlProximity, int(const char *url, int *localThreshold));
        MOCK_METHOD2(handleProximityChange, ABR_HANDLE_PROXIMITY_CHANGE_RETURNS(const int oldProximity, const int newProximity));
        // ReceiverCallback
        MOCK_METHOD1(handleStartOfAssetDownload, void(ABR_ASSET_INFO assetInfo));
        MOCK_METHOD0(handleEndOfAssetDownload, void());
        MOCK_METHOD3(refreshSubchannelsCallback, void(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs));
        MOCK_METHOD1(handleReviewBufferExpiring, void(const DurationMs expiringInMs));
        MOCK_METHOD1(handleIndexingRetrievalError, RETRIEVAL_ERROR_ACTION(const ABR_STATUS abrStatus));
        MOCK_METHOD1(handleContentRetrievalError, RETRIEVAL_ERROR_ACTION(const ABR_STATUS abrStatus));
        MOCK_METHOD2(handleContentRetrievalErrorEx, RETRIEVAL_ERROR_ACTION(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo));
        MOCK_METHOD2(handleIndexingRetrievalErrorEx, RETRIEVAL_ERROR_ACTION(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_INDEXING_STATUS *downloadStatusInfo));
        MOCK_METHOD1(handleAssetDetailChange, void(ABR_ASSET_INFO assetInfo));
        MOCK_METHOD3(handlePeriodTransition, ABR_PERIOD_TRANSITION_OPTION(const ABR_STREAM_TYPE streamType, const porting::string& previousPeriodId, const porting::string& periodId));
        MOCK_METHOD1(handleSegmentUriDetails, void(const ABR_URI_LIST* uriList));
        // PreprocessorCallback
        MOCK_METHOD2(preProcessChunk, int(ABR_CIRCULAR_BUFFER_ENTRY *const chunk, ABR_PREPROCESS_INFO *preProcessInfo));
        MOCK_METHOD6(preProcessAsync, int(const ABR_PREPROCESS_INFO *const preProcessInfo,
                                    const unsigned char *const sourceData,
                                    unsigned char *const intermediateBuffer,
                                    unsigned char *const destinationBuffer,
                                    const unsigned long dataLength,
                                    ABR_PREPROCESS_RESULT *const result));
        MOCK_METHOD1(handleKeyUriChange, void(const char *const keyUri));
        MOCK_METHOD2(licenseAcquisition, ABR_LICENSE_ACQUISITION_STATUS(const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreProcessInfo));
        MOCK_METHOD2(refreshStreamsCallback, void(ABR_STREAM_DETAIL *streams, const int noOfStreams));
        MOCK_METHOD2(seekComplete, void(const ABR_SEEK_BOUNDARY_CLIPPING, const DurationMs));
        // DemuxDelivererCallback
        MOCK_METHOD2(handleAudio, void(const ABR_PES *const pes, const unsigned int streamFlags));
        MOCK_METHOD3(handleDemuxDataAvailable, void(const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig));
        MOCK_METHOD3(handleH264Video, void(const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount));
        MOCK_METHOD1(handleTick, void(const ABR_PTS_90_KHZ tick));
        MOCK_METHOD2(handleAllPes, void(const ABR_PES *const pes, const unsigned int streamFlags));
        // DelivererCallback
        MOCK_METHOD0(handleStartOfData, void());
        MOCK_METHOD1(handleStartOfChunk, void(const ABR_CHUNK_INFO* segmentInfo));
        MOCK_METHOD3(handleData, void(const unsigned char *const ts, const unsigned long tsLength, const unsigned int streamFlags));
        MOCK_METHOD1(renderData, void(const ABR_RENDER_TYPE renderData));
        MOCK_METHOD0(handleEndOfChunk, void());
        MOCK_METHOD0(handleEndOfData, void());
        MOCK_METHOD3(handleStreamingReady, void(const ABR_CHUNK_INFO &chunkInfo, const bool followingFlush, const bool followingEcmPsiChange));
        MOCK_METHOD0(handleInitialContentUnavailable, void());
        MOCK_METHOD2(handleDeliveryModeChangeCompleteNotification, void(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode));
        MOCK_METHOD0(handleFlushCompleteNotification, void());
        MOCK_METHOD1(handleDelayStart, bool(const ABR_CHUNK_INFO &chunkInfo));
        MOCK_METHOD2(handleFlushChunkTokens, void(ABR_CHUNK_TOKEN_ENTRY*, const int));
        MOCK_METHOD2(selectionStateChangeNotification, void(SelectionState, SelectionState));

        MockAbrCallbacks() {
            using namespace ::testing;
            // Set up default actions

            ON_CALL(*this, checkUrlProximity(_,_))
                .WillByDefault(Return(0));
            ON_CALL(*this, handleProximityChange(_,_))
                .WillByDefault(Return(ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK));
            // No delayed license acquisition
            ON_CALL(*this, licenseAcquisition(_,_))
                .WillByDefault(Return(ABR_LICENSE_ACQUISITION_NOT_NEEDED));
            // No delay start callback available by default
            ON_CALL(*this, handleDelayStart(_))
                .WillByDefault(Return(false));
            // Disable retries
            ON_CALL(*this, handleIndexingRetrievalError(_))
                .WillByDefault(Return(ABR_DONT_RETRY));
            ON_CALL(*this, handleContentRetrievalError(_))
                .WillByDefault(Return(ABR_DONT_RETRY));
            ON_CALL(*this, handleContentRetrievalErrorEx(_,_))
                .WillByDefault(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));
            ON_CALL(*this, handleIndexingRetrievalErrorEx(_, _))
                .WillByDefault(Return(ABR_RETRIEVAL_ERROR_CALLBACK_UNSET));
            // No preprocessing
            ON_CALL(*this, preProcessChunk(_,_))
                .WillByDefault(Return(PREPROCESSING_NO_CALLBACK));
            ON_CALL(*this, preProcessAsync(_,_,_,_,_,_))
                .WillByDefault(Return(PREPROCESSING_NO_CALLBACK));
            // No special handling
            ON_CALL(*this, handlePeriodTransition(_,_,_))
                .WillByDefault(Return(ABR_PERIOD_TRANSITION_CONTINUE));
        }

    };

} // namespace abr

#ifdef WIN32
#pragma warning( pop )
#endif
#endif // MOCKCALLBACKS_H

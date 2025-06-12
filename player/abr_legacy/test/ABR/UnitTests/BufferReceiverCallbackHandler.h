/*
 * Copyright (c) 2013: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: BufferReceiverCallbackHandler.h 9786 2014-06-30 15:33:19Z angavrie $
 */

#ifndef __BUFFER_RECEIVER_CALLBACK_HANDLER_H__
#define __BUFFER_RECEIVER_CALLBACK_HANDLER_H__

#include "ABR.h"
#include "ConsumerCallback.h"
#include "SystemCounter.h"

namespace abr {
namespace test {

class BufferReceiverCallbackHandler : public virtual abr::ReceiverCallback, public virtual abr::DelivererCallback {
public:
    BufferReceiverCallbackHandler();
    virtual ~BufferReceiverCallbackHandler();
    bool stillWaiting();
    void waitOnStatusNotification(const ABR_STATUS status);
    /**
     * To allow stats reporting, a system counter must be specified here.
     */
    void setSystemCounter(abr::BaseSystemCounter &systemCounter);

    bool wasHandleStartOfDownloadReceived() const ;
protected:
    virtual void handleStartOfAssetDownload(const ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable=0);
    virtual void handleEndOfAssetDownload();
    virtual void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const unsigned long chunkDurationMs);
    virtual void handleReviewBufferExpiring(const unsigned long expiringInMs);
    virtual RETRIEVAL_ERROR_ACTION handleIndexingRetrievalError(const ABR_STATUS abrStatus);
    virtual RETRIEVAL_ERROR_ACTION handleContentRetrievalError(const ABR_STATUS abrStatus);
    virtual void handleStatusNotification(const ABR_STATUS status);
    virtual void handleStatistics(ABR_FEEDBACK_DETAIL &feedback);
    virtual int checkUrlProximity(const char *url, int *localThreshold);
    virtual ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity);
    virtual void handleStartOfData();
    virtual void handleStartOfChunk(const ABR_CHUNK_INFO * segmentInfo);
    virtual void handleData(const unsigned char *const ts, const unsigned long tsLength);
    virtual void renderData(const ABR_RENDER_TYPE renderData);
    virtual void handleEndOfChunk();
    virtual void handleEndOfData();
    virtual void handleStreamingReady(const ABR_CHUNK_INFO &chunkInfo, const bool followingFlush, const bool followingEcmPsiChange);
    virtual void handleInitialContentUnavailable();
    virtual void handleDeliveryModeChangeCompleteNotification(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode);
    virtual void handleFlushCompleteNotification();
    virtual bool handleDelayStart(const ABR_CHUNK_INFO &chunkInfo);
    virtual void handleAudio(const ABR_PES *const pes);
    virtual void handleAllPes(const ABR_PES *const pes);
    virtual void handleDemuxDataAvailable(const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig);
    virtual void handleH264Video(const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount);
    virtual void handleTick(const ABR_PTS_90_KHZ tick);
    virtual void handleAssetDetailChange(const ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable=0);
#if defined (ABR_ENABLE_HLS_M3U8_SUPPORT) || defined (ABR_ENABLE_DASH_MPD_SUPPORT)
    virtual ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl);
    virtual ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength, const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *segmentInfo, ABR_DOWNLOAD_PROGRESS *downloadProgress) ;
#endif
private:
    abr::porting::condition m_condition;
    abr::porting::mutex m_mutex;
    ABR_STATUS m_triggerStatus;
    abr::BaseSystemCounter *m_systemCounter;
    bool m_startOfDownloadReceived;
};

} //namespace test
} //namespace abr

#endif //__BUFFER_RECEIVER_CALLBACK_HANDLER_H__

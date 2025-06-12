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
 * $Id: BufferReceiverCallbackHandler.cpp 9786 2014-06-30 15:33:19Z angavrie $
 */

#include "gtest/gtest.h"

#include "BufferReceiverCallbackHandler.h"
#include "TestHelper.h"

#include "StatDumper.h"

namespace abr {
namespace test {

porting::auto_ptr<StatDumper> statDumper = createStatDumper("UnitTests_stats" STAT_DUMPER_EXTENSION, "BufferReceiverTest");

bool BufferReceiverCallbackHandler::wasHandleStartOfDownloadReceived() const {
    return m_startOfDownloadReceived;
}

BufferReceiverCallbackHandler::BufferReceiverCallbackHandler() : m_triggerStatus(ABR_STATUS_NOT_A_PROBLEM), m_systemCounter(0), m_startOfDownloadReceived(false) {
    statDumper->startTestCase();
}

BufferReceiverCallbackHandler::~BufferReceiverCallbackHandler() {
    statDumper->endTestCase();
}

bool BufferReceiverCallbackHandler::stillWaiting() {
    return m_triggerStatus != ABR_STATUS_NOT_A_PROBLEM;
}

void BufferReceiverCallbackHandler::waitOnStatusNotification(const ABR_STATUS status) {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    m_triggerStatus = status;
    chattyWait(abr::porting::milliseconds(2000), m_condition, lock, bind(&BufferReceiverCallbackHandler::stillWaiting, this));
}

void BufferReceiverCallbackHandler::setSystemCounter(abr::BaseSystemCounter &systemCounter) {
    m_systemCounter = &systemCounter;
}

void BufferReceiverCallbackHandler::handleStartOfAssetDownload(const ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable) {
    m_startOfDownloadReceived = true;
}
void BufferReceiverCallbackHandler::handleEndOfAssetDownload() {
}
void BufferReceiverCallbackHandler::refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const unsigned long chunkDurationMs) {
}
void BufferReceiverCallbackHandler::handleReviewBufferExpiring(const unsigned long expiringInMs) {
}
RETRIEVAL_ERROR_ACTION BufferReceiverCallbackHandler::handleIndexingRetrievalError(const ABR_STATUS abrStatus) {
    return ABR_DONT_RETRY;
}
RETRIEVAL_ERROR_ACTION BufferReceiverCallbackHandler::handleContentRetrievalError(const ABR_STATUS abrStatus) {
    return ABR_DONT_RETRY;
}

void BufferReceiverCallbackHandler::handleStatusNotification(const ABR_STATUS status) {
    abr::porting::mutex::scoped_lock lock(m_mutex);
    if(status == m_triggerStatus) {
        m_condition.notify_one();
        m_triggerStatus = ABR_STATUS_NOT_A_PROBLEM;
    }
}

void BufferReceiverCallbackHandler::handleStatistics(ABR_FEEDBACK_DETAIL &feedback) {
    if(m_systemCounter) {
        statDumper->dump(m_systemCounter->get(), feedback);
    } 
}
int BufferReceiverCallbackHandler::checkUrlProximity(const char *url, int *localThreshold) { 
    return 0;
}

ABR_HANDLE_PROXIMITY_CHANGE_RETURNS BufferReceiverCallbackHandler::handleProximityChange(const int oldProximity, const int newProximity) { 
    return ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK;
}

void BufferReceiverCallbackHandler::handleStartOfData() {
    FAIL() << "Not allowed from BufferReceiver";
}
void BufferReceiverCallbackHandler::handleStartOfChunk(const ABR_CHUNK_INFO * segmentInfo) {
    FAIL() << "Not allowed from BufferReceiver";
}
void BufferReceiverCallbackHandler::handleData(const unsigned char *const ts, const unsigned long tsLength) {
    FAIL() << "Not allowed from BufferReceiver";
}
void BufferReceiverCallbackHandler::renderData(const ABR_RENDER_TYPE renderData) {
    FAIL() << "Not allowed from BufferReceiver";
}
void BufferReceiverCallbackHandler::handleEndOfChunk() {
    FAIL() << "Not allowed from BufferReceiver";
}
void BufferReceiverCallbackHandler::handleEndOfData() {
    FAIL() << "Not allowed from BufferReceiver";
}
void BufferReceiverCallbackHandler::handleStreamingReady(const ABR_CHUNK_INFO &chunkInfo, const bool followingFlush, const bool followingEcmPsiChange) {
    FAIL() << "Not allowed from BufferReceiver";
}

void BufferReceiverCallbackHandler::handleAssetDetailChange(const ABR_ASSET_TYPE assetType, const unsigned int assetDurationMs, const unsigned int trickModeAvailable) {
}
void BufferReceiverCallbackHandler::handleInitialContentUnavailable() {
}
void BufferReceiverCallbackHandler::handleDeliveryModeChangeCompleteNotification(const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) {
}
void BufferReceiverCallbackHandler::handleFlushCompleteNotification() {
}
bool BufferReceiverCallbackHandler::handleDelayStart(const ABR_CHUNK_INFO &chunkInfo) {
    ADD_FAILURE() << "Not allowed from BufferReceiver";
    return false;
}
void BufferReceiverCallbackHandler::handleAudio(const ABR_PES *const pes) {
    FAIL() << "Not allowed from BufferReceiver";
}
void BufferReceiverCallbackHandler::handleAllPes(const ABR_PES *const pes) {
    FAIL() << "Not allowed from BufferReceiver";
}
void BufferReceiverCallbackHandler::handleDemuxDataAvailable(const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    FAIL() << "Not allowed from BufferReceiver";
}
void BufferReceiverCallbackHandler::handleH264Video(const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) {
    FAIL() << "Not allowed from BufferReceiver";
}
void BufferReceiverCallbackHandler::handleTick(const ABR_PTS_90_KHZ tick) {
    FAIL() << "Not allowed from BufferReceiver";
}
#if defined (ABR_ENABLE_HLS_M3U8_SUPPORT) || defined (ABR_ENABLE_DASH_MPD_SUPPORT)
ABR_PERSIST_FULL_MANIFEST_RETURNS BufferReceiverCallbackHandler::persistFullManifest(const char *data, const int length, const char *manifestUrl) {
    return ABR_PERSIST_FULL_MANIFEST_FAILED;
}
ABR_PERSIST_FULL_SEGMENT_RETURNS BufferReceiverCallbackHandler::persistFullSegment(const unsigned char *data, const unsigned long dataLength, const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *segmentInfo, ABR_DOWNLOAD_PROGRESS *downloadProgress) {
    return ABR_PERSIST_FULL_SEGMENT_FAILED;
}
#endif
} //namespace test
} //namespace abr


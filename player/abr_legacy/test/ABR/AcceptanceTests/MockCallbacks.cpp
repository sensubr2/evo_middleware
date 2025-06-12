/*
 * Copyright (c) 2011: NDS Limited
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
 * $Id: $
 */

#include "AcceptanceTests.h"
#include "MockCallbacks.h"
#include <map>
#include "EndOfChunkExpectation.h"
#include "HandleDataExpectation.h"
#include "StartOfChunkExpectation.h"
#include "StatusCatcherExpectation.h"
#include "StreamingReadyExpectation.h"
#include "Sequence.h"
#include "SystemCounterMock.h"
#include "TSPacket.h"

ABR_CALLBACKS call;
ABR_CALLBACKS demuxCall;
typedef std::map<const void *, char *> FUNC_NAMES;
FUNC_NAMES funcNames;

#define FUNC_NAME_ENTRY(func) funcNames.insert(FUNC_NAMES::value_type(&func, #func))

void mockStreamingReady(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo, const int followingFlush, const int followingEcmPmtchange) {
    abr::test::StreamingReadyExpectation e(chunkInfo);
    if(CHECK_DEMUX(e, ::AbrGetUserData(s)) && chunkInfo != 0) {
        ::AbrStart(s);
    }
}

void mockStartOfChunk(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo) {
    abr::test::StartOfChunkExpectation e(chunkInfo);
    CHECK_DEMUX(e, ::AbrGetUserData(s));
}

void mockEndOfChunk(ABR_SESSION s) {
    abr::test::EndOfChunkExpectation e;
    CHECK_DEMUX(e, ::AbrGetUserData(s));
}

iso13818_1::PCR findPCR(const char *const ts, const unsigned long tsLength) {
    iso13818_1::PCR r;
    for(const char *p=ts;p!=ts+tsLength && !r.isValid();p += iso13818_1::TS_PACKET_SIZE) {
        iso13818_1::TSPacket pkt((unsigned char *)p);
        r = pkt.getPCR();
    }
    return r;
}

void mockHandleData(ABR_SESSION s, const char *const ts, const unsigned long tsLength) {
    abr::test::HandleDataExpectation e(findPCR(ts, tsLength), tsLength / iso13818_1::TS_PACKET_SIZE);
    CHECK_DEMUX(e, ::AbrGetUserData(s));
}

void mockStatusCatcher(ABR_SESSION s, const ABR_STATUS status) {
    if(status != ABR_STATUS_BUFFER_IS_EMPTY && status != ABR_STATUS_BUFFER_HAS_DATA) {
        abr::test::StatusCatcherExpectation e(status);
        CHECK(e, ::AbrGetUserData(s));
    }
}

int mockPreProcessChunk(ABR_SESSION, ABR_CIRCULAR_BUFFER_ENTRY *const chunk, const ABR_PREPROCESS_INFO *const preProcessInfo) {
    return PREPROCESSING_SUCCESSFUL;
}

int mockPreProcessAsync(ABR_SESSION,
                        const ABR_PREPROCESS_INFO *const preProcessInfo,
                        const unsigned char *const sourceData,
                        unsigned char *const intermediateBuffer,
                        unsigned char *const destinationBuffer,
                        const unsigned long dataLength,
                        ABR_PREPROCESS_RESULT *const result){
    return PREPROCESSING_SUCCESSFUL;
}

ABR_PTS_90_KHZ expectationDrivenClock(ABR_SESSION s) {
    return reinterpret_cast<abr::test::Sequence *>(::AbrGetUserData(s))->getNextTime();
}

#ifndef ABR_DISABLE_DEMUX

void handleDemuxTick(ABR_SESSION s, const ABR_PTS_90_KHZ tick) {
    abr::test::HandleDataExpectation e(iso13818_1::PCR(tick), 0);
    CHECK_DEMUX(e, ::AbrGetUserData(s));
}

void handleAudio(ABR_SESSION, const ABR_PES *const pes) {
}

void handleH264(ABR_SESSION s, const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) {
}

void handleDemuxReady(ABR_SESSION s, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    ::AbrStart(s);
}

#endif //ABR_DISABLE_DEMUX

class AutoInit {
public:
    AutoInit() {
        call._handleStreamingReady = &mockStreamingReady;
        FUNC_NAME_ENTRY(mockStreamingReady);
        call._handleData = &mockHandleData;
        FUNC_NAME_ENTRY(mockHandleData);
        call._startOfChunk = &mockStartOfChunk;
        FUNC_NAME_ENTRY(mockStartOfChunk);
        call._endOfChunk = &mockEndOfChunk;
        FUNC_NAME_ENTRY(mockEndOfChunk);
        call._statusCatcher = &mockStatusCatcher;
        FUNC_NAME_ENTRY(mockStatusCatcher);
        call._getLastDisplayPts = &expectationDrivenClock;
        FUNC_NAME_ENTRY(mockPreProcessChunk);
        call._network._preProcessChunk = &mockPreProcessChunk;
        call._network._preProcessAsync = &mockPreProcessAsync;
        //HTTP
        FUNC_NAME_ENTRY(AbrSetRequestTimeout);
        FUNC_NAME_ENTRY(AbrDownloadObject);
        FUNC_NAME_ENTRY(AbrFreeObjectData);
        FUNC_NAME_ENTRY(AbrDownloadCyclicObject);
        FUNC_NAME_ENTRY(AbrFreeCyclicObjectData);
        FUNC_NAME_ENTRY(AbrCancelDownload);

#ifndef ABR_DISABLE_DEMUX
        demuxCall = call;
        demuxCall._demux._handleTick = &handleDemuxTick;
        FUNC_NAME_ENTRY(handleDemuxTick);
        demuxCall._demux._handleReady = &handleDemuxReady;
        FUNC_NAME_ENTRY(handleDemuxReady);
        demuxCall._demux._handleAudioPes = &handleAudio;
        FUNC_NAME_ENTRY(handleAudio);
        demuxCall._demux._handleH264Video = &handleH264;
        FUNC_NAME_ENTRY(handleH264);
#endif
    }
private:
    static AutoInit m_singleton;
};

AutoInit AutoInit::m_singleton;

const char *const getMockName(const void *const func) {
    FUNC_NAMES::const_iterator i = funcNames.find(func);

    return i != funcNames.end() ? i->second : "(unknown)";
}

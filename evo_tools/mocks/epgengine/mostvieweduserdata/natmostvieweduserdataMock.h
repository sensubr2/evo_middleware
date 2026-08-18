/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Mock header for mostvieweduserdata.c L1 unit tests.
 */

#ifndef NATMOSTVIEWEDUSERDATA_MOCK_H
#define NATMOSTVIEWEDUSERDATA_MOCK_H

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include "EvoMockBase.h"

extern "C" {
/* natmostvieweduserdata_stub.h defines SE_CHANNEL_LIST_TYPE, STATUS, and
 * the other minimal test-time types; the real statengineinit.h must NOT
 * be included here -- it has no self-contained includes of its own and
 * would be processed before any of the stub's types exist. */
#include "natmostvieweduserdata_stub.h"

jintArray Java_com_nds_core_MostViewedUserData_natGetChannelList(
    void *env, jclass thisClass, jint jRequestType, jint jSize);

jbyteArray Java_com_nds_core_MostViewedUserData_natGetMostViewedInfo(
    void *env, jclass thisClass, jint jRequestType);
}

class epgEngine_natmostvieweduserdataMock : public EvoModuleMock
{
public:
    MOCK_METHOD(STATUS, ENGAPIStatisticsEngineGetChannelLcnList,
                (SE_CHANNEL_LIST_TYPE type, USHORT *count,
                 USHORT *channelList), ());

    MOCK_METHOD(STATUS, CLIENT_GetEPGNvramBufferGenreIndexInfo,
                (EPG_NVRAM_BUFFER_INFO *info), ());
    MOCK_METHOD(STATUS, ENGAPIStorageGetEpgBuffer,
                (UBYTE *buffer, USHORT offset, USHORT length), ());

    MOCK_METHOD(jintArray, JavaIntArrayFromCShortArray,
                (void *env, USHORT *arr, USHORT len), ());
    MOCK_METHOD(jbyteArray, JavaByteArrayFromCDataArray,
                (void *env, UBYTE *arr, ULONG len), ());

    MOCK_METHOD(void *, APIMalloc, (size_t size), ());
    MOCK_METHOD(void, APIFree, (void *p), ());
};

#endif /* NATMOSTVIEWEDUSERDATA_MOCK_H */

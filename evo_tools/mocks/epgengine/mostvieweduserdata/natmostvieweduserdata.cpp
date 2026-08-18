/*
 * Copyright (c) Synamedia Limited 2026
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * C linkage wrappers delegating to gmock methods.
 */

#include "natmostvieweduserdataMock.h"

extern "C" {

STATUS ENGAPIStatisticsEngineGetChannelLcnList(
    SE_CHANNEL_LIST_TYPE type, USHORT *count, USHORT *channelList)
{
    return GetInstance<epgEngine_natmostvieweduserdataMock>()
        .ENGAPIStatisticsEngineGetChannelLcnList(type, count, channelList);
}

STATUS CLIENT_GetEPGNvramBufferGenreIndexInfo(EPG_NVRAM_BUFFER_INFO *info)
{
    return GetInstance<epgEngine_natmostvieweduserdataMock>()
        .CLIENT_GetEPGNvramBufferGenreIndexInfo(info);
}

STATUS ENGAPIStorageGetEpgBuffer(UBYTE *buffer, USHORT offset, USHORT length)
{
    return GetInstance<epgEngine_natmostvieweduserdataMock>()
        .ENGAPIStorageGetEpgBuffer(buffer, offset, length);
}

jintArray JavaIntArrayFromCShortArray(void *env, USHORT *arr, USHORT len)
{
    return GetInstance<epgEngine_natmostvieweduserdataMock>()
        .JavaIntArrayFromCShortArray(env, arr, len);
}

jbyteArray JavaByteArrayFromCDataArray(void *env, UBYTE *arr, ULONG len)
{
    return GetInstance<epgEngine_natmostvieweduserdataMock>()
        .JavaByteArrayFromCDataArray(env, arr, len);
}

void *APIMalloc(size_t size)
{
    return GetInstance<epgEngine_natmostvieweduserdataMock>().APIMalloc(size);
}

void APIFree(void *p)
{
    GetInstance<epgEngine_natmostvieweduserdataMock>().APIFree(p);
}

} /* extern "C" */

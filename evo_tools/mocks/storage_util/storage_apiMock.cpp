/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * storage_apiMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 28-04-2026
 *
 * @brief This file contains the C wrapper function implementations for the 
 *        storage_api mock class. These wrappers allow C code (storage_api.c)
 *        to call the C++ mock methods.
 */

#include "storage_apiMock.h"

/* C wrapper functions for NVRAM mocks */
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
void NVRAM_InitGlobal()
{
    GetInstance<storage_apiNvramMock>().NVRAM_InitGlobal();
}

STATUS NVRAM_NvRamInit()
{
    return GetInstance<storage_apiNvramMock>().NVRAM_NvRamInit();
}

USHORT NVRAM_GetNvSize()
{
    return GetInstance<storage_apiNvramMock>().NVRAM_GetNvSize();
}

USHORT NVRAM_GetCodeSize()
{
    return GetInstance<storage_apiNvramMock>().NVRAM_GetCodeSize();
}

BOOLEAN NVRAM_CheckForTLV()
{
    return GetInstance<storage_apiNvramMock>().NVRAM_CheckForTLV();
}

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
const UBYTE* NVRAM_GetHardcodedTLVSign()
{
    return GetInstance<storage_apiNvramMock>().NVRAM_GetHardcodedTLVSign();
}
#endif

STATUS NVRAM_CreateHeaderByItemID(E_NVRAM_ITEM_ID item_id, TABLE_HEADER_T *hdr)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_CreateHeaderByItemID(item_id, hdr);
}

STATUS NVRAM_GetCodeDescptorByItemID(E_NVRAM_ITEM_ID item_id, NV_ITEM_DESC **nv_desc)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_GetCodeDescptorByItemID(item_id, nv_desc);
}

STATUS NVRAM_GetDescriptorByItemID(E_NVRAM_ITEM_ID item_id, NV_ITEM_DESC *nvram_descriptor)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_GetDescriptorByItemID(item_id, nvram_descriptor);
}

STATUS NVRAM_SetWrongInuseInHeaderInfo()
{
    return GetInstance<storage_apiNvramMock>().NVRAM_SetWrongInuseInHeaderInfo();
}

STATUS NVRAM_CreateAndVerifyMapTable(USHORT nv_size, BOOLEAN *hdr_corrupted, BOOLEAN *data_size_invalid)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_CreateAndVerifyMapTable(nv_size, hdr_corrupted, data_size_invalid);
}

BOOLEAN NVRAM_IsItemAvailable(E_NVRAM_ITEM_ID item_id)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_IsItemAvailable(item_id);
}

STATUS NVRAM_GetPAITTransponderListVersionInfo(NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_GetPAITTransponderListVersionInfo(pait_transponder_list_version_info);
}

STATUS NVRAM_PutPAITTransponderListVersionInfo(NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_PutPAITTransponderListVersionInfo(pait_transponder_list_version_info);
}

STATUS NVRAM_PutChannelSegmentationInfo(NVRAM_CHANNEL_SEGMENTATION_INFO *channel_segmentation_info)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_PutChannelSegmentationInfo(channel_segmentation_info);
}

STATUS NVRAM_SetMaptableInfo(E_NVRAM_ITEM_ID item_id, TABLE_INFO_T *table_info)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_SetMaptableInfo(item_id, table_info);
}

STATUS NVRAM_GetMaptableInfo(E_NVRAM_ITEM_ID item_id, TABLE_INFO_T *table_info)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_GetMaptableInfo(item_id, table_info);
}

#else /* !FEATURE_EPGE_NVRAM_TLV_FORMAT */
STATUS NVRAM_ApplicationNVRAMRequest()
{
    return GetInstance<storage_apiNvramMock>().NVRAM_ApplicationNVRAMRequest();
}

STATUS NVRAM_NvRamInit(NVRAM_VERSION *prev_version)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_NvRamInit(prev_version);
}

STATUS NVRAM_InitaliseAndGetLength(USHORT *size)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_InitaliseAndGetLength(size);
}

STATUS NVRAM_InitializeItemOrder()
{
    return GetInstance<storage_apiNvramMock>().NVRAM_InitializeItemOrder();
}

STATUS NVRAM_InitializeDefaultValuesInBuffer(USHORT itemID, USHORT client_index, UBYTE* newbuffer, ULONG *offset)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_InitializeDefaultValuesInBuffer(itemID, client_index, newbuffer, offset);
}

STATUS NVRAM_SetWrongInuseInVersion()
{
    return GetInstance<storage_apiNvramMock>().NVRAM_SetWrongInuseInVersion();
}

#ifdef FEATURE_EPGE_NVRAM_MAPPER
USHORT NVRAM_GetOldEPGEAreaNVRAMSize()
{
    return GetInstance<storage_apiNvramMock>().NVRAM_GetOldEPGEAreaNVRAMSize();
}
#endif

STATUS NVRAM_GetDescriptorByItemID(NVRAM_ITEM_ID item_id, NVRAM_ITEM_DESCR *nvram_descriptor)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_GetDescriptorByItemID(item_id, nvram_descriptor);
}

#ifdef EPGE_DEBUG_NVRAM
STATUS NVRAM_PrintNVRAMDescriptors(NVRAM_ITEM_DESCR *nvram_descriptors)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_PrintNVRAMDescriptors(nvram_descriptors);
}
#endif
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

/* Common NVRAM wrapper functions */
void NVRAM_UpdateNvramSize(USHORT nv_size)
{
    GetInstance<storage_apiNvramMock>().NVRAM_UpdateNvramSize(nv_size);
}

STATUS NVRAM_GetTlvVersionInfo(NVRAM_HEADER_INFO *nv_hdr_info)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_GetTlvVersionInfo(nv_hdr_info);
}

#ifdef EPGE_DEBUG_NVRAM
STATUS NVRAM_DoNVRAMDump(USHORT size)
{
    return GetInstance<storage_apiNvramMock>().NVRAM_DoNVRAMDump(size);
}
#endif

BOOLEAN NVRAM_IsFirstTimeBoot()
{
    return GetInstance<storage_apiNvramMock>().NVRAM_IsFirstTimeBoot();
}

void NVRAM_CompleteNvramBootupProcess()
{
    GetInstance<storage_apiNvramMock>().NVRAM_CompleteNvramBootupProcess();
}

/* SafeC wrapper functions - must be compiled to provide symbols for storage_api.c */
#ifdef SAFEC_LIB_SUPPORT
errno_t memcpy_s(void *dest, rsize_t destsz, const void *src, rsize_t count)
{
    return GetInstance<storage_apiNvramMock>().memcpy_s(dest, destsz, src, count);
}

errno_t strcpy_s(char *dest, rsize_t dmax, const char *src)
{
    return GetInstance<storage_apiNvramMock>().strcpy_s(dest, dmax, src);
}

errno_t memcmp_s(const void *dest, rsize_t destsz, const void *src, rsize_t count, int *diff)
{
    return GetInstance<storage_apiNvramMock>().memcmp_s(dest, destsz, src, count, diff);
}

errno_t memset_s(void *s, rsize_t smax, int c, rsize_t n)
{
    return GetInstance<storage_apiNvramMock>().memset_s(s, smax, c, n);
}

size_t strnlen_s(const char *str, size_t maxlen)
{
    return GetInstance<storage_apiNvramMock>().strnlen_s(str, maxlen);
}

errno_t strstr_s(char *s1, rsize_t s1max, const char *s2, rsize_t s2max, char **substring)
{
    return GetInstance<storage_apiNvramMock>().strstr_s(s1, s1max, s2, s2max, substring);
}

errno_t strncpy_s(char *dest, rsize_t destsz, const char *src, rsize_t count)
{
    return GetInstance<storage_apiNvramMock>().strncpy_s(dest, destsz, src, count);
}
#endif /* SAFEC_LIB_SUPPORT */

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
 * storage_apiMock.h
 * ============================
 *
 * @Author - GitHub Copilot  
 * @Created date - 28-04-2026
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
 *        for storage_api.c file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef STORAGE_API_MOCK_HEADER
#define STORAGE_API_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* To add the Header included in the original storage_api.c file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"
#include "apitype.h"
#include "memcfg.h"
#include "psclite_nvram.h"

/* Define SAL annotations BEFORE including storage_api.h */
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* Define missing constants needed by storage_api.h */
#ifndef MAX_USERBAND
#define MAX_USERBAND 8
#endif

#ifndef MAX_IP_ADDR_LEN
#define MAX_IP_ADDR_LEN 16
#endif

#ifndef EPG_DELIVERY_DESC
#define EPG_DELIVERY_DESC DELIVERY_DESC
#endif

#ifndef OPEN_MODE
typedef int OPEN_MODE;
#endif

#ifndef FFS_ACTIVE_FILES_INFO
typedef struct {
    int dummy;
} FFS_ACTIVE_FILES_INFO;
#endif

/* Define missing types BEFORE including storage_api.h */
#ifndef XPROGHANDLE
typedef void* XPROGHANDLE;
#endif

#ifndef FFS_ERROR
typedef STATUS FFS_ERROR;
#endif

#ifndef DIGITAL_AUDIO_OUTPUT_FORMAT
typedef int DIGITAL_AUDIO_OUTPUT_FORMAT;
#endif

#ifndef OPMODE_SUPPORT
typedef int OPMODE_SUPPORT;
#endif

#include "storage_api.h"

/* Include nvram.h to get NVRAM type definitions for the mock class */
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
#include "nvram.h"
/* Use NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO from nvram.h */
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class storage_apiNvramMock : public EvoModuleMock
{
public:
    virtual ~storage_apiNvramMock(){}

    /* NVRAM Mock APIs for TLV format */
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    MOCK_METHOD(void, NVRAM_InitGlobal, (), ());
    MOCK_METHOD(STATUS, NVRAM_NvRamInit, (), ());
    MOCK_METHOD(USHORT, NVRAM_GetNvSize, (), ());
    MOCK_METHOD(USHORT, NVRAM_GetCodeSize, (), ());
    MOCK_METHOD(BOOLEAN, NVRAM_CheckForTLV, (), ());
    
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
    MOCK_METHOD(const UBYTE*, NVRAM_GetHardcodedTLVSign, (), ());
#endif

    MOCK_METHOD(STATUS, NVRAM_CreateHeaderByItemID, (E_NVRAM_ITEM_ID item_id, TABLE_HEADER_T *hdr), ());
    MOCK_METHOD(STATUS, NVRAM_GetCodeDescptorByItemID, (E_NVRAM_ITEM_ID item_id, NV_ITEM_DESC **nv_desc), ());
    MOCK_METHOD(STATUS, NVRAM_GetDescriptorByItemID, (E_NVRAM_ITEM_ID item_id, NV_ITEM_DESC *nvram_descriptor), ());
    MOCK_METHOD(STATUS, NVRAM_SetWrongInuseInHeaderInfo, (), ());
    MOCK_METHOD(STATUS, NVRAM_CreateAndVerifyMapTable, (USHORT nv_size, BOOLEAN *hdr_corrupted, BOOLEAN *data_size_invalid), ());
    MOCK_METHOD(BOOLEAN, NVRAM_IsItemAvailable, (E_NVRAM_ITEM_ID item_id), ());
    
    MOCK_METHOD(STATUS, NVRAM_GetPAITTransponderListVersionInfo, (NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info), ());
    MOCK_METHOD(STATUS, NVRAM_PutPAITTransponderListVersionInfo, (NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info), ());
    MOCK_METHOD(STATUS, NVRAM_PutChannelSegmentationInfo, (NVRAM_CHANNEL_SEGMENTATION_INFO *channel_segmentation_info), ());
    
    MOCK_METHOD(STATUS, NVRAM_SetMaptableInfo, (E_NVRAM_ITEM_ID item_id, TABLE_INFO_T *table_info), ());
    MOCK_METHOD(STATUS, NVRAM_GetMaptableInfo, (E_NVRAM_ITEM_ID item_id, TABLE_INFO_T *table_info), ());
    
#else /* !FEATURE_EPGE_NVRAM_TLV_FORMAT */
    MOCK_METHOD(STATUS, NVRAM_ApplicationNVRAMRequest, (), ());
    MOCK_METHOD(STATUS, NVRAM_NvRamInit, (NVRAM_VERSION *prev_version), ());
    MOCK_METHOD(STATUS, NVRAM_InitaliseAndGetLength, (USHORT *size), ());
    MOCK_METHOD(STATUS, NVRAM_InitializeItemOrder, (), ());
    MOCK_METHOD(STATUS, NVRAM_InitializeDefaultValuesInBuffer, (USHORT itemID, USHORT client_index, UBYTE* newbuffer, ULONG *offset), ());
    MOCK_METHOD(STATUS, NVRAM_SetWrongInuseInVersion, (), ());
    
#ifdef FEATURE_EPGE_NVRAM_MAPPER
    MOCK_METHOD(USHORT, NVRAM_GetOldEPGEAreaNVRAMSize, (), ());
#endif
    
    MOCK_METHOD(STATUS, NVRAM_GetDescriptorByItemID, (NVRAM_ITEM_ID item_id, NVRAM_ITEM_DESCR *nvram_descriptor), ());
    
#ifdef EPGE_DEBUG_NVRAM
    MOCK_METHOD(STATUS, NVRAM_PrintNVRAMDescriptors, (NVRAM_ITEM_DESCR *nvram_descriptors), ());
#endif
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

    /* Common NVRAM APIs */
    MOCK_METHOD(void, NVRAM_UpdateNvramSize, (USHORT nv_size), ());
    MOCK_METHOD(STATUS, NVRAM_GetTlvVersionInfo, (NVRAM_HEADER_INFO *nv_hdr_info), ());
    
#ifdef EPGE_DEBUG_NVRAM
    MOCK_METHOD(STATUS, NVRAM_DoNVRAMDump, (USHORT size), ());
#endif
    
    MOCK_METHOD(BOOLEAN, NVRAM_IsFirstTimeBoot, (), ());
    MOCK_METHOD(void, NVRAM_CompleteNvramBootupProcess, (), ());

    /* SafeC Mock APIs */
#ifdef SAFEC_LIB_SUPPORT
    MOCK_METHOD(errno_t, memcpy_s, (void *dest, rsize_t destsz, const void *src, rsize_t count), ());
    MOCK_METHOD(errno_t, strcpy_s, (char *dest, rsize_t dmax, const char *src), ());
    MOCK_METHOD(errno_t, memcmp_s, (const void *dest, rsize_t destsz, const void *src, rsize_t count, int *diff), ());
    MOCK_METHOD(errno_t, memset_s, (void *s, rsize_t smax, int c, rsize_t n), ());
    MOCK_METHOD(size_t, strnlen_s, (const char *str, size_t maxlen), ());
    MOCK_METHOD(errno_t, strstr_s, (char *s1, rsize_t s1max, const char *s2, rsize_t s2max, char **substring), ());
    MOCK_METHOD(errno_t, strncpy_s, (char *dest, rsize_t destsz, const char *src, rsize_t count), ());
#endif /* SAFEC_LIB_SUPPORT */
};

#endif /* STORAGE_API_MOCK_HEADER */

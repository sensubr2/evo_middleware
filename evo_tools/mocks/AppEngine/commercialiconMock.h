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
 * commercialiconMock.h
 * ============================
 *
 * @Author - Sheetalkumar Surapur
 * @Created date - 13-05-2025
 *
 * @brief This file contains the Mock class header file GTest L1 Test cases
    for commercialicon.c file. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef COMMERCIALICON_MOCK_HEADER
#define COMMERCIALICON_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"
#include "stdbool.h"

/* To add the Header included in the original periodicreboot.c file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "device.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apidld.h"
#include "apicontext.h"
#include "apidlddg.h"
#include "apicagen.h"
#include "ucos.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appevent.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "apirtc.h"

#ifdef FEATURE_OPEN_APP_SUPPORT
#include "http_api_async.h"
#include "http_client.h"
#include "sysutils.h"
#include "systemutil_json.h"
#include "vws_ref_error.h"
#include "vws_common.h"
#include "vwsc_common.h"
#include "vwss_sp_util.h"
#include "nwm.h"

#include "parental.h"
#include "apicagen.h"
#include "videoguard.h"
#include "appenglog.h"
#include "enqutils.h"
#include "dvbsim.h"
#include "storage.h"
#include "system_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "service_api.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safe_lib.h"
#endif /* FEATURE_OPEN_APP_SUPPORT */

#include "commercialicon.h"
#include "periodicrebootMock.h"

#ifdef __cplusplus
}
#endif

#define COMMERCIAL_ICON_SYSTEM_CALL_FAILURE (-1)
#define COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH (7)

/* Define a macro for the actual file name */
#define COMMERCIAL_ICON_FILE_PATH "/mnt/flash/icon/commercialIcon.png"

#define TEST_HEADER_CB_SIZE      1
#define TEST_HEADER_CB_NMEMB    10
#define TEST_WRITE_CB_SIZE   1
#define TEST_WRITE_CB_NMEMB  strlen(mock_response)

typedef enum _COMMERCIAL_ICON_CACHE_STATUS_
{
    COMMERCIAL_ICON_STATUS_NOT_AVAILABLE = 0,
    COMMERCIAL_ICON_STATUS_INPROGRESS = 1,
    COMMERCIAL_ICON_STATUS_RULE_FILE_FAILED = 2,
    COMMERCIAL_ICON_STATUS_RULE_FILE_COMPLETE = 3,
    COMMERCIAL_ICON_STATUS_ICON_FILE_FAILED = 4,
    COMMERCIAL_ICON_STATUS_ICON_FILE_COMPLETE = 5,
} COMMERCIAL_ICON_CACHE_STATUS;

typedef struct _COMMERCIAL_ICON_CACHE_MOCK_DATA_
{
    ULONG timer_id;
    ULONG start_x;
    ULONG start_y;
    ULONG move_around_position; /* pixels to shift*/
    ULONG move_around_timer; /* timer duration in seconds */
    COMMERCIAL_ICON_CACHE_STATUS cache_status;
    USHORT retry_index;
    UBYTE icon_file_url[COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH]; /* http url of icon file */
    UBYTE icon_file[ENG_COMMERCIAL_ICON_MAX_URL_LEN]; /* persisted path of icon file in flash */
    SERVICE_REF service_ref;
} COMMERCIAL_ICON_CACHE_MOCK_DATA;

using namespace ::testing;

class AppEngine_commercialiconMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_commercialiconMock(){}

    MOCK_METHOD(STATUS, CLIENT_GetCommercialIconInfo, (CLIENT_COMMERCIAL_ICON_INFO *commercial_icon_cfg), ());
    MOCK_METHOD(SYSTEM_STATUS, VWS_NWM_RegisterConnectionStatusHandler, (NWM_CONNECTION_STATUS_CLIENT handler), ());
    MOCK_METHOD(STATUS, ENGAPISystemNotifyCommercialIconInfo, (), ());
    MOCK_METHOD(STATUS, APIStrCpy, (UBYTE *dest, const UBYTE *src), ());
    MOCK_METHOD(STATUS, APIClearTimerCallback, (ULONG timer_id), ());
    MOCK_METHOD(STATUS, HTTPCLIENT_SendAsyncRequest, (UBYTE *url, HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                void *write_cb, void *header_cb, APPENG_HTTP_REQUEST_METHOD requestMethod, ULONG user_data,
                HTTP_OPTION_VALUES *req_header_options, const USHORT req_header_options_len,
                HTTP_API_Handle_t **session_handle), ());
    MOCK_METHOD(STATUS, ENGAPIVideoguardReadCaPersonalProperty, (CA_PERSONAL_PROPERTY property_type, UBYTE *property_value), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, VWSS_UTIL_InitSystemUtilJson, (SYSTEMUTIL_CTX_Context *sysutil_ctx, const char *payload), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSS_UTIL_GetStringValueFromJSON, (SYSTEMUTIL_JSON_Item json_payload, const char *get_item, char *destination, size_t dest_size), ());
    MOCK_METHOD(SYSTEM_STATUS, VWSS_UTIL_GetItemValueFromJSON, (SYSTEMUTIL_JSON_Item json_payload, const char *get_item, void *destination), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Item_Delete, (SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(void, VWSS_UTIL_TermSystemUtilJson, (SYSTEMUTIL_CTX_Context *sysutil_ctx), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_GetInfo, (HTTP_API_Handle_t * handle, HTTP_API_Info_t info, ULONG * va_list_arg), ());
    MOCK_METHOD(void, HTTP_API_SessionDestroy, (HTTP_API_Handle_t * handle), ());
    MOCK_METHOD(STATUS, APISetTimerCallback, (ULONG delay, TAG user_data, API_TIMER_CALLBACK timer_callback, ULONG *timer_id), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_GetNoOfActiveFileNames, (UBYTE *dir_name, ULONG *p_no_of_active_files), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_DeleteDirectory, (UBYTE *dir_name), ());
    MOCK_METHOD(void *, APIMalloc, (size_t size), ());
    MOCK_METHOD(FFS_ERROR, APIFFS_GetAllActiveFileNames, (UBYTE *dir_name, FFS_ACTIVE_FILES_INFO *ffs_active_file_info), ());
    MOCK_METHOD(void, APIFree, (void *p), ());
    MOCK_METHOD(int, mkdir, (const char* path, mode_t mode), ());
    MOCK_METHOD(DEPLOYMENT_MODE, ENGAPIStorageGetDeploymentMode, (), ());
    MOCK_METHOD(STATUS, DVBSIM_GetReplacementServiceBATLinkage, (UBYTE linkageType, UBYTE* buffer, USHORT* length, SERVICE_REF* service_ref), ());
    MOCK_METHOD(UBYTE, RetrieveByteFromSection, (UBYTE *inbytes, USHORT *bits_processed), ());
    MOCK_METHOD(USHORT, RetrieveShortFromSection, (UBYTE *inbytes, USHORT *bits_processed), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_API_GetLogoFilePathUsingServiceRef, (DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER *logo_file), ());
};

#endif /* COMMERCIALICON_MOCK_HEADER  */
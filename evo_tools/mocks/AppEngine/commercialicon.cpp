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
 * commercialicon.cpp
 * ============================
 *
 * @Author - Sheetalkumar Surapur
 * @Created date - 13-05-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for commercialicon.c file. it uses Unique class object to handle C to CPP call transition.
 */

#include "commercialiconMock.h"
#include "periodicrebootMock.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Mock Function Implementation */
STATUS CLIENT_GetCommercialIconInfo(CLIENT_COMMERCIAL_ICON_INFO *commercial_icon_cfg)
{
    return (GetInstance<AppEngine_commercialiconMock>().CLIENT_GetCommercialIconInfo(commercial_icon_cfg));
}
SYSTEM_STATUS VWS_NWM_RegisterConnectionStatusHandler(NWM_CONNECTION_STATUS_CLIENT handler)
{
    return (GetInstance<AppEngine_commercialiconMock>().VWS_NWM_RegisterConnectionStatusHandler(handler));
}
STATUS ENGAPISystemNotifyCommercialIconInfo()
{
    return (GetInstance<AppEngine_commercialiconMock>().ENGAPISystemNotifyCommercialIconInfo());
}
STATUS APIStrCpy(UBYTE *dest, const UBYTE *src)
{
    return (GetInstance<AppEngine_commercialiconMock>().APIStrCpy(dest, src));
}
STATUS APIClearTimerCallback(ULONG timer_id)
{
    return (GetInstance<AppEngine_commercialiconMock>().APIClearTimerCallback(timer_id));
}
STATUS HTTPCLIENT_SendAsyncRequest(UBYTE *url, HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                void *write_cb, void *header_cb, APPENG_HTTP_REQUEST_METHOD requestMethod, ULONG user_data,
                HTTP_OPTION_VALUES *req_header_options, const USHORT req_header_options_len,
                HTTP_API_Handle_t **session_handle)
{
    return (GetInstance<AppEngine_commercialiconMock>().HTTPCLIENT_SendAsyncRequest(url, httpAsyncCB, write_cb,
            header_cb, requestMethod, user_data, req_header_options, req_header_options_len, session_handle));
}
STATUS ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY property_type, UBYTE *property_value)
{
    return (GetInstance<AppEngine_commercialiconMock>().ENGAPIVideoguardReadCaPersonalProperty(property_type, property_value));
}
SYSTEMUTIL_JSON_Item VWSS_UTIL_InitSystemUtilJson(SYSTEMUTIL_CTX_Context *sysutil_ctx, const char *payload)
{
    return (GetInstance<AppEngine_commercialiconMock>().VWSS_UTIL_InitSystemUtilJson(sysutil_ctx, payload));
}
SYSTEM_STATUS VWSS_UTIL_GetStringValueFromJSON(SYSTEMUTIL_JSON_Item json_payload, const char *get_item, char *destination, size_t dest_size)
{
    return (GetInstance<AppEngine_commercialiconMock>().VWSS_UTIL_GetStringValueFromJSON(json_payload, get_item, destination, dest_size));
}
SYSTEM_STATUS VWSS_UTIL_GetItemValueFromJSON(SYSTEMUTIL_JSON_Item json_payload, const char *get_item, void *destination)
{
    return (GetInstance<AppEngine_commercialiconMock>().VWSS_UTIL_GetItemValueFromJSON(json_payload, get_item, destination));
}
SYSTEM_STATUS SYSTEMUTIL_JSON_Item_Delete(SYSTEMUTIL_JSON_Item item)
{
    return (GetInstance<AppEngine_commercialiconMock>().SYSTEMUTIL_JSON_Item_Delete(item));
}
void VWSS_UTIL_TermSystemUtilJson(SYSTEMUTIL_CTX_Context *sysutil_ctx)
{
    GetInstance<AppEngine_commercialiconMock>().VWSS_UTIL_TermSystemUtilJson(sysutil_ctx);
}
SYSTEM_STATUS HTTP_API_GetInfo(HTTP_API_Handle_t * handle, HTTP_API_Info_t info, ...)
{
    va_list args;
    va_start(args, info);
    /* Extracting just one argument for necessity; handle as needed */
    ULONG *extracted_arg = va_arg(args, ULONG*);
    va_end(args);
    return (GetInstance<AppEngine_commercialiconMock>().HTTP_API_GetInfo(handle,info,extracted_arg));
}
void HTTP_API_SessionDestroy(HTTP_API_Handle_t * handle)
{
    GetInstance<AppEngine_commercialiconMock>().HTTP_API_SessionDestroy(handle);
}
STATUS APISetTimerCallback(ULONG delay, TAG user_data, API_TIMER_CALLBACK timer_callback, ULONG *timer_id)
{
    return (GetInstance<AppEngine_commercialiconMock>().APISetTimerCallback(delay, user_data, timer_callback, timer_id));
}
FFS_ERROR APIFFS_GetNoOfActiveFileNames(UBYTE *dir_name, ULONG *p_no_of_active_files)
{
    return (GetInstance<AppEngine_commercialiconMock>().APIFFS_GetNoOfActiveFileNames(dir_name, p_no_of_active_files));
}
FFS_ERROR APIFFS_DeleteDirectory(UBYTE *dir_name)
{
    return (GetInstance<AppEngine_commercialiconMock>().APIFFS_DeleteDirectory(dir_name));
}
void * APIMalloc(size_t size)
{
    return (GetInstance<AppEngine_commercialiconMock>().APIMalloc(size));
}
FFS_ERROR APIFFS_GetAllActiveFileNames(UBYTE *dir_name, FFS_ACTIVE_FILES_INFO *ffs_active_file_info)
{
    return (GetInstance<AppEngine_commercialiconMock>().APIFFS_GetAllActiveFileNames(dir_name, ffs_active_file_info));
}
void APIFree(void *p)
{
    GetInstance<AppEngine_commercialiconMock>().APIFree(p);
}
int mkdir(const char* path, mode_t mode)
{
    return (GetInstance<AppEngine_commercialiconMock>().mkdir(path, mode));
}
DEPLOYMENT_MODE ENGAPIStorageGetDeploymentMode()
{
    return (GetInstance<AppEngine_commercialiconMock>().ENGAPIStorageGetDeploymentMode());
}
STATUS DVBSIM_GetReplacementServiceBATLinkage(UBYTE linkageType, UBYTE* buffer, USHORT* length, SERVICE_REF* service_ref)
{
    return (GetInstance<AppEngine_commercialiconMock>().DVBSIM_GetReplacementServiceBATLinkage(linkageType, buffer, length, service_ref));
}
UBYTE RetrieveByteFromSection(UBYTE *inbytes, USHORT *bits_processed)
{
    return (GetInstance<AppEngine_commercialiconMock>().RetrieveByteFromSection(inbytes, bits_processed));
}
USHORT RetrieveShortFromSection(UBYTE *inbytes, USHORT *bits_processed)
{
    return (GetInstance<AppEngine_commercialiconMock>().RetrieveShortFromSection(inbytes, bits_processed));
}
SYSTEM_STATUS DBS_API_GetLogoFilePathUsingServiceRef(DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER *logo_file)
{
    return (GetInstance<AppEngine_commercialiconMock>().DBS_API_GetLogoFilePathUsingServiceRef(logo_file));
}

#ifdef __cplusplus
}
#endif

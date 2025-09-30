/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#include <string.h>
#include <http_api.h>
#include <http_api_async.h>

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_urlgeneratorconfig.h"
#include "cmdc_stringtoval.h"
#include "cmdc_struct_pb_common_request.h"


#define CMDC_MAX_SYSLOC_STRING_SIZE         128U
#define DVB_SERVICE_STR_LEN                  32U

extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;


static SYSTEM_STATUS Cmdc_AppendBooleanToUrl(CMDC_API_Boolean_Type_t boolVal, const uint8_t *preStr, URLG_Url_Controller_t *url);
static SYSTEM_STATUS Cmdc_AppendBitFieldToUrl(CMDC_API_Filter_Params_t filterParamId,
                                              uint32_t intVal, const uint8_t *preStr,
                                              URLG_Url_Controller_t *url);
static SYSTEM_STATUS Cmdc_AppendIntegerToUrl(uint32_t filterParamId,
                                             uint32_t intVal, const uint8_t *preStr,
                                             URLG_Url_Controller_t *url);
static SYSTEM_STATUS Cmdc_AppendUnsignedIntegerToUrl(uint32_t filterParamId,
                                                     uint32_t intVal, const uint8_t *preStr,
                                                     URLG_Url_Controller_t *url);
static SYSTEM_STATUS Cmdc_AppendInteger64ToUrl(xuint64_t int64Val, const uint8_t *preStr, URLG_Url_Controller_t *url);
static SYSTEM_STATUS Cmdc_AppendSysLocToUrl(CMDC_API_Filter_Params_t filterParamId,
                                            SYSTEMLOCATOR_Handle sysLocHandle,
                                            SYSTEMLOCATOR_Propid property_id,
                                            const uint8_t *preStr,
                                            URLG_Url_Controller_t *url);
static SYSTEM_STATUS Cmdc_AppendSysLangToUrl(SYSTEMLANG_ISO639 sysLang, const uint8_t *preStr, URLG_Url_Controller_t *url);
SYSTEM_STATUS Cmdc_AppendSystimeToUrl(SYSTEMTIME_TIMEDATE timeVal, const uint8_t *preStr, URLG_Url_Controller_t *url);
SYSTEM_STATUS Cmdc_AppendChannelToUrl(SYSTEMLOCATOR_Handle channelHandle, const uint8_t *preStr, URLG_Url_Controller_t *url);
extern SYSTEM_STATUS Cmdc_GetChannelStrFromLocator(const SYSTEMLOCATOR_Handle *channels, uint32_t number_of_channels,
                                                   uint8_t **string);

static SYSTEM_STATUS Cmdc_AppendEnumToUrl(CMDC_API_Filter_Params_t filterParamId,
                                          uint32_t intVal,
                                          const uint8_t *preStr, URLG_Url_Controller_t *url);

static SYSTEM_STATUS Cmdc_AppendSystemStringToUrl(SYSTEMSTRING_Handle sysStrHandle,
                                                 const uint8_t *preStr,
                                                 URLG_Url_Controller_t *url);

static SYSTEM_STATUS Cmdc_AppendNoValueToUrl(CMDC_API_Boolean_Type_t boolVal, const uint8_t *preStr, URLG_Url_Controller_t *url);

SYSTEM_STATUS CMDC_Urlg_AllocMemory(URLG_Url_Controller_t *urlController)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    uint8_t       *lPrevMallocPtr = NULL;

    CMDC_FN_ENTRY("CMDC_Urlg_AllocMemory");

    if((!(urlController->isMallocFailed)) && (urlController->totalSize == 0U))
    {
        urlController->url = CMDC_MALLOC(CMDC_MAX_URL_ALLOC_CHUNK_SIZE);
        if(urlController->url != NULL)
        {
            memset(urlController->url, 0, CMDC_MAX_URL_ALLOC_CHUNK_SIZE);
            urlController->totalSize = CMDC_MAX_URL_ALLOC_CHUNK_SIZE;
            urlController->freeSize = CMDC_MAX_URL_ALLOC_CHUNK_SIZE;
            lStatus = CMDC_API_STATUS_OK;
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            urlController->totalSize = 0U;
            urlController->freeSize  = 0U;
            urlController->isMallocFailed = 1U;
        }
    }
    else if(!(urlController->isMallocFailed))
    {
        lPrevMallocPtr = urlController->url;
        urlController->url = CMDC_REALLOC(urlController->url, (urlController->totalSize + CMDC_MAX_URL_ALLOC_CHUNK_SIZE));
        if(urlController->url != NULL)
        {
            urlController->totalSize = urlController->totalSize + CMDC_MAX_URL_ALLOC_CHUNK_SIZE;
            urlController->freeSize  = urlController->freeSize + CMDC_MAX_URL_ALLOC_CHUNK_SIZE;
            lStatus = CMDC_API_STATUS_OK;
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            CMDC_FREE(lPrevMallocPtr);
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            urlController->totalSize = 0U;
            urlController->freeSize  = 0U;
            urlController->isMallocFailed = 1U;
        }
    }
    else
    {
        /* Misra */
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

void CMDC_Urlg_AppendUrlString(URLG_Url_Controller_t  *urlCtrlr,
                               const uint8_t          *paramStr)
{
    uint32_t uiStrLen = 0U, lStatus = 1U;
    CMDC_FN_ENTRY("CMDC_Urlg_AppendUrlString");

    uiStrLen = strlen((char *)paramStr);

    while((!(urlCtrlr->isMallocFailed)) && (uiStrLen >= urlCtrlr->freeSize))
    {
        if(CMDC_Urlg_AllocMemory(urlCtrlr) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_Urlg_AllocMemory failed"));
            lStatus = 0U;
            break;
        }
    }

    if((!(urlCtrlr->isMallocFailed)) && (lStatus))
    {
        strcat((char *)urlCtrlr->url, (char *)paramStr);
        urlCtrlr->freeSize -= uiStrLen;
    }

    CMDC_FN_EXIT(0);
}


void CMDC_Urlg_AppendUrlStringWithLength(URLG_Url_Controller_t  *urlCtrlr,
                                         const uint8_t          *paramStr,
                                         const uint32_t          sizeToAppend)
{
    uint32_t lStatus = 1U;

    CMDC_FN_ENTRY("CMDC_Urlg_AppendUrlStringWithLength");

    while((!(urlCtrlr->isMallocFailed)) && (sizeToAppend >= urlCtrlr->freeSize))
    {
        if(CMDC_Urlg_AllocMemory(urlCtrlr) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_Urlg_AllocMemory failed"));
            lStatus = 0U;
            break;
        }
    }

    if((!(urlCtrlr->isMallocFailed)) && (lStatus))
    {
        (void)strncat((char *)urlCtrlr->url,
                      (char *)paramStr,
                      (size_t)sizeToAppend);
        urlCtrlr->freeSize -= sizeToAppend;
    }

    CMDC_FN_EXIT(0);
}

static SYSTEM_STATUS Cmdc_AppendSystemStringToUrl(SYSTEMSTRING_Handle sysStrHandle,
                                                  const uint8_t *preStr,
                                                  URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS lStatus   = CMDC_API_STATUS_FAILED;
    uint8_t       *lStr     = NULL;
    uint8_t       *lEscStr  = NULL;

    CMDC_FN_ENTRY("Cmdc_AppendSystemStringToUrl");

    if(sysStrHandle != SYSTEMSTRING_NULL_HANDLE)
    {
        if (Cmdc_GetStringFromHandle(sysStrHandle, &lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
        }
        else
        {
            CMDC_Urlg_AppendUrlString(url, preStr);
            if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lStr,
                                                    (char **)&lEscStr))
            {
                CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
            }
            else
            {
                CMDC_Urlg_AppendUrlString(url, lEscStr);
                HTTP_API_Free((char *)lEscStr);
            }

            CMDC_FREE(lStr);
            lStr = NULL;
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_Urlg_Append_BasicDataType(URLG_Url_Controller_t *url, uint8_t *preStr,
                                             CMDC_Filter_Param_Type_t type,
                                             CMDC_API_Filter_Sort_Value_t *value,
                                             uint32_t paramId,
                                             uint32_t uiIndex)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY(("Cmdc_Urlg_Append_BasicDataType"));

    preStr = preStr; /* MISRA */
    value = value; /* MISRA */
    switch(type)
    {
        case CMDC_FILTER_PARAM_TYPE_BOOL:
            if(value->bool_value != NULL)
            {
                lStatus = Cmdc_AppendBooleanToUrl(value->bool_value[uiIndex], preStr, url);
            }
            break;

        case CMDC_FILTER_PARAM_TYPE_ENUM:
            if(value->int_value != NULL)
            {
                lStatus = Cmdc_AppendEnumToUrl((CMDC_API_Filter_Params_t)paramId, value->int_value[uiIndex], preStr, url);
            }
            break;

        case CMDC_FILTER_PARAM_TYPE_BITFIELD:
            if(value->int_value != NULL)
            {
                lStatus = Cmdc_AppendBitFieldToUrl((CMDC_API_Filter_Params_t)paramId, value->int_value[uiIndex], preStr, url);
            }
            break;

        case CMDC_FILTER_PARAM_TYPE_INT:
            if(value->int_value != NULL)
            {
                lStatus = Cmdc_AppendIntegerToUrl(paramId, value->int_value[uiIndex], preStr, url);
            }
            break;

        case CMDC_FILTER_PARAM_TYPE_UINT:
            if(value->int_value != NULL)
            {
                lStatus = Cmdc_AppendUnsignedIntegerToUrl(paramId, value->int_value[uiIndex], preStr, url);
            }
            break;

        case CMDC_FILTER_PARAM_TYPE_INT64:
            if(value->int64_value != NULL)
            {
                lStatus = Cmdc_AppendInteger64ToUrl((xuint64_t)value->int64_value[uiIndex], preStr, url);
            }
            break;

        case CMDC_FILTER_PARAM_TYPE_SYSLOC:
            if(value->sysloc_handle != NULL)
            {
                lStatus = Cmdc_AppendSysLocToUrl((CMDC_API_Filter_Params_t)paramId, value->sysloc_handle[uiIndex], cmdc_Urlg_GetSysLocPropID(paramId), preStr, url);
            }
            break;

        case CMDC_FILTER_PARAM_TYPE_SYSSTR:
            if(value->str_handle != NULL)
            {
                lStatus = Cmdc_AppendSystemStringToUrl(value->str_handle[uiIndex], preStr, url);
            }
            break;

        case CMDC_FILTER_PARAM_TYPE_SYSLANG:
            if(value->syslang_handle != NULL)
            {
                lStatus = Cmdc_AppendSysLangToUrl(value->syslang_handle[uiIndex], preStr, url);
            }
            break;

        case CMDC_FILTER_PARAM_TYPE_SYSTIME:
            if(value->time_value != NULL)
            {
                lStatus = Cmdc_AppendSystimeToUrl(value->time_value[uiIndex], preStr, url);
            }
            break;

        case CMDC_FILTER_PARAM_TYPE_CHANNEL:
            if(value->sysloc_handle != NULL)
            {
                lStatus = Cmdc_AppendChannelToUrl(value->sysloc_handle[uiIndex], preStr, url);
            }
            break;

        case CMDC_FILTER_PARAM_TYPE_NO_VALUE:
            if(value->bool_value != NULL)
            {
                lStatus = Cmdc_AppendNoValueToUrl(value->bool_value[uiIndex], preStr, url);
            }
            break;

        default:
            CMDC_LOG_INFO(("type not handled"));
            break;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_AppendBooleanToUrl(CMDC_API_Boolean_Type_t boolVal, const uint8_t *preStr, URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("Cmdc_AppendBooleanToUrl");

    CMDC_Urlg_AppendUrlString(url, preStr);

    if(boolVal == CMDC_API_BOOLEAN_TRUE)
    {
        CMDC_Urlg_AppendUrlString(url, (uint8_t *)"true");
    }
    else if(boolVal == CMDC_API_BOOLEAN_FALSE)
    {
        CMDC_Urlg_AppendUrlString(url, (uint8_t *)"false");
    }
    else
    {
        /* MISRA */
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_AppendEnumToUrl(CMDC_API_Filter_Params_t filterParamId, uint32_t intVal, const uint8_t *preStr, URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint8_t       *enumStr;
    uint8_t      *lUrlEncodedStr = NULL;

    CMDC_FN_ENTRY("Cmdc_AppendEnumToUrl");

    enumStr = CMDC_EnumValMappingStr((uint32_t)filterParamId, intVal);

    if(enumStr != NULL)
    {
        if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)enumStr,
                                                (char **)&lUrlEncodedStr))
        {
            CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            CMDC_Urlg_AppendUrlString(url, preStr);
            CMDC_Urlg_AppendUrlString(url, lUrlEncodedStr);
            HTTP_API_Free((char *)lUrlEncodedStr);
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_AppendBitFieldToUrl(CMDC_API_Filter_Params_t filterParamId, uint32_t intVal, const uint8_t *preStr, URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_OK;
    uint32_t                            uiCounter2 = 0U, uiCount = 0U;
    CMDC_Param_BitMap_Value_Mapping_t   *pstbitMapValMapping;
    CMDC_Request_Param_Config_t         *paramConfigArr[1] = {0};
    uint32_t                            lSeparator;

    CMDC_FN_ENTRY("Cmdc_AppendBitFieldToUrl");

    pstbitMapValMapping = cmdc_Urlg_GetBitMapValueMapping((uint32_t)filterParamId);
    paramConfigArr[0] = CMDC_Urlg_GetOptParameterConfig((uint32_t)filterParamId);
    lSeparator = paramConfigArr[0]->separator;

    if(pstbitMapValMapping != NULL)
    {
        CMDC_Urlg_AppendUrlString(url, preStr);
        for(uiCounter2 = 0U; uiCounter2 < CMDC_URLG_MAX_BITFIELD_VALS; uiCounter2++)
        {
            if(intVal & cmdc_Urlg_GetBitMapValMappingVal(pstbitMapValMapping, uiCounter2))
            {
                if(uiCount > 0U)
                {
                    if(CMDC_URL_LOGICAL_SEPERATOR_AND == lSeparator)
                    {
                        CMDC_Urlg_AppendUrlString(url, preStr);
                    }
                    else
                    {
                        CMDC_Urlg_AppendUrlString(url, (uint8_t *)",");
                    }
                }
                CMDC_Urlg_AppendUrlString(url, cmdc_Urlg_GetBitMapValMappingStr(pstbitMapValMapping, uiCounter2));
                uiCount++;
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_AppendIntegerToUrl(uint32_t paramId, uint32_t intVal, const uint8_t *preStr, URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;
    uint8_t tempStr[CMDC_CONST_32_BYTES] = "";

    CMDC_FN_ENTRY("Cmdc_AppendIntegerToUrl");

    CMDC_Urlg_AppendUrlString(url, preStr);
    (void)snprintf((char *)tempStr, CMDC_CONST_32_BYTES, "%d", intVal);

    CMDC_Urlg_AppendUrlString(url, tempStr);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_AppendInteger64ToUrl(xuint64_t int64Val, const uint8_t *preStr, URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;
    uint8_t tempStr[CMDC_CONST_32_BYTES] = "";

    CMDC_FN_ENTRY("Cmdc_AppendInteger64ToUrl");

    CMDC_Urlg_AppendUrlString(url, preStr);
    (void)snprintf((char *)tempStr, CMDC_CONST_32_BYTES, "%lld", int64Val);
    CMDC_Urlg_AppendUrlString(url, tempStr);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_AppendUnsignedIntegerToUrl(uint32_t paramId, uint32_t intVal, const uint8_t *preStr, URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;
    uint8_t tempStr[CMDC_CONST_32_BYTES] = "";

    CMDC_FN_ENTRY("Cmdc_AppendUnsignedIntegerToUrl");

    CMDC_Urlg_AppendUrlString(url, preStr);
    (void)snprintf((char *)tempStr, CMDC_CONST_32_BYTES, "%u", intVal);

    CMDC_Urlg_AppendUrlString(url, tempStr);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
#if 0
SYSTEM_STATUS Cmdc_AppendStringToUrl(const uint8_t *strVal, const uint8_t *preStr, uint8_t *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("Cmdc_AppendStringToUrl");

    strcat((char *)url, (const char *)preStr);
    strcat((char *)url, (const char *)strVal);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
#endif


static SYSTEM_STATUS Cmdc_AppendSysLocToUrl(CMDC_API_Filter_Params_t filterParamId,
                                     SYSTEMLOCATOR_Handle     sysLocHandle,
                                     SYSTEMLOCATOR_Propid     property_id,
                                     const uint8_t            *preStr,
                                     URLG_Url_Controller_t    *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint32_t        lPropertyValue = 0U;
    uint8_t         lTempLocStr[CMDC_MAX_SYSLOC_STRING_SIZE] = {0U};
    uint8_t         *lUrlEncodedStr = NULL;
    SYSTEMLOCATOR_Protocol lLocatorProtocol = SYSTEMLOCATOR_PROTOCOL_INVALID;
    uint32_t        lOnid = 0U, lTsid = 0U, lSvcid = 0U, lEvtid = 0U;

    CMDC_FN_ENTRY("Cmdc_AppendSysLocToUrl");

    do
    {
        if(sysLocHandle == SYSTEMLOCATOR_NULL_HANDLE)
        {
            CMDC_LOG_ERROR(("sysLocHandle is invalid"));
            break;
        }

        if(SYSTEMLOCATOR_GetProtocol(sysLocHandle, &lLocatorProtocol) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetProtocol failed"));
            break;
        }

        /*SKIT_PDL Requirement*/
        if(lLocatorProtocol == SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC)
        {
           if((filterParamId == CMDC_API_FILTER_SYSLOC_CONTENT_ID) ||
              (filterParamId == CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID))
           {
                    switch(filterParamId)
                    {
                        case CMDC_API_FILTER_SYSLOC_CONTENT_ID:
                            property_id = SYSTEMLOCATOR_PROPID_I_CONTENT_ID;
                            break;
                        case CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID:
                            property_id = SYSTEMLOCATOR_PROPID_I_INSTANCE_ID;
                            break;

                        default:
                            CMDC_LOG_ERROR(("locator type not handled"));
                            break;
                    }

                    if(SYSTEMLOCATOR_GetIntegerProperty(sysLocHandle,
                                                        property_id,
                                                        &lPropertyValue) != SYSTEMLOCATOR_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetIntegerProperty failed"));
                        break;
                    }
                    (void)snprintf((char *)lTempLocStr, (size_t)CMDC_MAX_SYSLOC_STRING_SIZE, "programid://%u", lPropertyValue);
            }
            else if((filterParamId == CMDC_API_FILTER_SYSLOC_PARENT_CLASSIFICATION_ID) ||
                    (filterParamId == CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID))
            {
                if(SYSTEMLOCATOR_GetIntegerProperty(sysLocHandle,
                                                    SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID,
                                                    &lPropertyValue) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetIntegerProperty failed"));
                    break;
                }
                (void)snprintf((char *)lTempLocStr, (size_t)CMDC_MAX_SYSLOC_STRING_SIZE, "%d", lPropertyValue);
            }
            else
            {
                /*To keep misra happy*/
            }
        }
        else if(lLocatorProtocol == SYSTEMLOCATOR_PROTOCOL_XSI)
        {
            if(filterParamId == CMDC_API_FILTER_SYSLOC_CONTENT_ID)
            {
                /*TODO: Need to check for loactor type if another entry comes here*/
                if(SYSTEMLOCATOR_GetIntegerProperty(sysLocHandle,
                                                    SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,
                                                    &lPropertyValue) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetIntegerProperty failed"));
                    break;
                }
                (void)snprintf((char *)lTempLocStr, (size_t)CMDC_MAX_SYSLOC_STRING_SIZE, "programid://%u", lPropertyValue);
            }
/* ULive01732523 : WP2870 -  Restart TV*/
            else if(filterParamId == CMDC_API_FILTER_SYSLOC_SERVICE_LIST)
            {
                if(SYSTEMLOCATOR_GetIntegerProperty(sysLocHandle,
                                                    SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,
                                                    &lPropertyValue) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetIntegerProperty failed"));
                    break;
                }
                /* We expect servicekey to be max 2 bytes long but its ok to keep extra */
                (void)snprintf((char *)lTempLocStr, (size_t)CMDC_MAX_SYSLOC_STRING_SIZE, "%d", lPropertyValue);
            }
            else
            {
                /*To keep misra happy*/
            }
        }
        else if(SYSTEMLOCATOR_PROTOCOL_DVB == lLocatorProtocol)
        {
            if (SYSTEMLOCATOR_GetIntegerProperty(sysLocHandle,
                                                 SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                                 &lOnid) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID) FAILED"));
            }
            else if (SYSTEMLOCATOR_GetIntegerProperty(sysLocHandle,
                                                      SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                                      &lTsid) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR (("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID) FAILED"));
            }
            else if (SYSTEMLOCATOR_GetIntegerProperty(sysLocHandle,
                                                      SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                                      &lSvcid) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_SERVICE_ID) FAILED"));
            }
            else
            {
                if (SYSTEMLOCATOR_GetIntegerProperty(sysLocHandle,
                                                     SYSTEMLOCATOR_PROPID_I_EVENT_ID,
                                                     &lEvtid) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_EVENT_ID) FAILED"));
                }
                (void)snprintf((char *)lTempLocStr, (size_t)CMDC_MAX_SYSLOC_STRING_SIZE, "dvb://%hu.%hu.%hu.%hu", (uint16_t)lOnid, (uint16_t)lTsid, (uint16_t)lSvcid, (uint16_t)lEvtid);
            }
        } /* Suuport for Generic URi Systemlocator filter */
        else if(SYSTEMLOCATOR_PROTOCOL_URI == lLocatorProtocol)
        {
            if(SYSTEMLOCATOR_GetStringProperty(sysLocHandle,
                                               SYSTEMLOCATOR_PROPID_S_URI,
                                               CMDC_MAX_SYSLOC_STRING_SIZE,
                                               lTempLocStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetStringProperty failed"));
                break;
            }

            if(!strcmp((char *)lTempLocStr, ""))
            {
                CMDC_LOG_ERROR(("Property string is empty"));
                break;
            }
        }

#ifdef EVOLUTION_CMCF_MUTEX_INIT_USED    /* CQ 1296882 */
#ifndef EVOLUTION_DONT_USE_GENERIC_ID_LOCATOR
        else if(SYSTEMLOCATOR_PROTOCOL_GENERIC_ID == lLocatorProtocol)
        {
            if(SYSTEMLOCATOR_GetStringProperty(sysLocHandle,
                                               SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                               CMDC_MAX_SYSLOC_STRING_SIZE,
                                               lTempLocStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetStringProperty failed"));
                break;
            }

            if(!strcmp((char *)lTempLocStr, ""))
            {
                CMDC_LOG_ERROR(("Property string is empty"));
                break;
            }
        }
#endif
#endif
        else
        {
            if(SYSTEMLOCATOR_GetStringProperty(sysLocHandle,
                                               property_id,
                                               CMDC_MAX_SYSLOC_STRING_SIZE,
                                               lTempLocStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetStringProperty failed"));
                break;
            }

            if(!strcmp((char *)lTempLocStr, ""))
            {
                CMDC_LOG_ERROR(("Property string is empty"));
                break;
            }
        }

        if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lTempLocStr,
                                                (char **)&lUrlEncodedStr))
        {
            CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
            break;
        }

        CMDC_Urlg_AppendUrlString(url, preStr);
        CMDC_Urlg_AppendUrlString(url, lUrlEncodedStr);

        HTTP_API_Free((char *)lUrlEncodedStr);

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


#if 0
SYSTEM_STATUS Cmdc_AppendSysStringToUrl(SYSTEMSTRING_Handle sysStrHandle, const uint8_t *preStr, uint8_t *url)
{
    SYSTEM_STATUS lStatus   = CMDC_API_STATUS_FAILED;
    uint8_t       *lStr     = NULL;
    uint8_t       *lEscStr  = NULL;

    CMDC_FN_ENTRY("Cmdc_AppendSysStringToUrl");

    if(sysStrHandle != SYSTEMSTRING_NULL_HANDLE)
    {
        if (Cmdc_GetStringFromHandle(sysStrHandle, &lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
        }
        else
        {
            strcat((char *)url, (const char *)preStr);
            if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lStr,
                                                    (char **)&lEscStr))
            {
                CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
            }
            else
            {
                strcat((char *)url, (const char *)lEscStr);
                HTTP_API_Free((char *)lEscStr);
            }
            CMDC_FREE(lStr);
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
#endif

static SYSTEM_STATUS Cmdc_AppendSysLangToUrl(SYSTEMLANG_ISO639 sysLang, const uint8_t *preStr, URLG_Url_Controller_t    *url)
{
    SYSTEM_STATUS           lStatus   = CMDC_API_STATUS_OK;
    SYSTEMLANG_ISO639_CODE  lSysLangCode;
    uint8_t                 tempStr[CMDC_CONST_32_BYTES] = "";

    CMDC_FN_ENTRY("Cmdc_AppendSysLangToUrl");

    if (SYSTEMLANG_GetIso639Code(sysLang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        CMDC_Urlg_AppendUrlString(url, preStr);
        (void)snprintf((char *)tempStr, CMDC_CONST_32_BYTES, "%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
        CMDC_Urlg_AppendUrlString(url, tempStr);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_AppendSystimeToUrl(SYSTEMTIME_TIMEDATE timeVal, const uint8_t *preStr, URLG_Url_Controller_t    *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;
    uint8_t         tempStr[CMDC_CONST_32_BYTES] = "";

    CMDC_FN_ENTRY("Cmdc_AppendSystimeToUrl");

    CMDC_Urlg_AppendUrlString(url, preStr);
    (void)snprintf((char *)tempStr, CMDC_CONST_32_BYTES, "%lld", ((xuint64_t)timeVal * 1000U));
    CMDC_Urlg_AppendUrlString(url, tempStr);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_AppendChannelToUrl(SYSTEMLOCATOR_Handle channelHandle, const uint8_t *preStr, URLG_Url_Controller_t    *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;
    uint8_t         *lChannelStr = NULL;

    CMDC_FN_ENTRY("Cmdc_AppendChannelToUrl");

    if(Cmdc_GetChannelStrFromLocator(&channelHandle, 1U, &lChannelStr) == CMDC_API_STATUS_OK)
    {
        CMDC_Urlg_AppendUrlString(url, preStr);
        CMDC_Urlg_AppendUrlString(url, lChannelStr);
        CMDC_FREE(lChannelStr);
        lChannelStr = NULL;
    }
    else
    {
        CMDC_LOG_ERROR(("Cmdc_GetChannelStrFromLocator failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_AppendNoValueToUrl(CMDC_API_Boolean_Type_t boolVal, const uint8_t *preStr, URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("Cmdc_AppendNoValueToUrl");

    if(boolVal == CMDC_API_BOOLEAN_TRUE)
    {
        CMDC_Urlg_AppendUrlString(url, preStr);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


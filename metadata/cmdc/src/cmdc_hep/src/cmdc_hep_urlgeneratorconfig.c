/*
   Copyright (c) Cisco Video Technologies Limited 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Cisco Video Technologies Limited and
   may not be used except in accordance with the terms
   of the licence that you have entered into with Cisco Video Technologies Limited.
   Use of this material without an express licence from
   Cisco Video Technologies Limited shall be an infringement
   of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include <http_api.h>
#include <http_api_async.h>
#include <diag.h>
#include <systemlocator.h>
#include <string.h>

#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "cmdc_hep_urlgeneratorconfig.h"
#include "cmdc_hep_optionalparaminfo.h"
#include "cmdc_hep_requestconfig.h"

typedef uint32_t CMDC_HEP_URL_LOGICAL_SEPERATOR;

static uint32_t cmdc_hep_Urlg_GetNumberUriParams(CMDC_HEP_API_RetrievalType_t eRequestType);

static SYSTEM_STATUS CMDC_HEP_Urlg_AllocMemory(HEP_URLG_Url_Controller_t *urlController);

static void CMDC_HEP_Urlg_AppendUrlString(
                                        HEP_URLG_Url_Controller_t*  urlCtrlr,
                                        const uint8_t*              paramStr);

static SYSTEM_STATUS Cmdc_Hep_Urlg_Append_BasicDataType(
                                             HEP_URLG_Url_Controller_t*         url,
                                             uint8_t*                           preStr,
                                             CMDC_HEP_Filter_Param_Type_t       type,
                                             CMDC_HEP_API_Filter_Sort_Value_t*  value,
                                             uint32_t                           paramId,
                                             uint32_t                           uiIndex);

static SYSTEM_STATUS CMDC_HEP_Urlg_FormOptParamStr(
                                const HEP_URLG_Param_Group_t*   paramGroupArr,
                                CMDC_HEP_PARAMBAG_PARAMETER_BAG filter_param_bag,
                                HEP_URLG_Url_Controller_t*      optParamCtrlr);
#if 0
static CMDC_HEP_Request_Param_Config_t* CMDC_HEP_Urlg_GetUriParameterConfig(
                                                    CMDC_HEP_Urlg_Request_Config_t* pstRequestConfig, 
                                                    uint32_t                        uiParamId);
#endif
static CMDC_HEP_Request_Param_Config_t*  CMDC_HEP_Urlg_GetOptParameterConfig(uint32_t uiParamId);

static SYSTEM_STATUS CMDC_HEP_Urlg_AppendDeviceInfo(
                                            CMDC_HEP_API_RetrievalType_t retrieval_type,
                                            HEP_URLG_Url_Controller_t*  urlCtrlr);

static SYSTEM_STATUS CMDC_HEP_Urlg_FormUri(
                              const HEP_URLG_Param_Group_t    *paramGroup,
                              CMDC_HEP_Urlg_Request_Config_t  *pstRequestConfig,
                              HEP_URLG_Url_Controller_t       *urlCtrlr,
                              CMDC_HEP_API_RetrievalType_t    reqType);

 /******************************************************************************
*
*  Function Name : cmdc_hep_Urlg_GetSortParamPreStr
*
******************************************************************************/
/*!
  *  \brief Retrieves the pre string for the Sort parameters
  *
  *  \param[in] uiParamId - Sort parameter
  *
  *  \return #Sort Pre String
  *
 ******************************************************************************/
uint8_t* cmdc_hep_Urlg_GetSortParamPreStr(uint32_t uiParamId)
{
    uint8_t *prestr = NULL;
    CMDC_HEP_Request_Param_Config_t *l_sortParamInfo = NULL;

    CMDC_HEP_FN_ENTRY("cmdc_hep_Urlg_GetSortParamPreStr");

    l_sortParamInfo = CMDC_HEP_Urlg_Get_SortParamInfo();
    if(uiParamId < (uint32_t)CMDC_HEP_API_SORT_TYPE_LAST)
    {
        prestr = l_sortParamInfo[uiParamId].pStr;
    }
    else
    {
        CMDC_HEP_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_HEP_FN_EXIT(0);
    return prestr;
}

 /******************************************************************************
*
*  Function Name : cmdc_hep_Urlg_GetFilterParamType
*
******************************************************************************/
/*!
  *  \brief Retrieves the filter type based on filter parameter 
  *
  *  \param[in] uiParamId - Filter parameter
  *
  *  \return # Filter type
  *
 ******************************************************************************/
CMDC_HEP_Filter_Param_Type_t cmdc_hep_Urlg_GetFilterParamType(uint32_t uiParamId)
{
    CMDC_HEP_Request_Param_Config_t *l_optionaParamInfo = NULL;
    CMDC_HEP_Filter_Param_Type_t    eType = CMDC_HEP_FILTER_PARAM_TYPE_UNDEF;

    CMDC_HEP_FN_ENTRY("cmdc_Urlg_GetFilterParamType");

    l_optionaParamInfo = CMDC_HEP_Urlg_Get_OptionalParamInfo();
    if(uiParamId < (uint32_t)CMDC_HEP_API_FILTER_LAST)
    {
        eType = l_optionaParamInfo[uiParamId].eType;
    }
    else
    {
        CMDC_HEP_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_HEP_FN_EXIT(0);
    return eType;
}

/******************************************************************************
*
*  Function Name : cmdc_hep_Urlg_GetSortParamType
*
******************************************************************************/
/*!
  *  \brief Retrieves the sort type based on sort parameter 
  *
  *  \param[in] uiParamId - Filter parameter
  *
  *  \return # sort type
  *
 ******************************************************************************/
CMDC_HEP_Filter_Param_Type_t cmdc_hep_Urlg_GetSortParamType(uint32_t uiParamId)
{
    CMDC_HEP_Request_Param_Config_t *l_optionaParamInfo = NULL;
    CMDC_HEP_Filter_Param_Type_t    eType = CMDC_HEP_FILTER_PARAM_TYPE_UNDEF;

    CMDC_HEP_FN_ENTRY("cmdc_hep_Urlg_GetSortParamType");

    if(uiParamId < (uint32_t)CMDC_HEP_API_SORT_TYPE_LAST)
    {
        l_optionaParamInfo = CMDC_HEP_Urlg_Get_SortParamInfo();
        eType = l_optionaParamInfo[uiParamId].eType;
    }
    else
    {
        CMDC_HEP_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_HEP_FN_EXIT(0);
    return eType;
}

/******************************************************************************
*
*  Function Name : cmdc_hep_Urlg_GetNumberUriParams
*
******************************************************************************/
/*!
  *  \brief Retrieves the number of URI parmeters based on the retrieval type
  *
  *  \param[in] eRequestType - retrieval type
  *
  *  \return # number of URI parmeters
  *
 ******************************************************************************/
static uint32_t cmdc_hep_Urlg_GetNumberUriParams(CMDC_HEP_API_RetrievalType_t eRequestType)
{
    uint32_t uiTotalNumOfUriParams = 0U;
    CMDC_HEP_Urlg_Request_Config_t *pRequestConfigArray;

    if((eRequestType > CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF) && (eRequestType < CMDC_HEP_API_RETRIEVAL_TYPE_LAST))
    {
        pRequestConfigArray = CMDC_HEP_Get_requestConfigArray();
        if(pRequestConfigArray[eRequestType].eRequestType != eRequestType)
        {
            /*Problem in request configuration*/
        }
        else
        {
            uiTotalNumOfUriParams = pRequestConfigArray[eRequestType].uiTotalNumOfUriParams;
        }
    }
    return uiTotalNumOfUriParams;
}

 /******************************************************************************
*
*  Function Name : CMDC_HEP_Urlg_IsUriParameter
*
******************************************************************************/
/*!
  *  \brief Checks if the parameter is part of the URI 
  *
  *  \param[in] pstRequestConfig - Request config
  *  \param[in] uiParamId - Parameter type
  *  \param[out] True/False - depending if the parameter is part of the URI

  *
  *  \return # True/False
  *
 ******************************************************************************/
bool CMDC_HEP_Urlg_IsUriParameter(
                                CMDC_HEP_Urlg_Request_Config_t *pstRequestConfig,
                                uint32_t                   uiParamId)
{
    uint32_t uiIndex;
    bool     status = false;

    pstRequestConfig = pstRequestConfig; /* MISRA */
    if(pstRequestConfig != NULL)
    {
        for(uiIndex = 0U; uiIndex < pstRequestConfig->uiTotalNumOfUriParams; uiIndex++)
        {
            if(pstRequestConfig->uriParams[uiIndex].uiParamId == uiParamId)
            {
                status = true;
                break;
            }
        }
    }
    return status;
}

 /******************************************************************************
*
*  Function Name : CMDC_HEP_Urlg_GetDependencyType
*
******************************************************************************/
/*!
  *  \brief Retrieves the dependency type Pre/Post for the paramater specified
  *
  *  \param[in] uiParamId - Parameter type
  *  \param[out] Dependency type
  *
  *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
  *
 ******************************************************************************/
CMDC_HEP_Urlg_Param_Dependency_Type_t CMDC_HEP_Urlg_GetDependencyType(uint32_t uiParamId)
{
    CMDC_HEP_Request_Param_Config_t       *l_optionaParamInfo = NULL;
    CMDC_HEP_Urlg_Param_Dependency_Type_t eDependencyType = CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_UNDEFINED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Urlg_GetDependencyType");

    l_optionaParamInfo = CMDC_HEP_Urlg_Get_OptionalParamInfo();
    if(uiParamId < (uint32_t)CMDC_HEP_API_FILTER_LAST)
    {
        eDependencyType = l_optionaParamInfo[uiParamId].eDependencyType;
    }
    else
    {
        CMDC_HEP_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_HEP_FN_EXIT(0);
    return eDependencyType;
}

 /******************************************************************************
*
*  Function Name : CMDC_HEP_Urlg_AllocMemory
*
******************************************************************************/
/*!
  *  \brief Allocates the memory for the URL
  *
  *  \param[in] urlController
  *
  *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
  *
 ******************************************************************************/
static SYSTEM_STATUS CMDC_HEP_Urlg_AllocMemory(HEP_URLG_Url_Controller_t *urlController)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Urlg_AllocMemory");

    if(urlController->totalSize == 0U)
    {
        urlController->totalSize = CMDC_HEP_MAX_URL_ALLOC_CHUNK_SIZE;
        urlController->freeSize  = CMDC_HEP_MAX_URL_ALLOC_CHUNK_SIZE;
        urlController->url = CMDC_HEP_MALLOC(CMDC_HEP_MAX_URL_ALLOC_CHUNK_SIZE);

        if(urlController->url != NULL)
        {
            memset(urlController->url, 0, CMDC_HEP_MAX_URL_ALLOC_CHUNK_SIZE);
        }

    }
    else
    {
        urlController->totalSize += CMDC_HEP_MAX_URL_ALLOC_CHUNK_SIZE;
        urlController->freeSize  += CMDC_HEP_MAX_URL_ALLOC_CHUNK_SIZE;
        urlController->url = CMDC_HEP_REALLOC(urlController->url, urlController->totalSize);
    }

    if(urlController->url != NULL)
    {
        lStatus = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

 /******************************************************************************
*
*  Function Name : CMDC_HEP_Urlg_AppendDeviceInfo
*
******************************************************************************/
/*!
  *  \brief Appends the device info to the URL depending on whether the devide id
  *         or the household id is set
  *
  *  \param[in] retrieval_type - Retrieval type to decide what type of device info should be appended
  *  \param[in] urlCtrlr - URL string to which the device info should be appended 
  *
  *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
  *
 ******************************************************************************/
static SYSTEM_STATUS CMDC_HEP_Urlg_AppendDeviceInfo(
                                            CMDC_HEP_API_RetrievalType_t retrieval_type,
                                            HEP_URLG_Url_Controller_t* urlCtrlr)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_FAILED;
    uint8_t* device_id = NULL;
#if 0
    uint8_t* household_id = NULL;
#endif
    uint8_t* device_id_type = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Urlg_AppendDeviceInfo");

    switch(retrieval_type)
    {
        case CMDC_HEP_API_RETRIEVAL_TYPE_AUTHORIZATION:
        case CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_HISTORY:
        {
            device_id = CMDC_HEP_API_GET_DEVICE_ID();
            device_id_type = CMDC_HEP_API_GET_DEVICE_ID_TYPE();
            if(NULL != device_id)
            {
                CMDC_HEP_Urlg_AppendUrlString(urlCtrlr, (uint8_t *)"deviceId=");
                CMDC_HEP_Urlg_AppendUrlString(urlCtrlr, (uint8_t *)device_id);
                CMDC_HEP_Urlg_AppendUrlString(urlCtrlr, (uint8_t *)"&deviceIdType=");
        #ifdef ENABLE_HEP_PB
                CMDC_HEP_Urlg_AppendUrlString(urlCtrlr, (uint8_t *)"GATEWAY");
        #else
                CMDC_HEP_Urlg_AppendUrlString(urlCtrlr, (uint8_t *)device_id_type);
        #endif
                lStatus = CMDC_HEP_API_STATUS_OK;
            }
        }
        break;

#if 0
        case CMDC_HEP_API_RETRIEVAL_TYPE_COMMIT_PURCHASE:
        {
            household_id = CMDC_HEP_API_GET_HOUSEHOLD_ID();
            if(NULL != household_id)
            {
                CMDC_HEP_Urlg_AppendUrlString(urlCtrlr, (uint8_t *)"householdId=");
                CMDC_HEP_Urlg_AppendUrlString(urlCtrlr, (uint8_t *)household_id);
            }
            else
            {
                lStatus = CMDC_HEP_API_STATUS_FAILED;
            }
        }
        break;
#endif

        default:
        {
            CMDC_HEP_LOG_ERROR(("Retrieval type not supported %u",retrieval_type));
        }
        break;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}


 /******************************************************************************
*
*  Function Name : CMDC_HEP_Urlg_AppendUrlString
*
******************************************************************************/
/*!
  *  \brief Appends the provided string to the URL string
  *
  *  \param[in] urlCtrlr - URL string database
  *  \param[in] paramStr - string to be appended to the URL 
  *
  *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
  *
 ******************************************************************************/
static void CMDC_HEP_Urlg_AppendUrlString(
                                HEP_URLG_Url_Controller_t  *urlCtrlr,
                                const uint8_t          *paramStr)
{
    uint32_t    uiStrLen = 0U, 
                lStatus = 1U, 
                original_len = 0, 
                total_len = 0;
    CMDC_HEP_FN_ENTRY("CMDC_HEP_Urlg_AppendUrlString");

    uiStrLen = strlen((char *)paramStr);

    while(uiStrLen >= urlCtrlr->freeSize)
    {
        if(CMDC_HEP_Urlg_AllocMemory(urlCtrlr) != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_Urlg_AllocMemory failed"));
            lStatus = 0U;
            break;
        }
    }

    if(lStatus)
    {
        original_len = (urlCtrlr->totalSize - urlCtrlr->freeSize);

        strncat((char *)(urlCtrlr->url + original_len),  (char *)paramStr, uiStrLen);

        total_len = original_len + uiStrLen;
        urlCtrlr->url[total_len+ 1] = '\0';

        urlCtrlr->freeSize -= uiStrLen;
    }

    CMDC_HEP_FN_EXIT(0);
}

 /******************************************************************************
*
*  Function Name : Cmdc_Hep_AppendSystemStringToUrl
*
******************************************************************************/
/*!
  *  \brief Appends the provided system string to the URL string
  *
  *  \param[in] urlCtrlr - URL string database
  *  \param[in] paramStr - string to be appended to the URL 
  *
  *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
  *
 ******************************************************************************/
static SYSTEM_STATUS Cmdc_Hep_AppendSystemStringToUrl(SYSTEMSTRING_Handle sysStrHandle,
                                                  const uint8_t *preStr,
                                                  HEP_URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS lStatus   = CMDC_HEP_API_STATUS_FAILED;
    uint8_t       *lStr     = NULL;
    uint8_t       *lEscStr  = NULL;

    CMDC_HEP_FN_ENTRY("Cmdc_Hep_AppendSystemStringToUrl");

    if(sysStrHandle != SYSTEMSTRING_NULL_HANDLE)
    {
        if (CMDC_HEP_GetStringFromHandle(sysStrHandle, &lStr) != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("Cmdc_Hep_AppendSystemStringToUrl failed"));
        }
        else
        {
            CMDC_HEP_Urlg_AppendUrlString(url, preStr);

            lEscStr = (uint8_t *)HTTP_API_Escape((const char *)lStr, (int)strlen((char *)lStr));
            CMDC_HEP_Urlg_AppendUrlString(url, lEscStr);
            HTTP_API_Free((char *)lEscStr);

            CMDC_HEP_FREE(lStr);
            lStr = NULL;
            lStatus = CMDC_HEP_API_STATUS_OK;
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}
#if 0
 /******************************************************************************
*
*  Function Name : Cmdc_Hep_AppendBooleanToUrl
*
******************************************************************************/
/*!
  *  \brief Appends the provided boolean to the URL string
  *
  *  \param[in] urlCtrlr - URL string database
  *  \param[in] paramStr - bool value to be appended to the URL 
  *
  *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
  *
 ******************************************************************************/
static SYSTEM_STATUS Cmdc_Hep_AppendBooleanToUrl(CMDC_HEP_API_BooleanType_t boolVal, const uint8_t *preStr, HEP_URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_OK;

    CMDC_HEP_FN_ENTRY("Cmdc_Hep_AppendBooleanToUrl");

    CMDC_HEP_Urlg_AppendUrlString(url, preStr);

    if(boolVal == CMDC_HEP_API_BOOLEAN_TRUE)
    {
        CMDC_HEP_Urlg_AppendUrlString(url, (uint8_t *)"true");
    }
    else if(boolVal == CMDC_HEP_API_BOOLEAN_FALSE)
    {
        CMDC_HEP_Urlg_AppendUrlString(url, (uint8_t *)"false");
    }
    else
    {
        /* MISRA */
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}
#endif
 /******************************************************************************
*
*  Function Name : Cmdc_Hep_AppendIntegerToUrl
*
******************************************************************************/
/*!
  *  \brief Appends the provided integer to the URL string
  *
  *  \param[in] urlCtrlr - URL string database
  *
  *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
  *
 ******************************************************************************/
static SYSTEM_STATUS Cmdc_Hep_AppendIntegerToUrl(uint32_t paramId, uint32_t intVal, const uint8_t *preStr, HEP_URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS   lStatus = CMDC_HEP_API_STATUS_OK;
    uint8_t tempStr[CMDC_HEP_CONST_32_BYTES] = "";

    CMDC_HEP_FN_ENTRY("Cmdc_Hep_AppendIntegerToUrl");

    CMDC_HEP_Urlg_AppendUrlString(url, preStr);
    (void)snprintf((char *)tempStr, CMDC_HEP_CONST_32_BYTES, "%d", intVal);

    CMDC_HEP_Urlg_AppendUrlString(url, tempStr);

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}
#if 0

static SYSTEM_STATUS Cmdc_Hep_AppendInteger64ToUrl(xuint64_t int64Val, const uint8_t *preStr, HEP_URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS   lStatus = CMDC_HEP_API_STATUS_OK;
    uint8_t tempStr[CMDC_HEP_CONST_32_BYTES] = "";

    CMDC_HEP_FN_ENTRY("Cmdc_Hep_AppendInteger64ToUrl");

    CMDC_HEP_Urlg_AppendUrlString(url, preStr);
    (void)snprintf((char *)tempStr, CMDC_HEP_CONST_32_BYTES, "%lld", int64Val);
    CMDC_HEP_Urlg_AppendUrlString(url, tempStr);

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_Hep_AppendSysLangToUrl(SYSTEMLANG_ISO639 sysLang, const uint8_t *preStr, HEP_URLG_Url_Controller_t    *url)
{
    SYSTEM_STATUS           lStatus   = CMDC_HEP_API_STATUS_OK;
    SYSTEMLANG_ISO639_CODE  lSysLangCode;
    uint8_t                 tempStr[CMDC_HEP_CONST_32_BYTES] = "";

    CMDC_HEP_FN_ENTRY("Cmdc_Hep_AppendSysLangToUrl");

    if (SYSTEMLANG_GetIso639Code(sysLang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
        lStatus = CMDC_HEP_API_STATUS_FAILED;
    }
    else
    {
        CMDC_HEP_Urlg_AppendUrlString(url, preStr);
        (void)snprintf((char *)tempStr, CMDC_HEP_CONST_32_BYTES, "%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
        CMDC_HEP_Urlg_AppendUrlString(url, tempStr);
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}
#endif
static SYSTEM_STATUS Cmdc_Hep_AppendSystimeToUrl(SYSTEMTIME_TIMEDATE timeVal, const uint8_t *preStr, HEP_URLG_Url_Controller_t    *url)
{
    SYSTEM_STATUS   lStatus = CMDC_HEP_API_STATUS_OK;
    SYSTEM_STATUS   systemtime_status = SYSTEMTIME_STATUS_FAILED;
    uint8_t         tempStr[CMDC_HEP_CONST_32_BYTES] = "";
    SYSTEMTIME_CLOCK_CALENDAR clockcalendar ={0};

    CMDC_HEP_FN_ENTRY("Cmdc_Hep_AppendSystimeToUrl");

    CMDC_HEP_Urlg_AppendUrlString(url, preStr);

    systemtime_status = SYSTEMTIME_ConvertTimeDateToClockCalendar(timeVal, &clockcalendar);
    if(SYSTEMTIME_STATUS_OK == systemtime_status)
    {
        snprintf((char *)tempStr, CMDC_HEP_CONST_32_BYTES, "%d-%d-%d", clockcalendar.year, clockcalendar.month, clockcalendar.day);
        CMDC_HEP_Urlg_AppendUrlString(url, tempStr);
    }
    else
    {
        lStatus = CMDC_HEP_API_STATUS_FAILED;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}
#if 0
static SYSTEM_STATUS Cmdc_Hep_AppendNoValueToUrl(CMDC_HEP_API_BooleanType_t boolVal, const uint8_t *preStr, HEP_URLG_Url_Controller_t *url)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_OK;

    CMDC_HEP_FN_ENTRY("Cmdc_Hep_AppendNoValueToUrl");

    if(boolVal == CMDC_HEP_API_BOOLEAN_TRUE)
    {
        CMDC_HEP_Urlg_AppendUrlString(url, preStr);
    }
    else if(boolVal == CMDC_HEP_API_BOOLEAN_FALSE)
    {
        CMDC_HEP_LOG_INFO(("Filter value is set to false,keyword string not appended in URl"));
    }
    else
    {
        /* MISRA */
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}
#endif
static SYSTEM_STATUS Cmdc_Hep_Urlg_Append_BasicDataType(
                                             HEP_URLG_Url_Controller_t *url, uint8_t *preStr,
                                             CMDC_HEP_Filter_Param_Type_t type,
                                             CMDC_HEP_API_Filter_Sort_Value_t *value,
                                             uint32_t paramId,
                                             uint32_t uiIndex)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_FAILED;

    preStr = preStr; /* MISRA */
    value = value; /* MISRA */
    switch(type)
    {
    #if 0
        case CMDC_HEP_FILTER_PARAM_TYPE_BOOL:
            if(value->bool_value != NULL)
            {
                lStatus = Cmdc_Hep_AppendBooleanToUrl(value->bool_value[uiIndex], preStr, url);
            }
            break;

        case CMDC_HEP_FILTER_PARAM_TYPE_ENUM:
            if(value->int_value != NULL)
            {
                /*TBD*/
            }
            break;

        case CMDC_HEP_FILTER_PARAM_TYPE_BITFIELD:
            if(value->int_value != NULL)
            {
                /*TBD*/
            }
            break;
#endif
        case CMDC_HEP_FILTER_PARAM_TYPE_INT:
            if(value->int_value != NULL)
            {
                lStatus = Cmdc_Hep_AppendIntegerToUrl(paramId, value->int_value[uiIndex], preStr, url);
            }
            break;
#if 0
        case CMDC_HEP_FILTER_PARAM_TYPE_INT64:
            if(value->int64_value != NULL)
            {
                lStatus = Cmdc_Hep_AppendInteger64ToUrl((xuint64_t)value->int64_value[uiIndex], preStr, url);
            }
            break;

        case CMDC_HEP_FILTER_PARAM_TYPE_SYSLOC:
            if(value->sysloc_handle != NULL)
            {
                /*TBD*/
            }
            break;
#endif
        case CMDC_HEP_FILTER_PARAM_TYPE_SYSSTR:
            if(value->str_handle != NULL)
            {
                lStatus = Cmdc_Hep_AppendSystemStringToUrl(value->str_handle[uiIndex], preStr, url);
            }
            break;
#if 0
        case CMDC_HEP_FILTER_PARAM_TYPE_SYSLANG:
            if(value->syslang_handle != NULL)
            {
                lStatus = Cmdc_Hep_AppendSysLangToUrl(value->syslang_handle[uiIndex], preStr, url);
            }
            break;
#endif

        case CMDC_HEP_FILTER_PARAM_TYPE_SYSTIME:
            if(value->time_value != NULL)
            {
                lStatus = Cmdc_Hep_AppendSystimeToUrl(value->time_value[uiIndex], preStr, url);
            }
            break;

#if 0
        case CMDC_HEP_FILTER_PARAM_TYPE_NO_VALUE:
            if(value->bool_value != NULL)
            {
                lStatus = Cmdc_Hep_AppendNoValueToUrl(value->bool_value[uiIndex], preStr, url);
            }
            break;
#endif
        default:
            break;
    }
    return lStatus;
}

 /******************************************************************************
*
*  Function Name : CMDC_HEP_Urlg_AppendParamToUrl
*
******************************************************************************/
/*!
  *  \brief Appends the optional param to the URL string
  *
  *  \param[in] urlCtrlr - URL string database
  *
  *  \return #CMDC_HEP_API_STATUS_OK on successful execution.
  *  \return Other #CMDC_HEP_API_STATUS_FAILED value if an error occured.
  *
 ******************************************************************************/
static SYSTEM_STATUS CMDC_HEP_Urlg_AppendParamToUrl(
                                                HEP_URLG_Url_Controller_t  *urlCtrlr,
                                                CMDC_HEP_API_Filter_Info_t      **pstFilterInfo,
                                                CMDC_HEP_Request_Param_Config_t **paramConfigArr,
                                                CMDC_HEP_PARAMBAG_PARAMETER_BAG filter_param_bag,
                                                CMDC_HEP_URL_LOGICAL_SEPERATOR seperator,
                                                CMDC_HEP_API_RetrievalType_t    reqRetrivalType)
{
    SYSTEM_STATUS   lStatus          = CMDC_HEP_API_STATUS_OK;
    uint32_t        uiIndex          = 0U;
    uint8_t         *preStr          = NULL;
    HEP_URLG_Url_Controller_t           lAppendString    = {0U};

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Urlg_AppendParamToUrl");

    paramConfigArr = paramConfigArr; /* MISRA */
    pstFilterInfo = pstFilterInfo; /* MISRA */

    if(CMDC_HEP_Urlg_AllocMemory(&lAppendString) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_Urlg_AllocMemory failed"));
        lStatus = CMDC_HEP_API_STATUS_FAILED;
    }
    else if((paramConfigArr[0]->eDependencyLevel == CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_HARD) &&
           (pstFilterInfo[1] == NULL))
    {
        CMDC_HEP_LOG_ERROR(("INvalid parameters"));
    }
    else
    {
        preStr = paramConfigArr[0]->pStr;

        for(uiIndex = 0U; uiIndex < pstFilterInfo[0]->num_of_values; uiIndex++)
        {
            if(uiIndex > 0U)
            {
                if(seperator == CMDC_HEP_URL_LOGICAL_SEPERATOR_COMMA)
                {
                    CMDC_HEP_Urlg_AppendUrlString(&lAppendString, (uint8_t *)",");
                    preStr = (uint8_t *)"";
                }
            }
            
            (void)Cmdc_Hep_Urlg_Append_BasicDataType(&lAppendString, preStr, paramConfigArr[0]->eType, &pstFilterInfo[0]->value, (uint32_t)pstFilterInfo[0]->filter_param_id, uiIndex);
            if((paramConfigArr[1] != NULL) && (pstFilterInfo[1] != NULL))
            {
                (void)Cmdc_Hep_Urlg_Append_BasicDataType(&lAppendString, paramConfigArr[1]->pStr, paramConfigArr[1]->eType, &pstFilterInfo[1]->value, (uint32_t)pstFilterInfo[1]->filter_param_id, uiIndex);
            }
        }
        CMDC_HEP_Urlg_AppendUrlString(urlCtrlr, lAppendString.url);
    }

    if(NULL != lAppendString.url)
    {
        CMDC_HEP_FREE(lAppendString.url);
        lAppendString.url = NULL;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

static CMDC_HEP_Request_Param_Config_t* CMDC_HEP_Urlg_GetUriParameterConfig(
                                                    CMDC_HEP_Urlg_Request_Config_t *pstRequestConfig, 
                                                    uint32_t uiParamId)
{
    uint32_t uiIndex;
    CMDC_HEP_Request_Param_Config_t *paramConfig = NULL;

    CMDC_HEP_FN_ENTRY(("CMDC_HEP_Urlg_GetUriParameterConfig"));

    for(uiIndex = 0U; uiIndex < pstRequestConfig->uiTotalNumOfUriParams; uiIndex++)
    {
        if(pstRequestConfig->uriParams[uiIndex].uiParamId == uiParamId)
        {
            paramConfig = &pstRequestConfig->uriParams[uiIndex];
            break;
        }
    }

    CMDC_HEP_FN_EXIT(0);
    return paramConfig;
}

static SYSTEM_STATUS CMDC_HEP_Urlg_FormUri(
                              const HEP_URLG_Param_Group_t    *paramGroup,
                              CMDC_HEP_Urlg_Request_Config_t  *pstRequestConfig,
                              HEP_URLG_Url_Controller_t       *urlCtrlr,
                              CMDC_HEP_API_RetrievalType_t    reqType)
{
    SYSTEM_STATUS   lStatus                             = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_Filter_Info_t      *pstFilterInfo[2]   = {NULL, NULL};
    CMDC_HEP_Request_Param_Config_t *paramConfigArr[2]  = {NULL, NULL};
    uint32_t                        uiIndex;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Urlg_FormUri");

    /*sortArray based on the param order */
    if(paramGroup->uiNumOfParams > 1U)
    {
        /*CMDC_Urlg_SortArray(pstRequestConfig, paramGroup->pstParams, paramGroup->uiNumOfParams); Pooja TBD sort*/
    }

    for(uiIndex = 0U; uiIndex < paramGroup->uiNumOfParams; uiIndex++)
    {
        memset(pstFilterInfo, 0, (size_t)(2U * sizeof(CMDC_HEP_API_Filter_Info_t *)));
        memset(paramConfigArr, 0, (size_t)(2U * sizeof(CMDC_HEP_Request_Param_Config_t *)));

        paramConfigArr[0] = CMDC_HEP_Urlg_GetUriParameterConfig(pstRequestConfig, (uint32_t)paramGroup->pstParams[uiIndex]->filter_param_id);

        if(paramConfigArr[0]->eDependencyType == CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_POST)
        {
            pstFilterInfo[0] = paramGroup->pstParams[uiIndex];
            if(((uiIndex + 1U) < paramGroup->uiNumOfParams) && (paramGroup->pstParams[uiIndex + 1U] != NULL) )
            {
                paramConfigArr[1] = CMDC_HEP_Urlg_GetUriParameterConfig(pstRequestConfig, (uint32_t)paramGroup->pstParams[uiIndex + 1U]->filter_param_id);
                pstFilterInfo[1]  = paramGroup->pstParams[uiIndex + 1U];
                uiIndex++;
            }
        }
        else if(paramConfigArr[0]->eDependencyType == CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_PRE)
        {
            if(((uiIndex + 1U) < paramGroup->uiNumOfParams) && (paramGroup->pstParams[uiIndex + 1U] != NULL) )
            {
                paramConfigArr[0] = CMDC_HEP_Urlg_GetUriParameterConfig(pstRequestConfig, (uint32_t)paramGroup->pstParams[uiIndex + 1U]->filter_param_id);
                pstFilterInfo[0] = paramGroup->pstParams[uiIndex + 1U];
                paramConfigArr[1] = CMDC_HEP_Urlg_GetUriParameterConfig(pstRequestConfig, (uint32_t)paramGroup->pstParams[uiIndex]->filter_param_id);
                pstFilterInfo[1] = paramGroup->pstParams[uiIndex];
                uiIndex++;
            }
            else
            {
                pstFilterInfo[0] = paramGroup->pstParams[uiIndex];
            }
        }
        else
        {
            pstFilterInfo[0] = paramGroup->pstParams[uiIndex];
        }

        if(CMDC_HEP_Urlg_AppendParamToUrl(urlCtrlr,
                                      pstFilterInfo,
                                      paramConfigArr,
                                      0U, CMDC_HEP_URL_LOGICAL_SEPERATOR_COMMA,
                                      reqType) != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_Urlg_AppendParamToUrl failed"));
            lStatus = CMDC_HEP_API_STATUS_FAILED;
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

#if 0
static CMDC_HEP_API_Filter_Info_t* CMDC_HEP_Urlg_Search_Param(const HEP_URLG_Param_Group_t *depParamGroup, uint32_t paramId)
{
    uint32_t uiIndex;
    CMDC_HEP_API_Filter_Info_t *pstFilterInfo = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Urlg_Search_Param");

    for(uiIndex = 0U; uiIndex < depParamGroup->uiNumOfParams; uiIndex++)
    {
        if((uint32_t)depParamGroup->pstParams[uiIndex]->filter_param_id == paramId)
        {
            pstFilterInfo = depParamGroup->pstParams[uiIndex];
            break;
        }
    }

    CMDC_HEP_FN_EXIT(0);
    return pstFilterInfo;
}
#endif

static CMDC_HEP_Request_Param_Config_t*  CMDC_HEP_Urlg_GetOptParameterConfig(uint32_t uiParamId)
{
    CMDC_HEP_Request_Param_Config_t* paramConfig = NULL;
    CMDC_HEP_Request_Param_Config_t* l_optionaParamInfo = NULL;

    CMDC_HEP_FN_ENTRY(("CMDC_HEP_Urlg_GetOptParameterConfig"));

    l_optionaParamInfo = CMDC_HEP_Urlg_Get_OptionalParamInfo();

    if(uiParamId < (uint32_t)CMDC_HEP_API_FILTER_LAST)
    {
        paramConfig = &l_optionaParamInfo[uiParamId];
    }
    else
    {
        CMDC_HEP_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_HEP_FN_EXIT(0);
    return paramConfig;
}

static SYSTEM_STATUS CMDC_HEP_Urlg_FormOptParamStr(const HEP_URLG_Param_Group_t    *paramGroupArr,
                               CMDC_HEP_PARAMBAG_PARAMETER_BAG filter_param_bag,
                               HEP_URLG_Url_Controller_t       *optParamCtrlr)
{
    SYSTEM_STATUS lStatus  = CMDC_HEP_API_STATUS_OK;
    uint32_t uiIndex;
    CMDC_HEP_Request_Param_Config_t *paramConfigArr[2] = {0};
    CMDC_HEP_API_Filter_Info_t      *pstFilterInfo[2] = {0};

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Urlg_FormOptParamStr");

    /*Forming the URL from the No dependency group */
    for(uiIndex = 0U; uiIndex < paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_NO_DEPENDENCY].uiNumOfParams; uiIndex++)
    {
        pstFilterInfo[0] = paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams[uiIndex];
        paramConfigArr[0] = CMDC_HEP_Urlg_GetOptParameterConfig((uint32_t)pstFilterInfo[0]->filter_param_id);
        if(paramConfigArr[0] != NULL)
        {
            if(CMDC_HEP_Urlg_AppendParamToUrl(optParamCtrlr,
                                          pstFilterInfo,
                                          paramConfigArr,
                                          filter_param_bag, paramConfigArr[0]->separator,
                                          CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_Urlg_AppendParamToUrl failed"));
                lStatus  = CMDC_HEP_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_HEP_LOG_WARN(("CMDC_Urlg_GetOptParameterConfig for paramid = %d failed, so skipping it", pstFilterInfo[0]->filter_param_id));
        }
    }

    /*Forming the URL from the Pre and Post dependency group */
#if 0
    for(uiIndex = 0U; uiIndex < paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_POST_DEPENDENCY].uiNumOfParams; uiIndex++)
    {
        paramConfigArr[0] = CMDC_HEP_Urlg_GetOptParameterConfig((uint32_t)paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_POST_DEPENDENCY].pstParams[uiIndex]->filter_param_id);

        if(paramConfigArr[0] != NULL)
        {
            paramConfigArr[1] = CMDC_HEP_Urlg_GetOptParameterConfig((uint32_t)paramConfigArr[0]->uiDependentParamId);
            pstFilterInfo[0] = paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_POST_DEPENDENCY].pstParams[uiIndex];
            pstFilterInfo[1] = CMDC_HEP_Urlg_Search_Param(&paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_PRE_DEPENDENCY], paramConfigArr[0]->uiDependentParamId);

            if(CMDC_HEP_Urlg_AppendParamToUrl(optParamCtrlr,
                                          pstFilterInfo,
                                          paramConfigArr,
                                          0U, CMDC_HEP_URL_LOGICAL_SEPERATOR_AND,
                                          CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_Urlg_AppendParamToUrl failed"));
                lStatus  = CMDC_HEP_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_HEP_LOG_WARN(("CMDC_Urlg_GetOptParameterConfig for paramid = %d failed, so skipping it", paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_POST_DEPENDENCY].pstParams[uiIndex]->filter_param_id));
        }
    }
#endif

    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;
}

static SYSTEM_STATUS CMDC_HEP_Urlg_GroupParams(
                                  CMDC_HEP_API_RetrievalType_t   eRequestType,
                                  CMDC_HEP_Urlg_Request_Config_t  *pstRequestConfig,
                                  CMDC_HEP_PARAMBAG_PARAMETER_BAG filter_param_bag,
                                  HEP_URLG_Param_Group_t          *paramGroupArr)
{
    SYSTEM_STATUS               lStatus        = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_Filter_Info_t      *pstFilterInfo = NULL;
    CMDC_HEP_ParamBag_Parameter_t   *pParam;
    uint32_t                    uiNumOfParams, uiNumOfFilters = 0;
    CMDC_HEP_Urlg_Param_Dependency_Type_t eDependencyType;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Urlg_GroupParams");

    if(CMDC_HEP_ParamBag_GetParameterCount(filter_param_bag, &uiNumOfFilters) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_INFO(("There are no filter parameters set"));
    }

    if(uiNumOfFilters > 0U)
    {
        paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI].uiNumOfParams = 0U;
        uiNumOfParams                  = cmdc_hep_Urlg_GetNumberUriParams(eRequestType);
        if(uiNumOfParams > 0U)
        {
            paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI].pstParams = CMDC_HEP_MALLOC(uiNumOfParams * sizeof(CMDC_HEP_API_Filter_Info_t *));
        }

        if((uiNumOfParams > 0) && (NULL == paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI].pstParams))
        {
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else if(NULL == (paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams = CMDC_HEP_MALLOC(uiNumOfFilters * sizeof(CMDC_HEP_API_Filter_Info_t *))))
        {
            CMDC_HEP_FREE(paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI].pstParams);
            paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI].pstParams = NULL;
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else if(NULL == (paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_PRE_DEPENDENCY].pstParams     = CMDC_HEP_MALLOC(uiNumOfFilters * sizeof(CMDC_HEP_API_Filter_Info_t *))))
        {
            CMDC_HEP_FREE(paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI].pstParams);
            paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI].pstParams = NULL;
            CMDC_HEP_FREE(paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams);
            paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams = NULL;
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else if(NULL == (paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_POST_DEPENDENCY].pstParams     = CMDC_HEP_MALLOC(uiNumOfFilters * sizeof(CMDC_HEP_API_Filter_Info_t *))))
        {
            CMDC_HEP_FREE(paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI].pstParams);
            paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI].pstParams = NULL;
            CMDC_HEP_FREE(paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams);
            paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams = NULL;
            CMDC_HEP_FREE(paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_PRE_DEPENDENCY].pstParams);
            paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_PRE_DEPENDENCY].pstParams = NULL;
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
           paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_PRE_DEPENDENCY].uiNumOfParams = 0U;
           paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_NO_DEPENDENCY].uiNumOfParams = 0U;
           paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_POST_DEPENDENCY].uiNumOfParams = 0U;
           lStatus = CMDC_HEP_API_STATUS_OK;
        }
    }

    if(lStatus == CMDC_HEP_API_STATUS_OK)
    {
        lStatus = CMDC_HEP_ParamBag_GetFirstParameter(filter_param_bag, &pParam);
    }

    while(lStatus == CMDC_HEP_API_STATUS_OK)
    {
        pstFilterInfo = pParam->data.filterInfo;

        /*check if the param is part of URI */
        if(CMDC_HEP_Urlg_IsUriParameter(pstRequestConfig, (uint32_t)pstFilterInfo->filter_param_id) == true)
        {
            paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI].pstParams[paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI].uiNumOfParams] = pstFilterInfo;
            paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI].uiNumOfParams++;
        }
        else
        {
            eDependencyType = CMDC_HEP_Urlg_GetDependencyType((uint32_t)pstFilterInfo->filter_param_id);
            switch(eDependencyType)
            {
                 case CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE:
                    paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams[paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_NO_DEPENDENCY].uiNumOfParams] = pstFilterInfo;
                    paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_NO_DEPENDENCY].uiNumOfParams++;
                    break;

                case CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_PRE:
                    paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_PRE_DEPENDENCY].pstParams[paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_PRE_DEPENDENCY].uiNumOfParams] = pstFilterInfo;
                    paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_PRE_DEPENDENCY].uiNumOfParams++;
                    break;

                case CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_POST:
                    paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_POST_DEPENDENCY].pstParams[paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_POST_DEPENDENCY].uiNumOfParams] = pstFilterInfo;
                    paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_POST_DEPENDENCY].uiNumOfParams++;
                    break;

                default:
                    CMDC_HEP_LOG_WARN(("Invalid depedency type"));
                    break;
            }
        }
        lStatus = CMDC_HEP_ParamBag_GetNextParameter(filter_param_bag, &pParam);
    }

    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;
}

static void CMDC_HEP_Urlg_FormSortString(
                                     CMDC_HEP_PARAMBAG_PARAMETER_BAG sort_param_bag,
                                     HEP_URLG_Url_Controller_t       *urlCtrlr)
{
    SYSTEM_STATUS                   lStatus = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_ParamBag_Parameter_t   *pParam = NULL;
    uint8_t                         *pStr = NULL, *pTempStr = NULL;
    CMDC_HEP_API_Sort_Info_t        *pstSortInfo = NULL;
    HEP_URLG_Url_Controller_t       lAppendString      = {0U};
    uint32_t                        lAppendLength = 0U;
    uint8_t                         lSortString[64] = "";

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Urlg_FormSortString");

    if(CMDC_HEP_Urlg_AllocMemory(&lAppendString) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_Urlg_AllocMemory failed for Append String"));
        return;
    }

    lStatus = CMDC_HEP_ParamBag_GetFirstParameter(sort_param_bag, &pParam);
    if(lStatus == CMDC_HEP_API_STATUS_OK)
    {
        while(lStatus == CMDC_HEP_API_STATUS_OK)
        {
            pstSortInfo = pParam->data.sortInfo;

            pStr = cmdc_hep_Urlg_GetSortParamPreStr((uint32_t)pstSortInfo->sort_criteria);

            if(pStr != NULL)
            {
                pTempStr = (uint8_t *)strchr((char *)pStr, '+');

                if(pTempStr != NULL)
                {
                    lAppendLength = (uint32_t)(strlen((char *)pStr) - strlen((char *)pTempStr));
                    strncpy((char *)lSortString, (const char *)pStr, (size_t )lAppendLength);
                    lSortString[lAppendLength] = (uint8_t )'\0';
                    CMDC_HEP_Urlg_AppendUrlString(&lAppendString, lSortString);

                    if(pstSortInfo->sort_direction == CMDC_HEP_API_SORT_DIRECTION_ASCENDING) 
                    {
                       CMDC_HEP_Urlg_AppendUrlString(&lAppendString, (uint8_t *)"%2b");
                    }
                    else if(pstSortInfo->sort_direction == CMDC_HEP_API_SORT_DIRECTION_DESCENDING) 
                    {
                        CMDC_HEP_Urlg_AppendUrlString(&lAppendString, (uint8_t *)"-");
                    }
                    else
                    {
                        /* MISRA */
                    }
                    pTempStr++;
                    CMDC_HEP_Urlg_AppendUrlString(&lAppendString, (uint8_t *)(pTempStr));
                }
                else
                {
                     CMDC_HEP_Urlg_AppendUrlString(&lAppendString, pStr);
                }

#if 0                       /*TBD*/
                /* Need to check the num_of_values as it is a must for sorting by "relevancy" */
                if((pstSortInfo->sort_criteria == CMDC_API_PB_SORT_TYPE_RELEVANCY) && (pstSortInfo->num_of_values > 0U))
                {
                    (void)Cmdc_Hep_Urlg_Append_BasicDataType(&lAppendString,
                                                         (uint8_t *)"~",
                                                         CMDC_HEP_FILTER_PARAM_TYPE_SYSSTR,
                                                         &(pstSortInfo->value),
                                                         (uint32_t)pstSortInfo->sort_criteria,
                                                         0U);
                }
#endif
            }
            else
            {
                CMDC_HEP_LOG_WARN(("number of values shouldn't be zero for sort criteria %d", pstSortInfo->sort_criteria));
            }

            lStatus = CMDC_HEP_ParamBag_GetNextParameter(sort_param_bag, &pParam);
        }

        CMDC_HEP_Urlg_AppendUrlString(urlCtrlr, lAppendString.url);
    }
    else
    {
        CMDC_HEP_LOG_INFO(("No Sort parameters set"));
    }

    if(NULL != lAppendString.url)
    {
        CMDC_HEP_FREE(lAppendString.url);
        lAppendString.url = NULL;
    }

    CMDC_HEP_FN_EXIT(0);
}

SYSTEM_STATUS CMDC_HEP_GenerateRequestURL(const CMDC_HEP_Request_Data_Instance *pReqDataInfo,uint8_t **pReqUrl)
{
    SYSTEM_STATUS                   uiStatus  = CMDC_HEP_API_STATUS_OK;
    HEP_URLG_Param_Group_t          paramGroupArr[4] = {{0U}, {0U}, {0U}, {0U}};
    HEP_URLG_Url_Controller_t       stURIPart      = {0U},
                                    stOptUrlCtrlr = {0};
    CMDC_HEP_Urlg_Request_Config_t* reqConfig  = NULL;
    uint32_t                        uiIndex = 0,
                                    jsonUrlStrSize = 0;
    uint8_t*                        serverLocation = NULL;


    CMDC_HEP_FN_ENTRY("CMDC_HEP_GenerateRequestURL");

    do
    {
        reqConfig = CMDC_HEP_Urlg_GetRequestConfig(pReqDataInfo);
        if(NULL == reqConfig)
        {
            CMDC_HEP_LOG_ERROR(("Reqconfig is NULL"));
            uiStatus = CMDC_HEP_API_STATUS_FAILED;
            break;
        }

        uiStatus = CMDC_HEP_Urlg_GroupParams(
                                            pReqDataInfo->req_config_params.req_id, 
                                            reqConfig,
                                            pReqDataInfo->filter_param_handle, 
                                            paramGroupArr);
        if(CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE == uiStatus)
        {
            CMDC_HEP_LOG_ERROR(("Memory not available"));
            break;
        }

        if(CMDC_HEP_Urlg_AllocMemory(&stURIPart) != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_Urlg_AllocMemory failed for stURIPart"));
            uiStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        if(CMDC_HEP_Urlg_AllocMemory(&stOptUrlCtrlr) != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_Urlg_AllocMemory failed for stOptUrlCtrlr"));
            uiStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        /*Append Server location str for the request */
        serverLocation = CMDC_HEP_API_GET_SERVER_LOC();
        if(NULL == serverLocation)
        {
            CMDC_HEP_LOG_ERROR(("Server location not set"));
            uiStatus = CMDC_HEP_API_STATUS_FAILED;
            break;
        }
        
        CMDC_HEP_Urlg_AppendUrlString(&stURIPart, serverLocation);

        /*Append Pre Parameter str for the request */
        CMDC_HEP_Urlg_AppendUrlString(&stURIPart, reqConfig->preParamString);

        /*Form URI Part */
        uiStatus = CMDC_HEP_Urlg_FormUri(
                            &paramGroupArr[CMDC_HEP_URLG_PARAM_GROUP_URI],
                            reqConfig,
                            &stURIPart,
                            pReqDataInfo->req_config_params.req_id);
        if(CMDC_HEP_API_STATUS_OK != uiStatus)
        {
            CMDC_HEP_LOG_ERROR(("Forming URI String failed"));
            break;
        }

        /*Append remaining depedency filter params*/
        uiStatus = CMDC_HEP_Urlg_FormOptParamStr(paramGroupArr, pReqDataInfo->filter_param_handle, &stOptUrlCtrlr);
        if(CMDC_HEP_API_STATUS_OK != uiStatus)
        {
            CMDC_HEP_LOG_ERROR(("Forming Optional String failed"));
            break;
        }

        CMDC_HEP_Urlg_AppendUrlString(&stURIPart, (uint8_t *)"?");

        /* NOTE: As of now either of deviceId or householdId is mandatory
         * so if the same is not set, there will be no request sent to the 
         * server
         */
        uiStatus = CMDC_HEP_Urlg_AppendDeviceInfo(
                                                pReqDataInfo->req_config_params.req_id,
                                                &stURIPart);
        if(CMDC_HEP_API_STATUS_OK != uiStatus)
        {
            CMDC_HEP_LOG_ERROR(("Device info not set"));
            break;
        }

        
        /*Append optional filter string*/
        CMDC_HEP_Urlg_AppendUrlString(&stURIPart, (stOptUrlCtrlr.url));

        /*Form Sort criteria string*/ 
        CMDC_HEP_Urlg_FormSortString(pReqDataInfo->sort_param_handle, &stURIPart);

        /*Free Param groups*/
        for(uiIndex = 0U; uiIndex < (uint32_t)CMDC_HEP_URLG_PARAM_GROUP_DEPENDENCY_END; uiIndex++)
        {
            if(NULL != paramGroupArr[uiIndex].pstParams)
            {
                CMDC_HEP_FREE(paramGroupArr[uiIndex].pstParams);
                paramGroupArr[uiIndex].pstParams = NULL;
            }
        }

        /*Allocate only required number of bytes*/
        jsonUrlStrSize = (stURIPart.totalSize - stURIPart.freeSize);
        *pReqUrl = (uint8_t *)CMDC_HEP_MALLOC(jsonUrlStrSize + 1U);
        if(NULL != *pReqUrl)
        {
            strncpy((char *)(*pReqUrl), (const char *)stURIPart.url, (size_t)jsonUrlStrSize);
            (*pReqUrl)[jsonUrlStrSize] = (uint8_t)'\0';
            CMDC_HEP_LOG_INFO(("requrl = %s", (char *)(*pReqUrl)));
            uiStatus = CMDC_HEP_API_STATUS_OK;
        }
        else
        {
            *pReqUrl = NULL;
            uiStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
        }
    }while(0);

    /*free url controllers*/
    if(NULL != stURIPart.url)
    {
        CMDC_HEP_FREE(stURIPart.url);
        stURIPart.url = NULL;
    }

    if(NULL != stOptUrlCtrlr.url)
    {
        CMDC_HEP_FREE(stOptUrlCtrlr.url);
        stOptUrlCtrlr.url = NULL;
    }

    CMDC_HEP_FN_EXIT(uiStatus);
    return uiStatus;
}



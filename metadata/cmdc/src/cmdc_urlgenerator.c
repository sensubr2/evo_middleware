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
#include <stdio.h>
#include <diag_log.h>
#include <http_api.h>
#include <http_api_async.h>
#include <string.h>

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_urlgeneratorconfig.h"
#include "cmdc_urlgenerator.h"
#include "cmdc_struct_pb_common_request.h"
#include "cmdc_stringtoval.h"

#define TAG_SMART_CARD_ID           "smartcardId~"
#define TAG_STB_ID                  "stbId~"
#define TAG_STB_VERSION             "stbVersion~"
#define TAG_STB_MODEL               "stbModel~"
#define TAG_INFO_VALUE_SEPARATOR    ","

extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

extern Cmdc_CatalogueIdApiUrlFormat g_CatalogueIdUrlFormat;
extern uint32_t                     g_DrmSchemeType;
extern uint32_t                     g_Cmdc_tag_property_mask;

typedef struct _URLG_Param_Group_t
{
    CMDC_API_Filter_Info_t  **pstParams;
    uint32_t                uiNumOfParams;
}URLG_Param_Group_t;

#define IS_TAG_PROPERTY_CONFIGURED(X) ((g_Cmdc_tag_property_mask & X) == X)

typedef uint32_t CMDC_URL_LOGICAL_SEPERATOR;


static SYSTEM_STATUS CMDC_Urlg_GroupParams(CMDC_API_Retrieval_Type_t eRequestType, CMDC_Urlg_Request_Config_t *pstRequestConfig,
                                  CMDC_PARAMBAG_PARAMETER_BAG filter_param_bag, URLG_Param_Group_t *paramGroupArr);

static void CMDC_Urlg_FormUri(const URLG_Param_Group_t    *paramGroupArr,
                              CMDC_Urlg_Request_Config_t  *pstRequestConfig,
                              URLG_Url_Controller_t       *urlCtrlr,
                              CMDC_API_Retrieval_Type_t    reqType);

static void CMDC_Urlg_FormOptParamStr(const URLG_Param_Group_t *paramGroupArr,
                                      CMDC_PARAMBAG_PARAMETER_BAG filter_param_bag,
                                      URLG_Url_Controller_t *optParamCtrlr);

static void CMDC_Urlg_FormSortString(CMDC_PARAMBAG_PARAMETER_BAG sort_param_bag,
                                     URLG_Url_Controller_t       *urlCtrlr);

static void CMDC_Urlg_SortArray(CMDC_Urlg_Request_Config_t *pstRequestConfig, CMDC_API_Filter_Info_t **pstParams, uint32_t uiNumOfParams);

static SYSTEM_STATUS CMDC_Urlg_AppendParamToUrl(URLG_Url_Controller_t *urlCtrlr, CMDC_API_Filter_Info_t **pstFilterInfoArr,
                                                CMDC_Request_Param_Config_t **paramConfigArr,
                                                CMDC_PARAMBAG_PARAMETER_BAG filter_param_bag,
                                                CMDC_URL_LOGICAL_SEPERATOR seperator,
                                                CMDC_API_Retrieval_Type_t    reqRetrivalType);

static void CMDC_Urlg_AppendFacetString(URLG_Url_Controller_t  *urlCtrlr, const CMDC_API_Filter_Info_t *pstFilterInfo,
                                        const CMDC_Request_Param_Config_t *paramConfig, CMDC_PARAMBAG_PARAMETER_BAG filter_param_bag);

static CMDC_API_Filter_Info_t* CMDC_Urlg_Search_Param(const URLG_Param_Group_t *depParamGroup, uint32_t paramId);

static void CMDC_Urlg_GetSearchFieldTypePreStr(CMDC_Request_Param_Config_t *paramConfigArr,
                                               const URLG_Param_Group_t    *paramGroup);

static void CMDC_Urlg_GetClassifSearchFieldTypePreStr(CMDC_Request_Param_Config_t *paramConfigArr,
                                               const URLG_Param_Group_t    *paramGroup);

SYSTEM_STATUS CMDC_URLG_GenerateRequestURL_test(CMDC_API_Request_Handle request_handle,
                                                uint8_t                 **pRequestURL);

SYSTEM_STATUS CMDC_URLG_FreeRequestURL_test(uint8_t *pRequestURL);

extern SYSTEM_STATUS Cmdc_FormClientId(SYSTEMSTRING_Handle profileId, uint8_t *clientId, uint32_t maxLength);

static SYSTEM_STATUS CMDC_Urlg_AppendAudioOrSubtitleLanguage_String(URLG_Url_Controller_t  *urlCtrlr, const CMDC_API_Filter_Info_t *pstFilterInfo,
                                        const CMDC_Request_Param_Config_t *paramConfig, CMDC_PARAMBAG_PARAMETER_BAG filter_param_bag);

static void CMDC_Urlg_AppendFacetText(const CMDC_API_Filter_Info_t  *pstFilterInfo,
                                      CMDC_PARAMBAG_PARAMETER_BAG   filter_param_bag, uint8_t *appendString,
                                      CMDC_API_Boolean_Type_t       *bCommaFlag,
                                      uint32_t                      *lMaxStringLen);

static void CMDC_Urlg_AppendFacetBroadcastDateTime(const CMDC_API_Filter_Info_t *pstFilterInfo,
                                                   CMDC_PARAMBAG_PARAMETER_BAG filter_param_bag, URLG_Url_Controller_t *urlCtrlr,
                                                   CMDC_API_Boolean_Type_t bCommaFlag);

static void CMDC_Urlg_FormCatalogueIdApiUriPart(const CMDC_Request_Data_Instance *cmdcReqDataInstance,
                                                const URLG_Param_Group_t *paramGroup,
                                                URLG_Url_Controller_t *stURIPart);

static void CMDC_Urlg_Recommendation_Check_for_Source_filter(CMDC_API_Retrieval_Type_t   eRequestType,
                                                             URLG_Param_Group_t          *paramGroupArr);

static void CMDC_Urlg_AppendDeviceInfo(URLG_Url_Controller_t  *urlCtrlr);




/*This function should be used to only by the test code to verify the URL
 */

SYSTEM_STATUS CMDC_URLG_GenerateRequestURL_test(CMDC_API_Request_Handle request_handle,
                                                uint8_t                 **pRequestURL)
{
    SYSTEM_STATUS              lStatus        = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance *cmdcReqDataInstance;

    CMDC_FN_ENTRY("CMDC_URLG_GenerateRequestURL_test");

    do
    {
        if(CMDC_RCM_GetRequestInfo(request_handle, &cmdcReqDataInstance) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_RCM_GetRequestInfo failed"));
            break;
        }

        if(CMDC_URLG_GenerateRequestURL(cmdcReqDataInstance, pRequestURL) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_URLG_GenerateRequestURL failed"));
            break;
        }

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

/*This function should be used to free the URL generated by the CMDC_URLG_GenerateRequestURL_test
 */
SYSTEM_STATUS CMDC_URLG_FreeRequestURL_test(uint8_t *pRequestURL)
{
    CMDC_FN_ENTRY("CMDC_URLG_FreeRequestURL_test");

    CMDC_FREE(pRequestURL);

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name : CMDC_URLG_GenerateRequestURL
 *
 ******************************************************************************/
 /*!
   *  \brief Generates the URL by using filter and sort parameters of the request
   *          It will allocate the memory required for URL string and the client of URLG
   *          should free the memory once they are done with the URL
   *  \param[in]  cmdcReqDataInstance pointer to request data strucuture
   *  \param[inout]  requestURL pointer to a charcater pointer, in which request URL will be stored
   *
   *  \return #CMDC_API_STATUS_OK on successful execution.
   *  \return Other #CMDC_API_STATUS_FAILED value if an error occured.
   *  \return #CMDC_API_STATUS_INVALID_PARAMETER, invalid parameters
   *
******************************************************************************/

SYSTEM_STATUS CMDC_URLG_GenerateRequestURL(const CMDC_Request_Data_Instance *cmdcReqDataInstance,
                                           uint8_t                          **pRequestURL)
{
    SYSTEM_STATUS               lStatus        = CMDC_API_STATUS_FAILED;
    URLG_Url_Controller_t       stURIPart      = {0U};
    URLG_Url_Controller_t       stOptUrlCtrlr  = {0U};
    CMDC_Urlg_Request_Config_t  *pstRequestConfig = NULL;
    URLG_Param_Group_t          paramGroupArr[4] = {{0U}, {0U}, {0U}, {0U}};
    uint32_t                    uiIndex = 0U;
    uint32_t                    uiNumberOfBytes = 0U;
    uint8_t                     *lUrlEncodedStr = NULL;
    int32_t                     checkPostPram = 0;
    uint8_t                     *lRegionId = NULL;
    uint8_t                     *lCatalogueId = NULL;
	uint8_t                     *lSecuritySchemeAuthServ = NULL;
	uint8_t						*lSubString = NULL;
    uint8_t                     *lServerLocation = NULL;
    uint8_t                     lCountryCode[CMDC_ISO3166_COUNTRY_CODE_LEN+1] = {0};
    uint8_t                     *lVersion = NULL;


    CMDC_FN_ENTRY("CMDC_URLG_GenerateRequestURL");

    do
    {
        pstRequestConfig = CMDC_Urlg_GetRequestConfig(cmdcReqDataInstance->req_config_params.reqId);
        if(pstRequestConfig == NULL)
        {
            CMDC_LOG_ERROR(("unable to find request configuaration"));
            break;
        }

        if(CMDC_Urlg_AllocMemory(&stURIPart) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_Urlg_AllocMemory failed"));
            break;
        }

        if(CMDC_Urlg_AllocMemory(&stOptUrlCtrlr) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_Urlg_AllocMemory failed"));
            break;
        }

         /*Append Server Location */

        if(CMDC_API_STATUS_OK == CMDC_getCmdcInternalServerLocation(&lServerLocation))
        {
            CMDC_Urlg_AppendUrlString(&stURIPart, lServerLocation);
            CMDC_FREE(lServerLocation);
        }
        else
        {
            CMDC_LOG_ERROR(("Server location is not set"));
            CMDC_FREE(stURIPart.url);
            stURIPart.url = NULL;
            CMDC_FREE(stOptUrlCtrlr.url);
            stOptUrlCtrlr.url = NULL;
            break;
        }

        lStatus = CMDC_Urlg_GroupParams(cmdcReqDataInstance->req_config_params.reqId, pstRequestConfig,
                              cmdcReqDataInstance->filter_param_handle, paramGroupArr);

        if(CMDC_API_STATUS_MEMORY_UNAVAILABLE == lStatus)
        {
            CMDC_LOG_INFO(("CMDC_Urlg_GroupParams failed as memory allocation is failed"));
            CMDC_FREE(stURIPart.url);
            stURIPart.url = NULL;
            CMDC_FREE(stOptUrlCtrlr.url);
            stOptUrlCtrlr.url = NULL;
            break;
        }

        /*In case of Context based recommendation, if source filter along with classification filter,
        make source filter as optional parameter, as ONLY classification id should be set as URI parameter*/
        CMDC_Urlg_Recommendation_Check_for_Source_filter(cmdcReqDataInstance->req_config_params.reqId, paramGroupArr);

        /*Append Pre Parameter str for the request */
        CMDC_Urlg_AppendUrlString(&stURIPart, pstRequestConfig->preParamString);

        /*Catalogue Id API has diffrent url formats for each project, so is handled in diffrent function*/
        CMDC_Urlg_FormCatalogueIdApiUriPart(cmdcReqDataInstance, &paramGroupArr[CMDC_URLG_PARAM_GROUP_URI],
                                            &stURIPart);

        /* For marketing id if the location id filter not set then we are setting the location which was set in device info */
        if(NULL == CMDC_Urlg_Search_Param(&paramGroupArr[CMDC_URLG_PARAM_GROUP_URI], (uint32_t)CMDC_API_FILTER_S_LOCATION_ID))
        {
            if(CMDC_API_GET_LOCATION_ID() != NULL)
            {
                if(CMDC_Urlg_isLocationIdRequired(cmdcReqDataInstance->req_config_params.reqId) == true)
                {
                    CMDC_Urlg_AppendUrlString(&stURIPart, (uint8_t *)"/");
                    if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)CMDC_API_GET_LOCATION_ID(),
                                                            (char **)&lUrlEncodedStr))
                    {
                        CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
                    }
                    else
                    {
                        CMDC_Urlg_AppendUrlString(&stURIPart, lUrlEncodedStr);
                        HTTP_API_Free((char *)lUrlEncodedStr);
                    }
                }
            }
        }

        /*Form URI Part */
        CMDC_Urlg_FormUri(&paramGroupArr[CMDC_URLG_PARAM_GROUP_URI],
                          pstRequestConfig,
                          &stURIPart,
                          cmdcReqDataInstance->req_config_params.reqId);

        /*Append remaining depedency filter params*/
        CMDC_Urlg_FormOptParamStr(paramGroupArr, cmdcReqDataInstance->filter_param_handle, &stOptUrlCtrlr);

        /*Just to check whether postParamString is not catalogueId, as per the hijack and to prevent MISRA*/
        checkPostPram = strcmp((const char *)pstRequestConfig->postParamString, (char*)"/catalogueId");

        /*********************************************************************************************
         *Here we are checking if its a SKIT Profile and ParamString is catalogueId then             *
         *it should not append the postParam String as per the new 18.3 spec as per the given hijack *
         *********************************************************************************************/
        if(!((CMDC_CATALOGUEID_API_URL_FORMAT_REGIONID_OLD == g_CatalogueIdUrlFormat) && (0 == checkPostPram)))
        {
            if(strcmp((const char *)pstRequestConfig->postParamString, ""))
            {
                /*Append Post Parameter str for the request */
                CMDC_Urlg_AppendUrlString(&stURIPart, pstRequestConfig->postParamString);
            }
            else
            {
                if(!(stOptUrlCtrlr.isMallocFailed))
                {
                    /*Append ? if optional params are there */
                    if(strlen((const char *)stOptUrlCtrlr.url) > 0U)
                    {
                        CMDC_Urlg_AppendUrlString(&stURIPart, (uint8_t *)"?");
                    }
                }
            }

        }

        /* For catalogue request API append ? if there is optional parameters set */
        if(cmdcReqDataInstance->req_config_params.reqId == CMDC_API_RETRIEVAL_TYPE_CATALOGUE)
        {
            if(!(stOptUrlCtrlr.isMallocFailed))
            {
                if(strlen((const char *)stOptUrlCtrlr.url) > 0U)
                {
                    CMDC_Urlg_AppendUrlString(&stURIPart, (uint8_t *)"?");
                }
                /* Append Version */
                /*Only vesrsion is the optional parameter*/
                else
                {
                    if(CMDC_API_STATUS_OK == CMDC_getVersion(&lVersion))
                    {
                        CMDC_Urlg_AppendUrlString(&stURIPart, (uint8_t *)"?version=");
                        CMDC_Urlg_AppendUrlString(&stURIPart, lVersion);
                        CMDC_FREE(lVersion);
                    }
                }
            }
        }

        /*Append optional filter string*/
        if(!(stOptUrlCtrlr.isMallocFailed))
        {
            CMDC_Urlg_AppendUrlString(&stURIPart, (stOptUrlCtrlr.url + 1));
        }

        /*Form Sort criteria string*/
        CMDC_Urlg_FormSortString(cmdcReqDataInstance->sort_param_handle, &stURIPart);

        /* Append Region Id */
        /* Check if region id is being passed as an optional filter param, append only if not */
        if(NULL == CMDC_Urlg_Search_Param(&paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY], (uint32_t)CMDC_API_FILTER_S_REGION_ID) )
        {
            if(CMDC_API_STATUS_OK == CMDC_getRegionId(&lRegionId))
            {
                if(strcmp((char *)lRegionId, "") != 0)
                {
                    if(CMDC_Urlg_isRegionIdRequired(cmdcReqDataInstance->req_config_params.reqId) == true)
                    {
                       CMDC_Urlg_AppendUrlString(&stURIPart, (uint8_t *)"&region=");
                       if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lRegionId,
                                                               (char **)&lUrlEncodedStr))
                       {
                           CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
                       }
                       else
                       {
                           CMDC_Urlg_AppendUrlString(&stURIPart, lUrlEncodedStr);
                           HTTP_API_Free((char *)lUrlEncodedStr);
                       }
                    }
                }
                CMDC_FREE(lRegionId);
            }
        }

        /* Append catalogueId */
        /* Check if catalogue id is being passed as an filter param, append only if not */
        if(NULL == CMDC_Urlg_Search_Param(&paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY], (uint32_t)CMDC_API_FILTER_S_CATALOGUE_ID) )
        {
            if(CMDC_API_STATUS_OK == CMDC_getCatalogueId(&lCatalogueId))
            {
                if(0 != strcmp((char *)lCatalogueId, ""))
                {
                    if(CMDC_Urlg_isCatalogueIdRequired(cmdcReqDataInstance->req_config_params.reqId))
                    {
                        CMDC_Urlg_AppendUrlString(&stURIPart, (uint8_t *)"&catalogueId=");
                        CMDC_Urlg_AppendUrlString(&stURIPart, lCatalogueId);
                    }
                }

                CMDC_FREE(lCatalogueId);
            }
        }

        /*Append DRM scheme and auth server  - applicable in BSKYB case - drive it via config file pending*/
        if(g_DrmSchemeType == CMDC_SECURITY_MODE_TYPE_URI_DRIVEN)
        {
            if(CMDC_API_STATUS_OK == CMDC_getSecuritySchemeAndAuthServer(&lSecuritySchemeAuthServ))
            {
                if(0 != strcmp((char *)lSecuritySchemeAuthServ, ""))
                {
                    if((lSubString =  (uint8_t *)strchr((char *)stURIPart.url,'?') ))
                    {
                        if(lSubString[1] != '\0')
                        {
                            CMDC_Urlg_AppendUrlString(&stURIPart, (uint8_t *)"&");
                        }
                    }
                    else
                    {
                        CMDC_Urlg_AppendUrlString(&stURIPart, (uint8_t *)"?");
                    }

                        CMDC_Urlg_AppendUrlString(&stURIPart, lSecuritySchemeAuthServ);
                    
                }

                CMDC_FREE(lSecuritySchemeAuthServ);
            }
        }
        
        /* Append locale */
        if(CMDC_API_STATUS_OK == CMDC_getCountryCode(lCountryCode))
        {
            if(CMDC_Urlg_isLocaleRequired(cmdcReqDataInstance->req_config_params.reqId))
            {
                CMDC_Urlg_AppendUrlString(&stURIPart, (uint8_t *)"&locale=");
                CMDC_Urlg_AppendUrlString(&stURIPart, lCountryCode);
            }
        }

        /*Append pset Id*/
        if(cmdcReqDataInstance->req_config_params.prop_set_id != NULL)
        {
            CMDC_Urlg_AppendUrlString(&stURIPart, (uint8_t *)"&pset=");
            CMDC_Urlg_AppendUrlString(&stURIPart, cmdcReqDataInstance->req_config_params.prop_set_id);
        }

        /*Free Param groups*/
        for(uiIndex = 0U; uiIndex < (uint32_t)CMDC_URLG_PARAM_GROUP_DEPENDENCY_END; uiIndex++)
        {
            if(NULL != paramGroupArr[uiIndex].pstParams)
            {
                CMDC_FREE(paramGroupArr[uiIndex].pstParams);
                paramGroupArr[uiIndex].pstParams = NULL;
            }
        }

        /*Append cmdc tag Info*/
        CMDC_Urlg_AppendDeviceInfo(&stURIPart);

        /*Allocate only required number of bytes*/
        if(!(stURIPart.isMallocFailed) && !(stOptUrlCtrlr.isMallocFailed))
        {
            uiNumberOfBytes = (stURIPart.totalSize - stURIPart.freeSize);
            *pRequestURL = (uint8_t *)CMDC_MALLOC(uiNumberOfBytes + 1U);
            if(NULL != *pRequestURL)
            {
                strncpy((char *)(*pRequestURL), (const char *)stURIPart.url, (size_t)uiNumberOfBytes);
                (*pRequestURL)[uiNumberOfBytes] = (uint8_t)'\0';
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                *pRequestURL = NULL;
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            }
        }
    }while(0);

    /*free url controllers*/

    if(NULL != stURIPart.url)
    {
        CMDC_FREE(stURIPart.url);
        stURIPart.url = NULL;
    }

    if(NULL != stOptUrlCtrlr.url)
    {
        CMDC_FREE(stOptUrlCtrlr.url);
        stOptUrlCtrlr.url = NULL;
    }

    if((stURIPart.isMallocFailed) || (stOptUrlCtrlr.isMallocFailed))
    {
        lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static void CMDC_Urlg_Recommendation_Check_for_Source_filter(CMDC_API_Retrieval_Type_t   eRequestType,
                                                             URLG_Param_Group_t          *paramGroupArr)
{
    uint32_t uiIndex;
    bool isSrcFilterPresent = false;

    CMDC_FN_ENTRY("CMDC_Urlg_Recommendation_Check_for_Source_filter");

    /*Check if request type is Context based recommendation*/
    if(eRequestType == CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT)
    {
        /*Check if Classification filter is present in URI group*/
        if(NULL != CMDC_Urlg_Search_Param(&paramGroupArr[CMDC_URLG_PARAM_GROUP_URI], CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID))
        {
            /*Find the index of source filter in URI group*/
            for(uiIndex = 0U; uiIndex < paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].uiNumOfParams; uiIndex++)
            {
                if(paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams[uiIndex]->filter_param_id == CMDC_API_FILTER_I_SOURCE)
                {
                    CMDC_LOG_INFO(("Found source filter at index %d", uiIndex));
                    isSrcFilterPresent = true;
                    break;
                }
            }
            /*Check if Source filter is also present in URI group*/
            if(true == isSrcFilterPresent)
            {
                /*set the Source filter infromation into end of No depedency group*/
                paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams[paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].uiNumOfParams] = paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams[uiIndex];
                paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].uiNumOfParams++;

                /*if source filter itself is last the no need of overide, just decerement the no of params*/
                if(uiIndex < (paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].uiNumOfParams - 1))
                {
                    paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams[uiIndex] = paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams[(paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].uiNumOfParams -1)];
                }
                paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].uiNumOfParams--;
            }
        }
    }

     CMDC_FN_EXIT(0);
}


static SYSTEM_STATUS CMDC_Urlg_GroupParams(CMDC_API_Retrieval_Type_t   eRequestType,
                                  CMDC_Urlg_Request_Config_t  *pstRequestConfig,
                                  CMDC_PARAMBAG_PARAMETER_BAG filter_param_bag,
                                  URLG_Param_Group_t          *paramGroupArr)
{
    SYSTEM_STATUS               lStatus        = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t      *pstFilterInfo = NULL;
    CMDC_ParamBag_Parameter_t   *pParam;
    uint32_t                    uiNumOfParams = 0U, uiNumOfFilters = 0U;
    CMDC_Urlg_Param_Dependency_Type_t eDependencyType;

    CMDC_FN_ENTRY("CMDC_Urlg_GroupParams");

    if(CMDC_ParamBag_GetParameterCount(filter_param_bag, &uiNumOfFilters) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_INFO(("there are no filter parameters set"));
    }

    if(uiNumOfFilters > 0U)
    {
        paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].uiNumOfParams = 0U;
        uiNumOfParams = CMDC_Urlg_GetNumberUriParams(eRequestType);
        if(uiNumOfParams > 0U)
        {
            paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams = CMDC_MALLOC(uiNumOfParams * sizeof(CMDC_API_Filter_Info_t *));
        }

        if((uiNumOfParams > 0) && (NULL == paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams))
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else if(NULL == (paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams = CMDC_MALLOC(uiNumOfFilters * sizeof(CMDC_API_Filter_Info_t *))))
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            CMDC_FREE(paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams);
            paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams = NULL;
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else if(NULL == (paramGroupArr[CMDC_URLG_PARAM_GROUP_PRE_DEPENDENCY].pstParams = CMDC_MALLOC(uiNumOfFilters * sizeof(CMDC_API_Filter_Info_t *))))
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            CMDC_FREE(paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams);
            paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams = NULL;
            CMDC_FREE(paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams);
            paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams = NULL;
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else if(NULL == (paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY].pstParams = CMDC_MALLOC(uiNumOfFilters * sizeof(CMDC_API_Filter_Info_t *))))
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            CMDC_FREE(paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams);
            paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams = NULL;
            CMDC_FREE(paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams);
            paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams = NULL;
            CMDC_FREE(paramGroupArr[CMDC_URLG_PARAM_GROUP_PRE_DEPENDENCY].pstParams);
            paramGroupArr[CMDC_URLG_PARAM_GROUP_PRE_DEPENDENCY].pstParams = NULL;
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
           paramGroupArr[CMDC_URLG_PARAM_GROUP_PRE_DEPENDENCY].uiNumOfParams = 0U;
           paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].uiNumOfParams = 0U;
           paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY].uiNumOfParams = 0U;
           lStatus = CMDC_API_STATUS_OK;
        }


        if(lStatus == CMDC_API_STATUS_OK)
        {
            lStatus = CMDC_ParamBag_GetFirstParameter(filter_param_bag, &pParam);

            if(CMDC_API_STATUS_OK != lStatus)
            {
                CMDC_FREE(paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams);
                paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams = NULL;
                CMDC_FREE(paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams);
                paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams = NULL;
                CMDC_FREE(paramGroupArr[CMDC_URLG_PARAM_GROUP_PRE_DEPENDENCY].pstParams);
                paramGroupArr[CMDC_URLG_PARAM_GROUP_PRE_DEPENDENCY].pstParams = NULL;
                CMDC_FREE(paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY].pstParams);
                paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY].pstParams = NULL;
            }

        }

        while(lStatus == CMDC_API_STATUS_OK)
        {
            pstFilterInfo = pParam->data.filterInfo;

            /*check if the param is part of URI */
            if(CMDC_Urlg_IsUriParameter(pstRequestConfig, (uint32_t)pstFilterInfo->filter_param_id) == true)
            {
                paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].pstParams[paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].uiNumOfParams] = pstFilterInfo;
                paramGroupArr[CMDC_URLG_PARAM_GROUP_URI].uiNumOfParams++;
            }
            else
            {
                eDependencyType = CMDC_Urlg_GetDependencyType((uint32_t)pstFilterInfo->filter_param_id);
                switch(eDependencyType)
                {
                     case CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE:
                        paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams[paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].uiNumOfParams] = pstFilterInfo;
                        paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].uiNumOfParams++;
                        break;

                    case CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE:
                        paramGroupArr[CMDC_URLG_PARAM_GROUP_PRE_DEPENDENCY].pstParams[paramGroupArr[CMDC_URLG_PARAM_GROUP_PRE_DEPENDENCY].uiNumOfParams] = pstFilterInfo;
                        paramGroupArr[CMDC_URLG_PARAM_GROUP_PRE_DEPENDENCY].uiNumOfParams++;
                        break;

                    case CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST:
                        paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY].pstParams[paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY].uiNumOfParams] = pstFilterInfo;
                        paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY].uiNumOfParams++;
                        break;

                    default:
                        CMDC_LOG_WARN(("Invalid depedency type"));
                        break;
                }
            }
            lStatus = CMDC_ParamBag_GetNextParameter(filter_param_bag, &pParam);
        }
    }
    CMDC_FN_EXIT(0);

    return lStatus;
}

static void CMDC_Urlg_FormUri(const URLG_Param_Group_t    *paramGroup,
                              CMDC_Urlg_Request_Config_t  *pstRequestConfig,
                              URLG_Url_Controller_t       *urlCtrlr,
                              CMDC_API_Retrieval_Type_t    reqType)
{
    CMDC_API_Filter_Info_t      *pstFilterInfo[2] = {NULL, NULL};
    CMDC_Request_Param_Config_t *paramConfigArr[2] = {NULL, NULL};
    uint32_t                    uiIndex;

    CMDC_FN_ENTRY("CMDC_Urlg_FormUri");

    /*sortArray based on the param order */
    if(paramGroup->uiNumOfParams > 1U)
    {
        CMDC_Urlg_SortArray(pstRequestConfig, paramGroup->pstParams, paramGroup->uiNumOfParams);
    }

    for(uiIndex = 0U; uiIndex < paramGroup->uiNumOfParams; uiIndex++)
    {
        memset(pstFilterInfo, 0, (size_t)(2U * sizeof(CMDC_API_Filter_Info_t *)));
        memset(paramConfigArr, 0, (size_t)(2U * sizeof(CMDC_Request_Param_Config_t *)));

        paramConfigArr[0] = CMDC_Urlg_GetUriParameterConfig(pstRequestConfig, (uint32_t)paramGroup->pstParams[uiIndex]->filter_param_id);

        if(paramConfigArr[0]->eDependencyType == CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST)
        {
            pstFilterInfo[0] = paramGroup->pstParams[uiIndex];
            if(((uiIndex + 1U) < paramGroup->uiNumOfParams) && (paramGroup->pstParams[uiIndex + 1U] != NULL) )
            {
                paramConfigArr[1] = CMDC_Urlg_GetUriParameterConfig(pstRequestConfig, (uint32_t)paramGroup->pstParams[uiIndex + 1U]->filter_param_id);
                pstFilterInfo[1]  = paramGroup->pstParams[uiIndex + 1U];
                uiIndex++;
            }
        }
        else if(paramConfigArr[0]->eDependencyType == CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE)
        {
            if(((uiIndex + 1U) < paramGroup->uiNumOfParams) && (paramGroup->pstParams[uiIndex + 1U] != NULL) )
            {
                paramConfigArr[0] = CMDC_Urlg_GetUriParameterConfig(pstRequestConfig, (uint32_t)paramGroup->pstParams[uiIndex + 1U]->filter_param_id);
                pstFilterInfo[0] = paramGroup->pstParams[uiIndex + 1U];
                paramConfigArr[1] = CMDC_Urlg_GetUriParameterConfig(pstRequestConfig, (uint32_t)paramGroup->pstParams[uiIndex]->filter_param_id);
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

        if(CMDC_Urlg_AppendParamToUrl(urlCtrlr,
                                      pstFilterInfo,
                                      paramConfigArr,
                                      0U, CMDC_URL_LOGICAL_SEPERATOR_COMMA,
                                      reqType) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_Urlg_AppendParamToUrl failed"));
        }
    }

    CMDC_FN_EXIT(0);
}

static void CMDC_Urlg_GetSearchFieldTypePreStr(CMDC_Request_Param_Config_t *paramConfigArr,
                                               const URLG_Param_Group_t    *paramGroup)
{
    CMDC_API_Filter_Info_t      *pstFilterInfo = NULL;
    uint8_t                     *preStr        = NULL;

    CMDC_FN_ENTRY("CMDC_Urlg_GetSearchFieldTypePreStr");

    do
    {
        pstFilterInfo = CMDC_Urlg_Search_Param(paramGroup, (uint32_t)CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE);
        if(pstFilterInfo == NULL)
        {
            CMDC_LOG_WARN(("CMDC_Urlg_Search_Param failed for %d", (uint32_t)CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE));
            break;
        }

        preStr = CMDC_EnumValMappingStr((uint32_t)CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE, *(pstFilterInfo->value.int_value));
        if(preStr == NULL)
        {
            CMDC_LOG_WARN(("CMDC_EnumValMappingStr failed for value %d", pstFilterInfo->value.int_value));
            break;
        }

        paramConfigArr->pStr = preStr;

    }while(0);

    CMDC_FN_EXIT(0);
}

static void CMDC_Urlg_GetClassifSearchFieldTypePreStr(CMDC_Request_Param_Config_t *paramConfigArr,
                                               const URLG_Param_Group_t    *paramGroup)
{
    CMDC_API_Filter_Info_t      *pstFilterInfo = NULL;
    uint32_t                     bitfield_value= 0;
    CMDC_Param_BitMap_Value_Mapping_t   *pstbitMapValMapping = NULL;

    CMDC_FN_ENTRY("CMDC_Urlg_GetClassifSearchFieldTypePreStr");

    do
    {
        pstFilterInfo = CMDC_Urlg_Search_Param(paramGroup, (uint32_t)CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_PREFIX_MATCH_TYPE);
        if(pstFilterInfo == NULL)
        {
            CMDC_LOG_WARN(("CMDC_Urlg_Search_Param failed for %d", (uint32_t)CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_PREFIX_MATCH_TYPE));
            break;
        }
        bitfield_value = *(pstFilterInfo->value.int_value) - 1;

        pstbitMapValMapping = cmdc_Urlg_GetBitMapValueMapping((uint32_t)CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_PREFIX_MATCH_TYPE);
        if(pstbitMapValMapping == NULL)
        {
            CMDC_LOG_WARN(("cmdc_Urlg_GetBitMapValueMapping failed for %d", (uint32_t)CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_PREFIX_MATCH_TYPE));
            break;
        }

        paramConfigArr->pStr = cmdc_Urlg_GetBitMapValMappingStr(pstbitMapValMapping,bitfield_value);

        if( paramConfigArr->pStr == NULL)
        {
            CMDC_LOG_WARN(("cmdc_Urlg_GetBitMapValMappingStr failed for string %s", paramConfigArr->pStr));
            break;
        }

    }while(0);

    CMDC_FN_EXIT(0);
}

static void CMDC_Urlg_FormOptParamStr(const URLG_Param_Group_t    *paramGroupArr,
                                      CMDC_PARAMBAG_PARAMETER_BAG filter_param_bag,
                                      URLG_Url_Controller_t       *optParamCtrlr)
{
    uint32_t                    uiIndex;
    CMDC_Request_Param_Config_t *paramConfigArr[2] = {0};
    CMDC_API_Filter_Info_t      *pstFilterInfo[2] = {0};

    CMDC_FN_ENTRY("CMDC_Urlg_FormOptParamStr");

    /*Forming the URL from the No dependency group */
    for(uiIndex = 0U; uiIndex < paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].uiNumOfParams; uiIndex++)
    {
        pstFilterInfo[0] = paramGroupArr[CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY].pstParams[uiIndex];
        paramConfigArr[0] = CMDC_Urlg_GetOptParameterConfig((uint32_t)pstFilterInfo[0]->filter_param_id);
        if(paramConfigArr[0] != NULL)
        {
            if(CMDC_Urlg_AppendParamToUrl(optParamCtrlr,
                                          pstFilterInfo,
                                          paramConfigArr,
                                          filter_param_bag, paramConfigArr[0]->separator,
                                          CMDC_API_RETRIEVAL_TYPE_UNDEF) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_Urlg_AppendParamToUrl failed"));
            }
        }
        else
        {
            CMDC_LOG_WARN(("CMDC_Urlg_GetOptParameterConfig for paramid = %d failed, so skipping it", pstFilterInfo[0]->filter_param_id));
        }
    }

    /*Forming the URL from the Pre and Post dependency group */
    for(uiIndex = 0U; uiIndex < paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY].uiNumOfParams; uiIndex++)
    {
        paramConfigArr[0] = CMDC_Urlg_GetOptParameterConfig((uint32_t)paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY].pstParams[uiIndex]->filter_param_id);

        if(paramConfigArr[0] != NULL)
        {
            paramConfigArr[1] = CMDC_Urlg_GetOptParameterConfig((uint32_t)paramConfigArr[0]->uiDependentParamId);
            pstFilterInfo[0] = paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY].pstParams[uiIndex];
            pstFilterInfo[1] = CMDC_Urlg_Search_Param(&paramGroupArr[CMDC_URLG_PARAM_GROUP_PRE_DEPENDENCY], paramConfigArr[0]->uiDependentParamId);

            if(pstFilterInfo[0]->filter_param_id == CMDC_API_FILTER_I_SEARCH_FIELD_TYPE)
            {
                CMDC_Urlg_GetSearchFieldTypePreStr(paramConfigArr[0],
                                                   &paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY]);
            }
            if(pstFilterInfo[0]->filter_param_id == CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_FIELD_TYPE)
            {

                CMDC_Urlg_GetClassifSearchFieldTypePreStr(paramConfigArr[0],
                                                   &paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY]);
            }
            if(CMDC_Urlg_AppendParamToUrl(optParamCtrlr,
                                          pstFilterInfo,
                                          paramConfigArr,
                                          0U, CMDC_URL_LOGICAL_SEPERATOR_AND,
                                          CMDC_API_RETRIEVAL_TYPE_UNDEF) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_Urlg_AppendParamToUrl failed"));
            }
        }
        else
        {
            CMDC_LOG_WARN(("CMDC_Urlg_GetOptParameterConfig for paramid = %d failed, so skipping it", paramGroupArr[CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY].pstParams[uiIndex]->filter_param_id));
        }
    }

    CMDC_FN_EXIT(0);
}

static void CMDC_Urlg_FormSortString(CMDC_PARAMBAG_PARAMETER_BAG sort_param_bag,
                                     URLG_Url_Controller_t       *urlCtrlr)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_OK;
    CMDC_ParamBag_Parameter_t   *pParam = NULL;
    uint8_t                     *pStr = NULL;
    CMDC_API_Sort_Info_t        *pstSortInfo = NULL;
    URLG_Url_Controller_t       lAppendString      = {0U};

    CMDC_FN_ENTRY("CMDC_Urlg_FormSortString");

    if(CMDC_Urlg_AllocMemory(&lAppendString) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_Urlg_AllocMemory failed"));
        return;
    }

    lStatus = CMDC_ParamBag_GetFirstParameter(sort_param_bag, &pParam);

    while(lStatus == CMDC_API_STATUS_OK)
    {
        pstSortInfo = pParam->data.sortInfo;

        pStr = cmdc_Urlg_GetSortParamPreStr((uint32_t)pstSortInfo->sort_criteria);

        if(pStr != NULL)
        {
            CMDC_Urlg_AppendUrlString(&lAppendString, (uint8_t *)"&sort=");

            if(pstSortInfo->sort_direction == CMDC_API_PB_DIRECTION_FORWARD)
            {
               CMDC_Urlg_AppendUrlString(&lAppendString, (uint8_t *)"%2b");
            }
            else if(pstSortInfo->sort_direction == CMDC_API_PB_DIRECTION_BACKWARD)
            {
                CMDC_Urlg_AppendUrlString(&lAppendString, (uint8_t *)"-");
            }
            else
            {
                /* MISRA */
            }
            CMDC_Urlg_AppendUrlString(&lAppendString, (uint8_t *)(pStr));


            /* Need to check the num_of_values as it is a must for sorting by "relevancy" */
            if((pstSortInfo->sort_criteria == CMDC_API_PB_SORT_TYPE_RELEVANCY) && (pstSortInfo->num_of_values > 0U))
            {
                (void)Cmdc_Urlg_Append_BasicDataType(&lAppendString,
                                                     (uint8_t *)"~",
                                                     CMDC_FILTER_PARAM_TYPE_SYSSTR,
                                                     &(pstSortInfo->value),
                                                     (uint32_t)pstSortInfo->sort_criteria,
                                                     0U);
            }
        }

        lStatus = CMDC_ParamBag_GetNextParameter(sort_param_bag, &pParam);
    }

    if(NULL != lAppendString.url)
    {
        CMDC_Urlg_AppendUrlString(urlCtrlr, lAppendString.url);
        CMDC_FREE(lAppendString.url);
        lAppendString.url = NULL;
    }

    CMDC_FN_EXIT(0);
}

static void CMDC_Urlg_AppendFacetString(URLG_Url_Controller_t             *urlCtrlr,
                                 const CMDC_API_Filter_Info_t      *pstFilterInfo,
                                 const CMDC_Request_Param_Config_t *paramConfig,
                                 CMDC_PARAMBAG_PARAMETER_BAG       filter_param_bag)
{
    CMDC_Param_BitMap_Value_Mapping_t   *pstbitMapValMapping = NULL;
    uint8_t                             *lAppendString = NULL;
    CMDC_API_Boolean_Type_t             bCommaFlag = CMDC_API_BOOLEAN_FALSE;
    uint32_t                            uiIndex = 0U;
    uint32_t                            lFacet = 0U;
    uint32_t                            lMaxStringLen = 0U;

    CMDC_FN_ENTRY("CMDC_Urlg_AppendFacetString");

    lAppendString = CMDC_MALLOC(CMDC_CONST_512_BYTES);
    if(NULL == lAppendString)
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC Failed for lAppendString"));
        urlCtrlr->isMallocFailed = 1U;
        return;
    }
    memset(lAppendString, 0, (size_t)CMDC_CONST_512_BYTES);

    pstbitMapValMapping = cmdc_Urlg_GetBitMapValueMapping((uint32_t)CMDC_API_FILTER_I_FACET_TYPE);

    lMaxStringLen = CMDC_CONST_512_BYTES - 1U; /*1 byte for '\0'*/

    strncat((char *)lAppendString, "&facet=", (size_t)lMaxStringLen);
                lMaxStringLen = CMDC_CONST_512_BYTES - 1U - strlen((char *)lAppendString);
    bCommaFlag = CMDC_API_BOOLEAN_FALSE;
    uiIndex = 0U;

    for(lFacet = 1U; lFacet < CMDC_API_PB_CONTENT_FACET_ALL; lFacet <<= 1)
    {
        if((lFacet != CMDC_API_PB_CONTENT_FACET_BROADCAST_DATETIME) && (lFacet != CMDC_API_PB_CONTENT_FACET_TEXT))
        {
            if(*(pstFilterInfo->value.int_value) & lFacet)
            {
                if(bCommaFlag == CMDC_API_BOOLEAN_TRUE)
                {
                    strncat((char *)lAppendString, ",", (size_t)lMaxStringLen);
                    lMaxStringLen = CMDC_CONST_512_BYTES - 1U - strlen((char *)lAppendString);
                }
                else
                {
                    bCommaFlag = CMDC_API_BOOLEAN_TRUE;
                }
                strncat((char *)lAppendString, (const char *)cmdc_Urlg_GetBitMapValMappingStr(pstbitMapValMapping, uiIndex), lMaxStringLen);
                lMaxStringLen = CMDC_CONST_512_BYTES - 1U - strlen((char *)lAppendString);
            }
        }
        uiIndex++;
    }

    if(*(pstFilterInfo->value.int_value) & CMDC_API_PB_CONTENT_FACET_TEXT)
    {
        CMDC_Urlg_AppendFacetText(pstFilterInfo, filter_param_bag, lAppendString, &bCommaFlag, &lMaxStringLen);
    }

    CMDC_Urlg_AppendUrlString(urlCtrlr, lAppendString);

    if(NULL != lAppendString)
    {
        CMDC_FREE(lAppendString);
        lAppendString = NULL;
    }

    if(*(pstFilterInfo->value.int_value) & CMDC_API_PB_CONTENT_FACET_BROADCAST_DATETIME)
    {
        CMDC_Urlg_AppendFacetBroadcastDateTime(pstFilterInfo, filter_param_bag, urlCtrlr, bCommaFlag);
    }

    CMDC_FN_EXIT(0);
}

static SYSTEM_STATUS CMDC_Urlg_AppendParamToUrl(URLG_Url_Controller_t  *urlCtrlr,
                                                CMDC_API_Filter_Info_t      **pstFilterInfo,
                                                CMDC_Request_Param_Config_t **paramConfigArr,
                                                CMDC_PARAMBAG_PARAMETER_BAG filter_param_bag,
                                                CMDC_URL_LOGICAL_SEPERATOR seperator,
                                                CMDC_API_Retrieval_Type_t    reqRetrivalType)
{
    SYSTEM_STATUS   lStatus          = CMDC_API_STATUS_OK;
    uint32_t        uiIndex          = 0U;
    uint8_t         *preStr          = NULL;
    uint8_t         *lUrlEncodedStr  = NULL;
    URLG_Url_Controller_t           lUrlCntrlStruct    = {0U};
    uint8_t                         *clientId        = NULL;
    uint8_t                         *lRegionId = NULL;

    CMDC_FN_ENTRY("CMDC_Urlg_AppendParamToUrl");

    do
    {
        if(CMDC_Urlg_AllocMemory(&lUrlCntrlStruct) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_Urlg_AllocMemory failed"));
            lStatus = CMDC_API_STATUS_FAILED;
            break;
        }

        paramConfigArr = paramConfigArr; /* MISRA */
        pstFilterInfo = pstFilterInfo; /* MISRA */

        switch(pstFilterInfo[0]->filter_param_id)
        {
            case CMDC_API_FILTER_S_PROFILE_ID:
                {
                    clientId = CMDC_MALLOC(CMDC_CONST_512_BYTES);
                    if(NULL == clientId)
                    {
                        CMDC_LOG_ERROR(("CMDC_MALLOC Failed for clientId"));
                        urlCtrlr->isMallocFailed = 1U;
                        lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                        break;
                    }
                    memset(clientId, 0, (size_t)CMDC_CONST_512_BYTES);

                    preStr = paramConfigArr[0]->pStr;
                    CMDC_Urlg_AppendUrlString(urlCtrlr, preStr);
                    if(Cmdc_FormClientId(pstFilterInfo[0]->value.str_handle[0], clientId, CMDC_CONST_512_BYTES) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                        break;
                    }
                    CMDC_Urlg_AppendUrlString(urlCtrlr, clientId);
                }
                break;

            case CMDC_API_FILTER_I_FACET_TYPE:
                CMDC_Urlg_AppendFacetString(urlCtrlr, pstFilterInfo[0],
                                            paramConfigArr[0], filter_param_bag);
                break;

            case CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME:
            case CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_END_DATE_TIME:
            case CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE:
            case CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_PREFIX_MATCH_TYPE:
            case CMDC_API_FILTER_I_FACET_TEXT:
                break;

            case CMDC_API_FILTER_SYSLNG_AUDIO_OR_SUBTITLE_LANGUAGE:
                lStatus = CMDC_Urlg_AppendAudioOrSubtitleLanguage_String(urlCtrlr, pstFilterInfo[0],
                                                                         paramConfigArr[0], filter_param_bag);
                break;

            case CMDC_API_FILTER_S_REGION_ID:
                /* If below condition fails it is deliberately fall through to default */
                if((CMDC_CATALOGUEID_API_URL_FORMAT_REGIONID_OLD ==  g_CatalogueIdUrlFormat)  && (CMDC_API_RETRIEVAL_TYPE_CATALOGUE == reqRetrivalType))
                {
                    CMDC_Urlg_AppendUrlString(urlCtrlr, (uint8_t *)"utility/catalogueId/");

                    lStatus = CMDC_getRegionId(&lRegionId);

                    if(CMDC_API_STATUS_OK != lStatus)
                    {
                        break;
                    }

                    if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lRegionId,
                                                            (char **)&lUrlEncodedStr))
                    {
                        CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
                    }
                    else
                    {
                        CMDC_Urlg_AppendUrlString(urlCtrlr, lUrlEncodedStr);
                        HTTP_API_Free((char *)lUrlEncodedStr);
                    }

                    CMDC_FREE(lRegionId);

                    break;
                }

            /*lint -fallthrough */
            default:
                if((paramConfigArr[0]->eDependencyLevel == CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD) &&
                   (pstFilterInfo[1] == NULL))
                {
                    break;
                }
                preStr = paramConfigArr[0]->pStr;

                for(uiIndex = 0U; uiIndex < pstFilterInfo[0]->num_of_values; uiIndex++)
                {
                    if(uiIndex > 0U)
                    {
                        if(seperator == CMDC_URL_LOGICAL_SEPERATOR_COMMA)
                        {
                            CMDC_Urlg_AppendUrlString(&lUrlCntrlStruct, (uint8_t *)",");
                        preStr = (uint8_t *)"";
                        }
                    }
                    (void)Cmdc_Urlg_Append_BasicDataType(&lUrlCntrlStruct, preStr, paramConfigArr[0]->eType, &pstFilterInfo[0]->value, (uint32_t)pstFilterInfo[0]->filter_param_id, uiIndex);
                    if((paramConfigArr[1] != NULL) && (pstFilterInfo[1] != NULL))
                    {
                        (void)Cmdc_Urlg_Append_BasicDataType(&lUrlCntrlStruct, paramConfigArr[1]->pStr, paramConfigArr[1]->eType, &pstFilterInfo[1]->value, (uint32_t)pstFilterInfo[1]->filter_param_id, uiIndex);
                    }
                }
                if(!(lUrlCntrlStruct.isMallocFailed))
                {
                    CMDC_Urlg_AppendUrlString(urlCtrlr, lUrlCntrlStruct.url);
                }
                break;
        }

    }while(0);

    if(NULL != lUrlCntrlStruct.url)
    {
        CMDC_FREE(lUrlCntrlStruct.url);
        lUrlCntrlStruct.url = NULL;
    }

    if(NULL != clientId)
    {
        CMDC_FREE(clientId);
        clientId = NULL;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static void CMDC_Urlg_SortArray(CMDC_Urlg_Request_Config_t *pstRequestConfig, CMDC_API_Filter_Info_t **pstParams, uint32_t uiNumOfParams)
{
    int32_t i,j;
    CMDC_API_Filter_Info_t  *pstTemp;

    CMDC_FN_ENTRY("CMDC_Urlg_SortArray");

    /*Simple Bubble sort */
    for(i = ((int32_t)uiNumOfParams - 2); i >= 0; i--)
    {
        for(j = 0; j <= i; j++)
        {
            if(CMDC_Urlg_CompareOrder(pstRequestConfig,
                                      (uint32_t)pstParams[j]->filter_param_id,
                                      (uint32_t)pstParams[j + 1]->filter_param_id) == 1)
            {
                pstTemp = pstParams[j];
                pstParams[j] = pstParams[j + 1];
                pstParams[j + 1] = pstTemp;
            }
        }
    }
    CMDC_FN_EXIT(0);
}

static CMDC_API_Filter_Info_t* CMDC_Urlg_Search_Param(const URLG_Param_Group_t *depParamGroup, uint32_t paramId)
{
    uint32_t uiIndex;
    CMDC_API_Filter_Info_t *pstFilterInfo = NULL;

    CMDC_FN_ENTRY("CMDC_Urlg_Search_Param");

    for(uiIndex = 0U; uiIndex < depParamGroup->uiNumOfParams; uiIndex++)
    {
        if((uint32_t)depParamGroup->pstParams[uiIndex]->filter_param_id == paramId)
        {
            pstFilterInfo = depParamGroup->pstParams[uiIndex];
            break;
        }
    }

    CMDC_FN_EXIT(0);
    return pstFilterInfo;
}


static SYSTEM_STATUS CMDC_Urlg_AppendAudioOrSubtitleLanguage_String(URLG_Url_Controller_t  *urlCtrlr, const CMDC_API_Filter_Info_t *pstFilterInfo,
                                        const CMDC_Request_Param_Config_t *paramConfig, CMDC_PARAMBAG_PARAMETER_BAG filter_param_bag)
{
    uint8_t         *lSubLangString = (uint8_t *)",subtitleLanguage~";
    uint32_t        uiIndex = 0U;
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    URLG_Url_Controller_t       lAppendString      = {0U};

    CMDC_FN_ENTRY("CMDC_Urlg_AppendAudioOrSubtitleLanguage_String");

    do
    {
        if(CMDC_Urlg_AllocMemory(&lAppendString) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_Urlg_AllocMemory failed"));
            break;
        }

        for(uiIndex = 0U; uiIndex < pstFilterInfo->num_of_values; uiIndex++)
        {
            (void)Cmdc_Urlg_Append_BasicDataType(&lAppendString, paramConfig->pStr,
                                                 paramConfig->eType,
                                                 ((CMDC_API_Filter_Sort_Value_t *)&(pstFilterInfo->value)),
                                                 (uint32_t)pstFilterInfo->filter_param_id, uiIndex);

            (void)Cmdc_Urlg_Append_BasicDataType(&lAppendString, lSubLangString,
                                                 paramConfig->eType,
                                                 ((CMDC_API_Filter_Sort_Value_t *)&(pstFilterInfo->value)),
                                                 (uint32_t)pstFilterInfo->filter_param_id, uiIndex);
        }
        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    if(NULL != lAppendString.url)
    {
        CMDC_Urlg_AppendUrlString(urlCtrlr, lAppendString.url);
        CMDC_FREE(lAppendString.url);
        lAppendString.url = NULL;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;

}

static void CMDC_Urlg_AppendFacetText(const CMDC_API_Filter_Info_t  *pstFilterInfo,
                                      CMDC_PARAMBAG_PARAMETER_BAG   filter_param_bag, uint8_t *appendString,
                                      CMDC_API_Boolean_Type_t       *bCommaFlag,
                                      uint32_t                      *lMaxStringLen)
{

    CMDC_ParamBag_Parameter_t           *pParam = NULL;
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_OK;
    uint32_t                            uiIndex = 0U, intVal = 0U, uiCount = 0U, strSize = 0U;
    CMDC_Param_BitMap_Value_Mapping_t   *pstbitMapValMapping = NULL;
    uint8_t                             lStr1[2] = "|";
    uint8_t                             *lStr2 = NULL;
    uint32_t                            lTempMaxStringLen = *lMaxStringLen;
    uint8_t                             lTextStringComma[7] = ",text~";
    uint8_t                             lTextString[6] = "text~";

    CMDC_FN_ENTRY("CMDC_Urlg_AppendFacetText");

    do
    {

        /* Retrieve values of the required parameters in a Parameter Bag for facet text filter */

        if(CMDC_ParamBag_GetParameter(filter_param_bag, (uint32_t)CMDC_API_FILTER_I_FACET_TEXT, &pParam) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_WARN(("CMDC_API_FILTER_I_FACET_TEXT filter not found"));
            break;
        }

        intVal = pParam->data.filterInfo->value.int_value[0];

        if(pParam->data.filterInfo->num_of_values > 0U)
        {

            /*Check if other facet type filter is set ? If set then append , */

            if(*bCommaFlag == CMDC_API_BOOLEAN_TRUE)
            {
                strncat((char *)appendString, (char *)lTextStringComma, (size_t)lTempMaxStringLen);
                lTempMaxStringLen = lTempMaxStringLen - strlen((char *)lTextStringComma);
            }
            else
            {
                strncat((char *)appendString, (char *)lTextString, (size_t)lTempMaxStringLen);
                lTempMaxStringLen = lTempMaxStringLen - strlen((char *)lTextString);
                *bCommaFlag = CMDC_API_BOOLEAN_TRUE;
            }

            pstbitMapValMapping = cmdc_Urlg_GetBitMapValueMapping((uint32_t)CMDC_API_FILTER_I_FACET_TEXT);

            strSize = strlen((char *)lStr1);
            if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lStr1,
                                                    (char **)&lStr2))
            {
                CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
            }

            if(pstbitMapValMapping != NULL)
            {
                for(uiIndex = 0U; uiIndex < CMDC_URLG_MAX_BITFIELDS; uiIndex++)
                {
                    if(intVal & cmdc_Urlg_GetBitMapValMappingVal(pstbitMapValMapping, uiIndex))
                    {
                        if(uiCount > 0U)
                        {
                            strncat((char *)appendString, (char *)lStr2, (size_t)lTempMaxStringLen);
                            lTempMaxStringLen = lTempMaxStringLen - strlen((char *)lStr2);
                        }
                        strncat((char *)appendString, (const char *)cmdc_Urlg_GetBitMapValMappingStr(pstbitMapValMapping, uiIndex), (size_t)lTempMaxStringLen);
                        lTempMaxStringLen = lTempMaxStringLen - strlen((char *)cmdc_Urlg_GetBitMapValMappingStr(pstbitMapValMapping, uiIndex));
                        uiCount++;
                    }
                }
            }
            if(lStr2 != NULL)
            {
                HTTP_API_Free((char *)lStr2);
            }
        }
        else
        {
            CMDC_LOG_ERROR(("facet text list is NULL"));
        }

    }while(0);

    *lMaxStringLen = lTempMaxStringLen;

    lStatus = lStatus;

    CMDC_FN_EXIT(0);

}

static void CMDC_Urlg_AppendFacetBroadcastDateTime(const CMDC_API_Filter_Info_t *pstFilterInfo,
                                                   CMDC_PARAMBAG_PARAMETER_BAG filter_param_bag,
                                                   URLG_Url_Controller_t *urlCtrlr,
                                                   CMDC_API_Boolean_Type_t bCommaFlag)
{

    CMDC_ParamBag_Parameter_t           *pParam = NULL;
    uint8_t*                            *lTempString = NULL;
    uint32_t                            uiIndex = 0U;
    CMDC_API_Filter_Info_t              *pstStartTimeFilter = NULL, *pstEndTimeFilter = NULL;
    uint8_t                             lBrodcastStringComma[20] = ",broadcastDateTime~";
    uint8_t                             lBrodcastString[19] = "broadcastDateTime~";

    CMDC_FN_ENTRY("CMDC_Urlg_AppendFacetBroadcastDateTime");

    do
    {
        lTempString = CMDC_MALLOC(CMDC_CONST_256_BYTES);
        if(NULL == lTempString)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC Failed for lTempString"));
            urlCtrlr->isMallocFailed = 1U;
            break;
        }
        memset(lTempString, 0, (size_t)CMDC_CONST_256_BYTES);

        /* Retrieve values of the required parameters in a Parameter Bag for facet broadcast start date time  filter */

        if(CMDC_ParamBag_GetParameter(filter_param_bag, (uint32_t)CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME, &pParam) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_WARN(("CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME filter not found"));
            break;
        }

        pstStartTimeFilter = pParam->data.filterInfo;

        /* Retrieve values of the required parameters in a Parameter Bag for facet broadcast end date time  filter */

        if(CMDC_ParamBag_GetParameter(filter_param_bag, (uint32_t)CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_END_DATE_TIME, &pParam) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_WARN(("CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME filter not found"));
            break;
        }
        pstEndTimeFilter = pParam->data.filterInfo;

        if((pstStartTimeFilter->num_of_values > 0U) && (pstEndTimeFilter->num_of_values > 0U))
        {

            /*Check if other facet type filter is set ? If set then append , */

            if(bCommaFlag == CMDC_API_BOOLEAN_TRUE)
            {
                CMDC_Urlg_AppendUrlString(urlCtrlr, lBrodcastStringComma);
            }
            else
            {
               CMDC_Urlg_AppendUrlString(urlCtrlr, lBrodcastString);
            }

            /*Append the values*/

            (void)snprintf((char *)lTempString, CMDC_CONST_256_BYTES, "%lld~%lld", ((xuint64_t)pstStartTimeFilter->value.time_value[0] * 1000U),
                                                        ((xuint64_t)pstEndTimeFilter->value.time_value[0] * 1000U));
            CMDC_Urlg_AppendUrlString(urlCtrlr, (const uint8_t *)lTempString);


            for(uiIndex = 1U; uiIndex < pstStartTimeFilter->num_of_values; uiIndex++)
            {
                (void)snprintf((char *)lTempString, CMDC_CONST_256_BYTES, ",%lld~%lld", ((xuint64_t)pstStartTimeFilter->value.time_value[uiIndex] * 1000U),
                                                     ((xuint64_t)pstEndTimeFilter->value.time_value[uiIndex] * 1000U));
                CMDC_Urlg_AppendUrlString(urlCtrlr, (const uint8_t *)lTempString);
            }
        }
        else
        {
            CMDC_LOG_ERROR(("facetBroadcastDateTimeArr is NULL"));
        }

    }while(0);

    if(NULL != lTempString)
    {
        CMDC_FREE(lTempString);
        lTempString = NULL;
    }

    CMDC_FN_EXIT(0);
}

static void CMDC_Urlg_Append_RegionId(URLG_Url_Controller_t *stURIPart, const uint8_t *preStr)
{
    uint8_t *lUrlEncodedStr = NULL;
    uint8_t *lRegionId = NULL;

    CMDC_FN_ENTRY("CMDC_Urlg_Append_RegionId");

    if(CMDC_API_STATUS_OK == CMDC_getRegionId(&lRegionId))
    {
        CMDC_Urlg_AppendUrlString(stURIPart, preStr);
        if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lRegionId,
                                                (char **)&lUrlEncodedStr))
        {
            CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
        }
        else
        {
            CMDC_Urlg_AppendUrlString(stURIPart, lUrlEncodedStr);
            HTTP_API_Free((char *)lUrlEncodedStr);
        }
        CMDC_FREE(lRegionId);
    }
    else
    {
        CMDC_LOG_ERROR(("Region id not set"));
    }

    CMDC_FN_EXIT(0);
}

static void CMDC_Urlg_Append_LocationId(URLG_Url_Controller_t *stURIPart, const uint8_t *preStr)
{
    uint8_t *lUrlEncodedStr = NULL;

    CMDC_FN_ENTRY("CMDC_Urlg_Append_LocationId");

    if(CMDC_API_GET_LOCATION_ID() != NULL)
    {
        CMDC_Urlg_AppendUrlString(stURIPart, preStr);
        if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)CMDC_API_GET_LOCATION_ID(),
                                                (char **)&lUrlEncodedStr))
        {
            CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
        }
        else
        {
            CMDC_Urlg_AppendUrlString(stURIPart, lUrlEncodedStr);
            HTTP_API_Free((char *)lUrlEncodedStr);
        }
    }
    else
    {
        CMDC_LOG_ERROR(("location id not set"));
    }

    CMDC_FN_EXIT(0);
}

static void CMDC_Urlg_Append_DeviceType(URLG_Url_Controller_t *stURIPart, const uint8_t *preStr)
{
    uint8_t *lUrlEncodedStr = NULL;

    CMDC_FN_ENTRY("CMDC_Urlg_Append_DeviceType");

    if(CMDC_API_GET_DEVICE_TYPE() != NULL)
    {
        CMDC_Urlg_AppendUrlString(stURIPart, preStr);

        if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)CMDC_API_GET_DEVICE_TYPE(),
                                                (char **)&lUrlEncodedStr))
        {
            CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
        }
        else
        {
            CMDC_Urlg_AppendUrlString(stURIPart, lUrlEncodedStr);
            HTTP_API_Free((char *)lUrlEncodedStr);
        }
    }
    else
    {
        CMDC_LOG_ERROR(("device type not set"));
    }
    CMDC_FN_EXIT(0);
}

static void CMDC_Urlg_FormCatalogueIdApiUriPart(const CMDC_Request_Data_Instance *cmdcReqDataInstance,
                                                const URLG_Param_Group_t *paramGroup,
                                                URLG_Url_Controller_t *stURIPart)
{
    CMDC_FN_ENTRY("CMDC_Urlg_FormCatalogueIdApiUriPart");

    if(cmdcReqDataInstance->req_config_params.reqId == CMDC_API_RETRIEVAL_TYPE_CATALOGUE)
    {
        /*For caltalogue api region Id can be set as filter param so it is searched in paramGroupArr*/
        /* If Location Id filter is set than the region Id should not be reflected in URL */
        if(NULL == CMDC_Urlg_Search_Param(paramGroup, (uint32_t)CMDC_API_FILTER_S_REGION_ID))
        {
            if(NULL == CMDC_Urlg_Search_Param(paramGroup, (uint32_t)CMDC_API_FILTER_S_LOCATION_ID))
            {

                if(g_CatalogueIdUrlFormat == CMDC_CATALOGUEID_API_URL_FORMAT_REGIONID)
                {
                   CMDC_Urlg_Append_RegionId(stURIPart, (const uint8_t *)"region/");
                }
                else if(g_CatalogueIdUrlFormat == CMDC_CATALOGUEID_API_URL_FORMAT_REGIONID_OLD)
                {
                    CMDC_Urlg_Append_RegionId(stURIPart, (const uint8_t *)"utility/catalogueId/");
                }
                else if(g_CatalogueIdUrlFormat == CMDC_CATALOGUEID_API_URL_FORMAT_LOCATION_ID)
                {
                    CMDC_Urlg_Append_LocationId(stURIPart, (const uint8_t *)"location/");
                    CMDC_Urlg_Append_DeviceType(stURIPart, (const uint8_t *)"/device/");
                }
                else if(g_CatalogueIdUrlFormat == CMDC_CATALOGUEID_API_URL_FORMAT_REGION_ID_AND_DEVICE_TYPE)
                {
                    CMDC_Urlg_Append_RegionId(stURIPart, (const uint8_t *)"region/");
                    CMDC_Urlg_Append_DeviceType(stURIPart, (const uint8_t *)"/device/");
                }
                else
                {
                    CMDC_LOG_ERROR(("Invalid format, not supported"));
                }
            }
        }
    }

    CMDC_FN_EXIT(0);
}

static void CMDC_Urlg_AppendDeviceInfo(URLG_Url_Controller_t  *urlCtrlr)
{
    SYSTEM_STATUS  lStatus = CMDC_API_STATUS_FAILED;
    uint8_t         *cmdc_tag_info = NULL;
    UBYTE            base64[MAX_TAG_LEN]={0};
    ULONG            byte_len = 0;

    CMDC_FN_ENTRY("CMDC_Urlg_AppendDeviceInfo");

    if(0 != g_Cmdc_tag_property_mask)
    {
        /* If no uri paramters are part of query then the query will not have '?' at the end,
         * to append tag paramater '?' is required. */
        if (NULL == strchr((char *)urlCtrlr->url, '?'))
        {
            CMDC_Urlg_AppendUrlString(urlCtrlr, (uint8_t *)"?");
        }
        cmdc_tag_info = CMDC_MALLOC(MAX_TAG_LEN);

        if(NULL != cmdc_tag_info)
        {
            memset(cmdc_tag_info, 0, (size_t)MAX_TAG_LEN);
            if((byte_len < MAX_TAG_LEN) && IS_TAG_PROPERTY_CONFIGURED(CMDC_SMARTCARD_ID_CONFIGURED) && CMDC_IsDeviceConfigAvailable(CMDC_SMARTCARD_ID_CONFIGURED) && (NULL != CMDC_API_GET_STB_SMARTCARD_ID()))
            {
                byte_len += snprintf((char *)(&cmdc_tag_info[byte_len]), (MAX_TAG_LEN - byte_len), TAG_SMART_CARD_ID"%s"TAG_INFO_VALUE_SEPARATOR,(const char *)CMDC_API_GET_STB_SMARTCARD_ID());
            }

            if((byte_len < MAX_TAG_LEN) && IS_TAG_PROPERTY_CONFIGURED(CMDC_STB_ID_CONFIGURED) && CMDC_IsDeviceConfigAvailable(CMDC_STB_ID_CONFIGURED) && (NULL != CMDC_API_GET_STB_ID()))
            {
                byte_len += snprintf((char *)(&cmdc_tag_info[byte_len]), (MAX_TAG_LEN - byte_len), TAG_STB_ID"%s"TAG_INFO_VALUE_SEPARATOR,(const char *)CMDC_API_GET_STB_ID());
            }

            if((byte_len < MAX_TAG_LEN) && IS_TAG_PROPERTY_CONFIGURED(CMDC_STB_VERSION_CONFIGURED) && CMDC_IsDeviceConfigAvailable(CMDC_STB_VERSION_CONFIGURED) && (NULL != CMDC_API_GET_STB_VERSION()))
            {
                byte_len += snprintf((char *)(&cmdc_tag_info[byte_len]), (MAX_TAG_LEN - byte_len), TAG_STB_VERSION"%s"TAG_INFO_VALUE_SEPARATOR,(const char *)CMDC_API_GET_STB_VERSION());
            }

            if((byte_len < MAX_TAG_LEN) && IS_TAG_PROPERTY_CONFIGURED(CMDC_STB_MODEL_CONFIGURED) && CMDC_IsDeviceConfigAvailable(CMDC_STB_MODEL_CONFIGURED) && (NULL != CMDC_API_GET_STB_MODEL()))
            {
                byte_len += snprintf((char *)(&cmdc_tag_info[byte_len]), (MAX_TAG_LEN - byte_len), TAG_STB_MODEL"%s"TAG_INFO_VALUE_SEPARATOR,(const char *)CMDC_API_GET_STB_MODEL());
            }
        }

        if(byte_len > 0)
        {
            cmdc_tag_info[byte_len-1] = '\0';
            CMDC_Urlg_AppendUrlString(urlCtrlr, "&tag=");

#ifdef SYSTEMSTRING_BASE64_SUPPORT
            SYSTEMSTRING_ConvertASCIIToBase64((const char *)cmdc_tag_info, base64, strlen((const char *)cmdc_tag_info), &byte_len);
            CMDC_Urlg_AppendUrlString(urlCtrlr, base64);
#else
            CMDC_Urlg_AppendUrlString(urlCtrlr, cmdc_tag_info);
#endif
        lStatus = CMDC_API_STATUS_OK;
        }

        if(NULL != cmdc_tag_info)
        {
            CMDC_FREE(cmdc_tag_info);
        }
    }
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

#include <string.h>
#include <strings.h>


/* Intermodule includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"


#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_stringtoval.h"
#include "cmdc_urlgeneratorconfig.h"
#include "cmdc_v2optionalparaminfo.h"


extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;



#ifdef BSKYB_SUPPORT_HEP_WITH_OIG
uint32_t CMDC_FindSortEnumValMappingValueinString(uint32_t uiParamId, const uint8_t *strVal)
{
    uint32_t                        uiCounter;
    uint32_t                        enumValue = (uint32_t)CMDC_API_PB_SORT_TYPE_UNDEF;
    CMDC_Request_Param_Config_t     *lSortParamInfo = NULL;
    uint32_t                        lSortParamInfoSize = 0U;

    CMDC_FN_ENTRY("CMDC_FindSortEnumValMappingValueinString");

    lSortParamInfo         = CMDC_Urlg_Get_SortParamInfo();
    lSortParamInfoSize     = CMDC_Urlg_Get_SortParamInfoSize();     

    if(lSortParamInfo != NULL)
    {
        for(uiCounter = 1U; uiCounter < lSortParamInfoSize; uiCounter++)
        {
            if(strstr((const char *)strVal, (const char *)lSortParamInfo[uiCounter].pStr))
            {
                enumValue = lSortParamInfo[uiCounter].uiParamId;
                break;
            }
        }
    }

    CMDC_FN_EXIT(enumValue);
    return enumValue;
}

uint8_t* CMDC_EnumValMappingStr(uint32_t uiParamId, uint32_t enumVal)
{
    uint32_t                        uiCounter;
    uint8_t                         *enumStr = NULL;
    CMDC_Param_Enum_Value_Mapping_t *pstEnumValMapping = NULL;
    CMDC_Param_Enum_Value_Mapping_t *lFilterEnumValueMapping;
    uint32_t                        uiEnumValMappingSize = 0U;


    lFilterEnumValueMapping = CMDC_Urlg_Get_FilterEnumValueMapping();
    uiEnumValMappingSize = CMDC_Urlg_Get_FilterEnumValueMappingSize();
    for(uiCounter = 0U; uiCounter < uiEnumValMappingSize; uiCounter++)
    {
        if(lFilterEnumValueMapping[uiCounter].uiParamId == uiParamId)
        {
            pstEnumValMapping = &lFilterEnumValueMapping[uiCounter];
            break;
        }
    }

    if(pstEnumValMapping != NULL)
    {
        for(uiCounter = 0U; uiCounter < CMDC_MAX_ENUM_VALUES; uiCounter++)
        {
            if(pstEnumValMapping->mapping[uiCounter].uiEnumValue == enumVal)
            {
                enumStr = pstEnumValMapping->mapping[uiCounter].pStr;
                break;
            }
        }
    }
    return enumStr;
}

uint32_t CMDC_EnumValMappingValue(uint32_t uiParamId, const uint8_t *strVal)
{
    uint32_t                        uiCounter;
    uint32_t                        enumValue = CMDC_API_PB_UNDEFINED_VALUE;
    CMDC_Param_Enum_Value_Mapping_t *pstEnumValMapping = NULL;
    CMDC_Param_Enum_Value_Mapping_t *lFilterEnumValueMapping;
    uint32_t                        uiEnumValMappingSize = 0U;

    CMDC_FN_ENTRY("CMDC_EnumValMappingValue");

    lFilterEnumValueMapping = CMDC_Urlg_Get_FilterEnumValueMapping();
    uiEnumValMappingSize = CMDC_Urlg_Get_FilterEnumValueMappingSize();
    for(uiCounter = 0U; uiCounter < uiEnumValMappingSize; uiCounter++)
    {
        if(lFilterEnumValueMapping[uiCounter].uiPropertyId == uiParamId)
        {
            pstEnumValMapping = &lFilterEnumValueMapping[uiCounter];
            break;
        }
    }

    if(pstEnumValMapping != NULL)
    {
        for(uiCounter = 0U; uiCounter < pstEnumValMapping->uiNumProps; uiCounter++)
        {
            if(!strcasecmp((const char *)pstEnumValMapping->mapping[uiCounter].pStr,(const char *)strVal))
            {
                enumValue = pstEnumValMapping->mapping[uiCounter].uiEnumValue;
                break;
            }
        }
    }

    return enumValue;
}

SYSTEM_STATUS CMDC_InitEnumValStringFromConfigFile(const char* filename)
{
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    uint32_t uiTempBufLen = 0U;
    SYSTEMCONFIG_HANDLE cfg_file;
    const uint32_t uiMaxEnumStrLen = 1024U;
    uint32_t uiCounter1 = 0U, uiCounter2 = 0U;
    uint8_t *pTempBuf   = NULL, *pTempBuf2  = NULL ;
    CMDC_Param_Enum_Value_Mapping_t *pstEnumValMapping = NULL;
    CMDC_Param_Enum_Value_Mapping_t *lFilterEnumValueMapping = NULL;
    uint32_t                        uiEnumValMappingSize = 0U;


    CMDC_FN_ENTRY("CMDC_InitEnumValStringFromConfigFile");

/* File Name is guaranteed to be not NULL, so need not check */
    do
    {

/* Step 1: Open the config file */
        if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(filename, &cfg_file))
        {
            CMDC_LOG_ERROR(("SYSTEMCONFIG_OpenFile Failed"));
            break;
        }

/* Step 2: Allocate a temporary buffer to read the string from the config file */
        pTempBuf = CMDC_MALLOC(uiMaxEnumStrLen);
        if( NULL == pTempBuf)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC Failed"));
            if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(cfg_file))
            {
                CMDC_LOG_ERROR(("SYSTEMCONFIG_CloseFile Failed"));
            }

            uiStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }
        memset(pTempBuf, 0, uiMaxEnumStrLen);


/* Step 3: Get the EnumStr array and its size */
        lFilterEnumValueMapping = CMDC_Urlg_Get_FilterEnumValueMapping();
        uiEnumValMappingSize = CMDC_Urlg_Get_FilterEnumValueMappingSize();    

/* Step 4: For each Enum, get the its keyStr and look if an entry for it is there in the cfg */
        for(uiCounter1 = 0U; uiCounter1 < uiEnumValMappingSize; uiCounter1++)
        {
            pstEnumValMapping = &lFilterEnumValueMapping[uiCounter1];

            for(uiCounter2 = 0U; uiCounter2 < pstEnumValMapping->uiNumProps; uiCounter2++)
            {

                pTempBuf2       = NULL;
                uiTempBufLen    = uiMaxEnumStrLen;


                /* If there is an entry, we need to change the string that is mapped for this enum */
                if(SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetStringValue(cfg_file,
                                                                         (char *)(pstEnumValMapping->pPropIdCfgStr),
                                                                         (char *)(pstEnumValMapping->mapping[uiCounter2].pEnumCfgStr),
                                                                         &uiTempBufLen,
                                                                         (char *)pTempBuf))
                {

                    /* Allocate memory to hold this string */
                    pTempBuf2 = CMDC_MALLOC(uiTempBufLen + 1U);

                    /* If Malloc failed Above, break out of this for() */
                    if(NULL == pTempBuf2)
                    {
                        CMDC_LOG_ERROR(("CMDC_MALLOC Failed"));
                        uiStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                        break;
                    }

                    (void)memcpy(pTempBuf2,pTempBuf,(size_t)uiTempBufLen);
                    pTempBuf2[uiTempBufLen] = (uint8_t)'\0';

                    /* Update the Enums String */
                    pstEnumValMapping->mapping[uiCounter2].pStr = pTempBuf2;

                    CMDC_LOG_INFO(("%s overriden to map to %s",pstEnumValMapping->mapping[uiCounter2].pEnumCfgStr,pTempBuf2));

                    /* Memset 0 the buf into which we read from the cfg file*/
                    memset(pTempBuf, 0, uiMaxEnumStrLen);

                }
            }/* End of inner for() */

            /* This means no memory, break out of this for() */
            if(uiStatus == CMDC_API_STATUS_MEMORY_UNAVAILABLE)
            {
                break;
            }

        }/* End of Outer for() */

/* Step 5 : Close the config file, free the temp Buf and return*/
        if(NULL != pTempBuf)
        {
            CMDC_FREE(pTempBuf);
            pTempBuf = NULL;
        }

        (void)SYSTEMCONFIG_CloseFile(cfg_file);

        /* If we exited above in the for() because of no memory, dont set the status to ok */
        /* else set to OK in all other cases */
        if(uiStatus != CMDC_API_STATUS_MEMORY_UNAVAILABLE)
        {
            uiStatus = CMDC_API_STATUS_OK;
        }

    }while(false);

    CMDC_FN_EXIT(uiStatus);

    return (uiStatus);
}



#else
uint32_t CMDC_FindSortEnumValMappingValueinString(uint32_t uiParamId, const uint8_t *strVal)
{
    uint32_t                        uiCounter;
    uint32_t                        enumValue = (uint32_t)CMDC_API_PB_SORT_TYPE_UNDEF;
    CMDC_Request_Param_Config_t     *lSortParamInfo = NULL;

    CMDC_FN_ENTRY("CMDC_FindSortEnumValMappingValueinString");

    lSortParamInfo = CMDC_Urlg_Get_SortParamInfo();

    if(lSortParamInfo != NULL)
    {
        for(uiCounter = 1U; uiCounter < CMDC_API_PB_SORT_TYPE_LAST; uiCounter++)
        {
            if(strstr((const char *)strVal, (const char *)lSortParamInfo[uiCounter].pStr))
            {
                enumValue = lSortParamInfo[uiCounter].uiParamId;
                break;
            }
        }
    }

    CMDC_FN_EXIT(enumValue);
    return enumValue;
}

uint8_t* CMDC_EnumValMappingStr(uint32_t uiParamId, uint32_t enumVal)
{
    uint32_t                        uiCounter;
    uint8_t                         *enumStr = NULL;
    CMDC_Param_Enum_Value_Mapping_t *pstEnumValMapping = NULL;
    CMDC_Param_Enum_Value_Mapping_t *lFilterEnumValueMapping;


    lFilterEnumValueMapping = CMDC_Urlg_Get_FilterEnumValueMapping();
    for(uiCounter = 0U; uiCounter < CMDC_MAX_ENUMS; uiCounter++)
    {
        if(lFilterEnumValueMapping[uiCounter].uiParamId == uiParamId)
        {
            pstEnumValMapping = &lFilterEnumValueMapping[uiCounter];
            break;
        }
    }

    if(pstEnumValMapping != NULL)
    {
        for(uiCounter = 0U; uiCounter < CMDC_MAX_ENUM_VALUES; uiCounter++)
        {
            if(pstEnumValMapping->mapping[uiCounter].uiEnumValue == enumVal)
            {
                enumStr = pstEnumValMapping->mapping[uiCounter].pStr;
                break;
            }
        }
    }
    return enumStr;
}

uint32_t CMDC_EnumValMappingValue(uint32_t uiParamId, const uint8_t *strVal)
{
    uint32_t                        uiCounter;
    uint32_t                        enumValue = CMDC_API_PB_UNDEFINED_VALUE;
    CMDC_Param_Enum_Value_Mapping_t *pstEnumValMapping = NULL;
    CMDC_Param_Enum_Value_Mapping_t *lFilterEnumValueMapping;

    CMDC_FN_ENTRY("CMDC_EnumValMappingValue");

    lFilterEnumValueMapping = CMDC_Urlg_Get_FilterEnumValueMapping();
    for(uiCounter = 0U; uiCounter < CMDC_MAX_ENUMS; uiCounter++)
    {
        if(lFilterEnumValueMapping[uiCounter].uiPropertyId == uiParamId)
        {
            pstEnumValMapping = &lFilterEnumValueMapping[uiCounter];
            break;
        }
    }

    if(pstEnumValMapping != NULL)
    {
        for(uiCounter = 0U; uiCounter < pstEnumValMapping->uiNumProps; uiCounter++)
        {
            if(!strcasecmp((const char *)pstEnumValMapping->mapping[uiCounter].pStr,(const char *)strVal))
            {
                enumValue = pstEnumValMapping->mapping[uiCounter].uiEnumValue;
                break;
            }
        }
    }

    return enumValue;
}

SYSTEM_STATUS CMDC_InitEnumValStringFromConfigFile(const char* filename)
{
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    uint32_t uiTempBufLen = 0U;
    SYSTEMCONFIG_HANDLE cfg_file;
    const uint32_t uiMaxEnumStrLen = 1024U;
    uint32_t uiCounter1 = 0U, uiCounter2 = 0U;
    uint8_t *pTempBuf   = NULL, *pTempBuf2  = NULL ;
    CMDC_Param_Enum_Value_Mapping_t *pstEnumValMapping = NULL;
    CMDC_Param_Enum_Value_Mapping_t *lFilterEnumValueMapping = NULL;


    CMDC_FN_ENTRY("CMDC_InitEnumValStringFromConfigFile");

/* File Name is guaranteed to be not NULL, so need not check */
    do
    {

/* Step 1: Open the config file */
        if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(filename, &cfg_file))
        {
            CMDC_LOG_ERROR(("SYSTEMCONFIG_OpenFile Failed"));
            break;
        }

/* Step 2: Allocate a temporary buffer to read the string from the config file */
        pTempBuf = CMDC_MALLOC(uiMaxEnumStrLen);
        if( NULL == pTempBuf)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC Failed"));
            if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(cfg_file))
            {
                CMDC_LOG_ERROR(("SYSTEMCONFIG_CloseFile Failed"));
            }

            uiStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }
        memset(pTempBuf, 0, uiMaxEnumStrLen);


/* Step 3: Get the EnumStr array and its size */
        lFilterEnumValueMapping = CMDC_Urlg_Get_FilterEnumValueMapping();


/* Step 4: For each Enum, get the its keyStr and look if an entry for it is there in the cfg */
        for(uiCounter1 = 0U; uiCounter1 < CMDC_MAX_ENUMS; uiCounter1++)
        {
            pstEnumValMapping = &lFilterEnumValueMapping[uiCounter1];

            for(uiCounter2 = 0U; uiCounter2 < pstEnumValMapping->uiNumProps; uiCounter2++)
            {

                pTempBuf2       = NULL;
                uiTempBufLen    = uiMaxEnumStrLen;


                /* If there is an entry, we need to change the string that is mapped for this enum */
                if(SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetStringValue(cfg_file,
                                                                         (char *)(pstEnumValMapping->pPropIdCfgStr),
                                                                         (char *)(pstEnumValMapping->mapping[uiCounter2].pEnumCfgStr),
                                                                         &uiTempBufLen,
                                                                         (char *)pTempBuf))
                {

                    /* Allocate memory to hold this string */
                    pTempBuf2 = CMDC_MALLOC(uiTempBufLen + 1U);

                    /* If Malloc failed Above, break out of this for() */
                    if(NULL == pTempBuf2)
                    {
                        CMDC_LOG_ERROR(("CMDC_MALLOC Failed"));
                        uiStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                        break;
                    }

                    (void)memcpy(pTempBuf2,pTempBuf,(size_t)uiTempBufLen);
                    pTempBuf2[uiTempBufLen] = (uint8_t)'\0';

                    /* Update the Enums String */
                    pstEnumValMapping->mapping[uiCounter2].pStr = pTempBuf2;

                    CMDC_LOG_INFO(("%s overriden to map to %s",pstEnumValMapping->mapping[uiCounter2].pEnumCfgStr,pTempBuf2));

                    /* Memset 0 the buf into which we read from the cfg file*/
                    memset(pTempBuf, 0, uiMaxEnumStrLen);

                }
            }/* End of inner for() */

            /* This means no memory, break out of this for() */
            if(uiStatus == CMDC_API_STATUS_MEMORY_UNAVAILABLE)
            {
                break;
            }

        }/* End of Outer for() */

/* Step 5 : Close the config file, free the temp Buf and return*/
        if(NULL != pTempBuf)
        {
            CMDC_FREE(pTempBuf);
            pTempBuf = NULL;
        }

        (void)SYSTEMCONFIG_CloseFile(cfg_file);

        /* If we exited above in the for() because of no memory, dont set the status to ok */
        /* else set to OK in all other cases */
        if(uiStatus != CMDC_API_STATUS_MEMORY_UNAVAILABLE)
        {
            uiStatus = CMDC_API_STATUS_OK;
        }

    }while(false);

    CMDC_FN_EXIT(uiStatus);

    return (uiStatus);
}




#endif
uint32_t CMDC_FindEnumValForSortDirection(uint32_t uiParamId, const uint8_t *strVal)
{
    uint32_t enumValue;

    CMDC_FN_ENTRY("CMDC_FindEnumValForSortDirection");

    if(strstr((const char *)strVal, "forward"))
    {
        enumValue = CMDC_API_PB_DIRECTION_FORWARD;
    }
    else if(strstr((const char *)strVal, "backward"))
    {
        enumValue = CMDC_API_PB_DIRECTION_BACKWARD;
    }
    else
    {
        enumValue = CMDC_API_PB_DIRECTION_UNDEF;
    }

    CMDC_FN_EXIT(enumValue);
    return enumValue;
}

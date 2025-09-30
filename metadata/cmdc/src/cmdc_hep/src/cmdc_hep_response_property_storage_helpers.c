#include <string.h>
#include "parser_api.h"

#include "cmdc_hep_internal.h"
#include "cmdc_hep_api_common.h"
#include "hep_response_pb_buffer.h"
#include "hep_response.h"
#include "cmdc_hep_response_property.h"
#include "hep_response_pb_storage.h"
#include "cmdc_hep_response.h"

#define MAX_DECIMAL_TO_STRL_LEN (20)

#define CMDC_HEP_MAX_ENUM_MAP_ARRAY (3)

static SYSTEM_STATUS CMDC_HEP_mapStringToIntegerValue(CMDC_HEP_property_id_t propId, const uint8_t *pPropertyStr, uint32_t* intValue);

static CMDC_HEP_Param_Enum_Value_Mapping_t f_EnumValueMapping[CMDC_HEP_MAX_ENUM_MAP_ARRAY] =
{
    {
        (uint32_t)CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_DEVICE_I_DEVICE_ID_TYPE,
        4U,
        {
            {
                (uint32_t)CMDC_HEP_API_DEVICE_ID_TYPE_CARD_ID,
                (uint8_t *)"CARD_ID"
            },
            {
                (uint32_t)CMDC_HEP_API_DEVICE_ID_TYPE_STB_ID,
                (uint8_t *)"STB_ID"
            },
            {
                (uint32_t)CMDC_HEP_API_DEVICE_ID_TYPE_DRM_DEVICE_ID,
                (uint8_t *)"DRM_DEVICE_ID"
            },
            {
                (uint32_t)CMDC_HEP_API_DEVICE_ID_TYPE_SYSTEM_DEVICE_ID,
                (uint8_t *)"SYSTEM_DEVICE_ID"
            }
        }
    },
    {
        (uint32_t)CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_I_AUTHORIZATION_TYPE,
        5U,
        {
            {
                (uint32_t)CMDC_HEP_API_AUTHORIZATION_TYPE_SUBSCRIPTION,
                (uint8_t *)"SUBSCRIPTION"
            },
            {
                (uint32_t)CMDC_HEP_API_AUTHORIZATION_TYPE_BUNDLE,
                (uint8_t *)"BUNDLE"
            },
            {
                (uint32_t)CMDC_HEP_API_AUTHORIZATION_TYPE_SVOD,
                (uint8_t *)"SVOD"
            },
            {
                (uint32_t)CMDC_HEP_API_AUTHORIZATION_TYPE_PPV,
                (uint8_t *)"PPV"
            },
            {
                (uint32_t)CMDC_HEP_API_AUTHORIZATION_TYPE_TVOD,
                (uint8_t *)"TVOD"
            }
        }
    },
    {
        (uint32_t)CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_I_PURCHASE_STATUS,
        3U,
        {
            {
                (uint32_t)CMDC_HEP_API_PURCHASE_STATUS_PURCHASED,
                (uint8_t *)"PURCHASE_COMPLETED"
            },
            {
                (uint32_t)CMDC_HEP_API_PURCHASE_STATUS_CANCELLED,
                (uint8_t *)"PURCHASE_CANCELLED"
            },
            {
                (uint32_t)CMDC_HEP_API_PURCHASE_STATUS_SWAPPED,
                (uint8_t *)"PURCHASE_SWAPPED"
            }
        }
    }
};

/* extract string and store in propbag */
void    CMDC_HEP_extractStringAndStore(const void *jsonObject,
                                       CMDC_HEP_Response_Data_t  *pDataNode,
                                       const char *key,
                                       CMDC_HEP_property_id_t propId)
{

    uint8_t                 *pPropertyStr = NULL;
    parserValueType_t       type = PV_TYPE_UNDEF;

    void                    *pArrFirstElem  = NULL;
    void                    *pArrNextElem   = NULL;
    void                    *lArrayObj      = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_extractStringAndStore");

    type = getType(jsonObject, (const char *)key);

    if(PV_ARRAY == type)
    {
        lArrayObj = GetArray(jsonObject, (const char *)key);
        pArrFirstElem = GetFirstElem(lArrayObj);
        for( (pArrNextElem = pArrFirstElem);
             (NULL != pArrNextElem);
             (pArrNextElem = GetNextElem(pArrNextElem)) )
        {
            pPropertyStr = (uint8_t *)extractString(pArrNextElem, (char *)NULL);
            if(NULL != pPropertyStr)
            {
                CMDC_HEP_LOG_INFO(("value of property with key [%s] is [%s]", key, pPropertyStr));
                (void)CMDC_HEP_store_string_property(pPropertyStr, pDataNode, propId);
            }
        }
    }
    else if(PV_STRING == type)
    {
        pPropertyStr = (uint8_t *)extractString(jsonObject, key);
        if(NULL != pPropertyStr)
        {
            CMDC_HEP_LOG_INFO(("value of property with key [%s] is [%s]", key, pPropertyStr));
            (void)CMDC_HEP_store_string_property(pPropertyStr, pDataNode, propId);
        }
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Property with key [%s] not present", key));
    }

    CMDC_HEP_FN_EXIT(0);

}

SYSTEM_STATUS CMDC_HEP_store_string_property(uint8_t *pPropertyStr,
                                             CMDC_HEP_Response_Data_t  *pDataNode,
                                             CMDC_HEP_property_id_t propId)
{

    SYSTEMSTRING_Handle     lSystemStingHandle;
    SYSTEM_STATUS           lStatus      = CMDC_HEP_API_STATUS_OK;
    void                    *pData      = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_store_string_property");

    /*Misra*/
    pDataNode = pDataNode;
    pPropertyStr = pPropertyStr;

    do
    {

        if( SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(pPropertyStr,
                                                             (uint16_t)strlen((char *)pPropertyStr),
                                                              SYSTEMSTRING_ENCODING_UTF8,
                                                              SYSTEMLANG_ANY,
                                                              true,
                                                              &lSystemStingHandle))
        {
            lStatus = CMDC_HEP_API_STATUS_FAILED;
            CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_CreateLong failed for propid -> %u", propId));
            break;
        }

        pData =  HEP_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_HEP_Get_Buff_Head(),
                                                                    HEP_STORAGE_TYPE_SYSTEM_STRING,
                                                                    &lSystemStingHandle,
                                                                    (uint16_t)sizeof(SYSTEMSTRING_Handle)) ;
        if(NULL == pData)
        {
            /* Set lStatus as Mem Error and destroy the systring created above */
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
            lStatus = CMDC_HEP_Response_Populate_Property(propId,
                                                     CMDC_HEP_PARAM_DATATYPE_SYSTEMSTRING,
                                                     pData,
                                                     pDataNode->pPropList);
        }
        /* If status is not ok, delete the system string */
        if(CMDC_HEP_API_STATUS_OK != lStatus)
        {
            (void)SYSTEMSTRING_Destroy(lSystemStingHandle);
            CMDC_HEP_LOG_ERROR(("Failed for propid -> %u",propId ));
        }
    }while(0);

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;

}

/* extract boolean and store in propbag */
void    CMDC_HEP_extractBooleanAndStore(const void *jsonObject, CMDC_HEP_Response_Data_t *pDataNode, const char *key, CMDC_HEP_property_id_t propId)
{

    parserBool_t            bPropetyBool      = PB_BOOL_UNDEF;
    SYSTEM_STATUS           lStatus      = CMDC_HEP_API_STATUS_OK;
    void                    *pData      = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_extractBooleanAndStore");

    /*Misra*/
    pDataNode = pDataNode;

    if(PV_ARRAY == getType(jsonObject, (const char *)key))
    {
        CMDC_HEP_LOG_ERROR(("Unexpected type"));
    }
    else if(PB_BOOL_UNDEF == (bPropetyBool = extractBoolean(jsonObject, (char *)key)))
    {
        CMDC_HEP_LOG_ERROR(("Unexpected value"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Value of property with key [%s] is %d",key, bPropetyBool));

        pData =  HEP_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_HEP_Get_Buff_Head(),
                                                                    HEP_STORAGE_TYPE_OTHERS,
                                                                    &bPropetyBool,
                                                                    (uint16_t)sizeof(bPropetyBool)) ;

        if(NULL == pData)
        {
            /* Set lStatus as Mem Error and destroy the systring created above */
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
            lStatus = CMDC_HEP_Response_Populate_Property(propId,
                                                         CMDC_HEP_PARAM_DATATYPE_BOOL,
                                                         pData,
                                                         pDataNode->pPropList);
        }
    }

    CMDC_HEP_FN_EXIT(0);

    return;

}

/*
* extract systime and store.
* This function extracts string and converts date string into corresponding
* seconds since epoch and stores as systemtime.
* format of date string is yyyy-mm-ddThh:mm:ssZ
*/
void    CMDC_HEP_extractSystimeAndStore(const void *jsonObject, CMDC_HEP_Response_Data_t *pDataNode, const char *key, CMDC_HEP_property_id_t propId)
{

    uint8_t                 *pPropertyStr = NULL;
    parserValueType_t       type = PV_TYPE_UNDEF;

    void                    *pArrFirstElem  = NULL;
    void                    *pArrNextElem   = NULL;
    void                    *lArrayObj      = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_extractSystimeAndStore");

    type = getType(jsonObject, (const char *)key);

    if(PV_ARRAY == type)
    {
        lArrayObj = GetArray(jsonObject, (const char *)key);
        pArrFirstElem = GetFirstElem(lArrayObj);
        for( (pArrNextElem = pArrFirstElem);
             (NULL != pArrNextElem);
             (pArrNextElem = GetNextElem(pArrNextElem)) )
        {
            pPropertyStr = (uint8_t *)extractString(pArrNextElem, (char *)NULL);
            if(NULL != pPropertyStr)
            {
                CMDC_HEP_LOG_INFO(("value of property with key [%s] is [%s]", key, pPropertyStr));
                (void)CMDC_HEP_store_systime_property(pPropertyStr, pDataNode, propId);
            }
        }
    }
    else if(PV_STRING == type)
    {
        pPropertyStr = (uint8_t *)extractString(jsonObject, key);
        if(NULL != pPropertyStr)
        {
            CMDC_HEP_LOG_INFO(("value of property with key [%s] is [%s]", key, pPropertyStr));
            (void)CMDC_HEP_store_systime_property(pPropertyStr, pDataNode, propId);
        }
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Property with key [%s] not present",key));
    }

    CMDC_HEP_FN_EXIT(0);

    return;

}

/*
* This function converts string of the form yyyy-mm-ddThh:mm:ssZ into SYSTEMTIME_CLOCK_CALENDAR structure
*/
SYSTEM_STATUS CMDC_HEP_ParseTimeStNPopulateTimeStruct(const uint8_t *str, SYSTEMTIME_CLOCK_CALENDAR *clockCal)
{

    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_FAILED;
    uint16_t year = 0U;      /*!< @brief The year. */
    uint8_t month = 0U;      /*!< @brief The month of the year (1 = January). */
    uint8_t day = 0U;        /*!< @brief Day of the month (1 = 1st of the month). */
    uint8_t hour = 0U;       /*!< @brief Hour of the day. */
    uint8_t minute = 0U;     /*!< @brief Minute of the hour. */
    uint8_t second = 0U;     /*!< @brief Second of the minute. */

    if(sscanf((char *)str, "%hu-%hhu-%hhuT%hhu:%hhu:%hhuZ", &year, &month, &day, &hour, &minute, &second) == 6)
    {
        lStatus = CMDC_HEP_API_STATUS_OK;
        clockCal->year = year;
        clockCal->month = month;
        clockCal->day = day;
        clockCal->hour = hour;
        clockCal->minute = minute;
        clockCal->second = second;
    }

    return lStatus;

}

SYSTEM_STATUS CMDC_HEP_store_systime_property(uint8_t *pPropertyStr,
                                             CMDC_HEP_Response_Data_t  *pDataNode,
                                             CMDC_HEP_property_id_t propId)
{

    SYSTEM_STATUS               lStatus      = CMDC_HEP_API_STATUS_OK;
    void                        *pData      = NULL;
    SYSTEMTIME_CLOCK_CALENDAR   clockCal = {0U};

    SYSTEMTIME_TIMEDATE         sysTimetime = 0U;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_store_systime_property");

    /*Misra*/
    pDataNode = pDataNode;
    pPropertyStr = pPropertyStr;

    if(CMDC_HEP_API_STATUS_FAILED == CMDC_HEP_ParseTimeStNPopulateTimeStruct(pPropertyStr, &clockCal))
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ParseTimeStNPopulateTimeStruct failed"));
    }
    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertClockCalendarToTimeDate(&clockCal,
                                                                             &sysTimetime))
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMTIME_ConvertClockCalendarToTimeDate failed"));
    }
    else
    {
        pData =  HEP_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_HEP_Get_Buff_Head(),
                                                                    HEP_STORAGE_TYPE_OTHERS,
                                                                    &sysTimetime,
                                                                    (uint16_t)sizeof(SYSTEMTIME_TIMEDATE)) ;
        if(NULL == pData)
        {
            /* Set lStatus as Mem Error and destroy the systring created above */
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
            lStatus = CMDC_HEP_Response_Populate_Property(propId,
                                                     CMDC_HEP_PARAM_DATATYPE_SYSTEMTIME,
                                                     pData,
                                                     pDataNode->pPropList);
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;
}


/*
* Extracts string and store
*/
void    CMDC_HEP_extractIntegerAndStore(const void *jsonObject,
                                   CMDC_HEP_Response_Data_t *pDataNode,
                                   const char *key,
                                   CMDC_HEP_property_id_t propId)
                                   
{
    uint32_t                intValue         = 0;
    parserValueType_t       type = PV_TYPE_UNDEF;
    void                    *pArrFirstElem  = NULL;
    void                    *pArrNextElem   = NULL;
    void                    *lArrayObj      = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_extractIntegerAndStore");

    type = getType(jsonObject, (const char *)key);

    if(PV_ARRAY == type)
    {
        lArrayObj = GetArray(jsonObject, (const char *)key);
        pArrFirstElem = GetFirstElem(lArrayObj);
        for( (pArrNextElem = pArrFirstElem);
             (NULL != pArrNextElem);
             (pArrNextElem = GetNextElem(pArrNextElem)) )
        {
            intValue  =  (uint32_t)extractInteger(pArrNextElem, (char *)NULL);
            if(-1 != intValue)
            {
                CMDC_HEP_LOG_INFO(("value of property with key [%s] is [%d]", key, intValue));
                (void)CMDC_HEP_store_integer_property(intValue, pDataNode, propId);
            }
        }
    }
    else if(PV_INTEGER == type)
    {
        intValue  =  (uint32_t)extractInteger(jsonObject, (char *)key);
        if(-1 != intValue)
        {
            CMDC_HEP_LOG_INFO(("value of property with key [%s] is [%d]", key, intValue));
            (void)CMDC_HEP_store_integer_property(intValue, pDataNode, propId);
        }
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Property with key [%s] not present", key));
    }

    CMDC_HEP_FN_EXIT(0);

    return;

}

/*
* Extracts decimal and store as string
*/
void    CMDC_HEP_extractDecimalAndStoreAsString(const void *jsonObject,
                                       CMDC_HEP_Response_Data_t *pDataNode,
                                       const char *key,
                                       CMDC_HEP_property_id_t propId)
{
    uint32_t                retValue         = 0;
    parserValueType_t       type = PV_TYPE_UNDEF;
    void                    *pArrFirstElem  = NULL;
    void                    *pArrNextElem   = NULL;
    void                    *lArrayObj      = NULL;
    uint8_t                 value[MAX_DECIMAL_TO_STRL_LEN] = {0};

    CMDC_HEP_FN_ENTRY("CMDC_HEP_extractDecimalAndStoreAsString");

    type = getType(jsonObject, (const char *)key);

    if(PV_ARRAY == type)
    {
        lArrayObj = GetArray(jsonObject, (const char *)key);
        pArrFirstElem = GetFirstElem(lArrayObj);
        for( (pArrNextElem = pArrFirstElem);
             (NULL != pArrNextElem);
             (pArrNextElem = GetNextElem(pArrNextElem)) )
        {
            retValue = extractStringFromDecimal(pArrNextElem, (char *)NULL, (char *)value);
            if(-1 != retValue)
            {
                CMDC_HEP_LOG_INFO(("value of property with key [%s] is [%s]", key, value));
                (void)CMDC_HEP_store_string_property(value, pDataNode, propId);
            }
        }
    }
    else if(PV_INTEGER == type)
    {
        retValue = extractStringFromDecimal(jsonObject, (char *)key, (char *)value);
        if(-1 != retValue)
        {
            CMDC_HEP_LOG_INFO(("value of property with key [%s] is [%s]", key, value));
            (void)CMDC_HEP_store_string_property(value, pDataNode, propId);        
        }
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Property with key [%s] not present", key));
    }

    CMDC_HEP_FN_EXIT(0);

    return;

}

static SYSTEM_STATUS CMDC_HEP_mapStringToIntegerValue(CMDC_HEP_property_id_t propId, const uint8_t *pPropertyStr, uint32_t* intValue)
{
    SYSTEM_STATUS                       lStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Param_Enum_Value_Mapping_t *pstEnumValMapping = NULL;
    uint32_t                            uiCounter;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_mapStringToInteger");

    for(uiCounter = 0U; uiCounter < 3; uiCounter++)
    {
        if(f_EnumValueMapping[uiCounter].uiPropId == propId)
        {
            pstEnumValMapping = &f_EnumValueMapping[uiCounter];
            break;
        }
    }

    if(pstEnumValMapping != NULL)
    {
        for(uiCounter = 0U; uiCounter < pstEnumValMapping->uiNumPropStr; uiCounter++)
        {
            if(0 == strcasecmp ((char *)pPropertyStr, (char *)pstEnumValMapping->mapping[uiCounter].pStr))
            {
                *intValue = pstEnumValMapping->mapping[uiCounter].uiEnumValue;
                lStatus = CMDC_HEP_API_STATUS_OK;
                break;
            }
        }
        /* Though the HEP server has valid String data, there is no mapping done 
         * in the code, hence return invalid property
         */
        if(CMDC_HEP_API_STATUS_FAILED == lStatus)
        {
            *intValue = CMDC_HEP_API_INVALID_PROPERTY_VALUE;
            lStatus = CMDC_HEP_API_STATUS_OK;
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);

    return (lStatus);
}

/* extract string and store integer in propbag */
void    CMDC_HEP_extractStringAndStoreAsInteger(const void *jsonObject,
                                       CMDC_HEP_Response_Data_t  *pDataNode,
                                       const char *key,
                                       CMDC_HEP_property_id_t propId)
{

    uint8_t                 *pPropertyStr = NULL;
    parserValueType_t       type = PV_TYPE_UNDEF;
    void                    *pArrFirstElem  = NULL;
    void                    *pArrNextElem   = NULL;
    void                    *lArrayObj      = NULL;
    uint32_t                intValue = 0;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_extractStringAndStore");

    type = getType(jsonObject, (const char *)key);

    if(PV_ARRAY == type)
    {
        lArrayObj = GetArray(jsonObject, (const char *)key);
        pArrFirstElem = GetFirstElem(lArrayObj);
        for( (pArrNextElem = pArrFirstElem);
             (NULL != pArrNextElem);
             (pArrNextElem = GetNextElem(pArrNextElem)) )
        {
            pPropertyStr = (uint8_t *)extractString(pArrNextElem, (char *)NULL);
            if(NULL != pPropertyStr)
            {
                CMDC_HEP_LOG_INFO(("value of property with key [%s] is [%s]", key, pPropertyStr));
                
                CMDC_HEP_mapStringToIntegerValue(propId, pPropertyStr, &intValue);
                (void)CMDC_HEP_store_integer_property(intValue, pDataNode, propId);
            }
        }
    }
    else if(PV_STRING == type)
    {
        pPropertyStr = (uint8_t *)extractString(jsonObject, key);
        if(NULL != pPropertyStr)
        {
            CMDC_HEP_LOG_INFO(("value of property with key [%s] is [%s]", key, pPropertyStr));
            CMDC_HEP_mapStringToIntegerValue(propId, pPropertyStr, &intValue);
            (void)CMDC_HEP_store_integer_property(intValue, pDataNode, propId);
        }
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Property with key [%s] not present", key));
    }

    CMDC_HEP_FN_EXIT(0);

}

SYSTEM_STATUS CMDC_HEP_store_integer_property(uint32_t                intValue,
                                             CMDC_HEP_Response_Data_t  *pDataNode,
                                             CMDC_HEP_property_id_t propId)
{

    SYSTEM_STATUS           lStatus      = CMDC_HEP_API_STATUS_OK;
    void                    *pData      = NULL;

    /*Misra*/
    pDataNode = pDataNode;

    pData =  HEP_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_HEP_Get_Buff_Head(),
                                                                HEP_STORAGE_TYPE_OTHERS,
                                                                &intValue,
                                                                (uint16_t)sizeof(intValue)) ;

    if(NULL == pData)
    {
        /* Set lStatus as Mem Error and destroy the systring created above */
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }
    else
    {
        lStatus = CMDC_HEP_Response_Populate_Property(propId,
                                                 CMDC_HEP_PARAM_DATATYPE_INT,
                                                 pData,
                                                 pDataNode->pPropList);
    }

    return lStatus;

}

/*!
 * @brief
 * this function stores the property
 *
 * @param[in]
 * uiPropId - HEP property ID
 * uiPropStorageType - property storage type
 * data - property value
 * pPropList - pointer to the property array list
 *
 * @retval CMDC_HEP_API_STATUS_OK                   if populate property is success.
 * @retval CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in HEP memory pool
 */

SYSTEM_STATUS CMDC_HEP_Response_Populate_Property( CMDC_HEP_property_id_t uiPropId,
                                              uint32_t uiPropStorageType,
                                              void *data,
                                              const CMDC_HEP_Prop_Arr_t *pPropList)
{

    CMDC_HEP_Prop_Data_t *pBagData   = NULL;
    uint32_t         *pArr       = NULL;
    SYSTEM_STATUS   lStatus = CMDC_HEP_API_STATUS_OK;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Response_Populate_Property");

    do
    {

        /* Lets get the pBag */
        pBagData = HEP_PROPERTY_STORAGE_Get_Property_In_List(1U, pPropList, uiPropId);

        /* Assumption, the above call will only fail when no mem */
        if( NULL == pBagData)
        {
            lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        /* No Elements in pBag */
        if( 0U == pBagData->usNumOfElem )
        {
            if(data)
            {
                pBagData->data =  data;
            }
            pBagData ->uiPropId = uiPropId;
            pBagData->usType  = (uint16_t)uiPropStorageType;
            pBagData->usNumOfElem++;

            /* Success */
            break;
        }


        if(pBagData->usNumOfElem == 1U)
        {
            pArr = (uint32_t *)CMDC_HEP_MALLOC((sizeof(uint32_t) * 2U));

            if(NULL == pArr)
            {
                lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
                break;
            }

            pArr[0]            = CMDC_HEP_PtrToInt(pBagData->data);
            pArr[1]            = CMDC_HEP_PtrToInt(data);
            pBagData-> data    =  pArr;
            pBagData->usNumOfElem++;

            /* Success */
            break;
        }


        /* Array case */
        pBagData->data = (void *)CMDC_HEP_REALLOC( pBagData->data,
                                                   (sizeof(uint32_t))*((uint32_t)pBagData->usNumOfElem + 1U) );

        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;

        if(NULL != pBagData->data)
        {
            *(((uint32_t *)pBagData->data) + pBagData->usNumOfElem) = CMDC_HEP_PtrToInt(data);
            pBagData->usNumOfElem++;
            lStatus = CMDC_HEP_API_STATUS_OK;
        }

    }while(0);


    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus ;
}

/*!
 * @brief
 * this function  allocates the memory in the property bag needed to store the actual value
 *
 * @param[in]
 * pDataNode - pointer to the response data node
 *
 * @retval CMDC_HEP_API_STATUS_OK                       if sysloc stored success
 * @retval CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE       if memory is unavailble in HEP memory pool
 */

SYSTEM_STATUS CMDC_HEP_Reponse_Allocate_Property_Data(CMDC_HEP_Response_Data_t *pDataNode)
{

    SYSTEM_STATUS  lStatus      = CMDC_HEP_API_STATUS_OK;
    uint32_t       uiTotalProps = 0U;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Reponse_Allocate_Property_Data");

    CMDC_HEP_Response_Get_Total_Obj_Props(pDataNode->actualObjId, (uint32_t *)&uiTotalProps);

    if(0U == uiTotalProps)
    {
        uiTotalProps = CMDC_HEP_RESPONSE_DEFAULT_PROPERTIES;
    }

    pDataNode->pPropList = HEP_PROPERTY_STORAGE_Create_List(uiTotalProps);

    if( NULL == pDataNode->pPropList )
    {
        CMDC_HEP_LOG_ERROR(("HEP_PROPERTY_STORAGE_Create_List Failed"));
        lStatus = CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}



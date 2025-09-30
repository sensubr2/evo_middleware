
#include "cmdc_hep_response_api.h"
#include "cmdc_hep_internal.h"
#include "hep_response_property.h"

/*!
 * @brief
 * Retrieval of response:
 *
 * STEP-01:
 * Once response is received, caller can retrieve properties of the top-level object
 * The functions for retrieval of a property are the same whether the object is the
 * top-level one or not.
 *
 * For example, if the top-level object is a list of contents, it can be retrieved as
 * an array of properties having ID PURCHASE_INFO.
 *        If caller knows that a property is a "singleton" not an array, then there is no need
 *        to call CMDC_HEP_API_Get_PropertyCount().
 *        User can go to STEP-02.
 */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns number of elements for the given property in the object
 *
 *
 * @param[in]
 * object_handle    - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * propID           - One of the property in cmdc_hep_property.h
 *
 * @param[out]
 * numElmts         - Number of elements for the specified property in the object_handle
 *

 * @retval CMDC_HEP_API_STATUS_OK - if the count is retrieved successfully for the list_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for list_handle, numElmts.
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyCount(CMDC_HEP_API_ObjectHandle_t object_handle, uint32_t propID, uint32_t *numElmts)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Get_PropertyCount");

    if ((object_handle == 0U) || (numElmts == NULL))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("HEP is not initialized"));
    }
    else if(HEP_Response_Get_PropertyCount(object_handle, propID, numElmts) != CMDC_HEP_API_STATUS_OK )
    {
        CMDC_HEP_LOG_ERROR(("HEP_Response_Get_PropertyCount failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("HEP_Response_Get_PropertyCount for prop ID 0x%x successfully retrieved the count = %d", propID, *numElmts));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}
/** @endcond */

/*!
 * @brief
 * Retrieval of response:
 *
 * STEP-02: Retrieve the values of the property using any one of the GetPropertyByType() APIs listed below.
 *
 */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of bool values of the property listed in 'cmdc_hep_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 * @param[in]
 * property_id   - One of the property ID in cmdc_hep_property.h
 * @param[in]
 * uiIndex  - Index to begin within the list of values
 *
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *          -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of bool values for the specified property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyBool(CMDC_HEP_API_ObjectHandle_t object_handle,
                                        uint32_t property_id,
                                        uint32_t uiIndex,
                                        uint32_t *numElmts,
                                        CMDC_HEP_API_BooleanType_t *values)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Get_PropertyBool");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("HEP is not initialized"));
    }
    else if(CMDC_HEP_API_STATUS_OK != HEP_Response_Get_Property(object_handle,
                                                                 property_id,
                                                                 uiIndex,
                                                                 numElmts,
                                                                 values,
                                                                 CMDC_HEP_TYPE_BOOL))
    {
        CMDC_HEP_LOG_ERROR(("Cmdc_Response_Get_Property::type-Bool : failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("HEP_Response_Get_Property::type-bool for ObjHandle = Ox%x prop ID = 0x%x successfully retrieved,numElmnts = %d", object_handle, property_id, *numElmts));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of object handles of the Object Property listed in 'cmdc_hep_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id - One of the Object property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts  -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *           -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of object handles for the specified object property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyObject(CMDC_HEP_API_ObjectHandle_t object_handle,
                                          uint32_t property_id,
                                          uint32_t uiIndex,
                                          uint32_t *numElmts,
                                          CMDC_HEP_API_ObjectHandle_t *values)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Get_PropertyObject");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("HEP is not initialized"));
    }
    else if(HEP_Response_Get_PropertyObject(object_handle, property_id, uiIndex, numElmts, values) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("HEP_Response_Get_PropertyObject failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("HEP_Response_Get_PropertyObject of ObjHandle = %x prop ID = 0x%x successfully retrieved numElmnts = %d", object_handle, property_id, *numElmts));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMSTRING_Handle of the property listed in #'cmdc_hep_property.h'
 * HEP-Client will make a clone of SYSTEMSTRING_Handle (from the source SYSTEMSTRING_Handle of HEP-Client) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id   - One of the String property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex  - Index to begin within the list of values
 *
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *          -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of SYSTEMSTRING_Handle for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Create_PropertyString(CMDC_HEP_API_ObjectHandle_t object_handle,
                                             uint32_t property_id,
                                             uint32_t uiIndex,
                                             uint32_t *numElmts,
                                             SYSTEMSTRING_Handle *values)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Create_PropertyString");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("HEP is not initialized"));
    }
    else if(CMDC_HEP_API_STATUS_OK != HEP_Response_Get_Property(object_handle,
                                                                 property_id,
                                                                 uiIndex,
                                                                 numElmts,
                                                                 values,
                                                                 CMDC_HEP_TYPE_SYSSTRING))
    {
        CMDC_HEP_LOG_ERROR(("Cmdc_Response_Get_Property::type-system string : failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("HEP_Response_Get_Property::type-string for ObjHandle = Ox%x prop Id = 0x%x successfully retrieved,numElmnts = %d", object_handle, property_id, *numElmts));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMLOCATOR_Handle of the property listed in 'cmdc_hep_property.h'
 * HEP-Client will make a clone of SYSTEMLOCATOR_Handle (from the source SYSTEMLOCATOR_Handle of HEP-Client) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id        - One of the String property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex       - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *          -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values  - single or array of SYSTEMLOCATOR_Handle for the specified property in the object_handle.
 *         - Must be allocated by caller.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Create_PropertyLocator(CMDC_HEP_API_ObjectHandle_t object_handle,
                                              uint32_t property_id,
                                              uint32_t uiIndex,
                                              uint32_t *numElmts,
                                              SYSTEMLOCATOR_Handle *values)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Create_PropertyLocator");
#if 0
    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("HEP is not initialized"));
    }
    else if(CMDC_HEP_API_STATUS_OK != HEP_Response_Get_Property(object_handle,
                                                                 property_id,
                                                                 uiIndex,
                                                                 numElmts,
                                                                 values,
                                                                 CMDC_HEP_TYPE_SYSLOC))
    {
        CMDC_HEP_LOG_ERROR(("Cmdc_Response_Get_Property::type-system locator : failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("HEP_Response_Get_Property::type-system locator for ObjHandle = Ox%x prop Id = 0x%x successfully retrieved,numElmnts = %d", object_handle, property_id, *numElmts));
        status = CMDC_HEP_API_STATUS_OK;
    }
#endif
    CMDC_HEP_FN_EXIT(status);
    return status;
}
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMLANG_ISO639 of the property listed in 'cmdc_hep_property.h'
 * HEP-Client will make a clone of SYSTEMLANG_ISO639 (from the source SYSTEMLANG_ISO639 of HEP-Client) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id - One of the String property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts  -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *           -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of SYSTEMLANG_ISO639 for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Create_PropertyLang(CMDC_HEP_API_ObjectHandle_t object_handle,
                                           uint32_t property_id,
                                           uint32_t uiIndex,
                                           uint32_t *numElmts,
                                           SYSTEMLANG_ISO639 *values)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Create_PropertyLang");
#if 0
    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("HEP is not initialized"));
    }
    else if(CMDC_HEP_API_STATUS_OK != HEP_Response_Get_Property(object_handle,
                                                                 property_id,
                                                                 uiIndex,
                                                                 numElmts,
                                                                 values,
                                                                 CMDC_HEP_TYPE_SYSLANG))
    {
        CMDC_HEP_LOG_ERROR(("Cmdc_Response_Get_Property::type-system language : failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("HEP_Response_Get_Property::type-system language for ObjHandle = Ox%x prop ID = 0x%x successfully retrieved,numElmnts = %d", object_handle, property_id, *numElmts));
        status = CMDC_HEP_API_STATUS_OK;
    }
#endif
    CMDC_HEP_FN_EXIT(status);
    return status;
}
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMTIME_TIMEDATE of the property listed in 'cmdc_hep_property.h'
 * HEP-Client will make a clone of SYSTEMTIME_TIMEDATE (from the source SYSTEMTIME_TIMEDATE of HEP-Client) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id - One of the String property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *          -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of SYSTEMTIME_TIMEDATE for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Create_PropertyTime(CMDC_HEP_API_ObjectHandle_t object_handle,
                                           uint32_t property_id,
                                           uint32_t uiIndex,
                                           uint32_t *numElmts,
                                           SYSTEMTIME_TIMEDATE *values)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Create_PropertyTime");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("HEP is not initialized"));
    }
    else if(CMDC_HEP_API_STATUS_OK != HEP_Response_Get_Property(object_handle,
                                                                 property_id,
                                                                 uiIndex,
                                                                 numElmts,
                                                                 values,
                                                                 CMDC_HEP_TYPE_SYSTIME))
    {
        CMDC_HEP_LOG_ERROR(("Cmdc_Response_Get_Property::type-system time : failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("HEP_Response_Get_Property::type-system time for ObjHandle = Ox%x prop ID = 0x%x successfully retrieved,numElmnts = %d", object_handle, property_id, *numElmts));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of integer values of the property listed in 'cmdc_hep_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id - One of the property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *          -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of 32 bit unsigned integer values for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyInt(CMDC_HEP_API_ObjectHandle_t object_handle,
                                       uint32_t property_id,
                                       uint32_t uiIndex,
                                       uint32_t *numElmts,
                                       uint32_t *values)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Get_PropertyInt");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("HEP is not initialized"));
    }
    else if(CMDC_HEP_API_STATUS_OK != HEP_Response_Get_Property(object_handle,
                                                                 property_id,
                                                                 uiIndex,
                                                                 numElmts,
                                                                 values,
                                                                 CMDC_HEP_TYPE_INT))
    {
        CMDC_HEP_LOG_ERROR(("Cmdc_Response_Get_Property::type-integer : failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("HEP_Response_Get_Property::type-integer for ObjHandle = Ox%x prop ID = 0x%x successfully retrieved,numElmnts = %d", object_handle, property_id, *numElmts));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of integer values of the property listed in 'cmdc_hep_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id - One of the property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *          -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of 64 bit integer values for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyInt64(CMDC_HEP_API_ObjectHandle_t object_handle,
                                         uint32_t property_id,
                                         uint32_t uiIndex,
                                         uint32_t *numElmts,
                                         xuint64_t *values)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Get_PropertyInt64");
#if 0
    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("HEP is not initialized"));
    }
    else if(CMDC_HEP_API_STATUS_OK != HEP_Response_Get_Property(object_handle,
                                                                 property_id,
                                                                 uiIndex,
                                                                 numElmts,
                                                                 values,
                                                                 CMDC_HEP_TYPE_INT64))
    {
        CMDC_HEP_LOG_ERROR(("Cmdc_Response_Get_Property::type-int64 : failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("HEP_Response_Get_Property::type-int64 for ObjHandle = Ox%x prop id = 0x%x successfully retrieved,numElmnts = %d", object_handle, property_id, *numElmts));
        status = CMDC_HEP_API_STATUS_OK;
    }
#endif
    CMDC_HEP_FN_EXIT(status);
    return status;
}
/** @endcond */



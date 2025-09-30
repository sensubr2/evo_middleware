/*
   Copyright (c) NDS Limited 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */


#ifndef _CMDC_API_UTIL_H
#define _CMDC_API_UTIL_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif


/**
  *@addtogroup  CMDC_Util_APIs
  *
  @par Overview
    All utility APIs exposed from CMDC
  *@{
*/

/*!
 * @brief
 * Type of Criteria
 * This can be extended with new type & corresponding structure - if any new criteria added to get particular type of objects in any object in the future.
 */
typedef enum cmdc_api_util_criteria_type
{
    CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION,     /*!< @brief set this when media of required resolution and type */
    CMDC_API_UTIL_CRITERIA_TYPE_LAST                            /*!< @brief Last value */
}CMDC_API_Util_Criteria_Type_t;

/*!
 * @brief
 * The values to Select the Media with required resolution and type.
 * The required resoultion is configured in the CMDC config file, Client can overide the configured values
 * by setting preferredHeight and preferredWidth to non-zero value.
 * the function will select the object in following steps
 *  a> If only a single object is present of the preferred type in the array then it shall be returned as the matched object.
 *  b> If only one object's resolution matches the required resolution it shall be returned.
 *  c> If multiple objects are matchinng the required resolution exactly, then requested number of matching objects
 *     matching shall be returned. if the number is less than the requested number of matching objects then
 *     actual number of matching objects are returned
 *  d> If there are no direct matches then the object with the next smallest resolution above
 *     the confgiured resolution shall be returned.
 *  e> if the above condition doesn't succeed then the next smallest resolution object below the required size
 *     shall be returned.
 *  f> If an object's resolution(if height and width are absent) cannot be determined it shall be ignored.
 *  g> if the client does not select the media resolution and
 *     the resolution is not present in config file too
 *     CMDC-C shall pick the first matching media object of the correct type

 * @Note: The resolution is compared with the height values only, if exact match is not found
          The comparison of width is also done for exact match if given width is a non zero value.
 */
typedef struct cmdc_api_util_select_media_by_resolution_criteria
{
    uint32_t preferredHeight;            /*!< @brief Preferred height, Need to set to zero if default value in CMDC configuration need to be used */
    uint32_t preferredWidth;             /*!< @brief Preferred width, Need to set to zero if default value in CMDC configuration need to be used */
    uint32_t preferredMediaType;         /*!< @brief Preferred media type, one of the values between #CMDC_API_PB_MEDIA_TYPE_UNDEF and #CMDC_API_PB_MEDIA_TYPE_LAST */
}CMDC_API_Util_Select_Media_By_Resolution_Criteria_t;


/*!
 * @brief
 * Collection of diffrent criteria set to select the required object
 */

typedef struct cmdc_api_util_criteria_info
{
    CMDC_API_Util_Criteria_Type_t criteria_type;                                           /*!< @brief refer #CMDC_API_Util_Criteria_Type_t */
    union
    {
        CMDC_API_Util_Select_Media_By_Resolution_Criteria_t media_selection_criteria;      /*!< @brief media selection criteria */
    }criteria_info;                                                                        /*!< @brief uni instance of union to hold diffrent criteria*/
}CMDC_API_Util_Criteria_Info_t;


/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns required object/s which match the set critera.
 *
 *
 * @param[in]
 * parentObj - The object which contains required object array
 *             eg: pass Content object to get suitable media object from media array under Content object.
 *
 * @param[in]
 * criteriaInfo - Set the applicable criteria for required functionality
 *
 * @param[in, out]
 * numOfMatchingObjects - In - Number of matching objects required.
 *                        Out - Number of objects matched actually or required number of matching objects.
 *
 * @param[out]
 * matchingObjectArr - Array of the matching objects, Client has to allocate the memory for required number of
 *                     matching object handles.
 *
 *
 * @retval CMDC_API_STATUS_INVALID_PARAMS - if any of the parms are NULL or zero except preferredHeight and preferredWidth.
 * @retval CMDC_API_STATUS_OK - if at least one media object is selected succesfully.
 * @retval CMDC_API_STATUS_FAILED - if none of media object matched the criteria and no object is returned.
 *
 */

SYSTEM_STATUS CMDC_API_Util_SelectObjectsByCriteria(CMDC_API_Object_Handle parentObj,
                                                    const CMDC_API_Util_Criteria_Info_t *criteriaInfo,
                                                    uint32_t *numOfMatchingObjects,
                                                    CMDC_API_Object_Handle *matchingObjectArr);
/** @endcond */

/** @cond PUBLIC_API */
/*!
* @brief
* It determines the entitlement status by looking for a matching offer ID in the entitled offer ID list 
* set by SPM through SetEntitledOfferIDList.Entitlement status will be returned as TRUE for the content, 
* if any of the offerID  matches for the content.  
* @Note: if the entitled offerID list has not been set by SPM, then CMDC-Client sets the 
* entitlement state to false.
*
* @param[in]
* contentObj - Content object handle whose entitlement status to be known.
* @param[out]
* entitlementStatus - Entitlement status of the content.
*
* @retval CMDC_API_STATUS_OK - if the list of entitlement status is determined successfully.
* @retval CMDC_API_STATUS_FAILED - if any internal CMDC function fails.
* @retval CMDC_API_STATUS_INVALID_PARAMETER - if any of the params are NULL or zero.
* @retval CMDC_API_UTIL_STATUS_ENTITLED_OFFERS_NOT_SET - if there is no list set by client.
* @retval CMDC_API_UTIL_STATUS_CONTENT_OFFERS_NOT_PRESENT - if CMDC-C has no content offers present.
*/

SYSTEM_STATUS CMDC_API_Util_GetContentEntitlementStatus(CMDC_API_Object_Handle contentObj,
                                                        CMDC_API_Boolean_Type_t *entitlementStatus);
/** @endcond */

/**
 *@}
 * End of group
*/

#ifdef __cplusplus
}
#endif


#endif

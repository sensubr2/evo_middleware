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
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <http_api.h>
#include <systemutil_thread.h>

#include "cmdc_api_pb.h"
#include "cmdc_common_struct_pb.h"
#include "cmdc_internal.h"
#include "cmdc_stringtoval.h"
#include "cmdc_request.h"
#include "cmdc_communication.h"
#include "cmdc_clientRegistration.h"

#include "cmdc_request.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_idman_pcm.h"
#include "cmdc_response_pb_buffer.h"
#include "cmdc_response_pb_helpers.h"
#include "cmdc_response_pb.h"
#include "cmdc_req_perf.h"
#include "cmdc_response_property.h"
#include "cmdc_api_util.h"

extern Cmdc_Default_Media_Resolution_t g_default_media_resolution[CMDC_API_PB_MEDIA_TYPE_LAST];

/*Helper Functions*/
static SYSTEM_STATUS CMDC_Select_Media_By_Resolution(CMDC_API_Object_Handle parentObj,
                                                const CMDC_API_Util_Criteria_Info_t *criteriaInfo,
                                                uint32_t *numOfMatchingObjects,
                                                CMDC_API_Object_Handle *matchingObjectArr);
static void CMDC_Get_Default_Resolution(uint32_t *prefHeight, uint32_t *prefWidth, uint32_t prefMediaType);
static SYSTEM_STATUS Cmdc_Get_Requested_ProperyId(CMDC_API_Object_Handle parentObj, uint32_t *propID);
static void Cmdc_Get_Preferred_Medias(const CMDC_API_Object_Handle *totalmediaObjects,
                                                uint32_t numObjects, uint32_t l_prefMediaType,
                                                uint32_t *numPrefMedias, CMDC_API_Object_Handle *prefMedias);

static SYSTEM_STATUS CMDC_GetContentEntitlementStatus(CMDC_API_Object_Handle contentObj,
                                                      CMDC_API_Boolean_Type_t *entitlementStatus);

static void Cmdc_Get_Preferred_Medias(const CMDC_API_Object_Handle *totalmediaObjects,
                                                uint32_t numObjects, uint32_t l_prefMediaType,
                                                uint32_t *numPrefMedias, CMDC_API_Object_Handle *prefMedias)
{
    uint32_t uiIndex = 0U;
    uint32_t uiMediaPropertyIndex = 0U;
    uint32_t numMediaTypeProperties = 1U;
    uint32_t actualMediaType = CMDC_API_PB_MEDIA_TYPE_UNDEF;

    CMDC_FN_ENTRY("Cmdc_Get_Preferred_Medias");

    *numPrefMedias = 0U;
    for(uiIndex = 0U; uiIndex < numObjects; uiIndex++)
    {
        if(CMDC_API_STATUS_OK != Cmdc_Response_Get_Property(totalmediaObjects[uiIndex],
                                                             CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
                                                             uiMediaPropertyIndex,
                                                             &numMediaTypeProperties,
                                                             &actualMediaType,
                                                             CMDC_TYPE_INT))
        {
            CMDC_LOG_ERROR(("Cmdc_Response_Get_Property::type-int failed for object %d", totalmediaObjects[uiIndex]));
        }
        else
        {
            if(actualMediaType == l_prefMediaType)
            {
                prefMedias[*numPrefMedias] = totalmediaObjects[uiIndex];
                (*numPrefMedias)++;
            }
        }
        numMediaTypeProperties = 1U;
        actualMediaType = CMDC_API_PB_MEDIA_TYPE_UNDEF;
    }

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
}

static void CMDC_Get_Default_Resolution(uint32_t *prefHeight, uint32_t *prefWidth, uint32_t prefMediaType)
{
    CMDC_FN_ENTRY("CMDC_Get_Default_Resolution");

    *prefHeight = g_default_media_resolution[prefMediaType].mediaHeight;
    *prefWidth = g_default_media_resolution[prefMediaType].mediaWidth;

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
}

static SYSTEM_STATUS Cmdc_Get_Requested_ProperyId(CMDC_API_Object_Handle parentObj, uint32_t *propID)
{
    CMDC_Response_Data_t    *pObjData       = NULL;
    CMDC_Response_Data_t    *pItearateData  = NULL;
    SYSTEM_STATUS           status          = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_Get_Requested_ProperyId");

    pObjData = (CMDC_Response_Data_t *)parentObj;

    if(pObjData)
    {
        for(pItearateData = pObjData->pNextObj; pItearateData; pItearateData = pItearateData->pNextObj)
        {
            if(pItearateData->actualObjId == CMDC_API_PROPERTY_MEDIA_OBJECT)
            {
                *propID = pItearateData->propId;
                status = CMDC_API_STATUS_OK;
                break;
            }
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Invalid Parameters passed"));
    }

    CMDC_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_Select_Media_By_Resolution(CMDC_API_Object_Handle parentObj,
                                                const CMDC_API_Util_Criteria_Info_t *criteriaInfo,
                                                uint32_t *numOfMatchingObjects,
                                                CMDC_API_Object_Handle *matchingObjectArr)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t preferredHeight = 0U, preferredWidth = 0U;
    uint32_t l_prefMediaType = CMDC_API_PB_MEDIA_TYPE_UNDEF;
    uint32_t uiIndex = 0U;
    uint32_t uiPropertyIndex = 0U;
    uint32_t mediaHeight = 0U, mediaWidth = 0U;
    uint32_t numProperties = 1U;
    uint32_t l_numMatchedObjects = 0U, numObjects = 0U, numPrefMedias = 0U;
    CMDC_API_Object_Handle *mediaObjectArr = NULL;
    CMDC_API_Object_Handle *tempMediaObjectArr = NULL;
    uint32_t smallestResolutionAboveConfig = 0U, smallestResolutionBelowConfig = 0U;
    CMDC_API_Object_Handle l_NextSmallestOjectabove = 0U, l_NextSmallestOjectbelow = 0U;
    uint32_t propID = 0U, l_numObjects = 0U;
    bool mediaWithResolution = false;

    CMDC_FN_ENTRY("CMDC_Select_Media_By_Resolution");

    preferredHeight = criteriaInfo->criteria_info.media_selection_criteria.preferredHeight;
    preferredWidth = criteriaInfo->criteria_info.media_selection_criteria.preferredWidth;
    l_prefMediaType = criteriaInfo->criteria_info.media_selection_criteria.preferredMediaType;
    l_numObjects = *numOfMatchingObjects;
    *numOfMatchingObjects = 0U;

    if(0U == preferredHeight)/*Checking Height value only as width is not compulsory currently*/
    {
        (void)CMDC_Get_Default_Resolution(&preferredHeight, &preferredWidth, l_prefMediaType);
    }

    if(CMDC_API_STATUS_OK != Cmdc_Get_Requested_ProperyId(parentObj, &propID))
    {
        CMDC_LOG_ERROR(("Cmdc_Get_Requested_ProperyId Failed, for object %d", parentObj));
    }
    else if(CMDC_API_STATUS_OK != Cmdc_Response_Get_PropertyCount(parentObj, propID, &numObjects))
    {
        CMDC_LOG_ERROR(("Cmdc_Response_Get_PropertyCount Failed, for object %d", parentObj));
    }
    else if(0U == numObjects)
    {
        CMDC_LOG_ERROR(("No Media Objects are present"));
    }
    else if(NULL == (mediaObjectArr = (CMDC_API_Object_Handle *)CMDC_MALLOC(numObjects * sizeof(CMDC_API_Object_Handle))))
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
    }
    else if(Cmdc_Response_Get_PropertyObject(parentObj, propID, uiIndex, &numObjects, mediaObjectArr) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_Response_Get_PropertyObject failed, for object %d", parentObj));
    }
    else
    {
        if(NULL == (tempMediaObjectArr = (CMDC_API_Object_Handle *)CMDC_MALLOC(numObjects * sizeof(CMDC_API_Object_Handle))))
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
        }
        else
        {
            (void)memset(tempMediaObjectArr, 0U, numObjects);
            (void)Cmdc_Get_Preferred_Medias(mediaObjectArr, numObjects, l_prefMediaType, &numPrefMedias, tempMediaObjectArr);
        }

        if(0U == numPrefMedias)
        {
            CMDC_LOG_ERROR(("No Preferred Media Object is present"));
            l_numMatchedObjects = 0U;
        }
        else
        {
            /*a> If only a single object is present of the preferred type in the array
            then it shall be returned as the matched object.
            g> If the client does not select the media resolution and
            the resolution is not present in config file too
            CMDC-C shall pick the first matching media object of the correct type*/
            if((1U == numPrefMedias) || (0U == preferredHeight))
            {
                matchingObjectArr[0U] = tempMediaObjectArr[0U];
                l_numMatchedObjects = 1U;
            }
            else
            {
                /*b> If only one object's resolution matches the required resolution it shall be returned.
                  c> If multiple objects are matchinng the required resolution exactly,
                    then requested number of matching objects matching shall be returned.
                    if the number is less than the requested number of matching objects then
                    actual number of matching objects are returned
                    */
                for(uiIndex = 0U; (uiIndex < numPrefMedias) && (l_numMatchedObjects < l_numObjects); uiIndex++)
                {
                    /* f> If an object's resolution(if height and width are absent) cannot be determined
                        it shall be ignored.*/
                    numProperties = 1U;
                    if(CMDC_API_STATUS_OK != Cmdc_Response_Get_Property(tempMediaObjectArr[uiIndex],
                                                                             CMDC_API_PROPERTY_MEDIA_I_HEIGHT,
                                                                             uiPropertyIndex,
                                                                             &numProperties,
                                                                             &mediaHeight,
                                                                             CMDC_TYPE_INT))
                    {
                        CMDC_LOG_ERROR(("Cmdc_Response_Get_Property::type-int failed for object %d", mediaObjectArr[uiIndex]));
                    }
                    else
                    {
                        mediaWithResolution = true;
                        if(mediaHeight == preferredHeight)
                        {
                            /*if the width value is also present(Non-Zero), then comparing with width too*/
                            if(0U != preferredWidth)
                            {
                                numProperties = 1U;
                                if(CMDC_API_STATUS_OK != Cmdc_Response_Get_Property(tempMediaObjectArr[uiIndex],
                                                                                     CMDC_API_PROPERTY_MEDIA_I_WIDTH,
                                                                                     uiPropertyIndex,
                                                                                     &numProperties,
                                                                                     &mediaWidth,
                                                                                     CMDC_TYPE_INT))
                                {
                                    CMDC_LOG_ERROR(("Cmdc_Response_Get_Property::type-int failed for object %d", mediaObjectArr[uiIndex]));
                                }
                                else if(preferredWidth == mediaWidth)
                                {
                                    matchingObjectArr[l_numMatchedObjects] = tempMediaObjectArr[uiIndex];
                                    l_numMatchedObjects++;
                                    CMDC_LOG_INFO(("Media with matched resolution found"));
                                }
                                else
                                {
                                    CMDC_LOG_INFO(("This Media is Not an Exact preferred, but height matches"));
                                    l_NextSmallestOjectabove = tempMediaObjectArr[uiIndex];
                                    smallestResolutionAboveConfig = mediaHeight;
                                }
                            }
                            else
                            {
                                matchingObjectArr[l_numMatchedObjects] = tempMediaObjectArr[uiIndex];
                                l_numMatchedObjects++;
                                CMDC_LOG_INFO(("Media with matched resolution found"));
                            }
                        }
                        else if(mediaHeight > preferredHeight)
                        {
                            /*Finding Out the Next smallest Resolution above the configured resolution*/
                            if((mediaHeight < smallestResolutionAboveConfig) || (0U == smallestResolutionAboveConfig))
                            {
                                l_NextSmallestOjectabove = tempMediaObjectArr[uiIndex];
                                smallestResolutionAboveConfig = mediaHeight;
                            }
                        }
                        else/*Finding Out the Next smallest Resolution below the configured resolution*/
                        {
                            if((mediaHeight > smallestResolutionBelowConfig) || (0U == smallestResolutionBelowConfig))
                            {
                                l_NextSmallestOjectbelow = tempMediaObjectArr[uiIndex];
                                smallestResolutionBelowConfig = mediaHeight;
                            }
                        }
                    }
                }
            }

            if(0U == l_numMatchedObjects)
            {
                /* If the resolution can't be determined from the response, and the medias are present
                then the first media object of preferred type will be given */
                if((true != mediaWithResolution) && (0U != numPrefMedias))
                {
                    *numOfMatchingObjects = 1U;
                    matchingObjectArr[0U] = tempMediaObjectArr[0U];
                    status = CMDC_API_STATUS_OK;
                }
                /* d> If there are no direct matches
                   then the object with the next smallest resolution above
                   the configured resolution shall be returned.*/
                else if(0U != smallestResolutionAboveConfig)
                {
                    *numOfMatchingObjects = 1U;
                    matchingObjectArr[0U] = l_NextSmallestOjectabove;
                    status = CMDC_API_STATUS_OK;
                }
                /* e> if the above condition doesn't succeed
                then the next smallest resolution object below the required size shall be returned.*/
                else if(0U != smallestResolutionBelowConfig)
                {
                    *numOfMatchingObjects = 1U;
                    matchingObjectArr[0U] = l_NextSmallestOjectbelow;
                    status = CMDC_API_STATUS_OK;
                }
                else
                {
                    CMDC_LOG_ERROR(("NO media of preferred media type is present"));
                }
            }
            else
            {
                *numOfMatchingObjects = l_numMatchedObjects;
                status = CMDC_API_STATUS_OK;
            }
        }
    }

    if(NULL != mediaObjectArr)
    {
        CMDC_FREE(mediaObjectArr);
        mediaObjectArr = NULL;
    }
    if(NULL != tempMediaObjectArr)
    {
        CMDC_FREE(tempMediaObjectArr);
        tempMediaObjectArr = NULL;
    }

    CMDC_FN_EXIT(status);
    return status;
}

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
 * @retval CMDC_API_STATUS_INVALID_PARAMS - if any of the parms are NULL or zero except prefferedHeight and prefferedWidth.
 * @retval CMDC_API_STATUS_OK - if at least one media object is selected succesfully.
 * @retval CMDC_API_STATUS_FAILED - if none of media object matched the criteria and no object is returned.
 *
 */

SYSTEM_STATUS CMDC_API_Util_SelectObjectsByCriteria(CMDC_API_Object_Handle parentObj,
                                                    const CMDC_API_Util_Criteria_Info_t *criteriaInfo,
                                                    uint32_t *numOfMatchingObjects,
                                                    CMDC_API_Object_Handle *matchingObjectArr)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t criteriaType = 0U;

    CMDC_FN_ENTRY("CMDC_API_Util_SelectObjectsByCriteria");

    if(NULL == numOfMatchingObjects)
    {
        CMDC_LOG_ERROR(("numOfMatchingObjects is NULL"));
    }
    else if ((0U == parentObj) || (NULL == criteriaInfo) || (NULL == matchingObjectArr))
    {
        *numOfMatchingObjects = 0U;
        CMDC_LOG_ERROR(("Invalid parameters passed"));
    }
    else if (0U == *numOfMatchingObjects)
    {
        CMDC_LOG_ERROR(("numOfMatchingObjects required are given zero"));
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        *numOfMatchingObjects = 0U;
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {
        criteriaType = (uint32_t)criteriaInfo->criteria_type;
        switch(criteriaType)
        {
            case CMDC_API_UTIL_CRITERIA_TYPE_SELECT_MEDIA_BY_RESOLUTION:
            if((CMDC_API_PB_MEDIA_TYPE_UNDEF == (criteriaInfo->criteria_info).media_selection_criteria.preferredMediaType)
                || (CMDC_API_PB_MEDIA_TYPE_LAST <= (criteriaInfo->criteria_info).media_selection_criteria.preferredMediaType))
            {
                *numOfMatchingObjects = 0U;
                CMDC_LOG_ERROR(("Invalid parameters passed"));
            }
            else
            {
                status = CMDC_Select_Media_By_Resolution(parentObj, criteriaInfo, numOfMatchingObjects,
                                                            matchingObjectArr);
            }
            break;

            default:
            *numOfMatchingObjects = 0U;
            break;
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_GetContentEntitlementStatus(CMDC_API_Object_Handle contentObj,
                                                      CMDC_API_Boolean_Type_t *entitlementStatus)
{
    uint32_t numOfferIds = 0U;
    uint32_t *offerIdList = NULL;
    uint32_t offerListIndex = 0U;
    uint32_t entitledListIndex = 0U;
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    cmdc_entitledOfferListStruct entitledOfferList = {0,NULL};

    CMDC_FN_ENTRY("CMDC_GetContentEntitlementStatus");

    /*By default setting the value of entitlement state as false.*/
    *entitlementStatus = CMDC_API_BOOLEAN_FALSE;

    if ( CMDC_API_STATUS_OK != Cmdc_Response_Get_PropertyCount( contentObj, 
                                                                CMDC_API_PROPERTY_CONTENT_I_OFFER_IDS,
                                                                &numOfferIds) )
    {
        CMDC_LOG_ERROR(("Cmdc_Response_Get_PropertyCount Failed, for object %d", contentObj));
    }
    else if (0U == numOfferIds)
    {
        CMDC_LOG_INFO(("No offer ids are present"));

        /*Since there are no offers so there is no entitlement control and so status should be entitled.*/
        *entitlementStatus = CMDC_API_BOOLEAN_TRUE;

        status = CMDC_API_UTIL_STATUS_CONTENT_OFFERS_NOT_PRESENT;
    }
    else if (NULL == (offerIdList = (CMDC_API_Object_Handle *)CMDC_MALLOC(numOfferIds * sizeof(uint32_t))))
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
    }
    else if (CMDC_API_STATUS_OK != Cmdc_Response_Get_Property( contentObj,
                                                               CMDC_API_PROPERTY_CONTENT_I_OFFER_IDS,
                                                               0U,
                                                               &numOfferIds,
                                                               offerIdList,
                                                               CMDC_TYPE_INT))
    {
        CMDC_LOG_ERROR(("Cmdc_Response_Get_Property Failed"));
    }
    else if ( CMDC_API_STATUS_OK != (status = CMDC_GetOfferIdList(&entitledOfferList) ) )
    {
        CMDC_LOG_ERROR(("CMDC_GetOfferIdList Failed"));
    }
    else
    {
        for(offerListIndex = 0U; offerListIndex < numOfferIds; offerListIndex++)
        {
            for(entitledListIndex = 0U;entitledListIndex < entitledOfferList.num_offer_ids;entitledListIndex++)
            {
                if(entitledOfferList.entitled_offer_list[entitledListIndex] == offerIdList[offerListIndex])
                {
                    *entitlementStatus = CMDC_API_BOOLEAN_TRUE;
                    offerListIndex = numOfferIds;/*To break out of outer loop*/
                    break;
                }
            }
        }

        status = CMDC_API_STATUS_OK;
    }

    if(NULL != entitledOfferList.entitled_offer_list)
    {
        CMDC_FREE(entitledOfferList.entitled_offer_list);
    }
    
    if(NULL != offerIdList)
    {
        CMDC_FREE(offerIdList);
    }

    CMDC_LOG_INFO(("The entitlement status is %d",*entitlementStatus));

    CMDC_FN_EXIT(status);
    return status;

}

/** @cond PUBLIC_API */
/*!
* @brief
* It determines the entitlement status by looking for a matching offer ID in the entitled offer ID list 
* set by SPM through SetEntitledOfferIDList 
* @Note: if the entitled offerID list has not been set by SPM, then CMDC-Client sets the 
* entitlement state to false.
* Also if there is no offer id present in CMDC content then CMDC-Client sets entitlement state
* as true.
*
* @param[in]
* contentObj - Content object handle whose entitlement status to be known.
*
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
                                                        CMDC_API_Boolean_Type_t *entitlementStatus)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Util_GetContentEntitlementStatus");

    if((NULL == entitlementStatus) || (0U == contentObj))
    {
        status = CMDC_API_STATUS_INVALID_PARAMETER;

        CMDC_LOG_ERROR(("Invalid parameters passed"));
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {
        status = CMDC_GetContentEntitlementStatus(contentObj,entitlementStatus);
    }

    CMDC_FN_EXIT(status);
    return status;

}

/** @endcond */


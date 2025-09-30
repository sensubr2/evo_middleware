#include "cmdc_api.h"
#include "cmdc_cache.h"
#include "cmdc_internal.h"
#include "cmdc_response.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "string.h"

#define CMDC_MAX_CACHE_LIST_SIZE            100U

typedef struct 
{
    CMDC_API_Response_t             *response;
    CMDC_API_Boolean_Type_t         defaultFilter;
    uint8_t                         *lRequestURL;
    SYSTEMLOCATOR_Handle            parentClassificationId; /* parentClassificationId is used to identify empty lists */
}Cache_Node_Element_t;


extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;
extern SYSTEMUTIL_CTX_Context       cmdcSysUtilCtx;

static SYSTEMUTIL_DLIST_List_t      cacheList;


static SYSTEM_STATUS Cmdc_CacheAddClassificationHierarchyResponse(uint32_t num_hierarchy_classification, CMDC_API_Expanded_Classification_t *hierarchy_classification, CMDC_API_Boolean_Type_t defaultFilter, uint8_t *lRequestURL, SYSTEMLOCATOR_Handle parentClassificationId);
static int32_t Cmdc_CompareParentClassificationId(const void *node, const void * value);
static int32_t Cmdc_CompareRequestURL(const void *node, const void * value);
void Cmdc_GetNumDefaultClassification(CMDC_API_Classification_Hierarchy_Response_t *classificationHierarchyResponse, uint32_t *numDefaultClassification);

SYSTEM_STATUS Cmdc_CacheInit(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_CacheInit");

    if (Cmdc_ListCreate(&cacheList, CMDC_MAX_CACHE_LIST_SIZE) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Cache successfully created"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_CacheTerm(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_CacheTerm");

    if (Cmdc_ListDestroy(cacheList) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListDestroy failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Cache successfully destroyed"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_CacheAdd(CMDC_API_Response_t *response, Cmdc_ClientRequest_t *request, uint8_t *lRequestURL)
{
    SYSTEM_STATUS                                           lStatus = CMDC_API_STATUS_OK;
    CMDC_API_Classification_Hierarchy_Response_t    *lClassificationHierarchyResponse = NULL;
    uint32_t                                                        lIndex = 0U;

    CMDC_FN_ENTRY("Cmdc_CacheAdd");

    /* Add Classification hierarchy response to cache */
    if ((CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == response->responseType) &&
        (request->expanded > 0))
    {
        lClassificationHierarchyResponse = &response->response_tag.classification_hierarchy_response;

        /* Add the children(1st level) to the cache
         * It is first level hierarchy, so the parent classification is null
         */
        CMDC_LOG_INFO(("Adding children"));
        if (Cmdc_CacheAddClassificationHierarchyResponse(lClassificationHierarchyResponse->number_of_hierarchy_classification, 
                                                        lClassificationHierarchyResponse->hierarchy_classification,
                                                        request->defaultFilter,
                                                        lRequestURL,
                                                        SYSTEMLOCATOR_NULL_HANDLE) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_CacheAddClassificationHierarchyResponse failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            /* Add the grand-children(2nd level) one by one to the cache */
            for (lIndex = 0U; lIndex < lClassificationHierarchyResponse->number_of_hierarchy_classification; lIndex++)
            {
                /* Add list whatever the number of elements. Empty list can be added to cache. 
                 * List will be identified by their parent classification.
                 */
                CMDC_LOG_INFO(("Adding grand-children of child[%d]", lIndex));
                if (Cmdc_CacheAddClassificationHierarchyResponse(lClassificationHierarchyResponse->hierarchy_classification[lIndex].num_of_expanded_classifications, 
                                                            lClassificationHierarchyResponse->hierarchy_classification[lIndex].expanded_classifications,
                                                            request->defaultFilter,
                                                            lRequestURL,
                                                            lClassificationHierarchyResponse->hierarchy_classification[lIndex].classification.id) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_CacheAddClassificationHierarchyResponse failed for [%d]", lIndex));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_CacheAddClassificationHierarchyResponse(uint32_t num_hierarchy_classification, CMDC_API_Expanded_Classification_t *hierarchy_classification, CMDC_API_Boolean_Type_t defaultFilter, uint8_t *lRequestURL, SYSTEMLOCATOR_Handle parentClassificationId)
{
    SYSTEM_STATUS                                           status = CMDC_API_STATUS_FAILED;
    bool                                                              listFull            = false;
    uint32_t                                                        lIndex1 = 0U, lIndex2 = 0U;
    SYSTEMUTIL_DLIST_ListNode_t                         node                = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    Cache_Node_Element_t                                *lNodeElement = NULL;
    CMDC_API_Response_t                                     *lResponse = NULL;
    CMDC_API_Classification_Hierarchy_Response_t    *lClassificationHierarchyResponse = NULL;

    CMDC_FN_ENTRY("Cmdc_CacheAddClassificationHierarchyResponse");

    if (SYSTEMUTIL_DLIST_IsFull(cacheList, &listFull) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull failed"));
    }
    else
    {
        if (listFull == true)
        {
            CMDC_LOG_ERROR(("Cache is full"));
        }
        else
        {
            lResponse = (CMDC_API_Response_t *)CMDC_MALLOC(sizeof(CMDC_API_Response_t));
            if (NULL == lResponse)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
            else if ((lNodeElement = (Cache_Node_Element_t*)CMDC_MALLOC(sizeof(Cache_Node_Element_t))) == NULL)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                CMDC_FREE(lResponse);
                lResponse = NULL;
            }
            else if ((lNodeElement->lRequestURL = (uint8_t*)CMDC_MALLOC(CMDC_MAX_URL_LEN)) == NULL)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                CMDC_FREE(lResponse);
                CMDC_FREE(lNodeElement);
                lResponse = NULL;
            }
            else
            {
                lNodeElement->response = lResponse;
                lNodeElement->defaultFilter = defaultFilter;
                (void)memcpy(lNodeElement->lRequestURL,lRequestURL,1024);
                /* Copy parentClassificationId */
                if (parentClassificationId != SYSTEMLOCATOR_NULL_HANDLE)
                {
                    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Clone(parentClassificationId, 
                                    &lNodeElement->parentClassificationId))
                    {
                        CMDC_LOG_WARN(("SYSTEMLOCATOR_Clone failed"));
                    }
                }


                (void)memset(lResponse, 0, sizeof(CMDC_API_Response_t));
                lResponse->total = num_hierarchy_classification;
                lResponse->responseType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;

                lClassificationHierarchyResponse = &lResponse->response_tag.classification_hierarchy_response;

                lClassificationHierarchyResponse->number_of_hierarchy_classification = num_hierarchy_classification;
                lClassificationHierarchyResponse->hierarchy_classification = (CMDC_API_Expanded_Classification_t *)CMDC_MALLOC(num_hierarchy_classification * sizeof(CMDC_API_Expanded_Classification_t));
                CMDC_LOG_INFO(("No of Hierarchy Classification = %d", num_hierarchy_classification));

                if (NULL != lClassificationHierarchyResponse->hierarchy_classification)
                {
                    for (lIndex1 = 0U; lIndex1 < num_hierarchy_classification; lIndex1++)
                    {
                        CMDC_LOG_INFO(("lIndex1 = %d", lIndex1));
                        /* Init the members */
                        lClassificationHierarchyResponse->hierarchy_classification[lIndex1].num_of_expanded_classifications = 0U;
                        lClassificationHierarchyResponse->hierarchy_classification[lIndex1].expanded_classifications = NULL;

                        /* Copy the direct values */
                        memcpy(&lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification, 
                                        &hierarchy_classification[lIndex1].classification,
                                        sizeof(CMDC_API_Classification_t));

                        /* Copy id */
                        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Clone(hierarchy_classification[lIndex1].classification.id,
                                                            &lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.id))
                        {
                            CMDC_LOG_WARN(("SYSTEMLOCATOR_Clone failed"));
                        }

                        /* Copy filters */
                        if (hierarchy_classification[lIndex1].classification.num_of_filters > 0U)
                        {
                            CMDC_LOG_INFO(("num_of_filters = %d", hierarchy_classification[lIndex1].classification.num_of_filters));
                            lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.filters = (CMDC_API_Classification_Filter_t *)CMDC_MALLOC(hierarchy_classification[lIndex1].classification.num_of_filters * sizeof(CMDC_API_Classification_Filter_t));
                            if (NULL == lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.filters)
                            {
                                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                            }
                            else
                            {
                                for(lIndex2 = 0U; lIndex2 < hierarchy_classification[lIndex1].classification.num_of_filters; lIndex2++)
                                {
                                    /* Copy the direct values - queryParameter */
                                    memcpy(&lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.filters[lIndex2], 
                                    &hierarchy_classification[lIndex1].classification.filters[lIndex2],
                                    sizeof(CMDC_API_Classification_Filter_t));

                                    /*Copy displayName */
                                    if (hierarchy_classification[lIndex1].classification.filters[lIndex2].displayName != SYSTEMSTRING_NULL_HANDLE)
                                    {
                                        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Clone(hierarchy_classification[lIndex1].classification.filters[lIndex2].displayName, 
                                                &lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.filters[lIndex2].displayName))
                                        {
                                            CMDC_LOG_WARN(("SYSTEMSTRING_Clone failed"));
                                        }
                                    }
                                }
                            }
                        }

                        /* Copy name */
                        if (hierarchy_classification[lIndex1].classification.name != SYSTEMSTRING_NULL_HANDLE)
                        {
                            if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Clone(hierarchy_classification[lIndex1].classification.name, 
                                    &lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.name))
                            {
                                CMDC_LOG_WARN(("SYSTEMSTRING_Clone failed"));
                            }
                        }

                        /* Copy barkerChannelList */
                        if (hierarchy_classification[lIndex1].classification.num_of_barker_channels > 0U)
                        {
                            lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.barkerChannelList = (SYSTEMLOCATOR_Handle *)CMDC_MALLOC(hierarchy_classification[lIndex1].classification.num_of_barker_channels * sizeof(SYSTEMLOCATOR_Handle));
                            if (NULL == lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.barkerChannelList)
                            {
                                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                            }
                            else
                            {
                                for(lIndex2 = 0U; lIndex2 < hierarchy_classification[lIndex1].classification.num_of_barker_channels; lIndex2++)
                                {
                                    if (hierarchy_classification[lIndex1].classification.barkerChannelList[lIndex2] != SYSTEMLOCATOR_NULL_HANDLE)
                                    {
                                        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Clone(hierarchy_classification[lIndex1].classification.barkerChannelList[lIndex2], 
                                                &lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.barkerChannelList[lIndex2]))
                                        {
                                            CMDC_LOG_WARN(("SYSTEMLOCATOR_Clone failed"));
                                        }
                                    }
                                }
                            }
                        }

                        /* Copy description */
                        if (hierarchy_classification[lIndex1].classification.description != SYSTEMSTRING_NULL_HANDLE)
                        {
                            if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Clone(hierarchy_classification[lIndex1].classification.description, 
                                    &lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.description))
                            {
                                CMDC_LOG_WARN(("SYSTEMSTRING_Clone failed"));
                            }
                        }

                        /* Copy parentClassificationId */
                        if (hierarchy_classification[lIndex1].classification.parentClassificationId != SYSTEMLOCATOR_NULL_HANDLE)
                        {
                            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Clone(hierarchy_classification[lIndex1].classification.parentClassificationId, 
                                    &lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.parentClassificationId))
                            {
                                CMDC_LOG_WARN(("SYSTEMLOCATOR_Clone failed"));
                            }
                        }

                        /* Copy media */
                        if (hierarchy_classification[lIndex1].classification.num_of_media > 0U)
                        {
                            lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.media = (CMDC_API_Media_t *)CMDC_MALLOC(hierarchy_classification[lIndex1].classification.num_of_media * sizeof(CMDC_API_Media_t));
                            if (NULL == lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.media)
                            {
                                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                            }
                            else
                            {
                                for(lIndex2 = 0U; lIndex2 < hierarchy_classification[lIndex1].classification.num_of_media; lIndex2++)
                                {
                                    /* Copy the direct values - mediaType */
                                    memcpy(&lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.media[lIndex2], 
                                    &hierarchy_classification[lIndex1].classification.media[lIndex2],
                                    sizeof(CMDC_API_Media_t));

                                    /* Copy mediaUri */
                                    if (hierarchy_classification[lIndex1].classification.media[lIndex2].mediaUri != SYSTEMSTRING_NULL_HANDLE)
                                    {
                                        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Clone(hierarchy_classification[lIndex1].classification.media[lIndex2].mediaUri, 
                                                &lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.media[lIndex2].mediaUri))
                                        {
                                            CMDC_LOG_WARN(("SYSTEMSTRING_Clone failed"));
                                        }
                                    }

                                    /* Copy trailer */
                                    if (hierarchy_classification[lIndex1].classification.media[lIndex2].trailer != SYSTEMLOCATOR_NULL_HANDLE)
                                    {
                                        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Clone(hierarchy_classification[lIndex1].classification.media[lIndex2].trailer, 
                                                &lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.media[lIndex2].trailer))
                                        {
                                            CMDC_LOG_WARN(("SYSTEMLOCATOR_Clone failed"));
                                        }
                                    }

                                    /* Copy promoText */
                                    if (hierarchy_classification[lIndex1].classification.media[lIndex2].promoText != SYSTEMSTRING_NULL_HANDLE)
                                    {
                                        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Clone(hierarchy_classification[lIndex1].classification.media[lIndex2].promoText, 
                                                &lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.media[lIndex2].promoText))
                                        {
                                            CMDC_LOG_WARN(("SYSTEMSTRING_Clone failed"));
                                        }
                                    }

                                    /* Copy mimeType */
                                    if (hierarchy_classification[lIndex1].classification.media[lIndex2].mimeType != SYSTEMSTRING_NULL_HANDLE)
                                    {
                                        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Clone(hierarchy_classification[lIndex1].classification.media[lIndex2].mimeType, 
                                                &lClassificationHierarchyResponse->hierarchy_classification[lIndex1].classification.media[lIndex2].mimeType))
                                        {
                                            CMDC_LOG_WARN(("SYSTEMSTRING_Clone failed"));
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                /* nodes without hierarchy classification elements can be added to the cache.
                 * They will be added as empty list. 
                 * When parsing cache, CMDC will know that this classification has no children. CMDC won't need to ask CMDC-S.
                 */

                /* Add the Classification Hierarchy to the list */
                if (SYSTEMUTIL_DLIST_NodeCreate(&node, cmdcSysUtilCtx, lNodeElement) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));

                    /* Free the Classification Hierarchy Response */
                    CMDC_FreeResponse(lResponse);
                    CMDC_FREE(lResponse);
                    lResponse = NULL;
                    SYSTEMLOCATOR_Delete(lNodeElement->parentClassificationId);
                    CMDC_FREE(lNodeElement->lRequestURL);
                    CMDC_FREE(lNodeElement);
                    lNodeElement = NULL;

                }
                else if (SYSTEMUTIL_DLIST_Append(cacheList, node) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));

                    /* Free the Classification Hierarchy Response */
                    CMDC_FreeResponse(lResponse);
                    CMDC_FREE(lResponse);
                    lResponse = NULL;
                    SYSTEMLOCATOR_Delete(lNodeElement->parentClassificationId);
                    CMDC_FREE(lNodeElement->lRequestURL);
                    CMDC_FREE(lNodeElement);
                    lNodeElement = NULL;
                    (void)SYSTEMUTIL_DLIST_NodeDestroy(node);
                }
                else
                {
                    CMDC_LOG_INFO(("Classification Hierarchy response 0x%x added to cache", lResponse));
                    status = CMDC_API_STATUS_OK;
                }
            }
        }    
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_CacheClear(void)
{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t     lNode, lTemp;
    CMDC_API_Response_t                 *lResponse = NULL;
    Cache_Node_Element_t                                *lNodeElement = NULL;

    CMDC_FN_ENTRY("Cmdc_CacheClear");

    lNode = SYSTEMUTIL_DLIST_First(cacheList);
    while(lNode != NULL)
    {
        lTemp = lNode;
        lNode = SYSTEMUTIL_DLIST_Next(cacheList, lTemp);

        if((lNodeElement = (Cache_Node_Element_t *)SYSTEMUTIL_DLIST_NodeGet(lTemp)) == NULL)
        {
            CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeGet returned NULL"));
        }
        else
        {
            lResponse = lNodeElement->response;

            if(NULL != lResponse)
            {
                /* Free the Response */
                CMDC_LOG_INFO(("Removing the response 0x%x from cache", lResponse));
                CMDC_FreeResponse(lResponse);
                CMDC_FREE(lResponse);
                lResponse = NULL;
            }
            if (lNodeElement->parentClassificationId != SYSTEMLOCATOR_NULL_HANDLE)
            {
                SYSTEMLOCATOR_Delete(lNodeElement->parentClassificationId);
            }
            CMDC_FREE(lNodeElement->lRequestURL);
            CMDC_FREE(lNodeElement);
            lNodeElement = NULL;
        }

        if (SYSTEMUTIL_DLIST_Remove(cacheList, lTemp) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
        }

        if (SYSTEMUTIL_DLIST_NodeDestroy(lTemp) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_CacheSearch(SYSTEMLOCATOR_Handle parentClassificationId, CMDC_API_Response_t **response, CMDC_API_Boolean_Type_t *defaultFilter)
{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    Cache_Node_Element_t                *lNodeElement = NULL;

    CMDC_FN_ENTRY("Cmdc_CacheSearch");

    if ((lNode = SYSTEMUTIL_DLIST_Find(cacheList, (void *)&parentClassificationId, Cmdc_CompareParentClassificationId))
            == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
        if ((lNodeElement = (Cache_Node_Element_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            CMDC_LOG_INFO(("Response found in cache; 0x%x", lNodeElement->response));
            *response = lNodeElement->response;
            *defaultFilter = lNodeElement->defaultFilter;
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_CacheSearchByRequestURL(uint8_t *lRequestURL, CMDC_API_Response_t **response, CMDC_API_Boolean_Type_t *defaultFilter)

{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    Cache_Node_Element_t                *lNodeElement = NULL;

    CMDC_FN_ENTRY("Cmdc_CacheSearchByRequestURL");

    if ((lNode = SYSTEMUTIL_DLIST_Find(cacheList, (void *)lRequestURL, Cmdc_CompareRequestURL))
            == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
        if ((lNodeElement = (Cache_Node_Element_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            CMDC_LOG_INFO(("Response found in cache; 0x%x", lNodeElement->response));
            *response = lNodeElement->response;
            *defaultFilter = lNodeElement->defaultFilter;
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static int32_t Cmdc_CompareRequestURL(const void *node, const void * value)
{
    int32_t                            returnVal = 0;
    uint8_t                   *lRequestURL = NULL;
    Cache_Node_Element_t      *lNodeElement = NULL;

    CMDC_FN_ENTRY("Cmdc_CompareRequestURL");

    lNodeElement = (Cache_Node_Element_t*)node;
    lRequestURL = (uint8_t*)value;

    if (strncmp((char*)lNodeElement->lRequestURL,(char*)lRequestURL,CMDC_MAX_URL_LEN) != 0)
    {
        returnVal = 1;
    }

    CMDC_FN_EXIT(returnVal);
    return returnVal;
}

static int32_t Cmdc_CompareParentClassificationId(const void *node, const void * value)
{
    int32_t                            returnVal = 1;
    SYSTEMLOCATOR_Handle    *lParentClassificationId = NULL;
    CMDC_API_Response_t       *lResponse = NULL;
    Cache_Node_Element_t      *lNodeElement = NULL;
    bool                                lIsEqual = false;
    SYSTEMLOCATOR_Handle      parentClassificationIdOfElement;

    CMDC_FN_ENTRY("Cmdc_CompareParentClassificationId");

    lNodeElement = (Cache_Node_Element_t*)node;
    lResponse = lNodeElement->response;
    lParentClassificationId = (SYSTEMLOCATOR_Handle *)value;

    /* Check if the list is empty. If it is empty, it is identified by its parent classification id */
    if(( lResponse->response_tag.classification_hierarchy_response.hierarchy_classification != NULL)
        && (&(lResponse->response_tag.classification_hierarchy_response.hierarchy_classification->classification) !=NULL)  
        && (lResponse->response_tag.classification_hierarchy_response.hierarchy_classification->classification.parentClassificationId != NULL))
    {
        parentClassificationIdOfElement = lResponse->response_tag.classification_hierarchy_response.hierarchy_classification->classification.parentClassificationId;
    }
    else
    {
        parentClassificationIdOfElement = lNodeElement->parentClassificationId;
    }

    if((&parentClassificationIdOfElement!=NULL)&&(lParentClassificationId!=NULL)) // Security check to avoid crash if data is not valid
    {
        if (SYSTEMLOCATOR_Compare(parentClassificationIdOfElement,*lParentClassificationId, &lIsEqual) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_Compare failed"));
        }
        else
        {
            if (lIsEqual == true)
            {
                CMDC_LOG_INFO(("Matching parentClassificationId: nodeParentClassificationId = 0x%x, parentClassificationId = 0x%x", 
                               parentClassificationIdOfElement, 
                               *lParentClassificationId));
                returnVal = 0;
            }
            else
            {
                CMDC_LOG_INFO(("ParentClassificationIds not matching: nodeParentClassificationId = 0x%x, parentClassificationId = 0x%x", 
                               parentClassificationIdOfElement, 
                               *lParentClassificationId));
            }
        }
    }

    CMDC_FN_EXIT(returnVal);
    return returnVal;
}

SYSTEM_STATUS Cmdc_CacheClassificationHierarchyDefaultFilter(CMDC_API_Response_t **response)
{
    SYSTEM_STATUS                                           lStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Expanded_Classification_t                  *lHierarchyClassification = NULL;
    CMDC_API_Response_t                                     *lResponse  = NULL;
    CMDC_API_Response_t                                     *lSrcResponse  = (CMDC_API_Response_t *) *response;
    uint32_t                                                        lIndex = 0U, lTotalHierarchyClassifications = 0U;
    CMDC_API_Classification_Hierarchy_Response_t    *lClassificationHierarchyResponse = NULL;
    uint32_t                                                        lNumDefaultClassifications = 0U, lCopyOffset = 0U;

    CMDC_FN_ENTRY("Cmdc_CacheClassificationHierarchyDefaultFilter");

    /* Get the number of classification of type default or barker */
    lClassificationHierarchyResponse = &lSrcResponse->response_tag.classification_hierarchy_response;
    Cmdc_GetNumDefaultClassification(lClassificationHierarchyResponse, &lNumDefaultClassifications);

    lResponse = (CMDC_API_Response_t *)CMDC_MALLOC(sizeof(CMDC_API_Response_t));
    if (NULL == lResponse)
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
    }
    else
    {
        (void)memset(lResponse, 0, sizeof(CMDC_API_Response_t));
        lResponse->total = lNumDefaultClassifications;
        lResponse->responseType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;

        if (lNumDefaultClassifications > 0U)
        {
            lClassificationHierarchyResponse = &lResponse->response_tag.classification_hierarchy_response;

            lClassificationHierarchyResponse->number_of_hierarchy_classification = lNumDefaultClassifications;
            lClassificationHierarchyResponse->hierarchy_classification = (CMDC_API_Expanded_Classification_t *)CMDC_MALLOC(lNumDefaultClassifications * sizeof(CMDC_API_Expanded_Classification_t));

            if(NULL == lClassificationHierarchyResponse->hierarchy_classification)
            {
               lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            }
            else
            {

                /* Filter the classifications of type default or barker */

                lTotalHierarchyClassifications = lSrcResponse->response_tag.classification_hierarchy_response.number_of_hierarchy_classification;

                for (lIndex = 0U; lIndex < lTotalHierarchyClassifications; lIndex++)
                {
                    lHierarchyClassification = &lSrcResponse->response_tag.classification_hierarchy_response.hierarchy_classification[lIndex];

                    if ((CMDC_API_BOOLEAN_TRUE == lHierarchyClassification->classification.isDefault) || 
                        (CMDC_API_CLASSIFCATION_TYPE_BARKER == lHierarchyClassification->classification.type))
                    {
                        /* Copy the classification */
                        (void)memcpy(&lClassificationHierarchyResponse->hierarchy_classification[lCopyOffset], lHierarchyClassification, sizeof(CMDC_API_Expanded_Classification_t));
                        lCopyOffset++;
                    }
                }
            }
        }

        if(lStatus != CMDC_API_STATUS_MEMORY_UNAVAILABLE)
        {
            *response = lResponse;
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

void Cmdc_GetNumDefaultClassification(CMDC_API_Classification_Hierarchy_Response_t *classificationHierarchyResponse, uint32_t *numDefaultClassification)
{
    uint32_t                                            lIndex = 0U, lNumDefaultClassification = 0U;
    CMDC_API_Expanded_Classification_t      *lHierarchyClassification = NULL;

    CMDC_FN_ENTRY("Cmdc_GetNumDefaultClassification");

    for (lIndex = 0U; lIndex < classificationHierarchyResponse->number_of_hierarchy_classification; lIndex++)
    {
        lHierarchyClassification = &classificationHierarchyResponse->hierarchy_classification[lIndex];

        if ((CMDC_API_BOOLEAN_TRUE == lHierarchyClassification->classification.isDefault) || 
            (CMDC_API_CLASSIFCATION_TYPE_BARKER == lHierarchyClassification->classification.type))
        {
            lNumDefaultClassification++;
        }
    }

    CMDC_LOG_INFO(("Number of default classification = %d", lNumDefaultClassification));
    *numDefaultClassification = lNumDefaultClassification;

    CMDC_FN_EXIT(0);
}

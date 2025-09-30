/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for Rich metadata Module           *
*  File Name           :  dp_mdm.h                                   *
*  Author              :  Satish Ambati                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for Rich metadata Module.                *
*                      :                                                      *
******************************************************************************/


#ifndef _DP_METADATA_H_
#define _DP_METADATA_H_

#define INVALID_REQ_HANDLE (0xFFFFFFFFU)  /*!<  invalid handle */

/* Max response session: two for classification heirarchy and one for content detail*/
#define MAX_RESPONSE_CACHE_SIZE 3

/* Enum to list column index for various fields in CLASSIF table */
typedef enum _CLASSIF_COL_INDEX_
{
    CLASSIF_COL_INDEX_NODE_ID           = 0,
    CLASSIF_COL_INDEX_CLASSIF_KEY,
    CLASSIF_COL_INDEX_PARENT_CLASSIF_ID,
    CLASSIF_COL_INDEX_CLASSIF_NAME,
    CLASSIF_COL_INDEX_CLASSIF_TYPE,
    CLASSIF_COL_INDEX_IS_ADULT,
    CLASSIF_COL_INDEX_IS_LEAF,
    CLASSIF_COL_INDEX_LAST
} CLASSIF_COL_INDEX;

/* Enum to list column index for various fields in CONTENT table */
typedef enum _CONTENT_COL_INDEX_
{
    CONTENT_COL_INDEX_INSTANCE_ID     = 0,
    CONTENT_COL_INDEX_AVAIL_FLAGS     = 1,
    CONTENT_COL_INDEX_ID              = 2,
    CONTENT_COL_INDEX_TITLE           = 3,
    CONTENT_COL_INDEX_PARENTAL_RATING = 4,
    CONTENT_COL_INDEX_DURATION        = 5,
    CONTENT_COL_INDEX_FIELD_TYPE      = 6,
    CONTENT_COL_INDEX_GROUP_TYPE      = 7,
    CONTENT_COL_INDEX_PARENT_ID       = 8,
    CONTENT_COL_INDEX_SEASON_LOCATOR  = 9,
    CONTENT_COL_INDEX_EPISODE_LOCATOR = 10,
    CONTENT_COL_INDEX_LAST
} CONTENT_COL_INDEX;

/* THESE CONSTANTS ARE DEFIEND FOR DATAPROVIDER */
/* This property is defined for vod phase3 feature */
/* Feature diversity is FEATURE_VOD_PHASE3 */
typedef enum _DP_MDM_PROPERTY_DATA_
{
    DP_MDM_PROPERTY_CONTENT_AVAILABILITY_FLAGS = 201
} DP_MDM_PROPERTY_DATA;

typedef struct _MDM_CLASSIFICATION_OBJECT
{
    SYSTEMSTRING_Handle *classification_key;
    SYSTEMSTRING_Handle *classification_name;
    USHORT  classification_type;
    BOOLEAN is_adult;
} MDM_CLASSIFICATION_OBJECT;

typedef struct _MDM_DB_CLASSIF_OBJECT
{
    MDM_CLASSIFICATION_OBJECT classif_obj;
    SYSTEMLOCATOR_Handle * classification_id;
    BOOLEAN is_leaf;
} MDM_DB_CLASSIF_OBJECT;

typedef struct _MDM_DB_CONTENT_OBJECT
{
    ULONG availability_flags;
    API_MDM_CONTENT_TYPE         content_type;
    API_MDM_CONTENT_SOURCE       content_source;
    API_MDM_CONTENT_GROUP_TYPE   group_type;
    ULONG                        parental_rating;
    ULONG                        duration;
    UBYTE                       *title;
    ULONG                        title_len;
    UBYTE                       *content_identifier;
    UBYTE                       *parent_group_identifier;
    UBYTE                       *season_content_id;
    UBYTE                       *episode_content_id;
} MDM_DB_CONTENT_OBJECT;

typedef struct _MDM_DB_RESULT
{
    union
    {
        MDM_DB_CLASSIF_OBJECT *classif_object_list;
        MDM_DB_CONTENT_OBJECT *content_object_list;
    }db_data;

    API_MDM_Request_Handle req_handle;
    API_MDM_RETRIEVAL_TYPE req_type;
    USHORT result_count;
} MDM_DB_RESULT;

/*****************************************************************************
*
* Function Name :   DPMDM_RequestCacheInfo
* Description   :   Function to request the metadata for the content indicated
*                   as part of input cache request info.
* Parameters    :   [OUT] API_MDM_Request_Handle *req_handle - request handle.
*					[IN] Request Type - API_MDM_RETRIEVAL_TYPE.
*                   [IN/OUT] API_MDM_CACHE_REQUEST_INFO* req_info - Cache Request informations.
*                   [IN] ULONG properties_len - length of the properties array
*                   [IN] API_MDM_METADATA_PROPERTIES *properties_array - properties array for which cache info is requested
*
* Returns       :   STATUS - MDM_STATUS_OK if request is successful.
*                            MDM_STATUS_INVALID_PARAMETER if invalid input.
*                            MDM_STATUS_NOT_OK if error while requesting with MDM.
*****************************************************************************/
STATUS DPMDM_RequestCacheInfo( API_MDM_Request_Handle *req_handle,
                               ULONG request_type,
                               API_MDM_CACHE_REQUEST_INFO* req_info,
                               ULONG properties_len,
                               API_MDM_METADATA_PROPERTIES *properties_array );

/*****************************************************************************
*
* Function Name :   DPMDM_RetrieveCacheInfo
* Description   :   Function to retrieve the Metadata synchronously from the
*                   cached database.
* Parameters    :   [IN] API_MDM_Request_Handle req_handle - Request Handle
*                   [IN] ULONG start_index - Start index from where to retrieve the
*                                       metadata for.
*                   [IN/OUT] ULONG *num_of_data - Number of metadata to be retrieved at one
*                                       shot starting from the index specified above.
*                   [IN/OUT] API_MDM_DATA *req_metadata - output memory where the data will
*                                                be filled by MDM.
*
* Returns       :   STATUS - MDM_STATUS_OK if retrieval of metadata is successful.
*                            MDM_STATUS_INVALID_PARAMETER if invalid input.
*                            MDM_STATUS_NOT_OK if retrieval is
*                                  failed with MDM.
*
*****************************************************************************/
STATUS DPMDM_RetrieveCacheInfo(API_MDM_Request_Handle req_handle,
                               ULONG start_index,
                               ULONG* num_of_data,
                               API_MDM_DATA *req_metadata);

/*****************************************************************************
*
* Function Name :   DPMDM_DestroyCacheRequest
* Description   :   Function to destroy the request memory which was got as a
*                   result of ENGAPIMDMRequestCacheInfo().
* Parameters    :   [IN] API_MDM_Request_Handle req_handle - Request handle.
*
* Returns       :   STATUS - MDM_STATUS_OK if operation is successful.
*                            MDM_STATUS_INVALID_PARAMETER if invalid input.
*                            MDM_STATUS_NOT_OK if destroying the request with MDM failed.
*
*****************************************************************************/
STATUS DPMDM_DestroyCacheRequest(API_MDM_Request_Handle req_handle);

/*****************************************************************************
*
* Function Name :   MDM_Init
* Description   :   Initialize all the MDM module.
*
* Parameters    :   None
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK
*
*****************************************************************************/
SYSTEM_STATUS DPMDM_Init(void);

#endif /* _DP_METADATA_H_ */


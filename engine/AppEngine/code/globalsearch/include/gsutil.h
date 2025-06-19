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
*  Task/Module Name    :  Global Search (internal)                            *
*  File Name           :  gsutil.h                                            *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for "GS Utility functions"               *
*                      :                                                      *
******************************************************************************/
#ifndef _GS_UTIL_H
#define _GS_UTIL_H_

#ifdef FEATURE_GLOBAL_SEARCH

/* Macro to indicate the maximum number of params that can be set with GSA PARAM
   BAG in one call. GSA defines the max value that can be set with PARAM BAG at
   one shot is 32. */
#define SEARCH_MAX_PARAM_BAG_SIZE  10

typedef enum _SEARCH_PARAM_DATA_TYPE
{
    SEARCH_PARAM_DATA_TYPE_BYTE = 0,
    SEARCH_PARAM_DATA_TYPE_SHORT,
    SEARCH_PARAM_DATA_TYPE_INT,
    SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM,
    SEARCH_PARAM_DATA_TYPE_AGGREGATE,
    SEARCH_PARAM_DATA_TYPE_SIGNED_INT,
    SEARCH_PARAM_DATA_TYPE_PLAIN_STRING
} SEARCH_PARAM_DATA_TYPE;

typedef struct _SEARCH_PARAM_BAG
{
    GSA_PARAMETER_BAG param_bag_handle;
    GSA_PARAMETER_BAG_PARAMETER params[SEARCH_MAX_PARAM_BAG_SIZE];
    UBYTE num_of_params;
} SEARCH_PARAM_BAG;

/*****************************************************************************
*
* Function Name :   GSUTIL_GetNextListNode
* Description   :   Retrieve a node's successor in given list
*
* Parameters    :   SYSTEMUTIL_DLIST_List_t list - pointer to the list
*                   SYSTEMUTIL_DLIST_ListNode_t ref_node - pointer to the node
*
* Returns       :   SYSTEMUTIL_DLIST_ListNode_t - pointer to node's successor
*
*****************************************************************************/
SYSTEMUTIL_DLIST_ListNode_t GSUTIL_GetNextListNode(_in_ SYSTEMUTIL_DLIST_List_t list,
    _in_ SYSTEMUTIL_DLIST_ListNode_t ref_node);

/*****************************************************************************
*
* Function Name :   GSUTIL_ConvertGsaToEngineStatus
* Description   :   Method to map GSA result status to GS status.
*
* Parameters    :   GSA_API_STATUS gsa_status - gsa status type.
*
* Returns       :   GS_STATUS - GS status corresponding to gsa_status.
*
*****************************************************************************/
GS_STATUS GSUTIL_ConvertGsaToEngineStatus(_in_ GSA_API_STATUS gsa_status);

/*****************************************************************************
*
* Function Name :   GSUTIL_GetGSASearchFieldFromEngineSearchField
* Description   :   Search field mapper GS(engine) to  GSA.
*
* Parameters    :   ULONG search_field - GS search field in engine.
*
* Returns       :   ULONG - OR(ed) GSA search fileds.
*
*****************************************************************************/
ULONG GSUTIL_GetGSASearchFieldFromEngineSearchField(_in_ ULONG search_field);

/*****************************************************************************
*
* Function Name :   GSUTIL_GetEngineSourceMaskFromGSASourceMask
* Description   :   Source type mapper GSA to GS(engnie).
*
* Parameters    :   GSA_SEARCH_SOURCE source_mask- search source type in GSA.
*
* Returns       :   ULONG - search source type in GS(engine).
*
*****************************************************************************/
ULONG GSUTIL_GetEngineSourceMaskFromGSASourceMask(GSA_SEARCH_SOURCE source_mask);

/*****************************************************************************
*
* Function Name :   GSUTIL_GetGSASourceMaskFromEngineSourceMask
* Description   :   Source type mapper GS(engine) to  GSA.
*
* Parameters    :   ULONG source_mask- search source type in GS(engine).
*
* Returns       :   GSA_SEARCH_SOURCE - search source type in GSA.
*
*****************************************************************************/
GSA_SEARCH_SOURCE GSUTIL_GetGSASourceMaskFromEngineSourceMask(ULONG source_mask);

/*****************************************************************************
*
* Function Name :   GSUTIL_ResetParameterBag
* Description   :   Reset the given param bag.
*
* Parameters    :   SEARCH_PARAM_BAG *param_bag - pointer to param bag.
*
* Returns       :   void
*
*****************************************************************************/
void GSUTIL_ResetParameterBag(_in_ SEARCH_PARAM_BAG *param_bag);

/*****************************************************************************
*
* Function Name :   GSUTIL_FillParameterBag
* Description   :   Add items to param bag.
*
* Parameters    :   SEARCH_PARAM_BAG *param_bag - pointer to param bag.
*                   GSA_PARAM_TYPE param_type - item type to be added to param bag.
*                   SEARCH_PARAM_DATA_TYPE data_type - data type of the item to be added.
*                   GSA_SEARCH_SOURCE_MASK source_mask - OR(ed) GSA source types.
*                   GSA_PARAMETER_VALIDITY validity - validity of param bag. On any error
*                                                     condition it will be set as invalid.
*                   void *param_data - pointer to param.
*                   ULONG data_size - size of param.
*
* Returns       :   GSA_API_STATUS - GSA_API_STATUS_OK if param bag update is
*                                    successfull.
*                                    Any other GSA_API_STATUS type if an error
*                                    occurred or raram bag update failed.
*
*****************************************************************************/
GSA_API_STATUS GSUTIL_FillParameterBag(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ GSA_PARAM_TYPE param_type, _in_ SEARCH_PARAM_DATA_TYPE data_type,
    _in_ GSA_SEARCH_SOURCE_MASK source_mask, _in_ GSA_PARAMETER_VALIDITY validity,
    _in_ void *param_data, _in_ ULONG data_size);

/*****************************************************************************
*
* Function Name :   GSUTIL_GetEngineResultTypeFromGSAResultElem
* Description   :   Get source type for given result element.
*
* Parameters    :   GSA_RESULT_ELEM *gsa_result - gsa result element.
*                   CONTENT_SOURCE_TYPE *result_source_type - pointer to source type.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if valid type of result element
*                               is identified.
*                               Any other GS_STATUS type if an error
*                               occurred or invald gsa result element type.
*
*****************************************************************************/
GS_STATUS GSUTIL_GetEngineResultTypeFromGSAResultElem(_in_ GSA_RESULT_ELEM *gsa_result,
    _in_out_ CONTENT_SOURCE_TYPE *result_source_type);

/*****************************************************************************
*
* Function Name :   GSUTIL_GetCByteArrayFromSysLocator
* Description   :   Get source type for given result element.
*
* Parameters    :   GSA_LOCATOR *loc - pointer to GSA locator.
*                   ULONG max_len -  Maximum length of output buffer.
*                   ULONG prop_id - The property identifier of GSA Locator.
*                   UBYTE *buf - Output buffer, where the data is copied.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if successful conversion from
*                               SysLocator to byte array.
*                               Any other GS_STATUS type if an error
*                               occurred.
*
*****************************************************************************/
GS_STATUS GSUTIL_GetCByteArrayFromSysLocator(_in_ GSA_LOCATOR *loc, _in_ ULONG max_len,
    _in_ ULONG prop_id, _out_ UBYTE *buf);

/*****************************************************************************
*
* Function Name :   GSUTIL_GetParameterFromParambag
* Description   :   Get prameter(s) form parambag.
*
* Parameters    :   GSA_PARAMETER_BAG param_bag - param bag.
*                   GSA_PARAM_TYPE param_type - type of param thats going to be
*                                               retrieved from param bag.
*                   GSA_SEARCH_SOURCE_MASK source - OR(ed) GSA source types.
*                   void *data - data from param bag.
*                   USHORT data_size - expected size of the parameter that is
*                                      going to be retrieved.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if parameter is successfully
*                               retrieved from param bag.
*                               Any other GS_STATUS type if an error
*                               occurred or parameter retrieval failed.
*
*****************************************************************************/
GS_STATUS GSUTIL_GetParameterFromParambag(_in_ GSA_PARAMETER_BAG param_bag,
    _in_ GSA_PARAM_TYPE param_type, _in_ GSA_SEARCH_SOURCE_MASK source,
    _in_out_ void *data, _in_ USHORT data_size);

/*****************************************************************************
*
* Function Name :   GSUTIL_SetLanguageSearchParameters
* Description   :   Set Audio/subtitle/Audio Or Subtitle language filter prameter(s)
*                   to parambag.
*
* Parameters    :   SEARCH_PARAM_BAG param_bag - Search parameter bag containing GSA Parameters.
*                   GSA_SEARCH_SOURCE source_mask- source type of GSA.
*                   GSA_PARAM_TYPE param_type - language param type thats going to be
*                                               added to param bag.
*                   SYSTEMLANG_ISO639 *language - language data to be added to param bag.
*                   UBYTE * lang - iso language.
*
* Returns       :   GSA_API_STATUS - GSA_API_STATUS_OK if filter parameters are set in Param bag
*                                    successfuly.
*                                    Any other GSA_API_STATUS if an error occured.
*
*****************************************************************************/
GSA_API_STATUS GSUTIL_SetLanguageSearchParameters(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ GSA_SEARCH_SOURCE source_mask, _in_ GSA_PARAM_TYPE param_type,
    _in_ SYSTEMLANG_ISO639 *language, _in_ UBYTE * lang);

/*****************************************************************************
*
* Function Name :   GSUTIL_GetClientId
* Description   :   Method to get client id as system string (handle).
*
* Parameters    :   UBYTE * lang - iso language.
*                   SYSTEMSTRING_Handle * client_string_handle - client id as system string
*                                                                in decimal.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if client id is retrieved successfully.
*                               Any other GS_STATUS on any error.
*
*****************************************************************************/
GS_STATUS GSUTIL_GetClientId(_in_ UBYTE *lang,
    _out_ SYSTEMSTRING_Handle * client_string_handle);

#ifdef FEATURE_MEDIA_EXTENDER
/*****************************************************************************
*
* Function Name :   GSUTIL_ConvertGSAItemTypeToDlnaItemType
* Description   :   Converts the GSA result item type to DLNA item type
*
* Parameters    :   GSA_RESULT_DLNA_ASSET_TYPE result_type - GSA result item type
*
* Returns       :   NAV_OBJECT_TYPE - DLNA item type corresponding to result_type
*
*****************************************************************************/
NAV_OBJECT_TYPE GSUTIL_ConvertGSAItemTypeToDlnaItemType(
    _in_ GSA_RESULT_DLNA_ASSET_TYPE result_type);

#endif /* FEATURE_MEDIA_EXTENDER */

/*****************************************************************************
*
* Function Name :   GSUTIL_GetGSATargetMaskFromOriginArray
* Description   :   Get GSA Target mask for given origin filter.
*
* Parameters    :   CONTENT_ORIGIN_FILTER *origin_filter - pointer to origin filter.
*
* Returns       :   GSA_SEARCH_TARGET_MASK - GSA target mask.
*
*****************************************************************************/
GSA_SEARCH_TARGET_MASK GSUTIL_GetGSATargetMaskFromOriginArray(_in_ CONTENT_ORIGIN_FILTER *origin_filter);

/*****************************************************************************
*
* Function Name :   GSUTIL_SetOriginFilterList
* Description   :   Util method to set the source & origin list with GSA.
*
* Parameters    :   SEARCH_PARAM_BAG *param_bag - pointer to Engine param bag.
*                   CONTENT_ORIGIN_FILTER_LIST *origin_filter_list - Input origin filter list.
*                   GSA_SEARCH_SOURCE *source_mask - Output aggregated source mask.
*                   GSA_SEARCH_SOURCE_TARGET_LIST *source_target_list - Output GSA target list.
*
* Returns       :   GSA_API_STATUS - GSA API status OK - on successful setting
*                                                   ERROR - on error.
*
*****************************************************************************/
GSA_API_STATUS GSUTIL_SetOriginFilterList(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ CONTENT_ORIGIN_FILTER_LIST *origin_filter_list, _out_ GSA_SEARCH_SOURCE *source_mask,
    _in_out_ GSA_SEARCH_SOURCE_TARGET_LIST *source_target_list);

/*****************************************************************************
*
* Function Name :   GSUTIL_GetEngineSearchFieldFromGSASearchField
* Description   :   Search field mapper GSA to GS engine.
*
* Parameters    :   ULONG gsa_search_field,app_search_field.
*
* Returns       :   ULONG - OR(ed) search fileds.
*
*****************************************************************************/
ULONG GSUTIL_GetEngineSearchFieldFromGSASearchField(_in_ ULONG gsa_search_field,
                                                    _in_ ULONG app_search_field);

/*****************************************************************************
*
* Function Name :   GSUTIL_SetDVRFilterArrayParam
* Description   :   Util method to map DVR filter list with GSA.
*
* Parameters    :   SEARCH_PARAM_BAG *param_bag  - pointer to param bag.
*                   DVR_FILTER_LIST *dvr_filter_list - DVR filter list
*                   GSA_SEARCH_SOURCE source_mask - search source mask
*                   GSA_DVR_BOOKING_INFO_LIST *booking_info - Output booking list
*                   GSA_CONTENT_CLASSIFICATION_TYPE_LIST *content_classification - Output classification list
*
* Returns       :   ULONG - OR(ed) search fileds.
*
*****************************************************************************/
GS_STATUS GSUTIL_SetDVRFilterArrayParam(_in_ SEARCH_PARAM_BAG *param_bag,
                                        _in_ DVR_FILTER_LIST *dvr_filter_list,
                                        _in_ GSA_SEARCH_SOURCE source_mask,
                                        _in_out_ GSA_DVR_BOOKING_INFO_LIST *booking_info,
                                        _in_out_ GSA_CONTENT_CLASSIFICATION_TYPE_LIST *content_classification);
#endif /* FEATURE_GLOBAL_SEARCH */

#endif /* _GS_UTIL_H_ */


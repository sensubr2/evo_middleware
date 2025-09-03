/*****************************************************************************
 *  Copyright (c) 2009  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : MH CORE
 *  Task/Module Name    : Navigator
 *  File Name           : navigator_browse_mgr.c
 *  Author              : T. Keerthi Kumar
 *  Originated          :
 *
 *  Description         :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/
#include <stdio.h>
#include <string.h>

/*#include "ucos.h"*/

#include "systemutil_ctx.h"
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "simclist.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"
#include "navigator_port.h"
#include "navigator_common.h"
#include "navigator_discovery_mgr.h"
#include "navigator_browse_mgr.h"
#include "navigator_search_mgr.h"
#include "navigator_upnp.h"
#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"
#include "navigator_upnp_cds.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

typedef struct playlist_req_params
{
    NAV_UBYTE request_number;
    NAV_PLYALIST_PARAMETERS *playlist_params;
    NAV_BROWSEMGR_BROWSE_PARAM * browse_params;
}NAV_PLAYLIST_REQ_PARAMS ;


typedef NAV_API_STATUS (* getPlaylistRequestParamFP)(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                   NAV_ACTION_REQ_PARAMS * req_params);

typedef NAV_API_STATUS (* getActionRequestParamFP)(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                   NAV_ACTION_REQ_PARAMS * req_params);

typedef NAV_API_STATUS (* setActionRequestParamFP)(BROWSE_PARAMS * dst_params,
                                                   NAV_ACTION_REQ_PARAMS * req_params);

static void NAV_BROWSEMGR_ResetDstParams(BROWSE_PARAMS * dst_params);

static NAV_API_STATUS NAV_BROWSEMGR_GetObjectID(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_GetRequestType(
                                                NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_GetFilterObject(
                                                NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_GetStartingIndex(
                                                NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_GetRequestCnt(
                                                NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_GetSortCriteria(
                                                NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_SetObjectID(BROWSE_PARAMS * dst_params,
                                                NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_SetSearchCriteria(BROWSE_PARAMS * dst_params,
                                                      NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_SetContainerID(BROWSE_PARAMS * dst_params,
                                                      NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_SetRequestType(
                                                BROWSE_PARAMS * dst_params,
                                                NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_SetFilterObject(
                                                BROWSE_PARAMS * dst_params,
                                                NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_SetStartingIndex(
                                                BROWSE_PARAMS * dst_params,
                                                NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_SetRequestCnt(
                                                BROWSE_PARAMS * dst_params,
                                                NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_SetSortCriteria(
                                                BROWSE_PARAMS * dst_params,
                                                NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_GetPLObjectID(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                  NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_GetPLFilterObject(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                      NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_GetPLStartingIndex(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                       NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_GetPLRequestCnt(NAV_PLAYLIST_REQ_PARAMS* src_params,
                                                    NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_GetPLSortCriteria(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                      NAV_ACTION_REQ_PARAMS * req_params);

static NAV_API_STATUS NAV_BROWSEMGR_GetPLSearchCriteria(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                        NAV_ACTION_REQ_PARAMS * req_params);

NAV_API_STATUS NAV_BROWSEMGR_AllocMemoryForDstParams(BROWSE_PARAMS * dst_params,
                                              NAV_BROWSEMGR_BROWSE_PARAM * src_params);

NAV_API_STATUS NAV_BROWSEMGR_SetActionRequestParams(BROWSE_PARAMS * dst_params,
                                             NAV_ACTION_REQ_PARAMS * req_params);

static getActionRequestParamFP NAV_FP_BrowseRequestParamConstructor[] =
                                                            {
                                                                NAV_BROWSEMGR_GetObjectID,
                                                                NAV_BROWSEMGR_GetRequestType,
                                                                NAV_BROWSEMGR_GetFilterObject,
                                                                NAV_BROWSEMGR_GetStartingIndex,
                                                                NAV_BROWSEMGR_GetRequestCnt,
                                                                NAV_BROWSEMGR_GetSortCriteria,
                                                                NULL
                                                            };

static setActionRequestParamFP NAV_FP_BrowseRequestParamProcessor[] =
                                                            {
                                                                NAV_BROWSEMGR_SetObjectID,
                                                                NAV_BROWSEMGR_SetRequestType,
                                                                NAV_BROWSEMGR_SetFilterObject,
                                                                NAV_BROWSEMGR_SetStartingIndex,
                                                                NAV_BROWSEMGR_SetRequestCnt,
                                                                NAV_BROWSEMGR_SetSortCriteria,
                                                                NULL
                                                            };


static getPlaylistRequestParamFP NAV_FP_PlaylistRequestParamConstructor[] =
                                                            {
                                                                NAV_BROWSEMGR_GetPLObjectID,
                                                                NAV_BROWSEMGR_GetPLFilterObject,
                                                                NAV_BROWSEMGR_GetPLStartingIndex,
                                                                NAV_BROWSEMGR_GetPLRequestCnt,
                                                                NAV_BROWSEMGR_GetPLSortCriteria,
                                                                NAV_BROWSEMGR_GetPLSearchCriteria,
                                                                NULL
                                                            };

static setActionRequestParamFP NAV_FP_PlaylistRequestParamProcessor[] =
                                                            {
                                                                NAV_BROWSEMGR_SetContainerID,
                                                                NAV_BROWSEMGR_SetSearchCriteria,
                                                                NAV_BROWSEMGR_SetFilterObject,
                                                                NAV_BROWSEMGR_SetStartingIndex,
                                                                NAV_BROWSEMGR_SetRequestCnt,
                                                                NAV_BROWSEMGR_SetSortCriteria,
                                                                NULL
                                                            };
/********************** Set Action Request values to Dst **************************/

static NAV_API_STATUS NAV_BROWSEMGR_SetContainerID(BROWSE_PARAMS * dst_params,
                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_STRCPY(dst_params->param_name[0], NAV_CONTAINER_ID_STR);
    NAV_STRCPY(dst_params->param_value[0], req_params->object_id);
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/

static NAV_API_STATUS NAV_BROWSEMGR_SetObjectID(BROWSE_PARAMS * dst_params,
                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_STRCPY(dst_params->param_name[PARAM_INDEX_OBJECT_ID], NAV_OBJECT_ID_STR);
    NAV_STRCPY(dst_params->param_value[PARAM_INDEX_OBJECT_ID], req_params->object_id);
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/

static NAV_API_STATUS NAV_BROWSEMGR_SetRequestType(BROWSE_PARAMS * dst_params,
                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_STRCPY(dst_params->param_name[PARAM_INDEX_BROWSE_FLAG], NAV_BROWSE_FLAG_STR);

    if(NAV_BROWSE_METADATA == req_params->req_type)
        NAV_STRCPY(dst_params->param_value[PARAM_INDEX_BROWSE_FLAG], NAV_BROWSE_METADATA_STR);
    else
        NAV_STRCPY(dst_params->param_value[PARAM_INDEX_BROWSE_FLAG], NAV_BROWSE_DIRECT_CHILDREN_STR);

    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/

static NAV_BOOL NAV_BROWSEMGR_IsPropertyFilterSet(NAV_REQD_FILTERS  * filter_object)
{
    NAV_BOOL ret_status = NAV_FALSE;
    if((filter_object->no_of_values > 0) && (filter_object->filter_type != NULL))
    {
        ret_status = NAV_TRUE;
    }
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/

static NAV_API_STATUS NAV_BROWSEMGR_SetDefaultFilterObject(BROWSE_PARAMS * dst_params)
{
    NAV_STRCPY(dst_params->param_name[PARAM_INDEX_FILTER], NAV_FILTER_STR );
    NAV_STRCPY(dst_params->param_value[PARAM_INDEX_FILTER], NAV_ACTION_REQ_FILTER_ALL_VAL);
    return NAV_STATUS_OK;
}


static NAV_API_STATUS NAV_BROWSEMGR_SetDefaultMediashareFilterObject(BROWSE_PARAMS * dst_params)
{
    NAV_STRCPY(dst_params->param_name[PARAM_INDEX_FILTER], NAV_FILTER_STR );
    NAV_STRCPY(dst_params->param_value[PARAM_INDEX_FILTER], NAV_MEDIASHARE_ACTION_REQ_FILTER_ALL_VAL);
    return NAV_STATUS_OK;
}
/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/

static NAV_API_STATUS NAV_BROWSEMGR_SetFilterObjectFromAppln(BROWSE_PARAMS * dst_params,
                                               NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_UBYTE *temp_ptr = NULL;
    NAV_USHORT l_index = 0;
    NAV_USHORT i_count = 0;

    NAV_STRCPY(dst_params->param_name[PARAM_INDEX_FILTER], NAV_FILTER_STR);

    temp_ptr = dst_params->param_value[PARAM_INDEX_FILTER];

    l_index = (NAV_USHORT)req_params->filter_object.filter_type[0];
    sprintf((char *)temp_ptr, "%s", l_filter_type[l_index].filter_type_string_value);
    for(i_count = 1; i_count < req_params->filter_object.no_of_values; i_count++)
    {
       temp_ptr += NAV_STRLEN(temp_ptr);

       sprintf((char *)temp_ptr, "%s", NAV_COMMA_SEPERATOR_STR);
       temp_ptr += NAV_STRLEN(NAV_COMMA_SEPERATOR_STR);

       l_index = (NAV_USHORT)req_params->filter_object.filter_type[i_count];
       sprintf((char *)temp_ptr, "%s", l_filter_type[l_index].filter_type_string_value);
    }
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_SetFilterObject(BROWSE_PARAMS * dst_params,
                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if(NAV_TRUE == NAV_BROWSEMGR_IsPropertyFilterSet(&(req_params->filter_object)))
    {
        nav_status = NAV_BROWSEMGR_SetFilterObjectFromAppln(dst_params, req_params);
    }
    else
    {
        if(NAV_DMS_MRDVR == NAV_DISCOVERYMGR_GetDevFilters(req_params->filter_object.param_bag))
        {
            nav_status = NAV_BROWSEMGR_SetDefaultFilterObject(dst_params);
        }
        else
        {
            nav_status = NAV_BROWSEMGR_SetDefaultMediashareFilterObject(dst_params);
        }
    }

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_SetStartingIndex(BROWSE_PARAMS * dst_params,
                                                     NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_STRCPY(dst_params->param_name[PARAM_INDEX_STARTING_ID], NAV_START_INDEX_STR);

    if(NAV_BROWSE_METADATA == req_params->req_type)
        NAV_STRCPY(dst_params->param_value[PARAM_INDEX_STARTING_ID],NAV_BROWSE_START_INDEX_VAL);
    else
        sprintf((char *)dst_params->param_value[PARAM_INDEX_STARTING_ID],"%d",req_params->starting_index);

    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_SetRequestCnt(BROWSE_PARAMS * dst_params,
                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_STRCPY(dst_params->param_name[PARAM_INDEX_REQESTED_COUNT], NAV_REQUESTED_COUNT_STR );
    sprintf((char *)dst_params->param_value[PARAM_INDEX_REQESTED_COUNT], "%d", req_params->requested_count);
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_UBYTE * NAV_BROWSEMGR_GetSortCriteriaVal(NAV_PARAM_SORT_CRITERIA *sort_criteria)
{
    NAV_UBYTE * sort_criteria_val = NULL;

    if (NAV_SORT_TITLE == sort_criteria->type_of_sort)
    {
        sort_criteria_val = (NAV_SORT_ASCENDING == sort_criteria->sort_order)?
                                (NAV_UBYTE*) NAV_ASCENDING_DC_TITLE_STR :
                                (NAV_UBYTE*) NAV_DESCENDING_DC_TITLE_STR;
    }
    else
    {
        sort_criteria_val = (NAV_UBYTE*) NAV_EMPTY_STR;
    }
    return sort_criteria_val;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_SetSortCriteria(BROWSE_PARAMS * dst_params,
                                                    NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_UBYTE *sort_criteria_str = NULL;

    NAV_STRCPY(dst_params->param_name[PARAM_INDEX_SORT_CRITERIA], NAV_SORT_CRITERIA_STR );
    sort_criteria_str = NAV_BROWSEMGR_GetSortCriteriaVal(&(req_params->sort_criteria));
    NAV_STRCPY(dst_params->param_value[PARAM_INDEX_SORT_CRITERIA], sort_criteria_str);

    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static void NAV_BROWSEMGR_DestroyPLCriteriaStr(NAV_UBYTE * p_str)
{
    if(NULL != p_str)
    {
        NAV_PORT_free(p_str);
        p_str = NULL;
    }
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_SetSearchCriteria(BROWSE_PARAMS * dst_params,
                                                      NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_STRCPY(dst_params->param_name[PARAM_INDEX_SEARCH_CRITERIA],NAV_SEARCH_CRITERIA_STR );
    NAV_STRCPY(dst_params->param_value[PARAM_INDEX_SEARCH_CRITERIA],req_params->search_criteria.criteria_str);
    NAV_BROWSEMGR_DestroyPLCriteriaStr(req_params->search_criteria.criteria_str);
    return NAV_STATUS_OK;
}


/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_SetActionRequestParams(BROWSE_PARAMS * dst_params,
                                             NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_count = 0;

    while((NAV_FP_BrowseRequestParamProcessor[l_count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_BrowseRequestParamProcessor[l_count](dst_params, req_params);
        l_count++;
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_SetPlaylistRequestParams(BROWSE_PARAMS * dst_params,
                                             NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_count = 0;

    while((NAV_FP_PlaylistRequestParamProcessor[l_count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_PlaylistRequestParamProcessor[l_count](dst_params, req_params);
        l_count++;
    }
    return nav_status;
}


/********************* Allocate memory for Destination Parameters ****************/

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_AllocMemoryForParamName(BROWSE_PARAMS * dst_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_count = 0;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_AllocMemoryForParamName");

    for(l_count = 0; l_count < BROWSE_PARAM_COUNT; l_count++)
    {
        dst_params->param_name[l_count] = (NAV_UBYTE *)NAV_PORT_malloc(NAV_MAX_STR_LEN + 1);

        if(NULL == dst_params->param_name[l_count])
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "MemoryAllocation failed at BROWSE ParamName"));
            nav_status = NAV_STATUS_NOT_OK;
            break;
        }
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_ULONG NAV_BROWSEMGR_GetAllocLengthOfPropFilter(NAV_BROWSEMGR_BROWSE_PARAM * src_params)
{
    NAV_ULONG alloc_length = 0;

    if(NAV_TRUE == NAV_BROWSEMGR_IsPropertyFilterSet(&(src_params->browse_request->property_filters)))
    {/*Property Filter is defined from Application*/
        alloc_length = ((src_params->browse_request->property_filters.no_of_values * MAX_LEN_OF_FILTER_TYPE_STR)+(NAV_MAX_STR_LEN * 3));
    }
    else
    {/*Default Property Filter*/
        alloc_length = NAV_STRLEN(NAV_ACTION_REQ_FILTER_ALL_VAL)+1;
    }
    return alloc_length;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_ULONG NAV_BROWSEMGR_GetAllocLengthOfRequestParam(ACTION_REQ_PARAM_INDEX_E param_type,
                                                            NAV_BROWSEMGR_BROWSE_PARAM * src_params)
{
    NAV_ULONG alloc_length = 0;
    switch(param_type)
    {
        case PARAM_INDEX_OBJECT_ID:
            alloc_length = NAV_STRLEN(src_params->browse_request->object_id) + 1;
            break;
        case PARAM_INDEX_FILTER:
            alloc_length = NAV_BROWSEMGR_GetAllocLengthOfPropFilter(src_params);
            break;
        case PARAM_INDEX_SEARCH_CRITERIA:
            /*Note: For 'PARAM_INDEX_BROWSE_FLAG' also similar sized memory block allocated*/
            alloc_length = NAV_BROWSEMGR_GetAllocLengthOfCriteriaStr(src_params);
            break;
        default:
            alloc_length = NAV_MAX_STR_LEN + 1;
    }
    return alloc_length;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_AllocMemoryForParamValue(BROWSE_PARAMS * dst_params,
                                               NAV_BROWSEMGR_BROWSE_PARAM * src_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_ULONG alloc_length = 0;
    NAV_UBYTE l_count = 0;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_AllocMemoryForParamValue");
    NAV_LOG_ENTRY();

    for(l_count = 0; l_count < BROWSE_PARAM_COUNT; l_count++)
    {
        alloc_length = NAV_BROWSEMGR_GetAllocLengthOfRequestParam((ACTION_REQ_PARAM_INDEX_E)l_count, src_params);

        dst_params->param_value[l_count] = (NAV_UBYTE *)NAV_PORT_malloc(alloc_length);

        if(NULL == dst_params->param_value[l_count])
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                "MemoryAllocation failed at NAV_BROWSEMGR_AllocMemoryForParamValue "));
            nav_status = NAV_STATUS_NOT_OK;
            break;
        }
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_AllocMemoryForDstParams(BROWSE_PARAMS * dst_params,
                                              NAV_BROWSEMGR_BROWSE_PARAM * src_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if(NAV_STATUS_OK == NAV_BROWSEMGR_AllocMemoryForParamName(dst_params))
    {
        nav_status = NAV_BROWSEMGR_AllocMemoryForParamValue(dst_params, src_params);
    }

    return nav_status;
}

/********************** Get/Fetch Action Request Params **************************/

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetObjectID(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    req_params->object_id = src_params->browse_request->object_id;
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetPLObjectID(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    return NAV_BROWSEMGR_GetObjectID(src_params->browse_params, req_params);
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetRequestType(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    req_params->req_type = src_params->browse_request->browse_flag;
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetFilterObject(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_BROWSE_REQUEST * browse_request = src_params->browse_request;
    req_params->filter_object.no_of_values = browse_request->property_filters.no_of_values;
    req_params->filter_object.filter_type = browse_request->property_filters.filter_type;
    req_params->filter_object.param_bag = src_params->parameter_bag;
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetPLFilterObject(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    return NAV_BROWSEMGR_GetFilterObject(src_params->browse_params, req_params);
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/

static NAV_API_STATUS NAV_BROWSEMGR_GetStartingIndex(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    req_params->starting_index = src_params->browse_request->starting_index;
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetPLStartingIndex(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                       NAV_ACTION_REQ_PARAMS * req_params)
{
    return NAV_BROWSEMGR_GetStartingIndex(src_params->browse_params, req_params);
}


/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetRequestCnt(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    req_params->requested_count = src_params->browse_request->requested_count;
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetPLRequestCnt(NAV_PLAYLIST_REQ_PARAMS* src_params,
                                  NAV_ACTION_REQ_PARAMS * req_params)
{
    return NAV_BROWSEMGR_GetRequestCnt(src_params->browse_params, req_params);
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/

static NAV_API_STATUS NAV_BROWSEMGR_GetSortCriteria(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                    NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    nav_status = NAV_COMMON_GetAggParamFromParamBag(src_params->parameter_bag,
                                                       NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA,
                                                       &(req_params->sort_criteria));
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetPLSortCriteria(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                    NAV_ACTION_REQ_PARAMS * req_params)
{
    return NAV_BROWSEMGR_GetSortCriteria(src_params->browse_params, req_params);
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_BOOL NAV_BROWSEMGR_IsPlaylistOprRequired(NAV_PLAYLIST_REQ_PARAMS * src_params)
{
    NAV_BOOL ret_status = NAV_FALSE;

    if((src_params->playlist_params != NULL) && (NAV_PLAYLIST_INDEX_PARAM_REQUEST == src_params->request_number))
        ret_status = NAV_TRUE;

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetMemoryForCriteriaStr(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                         NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_ULONG alloc_len = NAV_BROWSEMGR_GetAllocLengthOfCriteriaStr(src_params->browse_params);

    req_params->search_criteria.criteria_str = NAV_PORT_malloc(alloc_len);
    if(NULL != req_params->search_criteria.criteria_str)
    {
        memset(req_params->search_criteria.criteria_str, 0, alloc_len);
        nav_status = NAV_STATUS_OK;
    }

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_FetchCriteriaStr(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                     NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_FetchCriteriaStr");

    nav_status = NAV_BROWSEMGR_FrameSearchCriteria(src_params->browse_params->browse_request,
                                                   req_params->search_criteria.criteria_str);

    if(NAV_TRUE == NAV_BROWSEMGR_IsPlaylistOprRequired(src_params))
    {
        nav_status = NAV_BROWSEMGR_AppendPlaylistCriteria(src_params->playlist_params,
                                                          src_params->request_number,/*TODO: UnUsed*/
                                                          req_params->search_criteria.criteria_str,
                                                          req_params->sort_criteria.sort_order);
    }
    else
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"Appending SORT Criteria is not required..."));
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status: %d", nav_status));
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetPLCriteriaStr(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                     NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_GetPLCriteriaStr");

    nav_status = NAV_BROWSEMGR_GetMemoryForCriteriaStr(src_params, req_params);
    if(NAV_STATUS_OK == nav_status)
    {
        nav_status = NAV_BROWSEMGR_FetchCriteriaStr(src_params, req_params);

        if(NAV_STATUS_OK != nav_status)
            NAV_BROWSEMGR_DestroyPLCriteriaStr(req_params->search_criteria.criteria_str);
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory Alloc failed for PlaylistCriteria String"));
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status: %d", nav_status));
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetPLSearchCriteria(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                        NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    req_params->search_criteria.playlist_params = src_params->playlist_params;
    req_params->search_criteria.request_number = src_params->request_number;
    req_params->search_criteria.sort_order = req_params->sort_criteria.sort_order;

    nav_status = NAV_BROWSEMGR_GetPLCriteriaStr(src_params, req_params);
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetActionRequestParams(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                             NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_count = 0;

    while((NAV_FP_BrowseRequestParamConstructor[l_count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_BrowseRequestParamConstructor[l_count](src_params, req_params);
        l_count++;
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_DoRequestParamSanity(NAV_BROWSE_REQUEST *browse_request)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if((NULL != browse_request) && (NULL != browse_request->object_id))
    {
        nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

static NAV_API_STATUS NAV_BROWSEMGR_DoRequestTypeSanity(NAV_BROWSE_REQUEST *browse_request)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_DoRequestTypeSanity");

    if((NAV_BROWSE_METADATA != browse_request->browse_flag) &&
       (NAV_BROWSE_DIRETCHILDREN != browse_request->browse_flag))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received incorrect BrowseFlag [%d]",browse_request->browse_flag));
        nav_status = NAV_STATUS_NOT_OK;
    }

    return nav_status;
}

static NAV_API_STATUS NAV_BROWSEMGR_DoSrcBrowseParamsSanity(NAV_BROWSEMGR_BROWSE_PARAM * src_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    nav_status  = NAV_BROWSEMGR_DoRequestParamSanity(src_params->browse_request);
    nav_status |= NAV_BROWSEMGR_DoRequestTypeSanity(src_params->browse_request);

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_DoBrowseRequestSanity(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                          BROWSE_PARAMS * dst_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if((NULL != src_params) && (NULL != dst_params))
    {
        nav_status = NAV_BROWSEMGR_DoSrcBrowseParamsSanity(src_params);
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_ResetDstParams
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static void NAV_BROWSEMGR_ResetDstParams(BROWSE_PARAMS * dst_params)
{
    NAV_UBYTE l_count = 0;
    for(l_count = 0; (l_count < BROWSE_PARAM_COUNT); l_count++)
    {
        dst_params->param_name[l_count] = NULL;
        dst_params->param_value[l_count] = NULL;
    }
}

/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_CreateBrowseRequest
 *
 ******************************************************************************/
/*!
 *  \brief This function is used to create/fill a browse request parameters
 *
 *  \param[in]  browse_params  - browse parameters
 *              browse_request - formed browse request
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_CreateBrowseRequest(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                 BROWSE_PARAMS * dst_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_ACTION_REQ_PARAMS req_params = {0};
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_CreateBrowseRequest");
    NAV_BROWSEMGR_ResetDstParams(dst_params);

    do
    {
        if(NAV_STATUS_OK != NAV_BROWSEMGR_DoBrowseRequestSanity(src_params, dst_params))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"BROWSEMGR_DoBrowseRequestSanity failed"));
            break;
        }
        if(NAV_STATUS_OK != NAV_BROWSEMGR_GetActionRequestParams(src_params, &req_params))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"BROWSEMGR_GetActionRequestParams failed"));
            break;
        }
        if(NAV_STATUS_OK == NAV_BROWSEMGR_AllocMemoryForDstParams(dst_params, src_params))
        {
            nav_status = NAV_BROWSEMGR_SetActionRequestParams(dst_params, &req_params);
        }
    }while(loop_cond);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d", nav_status));
    return nav_status;
}

/*****************************Playlist********************************************/
static NAV_API_STATUS NAV_BROWSEMGR_DoPlaylistRequestSanity(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                            BROWSE_PARAMS * dst_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if((NULL != src_params) && (NULL != dst_params))
    {
        nav_status  = NAV_BROWSEMGR_DoRequestParamSanity(src_params->browse_request);
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_CreateBrowseRequest
 *
 ******************************************************************************/
/*!
 *  \brief This function is used to create/fill a browse request parameters
 *
 *  \param[in]  browse_params  - browse parameters
 *              browse_request - formed browse request
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  NAV_STATUS_OK - Successfully build up browse request params
 *                  NAV_STATUS_NOT_OK - Failed to build browse request params
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_BROWSEMGR_GetPlaylistRequestParams(NAV_PLAYLIST_REQ_PARAMS * src_params,
                                                             NAV_ACTION_REQ_PARAMS * req_params)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_count = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_GetPlaylistRequestParams");

    while((NAV_FP_PlaylistRequestParamConstructor[l_count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_PlaylistRequestParamConstructor[l_count](src_params, req_params);
        l_count++;
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status: %d", nav_status));
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 ******************************************************************************/
static void NAV_BROWSEMGR_FillPlaylistReqParams(NAV_PLAYLIST_REQ_PARAMS *playlist_req,
                                                NAV_BROWSEMGR_BROWSE_PARAM * browse_params,
                                                NAV_PLYALIST_PARAMETERS *playlist_params,
                                                NAV_UBYTE request_number)
{
    playlist_req->browse_params = browse_params;
    playlist_req->playlist_params = playlist_params;
    playlist_req->request_number = request_number;
}


/******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_CreateSearchRequest
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_CreateSearchRequest(NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                                 BROWSE_PARAMS * dst_params,
                                                 NAV_PLYALIST_PARAMETERS *playlist_params,
                                                 NAV_UBYTE request_number)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_ACTION_REQ_PARAMS req_params;
    NAV_PLAYLIST_REQ_PARAMS playlist_req;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_CreateSearchRequest");
    memset(&req_params, 0, sizeof(NAV_ACTION_REQ_PARAMS));
    NAV_BROWSEMGR_ResetDstParams(dst_params);
    NAV_BROWSEMGR_FillPlaylistReqParams(&playlist_req, src_params, playlist_params, request_number);

    do
    {
        if(NAV_STATUS_OK != NAV_BROWSEMGR_DoPlaylistRequestSanity(src_params, dst_params))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Playlist DoBrowseRequestSanity failed"));
            break;
        }
        if(NAV_STATUS_OK != NAV_BROWSEMGR_GetPlaylistRequestParams(&playlist_req, &req_params))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Playlist GetPlaylistRequestParams failed"));
            break;
        }
        if(NAV_STATUS_OK == NAV_BROWSEMGR_AllocMemoryForDstParams(dst_params, src_params))
        {
            nav_status = NAV_BROWSEMGR_SetPlaylistRequestParams(dst_params, &req_params);
        }
    }while(loop_cond);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d", nav_status));
    return nav_status;
}

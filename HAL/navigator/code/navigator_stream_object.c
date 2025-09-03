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
 *  File Name           : navigator_stream_object.c
 *  Author              : Megha G
 *  Originated          :
 *  Description         :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726 */
#include <stdio.h>
#include <string.h>

#include "navitypes.h"
#include "systemutil_xml.h"
#include "parambagtypes.h"

#include "parambagapi.h"
#include "naviapi.h"
#include "navigator_internal.h"
#include "navigator_stream_object.h"

#include "navigator_discovery_mgr.h"
#include "navigator_upnp.h"
#include "navigator_upnp_wrapper.h"

#include "navigator_xml.h"
#include "navigator_common.h"
#include "navigator_dlnadevice.h"
#include "navigator_browse_mgr.h"
#include "navigator_upnp_cds.h"

#include "ssm_upnp_client.h"
#include "navstreamobjectapi.h"

#include "systemutil_xml.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"

#include "navigator_port.h"
#include "navt_port.h"
#include "navtools.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

#define NAV_STROBJ_UNIQUE_NUM_SHIFT     16
#define NAV_STROBJ_DBINDX_SHIFT     0
#define NAV_STROBJ_DBINDX_MASK          ((ULONG)0xFFFF0000)

#define HANDLE_MATCHED(hA, hB)          (hA == hB)
#define DBINDX_IN_LIMIT(dbindx)         (dbindx < NAV_MAX_STREAM_OBJECTS)

#define GET_STROBJ_DB_INDEX(handle) ((handle & ~NAV_STROBJ_DBINDX_MASK) >> NAV_STROBJ_DBINDX_SHIFT)

#define SET_BIT(value, bit) (value | (1 << bit))
#define CHECK_BIT(value, bit) (value & (1 << bit))
#define RESET_BIT(value, bit) (value = (value & ((~0) << (bit + 1))))

extern OS_EVENT *NAV_EV_QUEUE;
extern OS_EVENT *browse_sync_sem; /*browse semaphore */

static void NAV_StreamObj_BrowseInvokeFailure(
                            NAV_BROWSEMGR_BROWSE_PARAM* pBrowseSession);

static NAV_API_STATUS NAV_StrObj_CreatePartialBrowseXML(SYSTEMUTIL_XML_Document_t* pXml);

static void NAV_StreamObj_HandlePendingParams(NAV_STREAM_OBJECT*  pStrObject, NAV_SERVER_TYPE server_type);

static void NAV_StreamObj_LocateStreamObjectByHandle(NAV_ULONG  handle, NAV_STREAM_OBJECT** ppStream_Obj);

static void NAV_StreamObj_FillPendingParams(NAV_BROWSE_PARAM browse_param,
                                    NAV_SERVER_TYPE server_type,
                                    NAV_STREAM_OBJECT* pStrObject);

static NAV_API_STATUS NAV_StreamObj_GetDeviceInformationFromUDN(
                                       NAV_IN     NAV_UBYTE * p_udn,
                                       NAV_IN_OUT NAV_DEVICE* pDevice,
                                       NAV_IN_OUT NAV_SERVER_TYPE* pServer_type);


static NAV_API_STATUS NAV_StreamObj_FillBrowseParamsFromPayload(
                                                NAV_IN NAV_STROBJ_INVOKE_PAYLOAD *pStrObj_invokepayload,
                                                NAV_IN NAV_SERVER_TYPE server_type,
                                                NAV_OUT NAV_BROWSEMGR_BROWSE_PARAM* pBrowseParams);

static NAV_API_STATUS NAV_StreamObj_CloneXMLFromStreamObject(
                                NAV_IN NAV_ULONG       hStreamObject,
                                NAV_OUT SYSTEMUTIL_XML_Document_t* pCloned_xml);

static NAV_API_STATUS NAV_StreamObj_InvokeBrowse(
                            NAV_BROWSEMGR_BROWSE_PARAM* pBrowse_param,
                            NAV_IN NAV_SERVER_TYPE server_type,
                            NAV_DEVICE* pNav_device,
                            SYSTEMUTIL_XML_Document_t cloned_xml_doc);

static void NAV_StreamObj_PrepareValuesSetbyCaller(
                            NAV_IN NAV_ULONG             num_of_browse_params,
                            NAV_IN NAV_BROWSE_PARAM_INFO *pbrowseParams,
                            NAV_IN_OUT NAV_ULONG        *pMask_of_values_set,
                            NAV_IN_OUT NAV_PARAM_VALUE  *pParam_value);

static NAV_API_STATUS NAV_StreamObj_SetValuesToRequestXML(
                            NAV_IN NAV_ULONG hStreamObject,
                            NAV_IN NAV_ULONG mask_of_values_set,
                            NAV_IN NAV_PARAM_VALUE* pParams_provided);

static NAV_STREAM_OBJECT* FindFreeStreamObjectSession(NAV_ULONG *io_index);

typedef void (* getBrowseParamFP)(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value);

static void NAV_StreamObj_GetObjectID(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value);

static void NAV_StreamObj_GetRequestType(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value);
static void NAV_StreamObj_GetFilterObject(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value);

static void NAV_StreamObj_GetStartingIndex(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value);

static void NAV_StreamObj_GetSortCriteria(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value);

static void NAV_StreamObj_GetRequestCnt(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value);


extern void NAV_StreamObj_SOAP_UpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                            NAV_OPERATION_HANDLE service_handle,
                            NAV_ULONG cookie,
                            SYSTEM_STATUS ret_status,
                            int32_t error_code,
                            const char* error_text,
                            SYSTEMUTIL_XML_Document_t action_result );/*CQ1256712*/

static getBrowseParamFP NAV_StreamObj_BrowseRequestConstructor[] =
                                                            {
                                                                NAV_StreamObj_GetObjectID,
                                                                NAV_StreamObj_GetRequestType,
                                                                NAV_StreamObj_GetFilterObject,
                                                                NAV_StreamObj_GetStartingIndex,
                                                                NAV_StreamObj_GetRequestCnt,
                                                                NAV_StreamObj_GetSortCriteria,
                                                                NULL
                                                            };


NAV_STREAM_OBJECT stream_objects_db[NAV_MAX_STREAM_OBJECTS] =
                                                        {{
                                                            .in_use = NAV_FALSE,
                                                            .opr_type = NAV_OPR_TYPE_INVALID,
                                                            .handle = NAV_STROBJ_INVALID_HANDLE,
                                                            .client_cb_func = NULL,
                                                            .bitmask_of_pending_params = 0x0,
                                                            .xml_doc = NULL
                                                        }};






#if NAV_DEBUG_LEVEL > 0
/****************************************************************************
*
*  Function Name : NAV_StreamObj_GetXMLAtHandle
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_UBYTE* NAV_StreamObj_GetXMLAtHandle(NAV_IN  NAV_ULONG  handle)
{
    NAV_UBYTE * p_display_str = NULL;
    NAV_STREAM_OBJECT* pStr_obj = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_GetXMLAtHandle");
    NAV_LOG_ENTRY();

    NAV_StreamObj_LocateStreamObjectByHandle(handle, &pStr_obj);

    if(pStr_obj)
    {
        p_display_str = SYSTEMUTIL_XML_PrintDocument(pStr_obj->xml_doc);
    }
    NAV_LOG_EXIT();
    return p_display_str;
}

#endif


/****************************************************************************
*
*  Function Name : NAV_StreamObj_SemLock
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_SemLock(void)
{
    NAV_UBYTE  error_flag;
    NAV_Lock(browse_sync_sem, OS_NO_TIMEOUT, &error_flag);
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_SemUnLock
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_SemUnLock(void)
{
    (void)NAV_UnLock(browse_sync_sem);
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_CreateUniqueHandle
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_LocateStreamObjectByHandle(
                                            NAV_IN  NAV_ULONG  handle,
                                            NAV_OUT NAV_STREAM_OBJECT** ppStream_Obj)
{
    ULONG db_indx = 0;

    db_indx = GET_STROBJ_DB_INDEX(handle);

    if((DBINDX_IN_LIMIT(db_indx)) && (HANDLE_MATCHED(stream_objects_db[db_indx].handle, handle)))
    {
        *ppStream_Obj = &stream_objects_db[db_indx];
    }
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_CreateUniqueHandle
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_CreateUniqueHandle (
                                            NAV_IN   NAV_ULONG  db_indx,
                                            NAV_OUT  NAV_ULONG  *unique_handle )
{
    static NAV_ULONG unique_num = 0U;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_CreateUniqueHandle");
    NAV_LOG_ENTRY();

    unique_num++;

    *unique_handle = (((unique_num << NAV_STROBJ_UNIQUE_NUM_SHIFT) & NAV_STROBJ_DBINDX_MASK)
                                | (db_indx & ~NAV_STROBJ_DBINDX_MASK));


    NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "Unique handle created for session Value : 0x[%x]",
                    *unique_handle));

    NAV_LOG_EXIT();

}



/****************************************************************************
*
*  Function Name : NAV_StreamObj_FreeStreamObject
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_FreeStreamObject(NAV_IN NAV_STREAM_OBJECT* pStreamObj)
{
    if(pStreamObj->xml_doc)
    {
        SYSTEMUTIL_XML_Document_free(pStreamObj->xml_doc);
    }

    pStreamObj->client_cb_func = NULL;
    pStreamObj->in_use         = NAV_FALSE;
    pStreamObj->opr_type       = NAV_OPR_TYPE_INVALID;
    pStreamObj->handle         = NAV_STROBJ_INVALID_HANDLE;
    pStreamObj->xml_doc        = NULL;
}

/****************************************************************************
*
*  Function Name : NAV_StrObj_CreatePartialBrowseXML
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_API_STATUS NAV_StrObj_CreatePartialBrowseXML(SYSTEMUTIL_XML_Document_t* pXml)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_StrObj_CreatePartialBrowseXML");
    NAV_LOG_ENTRY();

    if(NAV_STATUS_OK != NAV_XML_CreateDocument(pXml))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to create XML Action Request"));
        nav_status = NAV_STATUS_NOT_OK;
    }

    NAV_LOG_EXIT();

    return nav_status;

}


/****************************************************************************
*
*  Function Name : NAV_StreamObj_GetSortCriteria
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_GetSortCriteria(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_GetSortCriteria");
    NAV_LOG_ENTRY();

    hStreamObject = hStreamObject; /*To avoid PC Lint warnings*/

    NAV_STRCPY(pParam_name, NAV_SORT_CRITERIA_STR);

    if(CHECK_BIT(bit_mask_browse_params, (NAV_ULONG)NAV_BROWSE_PARAM_SORT_CRITERIA))
    {
        NAV_STRCPY(pParam_value,
                    pBrowse_params_provided[NAV_BROWSE_PARAM_SORT_CRITERIA].param_str_value);
    }
    else
    {
        NAV_STRCPY(pParam_value, NAV_DEFAULT_SORT_CRITERIA);
    }


    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "sORT CRITERIA to be set to Browse request [%s]\n",
                     pParam_value));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_GetRequestCnt
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_GetRequestCnt(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_GetRequestCnt");
    NAV_LOG_ENTRY();

    hStreamObject = hStreamObject; /*To avoid PC Lint warnings*/

    NAV_STRCPY(pParam_name, NAV_REQUESTED_COUNT_STR);

    if(CHECK_BIT(bit_mask_browse_params, (NAV_ULONG)NAV_BROWSE_PARAM_REQESTED_COUNT))
    {
        NAV_STRCPY(pParam_value,
                    pBrowse_params_provided[NAV_BROWSE_PARAM_REQESTED_COUNT].param_str_value);
    }
    else
    {
        NAV_STRCPY(pParam_value, NAV_DEFAULT_REQUESTED_COUNT);
    }


    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Requested Count to be set to Browse request [%s]\n",
                     pParam_value));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_GetStartingIndex
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_GetStartingIndex(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_GetStartingIndex");
    NAV_LOG_ENTRY();
    hStreamObject = hStreamObject; /*To avoid PC Lint warnings*/
    NAV_STRCPY(pParam_name, NAV_START_INDEX_STR);

    if(CHECK_BIT(bit_mask_browse_params, (NAV_ULONG)NAV_BROWSE_PARAM_STARTING_ID))
    {
        NAV_STRCPY(pParam_value,
                    pBrowse_params_provided[NAV_BROWSE_PARAM_STARTING_ID].param_str_value);
    }
    else
    {
        NAV_STRCPY(pParam_value, NAV_DEFAULT_START_INDEX);
    }


    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Start index to be set to Browse request [%s]\n",
                     pParam_value));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_FormFilterString
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_FormFilterString(
                                    NAV_IN NAV_REQD_FILTERS* pReqdFilters,
                                    NAV_OUT NAV_UBYTE * pParam_value)
{
    NAV_UBYTE *temp_ptr = NULL;
    NAV_ULONG l_index = 0;
    NAV_USHORT i_count = 0;

    l_index = (NAV_ULONG)(pReqdFilters->filter_type[0]);

    temp_ptr = pParam_value;
    sprintf((char *)pParam_value, "%s", l_filter_type[l_index].filter_type_string_value);

    for(i_count = 1; i_count < pReqdFilters->no_of_values; i_count++)
    {
       temp_ptr += NAV_STRLEN(temp_ptr);

       sprintf((char *)temp_ptr, "%s", NAV_COMMA_SEPERATOR_STR);
       temp_ptr += NAV_STRLEN(NAV_COMMA_SEPERATOR_STR);

       l_index = (NAV_ULONG)(pReqdFilters->filter_type[i_count]);
       sprintf((char *)temp_ptr, "%s", l_filter_type[l_index].filter_type_string_value);
    }
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_SetDefaultFilterObjectforMRDVR
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_SetDefaultFilterObjectforMRDVR(NAV_UBYTE* pFilterStr)
{
    NAV_STRCPY(pFilterStr, NAV_ACTION_REQ_FILTER_ALL_VAL);
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_GetDefaultFilterObjectforMediashare
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_GetDefaultFilterObjectforMediashare(NAV_UBYTE* pFilterStr)
{
    NAV_STRCPY(pFilterStr, NAV_MEDIASHARE_ACTION_REQ_FILTER_ALL_VAL);
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_GetFilterObject
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_GetFilterObject(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value)
{
    NAV_REQD_FILTERS* pReqdFilters = NULL;
    NAV_BOOL is_filter_set = NAV_FALSE;

    NAV_STREAM_OBJECT* pStrObj = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_GetFilterObject");
    NAV_LOG_ENTRY();

    NAV_STRCPY(pParam_name, NAV_FILTER_STR);

    if(CHECK_BIT(bit_mask_browse_params, (NAV_ULONG)NAV_BROWSE_PARAM_FILTER))
    {
        pReqdFilters = pBrowse_params_provided[NAV_BROWSE_PARAM_FILTER].param_generic;

        /*Filters to be set is provided by caller*/
        if((pReqdFilters->no_of_values > 0) && (pReqdFilters->filter_type != NULL))
        {
            NAV_StreamObj_FormFilterString(pReqdFilters, pParam_value);
            is_filter_set = NAV_TRUE;
        }
    }

    if(is_filter_set == NAV_FALSE)
    {
        NAV_StreamObj_LocateStreamObjectByHandle(hStreamObject, &pStrObj);

        NAV_STRCPY(pParam_value, "\0");

        if(pStrObj)
        {
            pStrObj->bitmask_of_pending_params =
                SET_BIT(pStrObj->bitmask_of_pending_params, (NAV_ULONG)NAV_BROWSE_PARAM_FILTER);
        }
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Object ID to be set to Browse request [%s]\n",
                     pParam_value));

    NAV_LOG_EXIT();

}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_GetRequestType
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_GetRequestType(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_GetRequestType");
    NAV_LOG_ENTRY();
    hStreamObject = hStreamObject; /*To avoid PC Lint warnings*/
    NAV_STRCPY(pParam_name, NAV_BROWSE_FLAG_STR);

    if(CHECK_BIT(bit_mask_browse_params, (NAV_ULONG)NAV_BROWSE_PARAM_BROWSE_FLAG))
    {
        if((NAV_ULONG)NAV_BROWSE_METADATA
            == pBrowse_params_provided[NAV_BROWSE_PARAM_BROWSE_FLAG].param_ulong_value)
        {
            NAV_STRCPY(pParam_value, NAV_BROWSE_METADATA_STR);
        }
        else
        {
            NAV_STRCPY(pParam_value, NAV_BROWSE_DIRECT_CHILDREN_STR);
        }
    }
    else
    {
        NAV_STRCPY(pParam_value, NAV_BROWSE_DEFAULT_BROWSE_FLAG);
    }


    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Browse flag to be set to Browse request [%s]\n",
                     pParam_value));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_GetObjectID
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_GetObjectID(
                                NAV_IN  NAV_ULONG  hStreamObject,
                                NAV_IN  NAV_ULONG  bit_mask_browse_params,
                                NAV_IN  NAV_PARAM_VALUE* pBrowse_params_provided,
                                NAV_OUT NAV_UBYTE* pParam_name,
                                NAV_OUT NAV_UBYTE* pParam_value)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_GetObjectID");
    NAV_LOG_ENTRY();
    hStreamObject = hStreamObject; /*To avoid PC Lint warnings*/
    NAV_STRCPY(pParam_name, NAV_OBJECT_ID_STR);

    if(CHECK_BIT(bit_mask_browse_params, (NAV_ULONG)NAV_BROWSE_PARAM_OBJECT_ID))
    {
        NAV_STRCPY(pParam_value,
                    pBrowse_params_provided[NAV_BROWSE_PARAM_OBJECT_ID].param_str_value);
    }
    else
    {
        NAV_STRCPY(pParam_value, NAV_DEFAULT_OBJECT_ID);
    }


    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Object ID to be set to Browse request [%s]\n",
                     pParam_value));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_API_ChangeBrowseParamsInStreamObject
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_API_STATUS NAV_API_ChangeBrowseParamsInStreamObject(
                                NAV_IN ULONG              hStreamObject,
                                NAV_IN ULONG              num_of_browse_params,
                                NAV_IN NAV_BROWSE_PARAM_INFO *	  pbrowseParams)
{
    NAV_API_STATUS nav_status = NAV_STATUS_FEATURE_NOT_SUPPORTED;

    hStreamObject = hStreamObject; /*To avoid PC Lint warnings*/
    num_of_browse_params = num_of_browse_params; /*To avoid PC Lint warnings*/
    pbrowseParams = pbrowseParams;

    return nav_status;
}




/****************************************************************************
*
*  Function Name : NAV_StreamObj_FillPendingParams
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_FillPendingParams(NAV_BROWSE_PARAM browse_param,
                                    NAV_SERVER_TYPE server_type,
                                    NAV_STREAM_OBJECT* pStrObject)
{
    NAV_UBYTE param_value[NAV_MAX_STR_LEN] = {'\0'};
    SYSTEMUTIL_XML_Element_t element_node = NULL;
    SYSTEMUTIL_XML_Node_t  new_node = NULL;
    SYSTEMUTIL_XML_Node_t  old_node = NULL;

    switch(browse_param)
    {
        case NAV_BROWSE_PARAM_FILTER:
            if(NAV_SERVER_TYPE_MEDIASHARE == server_type)
            {
                NAV_StreamObj_GetDefaultFilterObjectforMediashare(param_value);
            }
            else
            {
                NAV_StreamObj_SetDefaultFilterObjectforMRDVR(param_value);
            }

            element_node = SYSTEMUTIL_XML_Document_getElementById(pStrObject->xml_doc, (const NAV_UBYTE *)NAV_FILTER_STR);

            if(element_node)
            {
                SYSTEMUTIL_XML_Document_createTextNode(pStrObject->xml_doc,
                                                     param_value,
                                                     &new_node);
                if(new_node)
                {
                    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Node_replaceChild(
                                                                       &element_node->n,
                                                                       new_node,
                                                                       element_node->n.firstChild,
                                                                       &old_node))
                    {
                        SYSTEMUTIL_XML_Node_free(new_node);
                    }
                    else
                    {
                        SYSTEMUTIL_XML_Node_free(old_node);
                    }
                }
            }

            break;

        default:
            break;
    }
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_HandlePendingParams
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_HandlePendingParams(NAV_STREAM_OBJECT*  pStrObject, NAV_SERVER_TYPE server_type)
{
    NAV_UBYTE shift = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_HandlePendingParams");
    NAV_LOG_ENTRY();

    while(pStrObject->bitmask_of_pending_params)
    {
        if(CHECK_BIT(pStrObject->bitmask_of_pending_params, shift))
        {
            NAV_StreamObj_FillPendingParams((NAV_BROWSE_PARAM)shift, server_type, pStrObject);
        }

        RESET_BIT(pStrObject->bitmask_of_pending_params, shift);

        shift++;
    }
    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_BrowseInvokeFailure
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_BrowseInvokeFailure(
                            NAV_BROWSEMGR_BROWSE_PARAM* pBrowseSession)
{
    NAV_BROWSE_RESPONSE browse_response;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_BrowseInvokeFailure");
    NAV_LOG_ENTRY();

    if(pBrowseSession)
    {
        memset(&browse_response, 0x00 , sizeof(NAV_BROWSE_RESPONSE));

        browse_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        browse_response.p_dlna_object = NULL;

        /*Provide the dummy CB to client*/
        pBrowseSession->browse_callback(
                                    pBrowseSession->session_handle,
                                    (& browse_response),
                                    NAV_BROWSE_NOT_OK, NAV_API_TYPE_BROWSE,
                                    0, pBrowseSession->user_ctx);
        NAV_StreamObj_SemLock();

        NAV_BROWSEMGR_ResetSimulSubSessionParams(pBrowseSession);

        NAV_StreamObj_SemUnLock();
    }

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_CloneXMLFromStreamObject
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_API_STATUS NAV_StreamObj_CloneXMLFromStreamObject(
                                NAV_IN NAV_ULONG       hStreamObject,
                                NAV_OUT SYSTEMUTIL_XML_Document_t* pCloned_xml)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_STREAM_OBJECT* pStrObj = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_CloneXMLFromStreamObject");
    NAV_LOG_ENTRY();

    NAV_StreamObj_SemLock();

    NAV_StreamObj_LocateStreamObjectByHandle(hStreamObject, &pStrObj);

    if(pStrObj)
    {
        *pCloned_xml = (SYSTEMUTIL_XML_Document_t)NAV_XML_CloneDocument(pStrObj->xml_doc);

        if(*pCloned_xml)
        {
            nav_status = NAV_STATUS_OK;
        }
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Unable to locate Stream Object for handle[%d]",
                        hStreamObject));
    }

    NAV_StreamObj_SemUnLock();

    NAV_LOG_EXIT();

    return nav_status;

}



/****************************************************************************
*
*  Function Name : NAV_StreamObj_FillBrowseParamsFromPayload
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_API_STATUS NAV_StreamObj_FillBrowseParamsFromPayload(
                                                NAV_IN NAV_STROBJ_INVOKE_PAYLOAD *pStrObj_invokepayload,
                                                NAV_IN NAV_SERVER_TYPE server_type,
                                                NAV_OUT NAV_BROWSEMGR_BROWSE_PARAM* pBrowseParams)
{
    NAV_STREAM_OBJECT* pStrObj = NULL;

    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_FillBrowseParamsFromPayload");
    NAV_LOG_ENTRY();

    NAV_StreamObj_SemLock();

    NAV_StreamObj_LocateStreamObjectByHandle(pStrObj_invokepayload->hStreamObject, &pStrObj);

    if(pStrObj)
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_CRITICAL,
                        "Stream Object for handle[%d] successfully located address[%x]",
                        pStrObj_invokepayload->hStreamObject, pStrObj));

        NAV_StreamObj_HandlePendingParams(pStrObj, server_type);

        pBrowseParams->browse_callback = pStrObj->client_cb_func;
        pBrowseParams->user_ctx             = pStrObj_invokepayload->user_ctx;

        /*Put it same as of now to coexist with the exisiting code;*/
        pBrowseParams->session_handle = pStrObj_invokepayload->user_ctx;

        nav_status = NAV_STATUS_OK;
    }

    NAV_StreamObj_SemUnLock();

    NAV_LOG_EXIT();

    return nav_status;
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_InvokeBrowse
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_API_STATUS NAV_StreamObj_InvokeBrowse(
                            NAV_BROWSEMGR_BROWSE_PARAM* pBrowse_param,
                            NAV_IN NAV_SERVER_TYPE server_type,
                            NAV_DEVICE* pNav_device,
                            SYSTEMUTIL_XML_Document_t cloned_xml_doc)
{
    NAV_BROWSEMGR_BROWSE_PARAM* pBrowseSession = NULL;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_InvokeBrowse");
    NAV_LOG_ENTRY();

    if( NULL != (pBrowseSession = NAV_BROWSEMGR_GetFreeSubSession(pBrowse_param, BROWSE_HANDLING_TYPE_STREAM_OBJECT_BASED, server_type)))
    {
        NAV_BROWSEMGR_UpdActiveSessionState(
                                pBrowseSession->session_handle,
                                NAV_BRWSR_STATE_SESSION_CREATED);

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_CRITICAL,
                "Got free browse session address: [%x]",
                pBrowseSession));

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_CRITICAL,
                            "user tag fromed from browse session unique ID indx [%x]",
                            pBrowseSession->uniqueid_index));

        if(NAV_EC_SUCCESS ==  NAV_WRAPPER_InvokeAction(pNav_device->upnp_wrap_client_handle,
                                pNav_device->cds_service_handle,
                                pBrowseSession->uniqueid_index,
                                NAV_UPNP_ACTION_BROWSE_STRING,
                                cloned_xml_doc,
                                (SSM_UPNP_Client_Action_cb)NAV_StreamObj_SOAP_UpnpCallBack))
        {
            NAV_BROWSEMGR_UpdActiveSessionState(
                                        pBrowseSession->session_handle,
                                        NAV_BRWSR_STATE_OPR_IN_PROGRESS);

            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                "Successfully initiated Browse Action.on request XML[%x]..",
                cloned_xml_doc));

            nav_status = NAV_STATUS_OK;
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
				"UPNP Invoke action failed on XML doc[%x]",
				cloned_xml_doc));
        }
    }

    if(nav_status != NAV_STATUS_OK)
    {
        NAV_StreamObj_BrowseInvokeFailure(pBrowseSession);
    }

    NAV_LOG_EXIT();
    return nav_status;
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_GetDeviceInformationFromUDN
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_API_STATUS NAV_StreamObj_GetDeviceInformationFromUDN(
                                       NAV_IN     NAV_UBYTE * p_udn,
                                       NAV_IN_OUT NAV_DEVICE* pDevice,
                                       NAV_IN_OUT NAV_SERVER_TYPE* pServer_type)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_GetDeviceInformationFromUDN");
    NAV_LOG_ENTRY();

    if(NAV_STATUS_OK == NAV_DeviceList_GetDeviceInfoFromUDN(
                                                p_udn,
                                                pDevice))
    {
        if(NAV_Verify_Manufacturer_Type(pDevice->device.manufacturer_name))
        {
            *pServer_type = NAV_SERVER_TYPE_MEDIASHARE;
        }
        else
        {
            *pServer_type = NAV_SERVER_TYPE_MRDVR;

        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UDN:%s, device type is [%d]", p_udn, *pServer_type));

        nav_status = NAV_STATUS_OK;
    }

    NAV_LOG_EXIT();

    return nav_status;
}


/******************************************************************************
 *
 *  Function Name : NAV_StreamObj_StreamObjectHandler
 *
 ******************************************************************************/
/*!
 *  \brief    : This is the Navigator handler function used to initiate the browse
 *              request with the device(particular server).
 *              Ref: Application can initiate 3 simultaneous browse operation requests
 *                   with single browse session handle.
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Browser session handle
 *
 *  \return   : NAV_API_STATUS
 *                 NAV_STATUS_OK - Successfully destroyed/reset browser session
 *                 NAV_STATUS_NOT_OK - Failed to delete browser session
 ******************************************************************************/
NAV_API_STATUS NAV_StreamObj_StreamObjectHandler(NAV_INT_PAYLOAD_TYPE type, void *pParam, void *ret_handle)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_STROBJ_INVOKE_PAYLOAD *pStrObj_invokepayload = (NAV_STROBJ_INVOKE_PAYLOAD *)pParam;
    NAV_BROWSEMGR_BROWSE_PARAM browse_param = {0};
    NAV_SERVER_TYPE server_type = NAV_SERVER_TYPE_INVALID;
    SYSTEMUTIL_XML_Document_t cloned_xml_doc = NULL;
    NAV_DEVICE* pDevice = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_StreamObjectHandler");
    NAV_LOG_ENTRY();

    type = type; /*To avoid PC Lint warnings*/
    ret_handle = ret_handle;/*To avoid PC Lint warnings*/

    pDevice = (NAV_DEVICE*)NAV_PORT_malloc(sizeof(NAV_DEVICE));

    if(pDevice != NULL)
    {
         memset(pDevice, 0x00, sizeof(NAV_DEVICE));

         if(NAV_STATUS_OK != NAV_StreamObj_GetDeviceInformationFromUDN(
                                                     pStrObj_invokepayload->device_udn,
                                                     pDevice,
                                                     &server_type))
         {   }
         else
             {
     
             NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"GOT UDNN:%s,  serv handle [%x], clent handle [%x]", pDevice->device.udn,
                 pDevice->cds_service_handle, pDevice->upnp_wrap_client_handle));
             }
         if(NAV_STATUS_OK != NAV_StreamObj_FillBrowseParamsFromPayload(
                                                             pStrObj_invokepayload,
                                                             server_type,
                                                             &browse_param))
         {   }
         else if(NAV_STATUS_OK !=  NAV_StreamObj_CloneXMLFromStreamObject(
                                                 pStrObj_invokepayload->hStreamObject,
                                                 &cloned_xml_doc))
         {   }
         else if(NAV_STATUS_OK !=  NAV_StreamObj_InvokeBrowse(
                                             &browse_param,
                                             server_type,
                                             pDevice,
                                             cloned_xml_doc))
         {   }
         else
         {
             nav_status = NAV_STATUS_OK;
         }
     
         if(NAV_STATUS_OK != nav_status)
         {
             if(cloned_xml_doc)
             {
                 /*Since Invoke operation ahs failed, Free action request XML doc*/
                 SYSTEMUTIL_XML_Document_free(cloned_xml_doc);
             }
         }
         if(NULL != pStrObj_invokepayload)
         {
             /*Free the payload memory*/
             NAV_PORT_free(pStrObj_invokepayload);
             pStrObj_invokepayload = NULL;
         }

         /*Free the device memory*/
         NAV_PORT_free(pDevice);
         pDevice = NULL;

    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d", nav_status));
    NAV_LOG_EXIT();

    return nav_status;
}



/****************************************************************************
*
*  Function Name : NAV_API_FreeStreamObject
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void NAV_API_FreeStreamObject(NAV_IN NAV_ULONG handle)

{
    NAV_STREAM_OBJECT* pStreamObj = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_API_FreeStreamObject");
    NAV_LOG_ENTRY();

    NAV_StreamObj_SemLock();

    NAV_StreamObj_LocateStreamObjectByHandle(
                                        handle, &pStreamObj);

    if(pStreamObj != NULL)
    {
        NAV_StreamObj_FreeStreamObject(pStreamObj);
    }


    NAV_StreamObj_SemUnLock();

    NAV_LOG_EXIT();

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
NAV_API_STATUS NAV_API_InvokeStreamObjectBrowseAction(
                            NAV_IN NAV_ULONG        hStreamObject,
                            NAV_IN NAV_ULONG 		device_id,
                            NAV_IN NAV_UBYTE*       device_udn,
                            NAV_IN NAV_ULONG 		user_cookie)
{
    OS_STATUS os_status = OS_FAILURE;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_INT_PAYLOAD nav_task_payload;
    NAV_STROBJ_INVOKE_PAYLOAD* pEvent_payload = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_API_InvokeStreamObjectBrowseAction");
    NAV_LOG_ENTRY();

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_CRITICAL,
                "Stream Object INVOKE called for device ID[%d], UDN[%s], user cookie[%d]",
                device_id, device_udn,  user_cookie));

    pEvent_payload = NAV_PORT_malloc(sizeof(NAV_STROBJ_INVOKE_PAYLOAD));

    if(NULL != pEvent_payload)
    {
        memset(pEvent_payload, 0, sizeof(NAV_STROBJ_INVOKE_PAYLOAD));

        pEvent_payload->hStreamObject = hStreamObject;
        pEvent_payload->user_ctx          = user_cookie;
        pEvent_payload->device_id  = device_id;

        if(NAV_STRLEN(device_udn) > NAV_MAX_UDN_LEN)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "UDN value passed in the paylaod is of length [%d] more than MAX allowed [%d]",
                        NAV_STRLEN(device_udn), NAV_MAX_UDN_LEN));
        }
        NAV_STRNCPY(pEvent_payload->device_udn, device_udn, NAV_STRLEN(device_udn));

        nav_task_payload.type           = NAV_INT_PAYLOAD_TYPE_INVOKE_STREAM_OBJECT;
        nav_task_payload.pHandler_param = (void *) pEvent_payload;
        nav_task_payload.handler        = NAV_StreamObj_StreamObjectHandler;

        os_status = OSQEasyPost(&nav_task_payload, sizeof(NAV_INT_PAYLOAD),
                                NAV_EV_QUEUE, OSGetTaskID(),NAV_TASK_ID, NAV_EV_NEW_WORK);

        if(OS_NO_ERR == os_status)
        {
            nav_status = NAV_STATUS_OK;
        }
        else
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Posting Event NAV_INT_PAYLOAD_TYPE_INVOKE_STREAM_OBJECT failed (%d - handle:0x%x)",
                        os_status, pEvent_payload->hStreamObject));

            NAV_PORT_free(pEvent_payload);
        }
    }
    NAV_LOG_EXIT();

    return nav_status;
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_PrepareValuesSetbyCaller
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static void NAV_StreamObj_PrepareValuesSetbyCaller(
                            NAV_IN NAV_ULONG             num_of_browse_params,
                            NAV_IN NAV_BROWSE_PARAM_INFO *pbrowseParams,
                            NAV_IN_OUT NAV_ULONG        *pMask_of_values_set,
                            NAV_IN_OUT NAV_PARAM_VALUE  *pParam_value)
{
    NAV_ULONG l_index = 0;
    NAV_BROWSE_PARAM   param_provided = NAV_BROWSE_PARAM_NONE;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_PrepareValuesSetbyCaller");
    NAV_LOG_ENTRY();

    for(l_index = 0; l_index < num_of_browse_params; l_index++)
    {
        param_provided = pbrowseParams[l_index].param_name;

        *pMask_of_values_set = SET_BIT(*pMask_of_values_set, (NAV_ULONG)param_provided);

        pParam_value[param_provided] = pbrowseParams[l_index].param_value;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                   "Param Values set by APP bitmask 0x[%x]\n",
                    *pMask_of_values_set));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_StreamObj_SetValuesToRequestXML
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_API_STATUS NAV_StreamObj_SetValuesToRequestXML(
                            NAV_IN NAV_ULONG hStreamObject,
                            NAV_IN NAV_ULONG mask_of_values_set,
                            NAV_IN NAV_PARAM_VALUE* pParams_provided)
{
    SYSTEMUTIL_XML_Element_t xml_element = NULL;
    NAV_ULONG l_index = 0;
    NAV_API_STATUS      nav_status = NAV_STATUS_OK;
    NAV_UBYTE param_name[NAV_MAX_STR_LEN] = {'\0'};
    NAV_UBYTE param_value[NAV_MAX_STR_LEN] = {'\0'};
    NAV_STREAM_OBJECT* pStrObj = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_SetValuesToRequestXML");
    NAV_LOG_ENTRY();

    NAV_StreamObj_SemLock();

    NAV_StreamObj_LocateStreamObjectByHandle(hStreamObject, &pStrObj);

    if(pStrObj == NULL)
    {
        NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                       "unable to lcoate the xstream obhject with handle 0x[%x]\n",
                        hStreamObject));

    }
    else if(NAV_STATUS_OK != NAV_XML_AppendNewChildElementNS(
                                                    (SYSTEMUTIL_XML_Node_t)pStrObj->xml_doc,
                                                     (const NAV_UBYTE *)NAV_UPNP_ACTION_BROWSE_STRING,
                                                     (const NAV_UBYTE *)NAV_XML_ATTR_NS_NAME_STR,
                                                     (const NAV_UBYTE *)NAV_XML_ATTR_NS_CDS_VALUE_STR,
                                                     &xml_element))
    {}
    else
    {
        l_index = 0;

        while((NAV_StreamObj_BrowseRequestConstructor[l_index] != NULL)
            && (NAV_STATUS_OK == nav_status))
        {
            NAV_StreamObj_BrowseRequestConstructor[l_index](
                                                        hStreamObject,
                                                        mask_of_values_set,
                                                        pParams_provided,
                                                        param_name,
                                                        param_value);

            nav_status = NAV_XML_AppendChildElementAndTextNode(
                                        (SYSTEMUTIL_XML_Node_t)xml_element,
                                         param_name,
                                         param_value,
                                         NULL);
            l_index++;
        }
    }

    NAV_StreamObj_SemUnLock();
    NAV_LOG_EXIT();

    return nav_status;
}


/****************************************************************************
*
*  Function Name : NAV_API_SetBrowseParamsInStreamObject
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_API_STATUS NAV_API_SetBrowseParamsInStreamObject(
                                NAV_IN NAV_ULONG                hStreamObject,
                                NAV_IN NAV_ULONG                num_of_browse_params,
                                NAV_IN NAV_BROWSE_PARAM_INFO    *pbrowseParams)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_ULONG mask_of_values_set = 0x00;
    NAV_PARAM_VALUE pBrowseparamvalue[NAV_BROWSE_PARAM_MAX];

    NAV_LOG_DECLARE_FUNCTION("NAV_API_SetBrowseParamsInStreamObject");
    NAV_LOG_ENTRY();

    if((hStreamObject == NAV_STROBJ_INVALID_HANDLE)
        || (pbrowseParams == NULL)
        || (num_of_browse_params > (NAV_ULONG)NAV_BROWSE_PARAM_MAX))
    {
        return NAV_STATUS_INVALID_PARAMS;
    }

    NAV_StreamObj_PrepareValuesSetbyCaller(num_of_browse_params, pbrowseParams, &mask_of_values_set, pBrowseparamvalue);

    nav_status = NAV_StreamObj_SetValuesToRequestXML(hStreamObject, mask_of_values_set, pBrowseparamvalue);

    NAV_LOG_EXIT();

    return nav_status;
}

/****************************************************************************
*
*  Function Name : FindFreeStreamObjectSession
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_STREAM_OBJECT* FindFreeStreamObjectSession(NAV_ULONG *io_index)
{
    NAV_ULONG l_index = 0;
    NAV_STREAM_OBJECT *ret_stream_object = NULL;

    ret_stream_object = &stream_objects_db[l_index];

    for(; l_index < (NAV_UINT32)NAV_MAX_STREAM_OBJECTS; l_index++)
    {
        if( NAV_FALSE == ret_stream_object->in_use)
        {
            *io_index = l_index;
            return ret_stream_object;
        }
    	ret_stream_object++;
    }

    return (NAV_STREAM_OBJECT *)NULL;
}
/****************************************************************************
*
*  Function Name : NAV_API_CreateStreamObjectForBrowse
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
NAV_API_STATUS  NAV_API_CreateStreamObjectForBrowse(
                            NAV_IN      NAV_StreamObj_BrowseCallBackFn  client_cb_fp,
                            NAV_OUT     NAV_ULONG*             hStreamObject)
{
    NAV_ULONG l_index = 0;
    NAV_ULONG unique_handle = NAV_STROBJ_INVALID_HANDLE;
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_STREAM_OBJECT* stream_object_session = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_API_CreateStreamObjectForBrowse");
    NAV_LOG_ENTRY();

    if((client_cb_fp == NULL) || (hStreamObject == NULL))
    {
        return NAV_STATUS_NOT_OK;
    }

    NAV_StreamObj_SemLock();

    stream_object_session = FindFreeStreamObjectSession(&l_index);

    if(stream_object_session == NULL)
    {
        NAV_LOG_CRITICAL((
                        NAV_TRACE_INFO_CRITICAL,
                        "No More free stream objects left"));
        nav_status = NAV_STATUS_NOT_OK;
    }
    else
    {
        NAV_StreamObj_CreateUniqueHandle(l_index, &unique_handle);

        stream_object_session->in_use               = NAV_TRUE;
        stream_object_session->opr_type             = NAV_OPR_TYPE_BROWSE;
        stream_object_session->handle               = unique_handle;
        stream_object_session->client_cb_func       = client_cb_fp;

        if(NAV_STATUS_OK != NAV_StrObj_CreatePartialBrowseXML(&stream_object_session->xml_doc))
        {
            NAV_StreamObj_FreeStreamObject(stream_object_session);
            nav_status = NAV_STATUS_NOT_OK;
        }
        else
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                           "Stream Object Created for browse at index [%d], unique handle [%x]\n",
                            l_index, unique_handle));

            *hStreamObject = unique_handle;
        }
    }

    NAV_StreamObj_SemUnLock();

    NAV_LOG_EXIT();

    return nav_status;
}


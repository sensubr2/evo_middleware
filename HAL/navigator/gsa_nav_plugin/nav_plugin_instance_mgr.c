/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA Navigator Plugin
*  Task/Module Name    : Plugin Instance Manager implementation
*  File Name           :
*  Author              : Megha Gupta
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ucos.h"


#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"


#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"

/* General includes */
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "memman_common.h"
#include "memman_api.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_common.h"
#include "systemconfig.h"
#include "diag_log.h"
#include "memman.h"

/* API includes */
#include "gsa.h"
#include "gsa_plugin.h"

/* Internal Includes */
#include "parambagtypes.h"
#include "parambagapi.h"

#include "navt_port.h"
#include "navitypes.h"
#include "naviapi.h"


#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_ctx.h"
#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "navtools.h"

#include "content_util.h"

#include "navigator_internal.h"
#include "navigator_port.h"
#include "nav_plugin_util.h"
#include "nav_plugin_instance_mgr.h"
#include "nav_plugin_int.h"
#include "nav_plugin.h"

#ifdef ENABLE_SERIES_COLLAPSE_SUPPORT
/*CQ1477913 : RootContainerBrowse*/
#include "navstreamobjectapi.h"
#endif
/*Below is only for test; to be enabled for dummy plugin*/
/*char g_global_udn[256]={'\0'};*/
#ifdef ENABLE_SERIES_COLLAPSE_SUPPORT

#define INDX_IN_LIMIT(indx)    ((indx >= 0) && (indx < NAV_STROBJ_MAX_SIMULTANEOUS_REQUESTS))
#define HANDLE_MATCHED(hA, hB) (hA == hB)
#endif

static NAV_PGN_UNIQUE_HANDLE f_nav_pgn_handle_list[NAV_PGN_MAX_SEARCH_SESSIONS];
static NAV_SRH_PGN_INSTANCE  f_nav_srh_plugin_instance[NAV_SRH_PGN_MAX_INSTANCES];
static NAV_PLUGINTYPE_PROPERTY f_nav_srh_plugin_property[NAV_PGN_INSTANCE_MGR_SERVERTYPE_MAX];

SYSTEMUTIL_CTX_Context f_nav_plugin_context;

NAV_OPERATION_HANDLE f_nav_session_handle = NAV_OP_INVALID_HANDLE;

static NAV_OPERATION_HANDLE f_discovery_session_id[NAV_PGN_INSTANCE_MGR_SERVERTYPE_MAX];

/*For synchronous retrieval of results through GSA*/
OS_EVENT*            f_sem            = NULL;

/*Semaphore to rpotect global variables of plugin instance manager*/
static SYSTEMUTIL_THR_Mutex_t            f_nsp_sync_mutex;

/*Plugin memory pool hande*/
static MEMMAN_API_MemoryPoolHandle *f_nav_plugin_mempoolhandle = NULL;

#define GET_SSN_INDEX(num) (num & ~NAV_SRH_PGN_SSN_INDX_MASK)
#define RESET_STATE_BIT(cur_state, state_to_reset) (cur_state &= ~state_to_reset)

/*Browse requiered for Phase 2*/
#ifdef ENABLE_SERIES_COLLAPSE_SUPPORT
/*CQ1477913 : RootContainerBrowse*/
static NAV_PGN_STREAM_OBJECT_INFO f_stream_objects[NAV_PGN_MAX_STREAM_OBJECTS];

static NAV_PGN_STREAM_OBJECT_REQUEST_INFO f_nav_pgn_streamobj_request_info[NAV_STROBJ_MAX_SIMULTANEOUS_REQUESTS];

static void NAV_Plugin_Mgr_InitStreamObjects(void);

static void NAV_Plugin_Mgr_InitStreamObjectsInfoDB();

static void NAV_Plugin_Mgr_InitStreamObjectRequestInfoDB();

static void NAV_Plugin_Mgr_DestroyBrowseStreamObject(NAV_ULONG handle);

static NAV_ULONG NAV_Plugin_Mgr_GetStreamObjectHandleByType(NAV_PGN_STREAM_OBJECT_TYPE type);

static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_BrowseDevice(NAV_ULONG device_id,NAV_UBYTE* device_udn);

static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_GetPVRContainerID(NAV_BROWSE_RESPONSE* pBrowse_response,
                                                           NAVT_STRING container_id);

static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_UpdatePVRContainerID(NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                                              NAV_BROWSE_RESPONSE * pBrowse_response);

static NAV_PGN_STREAM_OBJECT_REQUEST_INFO* NAV_Plugin_Mgr_GetBrowseRequestSlotByUserCookie(NAV_ULONG user_cookie);

static NAV_PGN_INT_STATUS  NAV_Plugin_Mgr_PerformBrowseAction(NAV_ULONG hStreamObject,NAV_ULONG device_id,
                                                              NAV_UBYTE* device_udn);

static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_AllocateNewBrowseStreamObject(NAV_ULONG handle,
                                                        NAV_PGN_STREAM_OBJECT_TYPE type);

static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_CreateBrowseStreamObject(NAV_ULONG* pHandle);

static NAV_API_STATUS  NAV_Plugin_BrowseCB(
                              NAV_ULONG   browse_session_handle,
                              void *browse_response,
                              NAV_STROBJ_BROWSE_NOTIFY_TYPE ntfy_type,
                              NAV_STROBJ_API_TYPE api_type,
                              NAV_INT32 upnp_error_code,
                              NAV_STROBJ_USER_COOKIE user_ctx);


#endif




NAV_BOOL NAV_Plugin_CheckifParentDiscoverySession( 	NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type,
														NAV_OPERATION_HANDLE op_handle);
														
void NAV_Plugin_SetParentDiscoverySessionHandleForServerType( NAV_OPERATION_HANDLE original_disc_handle,
																NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type);
																

/**********STATIC FUNCTION DECLARATIONS START**********************/
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_NewMRDVRServer(NAV_SRH_PGN_INSTANCE* pPgn_instance);

static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_NewMediashareServer(NAV_SRH_PGN_INSTANCE* pPgn_instance);

static void NAV_Plugin_Mgr_HandleNewDevice (void* pPayload);
static void NAV_Plugin_Mgr_HandleDeviceDown(void* pPayload);
static void NAV_Plugin_Mgr_HandleDeviceUpdate(void* pPayload);
static void NAV_Plugin_Mgr_HandleDeviceList (void* pPayload) ;

static void NAV_Plugin_Mgr_NewPluginInstance(
                        NAV_PARTIAL_DEVICE_INFO* pNav_partial_dev_info);

static void NAV_Plugin_Mgr_HandlePendingOperations(NAV_SRH_PGN_INSTANCE*   pPgn_instance);

static void NAV_Plugin_Mgr_EnterPluginInstance(
                        NAV_SRH_PGN_INSTANCE*   pPgn_instance);

static void NAV_Plugin_Mgr_SetPluginInstanceState(
                        NAV_SRH_PGN_INSTANCE*   pPgn_instance,
                        NAV_UINT32 pgn_state);

/*CQ01461654*/
static void NAV_Plugin_Mgr_DestroyPlgnInstanceWithId(NAV_SRH_PGN_INSTANCE* pPgn_instance);

static void NAV_Plugin_Mgr_DestroyPlgnInstaceWithServerType(NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type);

static NAV_BOOL NAV_Plugin_IsServerTypeValid(NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type);

static NAV_PGN_INSTANCE_MGR_SERVERTYPE NAV_Plugin_GetServerTypeFromDiscMonitorMode(NAV_DEVICE_MONITORED mon_mode);

/**********STATIC FUNCTION DECLARATIONS END**********************/

//NAV_DeviceDiscoveryCallBackFn &NAV_Search_Plugin_NotifyDeviceDiscoveryStatusCB;


NAV_PGN_UTIL_STATE_HANDLER discoveryCBHandlers[] =
{
    {NAV_DEV_ADDED_COMPATIBLE,       NAV_Plugin_Mgr_HandleNewDevice},
    {NAV_DEV_REMOVED,                NAV_Plugin_Mgr_HandleDeviceDown},
    {NAV_DEV_UPDATE,                 NAV_Plugin_Mgr_HandleDeviceUpdate},
    {NAV_DEV_RETRIEVE_LIST,          NAV_Plugin_Mgr_HandleDeviceList},
    {NAV_DEV_DISCOVERY_TIMEOUT,      NULL},
    {NAV_DEV_DISCOVERY_FAILED,       NULL},
    {NAV_DEV_DISCOVERY_STOPPED,      NULL}
};



#ifdef NAV_MEMORY_LEAK_ANALYSIS

/****************************************************************************
*
*  Function Name : NAV_Plugin_Malloc_Dbg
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
void *NAV_Plugin_Malloc_Dbg(uint32_t size, char* file_name, NAV_ULONG line_no)
{
    uint32_t *ptr = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Malloc_Dbg");
    NAV_LOG_ENTRY();

    do
    {
        ptr = NAV_PORT_malloc_Dbg(size, file_name, line_no);
        if(!ptr)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "NAV_PORT_malloc failed"));
        }

    }while(0);

    NAV_LOG_EXIT();

    return (void *)ptr;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_SysCtxMalloc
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
void *NAV_Plugin_SysCtxMalloc(uint32_t size)
{
    uint32_t *ptr = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_SysCtxMalloc");
    NAV_LOG_ENTRY();

    do
    {
        ptr = MEMMAN_API_AllocStaticP(f_nav_plugin_mempoolhandle, size);
        if(!ptr)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "NAV_Plugin_SysCtxMalloc failed"));
        }

    }while(0);

    NAV_LOG_EXIT();

    return (void *)ptr;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Free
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
SYSTEM_STATUS NAV_Plugin_Free(void *ptr)
{
    NAV_PORT_free(ptr);

    return MEMMAN_API_STATUS_OK;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_SysCtxFree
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
SYSTEM_STATUS NAV_Plugin_SysCtxFree(void *ptr)
{
   SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_SysCtxFree");
    NAV_LOG_ENTRY();

    sys_status = MEMMAN_API_FreeStaticP(f_nav_plugin_mempoolhandle, ptr);

    if(MEMMAN_API_STATUS_OK != sys_status)
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "MEMMAN_API_FreeStaticP failed sys_status 0x%x",
                        sys_status));
    }

    NAV_LOG_EXIT();

    return sys_status;
}



#else

/****************************************************************************
*
*  Function Name : NAV_Plugin_Malloc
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
void *NAV_Plugin_Malloc(NAV_UINT32 size)
{
    NAV_UINT32 *ptr = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Malloc");
    NAV_LOG_ENTRY();

    do
    {
        ptr = MEMMAN_API_AllocStaticP(f_nav_plugin_mempoolhandle, (uint32_t)size);
        if(!ptr)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "MEMMAN_API_AllocStaticP failed"));
        }

    }while(0);

    NAV_LOG_EXIT();

    return (void *)ptr;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Free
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
SYSTEM_STATUS NAV_Plugin_Free(void *ptr)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Free");

    sys_status = MEMMAN_API_FreeStaticP(f_nav_plugin_mempoolhandle, ptr);

    if(MEMMAN_API_STATUS_OK != sys_status)
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "MEMMAN_API_FreeStaticP failed sys_status 0x%x",
                        sys_status));
    }

    return sys_status;
}

#endif


/****************************************************************************
*
*  Function Name : NAV_Plugin_PrintMsg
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
static int NAV_Plugin_PrintMsg(char *msg)
{

    return 0;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_PrintError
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
static int NAV_Plugin_PrintError(char *msg)
{

    return 0;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_MutexInit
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
static NAV_PGN_INT_STATUS NAV_Plugin_MutexInit(void)
{
    SYSTEM_STATUS init_status;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_MutexInit");
    NAV_LOG_ENTRY();

    init_status = SYSTEMUTIL_THR_MutexInit(
                                        &f_nsp_sync_mutex,
                                        NULL,
                                        NULL );
    if(init_status != SYSTEMUTIL_STATUS_OK)
    {
        NAV_LOG_WARNING((
                        NAV_TRACE_INFO_WARNING,
                        "Not Able to init mutex f_nsp_sync_mutex: 0x[%x]: FAILURE",
                        init_status));
    }

    int_status = (init_status == SYSTEMUTIL_STATUS_OK) ? NAV_PGN_STATUS_OK : NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_EXIT();

    return(int_status);
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_MutexLock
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
static void NAV_Plugin_MutexLock(void)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_MutexLock");

    sys_status = SYSTEMUTIL_THR_MutexLock(&f_nsp_sync_mutex);

    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        NAV_LOG_WARNING((
                        NAV_TRACE_INFO_WARNING,
                        "Not Able to Lock mutex f_nsp_sync_mutex: 0x[%x]: FAILURE",
                        sys_status));
    }
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_MutexUnlock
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
static void NAV_Plugin_MutexUnlock(void)
{
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_MutexUnlock");

    sys_status = SYSTEMUTIL_THR_MutexUnlock(&f_nsp_sync_mutex);

    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        NAV_LOG_WARNING((
                        NAV_TRACE_INFO_WARNING,
                        "Not Able to UNLock mutex f_nsp_sync_mutex: 0x[%x]: FAILURE",
                        sys_status));
    }
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_MutexDestroy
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
static void NAV_Plugin_MutexDestroy(void)
{
    SYSTEM_STATUS term_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_MutexInit");
    NAV_LOG_ENTRY();

    term_status = SYSTEMUTIL_THR_MutexDestroy(&f_nsp_sync_mutex);

    if(SYSTEMUTIL_STATUS_OK != term_status)
    {
        NAV_LOG_WARNING((
                        NAV_TRACE_INFO_WARNING,
                        "Not Able to Destroy mutex f_nsp_sync_mutex: 0x[%x]: FAILURE",
                        term_status));
    }

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_InitSrhSessionHandles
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
* Unique handle given will have
   LSB byte    - Index in the handles list, Helping quicker Decoding
   3 MSB bytes - Unique number, hence helping each handle generated to be unique and also helps
                 in identifying closed handles if passed */
/******************************************************************************/
static void NAV_Plugin_InitSrhSessionHandles(void)
{
    NAV_UINT32 ssn_indx = 0;

    for(ssn_indx = 0; ssn_indx < NAV_PGN_MAX_SEARCH_SESSIONS; ssn_indx++)
    {
        f_nav_pgn_handle_list[ssn_indx].real_handle = NULL;
        f_nav_pgn_handle_list[ssn_indx].unique_handle = NAV_PLUGIN_INVALID_HANDLE;
        f_nav_pgn_handle_list[ssn_indx].state = NAV_PGN_HANDLE_FREE;
    }
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_ShutDown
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
static void NAV_Plugin_Mgr_DestroyAllInstances(void)
{
    NAV_USHORT pgn_instance_indx = 0;
    NAV_SRH_PGN_INSTANCE* pPgn_instance = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_DestroyAllInstances");
    NAV_LOG_ENTRY();

    for(pgn_instance_indx = 0; pgn_instance_indx < NAV_SRH_PGN_MAX_INSTANCES; pgn_instance_indx++)
    {
        pPgn_instance = &f_nav_srh_plugin_instance[pgn_instance_indx];

        NAV_Plugin_Mgr_EnterPluginInstance(pPgn_instance);


        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Setting the state of pPgn_instance[%p] to NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING",
                        pPgn_instance));

        NAV_Plugin_Mgr_SetPluginInstanceState(
                                        pPgn_instance,
                                        NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING);

        NAV_Plugin_Mgr_LeavePluginInstance(pPgn_instance);
    }

    /*Browse requiered for Phase 2*/
#ifdef ENABLE_SERIES_COLLAPSE_SUPPORT
	/*CQ1477913 : RootContainerBrowse*/
    /*Derstroy all stream objects*/
    for(pgn_instance_indx = 0; pgn_instance_indx < NAV_PGN_MAX_STREAM_OBJECTS; pgn_instance_indx++)
    {
        if(f_stream_objects[pgn_instance_indx].h_str_obj != NAV_STROBJ_INVALID_HANDLE)
        {
            NAV_API_FreeStreamObject(f_stream_objects[pgn_instance_indx].h_str_obj);
            NAV_Plugin_Mgr_DestroyBrowseStreamObject(f_stream_objects[pgn_instance_indx].h_str_obj);
        }
    }
#endif
    NAV_LOG_EXIT();
}






/****************************************************************************
*
*  Function Name : NAV_Plugin_ShutDown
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
void NAV_Plugin_ShutDown()
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_ShutDown");
    NAV_LOG_ENTRY();

    if(f_nav_session_handle != NAV_OP_INVALID_HANDLE)
    {
        NAVIGATOR_API_DestroySearchSession(f_nav_session_handle);
        f_nav_session_handle = NAV_OP_INVALID_HANDLE;
    }

    NAV_Plugin_Mgr_DestroyAllInstances();

    NAV_Plugin_MutexDestroy();


    SYSTEMUTIL_CTX_ContextDestroy(f_nav_plugin_context);
    SYSTEMLOCATOR_Term();
    SYSTEMUTIL_DLIST_Term();
    SYSTEMSTRING_Term();

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "All DLNA Plugin instances destroyed"));

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_DeAllocatePluginInstanceproperties
*
******************************************************************************/
/*!
*  \brief : This function deallocates all memory allocated for the plugin instance
*           properties.Plugin properties include server UDN, search and sort
*           capabilities of server.
*  \param[in] : pPgn_instance: Pointer to the plugin instance whose properties
*                               are to be destroyed
*
*  \param[out] : None
*  \return : None
*
******************************************************************************/
static void NAV_Plugin_Mgr_DeAllocatePluginInstanceproperties(
                                NAV_SRH_PGN_INSTANCE* pPgn_instance)
{
    if(pPgn_instance != NULL)
    {
        if(pPgn_instance->pgn_prop.server_udn != NULL)
        {
            NAV_Plugin_Free(pPgn_instance->pgn_prop.server_udn);
        }

        if(pPgn_instance->pgn_prop.search_capabilities!= NULL)
        {
            NAV_Plugin_Free(pPgn_instance->pgn_prop.search_capabilities);
        }

        if(pPgn_instance->pgn_prop.sort_capabilities != NULL)
        {
            NAV_Plugin_Free(pPgn_instance->pgn_prop.sort_capabilities);
        }
    }
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_ReSetSearchSessionState
*
******************************************************************************/
/*!
*  \brief : This function initialises the plugin instance properties if not already .
*           initialised. Plugin properties include server UDN, search and sort
*           capabilities of server.
*  \param[in] : pNav_partial_dev_info: IN: Partial device info of device detected.
*
*  \param[out] : ppPgn_instance: Pointer to the initialised plugin instance.
*  \return : found status of plugin instance - existing/ new/ not found
*
******************************************************************************/
void NAV_Plugin_Mgr_ReSetSearchSessionActiveState(
                        NAV_SRH_PGN_SEARCH_SESSION*   pSrh_session)
{
    NAV_PLUGIN_SEARCH_QUERY_STATE searchq_state;
    NAV_PLUGIN_RETRIEVE_QUERY_STATE retrq_state;

    NAV_Plugin_MutexLock();
    searchq_state = pSrh_session->search_ssn_state.search_query_state.query_state.searchq_state;
    retrq_state = pSrh_session->search_ssn_state.retrieve_query_state.query_state.retrieveq_state;

    if(((searchq_state == NAV_PLUGIN_SEARCH_QUERY_STATE_UNDEF)
            || (searchq_state == NAV_PLUGIN_SEARCH_QUERY_STATE_NONE))
        && (( retrq_state == NAV_PLUGIN_RETRIEVE_QUERY_STATE_UNDEF)
            || ( retrq_state == NAV_PLUGIN_RETRIEVE_QUERY_STATE_NONE)))
    {
        RESET_STATE_BIT(pSrh_session->ssn_state, NAV_SRH_SSN_STATE_ACTIVE);
    }

    NAV_Plugin_MutexUnlock();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_SetSearchSessionState
*
******************************************************************************/
/*!
*  \brief : This function initialises the plugin instance properties if not already .
*           initialised. Plugin properties include server UDN, search and sort
*           capabilities of server.
*  \param[in] : pNav_partial_dev_info: IN: Partial device info of device detected.
*
*  \param[out] : ppPgn_instance: Pointer to the initialised plugin instance.
*  \return : found status of plugin instance - existing/ new/ not found
*
******************************************************************************/
void NAV_Plugin_Mgr_SetSearchSessionState(
                    NAV_SRH_PGN_SEARCH_SESSION*   pSrh_session,
                    NAV_UINT32 ssn_state)
{
    NAV_Plugin_MutexLock();
    pSrh_session->ssn_state |= ssn_state;
    NAV_Plugin_MutexUnlock();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_ReSetPluginInstanceState
*
******************************************************************************/
/*!
*  \brief : This function initialises the plugin instance properties if not already .
*           initialised. Plugin properties include server UDN, search and sort
*           capabilities of server.
*  \param[in] : pNav_partial_dev_info: IN: Partial device info of device detected.
*
*  \param[out] : ppPgn_instance: Pointer to the initialised plugin instance.
*  \return : found status of plugin instance - existing/ new/ not found
*
******************************************************************************/
static void NAV_Plugin_Mgr_ReSetPluginInstanceState(
                        NAV_SRH_PGN_INSTANCE*   pPgn_instance,
                        NAV_UINT32 pgn_state)
{
    NAV_Plugin_MutexLock();
    pPgn_instance->pgn_state &= ~pgn_state;
    NAV_Plugin_MutexUnlock();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_SetPluginInstanceState
*
******************************************************************************/
/*!
*  \brief : This function initialises the plugin instance properties if not already .
*           initialised. Plugin properties include server UDN, search and sort
*           capabilities of server.
*  \param[in] : pNav_partial_dev_info: IN: Partial device info of device detected.
*
*  \param[out] : ppPgn_instance: Pointer to the initialised plugin instance.
*  \return : found status of plugin instance - existing/ new/ not found
*
******************************************************************************/
static void NAV_Plugin_Mgr_SetPluginInstanceState(
                        NAV_SRH_PGN_INSTANCE*   pPgn_instance,
                        NAV_UINT32 pgn_state)
{
    NAV_Plugin_MutexLock();
    pPgn_instance->pgn_state |= pgn_state;
    NAV_Plugin_MutexUnlock();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_LeaveSearchSession
*
******************************************************************************/
/*!
*  \brief : This function initialises the plugin instance properties if not already .
*           initialised. Plugin properties include server UDN, search and sort
*           capabilities of server.
*  \param[in] : pNav_partial_dev_info: IN: Partial device info of device detected.
*
*  \param[out] : ppPgn_instance: Pointer to the initialised plugin instance.
*  \return : found status of plugin instance - existing/ new/ not found
*
******************************************************************************/
void NAV_Plugin_Mgr_LeaveSearchSession(
                        NAV_SRH_PGN_SEARCH_SESSION*   pSrh_session)
{
    NAV_SRH_PGN_INSTANCE *pPgn_instance;
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_LeaveSearchSession");
    NAV_LOG_ENTRY();

    NAV_Plugin_MutexLock();

    /*Decrement the reference count*/
    if(pSrh_session->reference_count == 0)
    {

        NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "Search session reference count is already zero;"
                        "THERE IS A PROBLEM"));
    }
    pSrh_session->reference_count--;
    if(pSrh_session->reference_count == 0)
    {
        /*Check if any pending operation si there*/
        if(!(pSrh_session->ssn_state & NAV_SRH_SSN_STATE_ACTIVE)
            && ((pSrh_session->ssn_state & NAV_SRH_SSN_STATE_CLOSE_PENDING)
                ||(pSrh_session->ssn_state & NAV_SRH_SSN_STATE_DESTROY_PENDING)))
        {
            /* Since pSrh_session is freed inside DestroySearchSession, intermittently
               crash issue was seen for accessing pSrh_session->pgn_instance_handle.
               To avoid this, instance handler reference is stored locally. */
            pPgn_instance = pSrh_session->pgn_instance_handle;
            NAV_Plugin_Mgr_DestroySearchSession(
                                        pSrh_session->pgn_instance_handle,
                                        pSrh_session);

            NAV_Plugin_Mgr_HandlePendingOperations(pPgn_instance);

        }
    }
    NAV_Plugin_MutexUnlock();
    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_EnterPluginInstance
*
******************************************************************************/
/*!
*  \brief : This function initialises the plugin instance properties if not already .
*           initialised. Plugin properties include server UDN, search and sort
*           capabilities of server.
*  \param[in] : pNav_partial_dev_info: IN: Partial device info of device detected.
*
*  \param[out] : ppPgn_instance: Pointer to the initialised plugin instance.
*  \return : found status of plugin instance - existing/ new/ not found
*
******************************************************************************/
static void NAV_Plugin_Mgr_EnterPluginInstance(
                        NAV_SRH_PGN_INSTANCE*   pPgn_instance)
{
    NAV_Plugin_MutexLock();

    pPgn_instance->reference_count++;

    NAV_Plugin_MutexUnlock();

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_LeavePluginInstance
*
******************************************************************************/
/*!
*  \brief : This function initialises the plugin instance properties if not already .
*           initialised. Plugin properties include server UDN, search and sort
*           capabilities of server.
*  \param[in] : pNav_partial_dev_info: IN: Partial device info of device detected.
*
*  \param[out] : ppPgn_instance: Pointer to the initialised plugin instance.
*  \return : found status of plugin instance - existing/ new/ not found
*
******************************************************************************/
void NAV_Plugin_Mgr_LeavePluginInstance(
                        NAV_SRH_PGN_INSTANCE*   pPgn_instance)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_LeavePluginInstance");
    NAV_LOG_ENTRY();

    NAV_Plugin_MutexLock();

    if(pPgn_instance->reference_count == 0)
    {

        NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "Plugin instance reference count is already zero;"
                        "THERE IS A PROBLEM"));
    }
    pPgn_instance->reference_count--;

    NAV_Plugin_Mgr_HandlePendingOperations(pPgn_instance);

    NAV_Plugin_MutexUnlock();
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_SetPluginInstanceServerType
*
******************************************************************************/
/*!
*  \brief : This function initialises the plugin instance properties if not already .
*           initialised. Plugin properties include server UDN, search and sort
*           capabilities of server.
*  \param[in] : pNav_partial_dev_info: IN: Partial device info of device detected.
*
*  \param[out] : ppPgn_instance: Pointer to the initialised plugin instance.
*  \return : found status of plugin instance - existing/ new/ not found
*
******************************************************************************/
static void NAV_Plugin_Mgr_SetPluginInstanceServerType(
                        NAV_SRH_PGN_INSTANCE*   pPgn_instance,
                        NAV_UBYTE* manufacturer_name)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_SetPluginInstanceServerType");
    NAV_LOG_ENTRY();

    if((strcmp((char*)manufacturer_name, "NDS") == 0))
    {
        pPgn_instance->server_type = NAV_PGN_INSTANCE_MGR_SERVERTYPE_MRDVR;
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "manufacturer_name is [%s] hence MRDVR.",manufacturer_name));
    }
    else
    {
        /*HACK is put*/
        pPgn_instance->server_type = NAV_PGN_INSTANCE_MGR_SERVERTYPE_MEDIASHARE;
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "manufacturer_name is [%s] hence Mediashare.",manufacturer_name));
    }

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_InitialisePluginInstance
*
******************************************************************************/
/*!
*  \brief : This function initialises the plugin instance properties if not already .
*           initialised. Plugin properties include server UDN, search and sort
*           capabilities of server.
*  \param[in] : pNav_partial_dev_info: IN: Partial device info of device detected.
*
*  \param[out] : ppPgn_instance: Pointer to the initialised plugin instance.
*  \return : found status of plugin instance - existing/ new/ not found
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_InitialisePluginInstance(
                                            NAV_PARTIAL_DEVICE_INFO* pNav_partial_dev_info,
                                            NAV_SRH_PGN_INSTANCE*   pPgn_instance)
{
    NAV_PGN_INT_STATUS    int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_InitialisePluginInstance");
    NAV_LOG_ENTRY();

    do
    {
        pPgn_instance->device_id    = (uint16_t)pNav_partial_dev_info->device_number;

        NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "Manufactorer name:%s\n",
                        pNav_partial_dev_info->manufacturer_name));

        NAV_Plugin_Mgr_SetPluginInstanceServerType(
                                        pPgn_instance,
                                        pNav_partial_dev_info->manufacturer_name);

        /*Initialise server UDN*/
        pPgn_instance->pgn_prop.server_udn = NAV_Plugin_Malloc(NAV_MAX_SERVER_UDN_LEN * sizeof(NAV_UBYTE));
        if(pPgn_instance->pgn_prop.server_udn == NULL)
        {
            break;
        }
        strcpy((char *)pPgn_instance->pgn_prop.server_udn, (char *)pNav_partial_dev_info->udn);


        /*initialise Search capabilities*/
        pPgn_instance->pgn_prop.search_capabilities = NAV_Plugin_Malloc(NAV_MAX_SEARCH_CAPABILITY_LEN * sizeof(NAV_UBYTE));
        if(pPgn_instance->pgn_prop.search_capabilities == NULL)
        {
            break;
        }
        strcpy(pPgn_instance->pgn_prop.search_capabilities, (char *)pNav_partial_dev_info->supported_search_capabilities);


        /*initialise Sort capabilities*/
        pPgn_instance->pgn_prop.sort_capabilities = NAV_Plugin_Malloc(NAV_MAX_SORT_CAPABILITY_LEN * sizeof(NAV_UBYTE));
        if(pPgn_instance->pgn_prop.sort_capabilities == NULL)
        {
            break;
        }
        strcpy(pPgn_instance->pgn_prop.sort_capabilities, (char *)pNav_partial_dev_info->supported_sort_capabilities);

        NAV_Plugin_Mgr_SetPluginInstanceState(
                                        pPgn_instance,
                                        NAV_SRH_PGN_INSTANCE_STATE_INITIALISED);
        NAV_Plugin_Mgr_ReSetPluginInstanceState(
                                        pPgn_instance,
                                        NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING);

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "New plugin instance initialised for device ID [0x%x], plugin instanceaddress:[0x%x], plugin state[0x%x]",
                        pPgn_instance->device_id,
                        pPgn_instance,
                        pPgn_instance->pgn_state));

        int_status = NAV_PGN_STATUS_OK;

    }while(0);

    if(int_status != NAV_PGN_STATUS_OK)
    {
        if(pPgn_instance)
        {
            NAV_Plugin_Mgr_DeAllocatePluginInstanceproperties(pPgn_instance);
        }
    }

    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_DestroyInstance
*
******************************************************************************/
/*!
*  \brief: This function destroys the plugin instance. All active search sessions
*           on plugin are destroyed.Please note that this fucntiondoesnot de-register
*           plugin from GSA.
*
*  \param[in]: pgn_instance: Pointer to the plugin instance which is to be destroyed
*  \param[out]: None
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_Mgr_DestroyInstance(
                                NAV_IN NAV_SRH_PGN_INSTANCE* pgn_instance)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_DestroyInstance");
    NAV_LOG_ENTRY();

    //NAV_Plugin_MutexLock();

    if(pgn_instance->num_active_search_session > 0)
    {
        NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "All search sessions must already been destroyed for this plugin:num of active sessions[%d]",
                        pgn_instance->num_active_search_session));
    }

    if(pgn_instance->pgn_prop.server_udn != NULL)
    {
        NAV_Plugin_Free(pgn_instance->pgn_prop.server_udn);
    }

    if(pgn_instance->pgn_prop.search_capabilities != NULL)
    {
        NAV_Plugin_Free(pgn_instance->pgn_prop.search_capabilities);
    }

    if(pgn_instance->pgn_prop.sort_capabilities != NULL)
    {
        NAV_Plugin_Free(pgn_instance->pgn_prop.sort_capabilities);
    }

    memset(pgn_instance, 0x0, sizeof(NAV_SRH_PGN_INSTANCE));

    //NAV_Plugin_MutexUnlock();

    NAV_LOG_EXIT();

}


/****************************************************************************
*
*  Function Name : NAV_Search_Plugin_SessionPropertyCB
*
******************************************************************************/
/*!
*  \brief : Dummy CB function rpovided to navigator since providing CB is mandatory.
*           though property plugin is interested in is synchronous.
*
*
*  \param[in] : session_type: IN: Type of session either discovery/ bvrowse/ search.
*               session_handle: Handle of the already created session
*               properties:     Filled in requested properties structure
*               num_properties_requested: Number of rpoperties requested.
*
*  \param[out] : None
*  \return : Navigator API status
*
******************************************************************************/
static NAV_API_STATUS  NAV_Search_Plugin_SessionPropertyCB(
                                          NAV_SESSION_TYPE session_type,
                                          NAV_OPERATION_HANDLE  session_handle,
                                          NAV_SESSION_PROPERTY *properties,
                                          NAV_USHORT num_properties_requested)
{
    NAV_DEVICE_LIST_REQUEST* pDev_list_req = NULL;
    NAV_USHORT device_indx = 0;
    NAV_PARTIAL_DEVICE_INFO* pPartial_dev_info;

    NAV_LOG_DECLARE_FUNCTION("NAV_Search_Plugin_SessionPropertyCB");
    NAV_LOG_ENTRY();

    /*ASYNC*/
    if(properties->type == NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST)
    {
        pDev_list_req = (NAV_DEVICE_LIST_REQUEST*)properties->data.aggr_data.data;

        pPartial_dev_info = pDev_list_req->application_mem.allocated_memory;

        for(device_indx = 0; device_indx < pDev_list_req->requested_count; device_indx++)
        {
            NAV_LOG_HIGH_REPORT((
                            NAV_TRACE_INFO_HIGH_REPORT,
                            "Going to Add the device to the plugin instance: "\
                            "device number[%d], auth status[%d]",
                            pPartial_dev_info[device_indx].device_number,
                            pPartial_dev_info[device_indx].auth_status));

            if (pPartial_dev_info[device_indx].auth_status == NAV_DEVICE_AUTH_STATUS_AUTHORISED ||
                pPartial_dev_info[device_indx].auth_status == NAV_DEVICE_AUTH_STATUS_NOT_REQUIRED)
            {/*CQ1477913 : RootContainerBrowse*/
                NAV_Plugin_Mgr_NewPluginInstance(&pPartial_dev_info[device_indx]);
            }
        }

        NAV_Plugin_Free(pDev_list_req->application_mem.allocated_memory);
        NAV_Plugin_Free(pDev_list_req);
    }
    else
    {
        NAV_LOG_CAUTION((
                    NAV_TRACE_INFO_CAUTION,
                    "Not implemented: Type of property reuqest:[%d]",
                    properties->type));
    }

    if(properties->status == NAV_QUERY_STATUS_ASYNC)
    {
        NAV_Plugin_Free(properties);
    }

    NAV_LOG_EXIT();

    return NAV_STATUS_OK;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_FormAndSendSessionPropertyQuery
*
******************************************************************************/
/*!
*  \brief : This function forms query adn makes NAV API call to request for the
*           property.
*
*
*  \param[in] : session_type: IN: Type of session either discovery/ bvrowse/ search.
*               session_prop_type: Type of property requested
*               query_result:     Structure which should be filled with the requested
*                                 propery data
*               query_result_len: Length of structure.
*
*  \param[out] : query_result: Filled in structure
*  \return : Return status: Success / Failure
*
******************************************************************************/

static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_FormAndSendSessionPropertyQuery(
                                                        NAV_OPERATION_HANDLE session_handle,
                                                        NAV_VAL_TYPE result_type,
                                                        NAV_SESSION_TYPE session_type,
                                                        NAV_SESSION_PROPERTY_TYPE session_prop_type,
                                                        void*    query_result,
                                                        NAV_ULONG query_result_len)
{
    NAV_PGN_INT_STATUS    int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_SESSION_PROPERTY*  psession_properties = NULL;
    NAV_API_STATUS        nav_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_FormAndSendSessionPropertyQuery");
    NAV_LOG_ENTRY();

    do
    {
        /*NAVIGATOR_API_GetSessionProperties may retuern SYNC or ASYNC status so allot
        memory dynamically*/
        psession_properties = (NAV_SESSION_PROPERTY  *)NAV_Plugin_Malloc(sizeof(NAV_SESSION_PROPERTY));
        if(psession_properties == NULL)
        {
            NAV_LOG_CRITICAL((
                    NAV_TRACE_INFO_CRITICAL,
                    "!!!!! Memory allocation failed - [psession_properties]"));
            break;
        }

        memset(psession_properties, 0x00, sizeof(NAV_SESSION_PROPERTY));

        psession_properties->type                            = session_prop_type;

        if(result_type == VAL_AGGR)
        {
            psession_properties->data.aggr_data.data         = query_result;
            psession_properties->data.aggr_data.data_len     = query_result_len;
        }
        else if((result_type == VAL_STR_SYS) || (result_type == VAL_STR_PLAIN))
        {
            NAV_LOG_CAUTION((
                        NAV_TRACE_INFO_CAUTION,
                        "Not implemented: Srtring Type of request for session properties"));
            break;
        }

        if(session_type == NAV_SESSION_TYPE_DISCOVERY_SESSION)
        {
            /* get device information for discovery handle */
            nav_status = NAVIGATOR_API_GetSessionProperties(
                                                        session_type,
                                                        session_handle,
                                                        psession_properties,
                                                        1,
                                                        NAV_Search_Plugin_SessionPropertyCB);

            NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "NAVIGATOR_API_GetSessionProperties, navigator_status:[%u], session rpoperties query status[%d]",
                        nav_status,
                        psession_properties->status));

            /*SYNC calls*/
            if((nav_status == NAV_STATUS_OK)  &&
                (psession_properties->status == NAV_QUERY_STATUS_OK))
            {
                if(result_type == VAL_INT)
                {
                    (*(NAV_ULONG*)query_result)  = psession_properties->data.int_value;
                }
                else if(((result_type == VAL_STR_SYS) || (result_type == VAL_STR_PLAIN))
                    || (result_type == VAL_AGGR))
                {
                    NAV_LOG_CAUTION((
                                NAV_TRACE_INFO_CAUTION,
                                "This will be handled at the caller side"));
                }

                /*Free up the memory here itself*/
                NAV_Plugin_Free(psession_properties);
                int_status = NAV_PGN_STATUS_OK;
            }


            /*ASYNC calls*/
            if((nav_status == NAV_STATUS_ASYNC) &&
                (psession_properties->status == NAV_QUERY_STATUS_ASYNC))
            {
                int_status = NAV_PGN_STATUS_OK;
            }

        }
        else
        {
            NAV_LOG_CAUTION((
                        NAV_TRACE_INFO_CAUTION,
                        "Not implemented: Sending session rpoperty query for session_type:[%d]",
                        session_type));
        }

    }while(0);

    if(int_status != NAV_PGN_STATUS_OK)
    {
        if(psession_properties != NULL)
        {
            NAV_Plugin_Free(psession_properties);
        }
    }

    NAV_LOG_EXIT();

    return int_status;
}




/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_GetPartialDeviceInfo
*
******************************************************************************/
/*!
*  \brief : This function forms the device info request based on the type of request.
*           It also allocates memory for the result structure.
*
*  \param[in] : type_of_request: IN: Type of device info request
*               request_info: The input request structure which should be filled for
*                             forming the request
*               pdevice_info: The input information required to form the request.
*
*  \param[out] : None
*  \return : Return status: Success / Failure
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Mgr_GetPartialDeviceInfo(
                                        NAV_IN  NAV_OPERATION_HANDLE session_handle,
                                        NAV_IN  NAV_ULONG device_id,
                                        NAV_OUT NAV_PARTIAL_DEVICE_INFO* pPartial_dev_info)
{
    NAV_PGN_INT_STATUS       int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_DEVICE_INFO_REQUEST  device_info_req = {0};

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_GetPartialDeviceInfo");
    NAV_LOG_ENTRY();

    /*NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST is SYNC so allot local memory*/
    device_info_req.device_number      = (NAV_USHORT)device_id;
    device_info_req.type_of_request    = NAV_DEVICE_INFO_PARTIAL;

    device_info_req.application_mem.allocated_memory = pPartial_dev_info;

    device_info_req.application_mem.allocate_size = sizeof(NAV_PARTIAL_DEVICE_INFO);


    int_status = NAV_Plugin_Mgr_FormAndSendSessionPropertyQuery(
                                    session_handle,
                                    VAL_AGGR,
                                    NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                    NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST,
                                    &device_info_req,
                                    sizeof(NAV_DEVICE_INFO_REQUEST));
    if(NAV_PGN_STATUS_OK != int_status)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Cudnot get the partial device info "));
    }

    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_HandlePendingOperations
*
******************************************************************************/
/*!
*  \brief : This function handles de initialisation and de registration of the plugin
*           instance when the server goes down on network.
*
*  \param[in] : device_id: IN: The ID of device which is gone down.
*
*  \param[out] : None
*  \return : None
*
******************************************************************************/
static void NAV_Plugin_Mgr_HandlePendingOperations(
                        NAV_SRH_PGN_INSTANCE*   pPgn_instance)
{
    /*NOTE! Mutex Lock and Unlock in outer function*/

    if((pPgn_instance->pgn_state & NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING)
        && (!(pPgn_instance->pgn_state & NAV_SRH_PGN_INSTANCE_STATE_BROWSE_IN_PROGRESS)) /*CQ1477913 : RootContainerBrowse*/
        && (pPgn_instance->num_active_search_session == 0)
        && (pPgn_instance->reference_count == 0))
    {
        if(pPgn_instance->pgn_reg_handle != GSA_PLUGIN_HANDLE_ILLEGAL)
        {
            NAV_Plugin_DeRegisterPluginInstanceWithGSA(pPgn_instance);
        }

        NAV_Plugin_Mgr_DestroyInstance(pPgn_instance);
    }

}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_HandleDeviceUpdate
*
******************************************************************************/
/*!
*  \brief : This function handles any update on a device.
*           Example: If the authentication status changes.
*
*  \param[in] : device_id: IN: The ID of device which is gone down.
*
*  \param[out] : None
*  \return : None
*
******************************************************************************/
static void NAV_Plugin_Mgr_HandleDeviceUpdate(void* pPayload)
{
    NAV_PARTIAL_DEVICE_INFO* pPartial_dev_info = NULL;
    NAV_PGN_DISCOVERY_STATUS_UPDATE * p_disc_param = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_HandleDeviceUpdate");
    NAV_LOG_ENTRY();

    p_disc_param = (NAV_PGN_DISCOVERY_STATUS_UPDATE *)pPayload;

    do
    {
        pPartial_dev_info = (NAV_PARTIAL_DEVICE_INFO*)NAV_Plugin_Malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(pPartial_dev_info == NULL)
        {
            NAV_LOG_CRITICAL((
                    NAV_TRACE_INFO_CRITICAL,
                    "!!!!! Memory allocation failed - [pPartial_dev_info]"));
            break;
        }

        /* Going to retrieve partial device info of newly added device */
        if (NAV_Plugin_Mgr_GetPartialDeviceInfo(p_disc_param->session_handle,
                     p_disc_param->device_number, pPartial_dev_info) != NAV_PGN_STATUS_OK)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Not able to retrieve PDI for device"));
            break;
        }

        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                    "auth_status:[%d] dev num:[%d]",
                    pPartial_dev_info->auth_status, p_disc_param->device_number));

        /* Whenever the device update event comes with authentication status as
        authorised new plugin instance has to be added. Similarly if its for
        authorisation failure plugin instance has to be uninitialized */
        if (pPartial_dev_info->auth_status == NAV_DEVICE_AUTH_STATUS_AUTHORISED ||
            pPartial_dev_info->auth_status == NAV_DEVICE_AUTH_STATUS_NOT_REQUIRED)
        {
            /*Plugin instance initialisation is to take place
            as and when DLNA servers are discovered*/
            NAV_Plugin_Mgr_NewPluginInstance(pPartial_dev_info);
        }
        else
        {
            NAV_Plugin_Mgr_HandleDeviceDown(pPayload);
        }
    }while(0);

    if(pPartial_dev_info != NULL)
    {
        NAV_Plugin_Free(pPartial_dev_info);
        pPartial_dev_info = NULL;
    }
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_HandleDeviceDown
*
******************************************************************************/
/*!
*  \brief : This function handles de initialisation and de registration of the plugin
*           instance when the server goes down on network.
*
*  \param[in] : device_id: IN: The ID of device which is gone down.
*
*  \param[out] : None
*  \return : None
*
******************************************************************************/

static void NAV_Plugin_Mgr_HandleDeviceDown(void* pPayload)
{
    NAV_SRH_PGN_INSTANCE*    pPgn_instance = NULL;
    BOOLEAN found_status = FALSE;
    NAV_PGN_DISCOVERY_STATUS_UPDATE * p_disc_param = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_HandleDeviceDown");
    NAV_LOG_ENTRY();

    p_disc_param = (NAV_PGN_DISCOVERY_STATUS_UPDATE *)pPayload;

    found_status = NAV_Plugin_Mgr_FetchMatchingInstance(
                                            NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_DEVICEID,
                                            &(p_disc_param->device_number),
                                            &pPgn_instance);
    if(found_status == TRUE)
    {
        NAV_Plugin_Mgr_SetPluginInstanceState(
                                        pPgn_instance,
                                        NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING);
    }
    else
    {
        NAV_LOG_CRITICAL((
                    NAV_TRACE_INFO_WARNING,
                    "NAV_Plugin_Mgr_HandleDeviceDown No plugin instance found for device ID[%d]",
                    p_disc_param->device_number));
    }

    if(pPgn_instance)
    {
        NAV_Plugin_Mgr_LeavePluginInstance(pPgn_instance);
    }
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_HandleDeviceList
*
******************************************************************************/
/*!
*  \brief : This function handles initialisation and registration of the plugin
*           instance when a new server is detected on network.
*
*  \param[in] : device_id: IN: The ID of device which is detected on network.
*
*  \param[out] : None
*  \return : None
*
******************************************************************************/

static void NAV_Plugin_Mgr_HandleDeviceList (void* pPayload)
{
    NAV_PGN_INT_STATUS       int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_ULONG num_of_devices = 0;
    NAV_DEVICE_LIST_REQUEST* pDevice_list_req = NULL;
    NAV_PGN_DISCOVERY_STATUS_UPDATE * p_disc_param = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_HandleDeviceList");

    NAV_LOG_ENTRY();

    p_disc_param = (NAV_PGN_DISCOVERY_STATUS_UPDATE *)pPayload;

    /*NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT is a SYNC call so local address passed */
    int_status = NAV_Plugin_Mgr_FormAndSendSessionPropertyQuery(
                                    p_disc_param->session_handle,
                                    VAL_INT,
                                    NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                    NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT,
                                    &num_of_devices,
                                    sizeof(NAV_ULONG));

    if(NAV_PGN_STATUS_OK != int_status)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Cudnot get the numbner of devices already discoverred "));
    }


    NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "Number of devices discoverred is :[%d]\n",
                    num_of_devices));

    /*SYNC call; should be getting number of devices here*/
    if(num_of_devices > 0)
    {
        pDevice_list_req = (NAV_DEVICE_LIST_REQUEST*)NAV_Plugin_Malloc(sizeof(NAV_DEVICE_LIST_REQUEST));

        pDevice_list_req->starting_index = 0;
        pDevice_list_req->requested_count = (NAV_USHORT)num_of_devices;
        pDevice_list_req->type_of_request = NAV_DEVICE_INFO_PARTIAL;

        pDevice_list_req->application_mem.allocated_memory =
                            (void*)NAV_Plugin_Malloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * num_of_devices);

        pDevice_list_req->application_mem.allocate_size
                                                = sizeof(NAV_PARTIAL_DEVICE_INFO) * num_of_devices;

        /*NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST ASYNC so dynamic allocation */
        int_status = NAV_Plugin_Mgr_FormAndSendSessionPropertyQuery(
                                        p_disc_param->session_handle,
                                        VAL_AGGR,
                                        NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                        NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST,
                                        pDevice_list_req,
                                        sizeof(NAV_DEVICE_LIST_REQUEST));

        if(NAV_PGN_STATUS_OK != int_status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Cudnot get the numbner of devices already discoverred "));
        }
    }
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_UpdateDeviceProperties
*
******************************************************************************/
/*!
*  \brief : This function updates the device properties once device has gone
*           down and then come up on the entwork.
*  \param[in] : pPgn_instance: IN: The plugin instance of the corrsponding device.
*               pNav_partial_dev_info: Device new information
*
*  \param[out] : None
*  \return : None
*
******************************************************************************/
static void NAV_Plugin_Mgr_UpdateDeviceProperties(
                        NAV_SRH_PGN_INSTANCE*    pPgn_instance,
                                NAV_SRH_PGN_ATTRIBUTE    pgn_attr,
                                void* pAttrValue)
{/*CQ1477913 : RootContainerBrowse*/
    NAVT_STRING* pString = NULL;
    NAV_PARTIAL_DEVICE_INFO* pPartial_devinfo = NULL;
    NAV_Plugin_MutexLock();
    switch(pgn_attr)
    {
        case NAV_SRH_PGN_ATTRIBUTE_DEVICE_ID:
            pPartial_devinfo = (NAV_PARTIAL_DEVICE_INFO*)pAttrValue;
            pPgn_instance->device_id = pPartial_devinfo->device_number;
            break;
        case NAV_SRH_PGN_ATTRIBUTE_PVR_CONTAINER_ID:
            pString = (NAVT_STRING*)pAttrValue;
            NAV_STRNCPY(pPgn_instance->pvr_container_id, pString->strbuf, sizeof(pString->strlen));
            break;
        default:
            break;
    }
    NAV_Plugin_MutexUnlock();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_NewMediashareServer
*
******************************************************************************/
/*!
*  \brief : This function is called once new plugin instance is initialised with the
*           device info. This takes care of all the remaining operation that needs to
*           be done for enabling search on mediashare server. This currently includes
*           just the registration of the mediashare device with GSA.
*
*  \param[in] : pPgn_instance: IN: Plugin instance already initialised for this device.
*
*  \param[out] : None
*  \return : status: NAV_PGN_STATUS_NOT_OK: if GSA registration fails.
*                    NAV_PGN_STATUS_OK: if device is ready to be searched
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_NewMediashareServer(NAV_SRH_PGN_INSTANCE* pPgn_instance)
{/*CQ1477913 : RootContainerBrowse*/
    NAV_PGN_INT_STATUS int_status =  NAV_PGN_STATUS_NOT_OK;


    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_NewMediashareServer");
    NAV_LOG_ENTRY();

    /*Plugin instance initialised; now regioster with GSA; ONLY for mediashare*/
    /*MRDVR servers to be registereed only when browse CB is recieved*/
    int_status = NAV_Plugin_RegisterPluginInstanceWithGSA(pPgn_instance);

    if(int_status != NAV_PGN_STATUS_OK)
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                                        "Registration with GSA has failed"
                                        "Search will not work"));
    }

    NAV_LOG_EXIT();
    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_NewMRDVRServer
*
******************************************************************************/
/*!
*  \brief : This function is called once new plugin instance is initialised with the
*           device info. This takes care of all the remaining operation that needs to
*           be done for enabling search on MRDVR server. This currently includes
*           browsing and registration of the MRDVR device with GSA on BrowseCb.
*
*  \param[in] : pPgn_instance: IN: Plugin instance already initialised for this device.
*
*  \param[out] : None
*  \return : status: NAV_PGN_STATUS_NOT_OK: if Browse operation fails.
*                    NAV_PGN_STATUS_OK: if browse operation is successful
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_NewMRDVRServer(NAV_SRH_PGN_INSTANCE*    pPgn_instance)
{/*CQ1477913 : RootContainerBrowse*/
    NAV_PGN_INT_STATUS int_status =  NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_NewMRDVRServer");
    NAV_LOG_ENTRY();

    /*Browse requiered for Phase 2*/
#ifdef ENABLE_SERIES_COLLAPSE_SUPPORT

    /*Perfrom root container browse for MRDVR*/
    int_status = NAV_Plugin_Mgr_BrowseDevice(
                                        pPgn_instance->device_id,
                                        (NAV_UBYTE *)pPgn_instance->pgn_prop.server_udn);

    if(int_status != NAV_PGN_STATUS_OK)
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                                        "BROWSE for MRDVR server has failed; "
                                        "Search will not work"));
    }
    else
    {
        NAV_Plugin_Mgr_SetPluginInstanceState(
                                    pPgn_instance,
                                    NAV_SRH_PGN_INSTANCE_STATE_BROWSE_IN_PROGRESS );

    }
#else
    /*Plugin instance initialised; now regioster with GSA; ONLY for mediashare*/
    /*MRDVR servers to be registereed only when browse CB is recieved*/
    int_status = NAV_Plugin_RegisterPluginInstanceWithGSA(pPgn_instance);

    if(int_status != NAV_PGN_STATUS_OK)
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                                        "Registration with GSA has failed"
                                        "Search will not work"));
    }

#endif

    NAV_LOG_EXIT();
    return int_status;
}
/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_NewPluginInstance
*
******************************************************************************/
/*!
*  \brief : This function handles initialisation and registration of the plugin
*           instance when a new server is detected on network.
*
*  \param[in] : device_id: IN: The ID of device which is detected on network.
*
*  \param[out] : None
*  \return : None
*
******************************************************************************/
static void NAV_Plugin_Mgr_NewPluginInstance(
                                NAV_PARTIAL_DEVICE_INFO* pNav_partial_dev_info)
{/*CQ1477913 : RootContainerBrowse*/
    NAV_PGN_INT_PGNINSTANCE_FOUND_STATUS found_status =
                                        NAV_PGN_PGNINSTANCE_FOUND_STATUS_INVALID;
    NAV_SRH_PGN_INSTANCE*    pPgn_instance = NULL;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_NewPluginInstance");
    NAV_LOG_ENTRY();

    do
    {
        found_status = NAV_Plugin_Mgr_GetFreeOrMatchingInstance(
                                                NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_SERVERUDN,
                                                pNav_partial_dev_info->udn,
                                                &pPgn_instance);

        if(found_status == NAV_PGN_PGNINSTANCE_FOUND_STATUS_NOTFOUND)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "No plugin instance Slot found: MAX might be already IN USE"));
            break;
        }
        else if(found_status == NAV_PGN_PGNINSTANCE_FOUND_STATUS_FOUND_MATCHING)
        {
		    NAV_Plugin_Mgr_ReSetPluginInstanceState(
                                    pPgn_instance,
                                    NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING);

            NAV_Plugin_Mgr_UpdateDeviceProperties(
                                                pPgn_instance,
                                                NAV_SRH_PGN_ATTRIBUTE_DEVICE_ID,
                                                &pNav_partial_dev_info->device_number);

            NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "PLugin with UDN[%s] already exists; So no need to initialise; "
                        "Just Update the existing one",
                        pPgn_instance->pgn_prop.server_udn));
            break;
        }

        /*NEW plugin instance*/
        /*Partial device info for device is retrieved; Now initialise plugin instance*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_Mgr_InitialisePluginInstance(
                                                    pNav_partial_dev_info,
                                                    pPgn_instance))
        {
            /*Init operation is not successful; GO for freeing up the plugin instance*/
            NAV_Plugin_Mgr_SetPluginInstanceState(
                                            pPgn_instance,
                                            NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING );

            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Plugin Initialisation ahs failed failed"));
            break;
        }

        if(pPgn_instance->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MRDVR)
        {
            int_status = NAV_Plugin_Mgr_NewMRDVRServer(pPgn_instance);
        }
        else
        {
            int_status = NAV_Plugin_Mgr_NewMediashareServer(pPgn_instance);
        }

        if(int_status != NAV_PGN_STATUS_OK)
        {
            /*Init operation is not successful; GO for freeing up the plugin instance*/
            NAV_Plugin_Mgr_SetPluginInstanceState(
                                        pPgn_instance,
                                        NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING );
        }
    }while(0);

    if(pPgn_instance)
    {
        NAV_Plugin_Mgr_LeavePluginInstance(pPgn_instance);
    }

    NAV_LOG_EXIT();
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_HandleNewDevice
*
******************************************************************************/
/*!
*  \brief : This function handles initialisation and registration of the plugin
*           instance when a new server is detected on network.
*
*  \param[in] : device_id: IN: The ID of device which is detected on network.
*
*  \param[out] : None
*  \return : None
*
******************************************************************************/
/*ULive01461654*/
static void NAV_Plugin_Mgr_HandleNewDevice (void* pPayload)
{
    NAV_PGN_INT_STATUS       int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_PARTIAL_DEVICE_INFO* pPartial_dev_info = NULL;
    NAV_PGN_DISCOVERY_STATUS_UPDATE * p_disc_param = NULL;

    /*Below is only for test; to be enabled for dummy plugin*/
    /*static int count = 0;*/

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_HandleNewDevice");
    NAV_LOG_ENTRY();

    p_disc_param = (NAV_PGN_DISCOVERY_STATUS_UPDATE *)pPayload;

    do
    {
        pPartial_dev_info = (NAV_PARTIAL_DEVICE_INFO*) NAV_Plugin_Malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(pPartial_dev_info == NULL)
        {
            NAV_LOG_CRITICAL((
                    NAV_TRACE_INFO_CRITICAL,
                    "!!!!! Memory allocation failed - [device_info_req->application_mem]"));
            break;
        }

        memset( pPartial_dev_info, 0x00, sizeof(NAV_PARTIAL_DEVICE_INFO));

        /*Going to retrieve partial device info of newly added device*/
        int_status = NAV_Plugin_Mgr_GetPartialDeviceInfo(
                                                    p_disc_param->session_handle,
                                                    p_disc_param->device_number,
                                                    pPartial_dev_info);
        if(int_status != NAV_PGN_STATUS_OK)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Not able to retrieve PDI for device"));
            break;
        }

        NAV_LOG_LOW_REPORT((
                    NAV_TRACE_INFO_LOW_REPORT,
                    "Partial device info :dev no [%d], auth_status [%d], udn[%s]\n",
                    pPartial_dev_info->device_number,
                    pPartial_dev_info->auth_status,
                    pPartial_dev_info->udn));

        /*Below is only for test; to be enabled for dummy plugin*/
        /*if(count == 0)
        {
            strcpy(g_global_udn, (char*)pPartial_dev_info->udn);
            count++;

        }*/

        /* Should be notified only if device is authorised  */
        if (pPartial_dev_info->auth_status == NAV_DEVICE_AUTH_STATUS_AUTHORISED ||
            pPartial_dev_info->auth_status == NAV_DEVICE_AUTH_STATUS_NOT_REQUIRED)
        {    /*Plugin instance initialisation is to take place
            as and when DLNA servers are discovered*/
            /*CQ1477913 : RootContainerBrowse*/
            NAV_Plugin_Mgr_NewPluginInstance(pPartial_dev_info);
        }

    }while(0);

    if(pPartial_dev_info != NULL)
    {
        NAV_Plugin_Free(pPartial_dev_info);
    }

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Search_Plugin_NotifyDeviceDiscoveryStatusCB
*
******************************************************************************/
/*!
*  \brief : This is the CB function to be called from Navigator module as
*           and when the ddevice goes up/down on the network.
*
*
*  \param[in] : discovery_session_handle: Discovery handle on which the CB function
*                                          is called.
*               device_number: ID of device whose status is notified
*               ntfy_type:     Status of the device on network
*               api_type:
*               upnp_error_code:
*
*  \param[out] : None
*  \return : None
*
******************************************************************************/
static NAV_API_STATUS NAV_Search_Plugin_NotifyDeviceDiscoveryStatusCB(
                                NAV_IN NAV_OPERATION_HANDLE  discovery_session_handle,
                                NAV_IN NAV_ULONG device_number,
                                NAV_IN NAV_DEVICE_NOTIFY_TYPE ntfy_type,
                                NAV_IN NAV_API_TYPE api_type,
                                NAV_IN NAV_USHORT upnp_error_code)
{
    NAV_PGN_DISCOVERY_STATUS_UPDATE disc_cb_param ;

    NAV_LOG_DECLARE_FUNCTION("NAV_Search_Plugin_NotifyDeviceDiscoveryStatusCB");
    NAV_LOG_ENTRY();

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, " ntfy_type = %d", ntfy_type));

    memset(&disc_cb_param, 0, sizeof(NAV_PGN_DISCOVERY_STATUS_UPDATE));
    disc_cb_param.session_handle = discovery_session_handle;
    disc_cb_param.device_number = device_number;

    if(discoveryCBHandlers[ntfy_type].state == ntfy_type)
    {
        if(discoveryCBHandlers[ntfy_type].HandlerFunc != NULL)
        {
            discoveryCBHandlers[ntfy_type].HandlerFunc(&disc_cb_param);
        }
        else
        {
        NAV_LOG_CRITICAL((
                        NAV_TRACE_INFO_CRITICAL,
                        "STATE NOT HANDLED AT PLUGIN"));
        }
    }
    else
    {
        NAV_LOG_CRITICAL((
                        NAV_TRACE_INFO_CRITICAL,
                        "STATE HANDLING MISMATCH IN NAVIGATOR AND PLUGIN"));
    }

    NAV_LOG_EXIT();

    return NAV_STATUS_OK;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_MemTerm
*
******************************************************************************/
/*!
*  \brief : This is initialisation of system library modules needed by
*           navigator plugin module.
*
*
*  \param[in] : None
*  \param[out] : None
*  \return : System Library Initialisation status
*
******************************************************************************/
static void NAV_Plugin_Mgr_MemTerm(void)
{
    SYSTEM_STATUS memman_status = MEMMAN_API_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_MemTerm");
    NAV_LOG_ENTRY();

    do
    {
        memman_status = MEMMAN_API_MemoryPoolDestroyP(f_nav_plugin_mempoolhandle);

        if(MEMMAN_API_STATUS_OK != memman_status )
        {
            NAV_LOG_CRITICAL((
                            NAV_TRACE_INFO_CRITICAL,
                            "MEMMAN_API_MemoryPoolDestroyP failed"));
            break;
        }

        f_nav_plugin_mempoolhandle = NULL;

        memman_status = MEMMAN_API_Term();

        if(MEMMAN_API_STATUS_OK != memman_status )
        {
            NAV_LOG_CRITICAL((
                        NAV_TRACE_INFO_CRITICAL,
                        "MEMMAN_API_Term failed"));
            break;
        }

    }while(0);

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_HandlePluginManagerInitFailure
*
******************************************************************************/
/*!
*  \brief : This is initialisation of system library modules needed by
*           navigator plugin module.
*
*
*  \param[in] : None
*  \param[out] : None
*  \return : System Library Initialisation status
*
******************************************************************************/
static void NAV_Plugin_Mgr_HandlePluginManagerInitFailure(void)
{
    if(f_nav_plugin_mempoolhandle != NULL)
    {
        NAV_Plugin_Mgr_MemTerm();
        f_nav_plugin_mempoolhandle = NULL;
    }

    if(f_nav_session_handle != NAV_OP_INVALID_HANDLE)
    {
        NAVIGATOR_API_DestroySearchSession(f_nav_session_handle);
        f_nav_session_handle = NAV_OP_INVALID_HANDLE;
    }
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_InitSystemLibraryModules
*
******************************************************************************/
/*!
*  \brief : This is initialisation of system library modules needed by
*           navigator plugin module.
*
*
*  \param[in] : None
*  \param[out] : None
*  \return : System Library Initialisation status
*
******************************************************************************/
static SYSTEM_STATUS NAV_Plugin_Mgr_InitSystemLibraryModules(void)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_InitSystemLibraryModules");
    NAV_LOG_ENTRY();

    do
    {
#ifdef NAV_MEMORY_LEAK_ANALYSIS
        /*Create context in System Library*/
        sys_status  = SYSTEMUTIL_CTX_ContextCreate(
                                               &f_nav_plugin_context,
                                               NAV_Plugin_SysCtxMalloc,
                                               NAV_Plugin_SysCtxFree,
                                               NAV_Plugin_PrintMsg,
                                               NAV_Plugin_PrintError);
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "SYSTEMUTIL_CTX_ContextCreate failed status = %d",
                            sys_status));
            break;
        }
#else
        /*Create context in System Library*/
        sys_status  = SYSTEMUTIL_CTX_ContextCreate(
                                               &f_nav_plugin_context,
                                               NAV_Plugin_Malloc,
                                               NAV_Plugin_Free,
                                               NAV_Plugin_PrintMsg,
                                               NAV_Plugin_PrintError);
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "SYSTEMUTIL_CTX_ContextCreate failed status = %d",
                            sys_status));
            break;
        }
#endif

        /*Intialise system Locator*/
        sys_status = SYSTEMLOCATOR_Init();
        if (SYSTEMLOCATOR_STATUS_OK != sys_status)
        {
            SYSTEMUTIL_CTX_ContextDestroy(f_nav_plugin_context);
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "SYSTEMLOCATOR_Init failed"));
            break;
        }

        /*Intialise systemutil dlist*/
        sys_status = SYSTEMUTIL_DLIST_Init();
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            SYSTEMLOCATOR_Term();
            SYSTEMUTIL_CTX_ContextDestroy(f_nav_plugin_context);
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "SYSTEMUTIL_DLIST_Init failed"));
            break;
        }

        /*Intialise systemstring*/
        sys_status = SYSTEMSTRING_Init();
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            SYSTEMLOCATOR_Term();
            SYSTEMUTIL_DLIST_Term();
            SYSTEMUTIL_CTX_ContextDestroy(f_nav_plugin_context);
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "SYSTEMSTRING_Init failed: sysstatus:0x%x",
                            sys_status));
            break;
        }

        sys_status = SYSTEM_STATUS_OK;

    }while(0);

    NAV_LOG_EXIT();

    return sys_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_Observer_CB
*
******************************************************************************/
/*!
*  \brief : This is one time initialisation of navigator plugin module.
*
*
*  \param[in] : None
*  \param[out] : None
*  \return : Initialisation status
*
******************************************************************************/
static NAV_API_STATUS NAV_Plugin_Mgr_Observer_CB(
                                    NAV_OPERATION_HANDLE discovery_session_handle,
                                    NAV_DEVICE_MONITORED device_type_monitored,
                                    NAV_DISC_SESSION_STATUS disc_session_status)
{/*CQ01461654*/
    NAV_API_STATUS api_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE session_handle = NAV_OP_INVALID_HANDLE;
    NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type = NAV_PGN_INSTANCE_MGR_SERVERTYPE_INVALID;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_Observer_CB");
    NAV_LOG_ENTRY();

    server_type = NAV_Plugin_GetServerTypeFromDiscMonitorMode(device_type_monitored);
    session_handle = NAV_Plugin_GetDiscSessionIDByServerType(server_type);

    if(disc_session_status == NAV_DISC_SESSION_ADDED)
    {
        if(session_handle == NAV_OP_INVALID_HANDLE)
        {
           api_status = NAVIGATOR_API_DeviceDiscoveryGetCloneHandle(
                                            discovery_session_handle,
                                            &session_handle,
                                            NAV_Search_Plugin_NotifyDeviceDiscoveryStatusCB);
            NAV_Plugin_SetDiscSessionIDByServerType(server_type, session_handle);
			NAV_Plugin_SetParentDiscoverySessionHandleForServerType(discovery_session_handle,server_type);
        }
        else
        {
            NAV_LOG_CRITICAL((
                NAV_TRACE_INFO_CRITICAL,
                "CHECK: Discovery Clone handle is already in place: Should not have got this call again"));
        }
    }
    else if(disc_session_status == NAV_DISC_SESSION_REMOVED)
    {
        if(session_handle != NAV_OP_INVALID_HANDLE)
        {
			if( NAV_Plugin_CheckifParentDiscoverySession(server_type,discovery_session_handle))
			{
            api_status = NAVIGATOR_API_DeviceDiscoveryDestroyCloneHandle(session_handle);
            NAV_Plugin_SetDiscSessionIDByServerType(server_type, NAV_OP_INVALID_HANDLE);
            NAV_Plugin_Mgr_DestroyPlgnInstaceWithServerType(server_type);
        }
        else
        {

				NAV_LOG_CRITICAL((
                NAV_TRACE_INFO_CRITICAL,
                "CHECK: Parent discovery session still exist"));
				api_status = NAV_STATUS_OK;
					
			}
        }
        else
        {
            NAV_LOG_CRITICAL((
                NAV_TRACE_INFO_CRITICAL,
                "CHECK: Discovery Clone handle is already removed: Should not have got this call again"));
        }
    }

    NAV_LOG_EXIT();

    return api_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_MemInit
*
******************************************************************************/
/*!
*  \brief : This is one time initialisation of navigator plugin module.
*
*
*  \param[in] : None
*  \param[out] : None
*  \return : Initialisation status
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_MemInit(void)
{
    NAV_PGN_INT_STATUS      int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_UBYTE               pool_name[MEMMAN_API_MAX_POOL_NAME_LEN] = {0U};
    NAV_UINT32              pool_name_len = MEMMAN_API_MAX_POOL_NAME_LEN;
    NAV_UINT32              pool_size = 0U, pool_flags = 0U;
    SYSTEMCONFIG_HANDLE     config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS sys_status;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_MemInit");
    NAV_LOG_ENTRY();

    sys_status = MEMMAN_API_Init();

    if( MEMMAN_API_STATUS_OK == sys_status )
    {
        if (SYSTEMCONFIG_OpenFile(NAV_SRH_PGN_CONFIG_FILE, &config_handle)
                                                            != SYSTEMCONFIG_STATUS_OK)
        {
            NAV_LOG_CRITICAL((
                            NAV_TRACE_INFO_CRITICAL,
                            "Cannot open config file"));
        }
        else if (SYSTEMCONFIG_GetStringValue(
                                config_handle,
                                NAV_SRH_PLUGIN_MEMPOOL_SECTION_NAME,
                                "POOL_NAME",
                                (uint32_t*)&pool_name_len,
                                (char *)pool_name) != SYSTEMCONFIG_STATUS_OK)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Cannot read pool name"));
        }
        else if (SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    NAV_SRH_PLUGIN_MEMPOOL_SECTION_NAME,
                                    "POOL_SIZE",
                                    (uint32_t*)&pool_size) != SYSTEMCONFIG_STATUS_OK)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Cannot read pool size"));
        }
        else if (SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    NAV_SRH_PLUGIN_MEMPOOL_SECTION_NAME,
                                    "POOL_FLAGS",
                                    &pool_flags) != SYSTEMCONFIG_STATUS_OK)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Cannot read pool flags"));
        }
        else if (SYSTEMCONFIG_CloseFile(config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Cannot close config file"));
        }
        else
        {
            sys_status = MEMMAN_API_MemoryPoolCreateP(
                                            &f_nav_plugin_mempoolhandle,
                                            (char *)pool_name,
                                            pool_flags,
                                            NULL,
                                            pool_size,
                                            MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                            0U);

            if ((sys_status != MEMMAN_API_STATUS_OK)
                && (sys_status != MEMMAN_API_STATUS_POOL_EXISTS))
            {
                int_status = NAV_PGN_STATUS_NOT_OK;
            }
            else
            {
                NAV_LOG_HIGH_REPORT((
                                NAV_TRACE_INFO_HIGH_REPORT,
                                "Memory pool successfully initialized f_nav_plugin_mempoolhandle = %d",
                                f_nav_plugin_mempoolhandle));

                int_status = NAV_PGN_STATUS_OK;
            }
        }
    }

    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_Init
*
******************************************************************************/
/*!
*  \brief : This is one time initialisation of navigator plugin module.
*
*
*  \param[in] : None
*  \param[out] : None
*  \return : Initialisation status
*
******************************************************************************/
NAV_API_STATUS NAV_Plugin_Mgr_Init(void)
{
    NAV_API_STATUS api_status = NAV_STATUS_NOT_OK;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    static NAV_BOOL first_time = NAV_TRUE;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_Init");
    NAV_LOG_ENTRY();

    do
    {
        if(first_time == NAV_FALSE)
        {
            /*Plugin already initialised*/
            api_status = NAV_STATUS_OK;
            break;
        }

        /* Initialize memory manager */
        int_status = NAV_Plugin_Mgr_MemInit();
        if(NAV_PGN_STATUS_OK != int_status)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "GSA_CMDC_Plugin_MemInit failed"));
            break;
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "This is initialisation for the first time: first_time:[%d]",
                        first_time));

        /*Register as an observer for discovery session status change and
        device status change*/
        api_status = NAVIGATOR_API_DeviceDiscoverySetObserver(
                                                NAV_Plugin_Mgr_Observer_CB,
                                                PARAMBAG_INVALID_HANDLE);
        if(NAV_STATUS_ASYNC != api_status)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "NAVIGATOR_API_Register Observer failed"));
            break;
        }

        /*Create search session with Navigaot*/
        api_status = NAVIGATOR_API_CreateSearchSession(
                                            &f_nav_session_handle,
                                            (PARAMBAG_ULONG)PARAMBAG_INVALID_HANDLE,
                                            (NAV_SearchCallBackFn)NAV_Search_Plugin_NotifySearchStatusCB);
        if(api_status != NAV_STATUS_OK)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "NAVIGATOR_API_CreateSearchSession failed"));
            break;
        }

        f_sem = OSSemCreate(0);

        NAV_Plugin_InitSrhSessionHandles();

        if(SYSTEM_STATUS_OK != NAV_Plugin_Mgr_InitSystemLibraryModules())
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "System Library initialisation has failed"));
            break;
        }

        /*Create Mutex to protect global variables*/
        int_status = NAV_Plugin_MutexInit();
        if(int_status != NAV_PGN_STATUS_OK)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "NAV_Plugin_MutexInit  FAILED"));
            break;
        }

#ifdef ENABLE_SERIES_COLLAPSE_SUPPORT
		/*CQ1477913 : RootContainerBrowse*/
		NAV_Plugin_Mgr_InitStreamObjects();
#endif
        first_time = NAV_FALSE;
        api_status = NAV_STATUS_OK;

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Firast time init complete: first_time:[%d]",
                        first_time));

    }while(0);

    if(api_status != NAV_STATUS_OK)
    {
        NAV_Plugin_Mgr_HandlePluginManagerInitFailure();
    }

    NAV_LOG_EXIT();

    return api_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_GetNAVSessionHandle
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
* Unique handle given will have
   LSB byte    - Index in the handles list, Helping quicker Decoding
   3 MSB bytes - Unique number, hence helping each handle generated to be unique and also helps
                 in identifying closed handles if passed */
/*******************************************************************************/
NAV_OPERATION_HANDLE NAV_Plugin_Mgr_GetNAVSessionHandle(void)
{
    return f_nav_session_handle;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_GetNAVSessionHandle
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
* Unique handle given will have
   LSB byte    - Index in the handles list, Helping quicker Decoding
   3 MSB bytes - Unique number, hence helping each handle generated to be unique and also helps
                 in identifying closed handles if passed */
/*******************************************************************************/
SYSTEMUTIL_CTX_Context NAV_Plugin_Mgr_GetPluginContext(void)
{
    return f_nav_plugin_context;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_RetrieveSyncSemPost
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
void NAV_Plugin_Mgr_RetrieveSyncSemPost (void)
{
    OSSemPost(f_sem);
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_RetrieveSyncSemPend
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
NAV_UINT32 NAV_Plugin_Mgr_RetrieveSyncSemPend(NAV_USHORT timeout)
{
    NAV_UBYTE err;

    OSSemPend (f_sem, timeout, &err);

    return ((NAV_UINT32)err);
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_GetSearchSessionFromHandle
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
* Unique handle given will have
   LSB byte    - Index in the handles list, Helping quicker Decoding
   3 MSB bytes - Unique number, hence helping each handle generated to be unique and also helps
                 in identifying closed handles if passed */
/******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Mgr_GetSearchSessionFromHandle(
                                            NAV_IN  NAV_OPERATION_HANDLE     hSearch_session,
                                            NAV_OUT NAV_SRH_PGN_SEARCH_SESSION** ppSrh_session)
{
    NAV_UINT32 ssn_index;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_UINT32 num;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_GetSearchSessionFromHandle");
    NAV_LOG_ENTRY();

    NAV_Plugin_MutexLock();

    num = (NAV_UINT32)(((NAV_ULONG)hSearch_session) & NAV_SRH_PGN_QUERY_TYPE_MASK);

    ssn_index = GET_SSN_INDEX(num);

    if(f_nav_pgn_handle_list[ssn_index].unique_handle == num)
    {
        *ppSrh_session = (NAV_SRH_PGN_SEARCH_SESSION*)
                                f_nav_pgn_handle_list[ssn_index].real_handle;

        /*Increment the reference count*/
        (*ppSrh_session)->reference_count++;

        int_status = NAV_PGN_STATUS_OK;
    }
    else
    {
        *ppSrh_session = NULL;

        NAV_LOG_WARNING((
                        NAV_TRACE_INFO_WARNING,
                        "Not Able to get search session from handle: 0x[%x]: FAILURE",
                        hSearch_session));
    }

    NAV_Plugin_MutexUnlock();

    NAV_LOG_EXIT();

    return int_status;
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
* Unique handle given will have
   LSB byte    - Index in the handles list, Helping quicker Decoding
   3 MSB bytes - Unique number, hence helping each handle generated to be unique and also helps
                 in identifying closed handles if passed */
/******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_CreateUniqueHandle (
                                                    NAV_IN    void      *real_handle,
                                                    NAV_OUT uint32_t    *unique_handle )
{
    static NAV_UINT32 unique_num = 0U;
    NAV_UINT32 l_index;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_CreateUniqueHandle");
    NAV_LOG_ENTRY();

    /*NOTE! : Mutex Lock Unlock to be put at the caller side*/

    /*No NULL Checks; called from within the module*/
    for(l_index = 0; l_index < (NAV_UINT32)NAV_PGN_MAX_SEARCH_SESSIONS; l_index++)
    {
        if( NAV_PGN_HANDLE_FREE == f_nav_pgn_handle_list[l_index].state )
        {
            unique_num++;

            /*NOTE: Max number of search sessions supported across plugin instances is currently 256;
            Limited by ((uint32_t)l_index & 0x000000FFU) */
            *unique_handle = (NAV_UINT32)(((unique_num << NAV_SRH_PGN_SSN_USER_COOKIE_SHIFT)&NAV_SRH_PGN_SSN_INDX_MASK)
                                        | ((uint32_t)l_index & ~NAV_SRH_PGN_SSN_INDX_MASK));

            f_nav_pgn_handle_list[l_index].state          = NAV_PGN_HANDLE_ALLOCATED;
            f_nav_pgn_handle_list[l_index].real_handle    = real_handle;
            f_nav_pgn_handle_list[l_index].unique_handle  = *unique_handle;

            int_status = NAV_PGN_STATUS_OK;

            break;
        }
    }

    if(l_index == (NAV_UINT32)NAV_PGN_MAX_SEARCH_SESSIONS)
    {
        NAV_Plugin_PrintMsg("No more handles left........");
        int_status = NAV_PGN_STATUS_MAX_LIMIT_REACHED;
    }

    NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "Unique handle created for session Value : 0x[%x]",
                    *unique_handle));

    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_FreeSessionHandle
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
static void NAV_Plugin_Mgr_FreeSessionHandle(
                                    NAV_OPERATION_HANDLE hSearch_session)
{
    NAV_UINT32 indx;
    NAV_UINT32 num = (NAV_UINT32)hSearch_session;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_FreeSessionHandle");
    NAV_LOG_ENTRY();

    indx = GET_SSN_INDEX(num);

    if(f_nav_pgn_handle_list[indx].unique_handle == num)
    {
        f_nav_pgn_handle_list[indx].state           = NAV_PGN_HANDLE_FREE;
        f_nav_pgn_handle_list[indx].real_handle = NULL;
    }
    else
    {
        /*This is not possible ; print error message*/
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Session handle passed 0x[%x]didnot match what is stored in the handle list0x[%x]",
                        hSearch_session,
                        f_nav_pgn_handle_list[indx].unique_handle));
    }

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_RemoveSessionFromPGNList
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
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_RemoveSessionFromPGNList(
                                                    NAV_IN NAV_SRH_PGN_INSTANCE *pPgn_instance,
                                                    NAV_IN NAV_SESSION_TYPE sess_type,
                                                    NAV_IN void* sess_data)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_SRH_PGN_SEARCH_SESSION *tmp1, *tmp2;
    NAV_SRH_PGN_SEARCH_SESSION *pSession = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_RemoveSessionFromPGNList");
    NAV_LOG_ENTRY();

    /*NOTE! : Mutex Lock Unlock to be put at the caller side*/
    do
    {
        /*No NULL checks please*/
        switch(sess_type)
        {
            case NAV_SESSION_TYPE_SEARCH_SESSION:
            {
                pSession = (NAV_SRH_PGN_SEARCH_SESSION*)sess_data;
                /*Add to the head*/
                tmp1 = pPgn_instance->search_session;
                tmp2 = pPgn_instance->search_session;

                while(NULL != tmp2)
                {
                    if(pSession == tmp2)
                    {
                        if(pPgn_instance->search_session == tmp2)
                        {
                            pPgn_instance->search_session = tmp2->srh_ssn_next;
                        }
                        else
                        {
                            /*found*/
                            tmp1->srh_ssn_next = tmp2->srh_ssn_next;
                        }
                        int_status = NAV_PGN_STATUS_OK;
                        break;
                    }
                    tmp1 = tmp2;
                    tmp2 = tmp2->srh_ssn_next;
                }
                break;
            }

            case NAV_SESSION_TYPE_BROWSE_SESSION:
            case NAV_SESSION_TYPE_DISCOVERY_SESSION:
            default:
            {
                int_status = NAV_PGN_STATUS_INVALID_PARAM;
                break;
            }
        }
    }while(0);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Search session 0x[%x]removed from list of search sessions for Plugin",
                    sess_data));

    NAV_LOG_EXIT();

    return int_status;
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_INT_DestroySearchSessionParams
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
static void NAV_Plugin_Mgr_DestroySearchSessionParams(
                                            NAV_IN  NAV_SRH_PGN_SEARCH_SESSION *psearch_session)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_INT_DestroySearchSessionParams");
    NAV_LOG_ENTRY();

    if(psearch_session->nsp_nav_search_parambag != PARAMBAG_INVALID_HANDLE)
    {
        PARAMBAG_API_ParameterBagDestroy(psearch_session->nsp_nav_search_parambag);
    }

    if(psearch_session->nsp_nav_gsa_srhconfig != NULL)
    {
        NAV_Plugin_Free((void*)(psearch_session->nsp_nav_gsa_srhconfig));
    }

    /*Memory to be freed only in case search/ retrieval is not in progress*/
    if(psearch_session->search_ssn_state.search_query_state.query_state.searchq_state
                                                                != NAV_PLUGIN_SEARCH_QUERY_STATE_IN_PROGRESS)
    {
        NAV_Plugin_INT_ResetNAVListInfo(NAV_SRH_PGN_SSN_LIST_TYPE_SEARCH_NAVLIST, psearch_session);
    }


    /*Memory to be freed only in case search/ retrieval is not in progress*/
    if(psearch_session->search_ssn_state.retrieve_query_state.query_state.retrieveq_state
                                                                != NAV_PLUGIN_RETRIEVE_QUERY_STATE_IN_PROGRESS)
    {
        NAV_Plugin_INT_ResetNAVListInfo(NAV_SRH_PGN_SSN_LIST_TYPE_RETRIEVE_NAVLIST, psearch_session);
    }

    NAV_Plugin_INT_ResetDListInfo(psearch_session);

    if((psearch_session->search_ssn_state.search_query_state.query_state.searchq_state
                                                                != NAV_PLUGIN_SEARCH_QUERY_STATE_IN_PROGRESS)
        && (psearch_session->search_ssn_state.retrieve_query_state.query_state.retrieveq_state
                                                                != NAV_PLUGIN_RETRIEVE_QUERY_STATE_IN_PROGRESS))
    {
        /*Destroy the information set in parambag only if none fo the queries is in rpogress*/
        if(psearch_session->pNav_sort_crit)
        {
            NAV_Plugin_INT_FreeNAVSortCriteria(psearch_session->pNav_sort_crit);
            psearch_session->pNav_sort_crit = NULL;
        }

        if(psearch_session->pNav_srh_crit)
        {
            NAV_Plugin_INT_FreeNAVSearchCriteria(psearch_session->pNav_srh_crit);
            psearch_session->pNav_srh_crit = NULL;
        }

        if(psearch_session->pNav_srh_filters)
        {
            NAV_Plugin_INT_FreeNAVSearchFilters(psearch_session->pNav_srh_filters);
            psearch_session->pNav_srh_filters = NULL;
        }

        if(psearch_session->pNav_srh_assettypes)
        {
            NAV_Plugin_INT_FreeNAVSearchAssetTypes(psearch_session->pNav_srh_assettypes);
            psearch_session->pNav_srh_assettypes = NULL;
        }

    }
    else
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Memory shall not be destroyed for query; search query state[%d], retr query state[%d]",
                        psearch_session->search_ssn_state.search_query_state.query_state.searchq_state,
                        psearch_session->search_ssn_state.retrieve_query_state.query_state.retrieveq_state));
    }


    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_DestroySearchSession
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
void NAV_Plugin_Mgr_DestroySearchSession(
                                        NAV_IN  NAV_SRH_PGN_INSTANCE *pPgn_instance,
                                        NAV_IN  NAV_SRH_PGN_SEARCH_SESSION *psearch_session)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_DestroySearchSession");
    NAV_LOG_ENTRY();

    /*NOTE! Mutex Lock and Unlock in outer function*/

    NAV_Plugin_Mgr_DestroySearchSessionParams(psearch_session);

    if(psearch_session->pgn_srh_session_handle != 0)
    {
        NAV_Plugin_Mgr_FreeSessionHandle(psearch_session->pgn_srh_session_handle);
    }

    int_status = NAV_Plugin_Mgr_RemoveSessionFromPGNList(
                                            pPgn_instance,
                                            NAV_SESSION_TYPE_SEARCH_SESSION,
                                            psearch_session);
    if(int_status == NAV_PGN_STATUS_OK)
    {
        NAV_Plugin_Free(psearch_session);
        pPgn_instance->num_active_search_session--;

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Session destroyed: num of active sessions with plugin[%d]",
                        pPgn_instance->num_active_search_session));
    }

    NAV_LOG_EXIT();

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_ComparePluginInstance
*
******************************************************************************/
/*!
*  \brief: This function compares two plugin instances data. The property to be
*          compared is passed as input.
*
*  \param[in]: pPgn_instance:    Pointer to plugin instance
*              compare_criteria: Criteria on which the match should be performed.
*              reference_data:   Property data which should be matched while searching the
*                                plugin instance.
*  \param[out]: None
*  \return:     match_found_status: match found / not.
*
******************************************************************************/
static BOOLEAN NAV_Plugin_Mgr_ComparePluginInstance(
                                        NAV_IN NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                        NAV_IN NAV_PGN_INT_PGNINSTANCE_COMPARE_CRITERIA compare_criteria,
                                        NAV_IN void*   reference_data)
{
    NAV_UBYTE* server_udn = NULL;
    NAV_ULONG* pDeviceid = NULL;
    GSA_PLUGIN_HANDLE* gsa_reg_hdl = NULL;
    BOOLEAN found = FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_ComparePluginInstance");
    NAV_LOG_ENTRY();

    switch(compare_criteria)
    {
        case NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_SERVERUDN:
            server_udn = (NAV_UBYTE*)reference_data;

            if(strcmp((char*)pPgn_instance->pgn_prop.server_udn, (char*)server_udn) == 0)
            {
                found = TRUE;
            }

            break;

        case NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_DEVICEID:
            pDeviceid = (NAV_ULONG*)reference_data;
            if(pPgn_instance->device_id == *pDeviceid)
            {
                found = TRUE;
            }
            break;

        case NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_GSA_REGISTRATION_HANDLE:
            gsa_reg_hdl = (GSA_PLUGIN_HANDLE*)reference_data;

            NAV_LOG_HIGH_REPORT((
                            NAV_TRACE_INFO_HIGH_REPORT,
                            "pPgn_instance->pgn_reg_handle = %d,*gsa_reg_hdl = %d\n",
                            pPgn_instance->pgn_reg_handle,*gsa_reg_hdl));

            if(pPgn_instance->pgn_reg_handle == *gsa_reg_hdl)
            {
                found = TRUE;
            }
            break;

        default:
            break;
    }

    NAV_LOG_EXIT();

    return found;
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_FetchMatchingInstance
*
******************************************************************************/
/*!
*  \brief: This function gets the plugin instance on the basis of criteria provided.
*          In case the plugin instance for the property data not already exists, the
*          function allocates a new instance slot.
*
*  \param[in]: find_criteria:  Criteria on which the match should be performed.
*              reference_data: Data which should be matched while searching the plugin
*                              plugin instance.
*  \param[out]: pgn_instance: Pointer to found plugin instance.
*  \return:     pgn_found_status: Found / not. If found, whether the one already existed or
*               new slot is allocated.
*
******************************************************************************/
BOOLEAN NAV_Plugin_Mgr_FetchMatchingInstance(
                                        NAV_IN NAV_PGN_INT_PGNINSTANCE_COMPARE_CRITERIA find_criteria,
                                        NAV_IN void*   reference_data,
                                        NAV_OUT NAV_SRH_PGN_INSTANCE** pgn_instance)
{
    NAV_UBYTE     pgn_indx = 0;

    BOOLEAN pgn_found_status = FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_FetchMatchingInstance");
    NAV_LOG_ENTRY();

    NAV_Plugin_MutexLock();

    /*Not enforcing any NULL pointer checks here*/
    /*NOTE: Difference from NAV_Plugin_Mgr_GetFreeOrMatchingInstance is that
    this function shall return only matched instance*/

    for(pgn_indx = 0; pgn_indx < NAV_SRH_PGN_MAX_INSTANCES; pgn_indx++)
    {
        if(f_nav_srh_plugin_instance[pgn_indx].pgn_state & NAV_SRH_PGN_INSTANCE_STATE_INITIALISED)
        {
            /*Compare the plugin instances*/
            if(NAV_Plugin_Mgr_ComparePluginInstance(
                                                &f_nav_srh_plugin_instance[pgn_indx],
                                                find_criteria,
                                                reference_data) == TRUE)
            {
                *pgn_instance = &f_nav_srh_plugin_instance[pgn_indx];

                f_nav_srh_plugin_instance[pgn_indx].reference_count++;

                pgn_found_status = TRUE;
                break;
            }
        }
    }

    NAV_Plugin_MutexUnlock();

    NAV_LOG_EXIT();

    return pgn_found_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_GetFreeOrMatchingInstance
*
******************************************************************************/
/*!
*  \brief: This function gets the plugin instance on the basis of criteria provided.
*          In case the plugin instance for the property data not already exists, the
*          function allocates a new instance slot.
*
*  \param[in]: find_criteria:  Criteria on which the match should be performed.
*              reference_data: Data which should be matched while searching the plugin
*                              plugin instance.
*  \param[out]: pgn_instance: Pointer to found plugin instance.
*  \return:     pgn_found_status: Found / not. If found, whether the one already existed or
*               new slot is allocated.
*
******************************************************************************/
NAV_PGN_INT_PGNINSTANCE_FOUND_STATUS NAV_Plugin_Mgr_GetFreeOrMatchingInstance(
                                                    NAV_IN NAV_PGN_INT_PGNINSTANCE_COMPARE_CRITERIA find_criteria,
                                                    NAV_IN void*   reference_data,
                                                    NAV_OUT NAV_SRH_PGN_INSTANCE** pgn_instance)
{
    NAV_UBYTE     pgn_indx = 0;
    BOOLEAN slot_found = FALSE;
    NAV_PGN_INT_PGNINSTANCE_FOUND_STATUS pgn_found_status
                                                    = NAV_PGN_PGNINSTANCE_FOUND_STATUS_NOTFOUND;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_GetFreeOrMatchingInstance");
    NAV_LOG_ENTRY();

    NAV_Plugin_MutexLock();

    /*Not enforcing any NULL pointer checks here*/

    for(pgn_indx = 0; pgn_indx < NAV_SRH_PGN_MAX_INSTANCES; pgn_indx++)
    {
        if(!(f_nav_srh_plugin_instance[pgn_indx].pgn_state & NAV_SRH_PGN_INSTANCE_STATE_INITIALISED)
            && (slot_found == FALSE))
        {

            /*Save poitner to first frewe slot found*/
            *pgn_instance = &f_nav_srh_plugin_instance[pgn_indx];

            (*pgn_instance)->reference_count++;

            slot_found = TRUE;
            pgn_found_status = NAV_PGN_PGNINSTANCE_FOUND_STATUS_FOUND_NEW;
        }
        else
        {
            if(f_nav_srh_plugin_instance[pgn_indx].pgn_state & NAV_SRH_PGN_INSTANCE_STATE_INITIALISED)
            {
                /*Compare the plugin instances*/
                if(NAV_Plugin_Mgr_ComparePluginInstance(
                                                    &f_nav_srh_plugin_instance[pgn_indx],
                                                    find_criteria,
                                                    reference_data) == TRUE)
                {
                    *pgn_instance = &f_nav_srh_plugin_instance[pgn_indx];

                    (*pgn_instance)->reference_count++;

                    slot_found = TRUE;
                    pgn_found_status = NAV_PGN_PGNINSTANCE_FOUND_STATUS_FOUND_MATCHING;
                    break;
                }
            }
        }
    }

    if(slot_found == FALSE)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "MAX number fo plugin instances alaready initialised"));
    }

    NAV_Plugin_MutexUnlock();

    NAV_LOG_EXIT();

    return pgn_found_status;
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_AddSessionToSearchSessionList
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
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_AddSessionToSearchSessionList(
                                                NAV_IN NAV_SRH_PGN_INSTANCE *pPgn_instance,
                                                NAV_IN NAV_SESSION_TYPE sess_type,
                                                NAV_IN void* sess_data)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    /*NOTE! : Mutex Lock Unlock to be put at the caller side*/

    switch(sess_type)
    {
        case NAV_SESSION_TYPE_SEARCH_SESSION:
        {
            NAV_SRH_PGN_SEARCH_SESSION* pSession = (NAV_SRH_PGN_SEARCH_SESSION*)sess_data;
            NAV_SRH_PGN_SEARCH_SESSION* tmp;
            /*Add to the head*/
            tmp = pPgn_instance->search_session;
            pPgn_instance->search_session =  pSession;
            pSession->srh_ssn_next = tmp;
            int_status = NAV_PGN_STATUS_OK;
            break;
        }
        case NAV_SESSION_TYPE_BROWSE_SESSION:
        case NAV_SESSION_TYPE_DISCOVERY_SESSION:
        default:
        {
            int_status = NAV_PGN_STATUS_INVALID_PARAM;
            break;
        }
    }

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_AddNewSearchSsnToPlugin
*
******************************************************************************/
/*!
*  \brief - This function gets the new session for plugin instance and adds it to the list of search
*              sessions of plugin instance.
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_AddNewSearchSsnToPlugin(
                                                            NAV_IN  NAV_SRH_PGN_INSTANCE *pPgn_instance,
                                                            NAV_OUT NAV_SRH_PGN_SEARCH_SESSION  **psearch_session)
{
    /*NOTE! : Mutex Lock Unlock to be put at the caller side*/
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK ;
    NAV_SRH_PGN_SEARCH_SESSION* psession = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_AddNewSearchSsnToPlugin");
    NAV_LOG_ENTRY();

    do
    {
        if(pPgn_instance->num_active_search_session == NSP_MAX_SEARCH_SESSIONS_PER_PLUGIN)
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "NUM OF ACTIVE SEARCH SESSIONS HAS ALREADY RECHED MAX: [%d]",
                      NSP_MAX_SEARCH_SESSIONS_PER_PLUGIN));
            break;
        }

        psession = (NAV_SRH_PGN_SEARCH_SESSION*)NAV_Plugin_Malloc(sizeof(NAV_SRH_PGN_SEARCH_SESSION));
        if(psession == NULL)
        {
            break;
        }

        memset(psession, 0x0, sizeof(NAV_SRH_PGN_SEARCH_SESSION));

        int_status = NAV_Plugin_Mgr_AddSessionToSearchSessionList(pPgn_instance, NAV_SESSION_TYPE_SEARCH_SESSION, psession);
        if(int_status == NAV_PGN_STATUS_NOT_OK)
        {
            NAV_Plugin_Free(psession);
            break;
        }
        else
        {
            pPgn_instance->num_active_search_session++;
            psession->reference_count++;
            *psearch_session = psession;

        }

        int_status = NAV_PGN_STATUS_OK;
    }while(0);
    NAV_LOG_EXIT();

    return(int_status);
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_InitSearchSession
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
NAV_PGN_INT_STATUS NAV_Plugin_Mgr_InitSearchSession(
                                            NAV_IN NAV_SRH_PGN_INSTANCE *pPgn_instance,
                                            NAV_IN NAV_SRH_PGN_SEARCH_SESSION  ** ppsearch_session)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_SRH_PGN_SEARCH_SESSION  *psearch_session = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_InitSearchSession");
    NAV_LOG_ENTRY();

    NAV_Plugin_MutexLock();

    /*Not performing any NULL check sicne this fucntion is called internally from
    NAv plugin module*/
    do
    {
        if(pPgn_instance->pgn_state & NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "Server has already gone down; So cannot initiate search on it"));
            break;
        }

        int_status = NAV_Plugin_Mgr_AddNewSearchSsnToPlugin(pPgn_instance, ppsearch_session);
        if(int_status != NAV_PGN_STATUS_OK)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "Not able to get any free search session for the plugin"));
            break;
        }

        /*Put default values for thre search session fields*/
        psearch_session = *ppsearch_session;

        psearch_session->pgn_instance_handle      = pPgn_instance;

        psearch_session->ssn_state                = NAV_SRH_SSN_STATE_INITIALISED;

        psearch_session->search_ssn_state.search_query_state.query_results_state
                                                                        = NAV_SRH_PGN_RESULTS_STATE_UNDEF;
        psearch_session->search_ssn_state.search_query_state.query_state.searchq_state
                                                                        = NAV_PLUGIN_SEARCH_QUERY_STATE_UNDEF;

        psearch_session->search_ssn_state.retrieve_query_state.query_results_state
                                                                        = NAV_SRH_PGN_RESULTS_STATE_UNDEF;
        psearch_session->search_ssn_state.retrieve_query_state.query_state.retrieveq_state
                                                                        = NAV_PLUGIN_RETRIEVE_QUERY_STATE_UNDEF;

        NAV_Plugin_INT_ResetNAVListMemInfo(NAV_SRH_PGN_SSN_LIST_TYPE_SEARCH_NAVLIST, psearch_session);

        NAV_Plugin_INT_ResetNAVListMemInfo(NAV_SRH_PGN_SSN_LIST_TYPE_RETRIEVE_NAVLIST, psearch_session);

        psearch_session->cache_scope = NAV_TRUE;

        /*Assign unique handle to identify the search session*/
        int_status = NAV_Plugin_Mgr_CreateUniqueHandle(
                                            psearch_session,
                                            (uint32_t*)(&(psearch_session->pgn_srh_session_handle)));

    }while(0);

    NAV_Plugin_MutexUnlock();

    if(int_status != NAV_PGN_STATUS_OK)
    {
        if(psearch_session != NULL)
        {
            NAV_Plugin_Mgr_SetSearchSessionState(psearch_session, NAV_SRH_SSN_STATE_DESTROY_PENDING);
        }

        *ppsearch_session = NULL;

        NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                    "Create unique handle has failed"));
    }

    if(psearch_session)
    {
        NAV_Plugin_Mgr_LeaveSearchSession(psearch_session);
    }

    NAV_LOG_EXIT();
    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_DestroyPlgnInstanceWithId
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
static void NAV_Plugin_Mgr_DestroyPlgnInstanceWithId(NAV_SRH_PGN_INSTANCE* pPgn_instance)
{/*CQ01461654*/
    NAV_Plugin_Mgr_EnterPluginInstance(pPgn_instance);

    NAV_Plugin_Mgr_SetPluginInstanceState(pPgn_instance,NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING);

    NAV_Plugin_Mgr_LeavePluginInstance(pPgn_instance);
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_DestroyPlgnInstaceWithServerType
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
static void NAV_Plugin_Mgr_DestroyPlgnInstaceWithServerType(NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type)
{/*CQ01461654*/
    NAV_USHORT l_index = 0;
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_DestroyPlgnInstaceWithServerType");

    for(l_index = 0; l_index < NAV_SRH_PGN_MAX_INSTANCES; l_index++)
    {
        if(server_type == f_nav_srh_plugin_instance[l_index].server_type)
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                            "Setting PluginInstance[%p] state of [ServerType:%d] to NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING",
                            (&(f_nav_srh_plugin_instance[l_index])), server_type));

            NAV_Plugin_Mgr_DestroyPlgnInstanceWithId(&(f_nav_srh_plugin_instance[l_index]));
        }
    }
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_IsServerTypeValid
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
static NAV_BOOL NAV_Plugin_IsServerTypeValid(NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type)
{/*ULive01461654*/
    NAV_BOOL ret_val = NAV_FALSE;

    if((server_type > NAV_PGN_INSTANCE_MGR_SERVERTYPE_INVALID) &&
       (server_type < NAV_PGN_INSTANCE_MGR_SERVERTYPE_MAX))
    {
        ret_val = NAV_TRUE;
    }

    return ret_val;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_GetDiscSessionIDByServerType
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
NAV_OPERATION_HANDLE NAV_Plugin_GetDiscSessionIDByServerType(NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type)
{/*ULive01461654*/
    NAV_OPERATION_HANDLE session_handle = NAV_OP_INVALID_HANDLE;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_GetDiscSessionIDByServerType");

    if(NAV_TRUE == NAV_Plugin_IsServerTypeValid(server_type))
    {
        session_handle = f_discovery_session_id[server_type];
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                         "Received Unsupported ServerType argument [%d]",server_type));
    }
    return session_handle;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_SetDiscSessionIDByServerType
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
void NAV_Plugin_SetDiscSessionIDByServerType(NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type,
                                            NAV_OPERATION_HANDLE session_handle)
{/*ULive01461654*/
    NAV_LOG_DECLARE_FUNCTION("NAV_PluginSetDiscSessionIDByServerType");
    if(NAV_TRUE == NAV_Plugin_IsServerTypeValid(server_type))
    {
        f_discovery_session_id[server_type] = session_handle;
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                         "Discovery Session Handle does not exist for ServerType [%d]",server_type));
    }
}



void NAV_Plugin_SetParentDiscoverySessionHandleForServerType( NAV_OPERATION_HANDLE original_disc_handle,
																NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_SetParentDiscoverySessionHandleForServerType");
	
    NAV_LOG_ENTRY();
    if(NAV_TRUE == NAV_Plugin_IsServerTypeValid(server_type))
    {
        f_nav_srh_plugin_property[server_type].original_disc_handle= original_disc_handle;
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                         "Discovery Session Handle does not exist for ServerType [%d]",server_type));
    }

	
    NAV_LOG_EXIT();
}







NAV_BOOL NAV_Plugin_CheckifParentDiscoverySession( 	NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type,
														NAV_OPERATION_HANDLE op_handle)
{


    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_SetParentDiscoverySessionHandleForServerType");
	
    NAV_LOG_ENTRY();
	NAV_BOOL status = NAV_FALSE;
    if(NAV_TRUE == NAV_Plugin_IsServerTypeValid(server_type))
    {

			if( f_nav_srh_plugin_property[server_type].original_disc_handle == op_handle)
			{

				NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                         "original disc handle is same for  ServerType [%d]: original handle= 0x[%x] current_handle 0x[%x]	",
                         			server_type,f_nav_srh_plugin_property[server_type].original_disc_handle,op_handle));
				status = NAV_TRUE;
				

			}
			else
			{

				NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                         "original disc handle is different for  ServerType [%d]: original handle= 0x[%x] current_handle 0x[%x]	",
                         			server_type,f_nav_srh_plugin_property[server_type].original_disc_handle,op_handle));
				
			}
		
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                         "Discovery Session Handle does not exist for ServerType [%d]",server_type));
    }

	
    NAV_LOG_EXIT();
	return status;
}




/****************************************************************************
*
*  Function Name : NAV_Plugin_GetServerTypeFromDiscMonitorMode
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
static NAV_PGN_INSTANCE_MGR_SERVERTYPE NAV_Plugin_GetServerTypeFromDiscMonitorMode(NAV_DEVICE_MONITORED mon_mode)
{/*ULive01461654*/
    NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type = NAV_PGN_INSTANCE_MGR_SERVERTYPE_INVALID;
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_GetServerTypeFromDiscMonitorMode");

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Received Discovery Monitor Mode: %d", mon_mode));

    switch(mon_mode)
    {
        case NAV_DMS_MRDVR:
            server_type = NAV_PGN_INSTANCE_MGR_SERVERTYPE_MRDVR;
            break;

        case NAV_DMS_MEDIASHARE:
            server_type = NAV_PGN_INSTANCE_MGR_SERVERTYPE_MEDIASHARE;
            break;

        default:
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Unsupported Deiscovery Monitory Mode"));
            break;
    }

    return server_type;
}



#ifdef ENABLE_SERIES_COLLAPSE_SUPPORT
/*CQ1477913 : RootContainerBrowse*/
/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_InitStreamObjectsInfoDB
*
******************************************************************************/
/*!
*  \brief :
*
*  \param[in] :
*
*
*  \param[out] :
*  \return :
*
******************************************************************************/
static void NAV_Plugin_Mgr_InitStreamObjectsInfoDB()
{
	NAV_ULONG indx = 0;
    NAV_PGN_STREAM_OBJECT_INFO* pStrObj = NULL;

	for(; indx < NAV_PGN_MAX_STREAM_OBJECTS; indx++)
	{
    	pStrObj = &f_stream_objects[indx];

		pStrObj->in_use = NAV_FALSE;
		pStrObj->h_str_obj = NAV_STROBJ_INVALID_HANDLE;
		pStrObj->strobj_type = NAV_PGN_STREAM_OBJECT_TYPE_UNDEF;
	}
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_InitStreamObjectRequestInfoDB
*
******************************************************************************/
/*!
*  \brief :
*
*  \param[in] :
*
*
*  \param[out] :
*  \return :
*
******************************************************************************/
static void NAV_Plugin_Mgr_InitStreamObjectRequestInfoDB()
{
    NAV_PGN_STREAM_OBJECT_REQUEST_INFO* pBrowseReq = NULL;
    NAV_ULONG indx = 0;

	for(; indx < NAV_STROBJ_MAX_SIMULTANEOUS_REQUESTS; indx++)
	{
        pBrowseReq = &f_nav_pgn_streamobj_request_info[indx];

		pBrowseReq->h_str_obj = NAV_STROBJ_INVALID_HANDLE;
		pBrowseReq->device_id = 0;
		strncpy((char*)pBrowseReq->device_udn, "\0", (NAV_MAX_STR_LEN * sizeof(NAV_UBYTE)));
		pBrowseReq->user_cookie = NAV_PGN_INVALID_USER_COOKIE;
	}
}

/*CQ1477913 : RootContainerBrowse*/
/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_InitStreamObjects
*
******************************************************************************/
/*!
*  \brief :
*
*  \param[in] :
*
*
*  \param[out] :
*  \return :
*
******************************************************************************/
static void NAV_Plugin_Mgr_InitStreamObjects(void)
{
    NAV_Plugin_Mgr_InitStreamObjectsInfoDB();

    NAV_Plugin_Mgr_InitStreamObjectRequestInfoDB();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_GetPVRContainerID
*
******************************************************************************/
/*!
*  \brief :
*
*  \param[in] :
*
*
*  \param[out] :
*  \return :
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Mgr_GetPVRContainerID(NAV_BROWSE_RESPONSE* pBrowse_response,
                                                    NAV_IN NAVT_STRING container_id)
{
    NAV_UBYTE indx = 0;
    NAVT_REQUESTED_DATA_TYPES value = {0};
    NAV_UBYTE container_title[256];
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_GetPVRContainerID");
    NAV_LOG_ENTRY();

    for(indx = 0; indx < pBrowse_response->containers_returned; indx++)
    {
        value.str_value.strbuf = container_title;
        value.str_value.strlen = 256;

        memset(value.str_value.strbuf, 0x00, value.str_value.strlen * sizeof(NAV_UBYTE));

        NAVTOOLS_API_GetParameter_AtIndex(pBrowse_response->mrdvr_resp_handle,
                                            indx,
                                            1,
                                            PARAM_TYPE_TITLE,
                                            DATATYPE_STRING,
                                            &value);

        if(!strcmp((char*)value.str_value.strbuf, "PVR"))
        {
            value.str_value.strbuf = container_id.strbuf;
            value.str_value.strlen = container_id.strlen;

            memset(value.str_value.strbuf, 0x00, value.str_value.strlen * sizeof(NAV_UBYTE));

            if(NAVT_STATUS_OK == NAVTOOLS_API_GetParameter_AtIndex(
                                                            pBrowse_response->mrdvr_resp_handle,
                                                            indx,
                                                            1,
                                                            PARAM_TYPE_OBJECT_ID,
                                                            DATATYPE_STRING,
                                                            &value))
            {
                int_status = NAV_PGN_STATUS_OK;
                break;
            }
        }
    }
    NAV_LOG_EXIT();
    return int_status;
}


/*PLUGIN BROWSE RELATED FUCNTIONS START------------------------------------>*/

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_UpdatePVRContainerID
*
******************************************************************************/
/*!
*  \brief : This function updates the PVR container ID as received from NavTools into the plugin
*		instance structure.
*  \param[in] :pPgn_instance: Plugin instance for which update has to happen
*		 	pBrowse_response: Pointer to the browse respoinse
*
*  \param[out] : None
*  \return : status: OK if update successful
*				NOT OK otherwise
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Mgr_UpdatePVRContainerID(
                            NAV_SRH_PGN_INSTANCE* pPgn_instance,
                            NAV_BROWSE_RESPONSE * pBrowse_response)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_UBYTE pvr_container_id[NAV_MAX_STR_LEN];
    NAVT_STRING navt_str = {NAV_MAX_STR_LEN, pvr_container_id};

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_UpdatePVRContainerID");
    NAV_LOG_ENTRY();

    if(NAV_PGN_STATUS_OK ==
        (int_status = NAV_Plugin_Mgr_GetPVRContainerID(pBrowse_response, navt_str)))
    {
        NAV_Plugin_Mgr_UpdateDeviceProperties(pPgn_instance, NAV_SRH_PGN_ATTRIBUTE_PVR_CONTAINER_ID, &navt_str);


        NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "PVR container ID updated to [%s]",
                    pvr_container_id));

        int_status = NAV_Plugin_RegisterPluginInstanceWithGSA(pPgn_instance);
    }

    if(int_status != NAV_PGN_STATUS_OK)
    {
        /*Init operation is not successful; GO for freeing up the plugin instance*/
        NAV_Plugin_Mgr_SetPluginInstanceState(
                                    pPgn_instance,
                                    NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING );
    }

    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_NewBrowseRequest
*
******************************************************************************/
/*!
*  \brief : This funciton frees the slot from f_nav_pgn_streamobj_request_info structure based
*		on the handle or direct slot provided.
*  \param[in] : pSlot_to_be_freed: Pointer to the slot to be freed. Can be NULL.
*			handle: Handle of the slot to be freed. If pSlot_to_be_freed is NULL, this
*				    param must be porvided.
*			pUsercookie: The index of th slot to be freed.
*  \param[out] : None
*  \return : None
*
******************************************************************************/
static void NAV_Plugin_Mgr_FreeBrowseRequestSlot(
                                        NAV_IN NAV_PGN_STREAM_OBJECT_REQUEST_INFO* pSlot_to_be_freed,
                                        NAV_IN NAV_ULONG  handle,
                                        NAV_IN NAV_ULONG  pUsercookie)
{
    NAV_ULONG indx;
    NAV_PGN_STREAM_OBJECT_REQUEST_INFO* pBrowseRequestSlot = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_FreeBrowseRequestSlot");
    NAV_LOG_ENTRY();

    if(pSlot_to_be_freed)
    {
        pBrowseRequestSlot = pSlot_to_be_freed;
    }
    else
    {
        indx = pUsercookie;

        if(INDX_IN_LIMIT(indx)
            && (HANDLE_MATCHED(f_nav_pgn_streamobj_request_info[indx].h_str_obj, handle)))
        {
            pBrowseRequestSlot = &f_nav_pgn_streamobj_request_info[indx];
        }
    }

    if(pBrowseRequestSlot)
    {
        memset(pBrowseRequestSlot, 0x00, sizeof(NAV_PGN_STREAM_OBJECT_REQUEST_INFO));

        pBrowseRequestSlot->h_str_obj = NAV_STROBJ_INVALID_HANDLE;
        pBrowseRequestSlot->user_cookie = NAV_PGN_INVALID_USER_COOKIE;
    }
    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_GetBrowseRequestSlotByUserCookie
*
******************************************************************************/
/*!
*  \brief :
*
*  \param[in] :
*
*
*  \param[out] :
*  \return :
*
******************************************************************************/
NAV_PGN_STREAM_OBJECT_REQUEST_INFO* NAV_Plugin_Mgr_GetBrowseRequestSlotByUserCookie(
                                                                NAV_IN NAV_ULONG user_cookie)
{
    NAV_ULONG indx = 0;
    NAV_PGN_STREAM_OBJECT_REQUEST_INFO* pBrowseRequest = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_GetBrowseRequestSlotByUserCookie");
    NAV_LOG_ENTRY();

    indx = user_cookie;

    if(f_nav_pgn_streamobj_request_info[indx].user_cookie == user_cookie)
    {
        pBrowseRequest = &f_nav_pgn_streamobj_request_info[indx];

        NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "Browse request slot provided for user cookie [%d], address[%x], browse request device ID[%d], device UDN[%s]",
                    user_cookie,
                    pBrowseRequest,
                    pBrowseRequest->device_id,
                    pBrowseRequest->device_udn));
    }
    NAV_LOG_EXIT();

    return pBrowseRequest;

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_NewBrowseRequest
*
******************************************************************************/
/*!
*  \brief :
*
*  \param[in] :
*
*
*  \param[out] :
*  \return :
*
******************************************************************************/
static NAV_API_STATUS  NAV_Plugin_BrowseCB(
                              NAV_ULONG   browse_session_handle,
                              void *browse_response,
                              NAV_STROBJ_BROWSE_NOTIFY_TYPE ntfy_type,
                              NAV_STROBJ_API_TYPE api_type,
                              NAV_INT32 upnp_error_code,
                              NAV_STROBJ_USER_COOKIE user_ctx)
{
    NAV_BROWSE_RESPONSE *       pBrowse_response = NULL;
    NAV_PGN_STREAM_OBJECT_REQUEST_INFO* pBrowseRequestSlot = NULL;
    NAV_SRH_PGN_INSTANCE* pPgn_instance = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_BrowseCB");
    NAV_LOG_ENTRY();

    NAV_LOG_HIGH_REPORT((
                NAV_TRACE_INFO_HIGH_REPORT,
                "Browse CB received on user CTX [%x], notify tyupe[%d]",
                user_ctx, ntfy_type));


    pBrowse_response = (NAV_BROWSE_RESPONSE *)browse_response;

    pBrowseRequestSlot = NAV_Plugin_Mgr_GetBrowseRequestSlotByUserCookie(user_ctx);

    if((pBrowseRequestSlot != NULL)
        && (TRUE == NAV_Plugin_Mgr_FetchMatchingInstance(
                                        NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_SERVERUDN,
                                        &pBrowseRequestSlot->device_udn,
                                        &pPgn_instance)))
    {
        NAV_Plugin_Mgr_ReSetPluginInstanceState(pPgn_instance,
                                NAV_SRH_PGN_INSTANCE_STATE_BROWSE_IN_PROGRESS);
    }

    if( (NAV_STROBJ_API_TYPE_BROWSE != api_type)
        || (ntfy_type != NAV_BROWSE_OK)
        || (NAV_MRDVR_RESPONSE != pBrowse_response->type)
        || (pBrowse_response->mrdvr_resp_handle == NAVT_INVALID_NUM))
    {
        NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "One or More parameters are Invalid, ",
                    "browse_session_hdl: 0x%X ntfy_type: 0x%X api_type: 0x%X",
                    browse_session_handle, ntfy_type, api_type));

        /*Init operation is not successful; GO for freeing up the plugin instance*/
        NAV_Plugin_Mgr_SetPluginInstanceState(
                                    pPgn_instance,
                                    NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING );
    }
    else
    {
        if(pPgn_instance)
        {
            NAV_Plugin_Mgr_UpdatePVRContainerID(pPgn_instance, pBrowse_response);
        }
    }


    if(pBrowse_response->mrdvr_resp_handle != NAVT_INVALID_NUM)
    {
        NAVTOOLS_API_DestroyRespHandle(pBrowse_response->mrdvr_resp_handle);
    }

    if(pBrowseRequestSlot != NULL)
    {
        NAV_Plugin_Mgr_FreeBrowseRequestSlot(
                                    pBrowseRequestSlot,
                                    NAV_STROBJ_INVALID_HANDLE,
                                    NAV_PGN_INVALID_USER_COOKIE);
    }

    if(pPgn_instance)
    {
        NAV_Plugin_Mgr_LeavePluginInstance(pPgn_instance);
    }

    NAV_LOG_EXIT();

    return NAV_STATUS_OK;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_NewBrowseRequest
*
******************************************************************************/
/*!
*  \brief :
*
*  \param[in] :
*
*
*  \param[out] :
*  \return :
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_NewBrowseRequest(
                                            NAV_ULONG handle,
                                            NAV_ULONG   device_id,
                                            NAV_UBYTE* device_udn,
                                            NAV_ULONG*  pUsercookie)
{
    NAV_ULONG indx = 0;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_PGN_STREAM_OBJECT_REQUEST_INFO* pBrowse_request = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_NewBrowseRequest");
    NAV_LOG_ENTRY();

    for(indx = 0; indx < NAV_STROBJ_MAX_SIMULTANEOUS_REQUESTS; indx++)
    {
        pBrowse_request = &f_nav_pgn_streamobj_request_info[indx];

        if(pBrowse_request->h_str_obj == NAV_STROBJ_INVALID_HANDLE)
        {
            pBrowse_request->h_str_obj = handle;
            pBrowse_request->device_id = device_id;

            strncpy((char*)pBrowse_request->device_udn, (char*)device_udn, NAV_MAX_STR_LEN);

            pBrowse_request->user_cookie = indx;

            *pUsercookie = pBrowse_request->user_cookie;

            int_status = NAV_PGN_STATUS_OK;

            break;
        }
    }

    if(indx == NAV_STROBJ_MAX_SIMULTANEOUS_REQUESTS)
    {
        NAV_LOG_CRITICAL((
                     NAV_TRACE_INFO_CRITICAL,
                     "Maximum number of browse requests are already in USE; MAX number [%d]",
                     NAV_STROBJ_MAX_SIMULTANEOUS_REQUESTS));
    }
    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_PerformBrowseAction
*
******************************************************************************/
/*!
*  \brief :
*
*  \param[in] :
*
*
*  \param[out] :
*  \return :
*
******************************************************************************/
NAV_PGN_INT_STATUS  NAV_Plugin_Mgr_PerformBrowseAction(
                                            NAV_IN NAV_ULONG hStreamObject,
                                            NAV_IN NAV_ULONG device_id,
                                            NAV_IN NAV_UBYTE* device_udn)
{
    NAV_ULONG user_cookie;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_API_STATUS api_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_PerformBrowseAction");
    NAV_LOG_ENTRY();

    int_status = NAV_Plugin_Mgr_NewBrowseRequest(hStreamObject, device_id, device_udn, &user_cookie);

    if(int_status == NAV_PGN_STATUS_OK)
    {
        api_status = NAV_API_InvokeStreamObjectBrowseAction(hStreamObject,
                                                            device_id,
                                                            device_udn,
                                                            user_cookie);

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Browse request sent to navigator for UDN [%s] ",
                        device_udn));

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Browse request sent ot navigator for stream object handle [%x]  device ID [%d] "
                        "user cookie[%d] status[%d]",
                        hStreamObject,
                        device_id,
                        user_cookie,
                        api_status));

        if(api_status != NAV_STATUS_OK)
        {
            NAV_Plugin_Mgr_FreeBrowseRequestSlot(NULL, hStreamObject, user_cookie);
        }
        else
        {
            int_status  = NAV_PGN_STATUS_OK;
        }
    }
    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_GetStreamObjectHandleByType
*
******************************************************************************/
/*!
*  \brief :
*
*  \param[in] :
*
*
*  \param[out] :
*  \return :
*
******************************************************************************/
NAV_ULONG NAV_Plugin_Mgr_GetStreamObjectHandleByType(
                                NAV_IN NAV_PGN_STREAM_OBJECT_TYPE type)
{
    NAV_ULONG indx = 0;
    NAV_ULONG hStreamObj = NAV_STROBJ_INVALID_HANDLE;

    for(indx = 0; indx < NAV_PGN_MAX_STREAM_OBJECTS; indx++)
    {
        if(f_stream_objects[indx].strobj_type == type)
        {
            hStreamObj = f_stream_objects[indx].h_str_obj;
            break;
        }
    }
    return hStreamObj;
}


void NAV_Plugin_Mgr_DestroyBrowseStreamObject(
                                        NAV_IN NAV_ULONG handle)
{
    NAV_ULONG indx = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_DestroyBrowseStreamObject");
    NAV_LOG_ENTRY();

    for(indx = 0; indx < NAV_PGN_MAX_STREAM_OBJECTS; indx++)
    {
        if(f_stream_objects[indx].h_str_obj == handle)
        {
            f_stream_objects[indx].h_str_obj = NAV_STROBJ_INVALID_HANDLE;
            f_stream_objects[indx].strobj_type = NAV_PGN_STREAM_OBJECT_TYPE_UNDEF;
            f_stream_objects[indx].in_use = NAV_FALSE;
            break;
        }
    }

    NAV_LOG_EXIT();

}




/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_AllocateNewBrowseStreamObject
*
******************************************************************************/
/*!
*  \brief :
*
*  \param[in] :
*
*
*  \param[out] :
*  \return :
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_Mgr_AllocateNewBrowseStreamObject(
                                                    NAV_IN NAV_ULONG handle,
                                                    NAV_IN NAV_PGN_STREAM_OBJECT_TYPE type)
{
    NAV_ULONG indx = 0;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_OK;
    NAV_PGN_STREAM_OBJECT_INFO* pStream_obj = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_AllocateNewBrowseStreamObject");
    NAV_LOG_ENTRY();

    for(indx = 0; indx < NAV_PGN_MAX_STREAM_OBJECTS; indx++)
    {
        pStream_obj = &f_stream_objects[indx];

        if(pStream_obj->in_use == NAV_FALSE)
        {
            pStream_obj->h_str_obj = handle;
            pStream_obj->strobj_type = type;
            pStream_obj->in_use = NAV_TRUE;

            break;
        }
    }

    if(indx == NAV_PGN_MAX_STREAM_OBJECTS)
    {
        int_status = NAV_PGN_STATUS_NOT_OK;
    }
    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_FormBrowseParams
*
******************************************************************************/
/*!
*  \brief :
*
*  \param[in] :
*
*
*  \param[out] :
*  \return :
*
******************************************************************************/
static void NAV_Plugin_Mgr_FormBrowseParams (NAV_BROWSE_PARAM_INFO* pbrowseParams,
                                            NAV_OUT NAV_ULONG* num_of_browse_params)
{
    NAV_ULONG indx = 0;
    pbrowseParams[indx].param_name = NAV_BROWSE_PARAM_OBJECT_ID;
    pbrowseParams[indx].param_value.param_str_value = (NAV_UBYTE*)NAV_BROWSE_PARAM_VALUE_ZERO;

    indx++;
    pbrowseParams[indx].param_name = NAV_BROWSE_PARAM_BROWSE_FLAG;
    pbrowseParams[indx].param_value.param_generic = NAV_BROWSE_DIRETCHILDREN;

    indx++;
    pbrowseParams[indx].param_name = NAV_BROWSE_PARAM_STARTING_ID;
    pbrowseParams[indx].param_value.param_str_value = (NAV_UBYTE*)NAV_BROWSE_PARAM_VALUE_ZERO;

    indx++;
    pbrowseParams[indx].param_name = NAV_BROWSE_PARAM_REQESTED_COUNT;
    pbrowseParams[indx].param_value.param_str_value = (NAV_UBYTE*)NAV_BROWSE_PARAM_VALUE_ONE;

    indx++;

    *num_of_browse_params = indx;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_CreateBrowseStreamObject
*
******************************************************************************/
/*!
*  \brief :
*
*  \param[in] :
*
*
*  \param[out] :
*  \return :
*
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_CreateBrowseStreamObject(NAV_ULONG* pHandle)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_BROWSE_PARAM_INFO browse_param_info[NAV_BROWSE_PARAM_MAX];
    NAV_ULONG num_of_browse_params;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_CreateBrowseStreamObject");
    NAV_LOG_ENTRY();

    /*First time initialization*/
    if(NAV_STATUS_OK == NAV_API_CreateStreamObjectForBrowse(
													NAV_Plugin_BrowseCB,
													pHandle))
    {
        NAV_Plugin_Mgr_FormBrowseParams(browse_param_info, &num_of_browse_params);

        if(NAV_STATUS_OK == NAV_API_SetBrowseParamsInStreamObject(
                                                    *pHandle, num_of_browse_params, browse_param_info))
        {
            int_status = NAV_Plugin_Mgr_AllocateNewBrowseStreamObject(
                                        *pHandle,
                                        NAV_PGN_STREAM_OBJECT_TYPE_BROWSE_ROOT_CONTAINER);
        }

        /*Handling error scenario*/
        if((int_status != NAV_PGN_STATUS_OK) && (*pHandle != NAV_STROBJ_INVALID_HANDLE))
        {
            NAV_API_FreeStreamObject(*pHandle);
            *pHandle = NAV_STROBJ_INVALID_HANDLE;
        }
    }
    NAV_LOG_EXIT();

    return int_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Mgr_BrowseDevice
*
******************************************************************************/
/*!
*  \brief : This function performs browse operation on the device using the straem
*           object implementation.
*  \param[in] : device_id: IN: Device ID on which to invoke browse..
*               device_udn: IN: Device UDN on which to invoke browse.
*
*  \param[out] : None
*  \return : status: OK; if browse request is successfully sent to navigator
*                    NOT_OK: otherwise.
******************************************************************************/
static NAV_PGN_INT_STATUS NAV_Plugin_Mgr_BrowseDevice(
                                        NAV_IN NAV_ULONG device_id,
                                        NAV_IN NAV_UBYTE* device_udn)
{
    static NAV_BOOL browse_stream_obj_exists = NAV_FALSE;
    NAV_ULONG hStreamObject = NAV_STROBJ_INVALID_HANDLE;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Mgr_BrowseDevice");
    NAV_LOG_ENTRY();

    /*One time creation of browse object*/
    if(browse_stream_obj_exists  == false)
    {
        int_status = NAV_Plugin_Mgr_CreateBrowseStreamObject(&hStreamObject);
    }
    else
    {
        hStreamObject = NAV_Plugin_Mgr_GetStreamObjectHandleByType(
                                    NAV_PGN_STREAM_OBJECT_TYPE_BROWSE_ROOT_CONTAINER);
    }

    if(hStreamObject != NAV_STROBJ_INVALID_HANDLE)
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Browse stream object created OR found\n"));

        browse_stream_obj_exists = NAV_TRUE;

        int_status = NAV_Plugin_Mgr_PerformBrowseAction(hStreamObject,
                                                        device_id,
                                                        device_udn);
    }
    else
    {
        NAV_LOG_CRITICAL((
                     NAV_TRACE_INFO_CRITICAL,
                     "Creation/ Locating stream Browse object failed for Device ID [%d], UDN [%s]",
                     device_id,
                     device_udn));
    }

    NAV_LOG_EXIT();

    return int_status;
}


#endif
/*<------------------------------------PLUGIN BROWSE RELATED FUCNTIONS END*/


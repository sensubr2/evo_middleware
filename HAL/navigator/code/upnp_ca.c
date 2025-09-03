/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MH Core Service Layer
*  Task/Module Name    :  NAVIGATOR
*  File Name           :  navigator_ca.c
*  Author              :  Ajith J
*  Originated          :  26/4/2013
*
*  Description         :  Contains functions for SAC4 authentication and
*                         maintains a list of devices and there authentication
*                         status
*****************************************************************************/

/* includes */
#include <string.h>
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"
#include "upnp_ca.h"
#include "navigator_port.h"
#include "navigator_internal.h"
#include "navigator_discovery_mgr.h"
#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
#include "system_common.h"
#include "systemutil_dlist.h"
#include "sac_support.h"
#include "memman_api.h"
#include "memman.h"
#endif

#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT

/******************************* typedefs *************************************/
typedef struct upnp_ca_session_data
{
    NAV_UBYTE unique_data[NAV_MAX_UDN_LEN];
    NAV_ULONG session_handle;
    UPNP_CA_COOKIE cookie;
    UPNP_CA_AUTH_Cb sac_session_cb;
} UPNP_CA_SESSION_DATA;

typedef struct upnp_ca_update_payload
{
    NAV_ULONG session_handle;
    UPNP_CA_AUTH_STATUS upnp_auth_status;
    UPNP_CA_SESSION_DATA session_data;
} UPNP_CA_UPDATE_PAYLOAD;

/**************************** function pointer prototypes ****************************/
typedef UPNP_CA_STATUS (*UpdateCacheAndInvokeCallbackHdlr) (UPNP_CA_UPDATE_PAYLOAD *p_update_pld);

typedef UPNP_CA_STATUS (*UpnpCaCreateContextHdlrs)(void);

/*************************** Defines ********************************/
#define UPNP_CA_MEMORY_POOL_NAME "UPNP_CA_MEMORY_POOL"

#define UPNP_CA_MEMORY_POOL_SIZE (sizeof(UPNP_CA_SESSION_DATA) * NAV_MAX_MRDVR_DEVICES)

/*************************** static functions ********************************/
/* SAC status callback handler */
static UPNP_CA_STATUS UPNP_CA_SACStatusHandler(NAV_INT_PAYLOAD_TYPE payload_type,
                void* pHandler_param, void *sync_ret_handle);

/* CASM Callback function prototype */
static void UPNP_CA_SACStatusCallback(NAV_ULONG session_handle,
                        VGDRM_CLIENT_SAC_STATUS sac_status);

/* Static function prototypes */
static UPNP_CA_STATUS ValidateStartAuthParams(NAV_UBYTE *p_unique_id,
            NAV_UBYTE *p_ip_address, UPNP_CA_AUTH_Cb callback,
            UPNP_CA_COOKIE *p_cookie);

static UPNP_CA_STATUS
        AddToSessionDataList(UPNP_CA_SESSION_DATA *p_session_data);

static UPNP_CA_STATUS
        RemoveNodeFromListBySessionHandle(NAV_ULONG session_handle);

static UPNP_CA_STATUS
        GetSessionDataBySessionHandle(UPNP_CA_SESSION_DATA *p_session_data,
                                    NAV_ULONG session_handle);

static UPNP_CA_STATUS
        GetSessionDataByUniqueId(UPNP_CA_SESSION_DATA *p_session_data,
                                NAV_UBYTE *p_unique_id);

static SYSTEMUTIL_DLIST_ListNode_t
        GetNodeFromListBySessionHandle(NAV_ULONG session_handle);

static SYSTEMUTIL_DLIST_ListNode_t
        GetNodeFromListByUniqueId(NAV_UBYTE *p_uniqueId);

static int32_t
        CompareBySessionHandle(const void *p_data, const void *p_key);

static int32_t
        CompareByUniqueId(const void *p_data, const void *p_key);

static UPNP_CA_STATUS
        AllocateAndCopySessionData(UPNP_CA_SESSION_DATA *p_session_data,
                                   void **p_data);

static void
        FreeAllAlllocatedSessionDataMemory(SYSTEMUTIL_DLIST_List_t  list);

static UPNP_CA_STATUS
    SetSessionDataInUpdatePld(UPNP_CA_UPDATE_PAYLOAD *p_update_pld);

static UPNP_CA_STATUS
    UPNP_CA_InvokeCallback(UPNP_CA_UPDATE_PAYLOAD *p_update_pld);

static UPNP_CA_STATUS
    UpdateSessionDataListWithNewSessionData(UPNP_CA_UPDATE_PAYLOAD *p_update_pld);

static UPNP_CA_STATUS
    InitSessionData(UPNP_CA_SESSION_DATA *session_data,
            NAV_UBYTE *p_unique_id, NAV_UBYTE *p_ip_address,
            UPNP_CA_AUTH_Cb callback, UPNP_CA_COOKIE *p_cookie,
            NAV_ULONG session_handle);

static UPNP_CA_STATUS
    UpdateUpnpCASessionDataBySessionHdl(UPNP_CA_SESSION_DATA *p_session_data,
                                        ULONG session_handle);

static SYSTEMUTIL_DLIST_List_t UPNP_CA_GetSessionDList(void);

static UPNP_CA_STATUS UPNP_CA_CtxtCreate(void);

static void* UPNP_CA_CtxMalloc(uint32_t size);

static SYSTEM_STATUS UPNP_CA_CtxFree(void *p_ptr);

static int UPNP_CA_CtxPrintMsg(char *p_msg);

static int UPNP_CA_CtxPrintError(char *p_msg);

static UPNP_CA_STATUS UPNP_CA_CreateDlist(void);

static UPNP_CA_STATUS UPNP_CA_InitDlist(void);

static UPNP_CA_STATUS UPNP_CA_MemManInit(void);

static UPNP_CA_STATUS UPNP_CA_MemPoolCreate(void);

static UPNP_CA_STATUS UPNP_CA_DoContextInit(void);

static SYSTEM_STATUS UPNP_CA_DoContextUnInit(void);

static UPNP_CA_AUTH_STATUS UPNP_CA_ConvertSacStatusToUpnpCaAuthStatus(VGDRM_CLIENT_SAC_STATUS sac_status);

/*************************** GLOBAL Parameters ********************************/
extern OS_EVENT *NAV_EV_QUEUE;

/* Global Static variables */
static MEMMAN_API_MemoryPoolHandle *f_upnp_ca_mempool_handle = NULL;

static NAV_USHORT f_upnp_ca_init_counter = 0;

/* Used the hold the context for the link list that maintaines all
   SAC sessions data */
static SYSTEMUTIL_CTX_Context gContextUpnpCa = NULL;

/* The Link List that holds all the SAC sessions data */
static SYSTEMUTIL_DLIST_List_t sesion_data_list = NULL;

/* Handler functions that will be invoked when SAC callback happens */
static UpdateCacheAndInvokeCallbackHdlr UPNP_CA_UpdateCacheAndInvokeCallbackhdlr[] = {
                                                SetSessionDataInUpdatePld,
                                                UpdateSessionDataListWithNewSessionData,
                                                UPNP_CA_InvokeCallback,
                                                NULL};

/* Handler functions for creating the context. This contex will be used for
   Dlist creation */
static UpnpCaCreateContextHdlrs UPNP_CA_CreateContextHdlrs[] =  {
                                                UPNP_CA_MemManInit,
                                                UPNP_CA_MemPoolCreate,
                                                UPNP_CA_CtxtCreate,
                                                UPNP_CA_InitDlist,
                                                UPNP_CA_CreateDlist,
                                                NULL};

/**************************************************/
/*        API's exposed to external modules       */
/**************************************************/

/******************************************************************************
 *
 *  Function Name : UPNP_CA_InitUpnpCa
 *
 ******************************************************************************/
/*!
 *  \brief: This function is used to intitalise the session data link list.
 *          Before accessing any of the functionalities in this module the
 *          init should be done
 *
 *  \return UPNP_CA_STATUS
 *
 ******************************************************************************/
UPNP_CA_STATUS UPNP_CA_InitUpnpCa(void)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_InitUpnpCa");

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "\
             f_upnp_ca_init_counter[%d]", f_upnp_ca_init_counter));

    if (0 == f_upnp_ca_init_counter)
    {
        upnp_ca_status = UPNP_CA_DoContextInit();
    }

    if (UPNP_CA_STATUS_OK == upnp_ca_status)
    {
        f_upnp_ca_init_counter++;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d] \
         f_upnp_ca_init_counter[%d]", upnp_ca_status, f_upnp_ca_init_counter));

    return upnp_ca_status;
}

/******************************************************************************
 *
 *  Function Name : UPNP_CA_UnInitUpnpCa
 *
 ******************************************************************************/
/*!
 *  \brief: This function should be called to uninitaialise the UPNP CA module.
 *          All the memory requested by this module will be freed and also the
 *          link list will be released.
 *
 *  \return UPNP_CA_STATUS
 *
 ******************************************************************************/
UPNP_CA_STATUS UPNP_CA_UnInitUpnpCa(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_UnInitSesionDataList");

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "\
             f_upnp_ca_init_counter[%d]", f_upnp_ca_init_counter));

    if (0 != f_upnp_ca_init_counter)
    {
        f_upnp_ca_init_counter--;
        if (0 == f_upnp_ca_init_counter)
        {
            status = UPNP_CA_DoContextUnInit();
        }
        else
        {
            status = SYSTEMUTIL_STATUS_OK;
        }
    }

    if(SYSTEMUTIL_STATUS_OK == status)
    {
        upnp_ca_status = UPNP_CA_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "status[%d] \
         upnp_ca_status[%d] f_upnp_ca_init_counter[%d]",
         status, upnp_ca_status, f_upnp_ca_init_counter));

    return upnp_ca_status;
}

/******************************************************************************
 *
 *  Function Name : UPNP_CA_IsInitialized
 *
 ******************************************************************************/
/*!
 *  \brief: this is used to identify the upnp ca init status.
 *
 *  \return NAV_BOOL
 *
 ******************************************************************************/
NAV_BOOL UPNP_CA_IsInitialized(void)
{
    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_IsInitialized");

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "\
         f_upnp_ca_init_counter[%d]", f_upnp_ca_init_counter));

    return (f_upnp_ca_init_counter > 0 ? NAV_TRUE : NAV_FALSE);
}

/******************************************************************************
 *
 *  Function Name :UPNP_CA_StartAuthentication
 *
 ******************************************************************************/
/*!
 *  \brief: Opens a SAC session for the supplied IP and registers the session
 *          status callback. Also if the session creation is success the same
 *          will be added into the session data link list.
 *
 *  \return UPNP_CA_STATUS
 *
 ******************************************************************************/
UPNP_CA_STATUS UPNP_CA_StartAuthentication(NAV_UBYTE *p_unique_id,
            NAV_UBYTE *p_ip_address, NAV_USHORT port_no,
            UPNP_CA_AUTH_Cb callback, UPNP_CA_COOKIE *p_cookie)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
    NAV_ULONG session_handle = INVALID_VG_DRM_OBJECT_ID;
    UPNP_CA_SESSION_DATA session_data = {{0},0};
    SAC_SESSION_CONFIG sac_config = {SAC_SESSION_TYPE_4_0, {NULL}};
    SAC4_SESSION_CONFIG sac4_session_config = {p_ip_address, 0, (NAV_UBYTE*)"DRMS", UPNP_CA_SACStatusCallback};

    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_StartAuthentication");

    sac4_session_config.port_num = port_no;
    sac_config.sac_config.p_sac4_session_config = &sac4_session_config;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
        "port_num[%d] p_unique_id[%s]", sac4_session_config.port_num,
        p_unique_id));

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
        "p_ip_address[%s] callback[0x%x]", sac4_session_config.p_server_ip,
        sac4_session_config.session_callback));

    if (FALSE == UPNP_CA_IsInitialized())
    {
        upnp_ca_status = UPNP_CA_STATUS_NOT_INITIALISED;
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Not Initialised"));
    }
    else if (UPNP_CA_STATUS_OK != ValidateStartAuthParams(p_unique_id, p_ip_address,
                                  callback, p_cookie))
    {
        upnp_ca_status = UPNP_CA_STATUS_INVALID_PARAM;
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Invalid param"));
    }
    /* Checking whether already a session is open for same ID */
    else if (UPNP_CA_STATUS_OK == GetSessionDataByUniqueId(&session_data, p_unique_id))
    {
        upnp_ca_status = UPNP_CA_STATUS_OK;
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
          "Already a session with same ID ia alive, hence not creating a new one"));
    }
    /* Create the sac session. All the SAC notifications will be triggeres
     via the callback registered through this function */
    else if (CA_VGDRM_STATUS_OK != CA_DRM_CreateSACSession(&sac_config, &session_handle))
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,\
               "CA_DRM_CreateSACSession() failed"));
    }
    /* Filling the session data with proper information */
    else if (UPNP_CA_STATUS_OK != InitSessionData(&session_data,
            p_unique_id, p_ip_address, callback, p_cookie,
            session_handle))
    {
        /* Destroy the SAC session created if the init fails */
        CA_DRM_DestroySACSession(SAC_SESSION_TYPE_4_0, session_handle);
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"InitSessionData() failed"));
    }
    /* Adding the session data into the link list */
    else if (UPNP_CA_STATUS_OK != AddToSessionDataList(&session_data))
    {
        /* Destroy the SAC session created if adding the session data
           to link list failed */
        CA_DRM_DestroySACSession(SAC_SESSION_TYPE_4_0, session_handle);
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,\
                                      "AddToSessionDataList() failed"));
    }
    else
    {
        upnp_ca_status = UPNP_CA_STATUS_OK;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "upnp_ca_status[%d] session_handle[%d]",\
                         upnp_ca_status, session_handle));
    return upnp_ca_status;
}

/******************************************************************************
 *
 *  Function Name : UPNP_CA_StopAuthentication
 *
 ******************************************************************************/
/*!
 *  \brief: Destroys the sac session and fee all resources related to this.
 *
 *  \return NAV_DUMMY_CA_STATUS
 *
 ******************************************************************************/
UPNP_CA_STATUS UPNP_CA_StopAuthentication(NAV_UBYTE *p_unique_id)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;

    UPNP_CA_SESSION_DATA session_data = {{0},0};

    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_StopAuthentication");

    if (FALSE == UPNP_CA_IsInitialized())
    {
        upnp_ca_status = UPNP_CA_STATUS_NOT_INITIALISED;
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Not Initialised"));
    }
    if (NULL == p_unique_id)
    {
        upnp_ca_status = UPNP_CA_STATUS_INVALID_PARAM;
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Invalid param"));
    }
    /* Reterives the session data using the unique identifier */
    else if (UPNP_CA_STATUS_OK != GetSessionDataByUniqueId(&session_data, p_unique_id))
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"GetSessionDataByUniqueId() failed"));
    }
    /* Destroying the SAC session */
    else if (CA_VGDRM_STATUS_OK !=
        CA_DRM_DestroySACSession(SAC_SESSION_TYPE_4_0, session_data.session_handle))
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"CA_DRM_DestroySACSession() failed"));
    }
    else
    {
        upnp_ca_status = UPNP_CA_STATUS_OK;
    }

    /* Removing the node from list */
    RemoveNodeFromListBySessionHandle(session_data.session_handle);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}


/******************************************************************************
 *
 *  Function Name : UPNP_GetSessionHandleFromUDN
 *
 ******************************************************************************/
/*!
 *  \brief: Get Session handle from UDN.
 *
 *  \return upnp_ca_status: UPNP_CA_STATUS_OK if success; UPNP_CA_STATUS_NOT_OK otherwise
 *
 ******************************************************************************/

/* CQ2090153 */

UPNP_CA_STATUS UPNP_GetSacSessionIdFromUDN(NAV_ULONG *sac_session_id,NAV_UBYTE *p_unique_id)
{

    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
    CA_VGDRM_STATUS vg_drm_status = CA_VGDRM_STATUS_FAIL;

    UPNP_CA_SESSION_DATA session_data = {0};
    NAV_ULONG sac4_session_id = 0;

    NAV_LOG_DECLARE_FUNCTION("UPNP_GetSessionHandleFromUDN");
    if (FALSE == UPNP_CA_IsInitialized())
    {
       upnp_ca_status = UPNP_CA_STATUS_NOT_INITIALISED;
       NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Not Initialised"));
    }
    /* Reterives the session data using the unique identifier */
    else if (UPNP_CA_STATUS_OK != GetSessionDataByUniqueId(&session_data, p_unique_id))
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"GetSessionDataByUniqueId() failed"));
    }
    else
    {
        vg_drm_status = CA_DRM_GetSessionId(session_data.session_handle, &sac4_session_id);
        if( CA_VGDRM_STATUS_OK == vg_drm_status )
        {

            *sac_session_id = sac4_session_id;
            upnp_ca_status = UPNP_CA_STATUS_OK;
        }
        else
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "Not updating sac_session_id, vgdrm_status is %u",
                                      vg_drm_status));
        }
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}





/***************************************************************/
/***************************************************************/
/*                  Internal Static functions.                 */
/***************************************************************/
/***************************************************************/
/******************************************************************************
 *
 *  Function Name : UPNP_CA_ConvertSacStatusToUpnpCaAuthStatus
 *
 ******************************************************************************/
/*!
 *  \brief: This is the function which converts sac status to upnp ca
 *  authentication status
 *  \return NONE
 *
 ******************************************************************************/
static UPNP_CA_AUTH_STATUS UPNP_CA_ConvertSacStatusToUpnpCaAuthStatus(VGDRM_CLIENT_SAC_STATUS sac_status)
{
    UPNP_CA_AUTH_STATUS auth_status = UPNP_CA_AUTH_UNKNOWN_ERROR;

    switch(sac_status)
    {
        case VGDRM_CLIENT_SAC_STATUS_OK:
            auth_status = UPNP_CA_AUTH_SUCCESS;
        break;

        case VGDRM_CLIENT_SAC_STATUS_ERROR:
            auth_status = UPNP_CA_AUTH_ERROR;
        break;

        case VGDRM_CLIENT_SAC_STATUS_USER_CREDENTIALS_ERROR:
            auth_status = UPNP_CA_AUTH_USER_CREDENTIALS_ERROR;
        break;

        case VGDRM_CLIENT_SAC_STATUS_COMMUNICATION_ERROR:
            auth_status = UPNP_CA_AUTH_COMMUNICATION_ERROR;
        break;

        case VGDRM_CLIENT_SAC_STATUS_INVALID_CREDENTIALS_ERROR:
            auth_status = UPNP_CA_AUTH_INVALID_CREDENTIALS_ERROR;
        break;

        case VGDRM_CLIENT_SAC_STATUS_SEC_DEVICE_ERROR:
            auth_status = UPNP_CA_AUTH_SEC_DEVICE_ERROR;
        break;

        case VGDRM_CLIENT_SAC_STATUS_DEVICE_PROBLEM_ERROR:
            auth_status = UPNP_CA_AUTH_DEVICE_PROBLEM_ERROR;
        break;

        case VGDRM_CLIENT_SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR:
            auth_status = UPNP_CA_AUTH_NUM_OF_DEVICES_EXCEED_ERROR;
        break;

        case VGDRM_CLIENT_SAC_STATUS_SECURITY_ERROR:
            auth_status = UPNP_CA_AUTH_SECURITY_ERROR;
        break;

        case VGDRM_CLIENT_SAC_STATUS_TIMEOUT_ERROR:
            auth_status = UPNP_CA_AUTH_TIMEOUT_ERROR;
        break;

        case VGDRM_CLIENT_SAC_STATUS_SERVER_ERROR:
            auth_status = UPNP_CA_AUTH_SERVER_ERROR;
        break;

        case VGDRM_CLIENT_SAC_STATUS_OUT_OF_RESOURCE:
            auth_status = UPNP_CA_AUTH_OUT_OF_RESOURCE;
        break;

        case VGDRM_CLIENT_SAC_STATUS_SERVER_BUSY:
            auth_status = UPNP_CA_AUTH_SERVER_BUSY;
        break;

        case VGDRM_CLIENT_SAC_STATUS_UNKNOWN_ERROR:
        default:
            auth_status = UPNP_CA_AUTH_UNKNOWN_ERROR;
        break;
    }

    return auth_status;
}

/******************************************************************************
 *
 *  Function Name : UPNP_CA_SACStatusCallback
 *
 ******************************************************************************/
/*!
 *  \brief: This is the function which receives all SAC session callback
 *          notification. This function will post the CASM sac status to
 *          navigator task context.
 *
 *  \return NONE
 *
 ******************************************************************************/
static void UPNP_CA_SACStatusCallback(NAV_ULONG session_handle,
                        VGDRM_CLIENT_SAC_STATUS sac_status)
{
    NAV_USHORT os_status;
    NAV_INT_PAYLOAD nav_task_payload = {0};
    UPNP_CA_AUTH_STATUS_CB_PLD *upnp_ca_auth_pld = NULL;

    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_SACStatusCallback");

    upnp_ca_auth_pld = NAV_PORT_malloc(sizeof(UPNP_CA_AUTH_STATUS_CB_PLD));

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "session_handle:[%d] sac_status:[%d]",
                          session_handle, sac_status));

    upnp_ca_auth_pld->auth_status = UPNP_CA_ConvertSacStatusToUpnpCaAuthStatus(sac_status);

#ifdef ENABLE_IPC_MILESTONE_DBG
    if(upnp_ca_auth_pld->auth_status == UPNP_CA_AUTH_SUCCESS)
    {
       IPC_MILESTONE_NAV_LOG((NAV_TRACE_INFO_MILESTONE,"IPCMSB6 SAC4 DONE"));
    }
    else
    {
        IPC_MILESTONE_NAV_LOG((NAV_TRACE_INFO_MILESTONE,"IPCMSB6 SAC4 FAILED %i ",sac_status));
    }
#endif /*ENABLE_IPC_MILESTONE_DBG*/


    upnp_ca_auth_pld->session_handle = session_handle;

    /*post to NAV task*/
    nav_task_payload.type = NAV_INT_PAYLOAD_TYPE_DEV_AUTHENTICATION;
    nav_task_payload.pHandler_param = upnp_ca_auth_pld;
    nav_task_payload.handler = (NAV_INT_EventHandler)UPNP_CA_SACStatusHandler;

    os_status = OSQEasyPost(&nav_task_payload,
                            sizeof(NAV_INT_PAYLOAD),
                            NAV_EV_QUEUE,
                            OSGetTaskID(),
                            NAV_TASK_ID,
                            NAV_EV_NEW_WORK);

    if (OS_NO_ERR != os_status)
    {
        NAV_PORT_free(upnp_ca_auth_pld); /*free the payload*/
        NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "OSQEasyPost failed with status X%X", os_status));
    }
}

/******************************************************************************
 *
 *  Function Name : UPNP_CA_SACStatusHandler
 *
 ******************************************************************************/
/*!
 *  \brief: This is the hanlder function for all SAC session callback. This
 *          function will also notify the clients about the SAC status. If
 *          any notification to client fails, the session will be clossed
 *          and all memory related to that session will be freed.
 *
 *  \return UPNP_CA_STATUS
 *
 ******************************************************************************/
static UPNP_CA_STATUS UPNP_CA_SACStatusHandler(NAV_INT_PAYLOAD_TYPE payload_type,
                              void* pHandler_param, void *sync_ret_handle)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_OK;
    UPNP_CA_UPDATE_PAYLOAD update_pld = {0};
    NAV_USHORT l_index = 0;
    UPNP_CA_AUTH_STATUS_CB_PLD *upnp_ca_auth_pld =
                       (UPNP_CA_AUTH_STATUS_CB_PLD*)pHandler_param;

    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_SACStatusHandler");

    sync_ret_handle = sync_ret_handle;
    payload_type = payload_type;

    update_pld.upnp_auth_status = upnp_ca_auth_pld->auth_status;
    update_pld.session_handle = upnp_ca_auth_pld->session_handle;

    NAV_PORT_free(pHandler_param);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "sac_status[%d] handle:%d",
            update_pld.upnp_auth_status, update_pld.session_handle));

    /* Invokes different handler functions which will update the
       session data with session id and notify the SAC status to client */
    while((UPNP_CA_UpdateCacheAndInvokeCallbackhdlr[l_index] != NULL)
        && (UPNP_CA_STATUS_OK == upnp_ca_status))
    {
        upnp_ca_status =
            UPNP_CA_UpdateCacheAndInvokeCallbackhdlr[l_index](&update_pld);

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "status[%d] and index[%d]", upnp_ca_status, l_index));
        l_index++;
    }

    if (UPNP_CA_STATUS_OK != upnp_ca_status)
    {
        /* Stoping the SAC session:
           1. As there is not valid entry found in the session data list
           2. Notification to client failed
           3. Retrieving the session ID failed. */
        UPNP_CA_StopAuthentication(update_pld.session_data.unique_data);
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]", upnp_ca_status));
    return upnp_ca_status;
}

/***************************************************************/
/*    Functions related to Session data link list handling.    */
/***************************************************************/
static SYSTEMUTIL_DLIST_List_t UPNP_CA_GetSessionDList()
{
    return sesion_data_list;
}

static UPNP_CA_STATUS AddToSessionDataList(UPNP_CA_SESSION_DATA *p_session_data)
{
    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;
    void *p_data = NULL;
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;


    NAV_LOG_DECLARE_FUNCTION("AddToSessionDataList");

    if (UPNP_CA_STATUS_OK !=
                AllocateAndCopySessionData(p_session_data, &p_data))
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"AllocateAndCopySessionData() failed"));
    }
    else if (SYSTEMUTIL_STATUS_OK !=
                SYSTEMUTIL_DLIST_NodeCreate(&list_node, gContextUpnpCa, p_data))
    {
        free(p_data);
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"SYSTEMUTIL_DLIST_NodeCreate() failed"));
    }
    else if (SYSTEMUTIL_STATUS_OK !=
                SYSTEMUTIL_DLIST_Append(UPNP_CA_GetSessionDList(), list_node))
    {
        free(p_data);
        SYSTEMUTIL_DLIST_NodeDestroy(list_node);
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"SYSTEMUTIL_DLIST_Append() failed"));
    }
    else
    {
        upnp_ca_status = UPNP_CA_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}

static UPNP_CA_STATUS AllocateAndCopySessionData(
                        UPNP_CA_SESSION_DATA *p_session_data,
                        void **p_data)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;


    NAV_LOG_DECLARE_FUNCTION("AllocateAndCopySessionData");

    *p_data = (void*)NAV_PORT_malloc(sizeof(UPNP_CA_SESSION_DATA));

    if (NULL != *p_data)
    {
        memcpy(*p_data, p_session_data, sizeof(UPNP_CA_SESSION_DATA));
        upnp_ca_status = UPNP_CA_STATUS_OK;

    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}

static void FreeAllAlllocatedSessionDataMemory(
                            SYSTEMUTIL_DLIST_List_t  list)
{
    SYSTEMUTIL_DLIST_ListNode_t current_node = NULL;
    SYSTEMUTIL_DLIST_ListNode_t next_node = NULL;

    NAV_LOG_DECLARE_FUNCTION("FreeAllAlllocatedSessionDataMemory");

    current_node = SYSTEMUTIL_DLIST_First(list);

    while (current_node != NULL)
    {
        NAV_PORT_free(SYSTEMUTIL_DLIST_NodeGet(current_node));
        next_node = SYSTEMUTIL_DLIST_Next(list, current_node);
        current_node = next_node;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_HIGH_REPORT,\
         "FreeAllAlllocatedSessionDataMemory() Free success"));
}

static UPNP_CA_STATUS RemoveNodeFromListBySessionHandle(NAV_ULONG session_handle)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;

    NAV_LOG_DECLARE_FUNCTION("RemoveNodeFromListBySessionHandle");

    list_node = GetNodeFromListBySessionHandle(session_handle);

    if (list_node != NULL)
    {
        NAV_PORT_free(SYSTEMUTIL_DLIST_NodeGet(list_node));

        if ((SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_Remove(UPNP_CA_GetSessionDList(), list_node)) &&
             (SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_NodeDestroy(list_node)))
        {
            upnp_ca_status = UPNP_CA_STATUS_OK;
        }
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}

static UPNP_CA_STATUS GetSessionDataBySessionHandle(
                                    UPNP_CA_SESSION_DATA *p_session_data,
                                    NAV_ULONG session_handle)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;

    NAV_LOG_DECLARE_FUNCTION("GetSessionDataBySessionHandle");

    list_node = GetNodeFromListBySessionHandle(session_handle);

    if (list_node != NULL)
    {
        memcpy(p_session_data, SYSTEMUTIL_DLIST_NodeGet(list_node),
                         sizeof(UPNP_CA_SESSION_DATA));
        upnp_ca_status = UPNP_CA_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}

static UPNP_CA_STATUS GetSessionDataByUniqueId(
                            UPNP_CA_SESSION_DATA *p_session_data,
                            NAV_UBYTE *p_unique_id)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;

    NAV_LOG_DECLARE_FUNCTION("GetSessionDataByUniqueId");

    list_node = GetNodeFromListByUniqueId(p_unique_id);

    if (list_node != NULL)
    {
        memcpy(p_session_data, SYSTEMUTIL_DLIST_NodeGet(list_node),
                        sizeof(UPNP_CA_SESSION_DATA));
        upnp_ca_status = UPNP_CA_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}

static UPNP_CA_STATUS UpdateUpnpCASessionDataBySessionHdl(
                UPNP_CA_SESSION_DATA *p_session_data, ULONG session_handle)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;

    NAV_LOG_DECLARE_FUNCTION("GetSessionDataBySessionHandle");

    list_node = GetNodeFromListBySessionHandle(session_handle);

    if (list_node != NULL)
    {
        memcpy(SYSTEMUTIL_DLIST_NodeGet(list_node), p_session_data,
                         sizeof(UPNP_CA_SESSION_DATA));
        upnp_ca_status = UPNP_CA_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}

static SYSTEMUTIL_DLIST_ListNode_t GetNodeFromListBySessionHandle(
                                                NAV_ULONG session_handle)
{
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;

    NAV_LOG_DECLARE_FUNCTION("GetNodeFromListBySessionHandle");

    node = SYSTEMUTIL_DLIST_Find(UPNP_CA_GetSessionDList(),
                                    &session_handle, CompareBySessionHandle);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "node address[0x%x]", node));

    return node;
}

static int32_t CompareBySessionHandle(const void *p_data, const void *p_key)
{
    int32_t status = -1;
    const UPNP_CA_SESSION_DATA *p_session_data = (UPNP_CA_SESSION_DATA*)p_data;

    NAV_LOG_DECLARE_FUNCTION("ComparebySessionHandle");

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "session_handle[%d], p_key[%d]",\
           p_session_data->session_handle, *((NAV_ULONG*)p_key)));

    if (p_session_data->session_handle == *((NAV_ULONG*)p_key))
    {
        status = 0;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "status[%d]", status));

    return status;
}

static SYSTEMUTIL_DLIST_ListNode_t GetNodeFromListByUniqueId(
                                             NAV_UBYTE *p_unique_id)
{
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;

    NAV_LOG_DECLARE_FUNCTION("GetNodeFromListByUniqueId");

    node = SYSTEMUTIL_DLIST_Find(UPNP_CA_GetSessionDList(),
                                p_unique_id, CompareByUniqueId);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "node address[0x%x]", node));

    return node;
}

static int32_t CompareByUniqueId(const void *p_data, const void *p_key)
{
    int32_t status = -1;
    const UPNP_CA_SESSION_DATA *p_session_data = (UPNP_CA_SESSION_DATA*)p_data;

    NAV_LOG_DECLARE_FUNCTION("CompareByUniqueId");

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,\
          "unique_data[%s], p_key[%s]", p_session_data->unique_data, (char*)p_key));

    if (!(strncmp((char*)p_session_data->unique_data, (char*)p_key,
                    NAV_MAX_UDN_LEN)))
    {
        status = 0;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "status[%d]", status));

    return status;
}

static UPNP_CA_STATUS UPNP_CA_InitDlist(void)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_OK;
    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_InitDlist");

    if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Init())
    {
        SYSTEMUTIL_CTX_ContextDestroy(gContextUpnpCa);
        MEMMAN_API_MemoryPoolDestroyP(f_upnp_ca_mempool_handle);
        MEMMAN_API_Term();
        gContextUpnpCa = NULL;
        f_upnp_ca_mempool_handle = NULL;
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Failed in UPNP_CA_InitDlist"));
        upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
    }

    return upnp_ca_status;
}

static UPNP_CA_STATUS UPNP_CA_CreateDlist(void)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_OK;
    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_CreateDlist");

    if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Create(&sesion_data_list,
                    gContextUpnpCa, SYSTEMUTIL_DLIST_COUNT_T_MAX))
    {
        SYSTEMUTIL_DLIST_Term();
        SYSTEMUTIL_CTX_ContextDestroy(gContextUpnpCa);
        MEMMAN_API_MemoryPoolDestroyP(f_upnp_ca_mempool_handle);
        MEMMAN_API_Term();
        gContextUpnpCa = NULL;
        f_upnp_ca_mempool_handle = NULL;
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Failed in UPNP_CA_CreateDlist"));
        upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
    }

    return upnp_ca_status;
}

/*******************************************/
/*  Functions related to Context Creation. */
/*******************************************/
/******************************************************************************
 *
 *  Function Name : UPNP_CA_DoContextUnInit
 *
 ******************************************************************************/
/*!
 *  \brief: This function will free allocated space for the linked list
 *          and destroy the context.
 *
 *  \return SYSTEM_STATUS
 *
 ******************************************************************************/
static SYSTEM_STATUS UPNP_CA_DoContextUnInit()
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    FreeAllAlllocatedSessionDataMemory(UPNP_CA_GetSessionDList());
    status = SYSTEMUTIL_DLIST_DestroyNodes(UPNP_CA_GetSessionDList());
    status |= SYSTEMUTIL_DLIST_Destroy(UPNP_CA_GetSessionDList());
    status |= SYSTEMUTIL_DLIST_Term();
    status |= SYSTEMUTIL_CTX_ContextDestroy(gContextUpnpCa);
    status |= MEMMAN_API_MemoryPoolDestroyP(f_upnp_ca_mempool_handle);
    status |= MEMMAN_API_Term();
    gContextUpnpCa = NULL;
    f_upnp_ca_mempool_handle = NULL;

    return status;
}

/******************************************************************************
 *
 *  Function Name : UPNP_CA_DoContextInit
 *
 ******************************************************************************/
/*!
 *  \brief: This function will allocate space for the linked list.
 *
 *  \return UPNP_CA_STATUS
 *
 ******************************************************************************/
static UPNP_CA_STATUS UPNP_CA_DoContextInit()
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_OK;
    NAV_USHORT l_index = 0;

    while((UPNP_CA_CreateContextHdlrs[l_index] != NULL) &&
             (UPNP_CA_STATUS_OK == upnp_ca_status))
    {
        if (UPNP_CA_STATUS_OK != UPNP_CA_CreateContextHdlrs[l_index]())
        {
            upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
            break;
        }
        l_index++;
    }

    return upnp_ca_status;
}

static UPNP_CA_STATUS UPNP_CA_CtxtCreate(void)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_OK;
    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_CtxtCreate");

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(
                                        &gContextUpnpCa, UPNP_CA_CtxMalloc,
                                        UPNP_CA_CtxFree, UPNP_CA_CtxPrintMsg,
                                        UPNP_CA_CtxPrintError))
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Failed in UPNP_CA_CtxtCreate"));
        MEMMAN_API_MemoryPoolDestroyP(f_upnp_ca_mempool_handle);
        MEMMAN_API_Term();
        f_upnp_ca_mempool_handle = NULL;
        upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
    }

    return upnp_ca_status;
}

static UPNP_CA_STATUS UPNP_CA_MemManInit(void)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_MemManInit");

    if (MEMMAN_API_STATUS_OK != MEMMAN_API_Init())
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"MEMMAN_API_Init failed in UPNP CA"));
        upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
    }

    return upnp_ca_status;
}

static UPNP_CA_STATUS UPNP_CA_MemPoolCreate(void)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_MemPoolCreate");

    if(MEMMAN_API_STATUS_OK !=
                     MEMMAN_API_MemoryPoolCreateP(&f_upnp_ca_mempool_handle,
                                          UPNP_CA_MEMORY_POOL_NAME,
                                          0,NULL,UPNP_CA_MEMORY_POOL_SIZE,
                                          MEMMAN_API_MEMORY_POOL_NO_CHUNK,0U))
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"UPNP CA pool creation failed"));
        MEMMAN_API_Term();
        upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
    }

    return upnp_ca_status;
}

static void* UPNP_CA_CtxMalloc(uint32_t size)
{
    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_CtxMalloc");

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"UPNP_CA_CtxMalloc:[%d]",size));

    return MEMMAN_API_AllocStaticP(f_upnp_ca_mempool_handle, size);;
}

static SYSTEM_STATUS UPNP_CA_CtxFree(void *p_ptr)
{
    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_CtxFree");

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"UPNP_CA_CtxFree:[0x%x]",p_ptr));

    return MEMMAN_API_FreeStaticP(f_upnp_ca_mempool_handle, p_ptr);
}

static int UPNP_CA_CtxPrintMsg(char *p_msg)
{
    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_CtxPrintMsg");

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"%s", p_msg));
    p_msg = p_msg; /*To avoid PC Lint warnings*/
    return 0;
}

static int UPNP_CA_CtxPrintError(char *p_msg)
{
    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_CtxPrintError");

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"%s",p_msg));
    p_msg = p_msg; /*To avoid PC Lint warnings*/
    return 0;
}

/*******************************************/
/*    Functions related to Sac Session.    */
/*******************************************/
static UPNP_CA_STATUS SetSessionDataInUpdatePld(
                            UPNP_CA_UPDATE_PAYLOAD *p_update_pld)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("GetSessionData");

    upnp_ca_status = GetSessionDataBySessionHandle(&p_update_pld->session_data,
                                    p_update_pld->session_handle);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}

static UPNP_CA_STATUS UPNP_CA_InvokeCallback(UPNP_CA_UPDATE_PAYLOAD *p_update_pld)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("UPNP_CA_InvokeCallback");

    upnp_ca_status = p_update_pld->session_data.sac_session_cb(
                        p_update_pld->upnp_auth_status,
                        p_update_pld->session_data.unique_data,
                        &p_update_pld->session_data.cookie);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}

static UPNP_CA_STATUS UpdateSessionDataListWithNewSessionData(
                            UPNP_CA_UPDATE_PAYLOAD *p_update_pld)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("UpdateSessionDataListWithNewSessionData");

    if (UPNP_CA_STATUS_OK == UpdateUpnpCASessionDataBySessionHdl(
                                         &(p_update_pld->session_data),
                                         p_update_pld->session_handle))
    {
        upnp_ca_status = UPNP_CA_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]",\
          upnp_ca_status));

    return upnp_ca_status;
}

static UPNP_CA_STATUS InitSessionData(UPNP_CA_SESSION_DATA *p_session_data,
            NAV_UBYTE *p_unique_id, NAV_UBYTE *p_ip_address,
            UPNP_CA_AUTH_Cb callback, UPNP_CA_COOKIE *p_cookie,
            NAV_ULONG session_handle)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("InitSessionData");

    p_session_data->session_handle = session_handle;
    memcpy(p_session_data->unique_data, p_unique_id, NAV_MAX_UDN_LEN);
    p_session_data->sac_session_cb = callback;
    memcpy(&p_session_data->cookie, p_cookie, sizeof(UPNP_CA_COOKIE));

    upnp_ca_status = UPNP_CA_STATUS_OK;

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "upnp_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}

static UPNP_CA_STATUS ValidateStartAuthParams(NAV_UBYTE *p_unique_id,
            NAV_UBYTE *p_ip_address, UPNP_CA_AUTH_Cb callback,
            UPNP_CA_COOKIE *p_cookie)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_INVALID_PARAM;

    NAV_LOG_DECLARE_FUNCTION("ValidateStartAuthParams");

    if (p_unique_id != NULL && p_ip_address != NULL &&
        callback != NULL && p_cookie != NULL)
    {
         upnp_ca_status = UPNP_CA_STATUS_OK;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "upnp_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}

#else

/* Stub Functions */
UPNP_CA_STATUS UPNP_CA_StartAuthentication(NAV_UBYTE *p_unique_id,
               NAV_UBYTE *p_ip_address, NAV_USHORT port_no,
               UPNP_CA_AUTH_Cb callback, UPNP_CA_COOKIE *cookie)
{
    return UPNP_CA_STATUS_NOT_OK;
}

UPNP_CA_STATUS UPNP_CA_StopAuthentication(NAV_UBYTE *p_unique_id)
{
    return UPNP_CA_STATUS_NOT_OK;
}

UPNP_CA_STATUS UPNP_CA_UnInitUpnpCa(void)
{
    return UPNP_CA_STATUS_OK;
}

UPNP_CA_STATUS UPNP_CA_InitUpnpCa(void)
{
    return UPNP_CA_STATUS_OK;
}

NAV_BOOL UPNP_CA_IsInitialized(void)
{
    return NAV_FALSE;
}
/* CQ2090153 */
UPNP_CA_STATUS UPNP_GetSacSessionIdFromUDN(NAV_ULONG *sac_session_id,NAV_UBYTE *p_unique_id)
{
    return UPNP_CA_STATUS_OK;
}

#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */


/*****************************************************************************
*  Copyright (c) 2013  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :   Generic DRM Interface
*  Task/Module Name     :   SAC Initialisation and Configuration
*  File Name                  :   vg_drmsac4.c
*  Author                      :   Sandesh Shivalingaiah
*  Originated                 :
*
*  Description                :  Implementation for SAC4 support
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:    $$Author:     $$Date:     $
*
******************************************************************************/

/*
*******************************************************************************
                    INCLUDES
*******************************************************************************
*/
/* General includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "_n3t008.h"
#include "netutils.h"
#include "vgc_drm.h"
#include "vgc_drm_status.h"
#include "system_common.h"
#include "xt_t048.h"
#include "nwtype.h" /*ULive01942331*/
#include "nwapi.h"
#include "netutils.h"

/* Intramodule includes */
#include "ca_core.h"
#include "sac_support.h"
#include "vg_common.h"
#include "vg_util.h"
#include "vg_drm.h"
#include "casm_ev.h"
#include "sac_support_internal.h"
#include "vgc_dsam.h"
#include "vg_dsam.h"

/*
********************************************************************************
                    MACROS
********************************************************************************
*/
/*ULive01942331*/
/* Define for the maximum address array size */  /*Similar to NetDiags.c*/
#define VGDRM_MAX_IP_ADDR_CNT     (2)

#ifndef VGDRM_ETH_0_INTERFACE_STR
#define VGDRM_ETH_0_INTERFACE_STR "eth0"
#endif

#define VGDRM_BYTE_0_MASK 0x000000FF
#define VGDRM_BYTE_1_MASK 0x0000FF00
#define VGDRM_BYTE_2_MASK 0x00FF0000
#define VGDRM_BYTE_3_MASK 0xFF000000

#ifndef AF_INET
#define AF_INET     2       /*!<  internetwork: UDP, TCP, etc. */
#endif

#define VGDRM_IPV4_ADDR_MAX_LEN    20
#define VGDRM_IPV4_ADDR_OCTET_CNT  4

#ifndef FACTORY_TEST_CARD_ID
#define FACTORY_TEST_CARD_ID 0x00
#endif


/*
********************************************************************************
                    VARIABLES
********************************************************************************
*/
/* static array of drm-sac4-session-objects */
static VGDRM_SAC4_SESSION_OBJECT    f_vgdrm_sac4_session_object_pool[NUM_OF_SAC_OBJECTS];

/* base/head of the drm-sac4-session-object list */
static VGDRM_SAC4_SESSION_OBJECT    *f_vgdrm_sac4_base_session_object = NULL;

/* Semaphore used to protect f_vgdrm_sac4_base_session_object and free_drm_sac4_session_objects */
OS_EVENT *g_sac_session_sem;

extern STATUS CLIENT_GetDRMASAC4ListenerPortNumber(USHORT *port_num);/*ULive01947189*/
extern OS_EVENT *CASM_EV_QUEUE;


#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
/* card_id - mainly to check for factory test card */
ULONG f_card_id;

/* Semaphore used to protect f_card_id */
OS_EVENT *g_factory_card_sem;
#endif

/*
********************************************************************************
                    DATA TYPES
********************************************************************************
*/
typedef struct ObjectLinkable
{
    struct ObjectLinkable *next;
} OBJECT_LINKABLE;

/* Object free list structure */
typedef struct ObjectFreeList
{
    void (* Push)(struct ObjectFreeList *self, void *linkable);
    void * (* Pop)(struct ObjectFreeList *self);
    OBJECT_LINKABLE *top;
    USHORT item_count;
} OBJECT_FREE_LIST;


/*
********************************************************************************
                    FUNCTION DECLARATIONS (VGDRM Support functions)
********************************************************************************
*/
static void VGDRM_Support_InitFreeDRMSessionObjects(void);

static CA_VGDRM_STATUS VGDRM_Support_CreateSAC4SessionObject(CLIENT_SESSION_CB session_callback,
                                                                    VGC_DRM_HANDLE *session_handle);

static void VGDRM_Support_CacheSessionHandle(VGDRM_SAC4_SESSION_OBJECT *session_object,
                                                        VGC_DRM_HANDLE session_handle);

static void VGDRM_Support_CacheSessionCallback(VGDRM_SAC4_SESSION_OBJECT *session_object,
                                                        CLIENT_SESSION_CB callback);

static VGDRM_SAC4_SESSION_OBJECT* VGDRM_Support_GetFreeSessionObjectFromPool(void);

static void VGDRM_Support_AddSessionObjectToList(VGDRM_SAC4_SESSION_OBJECT *new_session_object);

static VGDRM_SAC4_SESSION_OBJECT* VGDRM_Support_RemoveSessionObject(VGC_DRM_HANDLE session_handle);

static CA_VGDRM_STATUS VGDRM_Support_SAC4SetConnectionProperties(VGC_DRM_HANDLE session_handle,
                                                                    SAC4_SESSION_CONFIG *p_sac4_session_config);

static void VGDRM_Support_CacheSessionObjectStatus(VGDRM_SAC4_SESSION_OBJECT *session_object,
                                                                ULONG status_flag);

static CLIENT_SESSION_CB VGDRM_Support_GetSessionCallbackFromSessionObject(VGDRM_SAC4_SESSION_OBJECT *drm_object);

static void VGDRM_Support_FreeListPushSessionObject(OBJECT_FREE_LIST *self, void *linkable);

static void * VGDRM_Support_FreeListPop(OBJECT_FREE_LIST *self);

static void VGDRM_Support_FreeListPush(OBJECT_FREE_LIST *self, void *linkable);

static VGDRM_SAC4_SESSION_OBJECT* CreateDRMSessionObject(int offset);

static void VGDRM_Support_InitializeSessionObject(VGDRM_SAC4_SESSION_OBJECT* drm_object);

static void VGDRM_Support_ReturnSessionObjectToPool(VGDRM_SAC4_SESSION_OBJECT *session_object);

static CA_VGDRM_STATUS VGDRM_Support_RemoveSessionObjectAndReturnToPool(VGC_DRM_HANDLE session_handle);

static RTT_STATUS VGDRM_Support_ConvertDRMRTTStatusToCASMStatus(ULONG vgc_rtt_status);

static void VGDRM_Support_ProcessSAC4SessionObject(VGDRM_SAC4_SESSION_OBJECT *drm_object,
                                                    ULONG status_flags,
                                                    VGDRM_CLIENT_SAC_STATUS client_status);
#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
static void VGDRM_Support_GetCardIdForSAC4(ULONG *p_card_id);
#endif

#ifdef ENABLE_SAC_DBG
static void VGDRM_Support_DisplayObjects(void);
#endif
/*ULive01942331*/
static STATUS VGDRM_Support_GetIPv4AddressAsString(UBYTE *iface_str_IpAddress);
static STATUS VGDRM_Support_GetIPv4Address(UBYTE* iface_name, ULONG *iface_IpAddress);
static void VGDRM_Support_RegisterForNWIPNotification(void);
static STATUS VGDRM_Support_NWIPNotificationCB(LONG interface_type,SHORT new_status);

/*
********************************************************************************
                    DATA SECTION
********************************************************************************
*/
OBJECT_FREE_LIST free_drm_sac4_session_objects =
{
    VGDRM_Support_FreeListPushSessionObject,
    VGDRM_Support_FreeListPop,
    NULL,
    0
};

/*
********************************************************************************
                    FUNCTION DEFINITIONS (VGDRM Support functions)
********************************************************************************
*/
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_InitSAC4
 *  Description      : Creates required semaphore, initialises the drm session objects.
 *
 *  Parameters      : none.
 *  Changes         : The contents of the free_drm_sac4_session_objects free list.
 *  Returns          : none.
 *
 ******************************************************************************/
void VGDRM_Support_InitSAC4(void)
{
    /* Create sac4 semaphore */
    if(NULL == g_sac_session_sem)
    {
        g_sac_session_sem = OSSemCreate(1);
    }

    if(NULL == g_sac_session_sem)
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_InitSAC4",
                "OSSemCreate failed!!!"));

        /* Assert here, because there is no point in proceeding further, as the need for
                 semaphore "g_sac_session_sem" is a must for further SAC4 operations */
        assert(0);
    }

    /* Initialises the drm session objects */
    VGDRM_Support_InitFreeDRMSessionObjects();

}

#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_InitFactoryTestSupportForStreaming
 *  Description      : Creates required semaphore, initialises the drm session objects.
 *
 *  Parameters      : none.
 *  Changes         : The contents of the free_drm_sac4_session_objects free list.
 *  Returns          : none.
 *
 ******************************************************************************/
void VGDRM_Support_InitFactoryTestSupportForStreaming(void)
{
    /* Create factory test card semaphore */
    if(NULL == g_factory_card_sem)
    {
        g_factory_card_sem = OSSemCreate(1);
    }

    if(NULL == g_factory_card_sem)
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_InitFactoryTestSupportForStreaming",
                "OSSemCreate failed!!!"));

        /* Assert here, because there is no point in proceeding further, as the need for
                 semaphore "g_factory_card_sem" is a must for further Factory card test operations */
        assert(0);
    }
}

/*******************************************************************************
 *
 *  Function Name : CA_IsSAC4ValidationRequired
 *  Description      : Tells whether SAC4 validation is required or not to Core.
 *                         If factory card is inserted, then sac4 valiadtion is not required.
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : BOOLEAN - return FALSE if factory card is inseted.
 *
 ******************************************************************************/
BOOLEAN CA_IsSAC4ValidationRequired(void)
{
    BOOLEAN ret_val = TRUE;

    if (TRUE == VGDRM_Support_IsFactoryCardInserted())
    {
        /* return FALSE if Factory card is inserted */
        ret_val = FALSE;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_IsFactoryCardInserted
 *  Description      : Tells whether Factory card is inserted or not.
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN VGDRM_Support_IsFactoryCardInserted(void)
{
    BOOLEAN ret_val = FALSE;
    ULONG card_id   = 0;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_IsFactoryCardInserted",
            "configured FACTORY_TEST_CARD_ID = %#X", FACTORY_TEST_CARD_ID));

    VGDRM_Support_GetCardIdForSAC4(&card_id);

    if(FACTORY_TEST_CARD_ID == card_id)
    {
        ret_val = TRUE;
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_IsFactoryCardInserted",
            "card_id = %#X, Factory card is %s",
            card_id, ((TRUE == ret_val)?"INSERTED":"NOT_INSERTED")));

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_UpdateCardIdForSAC4
 *  Description      : Updates the card id, which is used for SAC4 validation checking.
 *
 *  Parameters     : [IN}: card_id
 *  Changes         : f_card_id is modified
 *  Returns          : none
 *
 ******************************************************************************/
void VGDRM_Support_UpdateCardIdForSAC4(ULONG card_id)
{
    UBYTE err = 0;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_UpdateCardIdForSAC4",
            "card_id = %#X", card_id));

    /* sem pend for reading the card id */
    OSSemPend(g_factory_card_sem, OS_NO_TIMEOUT, &err);

    if(err == OS_NO_ERR)
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_UpdateCardIdForSAC4",
                "OSSemPend OK!!!"));

        /* Set card id */
        f_card_id = card_id;

        /* sem post after reading the card id */
        OSSemPost(g_factory_card_sem);
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_UpdateCardIdForSAC4",
            "Exit"));

}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetCardIdForSAC4
 *  Description      : Get the card id, which is used for SAC4 validation checking
 *
 *  Parameters     : [IN}: card_id
 *  Changes         : f_card_id is modified
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_GetCardIdForSAC4(ULONG *p_card_id)
{
    UBYTE err = 0;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetCardIdForSAC4",
            "Entry"));

    /* sem pend for reading the card id */
    OSSemPend(g_factory_card_sem, OS_NO_TIMEOUT, &err);

    if(err == OS_NO_ERR)
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetCardIdForSAC4",
                "OSSemPend OK!!!"));

        /* read card id */
        *p_card_id = f_card_id;

        /* sem post after reading the card id */
        OSSemPost(g_factory_card_sem);
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetCardIdForSAC4",
            "*p_card_id = %#X", *p_card_id));

}
#endif /* ENABLE_FACTORY_CARD_STREAMING_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_SetListenerProperties
 *  Description      : Sets listener properties
 *
 *  Parameters     : [IN]: local_host
 *                        [IN]: port_num
 *  Changes         : none
 *  Returns          : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS VGDRM_Support_SetListenerProperties(UBYTE *local_host, USHORT port_num)
{
    VGC_DRM_STATUS vgc_status    = VGC_DRM_STATUS_FAIL;
    GCA_STATUS status           = GCA_ACTION_FAILED;
    VGDRM_DRMA_STATUS app_status = VGDRM_DRMA_STATUS_ERROR;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_SetListenerProperties",
            "Entry"));
    do
    {
        /* Validate the input */
        if(NULL == local_host)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_SetListenerProperties",
                    "local_host passed is NULL!!!"));

            status = GCA_INVALID_PARAMETERS;
            break;
        }

        SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_SetListenerProperties",
                "Entry local_host=%s port_num=%d", local_host, port_num));

        status = VGDRM_Support_GetActivationStatus(&app_status);

        if (OK != status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_SetListenerProperties",
                     "VGDRM_Support_GetActivationStatus() failed!!!"));
            break;
        }

        if (VGDRM_DRMA_STATUS_ACTIVATED & app_status)
        {
            vgc_status = VGC_DRM_Maintenance_SetListenerProperties(VGC_DRM_INVALID_OBJECT_HANDLE,
                                                                   VGC_HOME_NETWORK_URL_TYPE,
                                                                   (char*)local_host,
                                                                   (unsigned short)port_num);
            /*ULive01942331: Register for NW IP Status update notifications*/
            VGDRM_Support_RegisterForNWIPNotification();
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_SetListenerProperties",
                 "app_status is not VGDRM_DRMA_STATUS_ACTIVATED"));
            break;
        }

        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_SetListenerProperties",
                    "VGC_DRM_Maintenance_SetListenerProperties failed!!! vgc_status = %#X",
                    vgc_status));
            break;
        }

        status = GCA_OK;

    }while(0);

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_SetListenerProperties",
            "Exit status=%d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ValidateSAC4SessionInfo
 *  Description      : Validates SAC4 session info.
 *
 *  Parameters     : [IN]: p_sac4_session_config
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_ValidateSAC4SessionInfo(SAC4_SESSION_CONFIG *p_sac4_session_config)
{
    CA_VGDRM_STATUS vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;

    if(NULL != p_sac4_session_config)
    {
        do
        {
            if(NULL == p_sac4_session_config->p_server_ip)
            {
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ValidateSAC4SessionInfo",
                        "p_server_ip is NULL!!!"));
                break;
            }

            if(NULL == p_sac4_session_config->p_server_target)
            {
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ValidateSAC4SessionInfo",
                        "p_server_target is NULL!!!"));
                break;
            }

            if(NULL == p_sac4_session_config->session_callback)
            {
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ValidateSAC4SessionInfo",
                        "session_callback is NULL!!!"));
                break;
            }

            vg_status = CA_VGDRM_STATUS_OK;

        }while(0);
    }

    return vg_status;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CreateSAC4Session
 *  Description      : This creates SAC4 session
 *
 *  Parameters     : [IN]: p_sac4_session_config
 *                        [OUT]: p_session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_CreateSAC4Session (SAC4_SESSION_CONFIG *p_sac4_session_config,
                                                        VGC_DRM_HANDLE *p_session_handle)
{
    STATUS status             = NOT_OK;
    CA_VGDRM_STATUS vg_status = CA_VGDRM_STATUS_FAIL;
    CA_PL_CREATE_SAC4 payload = {0};

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_CreateSAC4Session", "Entry"));

    do
    {
        /* Create session handle*/
        vg_status = VGDRM_Support_CreateSAC4SessionObject(p_sac4_session_config->session_callback,
                                                          p_session_handle);

        if(CA_VGDRM_STATUS_OK != vg_status)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CreateSAC4Session",
                    "VGDRM_Support_CreateSAC4SessionObject failed!!!"));
            break;
        }

        /* Register the callback with drma */
        status = VGDRM_Support_RegisterObjectCB(VGDS_OBJECT_TYPE_SESSION, *p_session_handle);

        if(OK != status)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CreateSAC4Session",
                    "VGDRM_Support_RegisterObjectCB failed status=%d!!!", status));
            break;
        }

        /* Set client properties */
        vg_status = VGDRM_Support_SAC4SetConnectionProperties(*p_session_handle, p_sac4_session_config);

        if(CA_VGDRM_STATUS_OK != vg_status)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "VGDRM_Support_CreateSAC4Session", "VGDRM_Support_SAC4SetConnectionProperties failed!!!"));
            break;
        }

        payload.session_handle = *p_session_handle;

        /* Post an event to create SAC4 session */
        status = (STATUS)SendCasmEvent(CA_EV_VG_CREATE_SAC4,
                                       &payload,
                                       sizeof(CA_PL_CREATE_SAC4));
        if(OK != status)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "VGDRM_Support_CreateSAC4Session", "SendCasmEvent failed status=%d!!!",
                    status));
            break;
        }

        vg_status = CA_VGDRM_STATUS_OK;

    }while(0);

    /* Clean up, if the status is not OK */
    if(CA_VGDRM_STATUS_OK != vg_status)
    {
        if(VGC_DRM_INVALID_OBJECT_HANDLE != (*p_session_handle))
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "VGDRM_Support_CreateSAC4Session", "Clean resources vg_status=%d!!!",
                    vg_status));

            /* Destroy the object handle if it is valid */
            VGDRM_Support_DestroyObject(VGDS_OBJECT_TYPE_SESSION, *p_session_handle);

            /* Release the resource */
            VGDRM_Support_RemoveSessionObjectAndReturnToPool(*p_session_handle);
        }
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_CreateSAC4Session",
            "vg_status = %d", vg_status));

    return vg_status;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ActionCreateSAC4
 *  Description      : This handles event CA_EV_VG_CREATE_SAC4 to create SAC4 session with peer device
 *
 *  Parameters     : [IN]: payload
 *
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
void VGDRM_Support_ActionCreateSAC4(void *payload)
{
	STATUS status                                   = NOT_OK;
    CA_PL_CREATE_SAC4 *payload_data                 = (CA_PL_CREATE_SAC4*)payload;
    CLIENT_SESSION_CB session_obj_cb                = NULL;
    VGDRM_SAC4_SESSION_OBJECT *sac4_session_object  = NULL;
    UBYTE err                                       = 0;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_ActionCreateSAC4", "Entry"));

    if(NULL != payload_data)
    {
        /* Connect to the server */
        status = VGDRM_Support_ConnectToServer(payload_data->session_handle);

        /* Connect failed. Call the client's callback with failed status and clean up the resources and  */
        if(OK != status)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ActionCreateSAC4",
                    "VGDRM_Support_ConnectToServer failed session_handle = %d status=0x%X!!!",
                    payload_data->session_handle, status));

            OSSemPend(g_sac_session_sem, OS_NO_TIMEOUT, &err);

            if(err == OS_NO_ERR)
            {
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ActionCreateSAC4",
                        "Notify client about the failure!!!"));

                /* Search and get the SAC4 object by handle */
                sac4_session_object = VGDRM_Support_GetSessionObjectByHandle(payload_data->session_handle);

                if(NULL != sac4_session_object)
                {
                    /* Get the session object callback */
                    session_obj_cb = VGDRM_Support_GetSessionCallbackFromSessionObject(sac4_session_object);

                    if(NULL != session_obj_cb)
                    {
                        /* Since the caller has a valid session handle, call the client's cb with failed status */
                        (session_obj_cb)((ULONG)(payload_data->session_handle),
                                                VGDRM_CLIENT_SAC_STATUS_ERROR);
                    }
                }

                OSSemPost(g_sac_session_sem);
            }
        }
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_ActionCreateSAC4", "Exit"));

}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ActionPerformProximityCheck
 *  Description      : This handles event CA_EV_VG_PERFORM_PROXIMITY_CHECK
 *
 *  Parameters     : [IN]: payload
 *
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
void VGDRM_Support_ActionPerformProximityCheck(void *payload)
{
    VGC_DRM_STATUS vgc_status                       = VGC_DRM_STATUS_FAIL;
    CA_PL_PROXIMITY_CHECK *payload_data             = (CA_PL_PROXIMITY_CHECK*)payload;
    CLIENT_SESSION_CB session_obj_cb                = NULL;
    VGDRM_SAC4_SESSION_OBJECT *sac4_session_object  = NULL;
    UBYTE err                                       = 0;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_ActionPerformProximityCheck", "Entry"));

    if(NULL != payload)
    {
        /* Perform proximity check */
        vgc_status = VGC_DRM_Session_PerformProximityCheck(payload_data->session_handle);

        /* Proximity check failed. Call the client's callback with failed status */
        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "VGDRM_Support_ActionPerformProximityCheck",
                    "VGC_DRM_Session_PerformProximityCheck failed for session_handle = %d vgc_status=0x%X!!!",
                    payload_data->session_handle, vgc_status));

            OSSemPend(g_sac_session_sem, OS_NO_TIMEOUT, &err);

            if(err == OS_NO_ERR)
            {
                /* Search and get the SAC4 object by handle */
                sac4_session_object = VGDRM_Support_GetSessionObjectByHandle(payload_data->session_handle);

                if(NULL != sac4_session_object)
                {
                    /* Get the session object callback */
                    session_obj_cb = VGDRM_Support_GetSessionCallbackFromSessionObject(sac4_session_object);

                    if(NULL != session_obj_cb)
                    {
                        /* Since the caller has a valid session handle, call the client's cb with failed status */
                        (session_obj_cb)((ULONG)(payload_data->session_handle),
                                                VGDRM_CLIENT_SAC_STATUS_ERROR);
                    }
                }

                OSSemPost(g_sac_session_sem);
            }
        }
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_ActionPerformProximityCheck", "Exit"));

}


/*******************************************************************************
*
*  Function Name : VGDRM_Support_DestroySAC4Session
*  Description      : This destroys SAC4 session.
*
*  Parameters     : [IN]: session_handle
*  Changes         : none
*  Returns          : CA_VGDRM_STATUS
*
******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_DestroySAC4Session(VGC_DRM_HANDLE session_handle)

{
    CA_VGDRM_STATUS vg_status = CA_VGDRM_STATUS_OK;
    STATUS status             = NOT_OK;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_DestroySAC4Session",
            "session_handle=%d", session_handle));

    /* Destroy DRM session object handle */
    status = VGDRM_Support_DestroyObject(VGDS_OBJECT_TYPE_SESSION, session_handle);

    if(OK != status )
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_DestroySAC4Session",
                "VGDRM_Support_DestroyObject failed!!! status=%d", status));

        vg_status = CA_VGDRM_STATUS_FAIL;
    }

    /* Release the resource */
    vg_status = VGDRM_Support_RemoveSessionObjectAndReturnToPool(session_handle);

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_DestroySAC4Session",
            "vg_status=%d", vg_status));

    return vg_status;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ValidateSAC4CryptoInfo
 *  Description      : Validates the crypto info
 *
 *  Parameters     : [IN]: p_sac4_crypto_info
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_ValidateSAC4CryptoInfo(SAC4_CRYPTO_INFO *p_sac4_crypto_info)
{
    CA_VGDRM_STATUS vg_status            = CA_VGDRM_STATUS_INVALID_REQUEST;
    SAC4_PACKET_INFO *p_sac4_packet_info = NULL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_ValidateSAC4CryptoInfo",
            "Entry"));

    if((NULL != p_sac4_crypto_info))
    {
        do
        {
            if(NULL == p_sac4_crypto_info->p_sac4_packet_info)
            {
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ValidateSAC4CryptoInfo",
                        "*p_sac4_packet_info is ZERO!!!"));
                break;
            }

            if(NULL == p_sac4_crypto_info->malloc_cb)
            {
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ValidateSAC4CryptoInfo",
                        "*malloc_cb is ZERO!!!"));
                break;
            }

            if(NULL == p_sac4_crypto_info->free_cb)
            {
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ValidateSAC4CryptoInfo",
                        "*free_cb is ZERO!!!"));
                break;
            }

            p_sac4_packet_info = p_sac4_crypto_info->p_sac4_packet_info;

            if(NULL == p_sac4_packet_info)
            {
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ValidateSAC4CryptoInfo",
                        "*p_sac4_packet_info is ZERO!!!"));
                break;
            }

            if((NULL == p_sac4_packet_info->p_msg_len) || (NULL == p_sac4_packet_info->p_input_msg))
            {
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ValidateSAC4CryptoInfo",
                        "msg_len is %s, p_input_msg is %s!!!",
                        ((NULL == p_sac4_packet_info->p_msg_len)?"NULL!!!":"OK"),
                        ((NULL == p_sac4_packet_info->p_input_msg)?"NULL!!!":"OK")));
                break;
            }

            if(IS_LENGTH_ZERO(*(p_sac4_packet_info->p_msg_len)))
            {
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ValidateSAC4CryptoInfo",
                        "*msg_len is ZERO!!!"));
                break;
            }

            vg_status = CA_VGDRM_STATUS_OK;

        }while(0);

    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_ValidateSAC4CryptoInfo",
            "Exit"));

    return vg_status;

}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_EncryptHomeNetworkMessage
 *  Description      : Encrypt the message
 *
 *  Parameters     : [IN]: session_handle
 *                        [IN]: p_sac4_crypto_info
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_EncryptHomeNetworkMessage(VGC_DRM_HANDLE session_handle,
                                                                    SAC4_CRYPTO_INFO *p_sac4_crypto_info)
{
    CA_VGDRM_STATUS vg_status               = CA_VGDRM_STATUS_OK;
    VGC_DRM_STATUS vgc_status               = VGC_DRM_STATUS_FAIL;
    SAC4_PACKET_INFO *p_sac4_packet_info    = NULL;
    SAC_MALLOC_CB malloc_cb                 = NULL;
    SAC_FREE_CB free_cb                     = NULL;
    ULONG in_out_msg_len                    = 0;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_EncryptHomeNetworkMessage",
            "Entry"));

    do
    {
        p_sac4_packet_info = p_sac4_crypto_info->p_sac4_packet_info;
        malloc_cb = p_sac4_crypto_info->malloc_cb;
        free_cb = p_sac4_crypto_info->free_cb;
        in_out_msg_len = *(p_sac4_packet_info->p_msg_len);

        /* Get the size of output/protected message */
        vgc_status = VGC_DRM_Session_GetHomeNetworkMessageLength(session_handle,
                                                    (uint32_t*)(p_sac4_packet_info->p_msg_len));
        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_EncryptHomeNetworkMessage",
                    "VGC_DRM_Session_GetHomeNetworkMessageLength failed!!! vgc_status=0x%X",
                    vgc_status));

            vg_status = CA_VGDRM_STATUS_FAIL;

            break;
        }

        SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_EncryptHomeNetworkMessage",
                "output msg len would be = %d", *(p_sac4_packet_info->p_msg_len)));

        /* Allocate memory for output buffer */
        *(p_sac4_packet_info->p_output_msg) = (UBYTE*)(malloc_cb)(*(p_sac4_packet_info->p_msg_len));

        if(NULL == *(p_sac4_packet_info->p_output_msg))
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_EncryptHomeNetworkMessage",
                    "malloc_cb() failed!!!"));

            vg_status = CA_VGDRM_STATUS_OUT_OF_RESOURCES;

            break;
        }

        /* Encrypt the message  */
        vgc_status = VGC_DRM_Session_ProtectHomeNetworkMessage(session_handle,
                                                    (uint8_t*)(p_sac4_packet_info->p_input_msg),
                                                    (uint8_t*)(*(p_sac4_packet_info->p_output_msg)),
                                                    (uint32_t*)(&in_out_msg_len));
        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_EncryptHomeNetworkMessage",
                    "VGC_DRM_Session_ProtectHomeNetworkMessage failed. vgc_status=0x%X",
                    vgc_status));

            /* Release resources */
            (free_cb)(*(p_sac4_packet_info->p_output_msg));

            *(p_sac4_packet_info->p_output_msg) = NULL;

            vg_status = CA_VGDRM_STATUS_FAIL;

            break;
        }

        SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_EncryptHomeNetworkMessage",
                "in_out_msg_len = %d", in_out_msg_len));

        *(p_sac4_packet_info->p_msg_len) = in_out_msg_len;

    }while(0);

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_EncryptHomeNetworkMessage",
            "Exit"));

    return vg_status;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_JoinRunningSessionById
 *  Description      : Joins the current session handle with the session id
 *
 *  Parameters     : [IN: p_sac4_join_session_by_id_info
 *                        [OUT]: p_session_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_JoinRunningSessionById(SAC4_JOIN_SESSION_BY_ID_INFO *p_sac4_join_session_by_id_info,
                                                                VGC_DRM_HANDLE *p_session_handle)
{
    CA_VGDRM_STATUS vg_status           = CA_VGDRM_STATUS_FAIL;
    VGC_DRM_STATUS vgc_status           = VGC_DRM_STATUS_FAIL;
    ULONG session_id                    = 0;
    CLIENT_SESSION_CB session_callback  = NULL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_JoinRunningSessionById",
            "Entry"));

    *p_session_handle = VGC_DRM_INVALID_OBJECT_HANDLE;

    do
    {
        session_id = p_sac4_join_session_by_id_info->session_id;

        /* Create session handle*/
        vgc_status = VGDRM_Support_CreateSAC4SessionObject(session_callback, p_session_handle);

        if(CA_VGDRM_STATUS_OK != vgc_status)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_JoinRunningSessionById",
                    "VGDRM_Support_CreateSAC4SessionObject failed!!! vgc_status=%d", vgc_status));
            break;
        }

        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_JoinRunningSessionById",
                "*p_session_handle=%d session_id=%d", *p_session_handle, session_id));

        /* Join the session id with the current session */
        vgc_status = VGC_DRM_Session_JoinRunningSessionById(*p_session_handle,
                                                        VGC_HOME_NETWORK_URL_TYPE,
                                                        (uint32_t)session_id);
        if (VGC_DRM_STATUS_OK != vgc_status)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_JoinRunningSession",
                    "VGC_DRM_Session_JoinRunningSessionById failed!!! vgc_status=0x%X", vgc_status));
            break;
        }

        vg_status = CA_VGDRM_STATUS_OK;

    }while(0);

    /* Clean up, if the status is not OK */
    if(CA_VGDRM_STATUS_OK != vg_status)
    {
        if(VGC_DRM_INVALID_OBJECT_HANDLE != (*p_session_handle))
        {
            /* Destroy the object handle if it is valid */
            VGDRM_Support_DestroyObject(VGDS_OBJECT_TYPE_SESSION, *p_session_handle);

            /* Release the resource */
            VGDRM_Support_RemoveSessionObjectAndReturnToPool(*p_session_handle);
        }
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_JoinRunningSessionById",
            "vg_status=%d", vg_status));

    return vg_status;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DecryptHomeNetworkMessage
 *  Description      : This is called by the client to decrypt the message.
 *
 *  Parameters     : [IN]: session_handle
 *                        [IN]: p_sac4_crypto_info
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_DecryptHomeNetworkMessage(VGC_DRM_HANDLE session_handle,
                                                                    SAC4_CRYPTO_INFO *p_sac4_crypto_info)

{
    CA_VGDRM_STATUS vg_status               = CA_VGDRM_STATUS_OK;
    VGC_DRM_STATUS vgc_status               = VGC_DRM_STATUS_FAIL;
    SAC4_PACKET_INFO *p_sac4_packet_info    = NULL;
    SAC_MALLOC_CB malloc_cb                 = NULL;
    SAC_FREE_CB free_cb                     = NULL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_DecryptHomeNetworkMessage",
            "Entry"));

    do
    {
        p_sac4_packet_info = p_sac4_crypto_info->p_sac4_packet_info;
        malloc_cb = p_sac4_crypto_info->malloc_cb;
        free_cb = p_sac4_crypto_info->free_cb;

        /* Allocate memory for output buffer */
        SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_DecryptHomeNetworkMessage",
                "allocating %d bytes", *(p_sac4_packet_info->p_msg_len)));
        *(p_sac4_packet_info->p_output_msg) = (UBYTE*)(malloc_cb)(*(p_sac4_packet_info->p_msg_len));


        if(NULL == *(p_sac4_packet_info->p_output_msg))
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_EncryptHomeNetworkMessage",
                    "malloc_cb() failed!!!"));

            vg_status = CA_VGDRM_STATUS_OUT_OF_RESOURCES;

            break;
        }

        /* Decrypt the message */
        vgc_status = VGC_DRM_Session_RecoverHomeNetworkMessage(session_handle,
                                                    (uint8_t*)(p_sac4_packet_info->p_input_msg),
                                                    (uint8_t*)(*(p_sac4_packet_info->p_output_msg)),
                                                    (uint32_t*)(p_sac4_packet_info->p_msg_len));
        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_DecryptHomeNetworkMessage",
                    "VGC_DRM_Session_RecoverHomeNetworkMessage failed. vgc_status=0x%X",
                    vgc_status));

            /* Release resources */
            (free_cb)(*(p_sac4_packet_info->p_output_msg));

            *(p_sac4_packet_info->p_output_msg) = NULL;

            vg_status = CA_VGDRM_STATUS_FAIL;

            break;
        }

        SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_DecryptHomeNetworkMessage",
                "p_sac4_packet_info->p_msg_len = %d", *(p_sac4_packet_info->p_msg_len)));

    }while(0);

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_DecryptHomeNetworkMessage",
            "Exit"));

    return vg_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_PerformProximityCheck
 *  Description      : Performs proximity check. Status is returned asynchronously via Notify CB
 *
 *  Parameters     : [IN]: session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_PerformProximityCheck(VGC_DRM_HANDLE session_handle)
{
    CA_VGDRM_STATUS vg_status     = CA_VGDRM_STATUS_OK;
    STATUS status                 = NOT_OK;
    CA_PL_PROXIMITY_CHECK payload = {0};

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_PerformProximityCheck",
            "session_handle = %d", session_handle));

    payload.session_handle = session_handle;

    /* Post an event to perform proximity check */
    status = (STATUS)SendCasmEvent(CA_EV_VG_PERFORM_PROXIMITY_CHECK,
                                   &payload,
                                   sizeof(CA_PL_CREATE_SAC4));
    if(OK != status)
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_PerformProximityCheck",
                "SendCasmEvent failed!!! status=0x%X", status));

        vg_status = CA_VGDRM_STATUS_FAIL;
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_PerformProximityCheck",
            "vg_status = %d", vg_status));

    return vg_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetProximityInfo
 *  Description   : This is called by the client to fetch the proximity check info.
 *
 *  Parameters    : [IN]: session_handle
 *                  [OUT]: p_proximity_info
 *  Changes       : none
 *  Returns       : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_GetProximityInfo(VGC_DRM_HANDLE session_handle,
    PROXIMITY_CHECK_INFO *p_proximity_info)
{
    CA_VGDRM_STATUS vg_status      = CA_VGDRM_STATUS_OK;
    VGC_DRM_STATUS vgc_status   = VGC_DRM_STATUS_FAIL;
    uint32_t vgc_rtt_status = VGC_DRM_RTT_STATUS_INVALID;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetProximityInfo",
            "session_handle = %d", session_handle));

    /* Fetch proximity info */
    vgc_status = VGC_DRM_Session_GetProximityInfo(session_handle, (uint32_t *)&p_proximity_info->last_try_time,
        &vgc_rtt_status, (uint32_t *)&p_proximity_info->last_rtt);
    if (VGC_DRM_STATUS_OK != vgc_status)
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetProximityInfo",
                "VGC_DRM_Session_GetProximityInfo failed!!! vgc_status=0x%X",
                vgc_status));
        vg_status = CA_VGDRM_STATUS_FAIL;
    }
    else
    {
        p_proximity_info->rtt_status = VGDRM_Support_ConvertDRMRTTStatusToCASMStatus(vgc_rtt_status);
    }

    SAC_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "VGDRM_Support_GetProximityInfo",
            "last_try_time = %d, rtt_status = %d, last_rtt = %d", p_proximity_info->last_try_time,
            p_proximity_info->rtt_status, p_proximity_info->last_rtt, p_proximity_info->last_rtt));

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetProximityInfo",
            "vg_status = %d", vg_status));

    return vg_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetSessionId
 *  Description      : Gets session id for the current session handle
 *
 *  Parameters     : [IN]: session_handle
 *                        [OUT]: p_session_id
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_GetSessionId(VGC_DRM_HANDLE session_handle, ULONG *p_session_id)
{
    CA_VGDRM_STATUS vg_status   = CA_VGDRM_STATUS_OK;
    VGC_DRM_STATUS vgc_status   = VGC_DRM_STATUS_FAIL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetSessionId",
            "session_handle = %d", session_handle));

    /* Get session id */
    vgc_status = VGC_DRM_Session_GetId(session_handle, (uint32_t*)p_session_id);

    if(VGC_DRM_STATUS_OK != vgc_status)
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetSessionId",
                "VGC_DRM_Session_GetId failed!!! vgc_status=0x%X", vgc_status));

        vg_status = CA_VGDRM_STATUS_FAIL;
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetSessionId",
            "session_id=%d", *p_session_id));

    return vg_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetSessionObjectByHandle
 *  Description      : Fetches the drm session object with matching handle
 *
 *  Parameters     : [IN]: session_handle
 *  Changes         : none
 *  Returns          : VGDRM_SAC4_SESSION_OBJECT*
 *
 ******************************************************************************/
VGDRM_SAC4_SESSION_OBJECT* VGDRM_Support_GetSessionObjectByHandle(VGC_DRM_HANDLE session_handle)
{
    VGDRM_SAC4_SESSION_OBJECT *drm_object   = NULL;
    STATUS status                           = NOT_OK;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetSessionObjectByHandle", "Entry"));

    /* Search for the object with matching handle */
    drm_object = f_vgdrm_sac4_base_session_object;

    while(NULL != drm_object)
    {
        if(session_handle == drm_object->handle)
        {
            status = OK;
            break;
        }
        drm_object = drm_object->next;
    }
    if(OK == status)
    {
        SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_GetSessionObjectByHandle",
                "drm session object found addr=%p",drm_object));
        if((NULL != drm_object) && (NULL == drm_object->callback))
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetSessionObjectByHandle",
                    "callback is NULL!!!"));
        }
    }
    else
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetSessionObjectByHandle",
                "drm session object NOT found!!!"));
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetSessionObjectByHandle", "Exit"));

    return drm_object;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ProcessSessionObject
 *  Description      : Gets the DRM Session object status and processes the status
 *
 *  Parameters     : object_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
STATUS VGDRM_Support_ProcessSessionObject(VGC_DRM_HANDLE object_handle)
{
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;
    STATUS status = OK;
    ULONG status_flags = 0;
    ULONG reserved = 0;
    VGDRM_CLIENT_SAC_STATUS client_status = VGDRM_CLIENT_SAC_STATUS_UNKNOWN_ERROR;
    VGDRM_SAC4_SESSION_OBJECT *sac4_session_object = NULL;
    UBYTE err = 0;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ProcessSessionObject",
            "object_handle=0x%x", object_handle));
    do
    {
        drm_status = VGC_DRM_Session_GetStatus( object_handle, (uint32_t *)&status_flags, (uint32_t *)&reserved);
        if(drm_status != VGC_DRM_STATUS_OK)
        {
            status = NOT_OK;
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProcessSessionObject",
                      "VGC_DRM_Session_GetStatus Failed, status = 0x%x", drm_status));
            break;
        }

        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ProcessSessionObject",
                 "status_flags = 0x%x", status_flags));

        OSSemPend(g_sac_session_sem, OS_NO_TIMEOUT, &err);

        if(err == OS_NO_ERR)
        {
            /* Search and get the SAC4 object by handle */
            sac4_session_object = VGDRM_Support_GetSessionObjectByHandle(object_handle);

            if(NULL != sac4_session_object)
            {
                client_status = VGDRM_Support_ConvertDRMSessionStatusToClientStatus(status_flags);

                /* Process SAC4 session object */
                VGDRM_Support_ProcessSAC4SessionObject(sac4_session_object, status_flags, client_status);
            }
            else
            {
                /* Neither SAC2 nor SAC4 object handle matches */
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProcessSessionObject",
                        "Unknown object. Neither SAC2 nor SAC4 object handle matches!!!"));

                status = NOT_OK;
            }

            OSSemPost(g_sac_session_sem);
        }
        else
        {
            /* OSSemPend(g_sac_session_sem) failed */
            status = NOT_OK;
        }
    }while(0);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetSessionObjectStatus
 *  Description      : Gets the session status for the given session handle
 *
 *  Parameters     : [IN]: session_handle
 *
 *  Returns          : status_flag
 *
 ******************************************************************************/
ULONG VGDRM_Support_GetSessionObjectStatus(VGC_DRM_HANDLE session_handle)
{
    VGDRM_SAC4_SESSION_OBJECT *drm_object   = NULL;
    STATUS status                           = NOT_OK;
    ULONG status_flag                       = VGC_DRM_SESSION_STATUS_FLAGS_ERROR;
    UBYTE err = 0;

    OSSemPend(g_sac_session_sem, OS_NO_TIMEOUT, &err);

    if(err == OS_NO_ERR)
    {
        drm_object = f_vgdrm_sac4_base_session_object;

        while(NULL != drm_object)
        {
            if(session_handle == drm_object->handle)
            {
                status = OK;
                break;
            }
            drm_object = drm_object->next;
        }

        if (OK == status)
        {
            status_flag = drm_object->object_status;
        }
        else
        {
            SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_GetSessionObjectStatus",
                    "Not able to find the session status for the given sac session [%d]", session_handle));
        }

        OSSemPost(g_sac_session_sem);
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetSessionObjectStatus",
            "Session Status = 0x%X", status_flag));

    return status_flag;
}

/*
********************************************************************************
                    STATIC FUNCTION DEFINITIONS
********************************************************************************
*/
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_InitFreeDRMSessionObjects
 *  Description      : Initialises the free drm session objects.
 *
 *  Parameters      : none.
 *  Changes         : The contents of the free_drm_sac4_session_objects free list.
 *  Returns          : none.
 *
 ******************************************************************************/
static void VGDRM_Support_InitFreeDRMSessionObjects(void)
{
    VGDRM_SAC4_SESSION_OBJECT *drm_object = NULL;
    ULONG cnt                             = 0;
    UBYTE err                             = 0;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_InitFreeDRMSessionObjects",
            "Entry"));

    OSSemPend(g_sac_session_sem, OS_NO_TIMEOUT, &err);

    if(err == OS_NO_ERR)
    {
        for (cnt = 0; cnt < NUM_OF_SAC_OBJECTS; cnt++)
        {
            drm_object = CreateDRMSessionObject(cnt);

            SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_InitFreeDRMSessionObjects",
                    "drm_object addr=%p", drm_object));

            (*free_drm_sac4_session_objects.Push)(&free_drm_sac4_session_objects, drm_object);
        }
        OSSemPost(g_sac_session_sem);
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_InitFreeDRMSessionObjects",
            "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : CreateDRMSessionObject
 *  Description      : Get drm object from list of free objects and initialise
 *                         the fields.
 *
 *  Parameters      : [IN]: offset - offset of static array f_vgdrm_sac4_session_object_pool
 *  Changes         : f_vgdrm_sac4_session_object_pool
 *  Returns          : VGDRM_SAC4_SESSION_OBJECT *
 *
 ******************************************************************************/
static VGDRM_SAC4_SESSION_OBJECT* CreateDRMSessionObject(int offset)
{
  VGDRM_SAC4_SESSION_OBJECT *new_drm_object = NULL;

  SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CreateDRMSessionObject", "Entry"));

  new_drm_object = &f_vgdrm_sac4_session_object_pool[offset];

  VGDRM_Support_InitializeSessionObject(new_drm_object);

  SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CreateDRMSessionObject", "Exit"));

  return (new_drm_object);
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_InitializeSessionObject
 *  Description      : Initialises VGDRM object with default values
 *
 *  Parameters     : [IN]: drm_object - SAC4 drm object
 *  Changes         : drm_object
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_InitializeSessionObject(VGDRM_SAC4_SESSION_OBJECT *drm_object)
{
    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_InitializeSessionObject", "Entry"));

    drm_object->handle = VGC_DRM_INVALID_OBJECT_HANDLE;
    drm_object->object_status = 0;
    drm_object->callback = NULL;
    drm_object->next = NULL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_InitializeSessionObject", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_FreeListPush
 *  Description      : Pushes current object onto a free list.
 *
 *  Parameters      : [IN]: self -  Free list object pointer
                            [IN]: linkable - item to push on the free list.
 *
 *  Changes         : Current object next field and free list item count and top
 *                        fields.
 *  Returns          : none.
 *
 ******************************************************************************/
static void VGDRM_Support_FreeListPush(OBJECT_FREE_LIST *self, void *linkable)
{
  SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_FreeListPush", "Entry"));

  ((OBJECT_LINKABLE *)linkable)->next = self->top;
  self->top = (OBJECT_LINKABLE *)linkable;
  self->item_count += 1;

  SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_FreeListPush", "Exit"));

  return;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_FreeListPop
 *  Description      : Pops top object from a free list.
 *
 *  Parameters     : [IN]: self -  Free list object pointer
 *  Changes         : Free lists top and item_count fields and the popped objects
 *                        fields.
 *  Returns          : Pointer to popped object.
 *
 ******************************************************************************/
static void* VGDRM_Support_FreeListPop(OBJECT_FREE_LIST *self)
{
  OBJECT_LINKABLE *linkable = NULL;

  if ( self->item_count == 0 )
  {
    return (self->top);
  }
  else
  {
    linkable = self->top;
    self->top = linkable->next;
    linkable->next = NULL;
    self->item_count -= 1;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_FreeListPop",
            "self->item_count=%d",self->item_count));

    return (linkable);
  }
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_FreeListPushSessionObject
 *  Description      : Initializes drm object fields and pushes the object onto the free list.
 *
 *  Parameters     :  [IN]: self - Free list
                            [IN]: linkable - item to push on the free list.
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_FreeListPushSessionObject(OBJECT_FREE_LIST *self, void *linkable)
{
    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_FreeListPushSessionObject", "Entry"));

    VGDRM_Support_FreeListPush(self, linkable);

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_FreeListPushSessionObject",
                "self->item_count=%d",self->item_count));
    return;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ReturnSessionObjectToPool
 *  Description      : Returns the drm object to pool(free list)
 *
 *  Parameters     : [IN]: session_object
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_ReturnSessionObjectToPool(VGDRM_SAC4_SESSION_OBJECT *session_object)
{
    /* Push the freed object to the stack */
    (*free_drm_sac4_session_objects.Push)(&free_drm_sac4_session_objects, session_object);
}

/*******************************************************************************
*
*  Function Name : VGDRM_Support_RemoveSessionObjectAndReturnToPool
*  Description      : This function removes the session object from the list and returns object to the pool
*
*  Parameters     : [IN]: session_handle
*  Changes         : none
*  Returns          : CA_VGDRM_STATUS
*
******************************************************************************/
static CA_VGDRM_STATUS VGDRM_Support_RemoveSessionObjectAndReturnToPool(VGC_DRM_HANDLE session_handle)
{
    CA_VGDRM_STATUS vg_status                        = CA_VGDRM_STATUS_FAIL;
    VGDRM_SAC4_SESSION_OBJECT *delete_session_object = NULL;
    UBYTE err                                        = 0;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_RemoveSessionObjectAndReturnToPool",
            "Entry"));

    OSSemPend(g_sac_session_sem, OS_NO_TIMEOUT, &err);

    if(err == OS_NO_ERR)
    {
        /* Remove the object from the list */
        delete_session_object = VGDRM_Support_RemoveSessionObject((session_handle));

        if(NULL != delete_session_object)
        {
            /* Return the session object back to the pool */
            VGDRM_Support_ReturnSessionObjectToPool(delete_session_object);

            vg_status = CA_VGDRM_STATUS_OK;
        }
        else
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "VGDRM_Support_RemoveSessionObjectAndReturnToPool", "delete_session_object is NULL"));

            vg_status = CA_VGDRM_STATUS_OBJECT_NOT_FOUND;
        }
        OSSemPost(g_sac_session_sem);
    }

#ifdef ENABLE_SAC_DBG
    VGDRM_Support_DisplayObjects();
#endif

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_RemoveSessionObjectAndReturnToPool",
            "vg_status = %d", vg_status));

    return vg_status;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_SAC4SetConnectionProperties
 *  Description      : Sets the SAC4 connection properties
 *
 *  Parameters     : [IN]: session_handle
 *                        [IN]: p_sac4_session_config
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
static CA_VGDRM_STATUS VGDRM_Support_SAC4SetConnectionProperties(VGC_DRM_HANDLE session_handle,
                                                                    SAC4_SESSION_CONFIG *p_sac4_session_config)
{
    CA_VGDRM_STATUS vg_status   = CA_VGDRM_STATUS_OK;
    VGC_DRM_STATUS vgc_status   = VGC_DRM_STATUS_FAIL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_SAC4SetConnectionProperties",
            "session_handle=%d, server_ip=%s, port_num=%d, server_target=%s",
            session_handle,
            p_sac4_session_config->p_server_ip,
            p_sac4_session_config->port_num,
            p_sac4_session_config->p_server_target));

    vgc_status = VGC_DRM_Session_SetConnectionProperties(session_handle,
                                            VGC_HOME_NETWORK_URL_TYPE,
                                            (uint8_t*)(p_sac4_session_config->p_server_ip),
                                            (uint16_t)(p_sac4_session_config->port_num),
                                            (uint8_t*)(p_sac4_session_config->p_server_target));
    if(VGC_DRM_STATUS_OK != vgc_status)
    {
        vg_status = CA_VGDRM_STATUS_FAIL;

        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_SAC4SetObjectClientNotify",
                "VGDRM_Support_SAC4SetConnectionProperties failed!!! vgc_status=0x%X", vgc_status));
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_SAC4SetConnectionProperties", "Exit"));

    return vg_status;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CreateSAC4SessionObject
 *  Description      : Creates session handle. Pops object from pool, sets the handle and CB, adds obj to list
 *
 *  Parameters     : [IN]: session_callback
 *                        [OUT]: session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
static CA_VGDRM_STATUS VGDRM_Support_CreateSAC4SessionObject(CLIENT_SESSION_CB session_callback,
                                                            VGC_DRM_HANDLE *session_handle)
{
    STATUS status                                   = NOT_OK;
    CA_VGDRM_STATUS vg_status                       = CA_VGDRM_STATUS_FAIL;
    VGDRM_SAC4_SESSION_OBJECT *new_session_object   = NULL;
    UBYTE err                                       = 0;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_CreateSAC4SessionObject", "Entry"));

    OSSemPend(g_sac_session_sem, OS_NO_TIMEOUT, &err);

    if(err == OS_NO_ERR)
    {
        do
        {
            /* Get free session object from the pool */
            new_session_object = VGDRM_Support_GetFreeSessionObjectFromPool();

            if(NULL == new_session_object)
            {
                /* There is no free session object on stack free_drm_sac4_session_objects */
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CreateSAC4SessionObject",
                        "There is NO FREE session object!!!"));

                vg_status = CA_VGDRM_STATUS_OUT_OF_RESOURCES;
                break;
            }

            /* Create DRM session object handle */
            status = VGDRM_Support_CreateObject(VGDS_OBJECT_TYPE_SESSION, session_handle);

            if (OK != status)
            {
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CreateSAC4SessionObject",
                        "VGDRM_Support_CreateObject failed!!! status=%d", status));

                /* To be safe, just make the session handle invalid, in case vgc fills junk value */
                *session_handle = VGC_DRM_INVALID_OBJECT_HANDLE;

                /* Return the session object back to the pool */
                VGDRM_Support_ReturnSessionObjectToPool(new_session_object);

                new_session_object = NULL;
                break;
            }

            SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_CreateSAC4SessionObject",
                    "Cache session handle and session callback"));

            /* Cache the session handle */
            VGDRM_Support_CacheSessionHandle(new_session_object, *session_handle);

            /* Cache the session callback */
            VGDRM_Support_CacheSessionCallback(new_session_object, session_callback);

            /* Add the session object to the list */
            VGDRM_Support_AddSessionObjectToList(new_session_object);

            vg_status = CA_VGDRM_STATUS_OK;

        }while(0);

        OSSemPost(g_sac_session_sem);

    }

#ifdef ENABLE_SAC_DBG
    VGDRM_Support_DisplayObjects();
#endif

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_CreateSAC4SessionObject", "Exit"));
    return vg_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_RemoveSessionObject
 *  Description      : Removes session object from the session list
 *
 *  Parameters     : [IN]: session_handle
 *  Changes         : f_vgdrm_sac4_base_session_object shrinks
 *  Returns          : VGDRM_SAC4_SESSION_OBJECT*
 *
 ******************************************************************************/
static VGDRM_SAC4_SESSION_OBJECT* VGDRM_Support_RemoveSessionObject(VGC_DRM_HANDLE session_handle)
{
    VGDRM_SAC4_SESSION_OBJECT *prev         = NULL;
    VGDRM_SAC4_SESSION_OBJECT *drm_object   = NULL;
    STATUS status                           = NOT_OK;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_RemoveSessionObject",
            "session_handle = %d", session_handle));

    do
    {
        drm_object = f_vgdrm_sac4_base_session_object;
        prev = drm_object;

        /* Case 1: invalid session handle */
        if(VGC_DRM_INVALID_OBJECT_HANDLE == session_handle)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_RemoveSessionObject",
                    "session_handle is VGC_DRM_INVALID_OBJECT_HANDLE!!!"));
            break;
        }

        /* Case 2: f_vgdrm_sac4_base_session_object is NULL, so break */
        if(NULL == drm_object)
        {
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_RemoveSessionObject",
                    "list f_vgdrm_sac4_base_session_object is EMPTY!!!"));
            break;
        }

        /* Case 3: f_vgdrm_sac4_base_session_object itself is the one to remove */
        if(session_handle == drm_object->handle)
        {
            /* Required object found to be the first object itself */
            status = OK;
            f_vgdrm_sac4_base_session_object = drm_object->next;
            break;
        }

        /* Case 4: Search further for the object with matching handle */
        drm_object = drm_object->next;

        while(NULL != drm_object)
        {
            if(session_handle == drm_object->handle)
            {
                status = OK;
                /* Required object found, remove it from the session list */
                prev->next = drm_object->next;
                break;
            }
            prev = drm_object;
            drm_object = drm_object->next;
        }
    }while(0);
    if(OK == status)
    {
        SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_RemoveSessionObject",
                "drm session object found addr=0x%p",drm_object));
    }
    else
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_RemoveSessionObject",
                "drm session object NOT found !!!"));
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_RemoveSessionObject", "Exit"));

    /* returns NULL if the object not found */
    return drm_object;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_RemoveSessionObject
 *  Description      : Adds new session object to the session list f_vgdrm_sac4_base_session_object
 *
 *  Parameters     : [IN: new_session_object - Object to be added to the list
 *  Changes         : f_vgdrm_sac4_base_session_object grows
 *  Returns          : VGDRM_SAC4_SESSION_OBJECT*
 *
 ******************************************************************************/
static void VGDRM_Support_AddSessionObjectToList(VGDRM_SAC4_SESSION_OBJECT *new_session_object)
{
    VGDRM_SAC4_SESSION_OBJECT *session_object = NULL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_AddSessionObjectToList",
            "new_session_object->handle = %d", new_session_object->handle));

    /* Case 1: Adding the new object as the first object of the list f_vgdrm_sac4_base_session_object */
    if (NULL == f_vgdrm_sac4_base_session_object)
    {
        f_vgdrm_sac4_base_session_object = new_session_object;
    }

    /* Case 2: Adding new object to the end of the list f_vgdrm_sac4_base_session_object */
    else
    {
        session_object = f_vgdrm_sac4_base_session_object;
        while(NULL != session_object->next)
        {
            session_object = session_object->next;
        }
        session_object->next = new_session_object;
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_AddSessionObjectToList", "Exit"));
}

#ifdef ENABLE_SAC_DBG
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DisplayObjects
 *  Description      : Provides a snapshot of the list of objects.
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_DisplayObjects(void)
{
    VGDRM_SAC4_SESSION_OBJECT *temp = NULL;
    UBYTE err                       = 0;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_DisplayObjects", "Entry"));

    OSSemPend(g_sac_session_sem, OS_NO_TIMEOUT, &err);

    if(err == OS_NO_ERR)
    {
        temp = f_vgdrm_sac4_base_session_object;

        while(NULL != temp)
        {
            SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_DisplayObjects",
                    "object addr=%p temp->handle=%d\n", temp, temp->handle));

            temp = temp->next;
        }
        OSSemPost(g_sac_session_sem);
    }
    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_DisplayObjects", "Exit"));
}
#endif

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CacheSessionHandle
 *  Description      : Caches session handle session object
 *
 *  Parameters     : [IN]: session_object
 *                        [IN]: session_handle
 *  Changes         : session_object
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_CacheSessionHandle(VGDRM_SAC4_SESSION_OBJECT *session_object,
                                                            VGC_DRM_HANDLE session_handle)
{
    session_object->handle = session_handle;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CacheSessionCallback
 *  Description      : Caches session callback in session object
 *
 *  Parameters     : [IN]: session_object
 *                        [IN]: callback
 *  Changes         : session_object
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_CacheSessionCallback(VGDRM_SAC4_SESSION_OBJECT *session_object,
                                                    CLIENT_SESSION_CB callback)
{
    session_object->callback = callback;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CacheSessionHandleAndCallback
 *  Description      : Pop a free object from the free list and initialize with default values
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : VGDRM_SAC4_SESSION_OBJECT*
 *
 ******************************************************************************/
static VGDRM_SAC4_SESSION_OBJECT* VGDRM_Support_GetFreeSessionObjectFromPool(void)
{
    VGDRM_SAC4_SESSION_OBJECT *new_session_object = NULL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetFreeSessionObjectFromPool", "Entry"));

    new_session_object = (VGDRM_SAC4_SESSION_OBJECT*)(*free_drm_sac4_session_objects.Pop)(&free_drm_sac4_session_objects);

    if(NULL != new_session_object)
    {
        /* Initialize the object with default values */
        VGDRM_Support_InitializeSessionObject(new_session_object);
    }
    else
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetFreeSessionObjectFromPool",
                "No free object available!!!"));
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetFreeSessionObjectFromPool", "Exit"));

    return new_session_object;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_SAC4GetSessionCallbackFromSessionObject
 *  Description      : Get session callback from the object
 *
 *  Parameters     : [IN]: drm_object
 *  Changes         : none
 *  Returns          : CLIENT_SESSION_CB
 *
 ******************************************************************************/
static CLIENT_SESSION_CB VGDRM_Support_GetSessionCallbackFromSessionObject(VGDRM_SAC4_SESSION_OBJECT *drm_object)
{
    return drm_object->callback;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CacheSessionObjectStatus
 *  Description      : Cache object status in the object
 *
 *  Parameters     : [IN]: session_object
 *                        [IN]: status_flag
 *  Changes         : session_object
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_CacheSessionObjectStatus(VGDRM_SAC4_SESSION_OBJECT *session_object,
                                                        ULONG status_flag)
{
    session_object->object_status = status_flag;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_SAC4ProcessSessionObject
 *  Description      : Processes drm object
 *
 *  Parameters     : [IN,OUT]: drm_object - SAC4 drm object
 *                        [IN]: status_flags - drm session object status
 *                        [IN]: client_status -client status
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_ProcessSAC4SessionObject(VGDRM_SAC4_SESSION_OBJECT *drm_object,
                                                    ULONG status_flags,
                                                    VGDRM_CLIENT_SAC_STATUS client_status)
{
    CLIENT_SESSION_CB session_obj_cb = NULL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_ProcessSAC4SessionObject","Entry"));

    do
    {
        /* Set the status_flag in the object */
        VGDRM_Support_CacheSessionObjectStatus(drm_object, status_flags);

        /* Get the session object callback */
        session_obj_cb = VGDRM_Support_GetSessionCallbackFromSessionObject(drm_object);

        if(NULL == session_obj_cb)
        {
            /* Looks like client didn't supply the callback during session creation */
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProcessSAC4SessionObject",
                    "session callback is NULL!!!"));
            break;
        }

        /* call the client callback */
        (session_obj_cb)((ULONG)(drm_object->handle), client_status);

    }while(0);

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_ProcessSAC4SessionObject","Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ConvertDRMRTTStatusToCASMStatus
 *  Description   : Converts DRMA RTT status to CASM status
 *
 *  Parameters    : [IN] vgc_rtt_status
 *  Changes       : none
 *  Returns       : RTT_STATUS
 *
 ******************************************************************************/
static RTT_STATUS VGDRM_Support_ConvertDRMRTTStatusToCASMStatus(ULONG vgc_rtt_status)
{
    RTT_STATUS client_rtt_status = RTT_STATUS_INVALID;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_ConvertDRMRTTStatusToCASMStatus",
            "VGC DRM RTT Status = 0x%X", vgc_rtt_status));

    switch (vgc_rtt_status)
    {
    case VGC_DRM_RTT_STATUS_VALID:
        client_rtt_status = RTT_STATUS_VALID;
        break;
    case VGC_DRM_RTT_STATUS_COMMUNICATION_ERROR:
        client_rtt_status = RTT_STATUS_COMMUNICATION_ERROR;
        break;
    case VGC_DRM_RTT_STATUS_INVALID:
    default:
        client_rtt_status = RTT_STATUS_INVALID;
        break;
    }

    return client_rtt_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_NWIPNotificationHdlr
 *  Description   : This handles event CASM_EV_NW_IP_STATUS_UPDATE
 *
 *  Parameters    : [IN]: payload
 *
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void VGDRM_Support_NWIPNotificationHdlr(void *payload)
{/*ULive01942331*/
    UBYTE ip_addr[VGDRM_IPV4_ADDR_MAX_LEN]; /*to hold IPv4 address*/
    USHORT port_addr;
    payload = payload; /*To avoid PC Lint warnings*/

    if((OK == VGDRM_Support_GetIPv4AddressAsString(ip_addr)) && (OK == CLIENT_GetDRMASAC4ListenerPortNumber(&port_addr)))
    {
        SAC_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,  "VGDRM_Support_NWIPNotificationHdlr",
              "Updating DRM with new listner ip addres [%s:%d]", ip_addr, port_addr));

        VGDRM_Support_SetListenerProperties(ip_addr, port_addr);
    }
    else
    {
        SAC_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "VGDRM_Support_NWIPNotificationHdlr",
                 "Failed to get IPv4 address, cannot register the listner for DRM IP updates"));
    }
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_NWIPNotificationCB
 *  Description   : This is the callback handler called from NU on any NW IP updates
 *
 *  Parameters    : LONG : Ethernet interface type
 *                : SHORT: New IP Address update
 *
 *  Changes       : none
 *  Returns       : STATUS
 *                      - OK: On Success
 *                      - NOT_OK: On Failure
 ******************************************************************************/
static STATUS VGDRM_Support_NWIPNotificationCB(LONG interface_type,SHORT new_status)
{/*ULive01942331*/
    STATUS ret_status = OK;

    /*Verify on registered interface*/
    if((NU_IF_TYPE_ETHERNET_0 == interface_type) &&
       ((NU_IP_EV_IPADDR_NEW_IP == new_status) || (NU_IP_EV_IPADDR_NEW_STATIC_IP == new_status)))
    {
        ret_status = OSQEasyPost(&new_status, sizeof(new_status), CASM_EV_QUEUE, OSGetTaskID(), CASM_TASK, CASM_EV_NW_IP_STATUS_UPDATE);
        if(OK != ret_status)
        {
            SAC_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "VGDRM_Support_NWIPNotificationCB",
              "Failed to post NW IP Status update to CASM Task [new status:%d - ret_error:%d]", new_status, ret_status));
        }
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_RegisterForNWIPNotification
 *  Description   : This function registers with NU for receiving notifications
 *                  on any IP address updates of system
 *
 *  Parameters    : None
 *
 *  Changes       : none
 *  Returns       : none
 ******************************************************************************/
static void VGDRM_Support_RegisterForNWIPNotification(void)
{/*ULive01942331*/
    STATUS status = NOT_OK;
    ULONG cb_handle;
    static BOOLEAN set_flag = FALSE;

    if(FALSE == set_flag)
    {
        status = NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, (NU_IP_STATUS_CB)VGDRM_Support_NWIPNotificationCB, &cb_handle);
        if(OK != status)
        {/*NOTE: If registration fails, Content Streaming will not be played on any IP Address change.*/
            SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,  "VGDRM_Support_RegisterForNWIPNotification",
              "Failed to Register with NetUtils for NW IP Status update notifications [%d]", status));
        }
        else
        {
            set_flag = TRUE;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetIPv4Address
 *  Description   : This function fetches the IPv4 address for the given interface
 *                  type from NetworkWrapper.
 *
 *  Parameters    : UBYTE *: Pointer to interface type name
 *                : ULONG * : Pointer to store interface ip address
 *
 *  Changes       : none
 *  Returns       : STATUS
 *                      - OK: On Success
 *                      - NOT_OK: On Failure
 ******************************************************************************/
static STATUS VGDRM_Support_GetIPv4Address(UBYTE* iface_name, ULONG *iface_IpAddress)
{/*ULive01942331*/
    NW_IP_ADDR if_ip_addresses[VGDRM_MAX_IP_ADDR_CNT];
    int32_t num_addresses = VGDRM_MAX_IP_ADDR_CNT;
    uint32_t num_addresses_returned = 0;
    STATUS ret_status = NOT_OK;
    uint32_t if_filter = NW_FILTER_IPV4;
    UBYTE loop_index =0;

    if ((iface_name != NULL) && (iface_IpAddress != NULL))
    {
        ret_status = NWGetIfaceIPAddrs((char *)iface_name, if_ip_addresses, num_addresses, &num_addresses_returned, if_filter);
        if((ret_status == OK) && (0 != num_addresses_returned))
        {
            for(loop_index = 0; loop_index < num_addresses_returned; loop_index++)
            {
                if(AF_INET == if_ip_addresses[loop_index].type)
                {
                    *(iface_IpAddress) = (ULONG)if_ip_addresses[loop_index].address.ipv4_addr;
                    ret_status = OK;
                    break;
                }
            }
        }
        else
        {
            SAC_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"VGDRM_Support_GetIPv4Address",
                    "Failed to get NW IP Address at VGDRAM [%d]", ret_status));
        }
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetIPv4AddressAsString
 *  Description   : This function fetches the IPv4 address string for ETH0 interface
 *
 *  Parameters    : UBYTE *: pointer to store interface ip string
 *
 *  Changes       : none
 *  Returns       : STATUS
 *                      - OK: On Success
 *                      - NOT_OK: On Failure
 ******************************************************************************/
static STATUS VGDRM_Support_GetIPv4AddressAsString(UBYTE *iface_str_IpAddress)
{/*ULive01942331*/
    STATUS ret_status = NOT_OK;
    ULONG nw_iface_ip = 0;
    UBYTE octet_byte[VGDRM_IPV4_ADDR_OCTET_CNT];

    if(iface_str_IpAddress != NULL)
    {
        ret_status = VGDRM_Support_GetIPv4Address((UBYTE*)VGDRM_ETH_0_INTERFACE_STR, &nw_iface_ip);
        if(ret_status == OK)
        {
            octet_byte[0] = (nw_iface_ip & VGDRM_BYTE_0_MASK);
            octet_byte[1] = ((nw_iface_ip & VGDRM_BYTE_1_MASK) >> 8);
            octet_byte[2] = ((nw_iface_ip & VGDRM_BYTE_2_MASK) >> 16);
            octet_byte[3] = ((nw_iface_ip & VGDRM_BYTE_3_MASK) >> 24);

            sprintf((char*)iface_str_IpAddress,"%d.%d.%d.%d",octet_byte[0],octet_byte[1],octet_byte[2],octet_byte[3]);
        }
        else
        {
            SAC_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"VGDRM_Support_GetIPv4AddressAsString",
                    "Failed to get NW IP Address at CASM VGDRAM"));
        }
    }
    else
    {
        SAC_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"VGDRM_Support_GetIPv4AddressAsString",
                "Received invalid arguments"));
    }
    return ret_status;
}

CA_VGDRM_STATUS VGDRM_Support_GetCurrentProximityInfo(UBYTE *no_of_proximity_info, PROXIMITY_CHECK_INFO *p_proximity_info)
{
    CA_VGDRM_STATUS vg_status       = CA_VGDRM_STATUS_FAIL;
    VGC_DRM_STATUS  vgc_status      = VGC_DRM_STATUS_FAIL;
    uint32_t        vgc_rtt_status  = VGC_DRM_RTT_STATUS_INVALID;
    VGC_DRM_HANDLE  session_handle[NUM_OF_SAC_OBJECTS] = {VGC_DRM_INVALID_OBJECT_HANDLE};
    UBYTE           cnt = 0;
    UBYTE           no_of_valid_session = 0;
    UBYTE           err             = 0;
    VGDRM_SAC4_SESSION_OBJECT *temp = NULL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetCurrentProximityInfo","Entry"));

    OSSemPend(g_sac_session_sem, OS_NO_TIMEOUT, &err);

    if(err == OS_NO_ERR)
    {
        temp = f_vgdrm_sac4_base_session_object;
        while((NULL != temp) && (no_of_valid_session < NUM_OF_SAC_OBJECTS))
        {
            /* Scan through the linked list to get the valid Handle and store the handle */
            if(temp->handle != VGC_DRM_INVALID_OBJECT_HANDLE)
            {
                session_handle[no_of_valid_session] = temp->handle;
                temp = temp->next;
            }
            no_of_valid_session++;
        }
        OSSemPost(g_sac_session_sem);
    }

    *no_of_proximity_info = no_of_valid_session;
    for(cnt = 0; cnt < no_of_valid_session; cnt++)
    {
        if(session_handle[cnt] != VGC_DRM_INVALID_OBJECT_HANDLE)
        {
            /* Fetch proximity info */
            vgc_status = VGC_DRM_Session_GetProximityInfo(session_handle[cnt], (uint32_t *)&p_proximity_info[cnt].last_try_time,
                &vgc_rtt_status, (uint32_t *)&p_proximity_info[cnt].last_rtt);
            if (VGC_DRM_STATUS_OK != vgc_status)
            {
                SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetCurrentProximityInfo",
                        "VGC_DRM_Session_GetProximityInfo failed!!! vgc_status=0x%X",
                        vgc_status));
                vg_status = CA_VGDRM_STATUS_FAIL;
            }
            else
            {
                vg_status = CA_VGDRM_STATUS_OK;
                p_proximity_info[cnt].rtt_status = VGDRM_Support_ConvertDRMRTTStatusToCASMStatus(vgc_rtt_status);
            }

            SAC_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "VGDRM_Support_GetCurrentProximityInfo",
                    "last_try_time = %d, rtt_status = %d, last_rtt = %d", p_proximity_info[cnt].last_try_time,
                    p_proximity_info[cnt].rtt_status, p_proximity_info[cnt].last_rtt));
        }
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetCurrentProximityInfo",
            "vg_status = %d", vg_status));

    return vg_status;
}


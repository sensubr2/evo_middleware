/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Generic VG Interface
*  Task/Module Name    :    VG Initialisation and Configuration
*  File Name                  :    vg_session.c
*  Author                       :    Raviraj Bhat
*  Originated                  :
*
*  Description                 :    This file contains the VG Session related configuration functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.24  $$Author:   prakashk  $$Date:   Dec 13 2006 17:04:38  $
*
******************************************************************************/
/* General includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "_n3t008.h"
#include "n3t009.h"
#include "netutils.h"
#include "vg_cadrm_api.h"
#ifdef POWER_MGR_SUPPORT
#include "power_mgr_interface.h"
#include "power_mgr_internal.h"
#endif

#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#endif

/* Intramodule includes */
#include "ca_core.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vg_common.h"
#include "vgc_drm.h"
#include "sac_support.h"
#include "vgc_dsam.h"
#include "vg_util.h"
#include "vg_drm.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "casm_ev.h"
#include "vg_session.h"
#include "vgc_api.h"
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
#include "vgc_fprnt.h"
#endif
#include "vgc_session.h"
#ifdef ENABLE_VGC_CA_OSD_INFO
#include "vgc_osd.h"
#endif


#ifdef POWER_MGR_SUPPORT
/* Temporary, VGV Header files with new constants are not yet received. */
#define  MW_VG_PASSIVE_STANDBY_STAGE    (0x12)
#define  MW_VG_RESUME_STAGE             (0x05)
#endif /*POWER_MGR_SUPPORT*/
/* static variables */
static ULONG f_vg_session_clientid;

extern OS_EVENT *vgv_sync_sem;

/* Function Prototypes */

void MWClient_NotifyShutDownComplete(void);
void MWClient_NotifyStandByComplete(void);
STATUS MWClient_GetDeviceModelIdentifier(uint32_t *model_id );

#ifdef POWER_MGR_SUPPORT
static STATUS VGSS_PowerMgrCB(POWER_STATES power_state);
#endif
static void VGSS_SetClientID(VG_ULONG vg_session_clientid);
static void VGSS_RegisterClient(void);
static void VGSS_UnregisterClient(void);
static void VGSS_Init(void);
static void VGSS_Shutdown(void);
#ifndef MULTI_PROCESS_SYSTEM
static void VGSS_Run(void);
static void VGSS_Standby(VG_ULONG stage);
static void VGSS_Activate(void);
#else /*MULTI_PROCESS_SYSTEM*/
static void VGSS_Standby(VG_ULONG stage);
#endif /*MULTI_PROCESS_SYSTEM*/


/*******************************************************************************
 *
 *  Function Name : VGSS_Init
 *  Description      : Starts Initialisation of VG Session by moving into INIT_STAGE
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_Init(void)
{
    VGC_API_STATUS ret_status = VGC_API_STATUS_FAIL;
    VG_STATUS vgc_session_status = VGC_SESSION_STATUS_FAIL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Init", "Entry"));

    ret_status = VGC_API_Init();

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Init", "VGC_API_Init:ret_status=%x", ret_status));
    if (ret_status == VGC_API_STATUS_OK)
    {
       vgc_session_status = VGC_SESSION_Init();
       if(vgc_session_status == VGC_SESSION_STATUS_OK)

        {
#ifdef ENABLE_IP_CLIENT_ONEWAY
            vgc_session_status = VGC_CFG_Init();
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Init", "VGC_CFG_Init vgc_session_status=%x", vgc_session_status));
#endif /*ENABLE_IP_CLIENT_ONEWAY*/
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
            VGCFPRNT_Init();
#endif/*NEW_FINGER_PRINT_HANDLING*/
#ifdef ENABLE_VGC_CA_OSD_INFO
            VGCOsdInfoInit();
#endif

            /* By Now, VG Session is completely initialized */
                /* Register MW as a client with VG Session to start receiving Notifications */
            VGSS_RegisterClient();
#ifdef POWER_MGR_SUPPORT
            VGSS_RegisterCbWithPowerMgr();
#endif  /* POWER_MGR_SUPPORT */

/* Now since VGDRM is completly intialised, Initialise the VGDRM Support Module in CASM */
#ifdef ENABLE_DRMSAC_SUPPORT
            VGDRM_InitDrmSupport();
#endif /*ENABLE_DRMSAC_SUPPORT*/
        }
        else
    {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_Init","VGC_SESSION_Init Request Failed status=0x%x",vgc_session_status));
        }
    }
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Init", "ret_status=%x", ret_status));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_RegisterClient
 *  Description      : Register a response call back function with VG Session Library
 *
 *  Parameters     : VGSS_ClientNotifyCallback, client_id
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_RegisterClient(void)
{
    VG_STATUS vgc_session_status = VGC_SESSION_STATUS_FAIL;
    VG_ULONG client_id = 0;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_RegisterClient", "Entry"));

    /* Register a call back function with VG Sesion Library. This Callback will be invoked subsequently
     * as a response to open/close sessions, PMT/CAT notifications */
    vgc_session_status = VGC_SESSION_RegisterClient (VGSS_ClientNotifyCallback, &client_id);

    if(vgc_session_status != VGC_SESSION_STATUS_OK)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_RegisterClient",
                "Error While Registering Client Callback with VGSession"));
    }

    /* Cache the Client ID returned, for subsequent use */
    VGSS_SetClientID(client_id);
}

/*******************************************************************************
 *
 *  Function Name : VGSS_UnregisterClient
 *  Description      : DeRegister a response call back function with VG Session Library
 *
 *  Parameters     : client_id
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_UnregisterClient(void)
{
    VG_STATUS vgc_session_status = VGC_SESSION_STATUS_FAIL;
    VG_ULONG client_id = 0;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_UnregisterClient", "Entry"));

    client_id = VGSS_GetClientID();

    /* De-Register the call back function with VG Session Library */
    vgc_session_status = VGC_SESSION_UnregisterClient (client_id);

    if(vgc_session_status != VGC_SESSION_STATUS_OK)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_UnregisterClient",
                "Error While De-Registering Client Callback with VGSession"));
    }
}

#ifndef MULTI_PROCESS_SYSTEM
/*******************************************************************************
 *
 *  Function Name : VGSS_Activate
 *  Description      : Moves the VG Session stage to Active
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGSS_Activate(void)
{
    VG_STATUS ret_status = VG_STATUS_FAIL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Activate", "Entry"));

    ret_status = VG_Init(VG_ACTIVE_STAGE, VGSS_InitCallback);

    if (ret_status != VG_STATUS_OK)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_Activate",
                    "VGSS_Activate Request Failed"));
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_Run
 *  Description      : Moves the VG Session state to Run
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_Run(void)
{
    VG_STATUS ret_status = VG_STATUS_FAIL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Run", "Entry"));

    ret_status = VG_Init(VG_RUN_STAGE, VGSS_InitCallback);

    if (ret_status != VG_STATUS_OK)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_Run",
                    "VGSS_Run Request Failed"));
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_Standby
 *  Description      : Moves the VG Session state to Standby
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_Standby(VG_ULONG stage)
{
    VG_STATUS ret_status = VG_STATUS_FAIL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Standby", "Entry"));

    ret_status = VG_Shut(stage, VGSS_TermCallback);

    if (ret_status != VG_STATUS_OK)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_Standby",
                    "VGSS_Standby Request Failed"));
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_Shutdown
 *  Description      : Moves the VG Session state to Shutdown
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGSS_Shutdown(void)
{
    VG_STATUS ret_status = VG_STATUS_FAIL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Shutdown", "Entry"));

    ret_status = VG_Shut(VG_SHUTDOWN_STAGE, VGSS_TermCallback);

    if (ret_status != VG_STATUS_OK)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_Shutdown",
                    "VGSS_Shutdown Request Failed"));
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_InitCallback
 *  Description      : This is callback that is called by VG Session to CASM when
                 there is change is VGSS state
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : VG_STATUS
 *
 ******************************************************************************/
VG_STATUS VGSS_InitCallback(VG_ULONG stage, VG_ULONG init_status)
{
    CA_PL_VG_SESSION_STATUS vg_session_status;
    STATUS post_status = NOT_OK;
    VG_STATUS ret_status = VG_STATUS_OK;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_InitCallback",
                "Init Stage %d, Returned Status %d", stage, init_status));

    vg_session_status.vg_stage = stage;
    vg_session_status.vg_status = init_status;

    /*Post an event to switch from VG Context to CASM context */
    post_status = (STATUS)SendCasmEvent(CA_EV_VG_SESSION_INIT_STATUS,
                                &vg_session_status, sizeof(CA_PL_VG_SESSION_STATUS));

    if(post_status != OK)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_InitCallback",
                    "Error in posting CA_EV_VG_SESSION_INIT_STATUS"));
        ret_status = VG_STATUS_FAIL;
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_TermCallback
 *  Description      : This is callback that is called by VG Session to when there is
 *                change is VGSS state
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : VG_STATUS
 *
 ******************************************************************************/
VG_STATUS VGSS_TermCallback(VG_ULONG stage, VG_ULONG term_status)
{
    CA_PL_VG_SESSION_STATUS vg_session_status;
    STATUS post_status = NOT_OK;
    VG_STATUS ret_status = VG_STATUS_OK;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_TermCallback",
                "Init Stage %d Returned Status %d", stage, term_status));

    vg_session_status.vg_stage = stage;
    vg_session_status.vg_status = term_status;

    /*Post an event to switch from VG Context to CASM context */
    post_status = (STATUS)SendCasmEvent(CA_EV_VG_SESSION_TERM_STATUS,
                        &vg_session_status, sizeof(CA_PL_VG_SESSION_STATUS));

    if(post_status != OK)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_TermCallback",
                    "Error in posting CA_EV_VG_GSESSION_TERM_STATUS"));
        ret_status = VG_STATUS_FAIL;
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : Action_VGSS_HandleInitState
 *  Description      : This function Handles all the VG Session Initialization states.
 *
 *  Parameters     : void *payload
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void Action_VGSS_HandleInitState(void *payload)
{
    CA_PL_VG_SESSION_STATUS *pld = (CA_PL_VG_SESSION_STATUS *) payload;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Action_VGSS_HandleInitState",
                "Init Stage %d, Returned Status %d", pld->vg_stage, pld->vg_status));

    switch(pld->vg_stage)
    {
        case VG_INIT_STAGE:
            if (pld->vg_status == VG_STAGE_COMPLETED)
            {
                /* INIT_STAGE Succesfully Completed. We can move to ACTIVE_STAGE now */
                VGSS_Activate();
            }
            break;

        case VG_ACTIVE_STAGE:
            if (pld->vg_status == VG_STAGE_COMPLETED)
            {
                /* ACTIVE_STAGE Succesfully Completed. We can move to RUN_STAGE now */
                VGSS_Run();
            }
            break;

        case VG_RUN_STAGE:
            if (pld->vg_status == VG_STAGE_COMPLETED)
            {
                /* By Now, VG Session is completely initialized */
                /* Register MW as a client with VG Session to start receiving Notifications */
                VGSS_RegisterClient();
#ifdef POWER_MGR_SUPPORT
                VGSS_RegisterCbWithPowerMgr();
#endif  /* POWER_MGR_SUPPORT */

/* Now since VGDRM is completly intialised, Initialise the VGDRM Support Module in CASM */
#ifdef ENABLE_DRMSAC_SUPPORT
                VGDRM_InitDrmSupport();
#endif /*ENABLE_DRMSAC_SUPPORT*/
            }
			OSSemPost(vgv_sync_sem);
            break;

        default:
            break;
    }
}

/*******************************************************************************
 *
 *  Function Name : Action_VGSS_HandleTermState
 *  Description      : This function Handles all the VG Session Termination states.
 *
 *  Parameters     : payload
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void Action_VGSS_HandleTermState(void *payload)
{
    CA_PL_VG_SESSION_STATUS *pld = (CA_PL_VG_SESSION_STATUS *) payload;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Action_VGSS_HandleTermState",
                "Init Stage %d, Returned Status %d", pld->vg_stage, pld->vg_status));

    switch(pld->vg_stage)
    {
        case VG_STANDBY_STAGE:
            if (pld->vg_status == VG_STAGE_COMPLETED)
            {
                /*ULive01912613*/
                VGSS_UnregisterClient();

                /* STANDBY_STAGE Succesfully Completed, move to SHUTDOWN_STAGE now */
                VGSS_Shutdown();
            }
            break;

        case VG_SHUTDOWN_STAGE:
            /*Since Unregistering is done before shutdown, ideally shutdown stage should not be executed*/
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Action_VGSS_HandleTermState", "Shutdown completed"));
            break;

        default:
            break;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_Terminate
 *  Description      : Shutdown the VG Session and VG DRM Libraries
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGSS_Terminate(VG_ULONG stage)
{
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Terminate", "Entry"));

#ifdef ENABLE_DRMSAC_SUPPORT
    VGDRM_Support_DestroyAllObjects();
#endif /* ENABLE_DRMSAC_SUPPORT */
    /* Shut Down the VG Session Library */
    VGSS_Standby(stage);

}

#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : VGSS_PowerMgrCB
 *  Description   : Callback registered with power manager for notifying system standby
 *
 *  Parameters    : power_state
 *
 *  Changes       : None
 *  Returns       : OK on successful closure, else NOT_OK
 *
 ******************************************************************************/
static STATUS VGSS_PowerMgrCB(POWER_STATES power_state)
{
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PowerMgrCB", "Entry"));

    switch (power_state)
    {
        case STANDBY_TO_SHUTDOWN:
            VGSS_Terminate(VG_STANDBY_STAGE);
            break;

        case STANDBY_TO_SUSPEND:
            VGSS_Terminate(MW_VG_PASSIVE_STANDBY_STAGE);
            break;

        case SUSPEND_TO_STANDBY:
        case SUSPEND_TO_NORMAL:
            VG_Init(MW_VG_RESUME_STAGE, VGSS_InitCallback);
            break;
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_PowerMgrCB", "Exit"));
    return OK;
}
#endif /* POWER_MGR_SUPPORT */
#else/* MULTI_PROCESS_SYSTEM */
STATUS MWClient_GetDeviceModelIdentifier(uint32_t *model_id )
{
    STATUS api_status = NOT_OK;
    X_RX_IDENTIFIER  ird_ident;
    NDS_STATUS status = NOT_OK;
    uint32_t manufacturer_id = 0;
    uint32_t model_type = 0;
    uint32_t hardware_type = 0;

    status = GetIrdIdentifier(&ird_ident);
    if (status == OK)
    {
       /* UBYTE can be max of 8 bits, therefore storing in int variable and
        perform shift operation */
        manufacturer_id = ird_ident.receiver_type.manufacturer_id;
        model_type = ird_ident.receiver_type.model_type;
        hardware_type = ird_ident.receiver_type.hardware_type;
        *model_id = ((manufacturer_id<<24)|
                    (model_type<<16)|
                    (hardware_type<<8))
                    & 0xFFFFFF00;
        api_status = OK;
    }
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MWClient_GetDeviceModelIdentifier",
                "model_id [%d] Returned Status [%d]", *model_id, api_status));
    return api_status;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_Shutdown
 *  Description      : Moves the VG Session state to Shutdown
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGSS_Shutdown(void)
{
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Shutdown", "Entry"));

    APIMW_SendVGVShutDownRequestToVerifierProcess();

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Shutdown", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : Action_VGSS_HandleTermState
 *  Description      : This function Handles all the VG Session Termination states.
 *
 *  Parameters     : payload
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void Action_VGSS_HandleTermState(void *payload)
{
    CA_PL_VG_SESSION_STATUS *pld = (CA_PL_VG_SESSION_STATUS *) payload;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Action_VGSS_HandleTermState",
                "Init Stage %d, Returned Status %d", pld->vg_stage, pld->vg_status));

    switch(pld->vg_stage)
    {
        case VG_STANDBY_STAGE:
            if (pld->vg_status == VG_STAGE_COMPLETED)
            {
                /*ULive01912613*/
                VGSS_UnregisterClient();

                /* STANDBY_STAGE Succesfully Completed, move to SHUTDOWN_STAGE now */
                VGSS_Shutdown();
            }
            break;

        case VG_SHUTDOWN_STAGE:
            /*Since Unregistering is done before shutdown, ideally shutdown stage should not be executed*/
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Action_VGSS_HandleTermState", "Shutdown completed"));
            break;

        default:
            break;
    }
}

/*******************************************************************************
 *
 *  Function Name : MWClient_NotifyShutDownComplete
 *  Description      : This is callback that is called by MW Process to Casm
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : VG_STATUS
 *
 ******************************************************************************/
void MWClient_NotifyShutDownComplete(void)
{
    CA_PL_VG_SESSION_STATUS vg_session_status;
    STATUS post_status = NOT_OK;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MWClient_NotifyShutDownComplete",
                "Init Stage %d Returned Status %d", VG_SHUTDOWN_STAGE, VG_STAGE_COMPLETED));

    vg_session_status.vg_stage = VG_SHUTDOWN_STAGE;
    vg_session_status.vg_status = VG_STAGE_COMPLETED;

    /*Post an event to switch from VG Context to CASM context */
    post_status = (STATUS)SendCasmEvent(CA_EV_VG_SESSION_TERM_STATUS,
                        &vg_session_status, sizeof(CA_PL_VG_SESSION_STATUS));

    if(post_status != OK)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "MWClient_NotifyShutDownComplete",
                    "Error in posting CA_EV_VG_GSESSION_TERM_STATUS"));
    }
}

/*******************************************************************************
 *
 *  Function Name : MWClient_NotifyStandByComplete
 *  Description      : This is callback that is called by MW Process to Casm
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : VG_STATUS
 *
 ******************************************************************************/
void MWClient_NotifyStandByComplete(void)
{
    CA_PL_VG_SESSION_STATUS vg_session_status;
    STATUS post_status = NOT_OK;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MWClient_NotifyStandByComplete",
                "Init Stage %d Returned Status %d", VG_STANDBY_STAGE, VG_STAGE_COMPLETED));

    vg_session_status.vg_stage = VG_STANDBY_STAGE;
    vg_session_status.vg_status = VG_STAGE_COMPLETED;

    /*Post an event to switch from VG Context to CASM context */
    post_status = (STATUS)SendCasmEvent(CA_EV_VG_SESSION_TERM_STATUS,
                        &vg_session_status, sizeof(CA_PL_VG_SESSION_STATUS));

    if(post_status != OK)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "MWClient_NotifyStandByComplete",
                    "Error in posting CA_EV_VG_GSESSION_TERM_STATUS"));
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_Standby
 *  Description      : Moves the VG Session state to Standby
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_Standby(VG_ULONG stage)
{
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Standby", "Entry"));

    APIMW_SendVGVStandByRequestToVerifierProcess(stage);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Standby", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_Terminate
 *  Description      : Shutdown the VG Session and VG DRM Libraries
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGSS_Terminate(VG_ULONG stage)
{
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Terminate", "Entry"));

#ifdef ENABLE_DRMSAC_SUPPORT
    VGDRM_Support_DestroyAllObjects();
#endif /* ENABLE_DRMSAC_SUPPORT */
    /* Shut Down the VG Session Library */
    VGSS_Standby(stage);

}

#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : VGSS_PowerMgrCB
 *  Description   : Callback registered with power manager for notifying system standby
 *
 *  Parameters    : power_state
 *
 *  Changes       : None
 *  Returns       : OK on successful closure, else NOT_OK
 *
 ******************************************************************************/
static STATUS VGSS_PowerMgrCB(POWER_STATES power_state)
{
    UBYTE err;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PowerMgrCB", "Entry"));

    switch (power_state)
    {
        case STANDBY_TO_SHUTDOWN:
            VGSS_Terminate(VG_STANDBY_STAGE);
            break;

        case STANDBY_TO_SUSPEND:
            VGSS_Terminate(MW_VG_PASSIVE_STANDBY_STAGE);
            break;

        case SUSPEND_TO_STANDBY:
        case SUSPEND_TO_NORMAL:
            APIMW_SendVGVInitRequestToVerifierProcess();
	        OSSemPend(vgv_sync_sem, OS_NO_TIMEOUT, &err);
	        VGSS_RegisterClient();
#ifdef POWER_MGR_SUPPORT
                VGSS_RegisterCbWithPowerMgr();
#endif  /* POWER_MGR_SUPPORT */

/* Now since VGDRM is completly intialised, Initialise the VGDRM Support Module in CASM */
#ifdef ENABLE_DRMSAC_SUPPORT
                VGDRM_InitDrmSupport();
#endif /*ENABLE_DRMSAC_SUPPORT*/
            break;
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_PowerMgrCB", "Exit"));
    return OK;
}
#endif /* POWER_MGR_SUPPORT */
#endif/* MULTI_PROCESS_SYSTEM */

#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : VGSS_RegisterCbWithPowerMgr
 *  Description   : This fuction registers VG Session callback with power manager for standby notification
 *
 *  Input Params  : None
 *  Output Params : None
 *  Returns       : void
 *
 ******************************************************************************/
void VGSS_RegisterCbWithPowerMgr(void)
{
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_RegisterCbWithPowerMgr","Entry"));
    /* Register with Power manger for standby notification */
    if (OK != PowerManager_CoreInternalRegisterCallback(POWER_MGR_INTERNAL_VGSESSION,
            VGSS_PowerMgrCB))
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_RegisterCbWithPowerMgr",
                "PowerManager_CoreInternalRegisterCallback registration failed !!! "));
    }
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_RegisterCbWithPowerMgr","Exit"));
}
#endif /* POWER_MGR_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : VGSS_SetClientID
 *  Description      : Caches the VG-Session client id
 *
 *  Parameters     : vg_session_clientid
 *  Changes         :
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_SetClientID(VG_ULONG vg_session_clientid)
{
    f_vg_session_clientid = vg_session_clientid;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetClientID
 *  Description      : Gets the VG Session client id
 *
 *  Parameters     : none
 *  Changes         :
 *  Returns          : VG_ULONG.
 *
 ******************************************************************************/
ULONG VGSS_GetClientID(void)
{
    return (f_vg_session_clientid);
}

/*******************************************************************************
 *
 *  Function Name : VGSS_Initialize
 *  Description      : Initialize the VG Session and VG DRM Libraries
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGSS_Initialize(void)
{
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Initialize", "Entry"));
    /* Start initialization of VG Session library */
    VGSS_Init();
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_Initialize", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_PrintDescriptorData
 *  Description      : prints the byte array
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns           : none
 *
 ******************************************************************************/
void VGSS_PrintDescriptorData(UBYTE *desc_data, ULONG desc_list_length)
{

#ifdef CASM_VGSS_DBG
    USHORT idx = 0;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PrintDescriptorData","Data:")) ;
    for(idx = 0 ; idx < desc_list_length ; idx++)
    {
        printf("0x%x ", desc_data[idx]);
    }
    printf("\n");
#endif /*CASM_VGSS_DBG*/

}


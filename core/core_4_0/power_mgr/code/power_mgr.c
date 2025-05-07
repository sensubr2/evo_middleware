/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :Power Manager Module (PMM)
*  File Name           :
*  Author              :Sushma
*  Originated          :
*
*  Description         :All tasks related to power manager will be handled here.
*                       Transitions to different operating modes will be taken care
*                       by PMM. Also, PMM makes sure that all components close the
*                       devices held by themselves before going to passive standby.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.000  $$Author:   Sushma   $$Date:   June 22 2012 15:01:00  $
*
******************************************************************************/

/*lint -e19 -e612 -e49 -e601 -e606 -e607 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdiscart.h"
#include "hdidrive.h"
#include "hdiusrio.h"
#include "hdisys.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apievent.h"

/* Intermodule includes */
#include "ucos.h"
#include "coretask.h"
#include "coredbg.h"
#include "tv_core.h"
#include "database.h"
#include "xt_t048.h"
#include "xconn.h"
#include "ca_core.h"
#include "dldevent.h"
#include "svmevent.h"
#include "svmerrs.h"
#include "svmdiags.h"
#include "amsmgr.h"
#ifdef FEATURE_ANALYTICS_LOGGER
#include "logger_dbus_init.h"
#endif

/* Intramodule includes */
#ifdef POWER_MGR_SUPPORT
#include "power_mgr_interface.h"
#include "power_mgr_internal.h"
#endif
#include "power_mgr.h"

#ifdef  ENABLE_MEDIA_GATEWAY_CLIENT
#include "hnsm_clnt_svm.h"
#endif

#if defined(CDI) && defined(IP_STACK_USED)
/* Network Wrap includes */
#ifdef STBS
#include <sys/socket.h>
#endif
/* CQ:1498920 */
#ifndef ENABLE_FAST_DEBUG_TRACES
#include "nwtype.h"
#include "nwapi.h"
#endif
#endif /* CDI */
/*lint +e19 +e612 +e49 +e601 +e606 +e607 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */

#ifdef POWER_MGR_SUPPORT
/* Number of system ticks per second assuming clock tick time is 10 MS. */
#define CLOCK_TICKS_PER_SEC     (100UL)

#define MAX_POWER_MANAGER_CORE_INT_CB_COMPONENTS      (10) /* Additional slots for future use */

#define PWR_MGR_REGISTER_CB(client_id, callback)             f_arr_pwr_mgr_cb_reg[client_id] = callback;
#define PWR_MGR_CORE_INT_REGISTER_CB(indx, callback)    f_arr_pwr_mgr_core_internal_cb_reg[indx] = callback;

#define POWER_MANAGER_CBs_TIMEOUT (100 * CLOCK_TICKS_PER_SEC) /* timeout in ticks */



typedef enum heart_beat_state
{
    HEART_BEAT_STATE_IDLE,             /* Heart Beat in idle state */
    HEART_BEAT_STATE_AWAITING_SUSPEND, /* Heart Beat is waiting for Passive standby suspend */
    HEART_BEAT_STATE_AWAITING_ACTIVE,  /* Heart Beat is waiting for STB State Active */
}HEART_BEAT_STATE;

static HEART_BEAT_STATE f_heart_beat_state = HEART_BEAT_STATE_IDLE;
static OS_EVENT *f_passive_standby_sem = NULL;
static ULONG f_passive_standby_timeout = 0;

/*TODO: BDH: compile without POWER_MGR_SUPPORT FD */

static OPERATING_MODES f_power_mode = NORMAL_MODE;
/* All callbacks to be registered on boot up. It need not be unregistered at all. */
static POWER_MANAGER_CALLBACK f_arr_pwr_mgr_cb_reg[MAX_POWER_MANAGER_CB_COMPONENTS];
static POWER_MANAGER_CORE_INTERNAL_CALLBACK f_arr_pwr_mgr_core_internal_cb_reg[MAX_POWER_MANAGER_CORE_INT_CB_COMPONENTS] = {NULL};

typedef struct power_mgr_pl_sync_return
{
    STATUS status;
} POWER_MGR_PL_SYNC_RETURN;

POWER_MGR_RET_STATUS PowerMgr_CoreCallback(POWER_STATES power_state, POWER_MGR_CLIENT_ID client_id);

void PowerManagerTask(void *pdata);
static void PowerManager_Invoke_CBs(POWER_STATES power_state);
static void PowerManager_Invoke_CoreInternalCBs(POWER_STATES power_state);
static POWER_STATES GetPowerState(OPERATING_MODES mode);
#if defined(CDI) && defined(IP_STACK_USED)
extern unsigned short SocketCallbackPipesTerminatePowerMgrCB(POWER_STATES power_state);
#endif
#endif /* POWER_MGR_SUPPORT */

#ifdef PASSIVE_STANDBY_SUPPORT
static HDI_STATUS SetLowPowerMode(POWER_DEVICE_CONFIG *p_low_power_mode_config, ULONG alarm_duration, OPERATING_MODES operate_mode);
static STATUS GetSTBWakeupCause(WAKEUP_CAUSES *wake_up_cause);
POWER_DEVICE_CAPABILITIES f_power_device_caps = { FALSE, FALSE, NOT_SUPPORTED, 0xFFFFFFFF };
#endif /* PASSIVE_STANDBY_SUPPORT */

static STATUS STBOpMode_HandleHDTVHdcp(BOOLEAN is_enable);
/* New variable to hold the current operating mode.
f_operating_mode variable is not updated in shut down and passive standby cases*/
static OPERATING_MODES    f_operating_mode = NORMAL_MODE;
void RegisterSocketCbWithPowerMgr(void);
extern SD_ANALOG_OUTPUT_CAPABILITY *GetSDAnalogOutputCapabilities(void);
extern SCART_PIN8_LEVELS GetTvScartPin8Level(void);


/**************************************************************************************************/
/*                                Function Definitions                                            */
/**************************************************************************************************/
#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
*
*  Function Name : PowerManager_Init
*  Description   : Initialises the callback array.
*
*  Parameters    : NONE
*  Returns       : none
*
******************************************************************************/
void PowerManager_Init(void)
{
    UBYTE client_id = 0;
    for(client_id = 0; client_id < MAX_POWER_MANAGER_CB_COMPONENTS; client_id++)
    {
        f_arr_pwr_mgr_cb_reg[client_id] = NULL;
    }
}

/*******************************************************************************
*
*  Function Name : PowerManager_RegisterCallback
*  Description   : Registers the callbacks from different components.
*
*  Parameters    : client_id, pwr_man_callback
*  Changes       :
*  Returns       : POWER_MGR_STAT_OK, POWER_MGR_STAT_ILLEGAL_PARAM
*
******************************************************************************/
POWER_MGR_RET_STATUS PowerManager_RegisterCallback(POWER_MGR_CLIENT_ID client_id, POWER_MANAGER_CALLBACK pwr_man_callback)
{
    POWER_MGR_RET_STATUS status = POWER_MGR_STAT_NOT_OK;

    /* This check might be revised once the enum required for the power suspend mode is defined. */
    if(client_id < MAX_POWER_MANAGER_CB_COMPONENTS)
    {
        PWR_MGR_REGISTER_CB((client_id), pwr_man_callback);
        status = POWER_MGR_STAT_OK;
    }
    else
    {
        status = POWER_MGR_STAT_INVALID_CLIENT;
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : PowerManager_CoreInternalRegisterCallback
*  Description   : Registers the callbacks from different modules, which are
*                  internal to CORE ONLY.
*
*  Parameters    : core_int_client_id, pwr_man_core_int_callback
*  Returns       : OK, ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS PowerManager_CoreInternalRegisterCallback(POWER_MGR_CORE_INT_CLIENT_ID core_int_client_id,
                                        POWER_MANAGER_CORE_INTERNAL_CALLBACK pwr_man_core_int_callback)
{
    STATUS status = NOT_OK;
    if((core_int_client_id >= POWER_MGR_INTERNAL_UTIL) && (core_int_client_id < POWER_MGR_INTERNAL_INVALID))
    {
        PWR_MGR_CORE_INT_REGISTER_CB(core_int_client_id, pwr_man_core_int_callback);
        status = OK;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return status;
}

/*******************************************************************************
  *
  *  Function Name : PowerMgr_CoreCallback
  *  Description   : Destroys NULL consumer and releases the tuner and demux.
  *                  Internally posts a sync event to dbm to release all
  *                  section filters of the currently used demux.
  *
  *  Parameters    : NONE
  *  Changes       :
  *  Returns       : POWER_MGR_STAT_OK if NULL consumer is present and destroyed the same
  *                : This function only tells DBMAN about NULL consumer
  *                  destruction
  *
  ******************************************************************************/
POWER_MGR_RET_STATUS PowerMgr_CoreCallback(POWER_STATES power_state, POWER_MGR_CLIENT_ID client_id)
{
    POWER_MGR_RET_STATUS              ret_status = POWER_MGR_STAT_OK;
    {
        PowerManager_Invoke_CoreInternalCBs(power_state);
        PWR_MGR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PowerMgr_CoreCallback", \
            "mode %d, ret_status = %d", power_state, ret_status));
    }
    return (ret_status);
}
#endif /* POWER_MGR_SUPPORT */

#ifdef PASSIVE_STANDBY_SUPPORT
 /*******************************************************************************
  *
  *  Function Name : DeterminePowerDeviceConfig
  *  Description   : This function obtains the power device capabilities from SHIM or Driver.
  *
  *  Parameters    : None
  *  Changes       :
  *  Returns       : None
  *
  ******************************************************************************/

 void DeterminePowerDeviceConfig ()
 {
     static HDI_DEVICE_CAPABILITY power_device_capabillities;
     ULONG low_power_standby_support = 0;
     ULONG wakeup_source_caps = 0;
     HDI_STATUS status = NOT_OK;

     CORE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"DeterminePowerDeviceConfig"," :: Entry ::\n"));

     do
     {
         f_power_device_caps.initialised = FALSE;
         f_power_device_caps.wakeup_src_alarm = FALSE;
         f_power_device_caps.low_power_mode = NOT_SUPPORTED;
         f_power_device_caps.max_alarm_duration = 0;

         if( FEATURE_NOT_SUPPORTED ==
             (status = HDIGetDeviceCapability(HDI_DEVICE_POWER, 0, &power_device_capabillities) ) )
         {
             f_power_device_caps.initialised = TRUE;
             f_power_device_caps.low_power_mode = NOT_SUPPORTED;
             break;
         }

         if ( (OK == status) && (power_device_capabillities.version > 0))
         {
             low_power_standby_support = power_device_capabillities.device_info.power_device_info_v1.low_power_standby_supported;

             wakeup_source_caps = power_device_capabillities.device_info.power_device_info_v1.wakeup_sources;

             if( SHUTDOWN_MODE_SUPPORTED & low_power_standby_support )
             {
                 f_power_device_caps.low_power_mode = SHUT_DOWN;
             }
             else if( PASSIVE_STANDBY_MODE_SUPPORTED & low_power_standby_support )
             {
                 f_power_device_caps.low_power_mode = PASSIVE_STANDBY;
             }

             if ( WAKE_UP_SOURCE_ALARM & wakeup_source_caps )
             {
                 f_power_device_caps.wakeup_src_alarm = TRUE;
                 f_power_device_caps.max_alarm_duration = power_device_capabillities.device_info.power_device_info_v1.max_alarm_duration;
             }

             f_power_device_caps.initialised = TRUE;

         }
     }while( FALSE );

     CORE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"DeterminePowerDeviceConfig",
                           "Exit status[%d],initialised[%d], wakeup_src_alarm[%d],low_power_mode[%d], max_alarm_duration[0x%x]",
                           status,f_power_device_caps.initialised, f_power_device_caps.wakeup_src_alarm,f_power_device_caps.low_power_mode,
                           f_power_device_caps.max_alarm_duration));

     return;
 }
#endif /* End of #ifdef PASSIVE_STANDBY_SUPPORT */

 /*********************************************************************
  *
  *  Function Name : CheckSTBOperationModeTimeout
  *  Description   : Checks whether timeout is supported for the
  *					 operating mode or not
  *
  *
  *
  *  Parameters    : OPERATING_MODES mode as input
  *                  ULONG timer in seconds as input
  *  Changes       :
  *  Returns       : OK on success
  *                  NOT_OK on failure
  *                  ILLEGAL_FEATURE if feature is not supported
  *                  ILLEGAL_PARAMETER on NULL pointer passage.
  ********************************************************************/
STATUS CheckSTBOperationModeTimeout(OPERATING_MODES mode, ULONG timer)
{
    STATUS status = OK;

    switch(mode)
    {
        case NORMAL_MODE:
        case STANDBY_MODE:
            break;

#ifdef PASSIVE_STANDBY_SUPPORT
        case SHUTDOWN_MODE:
        case PASSIVE_STANDBY_MODE:
            if(!f_power_device_caps.initialised)
            {
                API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckSTBOperationModeTimeout", "POWER DEVICE CAPABILITIES not read"));
                status = NOT_OK;
                break;
            }

            /* CQ1284749:
                condition 'alarm_duration == 0' is removed
                because of incorrect HDI spec.

                Inside HDI spec, it said 'If alarm_duration is NULL, the driver must return PARAMETER_ERROR'
                However a ULONG param won't be NULL forever, and HDI team has fixed this TYPO
                */

            if ((TRUE == f_power_device_caps.wakeup_src_alarm) &&
             (timer > f_power_device_caps.max_alarm_duration) )
            {
                API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckSTBOperationModeTimeout", "Alarm duration is exceed the maximum limit..."));
                status = ILLEGAL_FEATURE;
                break;
            }

            /*BDH: TODO: Check correct low_power_mode value. Get client config value and compare accordingly */
            if(f_power_device_caps.low_power_mode == NOT_SUPPORTED)
            {
                API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckSTBOperationModeTimeout", "LOW POWER MODE Not Supported"));
                status = ILLEGAL_FEATURE;
            }

            break;
#endif /* PASSIVE_STANDBY_SUPPORT */

        default:
            API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CheckSTBOperationModeTimeout", "Invalid Operating MOde :: mode = %d", mode));
            status = ILLEGAL_PARAMETER;
            break;
    }

	return status;
}

void SettingSTBOpMode(OPERATING_MODES mode, ULONG timer)
{
#ifdef POWER_MGR_SUPPORT /* CQ1282138 */
    POWER_STATES transition_state = NORMAL_TO_STANDBY;

    if (PASSIVE_STANDBY_MODE == mode)
    {
        f_passive_standby_timeout = timer;
        /* Invoke the heart beat task before invoking the power manager callback functions. */
        OSSemPost(f_passive_standby_sem);
    }
    PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SettingSTBOpMode", \
        "PowerManager_Invoke_CBs STARTS at OSTime=%d!! ", OSTimeGet()));

    if (mode != f_power_mode)
    {
        transition_state = GetPowerState(mode);
        PowerManager_Invoke_CBs(transition_state);
        f_power_mode = mode;
    }


    PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APISetSTBOperatingMode", \
        "PowerManager_Invoke_CBs ENDS at OSTime=%d!! ", OSTimeGet()));

#endif /* POWER_MGR_SUPPORT */
}

 /*********************************************************************
  *
  *  Function Name : APISetSTBOperatingMode
  *  Description   : This function puts the STB into the mode requested
  *                  by application. Timer is the wakeup alarm duration for
  *                  SHUT_DOWN_MODE or PASSIVE_STANDBY_MODE.
  *
  *  Parameters    : OPERATING_MODES mode as input
  *                  ULONG timer in seconds as input
  *  Changes       :
  *  Returns       : OK on success
  *                  NOT_OK on failure
  *                  ILLEGAL_FEATURE if feature is not supported
  *                  ILLEGAL_PARAMETER on NULL pointer passage.
  ********************************************************************/

STATUS APISetSTBOperatingMode(OPERATING_MODES mode, ULONG timer)
{
    STATUS status = OK;
    HDI_STATUS hdi_status = NOT_OK;

#ifdef POWER_MGR_SUPPORT
    POWER_STATES transition_state = NORMAL_TO_STANDBY;
#endif /**/

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetSTBOperatingMode", "Called by task=%03lu, Operating Mode - %d", CORE_GET_TASK_ID, mode));


    status = CheckSTBOperationModeTimeout(mode, timer);
    if (OK == status)
    {
#ifdef POWER_MGR_SUPPORT
        transition_state = GetPowerState(mode);
#endif /*POWER_MGR_SUPPORT*/

        SettingSTBOpMode(mode, timer);

        hdi_status = SetSTBOpMode(mode, timer);

#ifdef POWER_MGR_SUPPORT
        /* On wakeup from PSS. Signal HB task and post a new event to app task
           APP task ignores all events posted previous to this event*/
        if ((OK == hdi_status) && (PASSIVE_STANDBY_MODE == mode))
        {
            /* Signal Heartbeat task. */
            if (OS_NO_ERR != OSSemPost(f_passive_standby_sem))
            {
                HDIResetSTB();/*BDH: Is it required? */
            }

            /* Post event EV_WAKE_UP_FROM_SUSPEND to APPTask */
             status = OSQEasyPost(NULL, 0, APP_EV_QUEUE,
                        OSGetTaskID(), APP_TASK, EV_WAKE_UP_FROM_SUSPEND);
        }


        /* On moving to NORMAL_MODE or STANDBY_MODE mode from PASSIVE_STANDBY_MODE.
           Shim will pends on driver_sync_sem. Core has to do sempost to signal Shim
           to start posting device related notification. */
        if ((OK == hdi_status) && ((transition_state == SUSPEND_TO_NORMAL) ||
            (transition_state == SUSPEND_TO_STANDBY)))
        {
            OSSemPost(driver_sync_sem);
        }
#endif
        API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APISetSTBOperatingMode", "hdi status - %d", hdi_status ));

        status = ConvertHDIAPIStatus(STAT_DRIVE, hdi_status );
    }

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetSTBOperatingMode", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}

#ifdef POWER_MGR_SUPPORT /* CQ1282138 */
static void PowerManager_Invoke_CBs(POWER_STATES power_state)
{
    POWER_MGR_RET_STATUS status = POWER_MGR_STAT_OK;
    SHORT client_id = 0;

    PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PowerManager_Invoke_CBs", \
        "Invoking CBS for state ", power_state ));

    switch(power_state)
    {
        case STANDBY_TO_SHUTDOWN:
        case STANDBY_TO_SUSPEND:

            /* Synchronous callbacks to all components to be made for all the operating modes. */
            for(client_id = MAX_POWER_MANAGER_CB_COMPONENTS -1; client_id >= 0; client_id--)
            {
                if (NULL != f_arr_pwr_mgr_cb_reg[client_id])
                {
                    PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PowerManager_Invoke_CBs", \
                        "Invoking ", client_id ));

                    status = f_arr_pwr_mgr_cb_reg[client_id](power_state, client_id);
                    if(POWER_MGR_STAT_OK != status)
                    {
                        PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PowerManager_Invoke_CBs", \
                            "Callback for index %d returns ERROR for mode %d!! ", client_id, power_state ));
                    }
                }
                else
                {
                    PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PowerManager_Invoke_CBs", \
                        "Callback for client ID %d is NULL. Hence, not invoked !! ", client_id ));
                }
            }
        break;

        default :
            /* Synchronous callbacks to all components to be made for all the operating modes. */
            for(client_id = 0; client_id < MAX_POWER_MANAGER_CB_COMPONENTS; client_id++)
            {
                if (NULL != f_arr_pwr_mgr_cb_reg[client_id])
                {
                    PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PowerManager_Invoke_CBs", \
                        "Invoking ", client_id ));
                    status = f_arr_pwr_mgr_cb_reg[client_id](power_state, client_id);
                    if(POWER_MGR_STAT_OK != status)
                    {
                        PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PowerManager_Invoke_CBs", \
                            "Callback for index %d returns ERROR for mode %d!! ", client_id, power_state ));
                    }
                }
                else
                {
                    PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PowerManager_Invoke_CBs", \
                        "Callback for client ID %d is NULL. Hence, not invoked !! ", client_id ));
                }
            }
        break;
    }

}

static void PowerManager_Invoke_CoreInternalCBs(POWER_STATES power_state)
{
    STATUS status = OK;
    SHORT indx = 0;

    /* Synchronous callbacks to all components to be made for all the operating modes. */
    for(indx = 0; indx < (SHORT)POWER_MGR_INTERNAL_INVALID; indx++)
    {
        if(NULL != f_arr_pwr_mgr_core_internal_cb_reg[indx])
        {
            status = f_arr_pwr_mgr_core_internal_cb_reg[indx](power_state);
            if(OK != status)
            {
                PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PowerManager_Invoke_CoreInternalCBs", \
                    "Callback for index %d returns ERROR for mode %d!! ", indx, power_state ));
            }
        }
        else
        {
            PWR_MGR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PowerManager_Invoke_CoreInternalCBs", \
                "Callback for index %d is NULL. Hence, not invoked !! ", indx ));
        }
    }
}

static POWER_STATES GetPowerState(OPERATING_MODES mode)
{
    POWER_STATES power_state;
    /** Implement state machine */
    switch(mode)
    {
        case NORMAL_MODE:
            if (STANDBY_MODE == f_power_mode)
            {
                power_state = STANDBY_TO_NORMAL;
            }
            else if (SHUTDOWN_MODE == f_power_mode)
            {
                power_state = SHUTDOWN_TO_NORMAL;
            }
            else if (PASSIVE_STANDBY_MODE == f_power_mode)
            {
                power_state = SUSPEND_TO_NORMAL;
            }

            break;
        case STANDBY_MODE:
            if (NORMAL_MODE == f_power_mode)
            {
                power_state = NORMAL_TO_STANDBY;
            }
            else if (SHUTDOWN_MODE == f_power_mode)
            {
                power_state = SHUTDOWN_TO_STANDBY;
            }
            else if(PASSIVE_STANDBY_MODE == f_power_mode)
            {
                power_state = SUSPEND_TO_STANDBY;
            }
            break;
        case SHUTDOWN_MODE:
            if (STANDBY_MODE == f_power_mode)
            {
                power_state = STANDBY_TO_SHUTDOWN;
            }
            break;
        case PASSIVE_STANDBY_MODE:
            if (STANDBY_MODE == f_power_mode)
            {
                power_state = STANDBY_TO_SUSPEND;
            }
            break;
    }

    return power_state;
}
#endif /* POWER_MGR_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : STBOpMode_HandleHDTVHdcp
 *  Description   : Sets/ resets the hdcp_enabled bit of hdmi port in svm.
 *
 *  Parameters    : is_enable - decides hdcp_enabled to be set to true/ false.
 *  Changes       :
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
static STATUS STBOpMode_HandleHDTVHdcp(BOOLEAN is_enable)
{
    SVM_PL_HDTV_HDCP_STATUS pl_hdtv_hdcp = {FALSE};
    STATUS status = NOT_OK;

    pl_hdtv_hdcp.is_enable = is_enable;
    if (OSQEasyPost(&pl_hdtv_hdcp,
                sizeof(SVM_PL_HDTV_HDCP_STATUS),
                SVM_EV_QUEUE,
                APP_TASK,
                SVM_TASK,
                SVM_EV_HANDLE_HDTV_HDCP_ENABLE_FLAG) == OK)
    {
         status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SetSTBOpMode
 *  Description   : Places STB in either NORMAL or STANDBY or SHUTDOWN or PASSIVE
 *                  mode and informs verifier of change
 *
 *  Parameters    : OPERATING_MODES standby, ULONG alarm_duration
 *  Changes       :
 *  Returns       : OK, NOT_OK, PARAMETER_ERROR, HARDWARE_RESTRICTION
 *
 ******************************************************************************/

STATUS SetSTBOpMode (OPERATING_MODES mode, ULONG alarm_duration)
{
    SD_ANALOG_OUTPUT_CAPABILITY *sd_analog_output_caps = {NULL};

    HDI_STATUS      status = NOT_OK;
    DLD_PL_NEW_STANDBY_MODE dld_new_standby;
    ULONG ret_ev = 0;
    DLD_PL_SYNC_RETURN sync_ret_pl = {0};
    OS_STATUS post_status = OS_FAILURE;

#ifdef PASSIVE_STANDBY_SUPPORT
    POWER_DEVICE_CONFIG low_power_mode_config = {0};
#endif

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SetSTBOpMode", " :: Entry :: mode = %d, alarm_duration = %ul\n", mode, alarm_duration));

    if( (mode != SHUTDOWN_MODE) && (mode != PASSIVE_STANDBY_MODE) )
    {
        if ((status = HDISetOperatingMode(mode)) == OK)
        {
            f_operating_mode = mode; /* Set standby_mode global to reflect STB state */
            API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetSTBOpMode", " :: f_operating_mode - %d", f_operating_mode));

#ifdef  ENABLE_MEDIA_GATEWAY_CLIENT
            /*notify stb operating mode to HNSM client*/
            HNSMC_SetSTBOpMode(mode);
#endif
            /*If this is a FDLD box*/
            if (ForegroundDownloadMode())
            {
                /*Set payload*/
                dld_new_standby.mode = f_operating_mode;

                /* Notify FDLD support task that box mode changed */
                 post_status = OSQEasyPostSyncTimeout((void *)&dld_new_standby,
                                                               sizeof(DLD_PL_NEW_STANDBY_MODE),
                                                               DLD_EV_QUEUE,
                                                               SVM_TASK,
                                                               DLD_TASK,
                                                               DLD_EV_NEW_STANDBY_MODE,
                                                               &ret_ev,
                                                               &sync_ret_pl,
                                                               sizeof(sync_ret_pl),
                                                               OS_NO_TIMEOUT);

                /* CQ1459580: Made DLD_EV_NEW_STANDBY_MODE event posting to DLD_TASK as Sync with infinite Timeout */
                if( (OK != sync_ret_pl.status) || (OS_NO_ERR != post_status) )
                {
                    API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetSTBOpMode", \
                                "return payload status = %d post_status: %d", sync_ret_pl.status, post_status));
                }
            }
        }
        else
        {
            API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetSTBOpMode", \
                    "HDISetOperatingMode() fails for :: f_operating_mode - %d  ", mode));
        }
    }

    /* For box not supporting VCR interface,
     *  HDISetAVRoutingMode() and HDISetScartPin8() returns FEATURE_NOT_SUPPORTED.*/
    /* ULive01709387: Don't check the return status of HDISetAVRoutingMode(),
       HDISetScartPin8() and HDIActivateFrontPanelLED(). If project is not
       supporting scart feature or front pannel stand by led is not configured
       (which are not mandatory for all projects) then status will not be OK */
    switch(mode)
    {
        case NORMAL_MODE:
        {
            if(IsAnalogOutputCapsSet() == TRUE)
            {
                sd_analog_output_caps = GetSDAnalogOutputCapabilities();
                if(sd_analog_output_caps->RF_OUT & AV_BOTH_MODES_SUPPORTED)
                {
                    HDISetAVRoutingMode(AV_SOURCE_MODE, AV_BOTH_MODES);
                }
                else if(sd_analog_output_caps->RF_OUT & AV_SOURCE_MODE_SUPPORTED)
                {
                    HDISetAVRoutingMode(AV_SOURCE_MODE, AV_SOURCE_MODE);
                }
                else
                {
                    HDISetAVRoutingMode(AV_SOURCE_MODE, AV_LOOPTHROUGH_MODE);
                }
            }
            else
            {
                /* stop av routing and take conrol of the video */
                HDISetAVRoutingMode(AV_SOURCE_MODE, AV_SOURCE_MODE);
            }
            /* set the scart pin8 back to the correct values */
            HDISetScartPin8 (PIN_8_INACTIVE, GetTvScartPin8Level());
            /* HDISetAudioMute(FALSE); normal operating mode should restore audio */
            HDIActivateFrontPanelLED(STANDBY_LED, FALSE);
#if !defined(ENABLE_CONTENT_STREAMING) && !defined(ENABLE_SYNC_AND_GO) && !defined(ENABLE_MEDIA_GATEWAY) && !defined(ENABLE_PVR_WITH_DRM)
            /* inform the verifier */
            CA_SetOperatingMode(NORMAL_MODE);
#endif /* !defined(ENABLE_CONTENT_STREAMING) && !defined(ENABLE_SYNC_AND_GO) && !defined(ENABLE_MEDIA_GATEWAY) */
            /* Set video encoder chip */
            /* HDI should maintain video output standard, following call not needed */
            /* HDISetVideoStandard(GetOffStandbyVidStd());*/
        }
        break;

        case STANDBY_MODE:
        {
            /* Reset the hdcp_enabled flag of hdmi port when stb goes to standby. */
            STBOpMode_HandleHDTVHdcp(FALSE);

            HDISetScartPin8 (PIN_8_INACTIVE, PIN_8_INACTIVE);
            HDISetAVRoutingMode(AV_LOOPTHROUGH_MODE, AV_LOOPTHROUGH_MODE);
#ifdef FP_LED_BREATH_SUPPORT
            /* On bootp, If system is in standby mode, trigger to stop the powerup FP LED breathing */
            APISetFrontPanelBreathIndicator(INDICATOR_POWERUP, FALSE);
#endif /* FP_LED_BREATH_SUPPORT */
            /* HDISetAudioMute(TRUE); standby operating mode should mute audio */
            HDIActivateFrontPanelLED(STANDBY_LED, TRUE);
#if !defined(ENABLE_CONTENT_STREAMING) && !defined(ENABLE_SYNC_AND_GO) && !defined(ENABLE_MEDIA_GATEWAY) && !defined(ENABLE_PVR_WITH_DRM)
            CA_SetOperatingMode(STANDBY_MODE); /* inform the verifier */
#endif /* !defined(ENABLE_CONTENT_STREAMING) && !defined(ENABLE_SYNC_AND_GO) && !defined(ENABLE_MEDIA_GATEWAY) */
        }
        break;

        case SHUTDOWN_MODE:
        {

#ifdef PASSIVE_STANDBY_SUPPORT
            status = SetLowPowerMode(&low_power_mode_config, alarm_duration, mode);
#else

            /* Verifier cannot distinguish between STANDBY_MODE and SHUTDOWN_MODE */
            /* It is to react in an identical fashion to both modes of operation  */
            /*There is no SHUTDOWN_MOD?E for boxes that doesnt support Passive Stand-by.
            But the previous internal function (setstandby) was informing verifier for
            Shutdown mode. To maintain backward compatibilit?y, this function is called.*/
#if !defined(ENABLE_CONTENT_STREAMING) && !defined(ENABLE_SYNC_AND_GO) && !defined(ENABLE_MEDIA_GATEWAY) && !defined(ENABLE_PVR_WITH_DRM)
            CA_SetOperatingMode(STANDBY_MODE); /* inform the verifier */
#endif /* !defined(ENABLE_CONTENT_STREAMING) && !defined(ENABLE_SYNC_AND_GO) && !defined(ENABLE_MEDIA_GATEWAY) */
            status = FEATURE_NOT_SUPPORTED;
#endif /* End of #ifdef PASSIVE_STANDBY_SUPPORT */

        }
        break;

        case PASSIVE_STANDBY_MODE:
        {
#ifdef PASSIVE_STANDBY_SUPPORT
            status = SetLowPowerMode(&low_power_mode_config, alarm_duration, mode);
#else
#if !defined(ENABLE_CONTENT_STREAMING) && !defined(ENABLE_SYNC_AND_GO) && !defined(ENABLE_MEDIA_GATEWAY) && !defined(ENABLE_PVR_WITH_DRM)
            CA_SetOperatingMode((OPERATING_MODES)1); /* inform the verifier */ /* 1 is used bcos function accepts either 1 or 0 */
#endif /* !defined(ENABLE_CONTENT_STREAMING) && !defined(ENABLE_SYNC_AND_GO) && !defined(ENABLE_MEDIA_GATEWAY) */
            status = FEATURE_NOT_SUPPORTED;
#endif /* End of #ifdef PASSIVE_STANDBY_SUPPORT */

        }
        break;

        default:
        break;
    }

    /*BDH: TODO: This function call should be made before HDI call */
    (void)AMSMGR_StandbyModeChanged(mode);

#ifdef FEATURE_ANALYTICS_LOGGER
    NotifyStandbyModeChange(mode);
#endif

#ifdef ENABLE_VC_SUPPORT
    Vc_NotifyStandbyModeChange(mode);
#endif

    API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SetSTBOpMode", "-Exit- status = 0x%X\n", status));
    return (status);
}

#ifdef PASSIVE_STANDBY_SUPPORT
static HDI_STATUS SetLowPowerMode(POWER_DEVICE_CONFIG *p_low_power_mode_config, ULONG alarm_duration, OPERATING_MODES operate_mode)
{
    HDI_STATUS      hdi_ret_status = NOT_OK;

    if (TRUE == f_power_device_caps.wakeup_src_alarm)
    {
        p_low_power_mode_config->parameter_mask = POWER_DEVICE_CONFIG_ALARM ;
        p_low_power_mode_config->alarm_duration = alarm_duration;

        hdi_ret_status = HDIConfigurePowerDevice( p_low_power_mode_config );
    }
    else
    {
    hdi_ret_status = OK;
    }

    if (OK == hdi_ret_status)
    {
        /* This call does not return on successful entry to passive standby off (i.e.shutdown). */
        /* In case of Passive Standby Suspend(PSS) this is a blocking call and returns
           only on wakeup cause expiry */
        hdi_ret_status = HDISetOperatingMode(operate_mode);

        if(OK == hdi_ret_status)
        {
            f_operating_mode = operate_mode;
        }
        else
        {
            API_SERVMON_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SetLowPowerMode", \
                    "HDISetOperatingMode() fails for :: operate_mode - %d  ", operate_mode));
        }
    }
    else
    {
        API_SERVMON_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"SetLowPowerMode", \
            "HDIConfigurePowerDevice() fails %d for ::operate_mode - %d. STB did not enter requested mode too!",
                    hdi_ret_status, operate_mode));
    }

    return hdi_ret_status;
}
#endif

/*******************************************************************************
*
*  Function Name : APIGetSTBOperatingMode
*  Description   : This function returns the current operating mode of the STB.
*
*  Parameters    : OPERATING_MODES *mode as input
*  Changes       : *mode is updated with the current operating mode of the STB.
*  Returns       : OK on success
*                  ILLEGAL_PARAMETER on NULL input pointer
*
******************************************************************************/
 STATUS APIGetSTBOperatingMode (OPERATING_MODES *mode)
 {
     STATUS status;

     API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetSTBOperatingMode", "Called by task=%03lu", CORE_GET_TASK_ID));

     if (mode == NULL)
     {
         status = ILLEGAL_PARAMETER;
     }
     else
     {
         status = GetSTBOpMode(mode);
     }

     API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetSTBOperatingMode", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

     return(status);
 }

/*******************************************************************************
*
*  Function Name : GetSTBOpMode
*  Description   : Gives the STB operating mode.
*
*  Parameters    : pointer to the OPERATING_MODES.
*  Changes       :
*  Returns       : OK.
*
******************************************************************************/
STATUS GetSTBOpMode(OPERATING_MODES *mode)
{
    *mode = f_operating_mode;
    API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSTBOpMode", ":: f_operating_mode - %d", f_operating_mode));
    return OK;
}

 /*********************************************************************
  *
  *  Function Name : APIGetSTBWakeupCause
  *  Description   : This function returns the wake-up cause of STB
  *                  when returned from SHUT_DOWN mode or PASSIVE_STANDBY_MODE
  *  Parameters    : WAKEUP_CAUSES *wake_up_cause
  *  Changes       : Update the wake_up_cause pointer.
  *  Returns       : OK on success
  *                  NOT_OK on failure
  *                  ILLEGAL_FEATURE if feature is not supported
  *                  ILLEGAL_PARAMETER on NULL pointer passage.
  ********************************************************************/

 STATUS APIGetSTBWakeupCause(WAKEUP_CAUSES *wake_up_cause)
 {

     STATUS status = ILLEGAL_FEATURE;
#ifdef PASSIVE_STANDBY_SUPPORT

    API_SERVMON_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetSTBWakeupCause", "Called by task=%03lu", CORE_GET_TASK_ID));

    do
    {
        if( wake_up_cause == NULL )
        {
            API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetSTBWakeupCause", "NULL POINTER passed"));
            status = ILLEGAL_PARAMETER;
            break;
        }

        if( !f_power_device_caps.initialised )
        {
            API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetSTBWakeupCause", "POWER DEVICE CAPABILITIES not read"));
            status = NOT_OK;
            break;
        }

        if( ( f_power_device_caps.low_power_mode != SHUT_DOWN ) && ( f_power_device_caps.low_power_mode != PASSIVE_STANDBY ) )
        {
            API_SERVMON_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIGetSTBWakeupCause", "Wakeup Support is only for SHUTDOWN_MODE or PASSIVE_STANDBY_MODE "));
            status = ILLEGAL_FEATURE;
            break;
        }

        status = ConvertHDIAPIStatus(STAT_DRIVE, GetSTBWakeupCause(wake_up_cause));

    }while( FALSE );

     API_SERVMON_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetSTBWakeupCause", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

#endif  /* End of #ifdef PASSIVE_STANDBY_SUPPORT */

     return (status);
 }

#ifdef PASSIVE_STANDBY_SUPPORT
 static STATUS GetSTBWakeupCause(WAKEUP_CAUSES *wake_up_cause)
 {
     HDI_STATUS status = NOT_OK;
     ULONG wakeup_source = 0;

     CORE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetSTBWakeupCause", "-Entry-\n"));

     status = HDIGetWakeupSource( &wakeup_source );

     CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSTBWakeupCause", ":: HDIGetWakeupSource :: status = %d :: wakeup_source = 0x%x", status, wakeup_source));

     if( status == OK )
     {
         switch( wakeup_source & 0xFFFFFFFF )
         {
             case WAKE_UP_SOURCE_POWER_ON:
                 *wake_up_cause = WAKEUP_CAUSE_POWER_ON;
                 break;

             case WAKE_UP_SOURCE_IR:
                 *wake_up_cause = WAKEUP_CAUSE_IR;
                 break;

             case WAKE_UP_SOURCE_FP:
                 *wake_up_cause = WAKEUP_CAUSE_FP;
                 break;

             case WAKE_UP_SOURCE_ALARM:
                 *wake_up_cause = WAKEUP_CAUSE_ALARM;
                 break;

             default:
                 break;
         }
     }

     CORE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetSTBWakeupCause", "-Exit- status = %d\n", status));
     return status;
 }
#endif

void RegisterSocketCbWithPowerMgr(void)
{
#if defined(CDI) && defined(IP_STACK_USED) && defined(POWER_MGR_SUPPORT)
    if (OK != PowerManager_CoreInternalRegisterCallback(POWER_MGR_INTERNAL_SOCKET_CB, SocketCallbackPipesTerminatePowerMgrCB))
    {
        PWR_MGR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RegisterSocketCbWithPowerMgr", \
                                    "- Estatus NOT OK !!!!"));
    }
#endif
}

#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
*
*  Function Name : PowerManagerTask
*  Description   : heart beat task to check the power manager state change handling
*
*  Parameters    : .
*  Changes       :
*  Returns       : OK.
*
******************************************************************************/
void PowerManagerTask(void *pdata)
{
    UBYTE err = OS_NO_ERR;
    STATUS status = OK;
    HDI_STATUS hdi_status = NOT_OK;
    USHORT timeout = OS_NO_TIMEOUT;

    OSSemPend (task_sync_sem, 0,  &err);

    /*
     * POWER MANAGER HEART BEAT
     * ========================
     *
     * This task checks whether the STB is going in to passive standby suspend state
     * properly/ coming out of passive standby suspend state properly.
     * any failure in the above STB is rebooted by the Heart beat task.
     * Following varaibles are used in heart beat working.
     * 1. f_passive_standby_sem
     * 2. f_heart_beat_state
     *
     * I. On creation:
     *  1. f_heart_beat_state is set to HEART_BEAT_STATE_IDLE
     *  2. PowerManagerTask is set to wait on f_passive_standby_sem with no timeout
     *
     * II. On going into PASSIVE STANDBY SUSPEND/ coming out of PASSIVE STANDBY SUSPEND
     * f_passive_standby_sem is signaled.
     *
     * III. whenever f_passive_standby_sem is signaled
     *  PowerManagerTask acts based on f_heart_beat_state and determines the
     *  next heart beat state STB have to move. And it decides the time with in which
     *  the state change has to happen. Any failure in this PowerManagerTask reboots the box.
     *
     * IV. PowerManagerTask uses the f_passive_standby_sem to keep the time for STB
     * power state change.
     *  PowerManagerTask waits on the f_passive_standby_sem with a time out value.
     *  whenever the wait times out. based on the current f_heart_beat_state it takes decision.
     *
     * STATE CHANGE
     * 1. HEART_BEAT_STATE_IDLE  ----- on entering suspend mode ---- HEART_BEAT_STATE_AWAITING_SUSPEND
     * 2. HEART_BEAT_STATE_AWAITING_SUSPEND -- on exiting from suspend  --- HEART_BEAT_STATE_AWAITING_ACTIVE
     * 3. HEART_BEAT_STATE_AWAITING_ACTIVE -- on entering in to normal/standby ---- HEART_BEAT_STATE_IDLE
     */


    if (f_passive_standby_sem == NULL)
    {
        f_passive_standby_sem = OSSemCreate(0);
    }

    OSSemPost(task_sync_sem);

    for (;;)
    {
        OSSemPend(f_passive_standby_sem, timeout, &err);

        if (err == OS_NO_ERR)
        {
            /* f_passive_standby_sem is signaled. Take neccessary action */
            switch (f_heart_beat_state)
            {
                case HEART_BEAT_STATE_AWAITING_ACTIVE:
                /*
                 * Just came out of passive standby suspend and waiting for the STB state to become NORMAL/STANDBY MODE.
                 * But Application is trying to enter passive standby suspend mode again.
                 */
                 /* follow the HEART_BEAT_STATE_IDLE state */
                case HEART_BEAT_STATE_IDLE:
                    /* STB is expected to enter into passive standby suspend state. */
                    timeout = POWER_MANAGER_CBs_TIMEOUT;
                    f_heart_beat_state = HEART_BEAT_STATE_AWAITING_SUSPEND;
                    PWR_MGR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PowerManagerTask", "Heart Beat IDLE/AWAITING ACTIVE to AWAITING SUSPEND State @%u", OSTimeGet()));
                    break;

                case HEART_BEAT_STATE_AWAITING_SUSPEND:
                    /* STB is coming out of passive standby suspend. Expected to enter active state. */
                    timeout = POWER_MANAGER_CBs_TIMEOUT;
                    f_heart_beat_state = HEART_BEAT_STATE_AWAITING_ACTIVE;
                    PWR_MGR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PowerManagerTask", "Heart Beat SUSPEND to AWATING ACTIVE State @%u", OSTimeGet()));
                    break;
            }
        }
        else
        {
            /* Expected time out happened. Take appropriate decision */
            switch (f_heart_beat_state)
            {
                case HEART_BEAT_STATE_AWAITING_SUSPEND:
                    /* Expected STB state is to be passive standby suspend. otherwise there is some problem */
                    if (PASSIVE_STANDBY_MODE != f_power_mode)
                    {
                        /* STB hung in suspend operation. Move to shutdown mode.
                           This call will not return */
                        hdi_status = SetSTBOpMode(SHUTDOWN_MODE, f_passive_standby_timeout);
                        if (hdi_status != OK)
                        {
                            HDIResetSTB(); /* Failure in SHUT DOWN. Reboot the STB */
                        }
                        PWR_MGR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PowerManagerTask", "hdi status - %d", hdi_status));
                    }
                    else
                    {
                        /*
                         * EDGE CASE.
                         * =========
                         * Box is entered into suspend mode. And Wait timeout also happened.
                         * this can happen only when box entered into passive standby suspend
                         * and came out of passive standby and before middleware asks
                         * for the state change heart beat request.
                         * So wait for the middleware to ask for the state change.
                         */
                        timeout = OS_NO_TIMEOUT;
                        PWR_MGR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PowerManagerTask", "Heart Beat SUSPEND Timed out @%u", OSTimeGet()));
                    }
                    break;

                case HEART_BEAT_STATE_AWAITING_ACTIVE:
                    /* Expected STB state is to be NORMAL/STANDBY Mode. otherwise there is some problem */
                    if ((NORMAL_MODE == f_power_mode) || (STANDBY_MODE == f_power_mode))
                    {
                        f_heart_beat_state = HEART_BEAT_STATE_IDLE;
                        timeout = OS_NO_TIMEOUT;
                        PWR_MGR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PowerManagerTask", "Heart Beat AWAITING ACTIVE to IDLE State @%u", OSTimeGet()));
                    }
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PowerManagerTask",
                                "PowerManager_Invoke_CBs timout at OSTime=%d!!\n", OSTimeGet()));
                        HDIResetSTB(); /* Hang in resume operation. Reboot the STB */
                    }
                    break;

                case HEART_BEAT_STATE_IDLE:
                    /* This Should Not Come At all.*/
                    CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "PowerManagerTask",
                            "FATAL! Heart Beat timed out in Idle Mode. Unexpected."));
                    timeout = OS_NO_TIMEOUT;
                    break;
            }
        }
    }
}
#endif


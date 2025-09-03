/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_power.c
*  Author              :
*  Originated          :
*
*  Description         :  Power device module. Initializes, configures power device
*                         Use -> Needed to wake the STB from passive standby
******************************************************************************/


/*CQ=>ULive00621527 - SHIM 2.0:: Feature diversity changes to be implemented in main stream*/
/*CQ=>ULive00758287 - Removal of warnings from SHIM2.0 - v1.66 */
/*CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81 */
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/*CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63 */
/*CQ=>ULive01265647 - SHIM Power management via power helper support v2.73*/
/*CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82 */
/*CQ=>ULive01283782 - SHIM 2.0 changes to support Power Management Feature - v2.94, v2.96_CI_224 */
/*CQ=>ULive01292067 - Changes for Passive Standby [LED color issue and calling of CDI_Shut function] - vCI_229 */
/*CQ=> ULive01473263 - Passive Standby cannot be set from Active Standby as per helpers call sequence CI_268*/
/*CQ=>ULive01479280 -Closure of HDMI device before going to passive standby. CI_279 */
/*CQ=>ULive00310515 : MSCQ310515: PowerHelper Enable Timer function with wrong duration. CI_283*/
/*CQ=>ULive00310515 - Avoid the setting of power state to already set value(ex:power state Active to Active) CI_391*/
/*CQ=> ULive01942310 - Passive standby off is not working CI_440 */
/* CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_504 (to avoid the compilation error)*/
/*CQ=>ULive02380547 - CLONE of 1747241: [SHIM]Power management Passive standby suspend support*/
/*CQ=>CSCux64717 - [VIASAT]: Need to glow RED LED while the box is entering passive standby*/

#include "shim_usrio_priv.h"
#include "swconfig.h"
#include "shim_power.h"
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
#include "nds/xpower.h"
#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT */
#include "shim_init.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(POWER_SHIM)
XDEBUG_DEFINE_FILE("shim_power.c", POWER_SHIM)
static const char *shim_ver = "POWER_SHIM 2.0";
SHIM_XDebugLog(power,POWER_SHIM)
#endif

#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
#ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
SHIM_POWER_DEVICE gPowerDevice[MAX_POWER_DEVICES];

static HDI_STATUS SHIMPowerDataInit(DEVICE_NO deviceNo);
static HDI_STATUS SHIMSetupPowerDevice(DEVICE_NO deviceNo);
static HDI_STATUS SHIMConvertWakeUpCause_CDI_to_HDI(uint32_t cdi_wake_up_cause,ULONG  *hdi_wake_up_source );
static HDI_STATUS SHIMGETWakeUpCause(DEVICE_NO deviceNo , uint32_t  *cdi_wakeup_cause);
static HDI_STATUS SHIMSetWakeUpAlarm(DEVICE_NO deviceNo,ULONG alarm_duration);
#endif/*!SHIM_CONFIG_POWER_HELPER_SUPPORT*/
#endif

/* This variable is used only to block the set power state call to driver on coming out of suspend mode. */
static BOOLEAN f_coming_out_of_suspend_mode = FALSE;

HDI_STATUS SHIMPower_ControlOutputs( OPERATING_MODES operatingmode );

#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
HDI_STATUS SHIMPowerGetCapability(HDI_DEVICE_CAPABILITY *capability_p);

extern OPERATING_MODES f_operatingMode;
static OPERATING_MODES f_CDIpowermode = NORMAL_MODE;

SHIM_POWER_MANAGER  gPowerManager = { .power_manager_state = SHIM_POWER_MANAGER_TERMINATED,
                                                     .power_capabilities = { 0 },
                                                     .power_contr_devices = {{ 0,0 },{ 0,0 },{ 0,0 },{ 0,0 }},
                                                     .psemp_powercontrol = NULL };
static ULONG f_Alarm_duration;

#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT */
extern BOOLEAN IsBoxWakupFromPstandbySuspend;

#ifdef SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED
extern HDI_STATUS SHIMCloseTemperatureSensorDevice(void);
#endif/*SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED*/
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
extern HDI_STATUS SHIM_DevicesReOpen  (void );
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/

extern HDI_STATUS AOSetOpMode(OPERATING_MODES mode);
extern HDI_STATUS VOSetOpMode(OPERATING_MODES mode);

#ifdef SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT
extern void CDI_Shut(void);
#endif

#ifdef SHIM_HDMI_SUPPORT
extern HDI_STATUS SHIMCloseHDMIDevice(void);
#endif

#ifdef AUDIO_MIXER_SUPPORTED
extern HDI_STATUS SHIMCloseAudioMixerDevice(void);
#endif

#ifdef SHIM_CONFIG_NUM_SCART_DEVICES
extern HDI_STATUS SHIMCloseScartDevice(void);
#endif

extern HDI_STATUS SHIMCloseVideoDecoderDevice(void);
extern HDI_STATUS SHIMCloseAudioDecoderDevice(void);

#ifdef PCM_PLAYER
extern HDI_STATUS SHIMClosePCMPlayerDevice(void);
#endif
#if defined(PSTN_MODEM_SUPPORT)
extern HDI_STATUS SHIMCloseModemDevice(void);
#endif

#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
extern HDI_STATUS SHIMCloseTunerDevice(void);
#endif

#ifdef SAT_FRONTEND_SUPPORTED
extern HDI_STATUS SHIMCloseLNBDevice(void);
#endif

#ifdef USR_IO_IR_SUPPORTED
extern SHIM_USERIO_IR_DEVICE gRemote;
#endif

#ifdef USR_IO_RF_REMOTE_SUPPORTED
extern HDI_STATUS CloseRFDevice(void);
#endif

#ifdef USR_IO_FP_KEYS_SUPPORTED
extern SHIM_USERIO_FP_DEVICE gFrontPanel;
#endif

extern HDI_STATUS VOExit(void);

#ifdef USR_IO_FP_LED_SUPPORTED
extern HDI_STATUS CloseLEDDevice(void);
#endif


#ifdef USR_IO_IR_SUPPORTED
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
extern HDI_STATUS SHIM_USERIO_WriteFifo (char acUserio_Fifo_buf[]);
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
extern HDI_STATUS CloseIRDevice(UBYTE remote);

#endif

#ifdef SHIM_CONFIG_USR_IO_SSD_SUPPORT

extern HDI_STATUS CloseSevenSegmentDevice(void);

#endif

#ifdef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT

extern HDI_STATUS SHIMCloseTextDisplayDevice(void);

#endif
#ifdef SHIM_CONFIG_USR_IO_SWITCH_SUPPORT
extern HDI_STATUS CloseSwitchDevice(void);
#endif

#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)|| defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)

extern void OSW_pnp_close( void);

#endif

extern HDI_STATUS CloseNVRAMDevice(void);

extern HDI_STATUS SHIMCloseVersionInfoDevice(void);

extern HDI_STATUS SHIMCloseSPDIFDevice(void);

extern HDI_STATUS SHIMCloseResetControlDevice(void);

#ifdef SHIM_ENABLE_BSLCOMM_DEVICE_SUPPORT
extern HDI_STATUS BslcommTerm(void);
#endif

#ifdef USR_IO_FP_KEYS_SUPPORTED

extern HDI_STATUS SHIMCloseFPInputDevice(void);

#endif

extern HDI_STATUS SHIMCloseClocksyncDevice(void);

/* Table of SetOperatingMode functions */
SetOpModeFunc_t setOpModeFuncTable[] =
{
    AOSetOpMode,
    VOSetOpMode,
    NULL
};

HDI_STATUS PowerDevInit(void);

#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
OS_EVENT *power_sem=NULL;/*to close the HDMI device once the poll wakes up*/
static HDI_STATUS SHIMPowerSetWakeUpAlarm(ULONG alarm_duration);
HDI_STATUS PowerManagerTerm (void );
HDI_STATUS PowerManagerInit ( void );
static HDI_STATUS SHIMPowerGETWakeUpCause(uint32_t  *cdi_wakeup_cause );
extern HDI_STATUS SHIMPowerSetStandbyMode(int standby_mode);
static HDI_STATUS SHIMPowerConvertWakeUpCause_CDI_to_HDI(uint32_t cdi_wake_up_cause,ULONG  *hdi_wake_up_source );
#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT */


#ifdef SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT

/******************************************************************************
 * Function    :  SHIMHandleCDIDevices
 * Description :
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  POWER_MGR_STAT_OK on Success
 *
 ******************************************************************************/

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
POWER_MGR_RET_STATUS SHIMHandleCDIDevices(POWER_STATES power_states, POWER_MGR_CLIENT_ID client_id)
{
    HDI_STATUS HDIStatus = OK;

    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_ENTRY," Mode = %d", power_states);
    switch(power_states)
    {
        case SUSPEND_TO_STANDBY:
        case SUSPEND_TO_NORMAL:
        {
            if(IsBoxWakupFromPstandbySuspend)
            {
                HDIStatus = SHIM_DevicesReOpen();

                if(OK == HDIStatus)
                {
                    IsBoxWakupFromPstandbySuspend = FALSE;
                    f_coming_out_of_suspend_mode = TRUE;
                }

                POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"Wakup from passive standby mode");
            }
            else
            {
                POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"Normal mode");
            }
        }
        break;

        case STANDBY_TO_SHUTDOWN:
        case STANDBY_TO_SUSPEND:
        {
            SHIMCLOSECDIDevices(power_states, client_id);
        }
        break;

        default:
        {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"default do nothing");
        }
        break;
    }
    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"Returning OK");
    return POWER_MGR_STAT_OK;
}
#else
POWER_MGR_RET_STATUS SHIMHandleCDIDevices(POWER_STATES power_states, POWER_MGR_CLIENT_ID client_id)
{
    /* As discussed with team, for now just handling closing of devices. To be revisited later */
    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_ENTRY," Mode = %d", power_states);

    SHIMCLOSECDIDevices(power_states, client_id);

    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"Returning OK");

    return POWER_MGR_STAT_OK;
}
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/



/******************************************************************************
 * Function    :  SHIMCLOSECDIDevices
 * Description :
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
POWER_MGR_RET_STATUS SHIMCLOSECDIDevices(POWER_STATES power_states, POWER_MGR_CLIENT_ID client_id)
{
     HDI_STATUS ret_val = OK;

     POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_ENTRY," Mode = %d", power_states);

     if ((power_states == STANDBY_TO_SUSPEND) || (power_states == STANDBY_TO_SHUTDOWN))
     {
         POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"=======Closing all CDI Devices====");

         /* Modem */
#if defined(PSTN_MODEM_SUPPORT)

         ret_val = SHIMCloseModemDevice();
         if(ret_val == NOT_OK)
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close modem Device ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED modem Device Successfully");

         }

#endif

         /* Audio Decoder */
         ret_val = SHIMCloseAudioDecoderDevice();
         if(ret_val == NOT_OK)
         {
             POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close AudioDecoder Device ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED AudioDecoder Device Successfully");

         }

         /* PCM Player */
#ifdef PCM_PLAYER
         ret_val = SHIMClosePCMPlayerDevice();
         if(ret_val == NOT_OK)
         {
             POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close PCM Player Device ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED PCM Player Device Successfully");

         }
#endif

         /* Video Decoder */
         ret_val = SHIMCloseVideoDecoderDevice();
         if(ret_val == NOT_OK)
         {
             POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close Video Decoder Device ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED Video Decoder Device Successfully");

         }


         /* Clock sync */
         ret_val = SHIMCloseClocksyncDevice();
         if(ret_val == NOT_OK)
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close Clocksync Device ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED Clocksync Device Successfully");

         }

         /* SCART */
#ifdef SHIM_CONFIG_NUM_SCART_DEVICES
         ret_val = SHIMCloseScartDevice();
         if(ret_val == NOT_OK)
         {
             POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close Scart Device ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED Scart Device Successfully");

         }
#endif

         /* Audio Out */
#ifdef AUDIO_MIXER_SUPPORTED
         ret_val = SHIMCloseAudioMixerDevice();
         if(ret_val == NOT_OK)
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close Audio Mixer Device ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED Audio Mixer Device Successfully");

         }
#endif
         /* VO outputs, AVmixer, Blender, Viewport, Surface */

         ret_val = VOExit();
         if(ret_val == NOT_OK)
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to VO Device(s) ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED VO Devices Successfully");

         }

#ifdef USR_IO_FP_LED_SUPPORTED
#ifdef SHIM_PASSIVE_STANDBY_LED_ON
	POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH," Turn ON (PRIVATE_LED_9) while entering passive standby ");
	HDIActivateFrontPanelLED(PRIVATE_LED_9, TRUE);
#endif
         ret_val = CloseLEDDevice();
         if(ret_val == NOT_OK)
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close LED Device ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED LED Device Successfully");

         }

#endif

#ifdef USR_IO_IR_SUPPORTED
         {
             int activeIR;

             activeIR = gRemote.activeIR;

     #ifdef USR_IO_FP_KEYS_SUPPORTED
             gFrontPanel.IsActive = FALSE;
     #endif
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
            SHIM_USERIO_WriteFifo(SHIM_POLL_SUSPEND);
#else
            gRemote.activeIR = 0xFF;
             /* Wake up the poll. To stop polling on the old IR FD */
              write(gRemote.writeFifoFD,"1",1);
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/

              ret_val = CloseIRDevice (activeIR);
              if(ret_val == NOT_OK)
              {
                 POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close IR Device ");
              }
              else
              {
                 POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED IR Device Successfully");

              }

         }
#endif

#ifdef USR_IO_RF_REMOTE_SUPPORTED
        ret_val = CloseRFDevice();
        if(ret_val == NOT_OK)
        {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close RF Devices");
        }
        else
        {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED RF Devices Successfully");
        }
#endif

#ifdef USR_IO_FP_KEYS_SUPPORTED

         ret_val = SHIMCloseFPInputDevice();
         if(ret_val == NOT_OK)
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close FP Input Device ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED FP Input Device Successfully");

         }


#endif

#ifdef SHIM_CONFIG_USR_IO_SSD_SUPPORT

         ret_val = CloseSevenSegmentDevice();
         if(ret_val == NOT_OK)
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close SSD Device ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED SSD Device Successfully");

         }

#endif

#ifdef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT

        ret_val = SHIMCloseTextDisplayDevice();
        if(ret_val == NOT_OK)
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close Text Display Device ");
        }
        else
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED Text Display Device Successfully");

        }

#endif

#ifdef SHIM_CONFIG_USR_IO_SWITCH_SUPPORT
   CloseSwitchDevice();
#endif /* SHIM_CONFIG_USR_IO_SWITCH_SUPPORT */
#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)|| defined(SHIM_USB_HOTPLUG_MSD_SUPPORT)

        OSW_pnp_close();

#endif

         /* HDMI  */
#ifdef SHIM_HDMI_SUPPORT
        ret_val = SHIMCloseHDMIDevice();
        if(ret_val == NOT_OK)
        {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close HDMI Device ");
        }
        else
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED HDMI Device Successfully");

        }
#endif

        ret_val = SHIMCloseSPDIFDevice();
        if(ret_val == NOT_OK)
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close SPDIF Device ");
        }
        else
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED SPDIF Device Successfully");

        }


        ret_val = SHIMCloseVersionInfoDevice();
        if(ret_val == NOT_OK)
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close VersionInfo Device ");
        }
        else
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED VersionInfo Device Successfully");

        }

        ret_val = CloseNVRAMDevice();
        if(ret_val == NOT_OK)
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close NVRAM Device ");
        }
        else
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED NVRAM Device Successfully");
        }

#ifdef SHIM_ENABLE_BSLCOMM_DEVICE_SUPPORT
        ret_val = BslcommTerm();
        if(ret_val == NOT_OK)
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close BSLCOMM Device ");
        }
        else
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED BSLCOMM Device Successfully");

        }
#endif

         /* Tuner */
#ifdef SAT_FRONTEND_SUPPORTED
         ret_val = SHIMCloseLNBDevice();
         if(ret_val == NOT_OK)
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close LNB Device ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED LNB Device Successfully");
         }
#endif


#if defined (CABLE_FRONTEND_SUPPORTED) || defined (SAT_FRONTEND_SUPPORTED) || defined (TERRESTRIAL_FRONTEND_SUPPORTED)
         ret_val = SHIMCloseTunerDevice();
         if(ret_val == NOT_OK)
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close Tuner Device ");
         }
         else
         {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED Tuner Device Successfully");

         }
#endif

        ret_val = SHIMCloseResetControlDevice();
        if(ret_val == NOT_OK)
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Failed to Close ResetControl Device ");
        }
        else
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED ResetControl Device Successfully");

        }
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
#ifdef SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED
    ret_val =  SHIMCloseTemperatureSensorDevice( );
    if(ret_val == NOT_OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMCloseTemperatureSensorDevice() failed ");
    }
    else
    {
       SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMCloseTemperatureSensorDevice() succesfull");
    }
#endif /* SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED */
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
#ifdef SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT
        CDI_Shut();
#endif

        ret_val = SHIMTerminateXsystemMode();
        if(ret_val == NOT_OK)
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"SHIMTerminateXsystemMode Failed");
        }
        else
        {
           POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"SHIMTerminateXsystemMode Successfully");
        }

        POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"=======Closed all CDI Devices====");
        return POWER_MGR_STAT_OK;

    }
    else
    {
        POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"Returning OK");
        return POWER_MGR_STAT_OK;

    }
}

#endif


/******************************************************************************
 * Function:      PowerDevInit()
 *
 * Inputs:         none
 *
 * Ouputs:        none
 *
 * Returns:       HDI_STATUS code
 *
 * Caller:          HDIInit()
 *
 * Description:  This function initializes the datastructures and open  the power device
*                    and queries its caps
 ******************************************************************************/
HDI_STATUS PowerDevInit(void)
{
    HDI_STATUS status=OK;
    POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"");
    do
    {

#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
#ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
        status= SHIMPowerDataInit(POWER_DEV_NO);
        if(OK !=status)
        {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"SHIMPowerDataInit failed");
            break;
        }
        status=SHIMSetupPowerDevice(POWER_DEV_NO);
        if(OK!=status)
        {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"SHIMPowerDataInit failed");
            break;
        }
#endif /* !SHIM_CONFIG_POWER_HELPER_SUPPORT */
#else
        status=FEATURE_NOT_SUPPORTED;
        break;
#endif


    }while(0);

    POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_INTERNAL_EXIT," status = %d ",status);
    return status;


}



/******************************************************************************
 * Function:      HDIConfigurePowerDevice()
 *
 * Inputs:         power_device_configuration_p
 *
 * Ouputs:        none
 *
 * Returns:       HDI_STATUS code
 *
 * Caller:          Core
 *
 * Description:  Core calls this function to configure wakeup alarm
*
 ******************************************************************************/

HDI_STATUS HDIConfigurePowerDevice (POWER_DEVICE_CONFIG *configuration_p)
{
    HDI_STATUS  status=OK;
    POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_INTERFACE_ENTRY,"Parameter Mask: 0x%x, Alarm duration : 0x%x ",
                               configuration_p->parameter_mask,configuration_p->alarm_duration);
    do
    {

#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT

        if(NULL==configuration_p)
        {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"power_device_configuration_p is NULL");
            status=PARAMETER_ERROR;
            break;
        }
        if(0==configuration_p->parameter_mask)
        {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"parameter_mask is zero invalid");
            status=PARAMETER_ERROR;
            break;
        }

#endif/*SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT*/

#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
#ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
             /*   if POWER_DEVICE_CONFIG_ALARM bit is set in the parameter_mask, then we have alarm_duration to configure */
        if(configuration_p->parameter_mask & POWER_DEVICE_CONFIG_ALARM  )
        {
            status= SHIMSetWakeUpAlarm(POWER_DEV_NO,configuration_p->alarm_duration);
            if(OK !=status)
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"SHIMSetWakeUpAlarm failed returned status =%d ",status);
                break;
            }
        }
#elif defined(SHIM_CONFIG_POWER_HELPER_SUPPORT)
             /*   if POWER_DEVICE_CONFIG_ALARM bit is set in the parameter_mask, then we have alarm_duration to configure */
        if(configuration_p->parameter_mask & POWER_DEVICE_CONFIG_ALARM  )
        {
            status = SHIMPowerSetWakeUpAlarm (configuration_p->alarm_duration);
            if(OK !=status)
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"SHIMPowerSetWakeUpAlarm failed returned status =%d ",status);
                break;
            }
        }
#else
        status=FEATURE_NOT_SUPPORTED;
        break;
#endif
#endif /*SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT*/


    }while(0);

    POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_INTERFACE_EXIT," status = %d   ",status);
    return status;
}





/******************************************************************************
 * Function:      HDIGetWakeupSource()
 *
 * Inputs:         none
 *
 * Ouputs:        wake_up_source_p
 *
 * Returns:       HDI_STATUS code
 *
 * Caller:          Core
 *
 * Description:  Core calls this function to get the wake up cause for which STB had a reset to come out
 *                      passive stanby
 ******************************************************************************/


HDI_STATUS HDIGetWakeupSource(ULONG  *wake_up_source_p)
{
#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
    uint32_t  cdi_wakeup_cause;
#endif/*SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT*/
    HDI_STATUS status=OK;
    POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_INTERFACE_ENTRY,"");

    do
    {

#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
        if(NULL == wake_up_source_p)
        {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"wake_up_source_p is NULL ");
            status=PARAMETER_ERROR;
            break;
        }
#endif /*SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT*/

#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
#ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
        status=SHIMGETWakeUpCause(POWER_DEV_NO,&cdi_wakeup_cause);
        if(OK!=status)
        {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"SHIMGETWakeUpCause failed returned status = %d ",status);
            status=NOT_OK;
            break;
        }
        status=SHIMConvertWakeUpCause_CDI_to_HDI(cdi_wakeup_cause,wake_up_source_p);
        if(OK!=status)
        {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"SHIMGETWakeUpCause failed returned status = %d ",status);
            break;
        }
#elif defined(SHIM_CONFIG_POWER_HELPER_SUPPORT)
        status = SHIMPowerGETWakeUpCause(&cdi_wakeup_cause);
        if(OK!=status)
        {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"SHIMPowerGETWakeUpCause failed returned status = %d ",status);
            status=NOT_OK;
            break;
        }
        status=SHIMPowerConvertWakeUpCause_CDI_to_HDI(cdi_wakeup_cause,wake_up_source_p);
        if(OK!=status)
        {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"SHIMPowerConvertWakeUpCause_CDI_to_HDI failed returned status = %d ",status);
            break;
        }

#else
        status=FEATURE_NOT_SUPPORTED;
        break;
#endif
#endif /*SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT*/


    }while(0);
    POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_INTERFACE_EXIT,"  status = %d  ",status);

    return status;

}

/*###############################################*/






#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
#ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
/******************************************************************************
 * Function:      SHIMGetNumOfPowerDevices()
 *
 * Inputs:         none
 *
 * Ouputs:        num_devices_p
 *
 * Returns:       HDI_STATUS code
 *
 * Caller:          HDIGetNumberOfDevices()
 *
 * Description:   returns number of power devices available. there can be only one /none
 ******************************************************************************/
HDI_STATUS SHIMGetNumOfPowerDevices(DEVICE_NO *num_devices_p)
{
    HDI_STATUS status=OK;
    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");

    do
    {
        if(num_devices_p == NULL)
        {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"num_devices_p is NULL");
            status=PARAMETER_ERROR;
            break;
        }

        *num_devices_p=MAX_POWER_DEVICES;
        status=OK;
    }while(0);

    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"Status =  %d",status);

    return status;

}


/******************************************************************************
 * Function:      SHIMGetPowerDeviceCapability()
 *
 * Inputs:         deviceNo
 *
 * Ouputs:        capability_p
 *
 * Returns:       HDI_STATUS code
 *
 * Caller:          HDIGetDeviceCapability()
 *
 * Description:   outputs the capabilites of power device
 ******************************************************************************/

HDI_STATUS SHIMGetPowerDeviceCapability(DEVICE_NO deviceNo,
        HDI_DEVICE_CAPABILITY *capability_p)
{
    HDI_STATUS status=OK;
    PowerCapsV1 *capsV1;
    UBYTE err;

    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_ENTRY," device_no = %lu ",deviceNo);

    OSSemPend(gPowerDevice[deviceNo].power_sem, POWER_INDEFINTE_TIMEOUT, &err);
    if(OS_NO_ERR == err)
    {
        do
        {
            if(deviceNo < 0 ||  deviceNo > MAX_POWER_DEVICES)
            {
                POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Invalid deviceNo = %lu",deviceNo);
                status=PARAMETER_ERROR;
                break;
            }
            if(capability_p == NULL)
            {
                POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"capability_p is NULL");
                status=PARAMETER_ERROR;
                break;
            }
            if(POWER_INVALID_FD==gPowerDevice[deviceNo].fd)
            {
                POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Device is not opened invalid fd");
                status=PARAMETER_ERROR;
                break;
            }
                      capability_p->version=POWER_DEVICE_CAPS_V1;

            capsV1=(PowerCapsV1 *)gPowerDevice[deviceNo].caps.capability;

            capability_p->device_info.power_device_info_v1.low_power_standby_supported = 0;

            if(capsV1->standbyLevels & POWER_STANDBY_LEVEL_PASSIVE)
            {
/*in HDI SHUTDOWN_MODE stands for Passive Standby*/
                capability_p->device_info.power_device_info_v1.low_power_standby_supported |=SHUTDOWN_MODE_SUPPORTED;
            }

            if(capsV1->features & POWER_FEATURE_WAKE_UP_ALARM)
            {
                if(capsV1->wakeupCauses & POWER_WAKE_UP_CAUSE_ALARM )
                {

                    capability_p->device_info.power_device_info_v1.wakeup_sources |=WAKE_UP_SOURCE_ALARM;
                }
                capability_p->device_info.power_device_info_v1.max_alarm_duration=capsV1->wakeupAlarmDurationMax;
            }
            if(capsV1->wakeupCauses & POWER_WAKE_UP_CAUSE_POWER_ON)
            {

                            capability_p->device_info.power_device_info_v1.wakeup_sources |=WAKE_UP_SOURCE_POWER_ON;
            }
            if(capsV1->wakeupCauses & POWER_WAKE_UP_CAUSE_FRONTPANEL)
            {

                capability_p->device_info.power_device_info_v1.wakeup_sources |=WAKE_UP_SOURCE_FP;
            }
            if(capsV1->wakeupCauses & POWER_WAKE_UP_CAUSE_REMOTE)
            {

                capability_p->device_info.power_device_info_v1.wakeup_sources |=WAKE_UP_SOURCE_IR;
            }


        }while(0);



        err=OSSemPost(gPowerDevice[deviceNo].power_sem);
        if(OS_NO_ERR != err)
        {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"OSSemPost failed err= %d",err);
            status=NOT_OK;
        }

    }
    else
    {
        POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"OSSemPend failed err = %d",err);
        status=NOT_OK;

    }


    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"  status = %d ",status);

    return status;

}

/******************************************************************************
 * Function:      SHIMSetStandbyMode()
 *
 * Inputs:         deviceNo,standby_mode
 *
 * Ouputs:        none
 *
 * Returns:       HDI_STATUS code
 *
 * Caller:          HDISetOperatingMode()
 *
 * Description:    sets the standby mode such as Passive standby on power device
 ******************************************************************************/

HDI_STATUS SHIMSetStandbyMode(DEVICE_NO deviceNo,int standby_mode)
{
    HDI_STATUS status=OK;
    UBYTE err;
    PowerCapsV1 *capsV1;
    int rval;


    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_ENTRY," deviceNo = %lu  stadby_mode %d ",deviceNo,standby_mode);
    OSSemPend(gPowerDevice[deviceNo].power_sem, POWER_INDEFINTE_TIMEOUT, &err);
    if(OS_NO_ERR == err)
    {
        do
        {

            if(deviceNo<0 || deviceNo > MAX_POWER_DEVICES)
            {
                   POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"Invalid deviceNo = %lu",deviceNo);
                   status=PARAMETER_ERROR;
                   break;
            }

            if(POWER_INVALID_FD == gPowerDevice[deviceNo].fd)
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"gPowerDevice[%lu].fd  is invalid ,the device is not opened ",deviceNo);
                status=NOT_OK;
                break;
            }
            capsV1=(PowerCapsV1 *)(gPowerDevice[deviceNo].caps.capability);

            if(SHUTDOWN_MODE != standby_mode)
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR," standby_mode = %d is invalid ",standby_mode);
                status=PARAMETER_ERROR;
                break;

            }
/*in HDI SHUTDOWN_MODE stands for Passive Standby*/
            /*as of now we have only one level POWER_STANDBY_LEVEL_PASSIVE*/

            if(!(POWER_STANDBY_LEVEL_PASSIVE & capsV1->standbyLevels))
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR," POWER_STANDBY_LEVEL_PASSIVE is not suported = %d is invalid ",standby_mode);
                status=FEATURE_NOT_SUPPORTED;
                break;
            }

            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"Entering Passsive Standby ...........");
            rval=POWER_CONTROL_IOCTL(gPowerDevice[deviceNo].fd,POWER_SET_STANDBY_MODE,POWER_STANDBY_LEVEL_PASSIVE);
            if(-1==rval)
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"POWER_SET_STANDBY_MODE failed errno = %d error = %s",errno,strerror(errno));
                status=NOT_OK;
                break;
            }

            /*The below statement will never be exceuted*/
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"STB entered POWER_SET_STANDBY_MODE " );

        }while(0);



        err=OSSemPost(gPowerDevice[deviceNo].power_sem);
        if(OS_NO_ERR != err)
        {
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"OSSemPost failed err= %d",err);
            status=NOT_OK;
        }



    }
    else
    {

        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"OSSemPend failed err = %d",err);
        status=NOT_OK;
    }

    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"deviceNo = %d status = %lu ",status,deviceNo);
    return status;

}




/******************************************************************************
 * Function:      SHIMPowerDataInit()
 *
 * Inputs:         deviceNo (0 as there is only one power device)
 *
 * Ouputs:        None
 *
 * Returns:       HDI status code
 *
 * Caller:          PowerDevInit()
 *
 * Description:  initializes data stutrcutres of power device
 ******************************************************************************/

static HDI_STATUS SHIMPowerDataInit(DEVICE_NO deviceNo)
{
    HDI_STATUS status=OK;
    POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"deviceNo = %lu",deviceNo);
    do
    {

        if(deviceNo<0 || deviceNo > MAX_POWER_DEVICES)
        {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"Invalid deviceNo = %lu",deviceNo);
            status=PARAMETER_ERROR;
            break;
        }


        gPowerDevice[deviceNo].fd=POWER_INVALID_FD;
        memset(gPowerDevice[deviceNo].name,0,POWER_MAX_DEV_LENGTH);
        gPowerDevice[deviceNo].alarmDuration=POWER_DEV_NO_WAKEUP_ALARM;


        gPowerDevice[deviceNo].power_sem=OSSemCreate(1);
        if(NULL == gPowerDevice[deviceNo].power_sem)
        {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"OSSemCreate failed");
            status=NOT_OK;
            break;
        }
    }while(0);

    POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_INTERNAL_EXIT,"Status = %d ",status);
    return status;

}




/******************************************************************************
 * Function:      SHIMSetupPowerDevice()
 *
 * Inputs:         deviceNo (0 as there is only one power device)
 *
 * Ouputs:        None
 *
 * Returns:       HDI status code
 *
 * Caller:          PowerDevInit()
 *
 * Description:  opens CDI power device and queries the caps and saves them
 ******************************************************************************/

static HDI_STATUS SHIMSetupPowerDevice(DEVICE_NO deviceNo)
{

    HDI_STATUS status=OK;
    int power_fd=-1;
    int rval=-1;
    uint32_t  version=0;
    PowerCapsV1 *capsV1;
    UBYTE err;


    POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"deviceNo = %lu ",deviceNo);

    OSSemPend(gPowerDevice[deviceNo].power_sem, POWER_INDEFINTE_TIMEOUT, &err);
    if(OS_NO_ERR == err)
    {

        do
        {
            if(deviceNo<0 || deviceNo > MAX_POWER_DEVICES)
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"Invalid deviceNo = %lu",deviceNo);
                status=PARAMETER_ERROR;
                break;
            }


            sprintf(gPowerDevice[deviceNo].name,"%s", POWER_DEV_PATH);

            power_fd= POWER_OPEN(gPowerDevice[deviceNo].name,O_RDWR);
            if(POWER_INVALID_FD == power_fd)
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"open of %s failed errno= %d error = %s",gPowerDevice[deviceNo].name,errno,strerror(errno));
                status=NOT_OK;
                break;
            }
            gPowerDevice[deviceNo].fd=power_fd;


            /*get caps version*/
            rval=POWER_CONFIG_IOCTL(power_fd,POWER_GET_CAPS_EX_VERSIONS,&version);
            if(-1 ==rval)
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"POWER_GET_CAPS_EX_VERSIONS failed errno = %d error = %s ",errno,strerror(errno));
                status=NOT_OK;
                break;
            }

            if(!(version & POWER_CAP_V1))
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR," Failure Power device does not support version POWER_CAP_V1");
                status=NOT_OK;
                break;
            }


            /*get device caps*/
            gPowerDevice[deviceNo].caps.version=POWER_CAP_V1;
            gPowerDevice[deviceNo].caps.capabilitySize=sizeof(PowerCapsV1);
            gPowerDevice[deviceNo].caps.capability=malloc(sizeof(PowerCapsV1));

            if(NULL == gPowerDevice[deviceNo].caps.capability)
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"malloc failed for gPowerDevice[%lu].caps.capability",deviceNo);
                status=NOT_OK;
                break;
            }

            /*get caps */
            rval=POWER_CONFIG_IOCTL(power_fd,POWER_GET_CAPS_EX,&gPowerDevice[deviceNo].caps);

            if(-1 ==rval)
            {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"POWER_GET_CAPS_EX failed errno = %d error = %s ",errno,strerror(errno));
                status=NOT_OK;
                break;
            }


            capsV1=(PowerCapsV1 *)gPowerDevice[deviceNo].caps.capability;
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_DEBUG_HIGH,"PowerDevice Caps Standbylevels =0X %x ",capsV1->standbyLevels);
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_DEBUG_HIGH,"PowerDevice Caps WakeupCauses =0X %x ",capsV1->wakeupCauses);
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_DEBUG_HIGH,"PowerDevice Caps Features =0X %x ",capsV1->features);
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_DEBUG_HIGH,"Power Device Caps wakeupAlarmDurationMax = %d",capsV1->wakeupAlarmDurationMax);
            if(!(capsV1->standbyLevels & POWER_STANDBY_LEVEL_PASSIVE))
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"PowerDeviceCaps  standbyLevels  POWER_STANDBY_LEVEL_PASSIVE is not supported ");
            }


            if(!(capsV1->features & POWER_FEATURE_WAKE_UP_ALARM))
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"PowerDeviceCaps  features POWER_FEATURE_WAKE_UP_ALARM is not supported ");
            }


            if(!(capsV1->wakeupCauses & POWER_WAKE_UP_CAUSE_POWER_ON))
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"PowerDeviceCaps  wakeupCauses POWER_WAKE_UP_CAUSE_POWER_ON is not supported ");
            }
            if(!(capsV1->wakeupCauses & POWER_WAKE_UP_CAUSE_REMOTE))
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"PowerDeviceCaps  wakeupCauses POWER_WAKE_UP_CAUSE_REMOTE is not supported ");
            }
            if(!(capsV1->wakeupCauses & POWER_WAKE_UP_CAUSE_FRONTPANEL))
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"PowerDeviceCaps  wakeupCauses POWER_WAKE_UP_CAUSE_FRONTPANEL is not supported ");
            }
            if(!(capsV1->wakeupCauses & POWER_WAKE_UP_CAUSE_ALARM))
            {
                POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"PowerDeviceCaps  wakeupCauses POWER_WAKE_UP_CAUSE_ALARM is not supported ");
            }


            status=OK;



        }while(0);

        err=OSSemPost(gPowerDevice[deviceNo].power_sem);
        if(OS_NO_ERR != err)
        {
            POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"OSSemPost failed err= %d",err);
            status=NOT_OK;
        }

    }
    else
    {
        POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_ERROR,"OSSemPend failed err = %d",err);
        status=NOT_OK;

    }

    POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_INTERNAL_EXIT," deviceNo = %lu Status = %d",deviceNo,status);

    return status;

}


/******************************************************************************
 * Function:      SHIMConvertWakeUpCause_CDI_to_HDI()
 *
 * Inputs:         cdi_wake_up_cause (wake up cause in CDI)
 *
 * Ouputs:        hdi_wake_up_source (wake up cause in HDI)
 *
 * Returns:       HDI status code
 *
 * Caller:          HDIGetWakeupSource()
 *
 * Description:  converts CDI wake up cause to HDI wakeup source
 ******************************************************************************/

static HDI_STATUS SHIMConvertWakeUpCause_CDI_to_HDI(uint32_t cdi_wake_up_cause,ULONG  *hdi_wake_up_source )
{
    HDI_STATUS status=OK;
    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_ENTRY," cdi_wake_up_cause = %d " ,cdi_wake_up_cause);
    if(NULL != hdi_wake_up_source)
    {
        switch(cdi_wake_up_cause)
        {
            case POWER_WAKE_UP_CAUSE_POWER_ON:
                *hdi_wake_up_source=WAKE_UP_SOURCE_POWER_ON;
                break;
            case POWER_WAKE_UP_CAUSE_REMOTE:
                *hdi_wake_up_source=WAKE_UP_SOURCE_IR;
                break;
            case POWER_WAKE_UP_CAUSE_FRONTPANEL:
                *hdi_wake_up_source=WAKE_UP_SOURCE_FP;
                break;
            case POWER_WAKE_UP_CAUSE_ALARM:
                *hdi_wake_up_source=WAKE_UP_SOURCE_ALARM;
                break;
            default:
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"cdi_wake_up_cause = 0x%x is Invalid ",cdi_wake_up_cause);
                status=PARAMETER_ERROR;

        }
    }
    else
    {
        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"hdi_wake_up_source is NULL");
        status=PARAMETER_ERROR;

    }
    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"status = %d " ,status);
    return status;

}


/******************************************************************************
 * Function:      SHIMGETWakeUpCause()
 *
 * Inputs:         deviceNo (0 as there is only one power device)
 *
 * Ouputs:        cdi_wakeup_cause (wake up cause in CDI)
 *
 * Returns:       HDI status code
 *
 * Caller:          HDIGetWakeupSource()
 *
 * Description:  gets the wake up cause from the CDI power device
 ******************************************************************************/

static HDI_STATUS SHIMGETWakeUpCause(DEVICE_NO deviceNo , uint32_t  *cdi_wakeup_cause)
{
    HDI_STATUS status=OK;
    UBYTE err =OS_NO_ERR;
    int rval=-1;

    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_ENTRY," deviceNo-%lu" ,deviceNo);
    OSSemPend(gPowerDevice[deviceNo].power_sem, POWER_INDEFINTE_TIMEOUT, &err);
    if(OS_NO_ERR == err)
    {


        do
        {
            if(deviceNo<0 || deviceNo > MAX_POWER_DEVICES)
            {
                POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"Invalid deviceNo = %lu",deviceNo);
                status=PARAMETER_ERROR;
                break;
            }


            if(POWER_INVALID_FD == gPowerDevice[deviceNo].fd)
            {
                POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"gPowerDevice[%lu].fd is Invalid",deviceNo);
                status =NOT_OK;
                break;
            }
            rval=POWER_CONTROL_IOCTL(gPowerDevice[deviceNo].fd,POWER_GET_WAKE_UP_CAUSE,cdi_wakeup_cause);
            if(-1==rval)
            {
                POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"POWER_GET_WAKE_UP_CAUSE failed errno = %d error = %s ",errno,strerror(errno));
                status=NOT_OK;
                break;
            }
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CDI WakeUp Cause is  0x%x",*cdi_wakeup_cause);
            if(*cdi_wakeup_cause < POWER_WAKE_UP_CAUSE_POWER_ON ||*cdi_wakeup_cause > POWER_WAKE_UP_CAUSE_ALARM)
            {
                POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"POWER_GET_WAKE_UP_CAUSE gave invalid wakeup cause  cdi_wakeup_cause = %d ",*cdi_wakeup_cause);
                status=NOT_OK;
                break;
            }



        }while(0);

        err=OSSemPost(gPowerDevice[deviceNo].power_sem);
        if(OS_NO_ERR != err)
        {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"OSSemPost failed err= %d",err);
            status=NOT_OK;

        }


    }
    else
    {

        POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"OSSemPend failed err = %d",err);
        status=NOT_OK;

    }
    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"deviceNo = %lu status =%d",deviceNo,status);

    return status;

}



/******************************************************************************
 * Function:      SHIMSetWakeUpAlarm()
 *
 * Inputs:         deviceNo (0 as there is only one power device)
 *                    alarm_duration in seconds
 *
 * Ouputs:        none
 *
 * Returns:       HDI status code
 *
 * Caller:          HDIConfigurePowerDevice()
 *
 * Description:  sets the wakeup alam on the CDI power device. The STB will come out of low power standby
 *                      once the alarm expires. The alarm starts only after STN enters low power standby
 ******************************************************************************/

static HDI_STATUS SHIMSetWakeUpAlarm(DEVICE_NO deviceNo,ULONG alarm_duration)
{
    HDI_STATUS status=OK;
    UBYTE err =OS_NO_ERR;
    PowerCapsV1 *capsV1;
    int rval;

    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_ENTRY,"deviceNo = %lu alarm_duration = %lu",deviceNo,alarm_duration);

    OSSemPend(gPowerDevice[deviceNo].power_sem, POWER_INDEFINTE_TIMEOUT, &err);
    if(OS_NO_ERR == err)
    {

        do
        {

            if(deviceNo<0 || deviceNo > MAX_POWER_DEVICES)
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"Invalid deviceNo = %lu",deviceNo);
                status=PARAMETER_ERROR;
                break;
            }


            if(POWER_INVALID_FD == gPowerDevice[deviceNo].fd)
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"gPowerDevice[%lu].fd  is invalid ,the device is not opened ",deviceNo);
                status=NOT_OK;
                break;
            }

            capsV1=(PowerCapsV1 *)gPowerDevice[deviceNo].caps.capability;
            if(!capsV1->features & POWER_FEATURE_WAKE_UP_ALARM)
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"POWER_FEATURE_WAKE_UP_ALARM is not supported features = 0x%x",capsV1->features);
                status=FEATURE_NOT_SUPPORTED;
                break;
            }

            if(alarm_duration <POWER_DEV_NO_WAKEUP_ALARM  ||  alarm_duration > capsV1->wakeupAlarmDurationMax)
            {
                            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"alarm_duration (%lu) is not in the valid range (%d - %d) ",alarm_duration,POWER_DEV_NO_WAKEUP_ALARM,capsV1->wakeupAlarmDurationMax);
                status=FEATURE_NOT_SUPPORTED;
                break;

            }

            if (alarm_duration == POWER_DEV_NO_WAKEUP_ALARM)
            {
                /*disable the alaram if there is one which is already set*/

                if(POWER_DEV_NO_WAKEUP_ALARM != gPowerDevice[deviceNo].alarmDuration)
                {

                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"POWER_WAKE_UP_ALARM_CONTROL %d",POWER_ALARM_DISABLE);

                    rval=POWER_CONTROL_IOCTL(gPowerDevice[deviceNo].fd,POWER_WAKE_UP_ALARM_CONTROL,POWER_ALARM_DISABLE);
                    if(-1==rval)
                    {
                        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"POWER_WAKE_UP_ALARM_CONTROL failed errno =%d error = %s",errno,strerror(errno));
                        status=NOT_OK;
                        break;

                    }

                }

            }
            else
            {
                /*set the alarm */
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"POWER_SET_WAKE_UP_ALARM  %lu",alarm_duration);

                rval=POWER_CONTROL_IOCTL(gPowerDevice[deviceNo].fd,POWER_SET_WAKE_UP_ALARM,&alarm_duration);
                if(-1==rval)
                {
                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"POWER_SET_WAKE_UP_ALARM failed error = %d error = %s ",errno,strerror(errno));
                    status=NOT_OK;
                    break;

                }
                /*and enable it*/
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"POWER_WAKE_UP_ALARM_CONTROL %d",POWER_ALARM_ENABLE);

                rval=POWER_CONTROL_IOCTL(gPowerDevice[deviceNo].fd,POWER_WAKE_UP_ALARM_CONTROL,POWER_ALARM_ENABLE);
                if(-1==rval)
                {
                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"POWER_WAKE_UP_ALARM_CONTROL failed error = %d error = %s ",errno,strerror(errno));
                    status=NOT_OK;
                    break;

                }
                gPowerDevice[deviceNo].alarmDuration=alarm_duration;




            }



        }while(0);

        err=OSSemPost(gPowerDevice[deviceNo].power_sem);
        if(OS_NO_ERR != err)
        {
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"OSSemPost failed err= %d",err);
            status=NOT_OK;
        }



    }
    else
    {

        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"OSSemPend failed err = %d",err);
        status=NOT_OK;

    }
    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"deviceNo = %lu status =%d",deviceNo,status);
    return status;

}


/*******************************************************************************

  This is a test application function call it from void processIRKey(struct pollfd *key_fd,int *poll_timer)
  to do the testing

 ********************************************************************************/

#if 0

#include "hdievent.h"

HDI_STATUS SHIMTestPassiveStandby(ULONG hdiKey)
{


    printf("Usr Key received %x \n",hdiKey);
    HDI_DEVICE_CAPABILITY capability;
    if(hdiKey==HDI_EV_IR_KEY_VOLUME_UP)
    {
        if(NOT_OK== HDIGetDeviceCapability (HDI_DEVICE_POWER, 0, &capability))
        {
            printf("SHIM HDIGetDeviceCapability failed \n");
        }

    }
    else  if(hdiKey==HDI_EV_IR_KEY_VOLUME_DN)
    {

        ULONG  wake_up_source_p;
        if(NOT_OK==HDIGetWakeupSource(&wake_up_source_p))
        {
            printf("HDIGetWakeupSource failed ");
        }
        else
        {
            if(wake_up_source_p & WAKE_UP_SOURCE_POWER_ON)
            {
                printf("WAKE_UP_SOURCE_POWER_ONWAKE_UP_SOURCE_POWER_ON \n");
            }
            if(wake_up_source_p & WAKE_UP_SOURCE_IR)
            {
                printf("WAKE_UP_SOURCE_IRWAKE_UP_SOURCE_IR \n");
            }
            if(wake_up_source_p & WAKE_UP_SOURCE_FP)
            {
                printf("WAKE_UP_SOURCE_FPWAKE_UP_SOURCE_FP \n");
            }
            if(wake_up_source_p & WAKE_UP_SOURCE_ALARM)
            {
                printf("WAKE_UP_SOURCE_ALARMWAKE_UP_SOURCE_ALARM \n");
            }



        }

    }
    else  if(hdiKey==HDI_EV_IR_KEY_MUTE)
    {
        if(NOT_OK==HDISetOperatingMode(SHUTDOWN_MODE))
        {
            printf(" HDISetOperatingMode failed \n");
        }
        else
        {
            printf(" HDISetOperatingMode Will not printed \n");
        }

    }
    else if(hdiKey ==HDI_EV_IR_KEY_SEVEN)
    {

        POWER_DEVICE_CONFIG config;
        config.parameter_mask=1;
        config.alarm_duration=15;
        if(NOT_OK==HDIConfigurePowerDevice(&config))
        {
            printf(" HDIConfigurePowerDevice failed \n");
        }
        else
        {
            printf(" HDIConfigurePowerDevice success \n");
        }

    }
    else if(hdiKey ==HDI_EV_IR_KEY_EIGHT)
    {

        POWER_DEVICE_CONFIG config;
        config.parameter_mask=1;
        config.alarm_duration=POWER_DEV_NO_WAKEUP_ALARM;

        if(NOT_OK==HDIConfigurePowerDevice(&config))
        {
            printf(" HDIConfigurePowerDevice failed \n");
        }
        else
        {
            printf(" HDIConfigurePowerDevice Will not printed \n");
        }

    }



}
#endif
#endif /*!SHIM_CONFIG_POWER_HELPER_SUPPORT*/
#endif /*SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT*/


#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
HDI_STATUS PowerManagerInit ( void )
{
    int32_t status;
    HDI_STATUS retval = OK;
    uint32_t    temp_powerstates;
    UBYTE       err = OS_NO_ERR;
    OS_STATUS   osstatus = OS_NO_ERR;

    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_ENTRY,"");

        power_sem = OSSemCreate(0);

		if(power_sem==NULL)
		{
		     POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"Semaphore creation failed");
        return NOT_OK;
        }

        if ( SHIM_POWER_MANAGER_TERMINATED == gPowerManager.power_manager_state )
        {

        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"xpower_initialise called for first time");

        /*Initialize the power helper only for once after box boot up*/
        status = xpower_initialise(POWER_HELPER_DEVICE_PRIORITY);

        if ( 0 == status )
        {

            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"xpower_initialise sucess");

            if ( NULL == gPowerManager.psemp_powercontrol )
            {
                gPowerManager.psemp_powercontrol = OSSemCreate(1);

                if ( NULL ==  gPowerManager.psemp_powercontrol )
                {
                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore creation failed");
                    xpower_terminate();
                    return NOT_OK;
                }
            }

            if ( NULL != gPowerManager.psemp_powercontrol )
            {

                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"power control semaphore created successfully 0x%x",gPowerManager.psemp_powercontrol);
                gPowerManager.power_manager_state =  SHIM_POWER_MANAGER_INITIALIZED;

                /*Get and store the capabalities of the power helper*/

                OSSemPend(gPowerManager.psemp_powercontrol, 0, &err);

                if ( OS_NO_ERR != err )
                {
                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore failed to pend 0x%x",gPowerManager.psemp_powercontrol);
                    return NOT_OK;
                }

                /*No error checking for get caps as per fusion spec*/
                xpower_get_capabilities(&gPowerManager.power_capabilities);

                temp_powerstates = gPowerManager.power_capabilities.powerStates;

                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"powerstates supported:0x%X",gPowerManager.power_capabilities.powerStates);

                if (gPowerManager.power_capabilities.powerStates & XPOWER_STATE_ACTIVE)
                {
                    gPowerManager.power_contr_devices[NORMAL_MODE].power_state = XPOWER_STATE_ACTIVE;
                    xpower_get_controllable_devices(XPOWER_STATE_ACTIVE,&gPowerManager.power_contr_devices[NORMAL_MODE].devices);

                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_STATE_ACTIVE Controllable Devices 0x%X",
                                gPowerManager.power_contr_devices[NORMAL_MODE].devices);
                            }

                if (gPowerManager.power_capabilities.powerStates & XPOWER_STATE_PASSIVE_STANDBY_OFF)
                            {
                    gPowerManager.power_contr_devices[SHUTDOWN_MODE].power_state = XPOWER_STATE_PASSIVE_STANDBY_OFF;
                    xpower_get_controllable_devices(XPOWER_STATE_PASSIVE_STANDBY_OFF,&gPowerManager.power_contr_devices[SHUTDOWN_MODE].devices);

                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_STATE_PASSIVE_STANDBY_OFF Controllable Devices 0x%X",
                                gPowerManager.power_contr_devices[SHUTDOWN_MODE].devices);
                                }

                if (gPowerManager.power_capabilities.powerStates & XPOWER_STATE_ACTIVE_STANDBY)
                            {
                    gPowerManager.power_contr_devices[STANDBY_MODE].power_state = XPOWER_STATE_ACTIVE_STANDBY;
                    xpower_get_controllable_devices(XPOWER_STATE_ACTIVE_STANDBY,&gPowerManager.power_contr_devices[STANDBY_MODE].devices);

                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_STATE_ACTIVE_STANDBY Controllable Devices 0x%X",
                                gPowerManager.power_contr_devices[STANDBY_MODE].devices);

                                }

                if (gPowerManager.power_capabilities.powerStates & XPOWER_STATE_PASSIVE_STANDBY_SUSPEND)
                            {
                    gPowerManager.power_contr_devices[PASSIVE_STANDBY_MODE].power_state = XPOWER_STATE_PASSIVE_STANDBY_SUSPEND;
                    xpower_get_controllable_devices(XPOWER_STATE_PASSIVE_STANDBY_SUSPEND,&gPowerManager.power_contr_devices[PASSIVE_STANDBY_MODE].devices);

                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_STATE_PASSIVE_STANDBY_SUSPEND Controllable Devices 0x%X",
                                gPowerManager.power_contr_devices[PASSIVE_STANDBY_MODE].devices);
                        }

                osstatus = OSSemPost(gPowerManager.psemp_powercontrol);

                if ( OS_NO_ERR != osstatus )
                {
                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore failed to post 0x%x",gPowerManager.psemp_powercontrol);
                }
            }
            else
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore create failed");
                retval = NOT_OK;
            }
        }
        else
        {
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"xpower_initialise failed errno:%d",errno);
            retval  = NOT_OK;
        }
    }
    else
    {
        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"power manager already initialised skipping initialise");
    }

    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"");

    return retval;
}

static HDI_STATUS SHIMPowerSetWakeUpAlarm(ULONG alarm_duration)
{
    HDI_STATUS  status = OK;
    UBYTE       err = OS_NO_ERR;
    OS_STATUS osstatus = OS_NO_ERR;

    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_ENTRY,"alarm_duration set :%d",alarm_duration);
    if(alarm_duration==POWER_DEV_NO_WAKEUP_ALARM)
	{
		POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"Avoiding xpower_set_wake_up_alarm() call as alarm_duration is %d",alarm_duration);
		POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"status:%d",status);
		return OK;
	}

	if ( SHIM_POWER_MANAGER_INITIALIZED == gPowerManager.power_manager_state  )
	{
		OSSemPend(gPowerManager.psemp_powercontrol, 0, &err);

		if ( OS_NO_ERR != err )
		{
			POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore failed to pend 0x%x",gPowerManager.psemp_powercontrol);
			return NOT_OK;
		}

		if((f_CDIpowermode == NORMAL_MODE)||(gPowerManager.power_capabilities.features & XPOWER_FEATURE_ENHANCED_STATE_TRANSITIONS))
		{
			xpower_set_wake_up_alarm(alarm_duration);
			POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"set alarm sucess");
		}
		else
		{
			f_Alarm_duration = alarm_duration;
			POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"Avoiding timer set f_CDIpowermode[%d] power_capabilities.features[%x]",f_CDIpowermode,gPowerManager.power_capabilities.features);
		}

		osstatus = OSSemPost(gPowerManager.psemp_powercontrol);
		if ( OS_NO_ERR != osstatus )
		{
			POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore failed to post 0x%x",gPowerManager.psemp_powercontrol);
		}
	}
	else
	{
		status = NOT_OK;
		POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power manager is not yet initialized");
	}

    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"status:%d",status);

    return status;
}



HDI_STATUS PowerManagerTerm (void )
{
    UBYTE       err = OS_NO_ERR;
    OS_STATUS osstatus = OS_NO_ERR;

    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_ENTRY,"");

    if ( SHIM_POWER_MANAGER_TERMINATED != gPowerManager.power_manager_state )
    {
        OSSemPend(gPowerManager.psemp_powercontrol, 0, &err);

        if ( OS_NO_ERR != err )
        {
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore failed to pend 0x%x",gPowerManager.psemp_powercontrol);
            return NOT_OK;
        }
        /*Resetting the power variables except the semaphore so that it can be reused*/
        gPowerManager.power_manager_state = SHIM_POWER_MANAGER_TERMINATED;
        memset(&gPowerManager.power_capabilities,0x0,sizeof(XPowerCapabilities));
        memset(gPowerManager.power_contr_devices,0x0,sizeof(gPowerManager.power_contr_devices));

        xpower_terminate();

        osstatus = OSSemPost(gPowerManager.psemp_powercontrol);
        if ( OS_NO_ERR != osstatus )
        {
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore failed to post 0x%x",gPowerManager.psemp_powercontrol);
        }
    }
    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"");
    return OK;
}

static HDI_STATUS SHIMPowerGETWakeUpCause(uint32_t  *cdi_wakeup_cause )
{
    HDI_STATUS  status = OK;
    UBYTE       err = OS_NO_ERR;
    OS_STATUS osstatus = OS_NO_ERR;

    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_ENTRY,"");

    if ( SHIM_POWER_MANAGER_INITIALIZED == gPowerManager.power_manager_state )
    {
        OSSemPend(gPowerManager.psemp_powercontrol, 0, &err);

        if ( OS_NO_ERR != err )
        {
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore failed to pend 0x%x",gPowerManager.psemp_powercontrol);
            return NOT_OK;
        }

        xpower_get_wake_up_cause (cdi_wakeup_cause);

        switch ( *cdi_wakeup_cause )
        {
            case XPOWER_WAKE_UP_CAUSE_POWER_ON:
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_WAKE_UP_CAUSE_POWER_ON");
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_REMOTE:
            {

                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_WAKE_UP_CAUSE_REMOTE");
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_FRONTPANEL:
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_WAKE_UP_CAUSE_FRONTPANEL");
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_TIMER:
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_WAKE_UP_CAUSE_TIMER");
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_WATCHDOG:
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_WAKE_UP_CAUSE_WATCHDOG");
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_AUTH_FAILURE:
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_WAKE_UP_CAUSE_AUTH_FAILURE");
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_CLIENT_RESET:
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_WAKE_UP_CAUSE_CLIENT_RESET");
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_WAKE_ON_LAN:
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_WAKE_UP_CAUSE_WAKE_ON_LAN");
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_WAKE_ON_MOCA:
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_WAKE_UP_CAUSE_WAKE_ON_MOCA");
            }
                break;

            case XPOWER_WAKE_UP_CAUSE_DRIVER_INTERNAL:
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_WAKE_UP_CAUSE_DRIVER_INTERNAL");
            }
                break;

            default:
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"Invalid power wake up cause: %u",*cdi_wakeup_cause);
                status = NOT_OK;
            }
        }

        osstatus = OSSemPost(gPowerManager.psemp_powercontrol);
        if ( OS_NO_ERR != osstatus )
        {
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore failed to post 0x%x",gPowerManager.psemp_powercontrol);
        }
    }
    else
    {
        *cdi_wakeup_cause = XPOWER_WAKE_UP_CAUSE_POWER_ON;
        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"power manager is not initialized so giving the default wake up cause");
    }

    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"");

    return status;
}



static HDI_STATUS SHIMPowerConvertWakeUpCause_CDI_to_HDI(uint32_t cdi_wake_up_cause,ULONG  *hdi_wake_up_source )
{
    HDI_STATUS status=OK;

    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_ENTRY," cdi_wake_up_cause = %d " ,cdi_wake_up_cause);
    if(NULL != hdi_wake_up_source)
    {
        switch ( cdi_wake_up_cause )
        {
            case XPOWER_WAKE_UP_CAUSE_POWER_ON:
            {
                *hdi_wake_up_source=WAKE_UP_SOURCE_POWER_ON;
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_REMOTE:
            {

                *hdi_wake_up_source=WAKE_UP_SOURCE_IR;
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_FRONTPANEL:
            {
                *hdi_wake_up_source=WAKE_UP_SOURCE_FP;
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_TIMER:
            {
                *hdi_wake_up_source=WAKE_UP_SOURCE_ALARM;
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_WATCHDOG:
            {
                *hdi_wake_up_source=SHIM_WAKE_UP_SOURCE_WATCHDOG;
            }
              break;

            case XPOWER_WAKE_UP_CAUSE_AUTH_FAILURE:
            {
                *hdi_wake_up_source=SHIM_WAKE_UP_SOURCE_AUTH_FAILURE;
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_CLIENT_RESET:
            {
                *hdi_wake_up_source=SHIM_WAKE_UP_SOURCE_CLIENT_RESET;
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_WAKE_ON_LAN:
            {
                *hdi_wake_up_source=SHIM_WAKE_UP_SOURCE_ON_LAN;
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_WAKE_ON_MOCA:
            {
                *hdi_wake_up_source=SHIM_WAKE_UP_SOURCE_ON_MOCA;
            }
                break;
            case XPOWER_WAKE_UP_CAUSE_DRIVER_INTERNAL:
            {
                *hdi_wake_up_source=SHIM_WAKE_UP_SOURCE_DRIVER_INTERNAL;
            }
                break;

            default:
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"Invalid power wake up cause: %u",cdi_wake_up_cause);
                status=PARAMETER_ERROR;
            }
                break;
        }
    }
    else
    {
        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"hdi_wake_up_source is NULL");
        status=PARAMETER_ERROR;

    }
    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"status = %d " ,status);

    return status;
}

#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT  */

#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
HDI_STATUS SHIMPowerSetStandbyMode(int standby_mode)
{
    HDI_STATUS  status = OK;
    UBYTE       err = OS_NO_ERR;
    OS_STATUS osstatus = OS_NO_ERR;
    int errcode = 0,i;

    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_ENTRY,"standby_mode[%d]", standby_mode );


    if ( SHIM_POWER_MANAGER_INITIALIZED == gPowerManager.power_manager_state )
    {
        /* In devices VBI, DENC, SPDIF and Audio output this mode is not handled so avoidign the call for now. Already for Standby mode it would be called before  */
        if( ( standby_mode != SHUTDOWN_MODE) && ( standby_mode != PASSIVE_STANDBY_MODE ) )
        {
            for(i = 0; setOpModeFuncTable[i] != NULL; i++)
            {
                errcode = setOpModeFuncTable[i](standby_mode);
                if(errcode != OK)
                {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"SHIMPowerSetStandbyMode: setOpModeFuncTable[%d] failed, returned %u\n",i, errcode);
                if ( SHUTDOWN_MODE != standby_mode  )
                {
                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"NOT_OK");
                    return NOT_OK;
                }
                }
            }
        }

        if ( standby_mode == f_CDIpowermode )
        {
        	   POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"Box already in [%d] mode f_CDIpowermode[%d] ",standby_mode ,f_CDIpowermode);
        	   return OK;
        }

        OSSemPend(gPowerManager.psemp_powercontrol, 0, &err);

        if ( OS_NO_ERR != err )
        {
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore failed to pend 0x%x",gPowerManager.psemp_powercontrol);
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"NOT_OK");
            return NOT_OK;
        }

        switch ( standby_mode )
        {
            case NORMAL_MODE:
            {
                if((f_coming_out_of_suspend_mode == FALSE)&&(gPowerManager.power_capabilities.powerStates & XPOWER_STATE_ACTIVE ))
                {
                    /*There is no need to set deffered power state for active*/
                    errcode = xpower_set_state(XPOWER_STATE_ACTIVE,0);
                    if ( -1 == errcode )
                    {
                        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control set XPOWER_STATE_ACTIVE failed errno:%d",errno);
                        status = NOT_OK;
                    }
                    else
                    {
                        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"power control set XPOWER_STATE_ACTIVE success");
                    }
                }
                else
                {
                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"XPOWER_STATE_ACTIVE is not supported by driver capability but returning success");
                }
            }

            f_coming_out_of_suspend_mode = FALSE;
            break;
            case STANDBY_MODE:
            {
                if(gPowerManager.power_capabilities.powerStates & XPOWER_STATE_ACTIVE_STANDBY )
                {
                    /*There is no need to set deffered power state for active standby*/
                    errcode = xpower_set_state(XPOWER_STATE_ACTIVE_STANDBY,gPowerManager.power_capabilities.wakeupCauses);
                    if(-1 == errcode)
                    {
                        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control set XPOWER_STATE_ACTIVE_STANDBY failed errno:%d",errno);
                        status = NOT_OK;
                    }
                    else
                    {
                        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"power control set XPOWER_STATE_ACTIVE_STANDBY success");
                    }
                }
                else
                {
                   POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"XPOWER_STATE_ACTIVE_STANDBY is not supported by driver capability but returning success");
                }
            }
			f_coming_out_of_suspend_mode = FALSE;
			break;
            case PASSIVE_STANDBY_MODE:
            {
                if(gPowerManager.power_capabilities.powerStates & XPOWER_STATE_PASSIVE_STANDBY_SUSPEND )
                {
                    xpower_set_deferred_state(XPOWER_STATE_PASSIVE_STANDBY_SUSPEND,gPowerManager.power_contr_devices[PASSIVE_STANDBY_MODE].devices);
                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"Before sleep");
                    sleep(2);
                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"Before sleep");

                     if(f_Alarm_duration)
                     {
                         xpower_set_wake_up_alarm(f_Alarm_duration);
                         POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"set alarm sucess f_Alarm_duration[%u]", f_Alarm_duration);
                     }


                    errcode = xpower_set_state(XPOWER_STATE_PASSIVE_STANDBY_SUSPEND,gPowerManager.power_capabilities.wakeupCauses);
                    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"***********After passive standby*************************");
                    if ( -1 == errcode )
                    {
                        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control set XPOWER_STATE_PASSIVE_STANDBY_SUSPEND failed errno:%d",errno);
                                status = NOT_OK;
                    }
                    else
                    {
                        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"power control set XPOWER_STATE_PASSIVE_STANDBY_SUSPEND returned !!!!!errcode:%d",errcode);
                    }
                }
                else
                {
                   POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"XPOWER_STATE_PASSIVE_STANDBY_SUSPEND is not supported by driver capability but returning success");
                }
            }
		 break;
            case SHUTDOWN_MODE:
            {
                if(gPowerManager.power_capabilities.powerStates & XPOWER_STATE_PASSIVE_STANDBY_OFF )
                {
                    if(gPowerManager.power_capabilities.features & XPOWER_FEATURE_ENHANCED_STATE_TRANSITIONS)
                    {
                    	   POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"XPOWER_FEATURE_ENHANCED_STATE_TRANSITIONS supported");
                    }
                    else
                    {
		           if( gPowerManager.power_capabilities.powerStates & XPOWER_STATE_ACTIVE_STANDBY )
			    {
    				  /*since we are going to passive the previous state could have been active standby, so resetting the state to active*/
    				  errcode = xpower_set_state(XPOWER_STATE_ACTIVE,0);
    				  if(-1 == errcode)
    				  {
    					POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control set XPOWER_STATE_ACTIVE failed errno:%d",errno);
    				       status = NOT_OK;
    				  }
    				  else
    				  {
    					POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"power control set XPOWER_STATE_ACTIVE success");
    				  }
			     }

		     	     f_CDIpowermode = NORMAL_MODE;

			     if(f_Alarm_duration)
			     {
				 xpower_set_wake_up_alarm(f_Alarm_duration);
				 POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"set alarm sucess f_Alarm_duration[%u]", f_Alarm_duration);
			     }
                    }

                    xpower_set_deferred_state(XPOWER_STATE_PASSIVE_STANDBY_OFF,gPowerManager.power_contr_devices[SHUTDOWN_MODE].devices);
                    errcode = xpower_set_state(XPOWER_STATE_PASSIVE_STANDBY_OFF,gPowerManager.power_capabilities.wakeupCauses);
                    if ( -1 == errcode )
                    {
                        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control set XPOWER_STATE_PASSIVE_STANDBY_OFF failed errno:%d",errno);
                                status = NOT_OK;
                    }
                    else
                    {
                        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"power control set XPOWER_STATE_PASSIVE_STANDBY_OFF returned !!!!!errcode:%d",errcode);
                    }
                }
                else
                {
                   POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"XPOWER_STATE_PASSIVE_STANDBY_OFF is not supported by driver capability but returning success");
                }
            }
                break;
            default:
            {
                POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"Invalid standby mode %d",standby_mode);
                     status = NOT_OK;
            }
        }

        if ( status== OK )
        {
            f_CDIpowermode = standby_mode;
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"standby_mode[%d] f_CDIpowermode[%d] ",standby_mode ,f_CDIpowermode);
        }

        osstatus = OSSemPost(gPowerManager.psemp_powercontrol);
        if ( OS_NO_ERR != osstatus )
        {
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore failed to post 0x%x",gPowerManager.psemp_powercontrol);
               status = NOT_OK;
        }
    }
    else
    {
        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"power manager is not initialized ");
        status = NOT_OK;
    }

    POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"status:%d",status);

    return status;
}

HDI_STATUS SHIMPowerGetCapability(HDI_DEVICE_CAPABILITY *capability_p)
{
    HDI_STATUS status=OK;
    UBYTE err;
    OS_STATUS osstatus = OS_NO_ERR;

    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");

    if ( SHIM_POWER_MANAGER_INITIALIZED == gPowerManager.power_manager_state )
    {
        OSSemPend(gPowerManager.psemp_powercontrol, 0, &err);

        if ( OS_NO_ERR != err )
        {
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore failed to pend 0x%x",gPowerManager.psemp_powercontrol);
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_INTERNAL_EXIT,"NOT_OK");
            return NOT_OK;
        }

        do
        {
            if(capability_p == NULL)
            {
                POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"capability_p is NULL");
                status=PARAMETER_ERROR;
                break;
            }

                capability_p->version=POWER_DEVICE_CAPS_V1;

            capability_p->device_info.power_device_info_v1.low_power_standby_supported = 0;
            if(gPowerManager.power_capabilities.powerStates & XPOWER_STATE_PASSIVE_STANDBY_OFF)
            {
    /*in HDI SHUTDOWN_MODE stands for Passive Standby*/
                capability_p->device_info.power_device_info_v1.low_power_standby_supported |=SHUTDOWN_MODE_SUPPORTED;
            }

            if(gPowerManager.power_capabilities.powerStates & XPOWER_STATE_PASSIVE_STANDBY_SUSPEND)
            {
    /*in HDI SHUTDOWN_MODE stands for Passive Standby*/
                capability_p->device_info.power_device_info_v1.low_power_standby_supported |=PASSIVE_STANDBY_MODE_SUPPORTED;
            }

            if(gPowerManager.power_capabilities.wakeupCauses & XPOWER_WAKE_UP_CAUSE_TIMER )
            {

                capability_p->device_info.power_device_info_v1.wakeup_sources |=WAKE_UP_SOURCE_ALARM;
            }
            capability_p->device_info.power_device_info_v1.max_alarm_duration= gPowerManager.power_capabilities.wakeupAlarmDurationMax;

            if(gPowerManager.power_capabilities.wakeupCauses & XPOWER_WAKE_UP_CAUSE_POWER_ON)
            {

                             capability_p->device_info.power_device_info_v1.wakeup_sources |=WAKE_UP_SOURCE_POWER_ON;
            }

            if(gPowerManager.power_capabilities.wakeupCauses & XPOWER_WAKE_UP_CAUSE_FRONTPANEL)
            {

                capability_p->device_info.power_device_info_v1.wakeup_sources |=WAKE_UP_SOURCE_FP;
            }

            if(gPowerManager.power_capabilities.wakeupCauses & XPOWER_WAKE_UP_CAUSE_REMOTE)
            {
                capability_p->device_info.power_device_info_v1.wakeup_sources |=WAKE_UP_SOURCE_IR;
            }

            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_DEBUG_HIGH,"power_capabilities.features[%d]", gPowerManager.power_capabilities.features);

        }while(0);

        osstatus = OSSemPost(gPowerManager.psemp_powercontrol);
        if ( OS_NO_ERR != osstatus )
        {
            POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power control semaphore failed to post 0x%x",gPowerManager.psemp_powercontrol);
        }
    }
    else
    {

        POWER_DBG(FEATURE_POWER_CONTROL,SHIM_LOG_ERROR,"power manager is not initialized");
        status = NOT_OK;
    }

    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"  status = %d ",status);

    return status;

}


#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT  */

HDI_STATUS SHIMPower_ControlOutputs( OPERATING_MODES operatingmode )
{
    int result,i;
    HDI_STATUS retval = OK;

    for(i = 0; setOpModeFuncTable[i] != NULL; i++)
    {
        result = setOpModeFuncTable[i](operatingmode);
        if(result != OK)
        {
            SYS_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "HDISetOperatingMode: setOpModeFuncTable[%d] failed, returned %u\n",
                i, result);
            retval = NOT_OK;
        }
    }

    return retval;
}



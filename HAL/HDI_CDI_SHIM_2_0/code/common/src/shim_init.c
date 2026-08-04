/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  SHIM
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_init.c
*  Author              :
*  Originated          :
*
*  Description         :  Shim initialisation
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:           $$Date:   Sep  2 2008 14:00:00  $
*
******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00676471-Enabling JAVA profiling and FDDBG profiling independently v1.27
CQ=>ULive00751789:PNP Refactoring and  eSATA interface support--v1.49
CQ=>ULive00758287 - Removal of warnings from SHIM2.0 - v1.66
CQ=>ULive00794406=>Middleware changes to support master slave functionality (Clone of ULive00774342) v1.67
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
Removing un-necessary debug - v2.07
CQ=> ULive00979419-Implementation of USB Serial Modem feature support in SHIM - v2.48
CQ=>ULive01138559 - Contig mem logs could not be enabled from SHIM debug infrastructure - v2.49
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive01148252 - SHIM2.0 changes to support boxes with only HD ports and NO analog ports - v2.53
CQ=>ULive01124747- SHIM 2.0 changes for PANORAMA 2.68
CQ=>ULive01265647 - SHIM Power management via power helper support v2.73
CQ=>ULive01268110 - Crash observed on Record LED status update v2.74
CQ=>ULive01276072 - Interface shall be provided in SHIM so that graphics component shall monitor the debug configuration file v2.88
CQ=>ULive01283782 - SHIM 2.0 changes to support Power Management Feature - v2.94, v2.96_CI_224
CQ=>ULive01296519 - Boot up profiling support in SHIM - v3.14_CI_244
CQ=>ULive01291773->Handling of  devices on board where there is no Helper notification CI_254
CQ=>ULive01296519 - Boot up profiling support in SHIM - vCI_266
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
ULive01296506 - Stack profiling and bootup profiling support in ucos CI_274, CI_280
CQ=>ULive01493264 - Request to add the RTC Device API in the SHIM - CI_297
CQ=>ULive01721808-interface for internal storage partition support CI_349
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01946190 - Implementation of Changes for HDMI CEC one touch play and key events.CI_455
CQ=>ULive02061761 - Display Welcome Image using drivers CI_475
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_501
CQ==>ULive02212781 - SWM Support from SHIM CI_537
*/

#include <stdio.h>
#include <stdbool.h>
#include <fcntl.h>
#ifdef BOOTUP_PROFILING_ENABLED
 #include <sys/time.h>
 #include <time.h>
 #include <unistd.h>
 #include <errno.h>
 #include <string.h> /*memcpy*/
 #include <stdbool.h>
#endif
/* HDI Headers */
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "hdisys.h"
#include "ucos.h"
#include "hdidrive.h"
#include "shim_init.h"
#include "shim_debug.h"
#include "swconfig.h"
#include "hdicore.h"
#include "hdivideo.h"
#ifdef SHIM_CONFIG_EIT_CANNING_SUPPORT
#include "apitype.h"

#include "shim_eit_canning.h"
#endif

#ifdef SHIM_INITIALIZE_CDI_DEVICE_BROKER
#include "cdidb.h"
#endif
#include "shim_power.h"
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
#include "nds/xpower.h"
#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT */

#ifdef FEATURE_HWESP
#include "shim_esprocessor.h"
#endif /* FEATURE_HWESP  */

#include <nds/xsystem_mode.h>
#include <sched.h>
#define XSYSTEM_PRIORITY 50
/*
* Why the priority is 50?
* 1. Need to keep prioritywith in system's posix range.
* 2. Checked the posix range as 1 - 99.(using sched_get_priority_min() and sched_get_priority_max())
* 3. also it is recommended to keep the priority as AFM (Application Framework Manager)
*/


/* Following is needed if you want to achieve re-entrant while mounting.
 * Ex: For nvramfs we are using global vars, refer xstore_mount_partition API in storage helper
#ifdef SHIM_ENABLE_FS_MOUNT
#include "osw_fs_mount.h"
#endif
*/

BOOLEAN bInitStatus;

/*************************/
/*  FUNCTION PROTOTYPES  */
/*************************/
#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
#ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
extern HDI_STATUS SHIMSetStandbyMode(DEVICE_NO deviceNo,int standby_mode);
#endif /*!SHIM_CONFIG_POWER_HELPER_SUPPORT*/
#endif/*SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT*/

#ifdef SHIM_ENABLE_BSLCOMM_DEVICE_SUPPORT
extern HDI_STATUS BslcommInit(void);
#endif

HDI_STATUS NvramInit(void);
HDI_STATUS DemuxInit(void);
HDI_STATUS AOInit(void);
HDI_STATUS VOInit(void);
HDI_STATUS UIOInit(void);
HDI_STATUS DecodersInit(void);
HDI_STATUS TranscodersInit(void);
static void shim_identify_endian(void);

#ifdef METRO_IP_TUNING
    HDI_STATUS IPFrontEndInit(void);
#else
    HDI_STATUS FrontEndInit(void);
#endif

    HDI_STATUS HDI2MSInit(void);

#ifdef SHIM_CONFIG_NUM_SCART_DEVICES
    HDI_STATUS SCARTInit(void);
#endif
#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)|| defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)||defined(SHIM_CONFIG_WIFI_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
    HDI_STATUS OSW_pnp_init();
#endif

#if defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)
    HDI_STATUS modemInit(void);
#endif /* PSTN_MODEM_SUPPORT || SHIM_USB_MODEM_SUPPORT */

#ifdef SHIM_CONFIG_RFMOD_SUPPORT
HDI_STATUS Remod_init(void);
#endif
HDI_STATUS SystemInit(void);
HDI_STATUS AOSetOpMode(OPERATING_MODES mode);
HDI_STATUS VOSetOpMode(OPERATING_MODES mode);
extern HDI_STATUS SHIMPower_ControlOutputs( OPERATING_MODES operatingmode );
extern void DebugMonitorTask(void *pdata);
#ifdef PROFILER_ENABLED
extern int fddbg_init(void);
#endif /*PROFILER_ENABLED*/
extern char *HDI2CDI_GetVersionString(void);
extern const char* GetHDI2CDI_ShimRcsId (void);
extern void CDI_Init(void);
#ifdef SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED
extern HDI_STATUS H2C_OpenSetupTempSens(void);
#endif
HDI_STATUS SHIM_DevicesReOpen   (void );

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
#ifdef SPDIF_SUPPORTED
extern HDI_STATUS SHIMReopenSPDIFDevice(void);
#endif /* SPDIF_SUPPORTED */
#ifdef AUDIO_MIXER_SUPPORTED
extern HDI_STATUS SHIMInitializeAudioMixer(void);
#endif /* AUDIO_MIXER_SUPPORTED */
extern HDI_STATUS SHIM_VIDEOOUT_Device_Setup(void);
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */

extern HDI_STATUS H2C_OpenSetupRTC(void);
extern HDI_STATUS H2C_OpenSetupResetControl(void);
extern HDI_STATUS H2C_ReStartResetControl(void);
extern HDI_STATUS H2C_SetupVersionInfo(void);
extern void CDIP_Init(void);
extern HDI_STATUS PowerDevInit(void);
extern HDI_STATUS SHIMSetStandbyMode(DEVICE_NO deviceNo,int standby_mode);
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
extern HDI_STATUS PowerManagerInit ( void );
HDI_STATUS SHIMPowerSetStandbyMode(int standby_mode);
#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT */
static void shim_identify_endian(void);
bool shim_is_big_endian(void);

#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
extern HDI_STATUS SHIMPanoramaInit(void);
#endif

#ifdef SHIM_CONFIG_RS232_SUPPORTED
extern HDI_STATUS RS232Init(void);

#endif

#if defined(SHIM_CONFIG_WIFI_SUPPORT) && !defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
extern HDI_STATUS OSW_pnp_wifi_init(void);
#endif
HDI_STATUS HDIAVInit (void);
extern HDI_STATUS SHIMOpenAllSDCinch(void);

#ifdef SHIM_HDMI_CEC_SUPPORT
extern HDI_STATUS SHIM_hdmiCEC_standby(BOOLEAN);
#endif   /*SHIM_HDMI_CEC_SUPPORT*/
extern void SHIMReadDeviceConfig(void);

#ifdef SHIM_INITIALIZE_SWM_DEVICE
    extern void SWMDrvCtrlInit (void);
#endif


/**********************/
/*  GLOBAL VARIABLES  */
/**********************/
BOOLEAN IsBoxWakupFromPstandbySuspend = FALSE;
BOOLEAN gIsDeviceShared = FALSE;

#ifdef BOOTUP_PROFILING_ENABLED
     #define MAX_NUM_HDIINIT_TASKS 16

     typedef struct _HDI_init_tasks
     {
     	unsigned char* taskname;
     	int taskindex;
     	int timeTaken;
     }HDI_init_tasks;

     HDI_init_tasks hdi_task_info[MAX_NUM_HDIINIT_TASKS];
     static int taskindex;
     char* funcName;

     char* initFuncTable_str[] =
     {
      #ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
      #ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
         "PowerDevInit",
     #elif defined(SHIM_CONFIG_POWER_HELPER_SUPPORT)
         "PowerManagerInit",
     #endif /*!SHIM_CONFIG_POWER_HELPER_SUPPORT*/
     #endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT */
         "NvramInit",
         "DemuxInit",
         "AOInit",
         "VOInit",
         "UIOInit",
#ifdef FEATURE_HWESP
         "SHIM_ESProcessor_Init",
#endif /* FEATURE_HWESP */
         "DecodersInit",
         "TranscodersInit",
     #ifdef METRO_IP_TUNING
         "IPFrontEndInit",
     #else
         "FrontEndInit",
     #endif
         "HDI2MSInit",
     #ifdef SHIM_CONFIG_NUM_SCART_DEVICES
         "SCARTInit",
     #endif /* SHIM_CONFIG_NUM_SCART_DEVICES */
     #ifdef SHIM_CONFIG_RFMOD_SUPPORT
         "Remod_init",
     #endif /* SHIM_CONFIG_RFMOD_SUPPORT */
     #if defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)
         "modemInit",
     #endif /* PSTN_MODEM_SUPPORT || USB_MODEM_SUPPORT */
     #if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)|| defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
        "OSW_pnp_init",
     #endif

    #if defined(SHIM_CONFIG_WIFI_SUPPORT) && !defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
     "OSW_pnp_wifi_init",
    #endif

/* Following is needed if you want to achieve re-entrant while mounting.
 * Ex: For nvramfs we are using global vars, refer xstore_mount_partition API in storage helper
    #ifdef SHIM_ENABLE_FS_MOUNT
     "OSW_StoreFileSystemInit",
    #endif
*/

     #ifdef SHIM_CONFIG_PANORAMA_SUPPORT
     	"SHIMPanoramaInit",
     #endif

     "SystemInit",
#ifdef SHIM_ENABLE_BSLCOMM_DEVICE_SUPPORT
         "BslcommInit",
#endif
     };
#endif

static InitFunc_t initFuncTable[] ={
 #ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
 #ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
    PowerDevInit,
#elif defined(SHIM_CONFIG_POWER_HELPER_SUPPORT)
    PowerManagerInit,
#endif /*!SHIM_CONFIG_POWER_HELPER_SUPPORT*/
#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT */
    NvramInit,
    DemuxInit,
    AOInit,
    VOInit,
    UIOInit,
#ifdef FEATURE_HWESP
    SHIM_ESProcessor_Init,
#endif /* FEATURE_HWESP */
    DecodersInit,
#ifdef SHIM_TRANSCODING_FEATURE
    TranscodersInit,
#endif /* SHIM_TRANSCODING_FEATURE */
#ifdef METRO_IP_TUNING
    IPFrontEndInit,
#else
    FrontEndInit,
#endif
    HDI2MSInit,
#ifdef SHIM_CONFIG_NUM_SCART_DEVICES
    SCARTInit,
#endif /* SHIM_CONFIG_NUM_SCART_DEVICES */
#ifdef SHIM_CONFIG_RFMOD_SUPPORT
    Remod_init,
#endif /* SHIM_CONFIG_RFMOD_SUPPORT */
#if defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)
    modemInit,
#endif /* PSTN_MODEM_SUPPORT || USB_MODEM_SUPPORT */
#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)|| defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
   OSW_pnp_init,
#endif

#if defined(SHIM_CONFIG_WIFI_SUPPORT) && !defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
  OSW_pnp_wifi_init,
#endif

/* Following is needed if you want to achieve re-entrant while mounting.
 * Ex: For nvramfs we are using global vars, refer xstore_mount_partition API in storage helper
#ifdef SHIM_ENABLE_FS_MOUNT
 OSW_StoreFileSystemInit,
#endif
*/

#ifdef SHIM_CONFIG_PANORAMA_SUPPORT
	SHIMPanoramaInit,
#endif
#ifdef SHIM_CONFIG_RS232_SUPPORTED
	RS232Init,
#endif
    SystemInit,
#ifdef SHIM_ENABLE_BSLCOMM_DEVICE_SUPPORT
    BslcommInit,
#endif
    NULL
};

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
static InitFunc_t ReOpenFuncTable[] ={
	NvramInit,
#ifdef SPDIF_SUPPORTED
	SHIMReopenSPDIFDevice,
#endif /* SPDIF_SUPPORTED */
#ifdef AUDIO_MIXER_SUPPORTED
	SHIMInitializeAudioMixer,
#endif /* AUDIO_MIXER_SUPPORTED */
	SHIM_VIDEOOUT_Device_Setup,
	UIOInit,
	DecodersInit,
	FrontEndInit,
#ifdef SHIM_CONFIG_NUM_SCART_DEVICES
     SCARTInit,
#endif /* SHIM_CONFIG_NUM_SCART_DEVICES */
#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)|| defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)||defined(SHIM_CONFIG_INTERNAL_HDD_NOTIFY)
   OSW_pnp_init,
#endif
#if defined(SHIM_CONFIG_WIFI_SUPPORT) && !defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
     OSW_pnp_wifi_init,
#endif
	SystemInit,
    	NULL
};
char* ReOpenFuncTableStr[] ={
	"Nvram",
#ifdef SPDIF_SUPPORTED
	"SPDIF",
#endif /* SPDIF_SUPPORTED */
#ifdef AUDIO_MIXER_SUPPORTED
	"AudioMixer",
#endif /* AUDIO_MIXER_SUPPORTED */
	"Video Out",
	"UIOInit",
	"Decoders",
	"FrontEnd",
#ifdef SHIM_CONFIG_NUM_SCART_DEVICES
     "SCART",
#endif /* SHIM_CONFIG_NUM_SCART_DEVICES */
#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)|| defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)
   "OSW_pnp_init",
#endif
#if defined(SHIM_USB_HOTPLUG_SUPPORT) || defined(SHIM_ESATA_SUPPORT)|| defined(SHIM_CONFIG_PANORAMA_HDD_SUPPORT)
   "OSW_pnp_init",
#endif
#if defined(SHIM_CONFIG_WIFI_SUPPORT) && !defined(SHIM_USB_HOTPLUG_WIFI_SUPPORT)
     "wifi_init",
#endif
	"System Reinit",
#ifdef SHIM_ENABLE_BSLCOMM_DEVICE_SUPPORT
    "BslcommInit",
#endif
	NULL
};
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */

OPERATING_MODES f_operatingMode;
extern ULONG DebugTaskStack[SHIM_DEBUG_TASK_STACK_SIZE/ 4];
#if defined(SHIM_HDMI_CEC_SUPPORT) && defined(SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP)
/* Skip sending HDMI-CEC standby commands during STB bootup. */
extern BOOLEAN skip_cec_cmd_on_bootup ;
#endif
/**************************/
/*  FUNCTION DEFINITIONS  */
/**************************/


static int big_endian = -1;
#ifdef SHIM_CONFIG_XSYSTEM_MODE_HELPER_SUPPORT
static int f_isXsystemModeInit = FALSE;
#endif
/* Identify the endianess of the system */
static void shim_identify_endian(void)
{
    unsigned char  *val_8;
    unsigned short  val_16 = 0xFF00;


    val_8 = (unsigned char  *)&val_16;

    if (*val_8 == 0xFF)
    {
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"System is BIG Endian\n");
        big_endian = TRUE;
    }
    else
    {
        VBI_DBG(FEATURE_VBI_CONFIG,SHIM_LOG_DEBUG_HIGH,"System is Little Endian\n");
        big_endian = FALSE;
    }
}

/* returns the endianess of the system */
bool shim_is_big_endian(void)
{
    return big_endian;
}


/****************************************************************************/
/*  FUNCTION    :   HDIInit()                                               */
/*  DESCRIPTION :   This function enables to control the overall            */
/*                  initialisation of driver layer on start up              */
/*  INPUTS      :   None                                                    */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   self_test_result_p  : Selftest result                   */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success                                            */
/*                  NOT_OK                                                  */
/*                  PARAMETER_ERROR                                         */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core                                                    */
/****************************************************************************/

#ifdef SHIM_INITIALIZE_MASTER_SLAVE_DEVICE
extern void MasterSlave_Init (void *);
#endif

#ifdef BOOTUP_PROFILING_ENABLED
HDI_STATUS HDIInit (ULONG *self_test_result_p)
{
#ifndef SYSTEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined SYSTEM_ACTIVE
    return NOT_OK;
#else /*real driver */
    HDI_STATUS retval = OK;
    HDI_STATUS result;
    int        i;
    SYS_DBG(ALL_FEATURES,SYS_NTRY, "");
    SYS_DBG(ALL_FEATURES,SYS_MSG, "###################################\n");
    SYS_DBG(ALL_FEATURES,SYS_MSG, "HDIInit\n");
    SYS_DBG(ALL_FEATURES,SYS_MSG, "HDI2CDI version Information: %s, \n", HDI2CDI_GetVersionString());
    SYS_DBG(ALL_FEATURES,SYS_MSG, "HDI2CDI RCSID Information: %s, \n",GetHDI2CDI_ShimRcsId());
    SYS_DBG(ALL_FEATURES,SYS_MSG, "###################################\n");

    /* do parameter checking here */
    if(self_test_result_p == NULL)
    {
        return PARAMETER_ERROR;
    }

    retval = SHIMInitializeXsystemMode();
    if(retval == OK)
    {
        PROFILING_TIME_DECLARATION_HDI(hdi_prev_time,hdi_curr_time,hdi_diff_time,hdi_taskname);
        PROFILING_GET_START_TIME_HDI(hdi_prev_time);

        shim_identify_endian();

        PROFILING_UPDATE_INITIALISATION_TIME_HDI(hdi_prev_time,hdi_curr_time,hdi_diff_time,"shim_identify_endian");

        /* Initialize CDIP Service */

        PROFILING_GET_START_TIME_HDI(hdi_prev_time);

        CDIP_Init();

        PROFILING_UPDATE_INITIALISATION_TIME_HDI(hdi_prev_time,hdi_curr_time,hdi_diff_time,"CDIP_Init");

#ifdef SHIM_INITIALIZE_CDI_DEVICE_BROKER
        /* Initialise the CDI Device Broker */

        PROFILING_GET_START_TIME_HDI(hdi_prev_time);

        CDIDB_Initialize();

        PROFILING_UPDATE_INITIALISATION_TIME_HDI(hdi_prev_time,hdi_curr_time,hdi_diff_time,"CDIDB_Initialize");


#endif

#ifdef PROFILER_ENABLED

        PROFILING_GET_START_TIME_HDI(hdi_prev_time);

        fddbg_init();

        PROFILING_UPDATE_INITIALISATION_TIME_HDI(hdi_prev_time,hdi_curr_time,hdi_diff_time,"fddbg_init");


#endif /*PROFILER_ENABLED*/
#ifdef SHIM_RUNTIME_DEBUG_SUPPORT

        PROFILING_GET_START_TIME_HDI(hdi_prev_time);

        shim_create_debug_task();

        PROFILING_UPDATE_INITIALISATION_TIME_HDI(hdi_prev_time,hdi_curr_time,hdi_diff_time,"shim_create_debug_task");


#endif

        for(i = 0; initFuncTable[i] != NULL; i++)
        {


        PROFILING_GET_START_TIME_HDI(hdi_prev_time);

        result = initFuncTable[i]();
        if(result != OK)
        {
             SYS_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "HDIInit: initFuncTable[%d] failed, returned %u\n", i, result);
             retval = NOT_OK;
        }

        funcName = initFuncTable_str[i];
        PROFILING_UPDATE_INITIALISATION_TIME_HDI(hdi_prev_time,hdi_curr_time,hdi_diff_time,funcName);

        }

#ifdef CALL_CDI_INIT

        PROFILING_GET_START_TIME_HDI(hdi_prev_time);

        CDI_Init();

        PROFILING_UPDATE_INITIALISATION_TIME_HDI(hdi_prev_time,hdi_curr_time,hdi_diff_time,"CDI_Init");


#endif

#ifdef SHIM_INITIALIZE_MASTER_SLAVE_DEVICE
#ifndef SHIM_INITIALIZE_CDI_DEVICE_BROKER
#error FEATURE_CDI_DEVICE_BROKER:=used is not set
#endif
        /* Initialize MasterSlave Initialization */

        PROFILING_GET_START_TIME_HDI(hdi_prev_time);

        MasterSlave_Init(NULL);

        PROFILING_UPDATE_INITIALISATION_TIME_HDI(hdi_prev_time,hdi_curr_time,hdi_diff_time,"MasterSlave_Init");

#ifdef SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT
        PowerManager_RegisterCallback(0, SHIMHandleCDIDevices);
#endif
#endif
    }
     SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning %d\n", retval);
     return retval;
#endif /*real driver*/
}


#else
HDI_STATUS HDIInit (ULONG *self_test_result_p)
{
#ifndef SYSTEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined SYSTEM_ACTIVE
    return NOT_OK;
#else /*real driver */
    HDI_STATUS retval = OK;
    HDI_STATUS result;
    int        i;
    SYS_DBG(ALL_FEATURES,SYS_NTRY, "");
    SYS_DBG(ALL_FEATURES,SYS_MSG, "###################################\n");
    SYS_DBG(ALL_FEATURES,SYS_MSG, "HDIInit\n");
    SYS_DBG(ALL_FEATURES,SYS_MSG, "HDI2CDI version Information: %s, \n", HDI2CDI_GetVersionString());
    SYS_DBG(ALL_FEATURES,SYS_MSG, "HDI2CDI RCSID Information: %s, \n",GetHDI2CDI_ShimRcsId());
    SYS_DBG(ALL_FEATURES,SYS_MSG, "###################################\n");

    /* do parameter checking here */
    if(self_test_result_p == NULL)
    {
        return PARAMETER_ERROR;
    }
    retval = SHIMInitializeXsystemMode();
    if(retval == OK)
    {
        shim_identify_endian();

        /* Initialize CDIP Service */
        CDIP_Init();

#ifdef SHIM_INITIALIZE_CDI_DEVICE_BROKER
        /* Initialise the CDI Device Broker */
        CDIDB_Initialize();
#endif

        if(!bInitStatus)
        {
#ifdef PROFILER_ENABLED
            fddbg_init();
#endif /*PROFILER_ENABLED*/
#ifdef SHIM_RUNTIME_DEBUG_SUPPORT
            shim_create_debug_task();
#endif
#ifdef SHIM_CONFIG_EIT_CANNING_SUPPORT
            shim_create_eit_canning_task();
#endif
        }

        SHIMReadDeviceConfig();
        for(i = 0; initFuncTable[i] != NULL; i++)
        {
            result = initFuncTable[i]();
            if(result != OK)
            {
                SYS_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "HDIInit: initFuncTable[%d] failed, returned %u\n", i, result);
                retval = NOT_OK;
            }
        }

#ifdef CALL_CDI_INIT
        CDI_Init();
#endif

#ifdef SHIM_INITIALIZE_SWM_DEVICE
        SWMDrvCtrlInit ();
#endif


#ifdef SHIM_INITIALIZE_MASTER_SLAVE_DEVICE
#ifndef SHIM_INITIALIZE_CDI_DEVICE_BROKER
#error FEATURE_CDI_DEVICE_BROKER:=used is not set
#endif
        /* Initialize MasterSlave Initialization */
        MasterSlave_Init(NULL);
#endif

#ifdef SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT
        PowerManager_RegisterCallback(0, SHIMHandleCDIDevices);
#endif
    }
    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning %d\n", retval);
    return retval;
#endif /*real driver*/

}
#endif

HDI_STATUS HDIAVInit (void)
{
	InitFunc_t AVinitFuncTable[] ={NvramInit,AOInit, VOInit, NULL};
	HDI_STATUS HDIStatus = OK;
	int init_index;

	SYS_DBG(ALL_FEATURES,SYS_NTRY, "");

     bInitStatus = TRUE;

#ifdef PROFILER_ENABLED
        fddbg_init();
#endif /*PROFILER_ENABLED*/

#ifdef SHIM_RUNTIME_DEBUG_SUPPORT
    shim_create_debug_task();
#endif  /* SHIM_RUNTIME_DEBUG_SUPPORT */

	for(init_index=0; AVinitFuncTable[init_index] != NULL; init_index++)
	{
		HDIStatus = AVinitFuncTable[init_index]();

		if( OK != HDIStatus)
		{
	            SYS_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "HDIAVInit: AVinitFuncTable[%d] failed, HDIStatus %u\n", init_index, HDIStatus);
	            HDIStatus = NOT_OK;
	            break;
	     }
     }

     SHIMOpenAllSDCinch();

     SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "HDIStatus %d\n", HDIStatus);
	return HDIStatus;
}

/****************************************************************************/
/*  FUNCTION    :   HDISetOperatingMode()                                   */
/*  DESCRIPTION :   This function enables control of the STB operating mode */
/*  INPUTS      :   mode    :   Operating mode to be selected               */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success                                            */
/*                  NOT_OK                                                  */
/*                  PARAMETER_ERROR                                         */
/*                  HARDWARE_RESTRICTION                                    */
/*  NOTES       :   None                                                    */
/*  Called By   :   Core                                                    */
/****************************************************************************/
HDI_STATUS HDISetOperatingMode (OPERATING_MODES mode)
{
#ifndef SYSTEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined SYSTEM_ACTIVE
    return NOT_OK;
#else /*real driver */
    HDI_STATUS retval = OK;

#ifdef RFB_SERVER
    static int rfb_done = 0;

    if (!rfb_done)
    {
        rfb_server_setup();

        rfb_done = 1;
    }
#endif
    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "HDISetOperatingMode: Called mode=%d\n", mode);

    switch(mode)
    {
        case NORMAL_MODE:
            f_operatingMode = NORMAL_MODE;
            break;
        case STANDBY_MODE:
            f_operatingMode = STANDBY_MODE; /*Active Standby Mode*/
            break;
        case PASSIVE_STANDBY_MODE:
#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
#ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
             retval= SHIMSetStandbyMode(0,PASSIVE_STANDBY_MODE);
#elif defined(SHIM_CONFIG_POWER_HELPER_SUPPORT)
			f_operatingMode = PASSIVE_STANDBY_MODE;
#else
            return HARDWARE_RESTRICTION;
#endif
#endif
		  IsBoxWakupFromPstandbySuspend = TRUE;
            break;
        case SHUTDOWN_MODE:
#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
#ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
             retval= SHIMSetStandbyMode(0,SHUTDOWN_MODE);
#elif defined(SHIM_CONFIG_POWER_HELPER_SUPPORT)
			f_operatingMode = SHUTDOWN_MODE;
#else
            return HARDWARE_RESTRICTION;
#endif
#endif
            break;
        default:
    		 SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Invalid standby mode:%d returning PARAMETER_ERRORd\n", mode);
            return PARAMETER_ERROR;
    }

#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
	retval = SHIMPowerSetStandbyMode(f_operatingMode);
#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT */

#ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
	retval = SHIMPower_ControlOutputs(f_operatingMode);
#endif /* !SHIM_CONFIG_POWER_HELPER_SUPPORT */

#ifdef SHIM_HDMI_CEC_SUPPORT
        if(f_operatingMode == NORMAL_MODE)
        {
			SHIM_hdmiCEC_standby(FALSE);
#ifdef SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP
			/* If the STB boots in normal mode, reset the flag to FALSE to allow
			   subsequent CEC commands to be sent to the TV. */
			skip_cec_cmd_on_bootup = FALSE;
#endif
		}

#endif   /*SHIM_HDMI_CEC_SUPPORT*/
    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning %d\n", retval);
    return retval;
#endif /*real driver*/
}

/****************************************************************************/
/*  FUNCTION    :   SystemInit()                                            */
/*  DESCRIPTION :   Initialise the system                                   */
/*  INPUTS      :   None                                                    */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success                                            */
/*                  NOT_OK                                                  */
/*  NOTES       :   None                                                    */
/*  Called By   :   Core                                                    */
/****************************************************************************/

HDI_STATUS SystemInit(void)
{
    HDI_STATUS  retval          = OK;

    SYS_DBG(ALL_FEATURES,SYS_NTRY, "");

    SYS_DBG(ALL_FEATURES,SYS_MSG, "############\n");
    SYS_DBG(ALL_FEATURES,SYS_MSG, "SystemInit: \n");
    SYS_DBG(ALL_FEATURES,SYS_MSG, "############\n");

#ifdef SHIM_RESET_CONTROL_DEVICE_SUPPORTED
    retval |= H2C_OpenSetupResetControl();
    if (IsBoxWakupFromPstandbySuspend)
    {
        retval |= H2C_ReStartResetControl();
    }
#endif

#ifdef SHIM_TEMPERATURE_SENSOR_DEVICE_SUPPORTED
    retval |= H2C_OpenSetupTempSens();
#endif

#ifdef VERSION_INFO_SUPPORTED
    retval |= H2C_SetupVersionInfo();
#endif

	H2C_OpenSetupRTC();

    f_operatingMode = STANDBY_MODE;

    SYS_DBG(ALL_FEATURES,SYS_MSG, "############\n");
    SYS_DBG(ALL_FEATURES,SYS_MSG, "SystemInit: STANDBY_MODE \n");
    SYS_DBG(ALL_FEATURES,SYS_MSG, "############\n");

    SYS_DBG(ALL_FEATURES,SYS_XIT, "returning %d\n", retval);
	CreateFHReadSemaphone();
    return retval;
}


#ifdef BOOTUP_PROFILING_ENABLED

void UpdateHdiInitTimeDifference(int tdiff,char* tskname)
{
	hdi_task_info[taskindex].timeTaken= tdiff;
	hdi_task_info[taskindex].taskname = tskname;
	hdi_task_info[taskindex].taskindex = taskindex;
	taskindex++;
}

void Debug_PrintHdiInit()
{
	int findex;
	BOOTUP_DBG((UCOS_FILE_LINE, "Debug_PrintHdiInit", "*************************************************************************\n"));
	BOOTUP_DBG((UCOS_FILE_LINE, "Debug_PrintHdiInit", "***********HDIINIT TASKS ENTER*******************************************\n"));
	BOOTUP_DBG((UCOS_FILE_LINE, "Debug_PrintHdiInit", "\t|CurrentTick|\t\t\t|FunctionName|\t\t|InitTime.[ms]|\n"));
	for(findex=0;findex<taskindex;findex++)
	{
		BOOTUP_DBG((UCOS_FILE_LINE, "Debug_PrintHdiInit", "\t|%ld|\t\t%25s|\t\t\t\t|%5d|\n",OSTimeGet(),hdi_task_info[findex].taskname,hdi_task_info[findex].timeTaken));
	}
	BOOTUP_DBG((UCOS_FILE_LINE, "Debug_PrintHdiInit", "***********HDIINIT TASKS EXIT*******************************************\n"));
	BOOTUP_DBG((UCOS_FILE_LINE, "Debug_PrintHdiInit", "************************************************************************\n"));
}
#endif

HDI_STATUS SHIM_DevicesReOpen (void )
{
#ifndef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS HDIStatus = OK;
    int LoopCnt;
    POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");
    HDIStatus = SHIMInitializeXsystemMode();
    if(HDIStatus == OK)
    {
        for( LoopCnt = 0; ReOpenFuncTable[LoopCnt] != NULL; LoopCnt++)
        {
            POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_DEBUG_HIGH,"ReOpenFunc[%s]",ReOpenFuncTableStr[LoopCnt] );
            HDIStatus = ReOpenFuncTable[LoopCnt]();
            if( OK != HDIStatus )
            {
                POWER_DBG(FEATURE_POWER_REST_ALL,SHIM_LOG_ERROR,"ReOpenFunc[%s] Failed", ReOpenFuncTableStr[LoopCnt]);
                HDIStatus = NOT_OK;
            }
        }
    }
    else
    {
        POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_INTERNAL_EXIT," SHIMInitializeXsystemMode = %s ", ((HDIStatus == OK)?"SUCCESS":"ERROR"));
    }
    POWER_DBG(FEATURE_POWER_CONFIG,SHIM_LOG_INTERNAL_EXIT," HDIStatus = %s ", ((HDIStatus == OK)?"SUCCESS":"ERROR"));
    return HDIStatus;
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
}

/*
* Description : Initialize the System mode API library.
*
* Prerequisites : The API library has not previously been initialized,
*               or the API library has been terminated prior to being
*               initialized again. Initialize the System mode API library.
*               If the library creates any threads, these shall run at
*               the specified priority.
*
* Return:        0 to indicate success, or -1 to indicate an error with errno
*               set to one of the following error conditions:
*
*                ENOMEM - Insufficient memory to complete the operation.
*/
HDI_STATUS SHIMInitializeXsystemMode(void)
{
    HDI_STATUS hdiStatus = OK;
#ifdef SHIM_CONFIG_XSYSTEM_MODE_HELPER_SUPPORT
    int32_t status = NOT_OK;

    if(f_isXsystemModeInit == FALSE)
    {
        int posixPriorityMin = sched_get_priority_min(SCHED_FIFO);
        int posixPriorityMax = sched_get_priority_max(SCHED_FIFO);
        if(XSYSTEM_PRIORITY >= posixPriorityMin &&
            XSYSTEM_PRIORITY <= posixPriorityMax)
        {
            status = xsystem_mode_initialize(XSYSTEM_PRIORITY);
            if(status == OK)
            {
                status = xsystem_mode_setmode(XSYSTEM_APP_MODE);
                if(status == OK)
                {
                    f_isXsystemModeInit = TRUE;
                }
                else
                {
                    SYS_DBG(ALL_FEATURES, SHIM_LOG_ERROR," xsystem_mode_setmode = %s errno %u", (status == OK)?"SUCCESS":"ERROR", errno);
                }
            }
            else
            {
                SYS_DBG(ALL_FEATURES, SHIM_LOG_ERROR," xsystem_mode_initialize = %s errno %u", (status == OK)?"SUCCESS":"ERROR", errno);
            }
        }
        else
        {
            SYS_DBG(ALL_FEATURES, SHIM_LOG_ERROR," Priority %d is not in posix range[%d - %d]", XSYSTEM_PRIORITY, posixPriorityMin , posixPriorityMax);
        }
    }
    else
    {
        SYS_DBG(ALL_FEATURES, SHIM_LOG_ERROR,"xsystem_mode_setmode is already initialized");
    }
    hdiStatus = status == OK ? OK :NOT_OK;
#endif
    return hdiStatus;
}
/*
* Description : Terminate the System Mode library.
* Prerequisites : The API library has been previously initialized and not been
*               terminated by a call to this function.Release all resources
*               allocated by the library.
*
* Return :      0 to indicate success, or -1 to indicate an error with errno
*               set to one of the following error conditions:

*               ENOMEM - Insufficient memory to complete the operation.
*/
HDI_STATUS SHIMTerminateXsystemMode(void)
{
    HDI_STATUS hdiStatus = OK;
#ifdef SHIM_CONFIG_XSYSTEM_MODE_HELPER_SUPPORT
    int32_t status = NOT_OK;

    if(f_isXsystemModeInit == TRUE)
    {
        int32_t status = xsystem_mode_terminate();
        if(status == OK)
        {
            f_isXsystemModeInit = FALSE;
        }
        else
        {
            SYS_DBG(ALL_FEATURES, SHIM_LOG_ERROR," xsystem_mode_terminate = %s errno %u", (status == OK)?"SUCCESS":"ERROR", errno);
        }
    }
    else
    {
        SYS_DBG(ALL_FEATURES, SHIM_LOG_ERROR," f_isXsystemModeInit = FALSE");
    }
    hdiStatus = status == OK ? OK :NOT_OK;
#endif
    return hdiStatus;
}
/*
* Description : Set the required STB system mode to the System mode library.
* Prerequisites : The API library has been initialized.
* Parameters : systemMode   uint32_t  Input: The system mode to be prepared.
*                One of XSYSTEM_* modes as following
*
*               The state of the platform is system app mode.
*               #define XSYSTEM_APP_MODE    (0x00000001U)
*               The state of the platform is external app mode.
*               #define XSYSTEM_EXTERNAL_APP_MODE   (0x00000002U)
*
* Return :      0 to indicate success, or -1 to indicate an error with errno
*               set to one of the following error conditions:

*               ENOMEM - Insufficient memory to complete the operation.
*
* Note: if the same systemMode is called again, with current code, we are sending it to helpers.
*
*/
HDI_STATUS HDISHIM_SwitchXsystemMode(uint32_t systemMode)
{
    HDI_STATUS hdiStatus = OK;
#ifdef SHIM_CONFIG_XSYSTEM_MODE_HELPER_SUPPORT
    int32_t status = NOT_OK;

    if((f_isXsystemModeInit == TRUE) &&
        (systemMode == XSYSTEM_APP_MODE || systemMode == XSYSTEM_EXTERNAL_APP_MODE))
    {
        status = xsystem_mode_setmode(systemMode);
        if(status != OK)
        {
            SYS_DBG(ALL_FEATURES, SHIM_LOG_ERROR," xsystem_mode_setmode(%u) = %s errno %u", systemMode
                                                                                            ,(status == OK)?"SUCCESS":"ERROR"
                                                                                            , errno);
        }
        else
        {
            SYS_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH," xsystem_mode_setmode(%u) = %s errno %u", systemMode
                                                                                            ,(status == OK)?"SUCCESS":"ERROR"
                                                                                            , errno);
        }
    }
    else
    {
        SYS_DBG(ALL_FEATURES, SHIM_LOG_ERROR," f_isXsystemModeInit  %s systemMode %u", f_isXsystemModeInit? "TRUE" : "FALSE",
                                                                                                systemMode);
    }
    hdiStatus = status == OK ? OK : NOT_OK;
#endif
    return hdiStatus;
}



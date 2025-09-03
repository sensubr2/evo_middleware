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
 *  Project Name       	  :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           	  :  shim_userio.c
 *  Author               	  :
 *  Originated        	  :  16/10/2008
 *
 *  Description        	  :  Implementation of User input and User output devices
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Oct 16 2008 19:09:29  $
 *******************************************************************************/
/*
CQ=>ULive02395434: [MStar] STB is not entering into standby on single key press of reset key - compilation issue for MStar target
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00655047 - SHIM 2.0 :: Unwanted prints from SHIM in release mode - v1.19
CQ=>ULive00663255 - IR Keys do not repond after boot up till front panel key is pressed - v1.22
CQ => ULive00666684 - Multiple Remotes not working - v1.23
CQ=>ULive00667303 - SHIM 2.0:: Feature diversity changes related to User IO to be implemented in main stream
CQ=>ULive00676042 - CLONE of 672152: [S13] RCU selection in EPG is not applied untill reboot 1.27
CQ=>ULive00761304:compilation error when user IO switch support is enabled for the project-v1.46
CQ=>ULive00770929 - [B&R][LAB] Standby LED is turned off after any RCU key press - v1.57
CQ=>ULive00770929 - [B&R][LAB] Standby LED is turned off after any RCU key press - v1.58
CQ=>ULive00854901-Configuration needed from SHIM for the command LED blinking interval-v1.71
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00862761-[Scanning Performance] FTI Scanning takes ~72sec more compared to Phase 310 v1.85
CQ=>ULive00893247 - Compilation Error seen in FP_TEXT_DISPLAY_CLEAR Ioctl call, when compiled in debug mode -v1.90
CQ=>ULive00990377 - Shim enhancement to support Front Panel  Multi Key - v2.17
CQ=>ULive01104414 -  segmentation fault occurs when we tried to load the image with invalid FP MULTIKEY macro in userIO.CFG-v2.22
CQ=>ULive01105670:SHIM support for handling the key events from companion devices v2.37
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01283782 - SHIM 2.0 changes to support Power Management Feature - v2.94
CQ=>ULive01289109 - Avoid IR and FP device open from SHIM for SARFT CI_252
CQ=> ULive01467869 Post a new key event with key state as repeat to Core.Initial changes done v3.29_CI_261
CQ=>ULive01471346 - Led activate/deactivate on signal lock/unlock. CI_265
CQ=>ULive01467869=>Post a new key event with key state as repeat to Core v3.36_CI_268
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
CQ=>Ulive01462600 - ABSS Tuner support to CHINA DTH, vCI_277
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_278
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 (warnings removed)
Warning removal using CQ=>ULive01471113 -  CI_313
CQ=> ULive01718189 - UserKey Task running unexpectedly when entering passive standby CI_332
CQ=>ULive01739760-Changes in SHIM to support the Input Helper CI_370
CQ=>ULive01952651 - Front panel LED behavior is incorrect CI_426_01
CQ=>ULive02068559  - Genie Tool Support: For (IR & FP) Keys and Front End Support (SAT) CI_479
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_509
CQ=>ULive02249467 - Userio configurations are not taken if FP_LED support is not available CI_516
CQ=>ULive01952565 - Support For Swipe Key Functionality CI_539
*/


#include <stdlib.h>
#include "shim_usrio_priv.h"
#include "shim_usrio_inc.h"
#include "swconfig.h"
#ifdef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT
#include "shim_textdisplay.h"
#endif
#include "shim_relay.h"
#include "shim_genie.h"




#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(USERIO_SHIM)
XDEBUG_DEFINE_FILE("shim_usrio.c", USERIO_SHIM)
static const char *shim_ver = "USERIO_SHIM 2.0";
SHIM_XDebugLog(userio,USERIO_SHIM)
#endif

#define SHIM_SWIPE_REMOTE_POLL_PERIOD  200

#ifdef SHIM_CONFIG_NO_PRIVATE_FP_KEY_REPEAT
#define IS_KEY_FP_PRIVATE(key)  ((key >= HDI_EV_FP_KEY_PRIVATE_000) && (key <= HDI_EV_FP_KEY_PRIVATE_255))
#endif /* SHIM_CONFIG_NO_PRIVATE_FP_KEY_REPEAT */

extern BOOLEAN IsBoxWakupFromPstandbySuspend;

#ifdef USR_IO_RF_REMOTE_SUPPORTED
extern HDI_STATUS CloseRFDevice(void);
#endif
/******************************************************************************
 *  Variable declaration
 *******************************************************************************/

extern void SHIMHandle_ProcessSwipeKey(uint32_t MouseKey,int *poll_timer, bool skip);

ULONG TaskUsrKeyStack[USRKEY_STACK_SIZE];

#ifdef FP_LED_BREATH_SUPPORT
#define FP_LED_QUEUE_SIZE   10   /* Number of messages that can be stored in the Queue */

ULONG                       Task_FP_LED_Stack[FP_LED_STACK_SIZE];
static void                 *fp_led_queue[FP_LED_QUEUE_SIZE];
OS_EVENT                    *FP_LED_QUEUE = NULL;
OS_EVENT                    *f_sem_FP_LED_Breath = NULL;/* for signalling purpose */
OS_EVENT                    *fp_breath_state_sem = NULL; /* for protecting the f_fp_led_breath_state */
static LED_BREATH           ledBreath[MAX_LED_CUSTOMIZATIONS];
static int32_t              noOfLEDBreath = 0;
static BOOLEAN              f_triggerBootupLedBreath = FALSE;
#endif /* FP_LED_BREATH_SUPPORT */

#define RF4CE_GENERIC_RW_PRIORITY     (184) /* Front Panel */
#define RF4CE_GENERIC_RW_STACK_SIZE   (2*1024)
ULONG GenericRWStack[RF4CE_GENERIC_RW_STACK_SIZE];

#ifdef USR_IO_FP_LED_SUPPORTED
LED_CUSTOMIZATIONS ledCustomizations[MAX_LED_CUSTOMIZATIONS];
int noOfLEDCustomizations;

User_IO_Config user_IO_LED_Config[MAX_USR_IO_CONFIG_LED_KEYS];
unsigned int user_IO_LED_Config_Len=0;

User_IO_Config user_IO_SPIN_LED_Config[MAX_USR_IO_CONFIG_SPIN_LED_KEYS];
unsigned int user_IO_SPIN_LED_Config_Len=0;
#endif

BOOLEAN        gDisableAutoCmdAtStandby = FALSE;
BOOLEAN        gMapCommandLedToStandby = FALSE;

#ifdef USR_IO_CONFIG_BCA_SUPPORTED
User_IO_Config user_IO_BCA_Config[MAX_USR_IO_CONFIG_BCA_KEYS];
unsigned int user_IO_BCA_Config_Len=0;
#endif

User_IO_Config user_IO_FP_KEY_Config[MAX_USR_IO_CONFIG_FP_KEYS];
unsigned int user_IO_FP_KEY_Config_Len=0;

User_IO_Config user_IO_IR_KEY_Config[MAX_USR_IO_CONFIG_IR_KEYS];
unsigned int user_IO_IR_KEY_Config_Len=0;

User_IO_Config user_IO_RF_CTRL_Config[MAX_USR_IO_CONFIG_IR_KEYS];
unsigned int user_IO_RF_CTRL_Config_Len=0;

User_IO_Config user_IO_RF_KYB_Config[MAX_USR_IO_CONFIG_IR_KEYS];
unsigned int user_IO_RF_KYB_Config_Len=0;

User_IO_Config user_IO_VIRTUAL_Key_Config[MAX_USR_IO_CONFIG_VIRTUAL_KEYS];
unsigned int user_IO_VIRTUAL_Key_Config_Len=0;

User_IO_Config user_IO_DBG_Config[MAX_USR_IO_CONFIG_DBG_KEYS];
unsigned int user_IO_DBG_Config_Len=0;

int    numKeysPressed = 0;
bool  keyDown = false;
/* group key to be notified to core*/
HDI_PL_FP_KEY_GROUP groupKey;
ULONG       hdiKey;
ULONG       *pPayload=NULL;
char        hdiKey_string[USR_O_STR_LEN]="";

#ifdef USR_IO_RF_REMOTE_SUPPORTED
extern SHIM_USERIO_RF_DEVICE gRFRemote;
#endif
#ifdef USR_IO_IR_SUPPORTED
extern SHIM_USERIO_IR_DEVICE gRemote;
#endif
#ifdef USR_IO_FP_KEYS_SUPPORTED
extern SHIM_USERIO_FP_DEVICE gFrontPanel;
#endif
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
extern OS_EVENT *power_sem;
#endif

#ifdef SHIM_GENIE_TOOL_SUPPORT
SHIM_USER_KEY  gUserKey;
#endif /* SHIM_GENIE_TOOL_SUPPORT */

#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
SHIM_BT_KEY  gBTKey;
#endif /* SHIM_BLUETOOTH_DEVICE_SUPPORT */

#ifdef SHIM_EXTERNAL_IR_DEVICE_SUPPORTED
/* Data structure to hold the fd and other information regarding the External IR device.
Used only when Companion devices is supported by the project */
static SHIM_USERIO_EXT_IR_DEVICE gExtIRDevice;
#endif


#if (defined USR_IO_IR_SUPPORTED) || (defined SHIM_EXTERNAL_IR_DEVICE_SUPPORTED) || defined (USR_IO_IR_SUPPORTED)
/* Stores the indexes of the IR device, Front Panel device, external IR device, IR Fifo device from the poll table */
static SHIM_USERIO_POLLFD_TABLE gUsrioPolltable;
#endif

#ifdef SHIM_CONFIG_USR_IO_SSD_SUPPORT
extern SHIM_USERIO_SEGMENTED_DEVICE gSegmentDevice;
#endif
/* to check if MultiKey handling needs to be done in shim or its done in drivers */
bool shimHandlesMultiKey = FALSE;

/*stores all the multi key combinations for a project*/
int **multikey = NULL;

/*Max number of multikey combinations in the project*/
int  maxMultiKeyCombinations = 0;

/*max numbers of keys in any of the mutlikey combination supported*/
int  maxKeysInMultiKey =0;

/*Poll time for the second key in a multikey group, default is 50ms */
int multikeypolltime = 50;

/*IF the event is poster or pending for posting*/
bool keyEventPosted = TRUE;

#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
extern bool g_fe_locked;
OS_EVENT *irkey_sem=NULL;
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/

#ifdef SHIM_CONFIG_USER_INPUT_HELPER
extern HDI_STATUS UserInputInitialise(int priority);
#endif
extern SHIM_RELAY_DEVICE gRelayDevice;;
/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
HDI_STATUS UIOInit(void);
static int OpenFifo( char *filename,int *read_fd, int *write_fd);

/* to fix the warning type [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
HDI_STATUS SHIM_USERIO_WriteFifo (char acUserio_Fifo_buf[]);
#if (defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_BLUETOOTH_DEVICE_SUPPORT))
static HDI_STATUS SHIM_USERIO_ReadFifo ( char acUserio_Fifo_buf[ ] );
#ifdef SHIM_CONFIG_USR_IO_SWITCH_SUPPORT
extern HDI_STATUS SHIM_SWITCH_WriteFifo (char acSwitch_Fifo_buf[]);
#endif /* SHIM_CONFIG_USR_IO_SWITCH_SUPPORT */
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
#else
#if (defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_BLUETOOTH_DEVICE_SUPPORT))
static HDI_STATUS SHIM_USERIO_ReadFifo ( char acUserio_Fifo_buf[ ] );
HDI_STATUS SHIM_USERIO_WriteFifo (char acUserio_Fifo_buf[]);
#ifdef SHIM_CONFIG_USR_IO_SWITCH_SUPPORT
extern HDI_STATUS SHIM_SWITCH_WriteFifo (char acSwitch_Fifo_buf[]);
#endif /* SHIM_CONFIG_USR_IO_SWITCH_SUPPORT */
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
#endif

HDI_STATUS get_Remote_Count_Value(unsigned long HDI_Remote_Val,unsigned long *CDI_Remote_Val);
HDI_STATUS getHDI_FP_KeyValue(unsigned short cdiKey,unsigned long *pHdiKey, char *hdiString);
HDI_STATUS getCDI_DBG_Value(unsigned long HDI_DBG_Val,unsigned long *CDI_DBG_Val);
HDI_STATUS getCDI_FP_LED_Value(unsigned long HDI_LED_Val,unsigned long *CDI_LED_Val);
HDI_STATUS getCDI_FP_SPIN_LED_Value(unsigned long HDI_LED_Val,unsigned long *CDI_LED_Val);
HDI_STATUS getCDI_BCA_Value(unsigned long HDI_BCA_Val,unsigned long *CDI_BCA_Val);
void swap_user_IO_Keys(User_IO_Config *user_IO_KEY_Config, int low, int high);
void sort_CDIkeys(User_IO_Config *user_IO_KEY_Config, int beg, int end);
void sort_HDIkeys(User_IO_Config *user_IO_KEY_Config, int beg, int end);
int ParseBufferForPattern(char *buf);
int ParseBufferForHDICDIPairs(char *buf, char *hdistring, char *cdistring);
int ParseBufferForMultiKeyCombination(char *buf, char *hdistring, char *multikeystring);
int ParseStringForMultiKeys(char *buf, int  *multikeys);

LED_TYPE getLEDType(char *ledStr);
int CopyHDICDIValuePairs(User_IO_Config *uConfig,char *hdistring,char *cdistring);
void Map_IR_HDICDI_Values(void);
void Map_FP_HDICDI_Values(void);
void Map_RF_CTRL_HDICDI_Values(void);
void Map_RF_KYB_HDICDI_Values(void);
void Map_BCA_HDICDI_Values(void);
void Map_LED_HDICDI_Values(void);
void Map_HDI_LED_HDICDI_Values(void);
void Map_DBG_HDICDI_Values(void);
void Map_HDI_LED_CUST_HDICDI_Values(void);
HDI_STATUS ReadUserIO_Config(void);
void SendKeyRepeatToCORE(void);
int subscribeforPoll(struct pollfd *pollfds);
void Map_FP_HDICDI_Values(void);
void Map_BCA_HDICDI_Values(void);
void Map_LED_HDICDI_Values(void);
void Map_HDI_LED_HDICDI_Values(void);
void Map_DBG_HDICDI_Values(void);
void Map_RELAY_DEVICE_HDICDI_Values(char *, char *);

#ifdef USR_IO_FP_LED_SUPPORTED
int ParseBufferForLedCustomization(char *buf, LED_CUSTOMIZATIONS *ledCust);
#endif
#if defined(USR_IO_IR_SUPPORTED) || defined(USR_IO_FP_KEYS_SUPPORTED)
void SendKeyRepeatToCORE(void);
#endif

#ifdef SHIM_EXTERNAL_IR_DEVICE_SUPPORTED
static int32_t SHIM_CreateExternalDevice(char *filename);
#endif

void SendKeyToCORE(void);

#if (defined(USR_IO_IR_SUPPORTED) || defined(USR_IO_FP_KEYS_SUPPORTED))&&(!defined (SHIM_CONFIG_USER_INPUT_HELPER))

static void UserKeyTask(void *pdata);
#endif

extern void processIRKey(struct pollfd *key_fd,int *poll_timer);
#ifdef SHIM_BLUETOOTH_HID_KEY_SUPPORT
extern int processHIDKey(struct pollfd *key_fd);
#endif
#ifdef USR_IO_RF_REMOTE_SUPPORTED
extern HDI_STATUS SHIM_GetRFControlDeviceEvents();
extern HDI_STATUS SHIM_ProcessMSOEvent();
extern void processRFKey(int *poll_timer);
#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
extern HDI_STATUS OpenRFHIDDevice(void);
extern void processHIDEvent(void);
#endif
#endif
extern void processFPKey(struct pollfd *pollfds,int *poll_timer);
HDI_STATUS GetTunerStableLockPeriod(unsigned long *value);
HDI_STATUS GetTunerNoLockTimeOut(unsigned long *value);

#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
void SHIM_USERIO_AddBTDevice(int fd);
void SHIM_USERIO_RemoveBTDevice(int fd);
HDI_STATUS HDISHIM_USERIO_AddBTDevice(int fd);
HDI_STATUS HDISHIM_USERIO_RemoveBTDevice(int fd);
extern void BTMHIDPollErrorHandle(void);
#endif

#ifdef FP_LED_BREATH_SUPPORT
static void FP_LED_Task(void *pdata);
#endif /* FP_LED_BREATH_SUPPORT */

/******************************************************************************
 * Function:      UIOInit()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Setup CDI to match HDI User I/O.
 ******************************************************************************/
HDI_STATUS UIOInit(void)
{
    HDI_STATUS result = OK;
#ifdef USR_IO_RF_REMOTE_SUPPORTED
    HDI_STATUS retval = OK;
#endif
    uint8_t i;
    unsigned long remoteCount =0 ;

#if (defined(USR_IO_IR_SUPPORTED) || defined(USR_IO_FP_KEYS_SUPPORTED))&&(!defined (SHIM_CONFIG_USER_INPUT_HELPER))
    UBYTE os_err;
#endif

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");

    /* intialization*/
    if( !IsBoxWakupFromPstandbySuspend )
    {
#ifdef SHIM_GENIE_TOOL_SUPPORT
		gUserKey.readFifoFD = -1;
		gUserKey.writeFifoFD = -1;
#endif /* SHIM_GENIE_TOOL_SUPPORT */

#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT

        for (i=0;i<SHIM_MAX_BT_KEY_DEVICES;i++)
        {
            gBTKey.sock_fd[i] = -1;
        }
#endif /*SHIM_BLUETOOTH_DEVICE_SUPPORT*/

#ifdef USR_IO_IR_SUPPORTED
		/* Setting the default values */
		gRemote.keyHoldTime = DEFAULT_KEY_HOLD_TIME;
		gRemote.keyRepeatTime = DEFAULT_KEY_REPEAT_TIME;
		gRemote.commandLEDBlinkingInterval = DEFAULT_COMMAND_LED_BLINKING_INTERVAL;
		gRemote.ShowCommandLED = TRUE;
		gRemote.command_led_prevState = FALSE;
		gRemote.generateTone = FALSE;
		gRemote.writeFifoFD         = -1;
		gRemote.readFifoFD         = -1;
#ifdef SHIM_EXTERNAL_IR_DEVICE_SUPPORTED
		gExtIRDevice.ext_ird_fd = -1;
#endif

#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
		irkey_sem=OSSemCreate(1);
		if(irkey_sem==NULL)
		{
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"irkey_sem Semaphore creation failed");
			return NOT_OK;
		}
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/

		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG," keyholdtime[%d] keyrepeat time[%d] ShowcommandLED[%d] LED Blinking Interval[%u] ticks",
			gRemote.keyHoldTime,gRemote.keyRepeatTime,gRemote.ShowCommandLED,gRemote.commandLEDBlinkingInterval);
#endif
#if defined(USR_IO_IR_SUPPORTED) ||defined(USR_IO_FP_KEYS_SUPPORTED) || defined(USR_IO_FP_LED_SUPPORTED)||defined(SHIM_CONFIG_USER_INPUT_HELPER) ||defined(SHIM_BLUETOOTH_DEVICE_SUPPORT)
#ifdef USR_IO_IR_SUPPORTED
		gRemote.swipe_poll_period = SHIM_SWIPE_REMOTE_POLL_PERIOD;
#endif
		/* Read the userIO.cfg file, parse its contents and map hdi/cdi pairs */
		if(ReadUserIO_Config() != OK)
		{
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"ReadUserIO_Config function returned failure");
		}
#endif
    }

#ifdef USR_IO_IR_SUPPORTED
    /* In some of the projects the number of remotes supported is one and in some of them its two.
       This configuration is now part of the UserIO.cfg file. We read this and get the number of remotes supported */
    result = get_Remote_Count_Value(HDI_EV_IR_REMOTES_SUPPORTED,&remoteCount);
    if(result != OK)
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Remote Count is not selected by the User in the cfg file");
    }
    else
    {
		if ( !IsBoxWakupFromPstandbySuspend )
		{
			if (remoteCount <= NUM_IR_REMOTES_SUPPORTED)
			{
				USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Number of remotes supported are :%d",remoteCount);
				/* Inform the core the number of remotes supported */
				CORESetSupportedIRUnits(remoteCount);
			}
			else
			{
				USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Max remotes supported cannot be greater than 2.");
				result |= NOT_OK;
			}
		}
    }

    if ( !IsBoxWakupFromPstandbySuspend )
    {
		/* Initialize the remote fds to -1 */
		for (i=0;i<remoteCount;i++)
		{
			gRemote.device[i].fd = -1;
        }
    }

    if( ( -1 == gRemote.readFifoFD ) && (-1 == gRemote.writeFifoFD ) )
    {
		if((OpenFifo("/fifo/irremote", &gRemote.readFifoFD,&gRemote.writeFifoFD))==-1)
		{
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Could not create the Fifo used in selecting the Active IR ");
		}
		else
		{
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"fifo opened, gRemote.readFifoFD = %d, gRemote.writeFifoFD = %d ", gRemote.readFifoFD,gRemote.writeFifoFD);
		}
    }

#ifdef SHIM_GENIE_TOOL_SUPPORT
    if( ( -1 == gUserKey.readFifoFD ) && (-1 == gUserKey.writeFifoFD ) )
    {
		if((OpenFifo("/fifo/userkey", &gUserKey.readFifoFD,&gUserKey.writeFifoFD))==-1)
		{
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Could not create the gUserKey Fifo");
		}
		else
		{
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"fifo opened, gUserKey.readFifoFD = %d, gUserKey.writeFifoFD = %d ", gUserKey.readFifoFD,gUserKey.writeFifoFD);
		}
    }
#endif /* SHIM_GENIE_TOOL_SUPPORT */

#ifdef SHIM_EXTERNAL_IR_DEVICE_SUPPORTED
    if( -1 == gExtIRDevice.ext_ird_fd )
    {
		USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"Creating external device : %s",gExtIRDevice.device_name);
		if (gExtIRDevice.device_name[0] == '\0')
		{
			USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_ERROR,"Incorrect external device name");
		}
		if ((gExtIRDevice.ext_ird_fd = SHIM_CreateExternalDevice(gExtIRDevice.device_name)) != -1)
		{
			USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"SHIM_EXTERNAL_IR_DEVICE_SUPPORTED created gExtIRDevice.ext_ird_fd = %d,",gExtIRDevice.ext_ird_fd);
		}
		else
		{
			USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_ERROR,"Could not create the %s ",gExtIRDevice.device_name);
		}
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"External device already created ext_ird_fd[%d]",gExtIRDevice.ext_ird_fd);
    }
#endif

    if (remoteCount == 1)
    {
        /* Open the IR remote device */
        result |= OpenIRDevice(gRemote.activeIR);
    }
    else
    {
        gRemote.activeIR = 0xFF;
    }

#endif /*USR_IO_IR_SUPPORTED */

#ifdef USR_IO_RF_REMOTE_SUPPORTED
    result |= OpenRFControlDevice();
    if (result != OK)
    {
       printf("Opening of the RF Control device failed ");
       result |= NOT_OK;
    }
    result |= OpenRFZRCDevice();
    if (result != OK)
    {
       printf("Opening of the RF ZRC device failed ");
       result |= NOT_OK;
    }
#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
    retval = OpenRFHIDDevice();
    if (retval != OK)
    {
       USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Opening of the RF HID device failed ");
       retval = NOT_OK;
    }
#endif
    retval = OpenRFMSODevice();
    if (retval != OK)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"Opening of the RF MSO device failed ");
        result|= OK; /* Treating Failure to open MSO Device as non critical */
    }

#ifdef SHIM_CONFIG_RF_RCU_GENERICRW_SUPPORT
    retval = SHIM_RF_GenericRW_OpenDevice();

    if (retval != OK)
    {
        USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"SHIM_RF_GenericRW_OpenDevice failed ");
        result|= OK; /* Treating Failure to open GenericRW Device as non critical */
    }
#endif /* SHIM_CONFIG_RF_RCU_GENERICRW_SUPPORT */

#endif /*USR_IO_RF_REMOTE_SUPPORTED */

#ifdef USR_IO_FP_KEYS_SUPPORTED
    /* Open User Input Front Panel . */
    result |= OpenFPDevice();
#endif

#ifdef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT
    result |= SHIMOpenTextDisplayDevice();
    if (result != OK)
    {
       USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Opening of the frontpanel text display device failed ");
       result |= NOT_OK;
    }
#endif

#ifdef SHIM_CONFIG_USR_IO_SSD_SUPPORT
    /* Reset the fd to -1 */
    gSegmentDevice.fd = -1;
#endif

#ifdef FP_LED_BREATH_SUPPORT
    if( NULL == ( f_sem_FP_LED_Breath = OSSemCreate(0)) )
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR,"led_breath: OSSemCreate fails during the creation of f_sem_FP_LED_Breath");
        result |= NOT_OK;
    }
    else if( NULL == ( fp_breath_state_sem = OSSemCreate(1) ) )
    {
        OSSemDestroy(f_sem_FP_LED_Breath);
        f_sem_FP_LED_Breath = NULL;
        result |= NOT_OK;
        USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR,"led_breath: OSSemCreate fails during the creation of fp_breath_state_sem");
    }
    /* Create task to process FP LED task */
    else if((os_err = (UBYTE)OSAddTask(FP_LED_Task, FP_LED_PRIORITY, Task_FP_LED_Stack, FP_LED_STACK_SIZE)) != OS_NO_ERR)
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Can't create FP_LED_Task() task os_err = %d", os_err);
        OSSemDestroy(fp_breath_state_sem);
        OSSemDestroy(f_sem_FP_LED_Breath);
        fp_breath_state_sem = NULL;
        f_sem_FP_LED_Breath = NULL;
        result |= NOT_OK;
    }
    else
    {
        if( f_triggerBootupLedBreath == TRUE )
        {
            OSSemPend(f_sem_FP_LED_Breath, OS_NO_TIMEOUT, &os_err);/* wait for thread to start */
            if(os_err == OS_NO_ERR)
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"led_breath: thread started");
                HDISHIM_SetLEDBreathing (HDI_LED_POWERING_UP, TRUE);
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,SHIM_LOG_DEBUG_HIGH,"led_breath: wait for start failed os_err: %u",os_err);
                result |= NOT_OK;
            }
        }
    }
#endif

#ifndef SHIM_CONFIG_USER_INPUT_HELPER /******SHIM_CONFIG_USER_INPUT_HELPER*****/

#if defined(USR_IO_IR_SUPPORTED) || defined(USR_IO_FP_KEYS_SUPPORTED)
   if( !IsBoxWakupFromPstandbySuspend )
   {
		/* Create task to monitor key press events */
		if((os_err = (UBYTE)OSAddTask(UserKeyTask, USRKEY_PRIORITY, TaskUsrKeyStack, USRKEY_STACK_SIZE)) != OS_NO_ERR)
		{
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Can't create UserKeyTask() task os_err = %d", os_err);
			result |= NOT_OK;
		}
    }
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
    else
    {
		SHIM_USERIO_WriteFifo(SHIM_POLL_RE_START);
    }
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
#endif
#endif

#ifdef SHIM_CONFIG_USR_IO_SWITCH_SUPPORT
    /* Create switch device and create a task to monitor switch events */
    result |= OpenSwitchDevice();
    if( !IsBoxWakupFromPstandbySuspend )
    {
		if((os_err = (UBYTE)OSAddTask(SHIMSwitchMonitorTask, SWITCH_PRIORITY, NULL,SWITCH_STACK_SIZE)) != OS_NO_ERR)
		{
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Can't create SHIMSwitchMonitorTask() task os_err = %d", os_err);
			result |= NOT_OK;
		}
    }
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
    else
    {
        SHIM_SWITCH_WriteFifo(SHIM_POLL_RE_START);
    }
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
#endif

#ifdef SHIM_CONFIG_RF_RCU_GENERICRW_SUPPORT
    if( !IsBoxWakupFromPstandbySuspend )
	{
		retval = SHIM_RF_GenericRW_CreateTask(RF4CE_GENERIC_RW_PRIORITY, RF4CE_GENERIC_RW_STACK_SIZE, GenericRWStack);
		if (retval != OK)
		{
			USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_ERROR,"SHIM_RF_GenericRW_CreateTask failed ");
			result|= OK; /* Treating Failure to create GenericRW Device as non critical */
		}
	}
	else
	{
		retval |= SHIM_RF_GenericRW_WriteFifo(SHIM_POLL_RE_START);
	}

#endif /* SHIM_CONFIG_RF_RCU_GENERICRW_SUPPORT */

    if(result == OK)
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Finished *** NO ERRORS ***");
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Finished *** WITH ERRORS ***");
    }

#ifdef SHIM_CONFIG_RELAY_SUPPORT
    SHIM_RelayDevInit();
#endif



 /***************************INPUT HELPER***************************************************************************************/

 #ifdef SHIM_CONFIG_USER_INPUT_HELPER

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"SHIM_CONFIG_USER_INPUT_HELPER");
    result = UserInputInitialise(4);

    if(result == OK)
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Finished *** NO ERRORS ***");
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Finished *** WITH ERRORS ***");
    }
#endif /*SHIM_CONFIG_USER_INPUT_HELPER*/
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");
    return result;
}

/******************************************************************************
 * Function:      OpenFifo()
 * Inputs:         filename, readfd, writefd.
 * Ouputs:        poll_timer
 * Returns:
 * Description:
 ******************************************************************************/
static int OpenFifo( char *filename,int *read_fd, int *write_fd)
{
    int  rv=-1;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY,"  ");

    rv = mkfifo(filename, S_IRWXU);
    if (rv != 0)
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Unable to create fifo %s",filename);
        return rv;
    }

    *read_fd = open(filename, O_NONBLOCK|O_RDONLY);
    *write_fd = open(filename, O_WRONLY);
    if ((*read_fd <0 ) || (*write_fd < 0))
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Opening %s failed for reading or Writing, ReadFd: %d Write fd : %d ",
                                filename,*read_fd,*write_fd);
        rv = -1;
    }

    unlink(filename);

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT,"  ");
    return (rv);
}

/******************************************************************************
 * Function:      getHDI_IR_KeyValue()
 * Inputs:         cdikey, hdikey.
 * Ouputs:        hdikey
 * Returns:       HDI status code
 * Description:  This function will return the HDI key value of the corresponding CDI key.
 ******************************************************************************/
HDI_STATUS getHDI_IR_KeyValue(unsigned short cdiKey,unsigned long *pHdiKey, char *hdiString)
{
    int low = 0; int high =user_IO_IR_KEY_Config_Len-1;
    int mid = 0;

    while(low<=high)
    {
        mid = (low + high)/2;
        /* This is for getting the actual HDI value of the CDI key */
        if( (user_IO_IR_KEY_Config[mid].cdi_val == cdiKey) &&
                (strlen(user_IO_IR_KEY_Config[mid].cdi_USR_IO_str)>0))/* this to make sure there is a right string in file */
        {
            /* Check whether do we have corresponding CDI Key string and value
             * if it is there then return that value otherwise send error */
            if( (strlen(user_IO_IR_KEY_Config[mid].hdi_USR_IO_str)>0) &&
                    ( user_IO_IR_KEY_Config[mid].hdi_val !=0 ) )
            {
                *pHdiKey = user_IO_IR_KEY_Config[mid].hdi_val ;
                strncpy(hdiString,user_IO_IR_KEY_Config[mid].hdi_USR_IO_str,USR_O_STR_LEN);
                return OK;
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No corresponding HDI IR Key found. cdiKey = %d",cdiKey);
                *pHdiKey = 0xffffff; /* unknown key pressed */
                strcpy(hdiString,"HDI KEY NOT MAPPED");
                return NOT_OK;
            }
        }
        else if(user_IO_IR_KEY_Config[mid].cdi_val > cdiKey)
        {
            high = mid - 1;
        }
        else
        {
            low = mid + 1;
        }
    }
    *pHdiKey = 0; /* unknown key pressed */
    strcpy(hdiString,"");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Got an unknown IR key %u which has no mapping", cdiKey);
    return NOT_OK;
}
/******************************************************************************
 * Function:      getHDI_RF_KeyValue()
 * Inputs:         cdikey, hdikey.
 * Ouputs:        hdikey
 * Returns:       HDI status code
 * Description:  This function will return the HDI key value of the corresponding CDI key.
 ******************************************************************************/
HDI_STATUS getHDI_RF_CTRL_KeyValue(unsigned short cdiKey,unsigned long *pHdiKey, char *hdiString)
{
    int low = 0; int high =user_IO_RF_CTRL_Config_Len-1;
    int mid = 0;

    while(low<=high)
    {
        mid = (low + high)/2;
        /* This is for getting the actual HDI value of the CDI key */
        if( (user_IO_RF_CTRL_Config[mid].cdi_val == cdiKey) &&
                (strlen(user_IO_RF_CTRL_Config[mid].cdi_USR_IO_str)>0))/* this to make sure there is a right string in file */
        {
            /* Check whether do we have corresponding CDI Key string and value
             * if it is there then return that value otherwise send error */
            if( (strlen(user_IO_RF_CTRL_Config[mid].hdi_USR_IO_str)>0) &&
                    ( user_IO_RF_CTRL_Config[mid].hdi_val !=0 ) )
            {
                *pHdiKey = user_IO_RF_CTRL_Config[mid].hdi_val ;
                strncpy(hdiString,user_IO_RF_CTRL_Config[mid].hdi_USR_IO_str,USR_O_STR_LEN);
                return OK;
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No corresponding HDI IR Key found. cdiKey = %d",cdiKey);
                *pHdiKey = 0xffffff; /* unknown key pressed */
                strcpy(hdiString,"HDI KEY NOT MAPPED");
                return NOT_OK;
            }
        }
        else if(user_IO_RF_CTRL_Config[mid].cdi_val > cdiKey)
        {
            high = mid - 1;
        }
        else
        {
            low = mid + 1;
        }
    }
    *pHdiKey = 0; /* unknown key pressed */
    strcpy(hdiString,"");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Got an unknown IR key %u which has no mapping", cdiKey);
    return NOT_OK;
}

/******************************************************************************
 * Function:      getHDI_RF_KeyValue()
 * Inputs:         cdikey, hdikey.
 * Ouputs:        hdikey
 * Returns:       HDI status code
 * Description:  This function will return the HDI key value of the corresponding CDI key.
 ******************************************************************************/
HDI_STATUS getHDI_RF_KYB_KeyValue(unsigned short cdiKey,unsigned long *pHdiKey, char *hdiString)
{
    int low = 0; int high =user_IO_RF_KYB_Config_Len-1;
    int mid = 0;

    while(low<=high)
    {
        mid = (low + high)/2;
        /* This is for getting the actual HDI value of the CDI key */
        if( (user_IO_RF_KYB_Config[mid].cdi_val == cdiKey) &&
                (strlen(user_IO_RF_KYB_Config[mid].cdi_USR_IO_str)>0))/* this to make sure there is a right string in file */
        {
            /* Check whether do we have corresponding CDI Key string and value
             * if it is there then return that value otherwise send error */
            if( (strlen(user_IO_RF_KYB_Config[mid].hdi_USR_IO_str)>0) &&
                    ( user_IO_RF_KYB_Config[mid].hdi_val !=0 ) )
            {
                *pHdiKey = user_IO_RF_KYB_Config[mid].hdi_val ;
                strncpy(hdiString,user_IO_RF_KYB_Config[mid].hdi_USR_IO_str,USR_O_STR_LEN);
                return OK;
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No corresponding HDI IR Key found. cdiKey = %d",cdiKey);
                *pHdiKey = 0xffffff; /* unknown key pressed */
                strcpy(hdiString,"HDI KEY NOT MAPPED");
                return NOT_OK;
            }
        }
        else if(user_IO_RF_KYB_Config[mid].cdi_val > cdiKey)
        {
            high = mid - 1;
        }
        else
        {
            low = mid + 1;
        }
    }
    *pHdiKey = 0; /* unknown key pressed */
    strcpy(hdiString,"");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Got an unknown IR key %u which has no mapping", cdiKey);
    return NOT_OK;
}

/******************************************************************************
 * Function:      get_Remote_Count_Value()
 * Inputs:         cdikey, hdikey.
 * Ouputs:        cdiremotevalue
 * Returns:       HDI status code
 * Description:  This function will return the number of remotes supported by the product which is
 *                    stored as part of UserIO.cfg file .
 ******************************************************************************/
HDI_STATUS get_Remote_Count_Value(unsigned long HDI_Remote_Val,unsigned long *CDI_Remote_Val)
{
    unsigned int str_index = 0;
    for(str_index=0; str_index<user_IO_IR_KEY_Config_Len; str_index++)
    {
        if(user_IO_IR_KEY_Config[str_index].hdi_val == HDI_Remote_Val)
        {
            *CDI_Remote_Val = user_IO_IR_KEY_Config[str_index].cdi_val ;
            return OK;

        }
    }
    *CDI_Remote_Val = 0xff;
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Got an unknown Remote value %u which has no mapping", HDI_Remote_Val);
    return NOT_OK;
}

/******************************************************************************
 * Function:      getHDI_FP_KeyValue()
 * Inputs:         cdikey, hdikey.
 * Ouputs:        hdikey
 * Returns:       HDI status code
 * Description:  This function will return the HDI key value of the corresponding CDI key.
 ******************************************************************************/
HDI_STATUS getHDI_FP_KeyValue(unsigned short cdiKey,unsigned long *pHdiKey, char *hdiString)
{
    int low = 0; int high =user_IO_FP_KEY_Config_Len-1;
    int mid = 0;

    while(low<=high)
    {
        mid = (low + high)/2;
        /* This is for getting the actual HDI value of the CDI key */
        if( (user_IO_FP_KEY_Config[mid].cdi_val == cdiKey) &&
                (strlen(user_IO_FP_KEY_Config[mid].cdi_USR_IO_str)>0))/* this to make sure there is a right string in file */
        {
            /* Check whether do we have corresponding CDI Key string and value
             * if it is there then return that value otherwise send error */
            if( (strlen(user_IO_FP_KEY_Config[mid].hdi_USR_IO_str)>0) &&
                    ( user_IO_FP_KEY_Config[mid].hdi_val !=0 ) )
            {
                *pHdiKey = user_IO_FP_KEY_Config[mid].hdi_val ;
                strncpy(hdiString,user_IO_FP_KEY_Config[mid].hdi_USR_IO_str,USR_O_STR_LEN);
                return OK;
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No corresponding HDI FP Key found. cdiKey = %d",cdiKey);
                *pHdiKey = 0xffffff; /* unknown key pressed */
                strcpy(hdiString,"HDI KEY NOT MAPPED.");
                return NOT_OK;
            }
        }
        else if(user_IO_FP_KEY_Config[mid].cdi_val > cdiKey)
        {
            high = mid - 1;
        }
        else
        {
            low = mid + 1;
        }
    }
    *pHdiKey = 0; /* unknown key pressed */
    strcpy(hdiString,"");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Got an unknown FP key %u which has no mapping", cdiKey);
    return NOT_OK;
}

/******************************************************************************
 * Function:      getCDI_DBG_Value()
 * Inputs:         cdikey, hdikey.
 * Ouputs:        debugstatus
 * Returns:       HDI status code
 * Description:  This function will return whether debug flag is enabled or disabled in userio.cfg file.
 ******************************************************************************/
HDI_STATUS getCDI_DBG_Value(unsigned long HDI_DBG_Val,unsigned long *CDI_DBG_Val)
{
    unsigned int str_index = 0;
    for(str_index=0; str_index<user_IO_DBG_Config_Len; str_index++)
    {
        if(user_IO_DBG_Config[str_index].hdi_val == HDI_DBG_Val)
        {
            *CDI_DBG_Val = user_IO_DBG_Config[str_index].cdi_val ;
            return OK;

        }
    }
    *CDI_DBG_Val = 0xff;
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Got an unknown DBG vlue %u which has no mapping",HDI_DBG_Val);
    return NOT_OK;
}

/******************************************************************************
 * Function:      IsDebugEnabled()
 * Inputs:         None.
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  This function will return whether debug flag is enabled or disabled in userio.cfg file.
 ******************************************************************************/
int IsDebugEnabled(void)
{
    unsigned long debugEnabled = 0;
    HDI_STATUS status;

    status = getCDI_DBG_Value(HDI_CHANNEL_CHANGE_DBG,&debugEnabled);
    if(status != OK)
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"DBG Value for HDI_CHANNEL_CHANGE_DBG was not set in UserIO.cfg file");
        debugEnabled = 0;
    }
    return debugEnabled;
}

HDI_STATUS GetTunerStableLockPeriod(unsigned long *value)
{
    HDI_STATUS status;

    status = getCDI_DBG_Value(HDI_TUNER_STABLE_LOCK_PERIOD,value);
    if(status != OK)
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL, LOG_ERROR, "HDI_TUNER_STABLE_LOCK_PERIOD is not configured in UserIO.cfg. ");
        *value = 0;
    }
    return status;
}

HDI_STATUS GetTunerNoLockTimeOut(unsigned long *value)
{
    HDI_STATUS status;

    status = getCDI_DBG_Value(HDI_TUNER_NO_LOCK_TIMEOUT_PERIOD,value);
    if(status != OK)
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL, LOG_ERROR, "HDI_TUNER_NO_LOCK_TIMEOUT_PERIOD is not configured in UserIO.cfg. ");
        *value = 0;
    }
    return status;
}
#ifdef USR_IO_FP_LED_SUPPORTED
/******************************************************************************
 * Function:      getHDI_FP_KeyValue()
 * Inputs:         hdikey, cdikey.
 * Ouputs:        cdikey
 * Returns:       HDI status code
 * Description:  This function will return the CDI key value of the corresponding HDI key.
 ******************************************************************************/
HDI_STATUS getCDI_FP_LED_Value(unsigned long HDI_LED_Val,unsigned long *CDI_LED_Val)
{
    int low = 0;
    int high =user_IO_LED_Config_Len-1;
    int mid = 0;

    while(low<=high)
    {
        mid = (low + high)/2;
        /* This is for getting the actual CDI value of the HDI key */
        if(user_IO_LED_Config[mid].hdi_val == HDI_LED_Val)/* this to make sure there is a right string in file */
        {
            /* Check whether do we have corresponding CDI Key string and value
             * if it is there then return that value otherwise send error */
            if( strlen(user_IO_LED_Config[mid].cdi_USR_IO_str)>0)
            {
                *CDI_LED_Val = user_IO_LED_Config[mid].cdi_val ;
                return OK;
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No corresponding CDI LED found. HDIled = %u ",HDI_LED_Val);
                *CDI_LED_Val = 0xff; /* unknown LED type*/
                return NOT_OK;
            }
        }
        else if(user_IO_LED_Config[mid].hdi_val > HDI_LED_Val)
        {
            high = mid - 1;
        }
        else
        {
            low = mid + 1;
        }
    }

    *CDI_LED_Val = 0xff; /* unknown LED type*/
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Got an unknown LED vlue %u which has no mapping", HDI_LED_Val);
    return NOT_OK;
}

/******************************************************************************
 * Function:      getCDI_FP_SPIN_LED_Value()
 * Inputs:         hdikey, cdikey.
 * Ouputs:        cdikey
 * Returns:       HDI status code
 * Description:  This function will return the CDI key value of the corresponding HDI key.
 ******************************************************************************/
HDI_STATUS getCDI_FP_SPIN_LED_Value(unsigned long HDI_LED_Val,unsigned long *CDI_LED_Val)
{
    int low = 0; int high =user_IO_SPIN_LED_Config_Len-1;
    int mid = 0;

    while(low<=high)
    {
        mid = (low + high)/2;
        /* This is for getting the actual CDI value of the HDI key */
        if(user_IO_SPIN_LED_Config[mid].hdi_val == HDI_LED_Val)/* this to make sure there is a right string in file */
        {
            /* Check whether we have corresponding CDI Key string and value
             * if it is there then return that value otherwise send error */
            if( strlen(user_IO_SPIN_LED_Config[mid].cdi_USR_IO_str)>0)
            {
                *CDI_LED_Val = user_IO_SPIN_LED_Config[mid].cdi_val ;
                return OK;
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No corresponding CDI LED found. Hdiled = %u",HDI_LED_Val);
                *CDI_LED_Val = 0xff; /* unknown LED type*/
                return NOT_OK;
            }
        }
        else if(user_IO_SPIN_LED_Config[mid].hdi_val > HDI_LED_Val)
        {
            high = mid - 1;
        }
        else
        {
            low = mid + 1;
        }
    }
    *CDI_LED_Val = 0xff; /* unknown LED type*/
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Got an unknown LED value %u which has no mapping", HDI_LED_Val);
    return NOT_OK;
}
#endif /* USR_IO_FP_LED_SUPPORTED */

#ifdef USR_IO_CONFIG_BCA_SUPPORTED
/******************************************************************************
 * Function:      getCDI_BCA_Value()
 * Inputs:         hdikey, cdikey.
 * Ouputs:        cdikey
 * Returns:       HDI status code
 * Description:  This function will return the CDI key value of the corresponding HDI key.
 ******************************************************************************/
HDI_STATUS getCDI_BCA_Value(unsigned long HDI_BCA_Val,unsigned long *CDI_BCA_Val)
{
    unsigned int str_index = 0;
    for(str_index=0; str_index<user_IO_BCA_Config_Len; str_index++)
    {
        if(user_IO_BCA_Config[str_index].hdi_val == HDI_BCA_Val)
        {
            *CDI_BCA_Val = user_IO_BCA_Config[str_index].cdi_val ;
            return OK;
        }
    }
    *CDI_BCA_Val = 0xff;
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Got an unknown BCA vlue %u which has no mapping", HDI_BCA_Val);
    return NOT_OK;
}
#endif /* USR_IO_CONFIG_BCA_SUPPORTED */

/******************************************************************************
 * Function:      swap_user_IO_Keys()
 * Inputs:         User_IO_Config, low, high.
 * Ouputs:        None
 * Returns:       None
 * Description:
 ******************************************************************************/
void swap_user_IO_Keys(User_IO_Config *user_IO_KEY_Config, int low, int high)
{
    User_IO_Config user_io_config;

    user_io_config = user_IO_KEY_Config[low];
    user_IO_KEY_Config[low] = user_IO_KEY_Config[high];
    user_IO_KEY_Config[high] = user_io_config;
}

/******************************************************************************
 * Function:      sort_CDIkeys()
 * Inputs:         User_IO_Config, start position and end position.
 * Ouputs:        None
 * Returns:       None
 * Description:  Sort the given input
 ******************************************************************************/
void sort_CDIkeys(User_IO_Config *user_IO_KEY_Config, int beg, int end)
{
    unsigned long pivot = user_IO_KEY_Config[beg].cdi_val;
    int left = beg;
    int right = end;
    if (end - beg >= 1)
    {
        while (right > left)
        {
            while (user_IO_KEY_Config[left].cdi_val <= pivot && left <= end && right > left)
                left++;

            while (user_IO_KEY_Config[right].cdi_val > pivot && right >= beg && right >= left)
                right--;

            if(right > left)
            {
                /* swap two elements */
                swap_user_IO_Keys(user_IO_KEY_Config, left, right);
            }
        }
        swap_user_IO_Keys(user_IO_KEY_Config, beg, right);
        sort_CDIkeys(user_IO_KEY_Config, beg, right-1);
        sort_CDIkeys(user_IO_KEY_Config, right+1, end);
    }
}

/******************************************************************************
 * Function:      sort_HDIkeys()
 * Inputs:         User_IO_Config, start position and end position.
 * Ouputs:        None
 * Returns:       None
 * Description:  Sort the given input
 ******************************************************************************/
void sort_HDIkeys(User_IO_Config *user_IO_KEY_Config, int beg, int end)
{
    unsigned long pivot = user_IO_KEY_Config[beg].hdi_val;
    int left = beg;
    int right = end;
    if (end - beg >= 1)
    {
        while (right > left)
        {
            while (user_IO_KEY_Config[left].hdi_val <= pivot && left <= end && right > left)
                left++;

            while (user_IO_KEY_Config[right].hdi_val > pivot && right >= beg && right >= left)
                right--;

            if(right > left)
            {
                /* swap two elements */
                swap_user_IO_Keys(user_IO_KEY_Config, left, right);
            }
        }

        swap_user_IO_Keys(user_IO_KEY_Config, beg, right);
        sort_HDIkeys(user_IO_KEY_Config, beg, right-1);
        sort_HDIkeys(user_IO_KEY_Config, right+1, end);
    }
}

/******************************************************************************
 * Function:      ParseBufferForPattern()
 * Inputs:         Character buffer which is a line in the userIO.Cfg file.
 * Ouputs:        None
 * Returns:       token id.
 * Description:  This function will parse the input buffer to check what type of hdi/cdi mapping
 *                     the buffer corresponds to. We verify this with the list of predefined tokens we
 *                     have, and return the corresponding index.
 ******************************************************************************/
int ParseBufferForPattern(char *buf)
{
    char *token;
    int i;

    /* Check if the line is a comment. If it is a comment simply return */
    if((*buf == '/') || (*buf == '#'))
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"ParseBufferForPattern: Line is a comment, do nothing.  ");
        return COMMENTED_TOKEN;
    }

    /* Check if the line is an empty line */
    if((*buf == '\n') || (*buf == ' '))
    {
       USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"ParseBufferForPattern: Line is a dummy value, do nothing.  ");
       return DUMMY_TOKEN;
    }

    /* Check the buffer for the type of token, based on the match return the
       corresponding token id */
    for (i = 0; i < DUMMY_TOKEN ; i++)
    {
        if ((token = strstr(buf,tokens[i].tokenName)) != NULL)
        {
            return tokens[i].tokenId;
        }
    }

    return DUMMY_TOKEN;
}

/******************************************************************************
 * Function:      ParseBufferForHDICDIPairs()
 * Inputs:         Character buffer which has to be parsed for hdi/cdi strings.
 * Ouputs:        hdistring, cdistring.
 * Returns:       None
 * Description:  This function will parse the input buffer for hdistring and cdistring.
 *                    The input buffer has hdi/cdi strings separated by '='. We parse the
 *                    buffer and store the string before '=' as hdiString and the token after
 *                    '=' as cdiString.
 ******************************************************************************/
int ParseBufferForHDICDIPairs(char *buf, char *hdistring, char *cdistring)
{
    char *indexOfEqualTo;
    unsigned int i,hdiIndex=0,cdiIndex=0,eqIndex;
    char *str;

    memset(hdistring,'\0',USR_O_STR_LEN);
    memset(cdistring,'\0',USR_O_STR_LEN);
    str = buf;

    /* Parse the buffer for the '=' token. */
    indexOfEqualTo = strchr(buf,'=');
    if (indexOfEqualTo)
    {
        eqIndex = indexOfEqualTo - buf;
        for (i=0,hdiIndex=0,cdiIndex=0;i<(strlen(buf)-1);i++,str++)
        {
            /* Discard the spaces which may be at the beginning or at the end of the string */
            if ((i < eqIndex) && (hdiIndex < USR_O_STR_LEN))  /* Copy the string before '=' into the hdistring */
            {
                /* We have to compare each character before copying because some times
                   the userio.cfg file may be in dos format (CTRL+M) chars. We have to discard such
                   characters before copying */
                if (((*str >= 'a') && (*str <= 'z') ) || ((*str >= 'A') && (*str <= 'Z') ) ||
                        ((*str >= '0') && (*str <= '9') ) || (*str == '_') )
                {
                    hdistring[hdiIndex++] = *str;
                }
            }
            else if ((i > eqIndex) && (cdiIndex < USR_O_STR_LEN))  /* Copy the string after '=' into the cdistring */
            {
                if (((*str >= 'a') && (*str <= 'z') ) || ((*str >= 'A') && (*str <= 'Z') ) ||
                        ((*str >= '0') && (*str <= '9') ) || (*str == '_')  || (*str == '/'))
                {
                    cdistring[cdiIndex++] = *str;
                }
            }
        }
    }
    else  /* This is a line with only the hdiString, copy it to the hdistring */
    {
        /* Discard the spaces which may be at the beginning or at the end of the string */
        for (i=0,hdiIndex=0;i<(strlen(buf)-1);i++,str++)
        {
            if (hdiIndex < USR_O_STR_LEN)
            {
                if (((*str >= 'a') && (*str <= 'z') ) || ((*str >= 'A') && (*str <= 'Z') ) ||
                        ((*str >= '0') && (*str <= '9') ) || (*str == '_') )
                {
                    hdistring[hdiIndex++] = *str;
                }
            }
        }
    }
    return OK;
}

/******************************************************************************
 * Function:      ParseBufferForMultiKeyCombination()
 * Inputs:         Character buffer which has to be parsed for mutli key strings.
 * Ouputs:        multikeystring.
 * Returns:       None
 * Description:  This function will parse the input buffer for MultiKey string
 ******************************************************************************/
int ParseBufferForMultiKeyCombination(char *buf, char *hdistring, char *multikeystring)
{
    char *indexOfEqualTo;
    unsigned int i,hdiIndex=0,cdiIndex=0,eqIndex;
    char *str;

    memset(hdistring,'\0',USR_O_STR_LEN);
    memset(multikeystring,'\0',USR_O_STR_LEN * maxKeysInMultiKey);
    str = buf;

    /* Parse the buffer for the '=' token. */
    indexOfEqualTo = strchr(buf,'=');
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"ParseBufferForMultiKeyCombination len :%d  :%d",indexOfEqualTo,strlen(buf));
    if (indexOfEqualTo)
    {
        eqIndex = indexOfEqualTo - buf;
        for (i=0,hdiIndex=0,cdiIndex=0;i<(strlen(buf)-1);i++,str++)
        {
            /* Discard the spaces which may be at the beginning or at the end of the string */
            if ((i < eqIndex) && (hdiIndex < USR_O_STR_LEN))  /* Copy the string before '=' into the hdistring */
            {
                /* We have to compare each character before copying because some times
                   the userio.cfg file may be in dos format (CTRL+M) chars. We have to discard such
                   characters before copying */
                if (((*str >= 'a') && (*str <= 'z') ) || ((*str >= 'A') && (*str <= 'Z') ) ||
                        ((*str >= '0') && (*str <= '9') ) || (*str == '_') )
                {
                    hdistring[hdiIndex++] = *str;
                }
            }
            else if ((i > eqIndex) && (cdiIndex < (USR_O_STR_LEN * maxKeysInMultiKey)))  /* Copy the string after '=' into the multikeystring */
            {

                    multikeystring[cdiIndex++] = *str;
            }
        }
    }

    return OK;
}
/******************************************************************************
 * Function:      ParseStringForMultiKeys()
 * Inputs:         Character buffer which has to be parsed for hdi/cdi strings.
 * Ouputs:        hdistring, cdistring.
 * Returns:       None
 * Description:  This function will parse the input string for multikeys.
 *                    The input buffer multikeys separated by ':'
 ******************************************************************************/
int ParseStringForMultiKeys(char *buf, int  *multikeys)
{
    char *indexOfEqualTo;
    unsigned int i,hdiIndex=0,eqIndex,cdiKeyIndex=0;
    char *str;
       char hdistring[USR_O_STR_LEN];
    int count=0,keyLength = 0;
    str = buf;

    while(1)
    {
        memset(hdistring,'\0',USR_O_STR_LEN);
        /* Parse the buffer for the '=' token. */
        indexOfEqualTo = strchr(str,':');
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"parsing the multi key string %s  of  len :%d",str,strlen(str));
        if (indexOfEqualTo)
        {
            eqIndex = indexOfEqualTo - str;
            for (i=0,hdiIndex=0;i<eqIndex && (hdiIndex < USR_O_STR_LEN) ;i++,str++)
            {
                /* Discard the spaces which may be at the beginning or at the end of the string */
                  /* Copy the string before ':' into the hdistring */
                if (((*str >= 'a') && (*str <= 'z') ) || ((*str >= 'A') && (*str <= 'Z') ) ||
                            ((*str >= '0') && (*str <= '9') ) || (*str == '_') )
                {
                    hdistring[hdiIndex++] = *str;
                }

            }
            for (cdiKeyIndex=0; cdiKeyIndex < MAX_USR_IO_CONFIG_CDI_KEYS; cdiKeyIndex++)
            {
            /* Compare the cdi_USR_IO_str with the token name, if they match, copy the tokenId to cdi_val */
                if(strcmp(hdistring,User_CDI_Mappings[cdiKeyIndex].tokenName) == 0)
                {
                    multikeys[count] =  User_CDI_Mappings[cdiKeyIndex].tokenId;
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Multikey : %x  ",multikey[count]);

                }
            }
            count++;
            str++;
        }
        else
        {

              keyLength = strlen(str);
            /* Discard the spaces which may be at the beginning or at the end of the string */
            for (i=0,hdiIndex=0;i<keyLength;i++,str++)
            {
                if (hdiIndex < USR_O_STR_LEN)
                {
                    if (((*str >= 'a') && (*str <= 'z') ) || ((*str >= 'A') && (*str <= 'Z') ) ||
                            ((*str >= '0') && (*str <= '9') ) || (*str == '_') )
                    {
                        hdistring[hdiIndex++] = *str;
                    }
                }
            }
            for (cdiKeyIndex=0; cdiKeyIndex < MAX_USR_IO_CONFIG_CDI_KEYS; cdiKeyIndex++)
            {
            /* Compare the cdi_USR_IO_str with the token name, if they match, copy the tokenId to cdi_val */
                if(strcmp(hdistring,User_CDI_Mappings[cdiKeyIndex].tokenName) == 0)
                {
                    multikeys[count] =  User_CDI_Mappings[cdiKeyIndex].tokenId;
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Last Multikey : %x  ",multikeys[count]);

                }
            }
            break;
        }
    }
    return OK;
}

#ifdef USR_IO_FP_LED_SUPPORTED
/******************************************************************************
 * Function:      ParseBufferForLedCustomization()
 * Inputs:         Character buffer which has to be parsed for hdi/cdi strings.
 * Ouputs:        LED Customization.
 * Returns:       None
 * Description:  This function will parse the input buffer for LED Customization.
 ******************************************************************************/
int ParseBufferForLedCustomization(char *buf, LED_CUSTOMIZATIONS *ledCust){
    char *indexOfEqualTo;
    int eqIndex;
    int i;
    char *str;
    char pattern[] = "LED_CUSTOMIZATION_";
    int patternLength = strlen(pattern);
    int strLength;
    char sourceLED[50];
    char sourceLEDState[10];

    char targetLED[50];
    int targetLEDState;
    int targetLEDIndex=0;

    int luminosity_value;
    int tempIndex=0;

    str = buf;
    str = str+patternLength;
    indexOfEqualTo = strchr(str,'=');

    if(indexOfEqualTo == NULL)
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"LED Customization Not mapped properly");
        return NOT_OK;
    }

    eqIndex = indexOfEqualTo - str;

    for (i=0;i<eqIndex;i++)
    {
        if (str[i] != ':')
        {
            sourceLED[tempIndex++] = str[i];
        }
        else
        {
            sourceLED[tempIndex++] = '\0';
            break;
        }
    }

    if (i==eqIndex)
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"LED State Not mapped properly");
        return NOT_OK;
    }
    ledCust->ledType = getLEDType(sourceLED);
    if(ledCust->ledType == -1)
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"Source LED is not a proper LED");
        return NOT_OK;
    }

    tempIndex = 0;i++;
    while(i<eqIndex)
    {
        sourceLEDState[tempIndex++] = str[i];
        i++;
    }

    sourceLEDState[tempIndex] = '\0';
    if (strcmp(sourceLEDState,"TRUE") == 0)
    {
        ledCust->state = TRUE;
    }
    else if (strcmp(sourceLEDState,"FALSE") == 0)
    {
        ledCust->state = FALSE;
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"Source LED state is not a proper LED state");
        return NOT_OK;
    }

    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"Source LED : %s State : %s\n",sourceLED,sourceLEDState);


    strLength = strlen(str);
    i=eqIndex+1;

    while(i<strLength)
    {
        if (((str[i] >= 'a') && (str[i] <= 'z') ) || ((str[i] >= 'A') && (str[i] <= 'Z') ) ||
            ((str[i] >= '0') && (str[i] <= '9') ) || (str[i] == '_') || (str[i] == ':'))
        {

            tempIndex=0;
            /*set default LED luminosity as 0xffff to mark it as invalid */
            luminosity_value=SHIM_USERIO_FRONTPANEL_LED_LUMINOSITY_DEFAULT;
            /*Getting the target LED*/
            while(str[i] != ':')
            {
                targetLED[tempIndex++] = str[i];
                i++;
            }

            /*Getting the target LED State*/
            targetLED[tempIndex] = '\0';
            i++;

            ledCust->customization[targetLEDIndex].ledType = getLEDType(targetLED);
            if(ledCust->customization[targetLEDIndex].ledType == -1)
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"Target LED is not a proper LED");
                return NOT_OK;
            }

            targetLEDState = str[i] - '0';
            i++;

            if (targetLEDState < 0 || targetLEDState >9)
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"Target LED state is not a proper LED state");
                return NOT_OK;
            }
            ledCust->customization[targetLEDIndex].state = targetLEDState;

            /* Parse luminosity(brightness) value from userIO.cfg */
            if (str[i] ==':')
            {
                char luminosity_str[4];
                bool isvalid_luminosity=true;
                int maxdigits=3;
                tempIndex = 0;

                /* skip ':' and parse store rest of the numbers till ',' */
                i++;
                while(str[i] != ',' && str[i] != '\0' && str[i] != '\n' &&  maxdigits != 0)
                {
                    if ((str[i] >= '0') && (str[i] <= '9'))
                        luminosity_str[tempIndex++] = str[i];
                    else
                        isvalid_luminosity=false;

                    i++;
                   maxdigits--;
                }

                i++;
                luminosity_str[tempIndex++] = '\0';

                if (isvalid_luminosity==true)
                    luminosity_value = atoi(luminosity_str);

             }

             ledCust->customization[targetLEDIndex].luminosity = luminosity_value;

            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"Target LED : [%s] State :  [%d] luminosity : [%d]",targetLED,targetLEDState, luminosity_value);
            targetLEDIndex++;
        }
        else
        {
            i++;
        }
    }
    ledCust->noOfEntries = targetLEDIndex;
    return OK;
}

LED_TYPE getLEDType(char *ledStr)
{
    int hdiKeyIndex;
    for (hdiKeyIndex=0; hdiKeyIndex < 50; hdiKeyIndex++)
    {
        /* Compare the hdi_USR_IO_str with the token name, if they match, copy the tokenId to hdi_val */
        if(strcmp(ledStr, LED_Mappings[hdiKeyIndex].tokenName) == 0)
        {
            return LED_Mappings[hdiKeyIndex].tokenId;
        }
    }
    return -1;
}

#endif

#ifdef FP_LED_BREATH_SUPPORT

LED_BREATH* GetLedBreathPatten(HDI_LED_PATTERN led )
{
    int i;
    for (i=0;i<noOfLEDBreath;i++)
    {
        if (ledBreath[i].ledPattern == led )
        {
            return &ledBreath[i];
        }
    }
    return NULL;
}

static HDI_LED_PATTERN getLEDPattern(char *ledPatternStr)
{
    int hdiKeyIndex;

    if( ledPatternStr != NULL )
    {
        for (hdiKeyIndex=0; hdiKeyIndex < MAX_USR_IO_CONFIG_SPIN_LED_KEYS; hdiKeyIndex++)
        {
            /* Compare the hdi_USR_IO_str with the token name, if they match, copy the tokenId to hdi_val */
            if( 0 == strncmp( ledPatternStr,
                              HDI_LED_Mappings[hdiKeyIndex].tokenName,
                              strlen(HDI_LED_Mappings[hdiKeyIndex].tokenName) ) )
            {
                return HDI_LED_Mappings[hdiKeyIndex].tokenId;
            }
        }
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"ledPatternStr not matched with any token");
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"invalid ledPatternStr");
    }
    return -1;
}

/******************************************************************************
 * Function:      ParseBufferForLedBreath()
 * Inputs:         Character buffer which has to be parsed for hdi/cdi strings.
 * Ouputs:        LED BREATH.
 * Returns:       None
 * Description:  This function will parse the input buffer for LED breath.
 ******************************************************************************/
static int ParseBufferForLedBreath(char *buf, LED_BREATH *ledBreathCust)
{
    char    *indexOfEqualTo;
    int     eqIndex;
    int     i;
    char    *str ;
    char    delimiters[]={':',','};
    char    *pattern[] = { "LED_BREATH_", "BREATH","SLEEP"} ;
    int     patternLength = strlen(pattern[0]);
    int     strLength;
    char    sourceLED[50];
    char    targetLED[50];
    int     targetLEDIndex=0;
    int     tempIndex,j;

    if( ( NULL == buf ) || ( NULL == ledBreathCust ) )
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"LED breath invalid");
        return NOT_OK;
    }
    /* # LED_BREATH_<PATTERN>=BREATH:<time>,SLEEP:<time>,<LEDTYPE>:<Max>:<Min>,.... */
    /* consider buf = LED_BREATH_HDI_LED_POWERING_UP=BREATH:1500,SLEEP:250,COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0 */
    /* str should be "HDI_LED_POWERING_UP=BREATH:1500,SLEEP:250,COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0" */
    str = buf + patternLength;
    indexOfEqualTo = strchr(str,'=');

    if(indexOfEqualTo == NULL)
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"LED breath Customization Not mapped properly");
        return NOT_OK;
    }

    /* indexOfEqualTo should be "=BREATH:1500,SLEEP:250,COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0" */
    eqIndex = indexOfEqualTo - str;

    /* Parse Source LED */
    for(tempIndex=0,i=0; i < eqIndex; tempIndex++, i++)
    {
        sourceLED[tempIndex] = str[i];
    }

    /* sourceLED should be "HDI_LED_POWERING_UP" */
    sourceLED[tempIndex] = '\0';
    /* To skip '='
       str should be "BREATH:1500,SLEEP:250,COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0"
     */
    i++;
    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"Source LED pattern: %s",sourceLED);

    if( -1 == ( ledBreathCust->ledPattern = getLEDPattern(sourceLED)) )
    {
        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"Source LED is not a proper LED");
        return NOT_OK;
    }

    for(j=1; j <= 2; j++)
    {
        /* in loop
            idx 1 str should be "BREATH:1500,SLEEP:250,COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0"
            idx 2 str should be "SLEEP:250,COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0"
         */
        str = str + i;
        i = 0;
        patternLength = strlen(pattern[j]);

        /* Parse breath & sleep time */
        if(strncmp(str, pattern[j], patternLength) == 0)
        {
            i = i + patternLength;
            /* in loop after skip pattern length
                idx 1 str should be ":1500,SLEEP:250,COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0"
                idx 2 str should be ":250,COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0"
             */
            if (str[i] ==':')
            {
                char    Parsed_str[5];
                bool    isvalid_str=true;
                int     maxdigits=4;
                tempIndex = 0;

                /* skip ':' and parse store rest of the numbers till ','
                     idx 1 str should be "1500,SLEEP:250,COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0"
                     idx 2 str should be "250,COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0"
                 */
                i++;

                for( tempIndex=0;
                     ( ( str[i] != ',') && (str[i] != '\0') && ( str[i] != '\n') && ( maxdigits != 0));
                     tempIndex++, i++, maxdigits--)
                {
                    if ((str[i] >= '0') && (str[i] <= '9'))
                        Parsed_str[tempIndex] = str[i];
                    else
                        isvalid_str=false;
                }
                /* skip ','
                      idx 1 str should be "SLEEP:250,COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0"
                      idx 2 str should be "COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0"
                  */
                i++;
                Parsed_str[tempIndex++] = '\0';

                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG," pattern: %s Parsed_str : %s",pattern[j],Parsed_str);
                if (isvalid_str == true)
                {
                    if( j == 1)/* breath time */
                        ledBreathCust->breath_up_time_in_ms = atoi(Parsed_str);
                    else if ( j ==2 )
                        ledBreathCust->sleep_time_in_ms = atoi(Parsed_str);
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"breath time %s is not a proper",Parsed_str);
                    return NOT_OK;
                }
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"pattern not proper");
                return NOT_OK;
            }
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"pattern[%s] not matching",pattern[j]);
            return NOT_OK;
        }
    }

    /* str should be "COMMAND_LED:10:1,STANDBY_LED:100:25,RECORD_LED:0:0" */
    str = str + i;
    i = 0;
    strLength = strlen(str);

    while( i < strLength )
    {
        if (((str[i] >= 'a') && (str[i] <= 'z') ) || ((str[i] >= 'A') && (str[i] <= 'Z') ) ||
            ((str[i] >= '0') && (str[i] <= '9') ) || (str[i] == '_') || (str[i] == ':'))
        {
            /*Getting the target LED*/
            for(tempIndex=0 ; (str[i] != ':') ; tempIndex++, i++)
            {
                targetLED[tempIndex] = str[i];
            }

            /* targetLED should be like "COMMAND_LED" / "STANDBY_LED" etc */
            targetLED[tempIndex] = '\0';

            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"targetLED pattern: %s",targetLED);

            if( targetLEDIndex >=  MAX_LED_CUSTOMIZATIONS )
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"Reached Max targetLED idx %d",targetLEDIndex);
                return NOT_OK;
            }

            if( -1 == ( ledBreathCust->customization_breath[targetLEDIndex].ledType = getLEDType(targetLED) ) )
            {
                USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"targetLED is not a proper LED");
                return NOT_OK;
            }

            for(j=0; j < 2; j++)
            {
                /*  idx 0 (Max)str should be ":10:1,STANDBY_LED:100:25,RECORD_LED:0:0"
                    idx 1 (min)str should be ":1,STANDBY_LED:100:25,RECORD_LED:0:0" */

                /* Parse max/min luminosity(brightness) value from userIO.cfg */
                if (str[i] ==':')
                {
                    char luminosity_str[4];
                    bool isvalid_luminosity=true;
                    int  maxdigits=3;

                    /* skip ':' and parse store rest of the numbers till ',' */
                    i++;

                    /*  idx 0 (Max)str should be "10:1,STANDBY_LED:100:25,RECORD_LED:0:0"
                        idx 1 (min)str should be "1,STANDBY_LED:100:25,RECORD_LED:0:0" */
                    for( tempIndex=0;
                         ((str[i] != delimiters[j]) && (str[i] != '\0') && (str[i] != '\n') && ( maxdigits != 0) );
                         tempIndex++, i++, maxdigits--)
                    {
                        if ((str[i] >= '0') && (str[i] <= '9'))
                            luminosity_str[tempIndex] = str[i];
                        else
                            isvalid_luminosity=false;

                       maxdigits--;
                    }
                    luminosity_str[tempIndex++] = '\0';
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG," %s luminosity luminosity_str : %s"
                        ,(j == 0) ? "max":"min",luminosity_str);

                    if (isvalid_luminosity==true)
                    {
                        if( j == 0)/* breath time */
                            ledBreathCust->customization_breath[targetLEDIndex].max_luminosity = atoi(luminosity_str);
                        else if ( j == 1 )
                            ledBreathCust->customization_breath[targetLEDIndex].min_luminosity = atoi(luminosity_str);
                    }
                    else
                    {
                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"%s luminosity %s is not a proper"
                            ,(j == 0) ? "max":"min",luminosity_str);
                        return NOT_OK;
                    }
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"pattern not proper");
                    return NOT_OK;
                }
            }

            /* skip ',' str should be "STANDBY_LED:100:25,RECORD_LED:0:0"*/
            i++;

            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"Led:%d max:%d min:%d",
            ledBreathCust->customization_breath[targetLEDIndex].ledType,
            ledBreathCust->customization_breath[targetLEDIndex].max_luminosity,
            ledBreathCust->customization_breath[targetLEDIndex].min_luminosity);
            targetLEDIndex++;
        }
        else
        {
            i++;
        }
    }
    ledBreathCust->noOfEntries = targetLEDIndex;

    return OK;
}

/******************************************************************************
 * Function:      Map_HDI_LED_BREATH_HDICDI_Values()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  Copies the corresponding, hdi/cdi values based on the hdi/cdi strings..
 ******************************************************************************/
static void Map_HDI_LED_BREATH_HDICDI_Values()
{
    int i,j;
    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"Map_HDI_LED_BREATH_HDICDI_Values. No of LED Breath : %d",noOfLEDBreath);
    for (i=0; i < noOfLEDBreath; i++)
    {
        for (j=0;j<ledBreath[i].noOfEntries;j++)
        {
            getCDI_FP_LED_Value(ledBreath[i].customization_breath[j].ledType, &ledBreath[i].customization_breath[j].cdiLed);
        }
    }

}
#endif /* FP_LED_BREATH_SUPPORT */

/******************************************************************************
 * Function:      CopyHDICDIValuePairs()
 * Inputs:         User_IO_Config structure, hdiString and CdiString.
 * Ouputs:        None
 * Returns:       None
 * Description:  Copies the hdi/cdi strings to the User_IO_Structure.
 ******************************************************************************/
int CopyHDICDIValuePairs(User_IO_Config *uConfig,char *hdistring,char *cdistring)
{
    strcpy(uConfig->hdi_USR_IO_str,hdistring);
    strcpy(uConfig->cdi_USR_IO_str,cdistring);
    return OK;
}

/******************************************************************************
 * Function:      Map_IR_HDICDI_Values()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  Copies the corresponding, hdi/cdi values based on the hdi/cdi strings..
 ******************************************************************************/
void Map_IR_HDICDI_Values()
{
    int irKeyIndex,hdiKeyIndex,cdiKeyIndex;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"================================================================");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"IR Keys read and parsed from userio.cfg file ...................");

    for (irKeyIndex =0; irKeyIndex< user_IO_IR_KEY_Config_Len; irKeyIndex++)
    {
        /* Now for the hdi_USR_IO_str, copy the corresponding hdi_val. IR_HDI_Mappings, holds the
           string and value pairs for the HDI tokens */
        for (hdiKeyIndex=0; hdiKeyIndex < MAX_USR_IO_CONFIG_IR_KEYS; hdiKeyIndex++)
        {
            /* Compare the hdi_USR_IO_str with the token name, if they match, copy the tokenId to hdi_val */
            if(strcmp(user_IO_IR_KEY_Config[irKeyIndex].hdi_USR_IO_str,IR_HDI_Mappings[hdiKeyIndex].tokenName) == 0)
            {
                user_IO_IR_KEY_Config[irKeyIndex].hdi_val = IR_HDI_Mappings[hdiKeyIndex].tokenId;
                break;
            }
        }

        /* When the hdi_val is of the type HDI_EV_IR_REMOTES_SUPPORTED, its corresponding,
           cdistring has the count of remotes supported */
        if (user_IO_IR_KEY_Config[irKeyIndex].hdi_val == HDI_EV_IR_REMOTES_SUPPORTED)
        {
            user_IO_IR_KEY_Config[irKeyIndex].cdi_val = atoi(user_IO_IR_KEY_Config[irKeyIndex].cdi_USR_IO_str);
        }

        /* Now for the cdi_USR_IO_str, copy the corresponding cdi_val. User_CDI_Mappings, holds the
           string and value pairs for the CDI tokens */
        for (cdiKeyIndex=0; cdiKeyIndex < MAX_USR_IO_CONFIG_CDI_KEYS; cdiKeyIndex++)
        {
            /* Compare the cdi_USR_IO_str with the token name, if they match, copy the tokenId to cdi_val */
            if(strcmp(user_IO_IR_KEY_Config[irKeyIndex].cdi_USR_IO_str,User_CDI_Mappings[cdiKeyIndex].tokenName) == 0)
            {
                user_IO_IR_KEY_Config[irKeyIndex].cdi_val = User_CDI_Mappings[cdiKeyIndex].tokenId;
                break;
            }
        }

        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"%s=0x%x %s=0x%x ",
                user_IO_IR_KEY_Config[irKeyIndex].hdi_USR_IO_str,user_IO_IR_KEY_Config[irKeyIndex].hdi_val,
                user_IO_IR_KEY_Config[irKeyIndex].cdi_USR_IO_str,user_IO_IR_KEY_Config[irKeyIndex].cdi_val);
    }

    /* Sort the user_IO_IR_KEY_Config Structure based on the cdi_val */
    sort_CDIkeys(user_IO_IR_KEY_Config, 0,user_IO_IR_KEY_Config_Len-1);
}

void Map_IR_VIRTUAL_Key_HDICDI_Values()
{
    int irKeyIndex,hdiKeyIndex,cdiKeyIndex;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"================================================================");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"shim_usrio.c Map_IR_VIRTUAL_Key_HDICDI_Values: IR Keys read and parsed from userio.cfg file ...................");

    for (irKeyIndex =0; irKeyIndex< user_IO_VIRTUAL_Key_Config_Len; irKeyIndex++)
    {
        /* Now for the hdi_USR_IO_str, copy the corresponding hdi_val. IR_VIRTUAL_Key_Mappings, holds the
           string and value pairs for the HDI tokens */
        for (hdiKeyIndex=0; hdiKeyIndex < MAX_USR_IO_CONFIG_VIRTUAL_KEYS; hdiKeyIndex++)
        {
            /* Compare the hdi_USR_IO_str with the token name, if they match, copy the tokenId to hdi_val */
            if(strcmp(user_IO_VIRTUAL_Key_Config[irKeyIndex].hdi_USR_IO_str,IR_VIRTUAL_Key_Mappings[hdiKeyIndex].tokenName) == 0)
            {
                user_IO_VIRTUAL_Key_Config[irKeyIndex].hdi_val = IR_VIRTUAL_Key_Mappings[hdiKeyIndex].tokenId;
                break;
            }
        }

        /* When the hdi_val is of the type HDI_EV_IR_REMOTES_SUPPORTED, its corresponding,
           cdistring has the count of remotes supported */
        if (user_IO_VIRTUAL_Key_Config[irKeyIndex].hdi_val == HDI_EV_IR_REMOTES_SUPPORTED)
        {
            user_IO_VIRTUAL_Key_Config[irKeyIndex].cdi_val = atoi(user_IO_VIRTUAL_Key_Config[irKeyIndex].cdi_USR_IO_str);
        }

        /* Now for the cdi_USR_IO_str, copy the corresponding cdi_val. User_CDI_Mappings, holds the
           string and value pairs for the CDI tokens */
        for (cdiKeyIndex=0; cdiKeyIndex < MAX_USR_IO_CONFIG_CDI_KEYS; cdiKeyIndex++)
        {
            /* Compare the cdi_USR_IO_str with the token name, if they match, copy the tokenId to cdi_val */
            if(strcmp(user_IO_VIRTUAL_Key_Config[irKeyIndex].cdi_USR_IO_str,User_CDI_Mappings[cdiKeyIndex].tokenName) == 0)
            {
                user_IO_VIRTUAL_Key_Config[irKeyIndex].cdi_val = User_CDI_Mappings[cdiKeyIndex].tokenId;
                break;
            }
        }

        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"hdi->%s=0x%x cdi->%s=0x%x ",
                user_IO_VIRTUAL_Key_Config[irKeyIndex].hdi_USR_IO_str,user_IO_VIRTUAL_Key_Config[irKeyIndex].hdi_val,
                user_IO_VIRTUAL_Key_Config[irKeyIndex].cdi_USR_IO_str,user_IO_VIRTUAL_Key_Config[irKeyIndex].cdi_val);
    }

    /* Sort the user_IO_VIRTUAL_Key_Config Structure based on the cdi_val */
    sort_CDIkeys(user_IO_VIRTUAL_Key_Config, 0,user_IO_VIRTUAL_Key_Config_Len-1);
}

/******************************************************************************
 * Function:      Map_RF_CTRL_HDICDI_Values()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  Copies the corresponding, hdi/cdi values based on the hdi/cdi strings..
 ******************************************************************************/
void Map_RF_CTRL_HDICDI_Values()
{
    int irKeyIndex,hdiKeyIndex,cdiKeyIndex;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"================================================================");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"IR Keys read and parsed from userio.cfg file ...................");

    for (irKeyIndex =0; irKeyIndex< user_IO_RF_CTRL_Config_Len; irKeyIndex++)
    {
        /* Now for the hdi_USR_IO_str, copy the corresponding hdi_val. IR_HDI_Mappings, holds the
           string and value pairs for the HDI tokens */
        for (hdiKeyIndex=0; hdiKeyIndex < MAX_USR_IO_CONFIG_IR_KEYS; hdiKeyIndex++)
        {
            /* Compare the hdi_USR_IO_str with the token name, if they match, copy the tokenId to hdi_val */
            if(strcmp(user_IO_RF_CTRL_Config[irKeyIndex].hdi_USR_IO_str,RF_CTRL_HDI_Mappings[hdiKeyIndex].tokenName) == 0)
            {
                user_IO_RF_CTRL_Config[irKeyIndex].hdi_val = RF_CTRL_HDI_Mappings[hdiKeyIndex].tokenId;
                break;
            }
        }

        /* When the hdi_val is of the type HDI_EV_IR_REMOTES_SUPPORTED, its corresponding,
           cdistring has the count of remotes supported */
        if (user_IO_RF_CTRL_Config[irKeyIndex].hdi_val == HDI_EV_IR_REMOTES_SUPPORTED)
        {
            user_IO_RF_CTRL_Config[irKeyIndex].cdi_val = atoi(user_IO_RF_CTRL_Config[irKeyIndex].cdi_USR_IO_str);
        }

        /* Now for the cdi_USR_IO_str, copy the corresponding cdi_val. User_CDI_Mappings, holds the
           string and value pairs for the CDI tokens */
        for (cdiKeyIndex=0; cdiKeyIndex < MAX_USR_IO_CONFIG_CDI_KEYS; cdiKeyIndex++)
        {
            /* Compare the cdi_USR_IO_str with the token name, if they match, copy the tokenId to cdi_val */
            if(strcmp(user_IO_RF_CTRL_Config[irKeyIndex].cdi_USR_IO_str,RF_CDI_Mappings[cdiKeyIndex].tokenName) == 0)
            {
                user_IO_RF_CTRL_Config[irKeyIndex].cdi_val = RF_CDI_Mappings[cdiKeyIndex].tokenId;
                break;
            }
        }

        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"%s=0x%x %s=0x%x ",
                user_IO_RF_CTRL_Config[irKeyIndex].hdi_USR_IO_str,user_IO_RF_CTRL_Config[irKeyIndex].hdi_val,
                user_IO_RF_CTRL_Config[irKeyIndex].cdi_USR_IO_str,user_IO_RF_CTRL_Config[irKeyIndex].cdi_val);
    }

    /* Sort the user_IO_IR_KEY_Config Structure based on the cdi_val */
    sort_CDIkeys(user_IO_RF_CTRL_Config, 0,user_IO_RF_CTRL_Config_Len-1);
}

/******************************************************************************
 * Function:      Map_RF_KYB_HDICDI_Values()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  Copies the corresponding, hdi/cdi values based on the hdi/cdi strings..
 ******************************************************************************/
void Map_RF_KYB_HDICDI_Values()
{
    int irKeyIndex,hdiKeyIndex,cdiKeyIndex;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"================================================================");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"IR Keys read and parsed from userio.cfg file ...................");

    for (irKeyIndex =0; irKeyIndex< user_IO_RF_KYB_Config_Len; irKeyIndex++)
    {
        /* Now for the hdi_USR_IO_str, copy the corresponding hdi_val. IR_HDI_Mappings, holds the
           string and value pairs for the HDI tokens */
        for (hdiKeyIndex=0; hdiKeyIndex < MAX_USR_IO_CONFIG_IR_KEYS; hdiKeyIndex++)
        {
            /* Compare the hdi_USR_IO_str with the token name, if they match, copy the tokenId to hdi_val */
            if(strcmp(user_IO_RF_KYB_Config[irKeyIndex].hdi_USR_IO_str,RF_KYB_HDI_Mappings[hdiKeyIndex].tokenName) == 0)
            {
                user_IO_RF_KYB_Config[irKeyIndex].hdi_val = RF_KYB_HDI_Mappings[hdiKeyIndex].tokenId;
                break;
            }
        }

        /* When the hdi_val is of the type HDI_EV_IR_REMOTES_SUPPORTED, its corresponding,
           cdistring has the count of remotes supported */
        if (user_IO_RF_KYB_Config[irKeyIndex].hdi_val == HDI_EV_IR_REMOTES_SUPPORTED)
        {
            user_IO_RF_KYB_Config[irKeyIndex].cdi_val = atoi(user_IO_RF_KYB_Config[irKeyIndex].cdi_USR_IO_str);
        }

        /* Now for the cdi_USR_IO_str, copy the corresponding cdi_val. User_CDI_Mappings, holds the
           string and value pairs for the CDI tokens */
        for (cdiKeyIndex=0; cdiKeyIndex < MAX_USR_IO_CONFIG_CDI_KEYS; cdiKeyIndex++)
        {
            /* Compare the cdi_USR_IO_str with the token name, if they match, copy the tokenId to cdi_val */
            if(strcmp(user_IO_RF_KYB_Config[irKeyIndex].cdi_USR_IO_str,RF_CDI_Mappings[cdiKeyIndex].tokenName) == 0)
            {
                user_IO_RF_KYB_Config[irKeyIndex].cdi_val = RF_CDI_Mappings[cdiKeyIndex].tokenId;
                break;
            }
        }

        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"%s=0x%x %s=0x%x ",
                user_IO_RF_KYB_Config[irKeyIndex].hdi_USR_IO_str,user_IO_RF_KYB_Config[irKeyIndex].hdi_val,
                user_IO_RF_KYB_Config[irKeyIndex].cdi_USR_IO_str,user_IO_RF_KYB_Config[irKeyIndex].cdi_val);
    }

    /* Sort the user_IO_IR_KEY_Config Structure based on the cdi_val */
    sort_CDIkeys(user_IO_RF_KYB_Config, 0,user_IO_RF_KYB_Config_Len-1);
}

/******************************************************************************
 * Function:      Map_FP_HDICDI_Values()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  Copies the corresponding, hdi/cdi values based on the hdi/cdi strings..
 ******************************************************************************/
void Map_FP_HDICDI_Values()
{
    int fpKeyIndex,hdiKeyIndex,cdiKeyIndex;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"================================================================");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"FP Keys read and parsed from userio.cfg file ...................");

    for (fpKeyIndex =0; fpKeyIndex < user_IO_FP_KEY_Config_Len; fpKeyIndex++)
    {
        /* Now for the hdi_USR_IO_str, copy the corresponding hdi_val. FP_HDI_Mappings, holds the
           string and value pairs for the HDI tokens */
        for (hdiKeyIndex=0; hdiKeyIndex < MAX_USR_IO_CONFIG_FP_KEYS; hdiKeyIndex++)
        {
            /* Compare the hdi_USR_IO_str with the token name, if they match, copy the tokenId to hdi_val */
            if(strcmp(user_IO_FP_KEY_Config[fpKeyIndex].hdi_USR_IO_str,FP_HDI_Mappings[hdiKeyIndex].tokenName) == 0)
            {
                user_IO_FP_KEY_Config[fpKeyIndex].hdi_val = FP_HDI_Mappings[hdiKeyIndex].tokenId;
                break;
            }
        }

        /* Now for the cdi_USR_IO_str, copy the corresponding cdi_val. User_CDI_Mappings, holds the
           string and value pairs for the CDI tokens */
        for (cdiKeyIndex=0; cdiKeyIndex < MAX_USR_IO_CONFIG_CDI_KEYS; cdiKeyIndex++)
        {
            /* Compare the cdi_USR_IO_str with the token name, if they match, copy the tokenId to cdi_val */
            if(strcmp(user_IO_FP_KEY_Config[fpKeyIndex].cdi_USR_IO_str,User_CDI_Mappings[cdiKeyIndex].tokenName) == 0)
            {
                user_IO_FP_KEY_Config[fpKeyIndex].cdi_val = User_CDI_Mappings[cdiKeyIndex].tokenId;
                break;
            }
        }

        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"%s=0x%x---%s=0x%x ",
                user_IO_FP_KEY_Config[fpKeyIndex].hdi_USR_IO_str,user_IO_FP_KEY_Config[fpKeyIndex].hdi_val,
                user_IO_FP_KEY_Config[fpKeyIndex].cdi_USR_IO_str,user_IO_FP_KEY_Config[fpKeyIndex].cdi_val);
    }

    /* Sort the user_IO_FP_KEY_Config Structure based on the cdi_val */
    sort_CDIkeys(user_IO_FP_KEY_Config, 0,user_IO_FP_KEY_Config_Len-1);
}

/******************************************************************************
 * Function:      Map_BCA_HDICDI_Values()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  Copies the corresponding, hdi/cdi values based on the hdi/cdi strings..
 ******************************************************************************/
void Map_BCA_HDICDI_Values()
{
    int bcaKeyIndex,hdiKeyIndex;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"================================================================");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"BCA Keys read and parsed from userio.cfg file ..................");

    for (bcaKeyIndex =0; bcaKeyIndex < user_IO_BCA_Config_Len; bcaKeyIndex++)
    {
        /* Now for the hdi_USR_IO_str, copy the corresponding hdi_val. BCA_HDI_Mappings, holds the
           string and value pairs for the HDI tokens */
        for (hdiKeyIndex=0; hdiKeyIndex < MAX_USR_IO_CONFIG_BCA_KEYS; hdiKeyIndex++)
        {
            /* Compare the hdi_USR_IO_str with the token name, if they match, copy the tokenId to hdi_val */
            if(strcmp(user_IO_BCA_Config[bcaKeyIndex].hdi_USR_IO_str, BCA_HDI_Mappings[hdiKeyIndex].tokenName) == 0)
            {
                user_IO_BCA_Config[bcaKeyIndex].hdi_val = BCA_HDI_Mappings[hdiKeyIndex].tokenId;
                break;
            }
        }

        /* cdi_values for BCA_Keys are configured in the userIO.cfg file. Check if the user has configured
           some value. If so, copy it to the cdi_val variable */
        if(strlen(user_IO_BCA_Config[bcaKeyIndex].cdi_USR_IO_str) > 0)
        {
            int hex=0;
            sscanf(user_IO_BCA_Config[bcaKeyIndex].cdi_USR_IO_str, "%X", &hex);
            user_IO_BCA_Config[bcaKeyIndex].cdi_val = hex;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No mapped CDI BCA value for %s in userio.cfg file ",user_IO_BCA_Config[bcaKeyIndex].hdi_USR_IO_str);
        }

        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"%s=0x%x---%s=0x%x ",
                user_IO_BCA_Config[bcaKeyIndex].hdi_USR_IO_str,user_IO_BCA_Config[bcaKeyIndex].hdi_val,
                user_IO_BCA_Config[bcaKeyIndex].cdi_USR_IO_str,user_IO_BCA_Config[bcaKeyIndex].cdi_val);
    }

}

/******************************************************************************
 * Function:      Map_RELAY_DEVICE_HDICDI_Values()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  Copies the corresponding, hdi/cdi values based on the hdi/cdi strings..
 ******************************************************************************/
void Map_RELAY_DEVICE_HDICDI_Values(char *hdi, char *cdi)
{
    int tokenMapIndex;

    for (tokenMapIndex =0; tokenMapIndex < GPIO_MAX_DEVICE_TYPE; tokenMapIndex++)
    {
        if(strcmp(hdi,RELAY_DEVICE_HDI_Mappings[tokenMapIndex].tokenName) == 0)
        {
            gRelayDevice.hdi_cdi_map[tokenMapIndex].hdi_val = RELAY_DEVICE_HDI_Mappings[tokenMapIndex].tokenId;
            gRelayDevice.hdi_cdi_map[tokenMapIndex].cdi_val = atoi(cdi);
            USERIO_DBG(FEATURE_RELAY,SHIM_LOG_ERROR, "Device: %s is configured.", hdi);
            break;
        }
        else
        {
            USERIO_DBG(FEATURE_RELAY,SHIM_LOG_ERROR, "Device: %s is not configured.", hdi);
        }
    }
}

/******************************************************************************
 * Function:      Map_LED_HDICDI_Values()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  Copies the corresponding, hdi/cdi values based on the hdi/cdi strings..
 ******************************************************************************/
void Map_LED_HDICDI_Values()
{
#ifdef USR_IO_FP_LED_SUPPORTED
    int ledKeyIndex,hdiKeyIndex;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"================================================================");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"LED Keys read and parsed from userio.cfg file ..................");

    for (ledKeyIndex =0; ledKeyIndex < user_IO_LED_Config_Len; ledKeyIndex++)
    {
        /* Now for the hdi_USR_IO_str, copy the corresponding hdi_val. LED_Mappings, holds the
           string and value pairs for the HDI tokens */
        for (hdiKeyIndex=0; hdiKeyIndex < MAX_USR_IO_CONFIG_LED_KEYS; hdiKeyIndex++)
        {
            /* Compare the hdi_USR_IO_str with the token name, if they match, copy the tokenId to hdi_val */
            if(strcmp(user_IO_LED_Config[ledKeyIndex].hdi_USR_IO_str, LED_Mappings[hdiKeyIndex].tokenName) == 0)
            {
                user_IO_LED_Config[ledKeyIndex].hdi_val = LED_Mappings[hdiKeyIndex].tokenId;
                break;
            }
        }

        /* cdi_values for LED_Keys are configured in the userIO.cfg file. Check if the user has configured
           some value. If so, copy it to the cdi_val variable */
        if(strlen(user_IO_LED_Config[ledKeyIndex].cdi_USR_IO_str) > 0)
        {
            user_IO_LED_Config[ledKeyIndex].cdi_val = atoi(user_IO_LED_Config[ledKeyIndex].cdi_USR_IO_str);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No mapped CDI LED value for %s in userio.cfg file ",user_IO_LED_Config[ledKeyIndex].hdi_USR_IO_str);
        }

        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"%s=0x%x---%s=0x%x ",
                user_IO_LED_Config[ledKeyIndex].hdi_USR_IO_str,user_IO_LED_Config[ledKeyIndex].hdi_val,
                user_IO_LED_Config[ledKeyIndex].cdi_USR_IO_str,user_IO_LED_Config[ledKeyIndex].cdi_val);
    }

    /* Sort the user_IO_LED_Config Structure based on the hdi_val */
    sort_HDIkeys(user_IO_LED_Config, 0,user_IO_LED_Config_Len-1);
#endif
}

/******************************************************************************
 * Function:      Map_HDI_LED_HDICDI_Values()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  Copies the corresponding, hdi/cdi values based on the hdi/cdi strings..
 ******************************************************************************/
void Map_HDI_LED_HDICDI_Values()
{
#ifdef USR_IO_FP_LED_SUPPORTED
    int hdiLedKeyIndex,hdiKeyIndex;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"================================================================");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"HDILED Keys read and parsed from userio.cfg file ...............");

    for (hdiLedKeyIndex =0; hdiLedKeyIndex < user_IO_SPIN_LED_Config_Len; hdiLedKeyIndex++)
    {
        /* Now for the hdi_USR_IO_str, copy the corresponding hdi_val. HDI_LED_Mappings, holds the
           string and value pairs for the HDI tokens */
        for (hdiKeyIndex=0; hdiKeyIndex < MAX_USR_IO_CONFIG_SPIN_LED_KEYS; hdiKeyIndex++)
        {
            /* Compare the hdi_USR_IO_str with the token name, if they match, copy the tokenId to hdi_val */
            if(strcmp(user_IO_SPIN_LED_Config[hdiLedKeyIndex].hdi_USR_IO_str, HDI_LED_Mappings[hdiKeyIndex].tokenName) == 0)
            {
                user_IO_SPIN_LED_Config[hdiLedKeyIndex].hdi_val = HDI_LED_Mappings[hdiKeyIndex].tokenId;
                break;
            }
        }

        /* cdi_values for HDILED_Keys are configured in the userIO.cfg file. Check if the user has configured
           some value. If so, copy it to the cdi_val variable */
        if(strlen(user_IO_SPIN_LED_Config[hdiLedKeyIndex].cdi_USR_IO_str) > 0)
        {
            user_IO_SPIN_LED_Config[hdiLedKeyIndex].cdi_val = atoi(user_IO_SPIN_LED_Config[hdiLedKeyIndex].cdi_USR_IO_str);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"No mapped CDI LED for %s in userio.cfg file ",user_IO_SPIN_LED_Config[hdiLedKeyIndex].hdi_USR_IO_str);
        }

        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"%s=0x%x---%s=0x%x ",
                user_IO_SPIN_LED_Config[hdiLedKeyIndex].hdi_USR_IO_str,user_IO_SPIN_LED_Config[hdiLedKeyIndex].hdi_val,
                user_IO_SPIN_LED_Config[hdiLedKeyIndex].cdi_USR_IO_str,user_IO_SPIN_LED_Config[hdiLedKeyIndex].cdi_val);
    }

    /* Sort the user_IO_SPIN_LED_Config Structure based on the hdi_val */
    sort_HDIkeys(user_IO_SPIN_LED_Config, 0,user_IO_SPIN_LED_Config_Len-1);
#endif
}

/******************************************************************************
 * Function:      Map_DBG_HDICDI_Values()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  Copies the corresponding, hdi/cdi values based on the hdi/cdi strings..
 ******************************************************************************/
void Map_DBG_HDICDI_Values()
{
    unsigned int str_index = 0;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"================================================================");
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"HDI DBG Keys read and parsed from userio.cfg file ..............");

    for(str_index=0; str_index<user_IO_DBG_Config_Len; str_index++)
    {
        /* This is for HDI key mapping i.e. getting the actual value of the string */
        if(strcmp(user_IO_DBG_Config[str_index].hdi_USR_IO_str,"HDI_CHANNEL_CHANGE_DBG") == 0)
        {
            user_IO_DBG_Config[str_index].hdi_val = HDI_CHANNEL_CHANGE_DBG;
        }
        else if(strcmp(user_IO_DBG_Config[str_index].hdi_USR_IO_str,"HDI_TUNER_STABLE_LOCK_PERIOD") == 0)
        {
                user_IO_DBG_Config[str_index].hdi_val = HDI_TUNER_STABLE_LOCK_PERIOD;
        }
        else if(strcmp(user_IO_DBG_Config[str_index].hdi_USR_IO_str,"HDI_TUNER_NO_LOCK_TIMEOUT_PERIOD") == 0)
        {
                user_IO_DBG_Config[str_index].hdi_val = HDI_TUNER_NO_LOCK_TIMEOUT_PERIOD;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"No Mapping for %s key in this function  ",user_IO_DBG_Config[str_index].hdi_USR_IO_str );
        }

        /* Convert ascii value to integer */
        if(strlen(user_IO_DBG_Config[str_index].cdi_USR_IO_str) > 0)
        {
            user_IO_DBG_Config[str_index].cdi_val = atoi(user_IO_DBG_Config[str_index].cdi_USR_IO_str);
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"No mapped Channel change dbg value for %s in userio.cfg file ",user_IO_DBG_Config[str_index].hdi_USR_IO_str);
        }

        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"%s=0x%x---%s=0x%x ",
                user_IO_DBG_Config[str_index].hdi_USR_IO_str,user_IO_DBG_Config[str_index].hdi_val,
                user_IO_DBG_Config[str_index].cdi_USR_IO_str,user_IO_DBG_Config[str_index].cdi_val);
    }
}

/******************************************************************************
 * Function:      Map_HDI_LED_CUST_HDICDI_Values()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  Copies the corresponding, hdi/cdi values based on the hdi/cdi strings..
 ******************************************************************************/
void Map_HDI_LED_CUST_HDICDI_Values()
{
#ifdef USR_IO_FP_LED_SUPPORTED
    int i,j;
    USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"Map_HDI_LED_CUST_HDICDI_Values. No of LED Customizations : %d",noOfLEDCustomizations);
    for (i=0; i < noOfLEDCustomizations; i++)
    {
        getCDI_FP_LED_Value(ledCustomizations[i].ledType, &ledCustomizations[i].cdiLed);
        for (j=0;j<ledCustomizations[i].noOfEntries;j++)
        {
            getCDI_FP_LED_Value(ledCustomizations[i].customization[j].ledType, &ledCustomizations[i].customization[j].cdiLed);
        }
    }

#endif
}

/******************************************************************************
 * Function:      ReadUserIO_Config()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI status code
 * Description:  Read the configuration from userio.cfg file and populate the appropriate structures.
 ******************************************************************************/
HDI_STATUS ReadUserIO_Config(void)
{
    FILE *fp;
    int iRetVal;
    int pattern;

#ifdef USR_IO_IR_SUPPORTED
    uint32_t tempInterval;
#endif
    char buf[USR_IO_FILE_LINE_LEN];
    char hdistring[USR_O_STR_LEN];
    char cdistring[USR_O_STR_LEN];
#ifdef SHIM_CONFIG_MULTIKEY_SUPPORT
    int i,j;
    char **tempmultikey = NULL;
    static int multikeycount = 0;
#endif
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");

    /* Open the userIO.cfg file in read mode. */
    fp = fopen(USER_IO_FILE_NAME,"r");
    if (!fp)
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Failed to open the userIO.cfg file. errno = %d ",errno);
        return NOT_OK;
    }

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"userIO.cfg file opened successfully ");
    /* Read through the file till we reach end of the file, one line at a time. */
    while (fgets(buf,USR_IO_FILE_LINE_LEN,fp))
    {
        /* Buf holds the contents of a single line from the file. Parse the buffer, to identify which
           HDI_XXXX pattern it corresponds to. */
        pattern = ParseBufferForPattern(buf);
        switch (pattern)
        {
            case HDI_EV_IR:
                /* Get the HDI,CDI strings from the buffer */
                ParseBufferForHDICDIPairs(buf,hdistring,cdistring);
                if (strstr(hdistring, "HDI_EV_IR_KEY_VIRTUAL")) 
                {
                    /* This comparision is to make sure that we dont over flow the user_IO_IR_KEY_Config buffer */
                    if (user_IO_VIRTUAL_Key_Config_Len	< MAX_USR_IO_CONFIG_VIRTUAL_KEYS)
                    {
                        /* Copy the hdi, cdi pairs to user_IO_IR_KEY_Config structure */
                        iRetVal = CopyHDICDIValuePairs(&user_IO_VIRTUAL_Key_Config[user_IO_VIRTUAL_Key_Config_Len], hdistring,cdistring);
                        if (iRetVal == OK)
                        {
                            user_IO_VIRTUAL_Key_Config_Len++;
                        }
                    }
                    else
                    {
                        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No space in user_IO_VIRTUAL_Key_Config array. Array len = %d ",MAX_USR_IO_CONFIG_VIRTUAL_KEYS);
                    }
                }
                else 
                {
                    /* This comparision is to make sure that we dont over flow the user_IO_IR_KEY_Config buffer */
                    if (user_IO_IR_KEY_Config_Len  < MAX_USR_IO_CONFIG_IR_KEYS)
                    {
                        /* Copy the hdi, cdi pairs to user_IO_IR_KEY_Config structure */
                        iRetVal = CopyHDICDIValuePairs(&user_IO_IR_KEY_Config[user_IO_IR_KEY_Config_Len], hdistring,cdistring);
                        if (iRetVal == OK)
                        {
                            user_IO_IR_KEY_Config_Len++;
                        }
                    }
                    else
                    {
                        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No space in user_IO_IR_KEY_Config array. Array len = %d ",MAX_USR_IO_CONFIG_IR_KEYS);
                    }
                }
                break;
#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
            case HDI_EV_RF_CTRL:
                /* Get the HDI,CDI strings from the buffer */
                ParseBufferForHDICDIPairs(buf,hdistring,cdistring);
                /* This comparision is to make sure that we dont over flow the user_IO_IR_KEY_Config buffer */
                if (user_IO_RF_CTRL_Config_Len  < MAX_USR_IO_CONFIG_IR_KEYS)
                {
                    /* Copy the hdi, cdi pairs to user_IO_IR_KEY_Config structure */
                    iRetVal = CopyHDICDIValuePairs(&user_IO_RF_CTRL_Config[user_IO_RF_CTRL_Config_Len], hdistring,cdistring);
                    if (iRetVal == OK)
                    {
                        user_IO_RF_CTRL_Config_Len++;
                    }
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No space in user_IO_RF_CTRL_Config array. Array len = %d ",MAX_USR_IO_CONFIG_IR_KEYS);
                }
                break;
            case HDI_EV_RF_KYB:
                /* Get the HDI,CDI strings from the buffer */
                ParseBufferForHDICDIPairs(buf,hdistring,cdistring);
                /* This comparision is to make sure that we dont over flow the user_IO_IR_KEY_Config buffer */
                if (user_IO_RF_KYB_Config_Len  < MAX_USR_IO_CONFIG_IR_KEYS)
                {
                    /* Copy the hdi, cdi pairs to user_IO_IR_KEY_Config structure */
                    iRetVal = CopyHDICDIValuePairs(&user_IO_RF_KYB_Config[user_IO_RF_KYB_Config_Len], hdistring,cdistring);
                    if (iRetVal == OK)
                    {
                        user_IO_RF_KYB_Config_Len++;
                    }
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No space in user_IO_RF_KYB_Config array. Array len = %d ",MAX_USR_IO_CONFIG_IR_KEYS);
                }
                break;
#endif
            case HDI_EV_FP_KEY:
                /* Get the HDI,CDI strings from the buffer */
                ParseBufferForHDICDIPairs(buf,hdistring,cdistring);

                /* This comparision is to make sure that we dont over flow the user_IO_FP_KEY_Config buffer */
                if (user_IO_FP_KEY_Config_Len  < MAX_USR_IO_CONFIG_FP_KEYS)
                {
                    /* Copy the hdi, cdi pairs to user_IO_FP_KEY_Config structure */
                    iRetVal = CopyHDICDIValuePairs(&user_IO_FP_KEY_Config[user_IO_FP_KEY_Config_Len], hdistring,cdistring);
                    if (iRetVal == OK)
                    {
                        user_IO_FP_KEY_Config_Len++;
                    }
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No space in user_IO_FP_KEY_Config array. Array len = %d ",MAX_USR_IO_CONFIG_FP_KEYS);
                }
                break;
#ifdef USR_IO_FP_LED_SUPPORTED
            case HDI_LED:
                /* Get the HDI,CDI strings from the buffer */
                ParseBufferForHDICDIPairs(buf,hdistring,cdistring);

                /* This comparision is to make sure that we dont over flow the user_IO_SPIN_LED_Config buffer */
                if (user_IO_SPIN_LED_Config_Len  < MAX_USR_IO_CONFIG_SPIN_LED_KEYS)
                {
                    /* Copy the hdi, cdi pairs to user_IO_SPIN_LED_Config structure */
                    iRetVal = CopyHDICDIValuePairs(&user_IO_SPIN_LED_Config[user_IO_SPIN_LED_Config_Len], hdistring,cdistring);
                    if (iRetVal == OK) user_IO_SPIN_LED_Config_Len++;
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No space in user_IO_SPIN_LED_Config array. Array len = %d",MAX_USR_IO_CONFIG_SPIN_LED_KEYS);
                }
                break;
            case LED:
                ParseBufferForHDICDIPairs(buf,hdistring,cdistring);
                if (user_IO_LED_Config_Len  < MAX_USR_IO_CONFIG_LED_KEYS)
                {
                    iRetVal = CopyHDICDIValuePairs(&user_IO_LED_Config[user_IO_LED_Config_Len], hdistring,cdistring);
                    if (iRetVal == OK) user_IO_LED_Config_Len++;
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No space in user_IO_LED_Config array. Array len = %d",MAX_USR_IO_CONFIG_LED_KEYS);
                }
                break;
            case LED_CUSTOMIZATION_:
                    iRetVal = ParseBufferForLedCustomization(buf, &ledCustomizations[noOfLEDCustomizations]);
                    if (iRetVal == OK)
                    {
                        noOfLEDCustomizations++;
                    }
                    break;
#endif

#ifdef FP_LED_BREATH_SUPPORT
             case LED_BREATH_:
                      iRetVal = ParseBufferForLedBreath(buf, &ledBreath[noOfLEDBreath]);
                      if (iRetVal == OK)
                      {
                          noOfLEDBreath++;
                      }
                      break;
#endif /* FP_LED_BREATH_SUPPORT */

             case USERIO_CONFIG:
                    ParseBufferForHDICDIPairs(buf, hdistring, cdistring);
                    if (strstr(hdistring, "USERIO_CONFIG_DISABLE_BLINK_IN_STANDBY") )
                    {
                        if (atoi(cdistring) > 0)
                        {
                            gDisableAutoCmdAtStandby = TRUE;
                        }
                        else
                        {
                            gDisableAutoCmdAtStandby = FALSE;
                        }
                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"USERIO_CONFIG_DISABLE_BLINK_IN_STANDBY option set %d\n", gDisableAutoCmdAtStandby);
                    }
                    else if(strstr(hdistring,"USERIO_CONFIG_MAP_COMMAND_TO_STANDBY"))
                    {
                        if(atoi(cdistring)>0)
                        {
                            gMapCommandLedToStandby = TRUE;
                        }
                        else
                        {
                            gMapCommandLedToStandby = FALSE;
                        }
                    }
#ifdef FP_LED_BREATH_SUPPORT
                    else if(strstr(hdistring,"USERIO_CONFIG_DISABLE_BOOTUP_FP_BREATH"))
                    {
                        if(atoi(cdistring)>0)
                        {
                            f_triggerBootupLedBreath = TRUE;
                        }
                        else
                        {
                            f_triggerBootupLedBreath = FALSE;
                        }
                    }
#endif /* FP_LED_BREATH_SUPPORT */
#ifdef  USR_IO_IR_SUPPORTED
                    else if (strstr(hdistring, "USERIO_CONFIG_DISABLE_BLINK"))
                    {
                        if (atoi(cdistring) > 0)
                        {
                            gRemote.ShowCommandLED = FALSE;
                        }
                        else
                        {
                            gRemote.ShowCommandLED = TRUE;
                        }
                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"USERIO_CONFIG_DISABLE_BLINK option set %d", gRemote.ShowCommandLED);
                    }
#endif
                    else if (strstr(hdistring, "USERIO_CONFIG_SWIPE_REMOTE_PERIOD"))
                    {

                        gRemote.swipe_poll_period = atoi(cdistring);

                        printf("USERIO_CONFIG_SWIPE_REMOTE_PERIOD option set %d %s = %s ", gRemote.swipe_poll_period,hdistring,cdistring  );

                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"USERIO_CONFIG_SWIPE_REMOTE_PERIOD option set %d", gRemote.swipe_poll_period);
                    }
                    else
                    {
                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"USERIO_CONFIG_DISABLE_BLINK option not set %d", gRemote.ShowCommandLED);
                    }
#ifdef SHIM_EXTERNAL_IR_DEVICE_SUPPORTED
                    if (strstr(hdistring,"USERIO_CONFIG_EXTERNAL_IR_DEVICE"))
                    {
                        strncpy(gExtIRDevice.device_name,cdistring,MAX_LEN_EXTERNAL_IR_DEVICE_NAME-1);
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"External IR Device name : %s",gExtIRDevice.device_name);
                    }
                    else
                    {
                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"USERIO_CONFIG_EXTERNAL_IR_DEVICE option not set");
                    }
#endif
#ifdef  USR_IO_IR_SUPPORTED
                    if (strstr(hdistring, "USERIO_CONFIG_BLINK_INTERVAL"))
                    {
                        tempInterval = atoi(cdistring);

                        if (tempInterval <= MAX_COMMAND_LED_BLINKING_INTERVAL)
                        {
                            gRemote.commandLEDBlinkingInterval = (tempInterval/NUMBER_OF_MILLI_SECONDS_PER_TICK);

                            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"LED BLINK_INTERVAL is set to %d msec", tempInterval);
                        }
                        else
                        {
                            gRemote.commandLEDBlinkingInterval = (MAX_COMMAND_LED_BLINKING_INTERVAL/NUMBER_OF_MILLI_SECONDS_PER_TICK);

                            USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_ERROR,"LED BLINK_INTERVAL is not set; interval [%u] tick(s) <set to max>", gRemote.commandLEDBlinkingInterval);
                        }
                    }
                    else
                    {
                        USERIO_DBG(FEATURE_USERIO_FRONTPANEL_LED,LOG_DEBUG_MSG,"LED BLINK_INTERVAL : %u tick(s) <default>", gRemote.commandLEDBlinkingInterval);
                    }
                    break;
#endif
#ifdef USR_IO_CONFIG_BCA_SUPPORTED
            case HDI_BCA:
                ParseBufferForHDICDIPairs(buf,hdistring,cdistring);
                if (user_IO_BCA_Config_Len  < MAX_USR_IO_CONFIG_BCA_KEYS)
                {
                    iRetVal = CopyHDICDIValuePairs(&user_IO_BCA_Config[user_IO_BCA_Config_Len], hdistring,cdistring);
                    if (iRetVal == OK) user_IO_BCA_Config_Len++;
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No space in user_IO_BCA_Config array. Array len = %d",MAX_USR_IO_CONFIG_BCA_KEYS);
                }
                break;
#endif
            case HDI_CHANNEL:
            case HDI_TUNER:
                ParseBufferForHDICDIPairs(buf,hdistring,cdistring);
                if (user_IO_DBG_Config_Len  < MAX_USR_IO_CONFIG_DBG_KEYS)
                {
                    iRetVal = CopyHDICDIValuePairs(&user_IO_DBG_Config[user_IO_DBG_Config_Len], hdistring,cdistring);
                    if (iRetVal == OK) user_IO_DBG_Config_Len++;
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"No space in user_IO_DBG_Config array. Array len = %d",MAX_USR_IO_CONFIG_DBG_KEYS);
                }
                break;

            case COMMENTED_TOKEN:
                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Commented line in UserIO.cfg file. %s  ",buf);
                break;
#ifdef SHIM_CONFIG_MULTIKEY_SUPPORT
            case NUMBEROFMULTIKEYCOMBINATIONS:
                ParseBufferForHDICDIPairs(buf, hdistring, cdistring);
                maxMultiKeyCombinations = atoi(cdistring);
                if(maxMultiKeyCombinations > 0 && maxMultiKeyCombinations < MAXMULTIKEYCOMBINATIONSALLOWED)
                {
                    shimHandlesMultiKey = TRUE;
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"maxMultiKeyCombinations beyond the max limit  :%d  ",maxMultiKeyCombinations);
                }
                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"maxMultiKeyCombinations : %d  ",maxMultiKeyCombinations);
                break;
            case MAXKEYSINMULTIKEY:
                ParseBufferForHDICDIPairs(buf, hdistring, cdistring);
                maxKeysInMultiKey = atoi(cdistring);
                if(maxKeysInMultiKey > 0 && maxKeysInMultiKey < MAXMULTIKEYSINANYCOMBINATIONS)
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"maxKeysInMultiKey : %d  ",maxKeysInMultiKey);
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"maxKeysInMultiKey beyond the max limit  :%d  ",maxKeysInMultiKey);
                }
                break;
            case MULTIKEYPOLLTIME:
                ParseBufferForHDICDIPairs(buf, hdistring, cdistring);
                multikeypolltime = atoi(cdistring);
                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"multikeypolltime : %d  ",multikeypolltime);
                break;
            case USERMULTIKEYCOMBINATION:
                if((maxMultiKeyCombinations > 0) && (maxKeysInMultiKey > 0))
                {
                    if(tempmultikey == NULL)
                    {
                        tempmultikey = (char**)malloc(maxMultiKeyCombinations * sizeof(char*));
                        for(i = 0; i < maxMultiKeyCombinations; i++)
                        {
                            tempmultikey[i] = (char*)malloc(maxKeysInMultiKey * sizeof(char) * USR_O_STR_LEN);
                        }
                    }
                    ParseBufferForMultiKeyCombination(buf, hdistring,tempmultikey[multikeycount]);
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"multi key  string %s  ",tempmultikey[multikeycount]);
                    multikeycount++;
                }
                else
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Multi key combinations is not proper in config file\n");
                }
                break;
#endif

            case GPIO:
                ParseBufferForHDICDIPairs(buf,hdistring,cdistring);
                Map_RELAY_DEVICE_HDICDI_Values(hdistring, cdistring);
                break;

            default:
                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Unknown token (%s) in the file ",buf);
                break;
        }
    }

    /* We now have the HDI/CDI Strings. We have to map them to their corresponding values(numbers) */
    Map_IR_HDICDI_Values();
    Map_IR_VIRTUAL_Key_HDICDI_Values();
    Map_FP_HDICDI_Values();
#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
    Map_RF_CTRL_HDICDI_Values();
    Map_RF_KYB_HDICDI_Values();
#endif
#ifdef USR_IO_FP_LED_SUPPORTED
    Map_LED_HDICDI_Values();
    Map_HDI_LED_HDICDI_Values();
    Map_HDI_LED_CUST_HDICDI_Values();
#endif
#ifdef FP_LED_BREATH_SUPPORT
    Map_HDI_LED_BREATH_HDICDI_Values();
#endif /* FP_LED_BREATH_SUPPORT */

#ifdef USR_IO_CONFIG_BCA_SUPPORTED
    Map_BCA_HDICDI_Values();
#endif
    Map_DBG_HDICDI_Values();

 #ifdef SHIM_CONFIG_MULTIKEY_SUPPORT
    if((maxMultiKeyCombinations > 0) && (maxKeysInMultiKey > 0))
    {
        multikey = (int**)malloc(maxMultiKeyCombinations * sizeof(int*));
        for(i = 0; i < maxMultiKeyCombinations; i++)
        {
            multikey[i] = (int*)malloc(maxKeysInMultiKey * sizeof(int));
        }

        for(i = 0 ; i <  maxMultiKeyCombinations ; i++)
        {
            ParseStringForMultiKeys(tempmultikey[i],multikey[i]);
            for(j = 0; j < maxKeysInMultiKey; j++)
            {

                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG," Multikeys in :%d combination : %d  ",i,multikey[i][j]);

            }
        }

        if(tempmultikey != NULL)
        {
            for(i = 0; i < maxMultiKeyCombinations; i++)
            {
                free(tempmultikey[i]);
            }
            free(tempmultikey);
        }
    }
    else
    {
         USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Multi key combinations is not proper in config file\n");
    }
#endif
    fclose(fp);

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");
    return OK;
}

/******************************************************************************
 * Function:      SendKeyRepeatToCORE()
 * Inputs:         None.
 * Ouputs:        None
 * Returns:       None
 * Description:  Post the key information to the core.
 ******************************************************************************/
#if defined(USR_IO_IR_SUPPORTED) || defined(USR_IO_FP_KEYS_SUPPORTED)
void SendKeyRepeatToCORE()
{
    OS_STATUS   os_status;
#if SHIM_CONFIG_KEY_REPEAT_ENHANCED
    HDI_PL_KEY_HCI payload;
#endif
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
    UBYTE err=OS_NO_ERR;
#endif

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");

    /* Ignoring Front panel private repeat keys.
     * There is a usecase in Bein where Mic on/off (Front panel push button)
     * keys sent as a single private key with KEY_DOWN as Mic off and KEY_UP as Mic on.
     */
#ifdef SHIM_CONFIG_NO_PRIVATE_FP_KEY_REPEAT
    if (IS_KEY_FP_PRIVATE(*pPayload))
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT, LOG_DEBUG_MSG,
            "SendKeyRepeatToCORE repeat key avoided for FP private keys:0x%X", *pPayload);
        return;
    }
#endif /* SHIM_CONFIG_NO_PRIVATE_FP_KEY_REPEAT */

    if (numKeysPressed <= SINGLE_KEY_PRESSED)
    {
        if (keyDown == TRUE)
        {
#ifdef USR_IO_FP_LED_SUPPORTED
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
			if (gRemote.ShowCommandLED)
            {
        OSSemPend(irkey_sem,OS_NO_TIMEOUT,&err);
                if(g_fe_locked==TRUE)
                {
                    HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
                    OSTimeDly(gRemote.commandLEDBlinkingInterval);
                    HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
                }
                else
                {
                    HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
                    OSTimeDly(gRemote.commandLEDBlinkingInterval);
                    HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
                }
        OSSemPost(irkey_sem);
            }
#else
            if (gRemote.ShowCommandLED)
            {
                /* Set the front panel LED to indicate that a key was pressed */
                HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
                OSTimeDly(gRemote.commandLEDBlinkingInterval);
                HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
            }
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/
#endif /* USR_IO_FP_LED_SUPPORTED */

            /* Post the keyevent to core */
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"[IR/FP] Posting repeat key event to core. HDIKey = 0x%x (%s)",hdiKey,hdiKey_string);
#if SHIM_CONFIG_KEY_REPEAT_ENHANCED

#ifdef FEATURE_ANDROID_PROFILE
            if(OK != Android_WriteToEventDevice(hdiKey, HCI_KEY_REPEAT))
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Key sending to android failed");
            }
#endif
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"SHIM_CONFIG_KEY_REPEAT_ENHANCED supported");
            payload.button_pressed=*pPayload;
            payload.button_state = HCI_KEY_REPEAT;
            payload.input_source = HCI_IR_REMOTE;
            os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
#else

            os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
#endif

            if(os_status != OK)
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_ERROR,"OSQPostToCore returned %d", os_status);
            }
            else
            {
               USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"OSQPostToCore success");
            }
        }
    }
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");
}
#endif

/******************************************************************************
 * Function:      SendKeyToCORE()
 * Inputs:         None.
 * Ouputs:        None
 * Returns:       None
 * Description:  Post the key information to the core.
 ******************************************************************************/
void SendKeyToCORE()
{
    OS_STATUS   os_status;
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SendKeyToCORE [%d]\n", numKeysPressed);
    if (numKeysPressed <= SINGLE_KEY_PRESSED)
    {
        if (keyDown == TRUE)
        {
            /* Post the keyevent to core */
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"[IR/FP] Posting  key event to core. HDIKey = 0x%x (%s)",hdiKey,hdiKey_string);
            os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
            if(os_status != OK)
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_ERROR,"OSQPostToCore returned %d", os_status);
            }
            keyEventPosted = TRUE;
        }
    }
    else if(numKeysPressed > SINGLE_KEY_PRESSED)
    {
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"multiKeyPressed[%d]\n", numKeysPressed);
        groupKey.num_keys = numKeysPressed;
        pPayload = (ULONG *)&groupKey;
        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Sending Group Key event to CORE. Num keys pressed = %d",groupKey.num_keys);
        os_status = OSQPostToCore(HDI_EV_FP_KEY_GROUP, pPayload,(USHORT)sizeof(HDI_EV_FP_KEY_GROUP));
        if(os_status != OK)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d", os_status);
        }
        keyEventPosted = TRUE; /*once we post key to core we need to set the value so that repeat key wont be sent for multi key */

    }
}

/******************************************************************************
 * Function:      subscribeforPoll()
 * Inputs:         poll structure.
 * Ouputs:        None
 * Returns:       None
 * Description:  Fill the poll structure with the interested fds.
 ******************************************************************************/
int subscribeforPoll(struct pollfd *pollfds)
{
    int numFds =0;
    int irDevice=0;
    int rfDevice=0;
    int i=0;


#if (defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_BLUETOOTH_DEVICE_SUPPORT))
    gUsrioPolltable.ir_fifo = numFds;
    pollfds[gUsrioPolltable.ir_fifo].fd = gRemote.readFifoFD;
    pollfds[gUsrioPolltable.ir_fifo].events=POLLIN |POLLNVAL;
    pollfds[gUsrioPolltable.ir_fifo].revents = 0;
    numFds++;
#endif /*(defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_BLUETOOTH_DEVICE_SUPPORT))*/

#ifdef USR_IO_RF_REMOTE_SUPPORTED
    if(gRFRemote.zrc_device.fd != -1)
    {
        gUsrioPolltable.active_rfzrc = numFds;
        pollfds[gUsrioPolltable.active_rfzrc].fd = gRFRemote.zrc_device.fd;
        pollfds[gUsrioPolltable.active_rfzrc].events = POLLIN;
        pollfds[gUsrioPolltable.active_rfzrc].revents = 0;
    numFds++;
    }
    if(gRFRemote.control_device.fd != -1)
    {
        gUsrioPolltable.active_rfcontrol = numFds;
        pollfds[gUsrioPolltable.active_rfcontrol].fd = gRFRemote.control_device.fd;
    /* POLLPRI event added for OSN project as control events are received with POLLPRI mechanism */
        pollfds[gUsrioPolltable.active_rfcontrol].events = (POLLIN|POLLPRI);
        pollfds[gUsrioPolltable.active_rfcontrol].revents = 0;
    numFds++;
    }
    if(gRFRemote.mso_device.fd != -1)
    {
        gUsrioPolltable.active_rfmso = numFds;
        pollfds[gUsrioPolltable.active_rfmso].fd = gRFRemote.mso_device.fd;
        pollfds[gUsrioPolltable.active_rfmso].events = POLLIN;
        pollfds[gUsrioPolltable.active_rfmso].revents = 0;
    numFds++;
    }
#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
    if(gRFRemote.hid_device.fd != -1)
    {
        gUsrioPolltable.active_hid = numFds;
        pollfds[gUsrioPolltable.active_hid].fd = gRFRemote.hid_device.fd;
        pollfds[gUsrioPolltable.active_hid].events = POLLIN;
        pollfds[gUsrioPolltable.active_hid].revents = 0;
    numFds++;
    }
#endif
#endif

#ifdef USR_IO_IR_SUPPORTED
    irDevice = gRemote.activeIR;
    if((irDevice != 0xff) && (gRemote.device[irDevice].fd != -1))
    {
        gUsrioPolltable.active_ir = numFds;
        pollfds[gUsrioPolltable.active_ir].fd = gRemote.device[irDevice].fd;
        pollfds[gUsrioPolltable.active_ir].events = POLLIN;
        pollfds[gUsrioPolltable.active_ir].revents = 0;
    numFds++;
    }
#if (!defined(SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) && !defined(SHIM_BLUETOOTH_DEVICE_SUPPORT))
    gUsrioPolltable.ir_fifo = numFds;
    pollfds[gUsrioPolltable.ir_fifo].fd = gRemote.readFifoFD;
    pollfds[gUsrioPolltable.ir_fifo].events=POLLIN |POLLNVAL;
    pollfds[gUsrioPolltable.ir_fifo].revents = 0;
    numFds++;
#endif /* !SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
#endif

#ifdef USR_IO_FP_KEYS_SUPPORTED
    if ((gFrontPanel.fd != -1) && (gFrontPanel.IsActive == TRUE))
    {
        gUsrioPolltable.active_fp = numFds;
        pollfds[gUsrioPolltable.active_fp].fd = gFrontPanel.fd;
        pollfds[gUsrioPolltable.active_fp].events = POLLIN;
        pollfds[gUsrioPolltable.active_fp].revents = 0;
        numFds++;
    }
#endif

#ifdef SHIM_EXTERNAL_IR_DEVICE_SUPPORTED
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_MED,"Ext IRD being polled");
    gUsrioPolltable.active_ext_ir = numFds;
    pollfds[gUsrioPolltable.active_ext_ir].fd = gExtIRDevice.ext_ird_fd;
    pollfds[gUsrioPolltable.active_ext_ir].events = POLLIN;
    pollfds[gUsrioPolltable.active_ext_ir].revents = 0;
    numFds++;
#endif

#ifdef SHIM_GENIE_TOOL_SUPPORT
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"gUserKey being polled");
    gUsrioPolltable.active_userkey = numFds;
    pollfds[gUsrioPolltable.active_userkey].fd = gUserKey.readFifoFD;
    pollfds[gUsrioPolltable.active_userkey].events = POLLIN;
    pollfds[gUsrioPolltable.active_userkey].revents = 0;
    numFds++;
#endif /* SHIM_GENIE_TOOL_SUPPORT */

#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"BT being polled");

    gUsrioPolltable.active_bt_start = numFds;

    for (i=0;i<SHIM_MAX_BT_KEY_DEVICES;i++)
    {
        if (gBTKey.sock_fd[i] != -1)
        {
            pollfds[numFds].fd      = gBTKey.sock_fd[i];
            pollfds[numFds].events  = POLLIN;
            pollfds[numFds].revents = 0;
	    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"BT being polled @ %u", numFds);
            numFds++;
        }
    }
    gUsrioPolltable.active_bt_end =  numFds - 1;

	USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"BT fd range %u-%u",
			gUsrioPolltable.active_bt_start,
			gUsrioPolltable.active_bt_end);

#endif /* SHIM_BLUETOOTH_DEVICE_SUPPORT */

    return numFds;
}

#if defined( FP_LED_BREATH_SUPPORT )

/******************************************************************************
 * Function:      FP_LED_Task()
 * Inputs:         None.
 * Ouputs:        None
 * Returns:       None
 * Description:  Task for process FP LED
 ******************************************************************************/
static void FP_LED_Task(void *pdata)
{
    OSMsg       * msg;
    UBYTE os_err;
    SHIM_FP_LED_Payload_t payload ;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"led_breath: FP LED Task Entering... ");

    FP_LED_QUEUE = OSQCreate(fp_led_queue, FP_LED_QUEUE_SIZE);
    if(FP_LED_QUEUE == NULL)
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR,"led_breath: OSQCreate fails during the creation of FP_LED_QUEUE");
        return;
    }

    if( f_triggerBootupLedBreath == TRUE )
    {
        OSSemPost(f_sem_FP_LED_Breath);/* signal for thread start */
    }

    while( TRUE )
    {
        /* Wait to extract an event from the queue */
        /* Wait indefinitely if required */
        msg = OSQPend(FP_LED_QUEUE, OS_NO_TIMEOUT, &os_err);

        /* Ignore any failures */
        if(OS_NO_ERR == os_err)
        {
            if(msg)
            {
                payload=(*(SHIM_FP_LED_Payload_t *)(msg->msg_pl));
                /* Read event and payload */
                switch(msg->msg_ev)
                {
                    case SHIM_FP_LED_BREATH_EVENT_START:
                    {
                        SHIM_LedBreathing(payload.led_breath);
                    }
                        break;

                    default:
                        USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR,"led_breath: Invalid FP LED event :%d",msg->msg_ev);
                        break;
                }

                OSFreeMsgBuffer(msg);
            }
            else
            {
                USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR,"led_breath: Msg Buffer is NULL");
            }
        }
    }

    return;
}
#endif

#if defined(USR_IO_RF_REMOTE_SUPPORTED)||(defined(USR_IO_IR_SUPPORTED) || defined(USR_IO_FP_KEYS_SUPPORTED))&&(!defined (SHIM_CONFIG_USER_INPUT_HELPER))

/******************************************************************************
 * Function:      UserKeyTask()
 * Inputs:         None.
 * Ouputs:        None
 * Returns:       None
 * Description:  Task for getting key presses and posting them to Core
 ******************************************************************************/
static void UserKeyTask(void *pdata)
{
    int         rval;
    UBYTE       os_err;
    int numFdsToPoll=0;
    int         poll_timer= POLL_UNTIL_KEY_PRESSED;
    struct   pollfd pollfds[MAX_USERIO_FDS_TO_POLL];
    int i;
    UBYTE ir_buffer[12]={0};
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
    SHIM_POLL_MODE UserioPollState = POLL_NORMAL;
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
    OS_STATUS   os_status;
#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
    int bt_fd_index = 0;
#endif

    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);

    memset(&pollfds[0],0,(MAX_USERIO_FDS_TO_POLL * sizeof(struct pollfd)));

    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");

    while (TRUE)
    {
        memset(&pollfds[0],0,(MAX_USERIO_FDS_TO_POLL * sizeof(struct pollfd)));
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
        if( POLL_SUSPEND == UserioPollState )
        {
            pollfds[USERIO_IR_FIFO_FD].fd          = gRemote.readFifoFD;
            pollfds[USERIO_IR_FIFO_FD].events  = POLLIN |POLLNVAL;
            pollfds[USERIO_IR_FIFO_FD].revents = 0;
            poll_timer            = -1; /* Infinite Timeout */
            numFdsToPoll   =   1;
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
             OSSemPost(power_sem);
#endif/*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
         USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH,"<Suspend> UserKeyTask");
        }
        else
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
        {
           /* Some projects may be using multiple IR devices. For that reason, we have to update the FD's in every loop */
            numFdsToPoll = subscribeforPoll((void *)&pollfds);
        }

        /* Wait Forever (or until any key is pressed) */
#if defined(USR_IO_IR_SUPPORTED) || defined(USR_IO_FP_KEYS_SUPPORTED) || defined (USR_IO_FP_LED_SUPPORTED)
        rval = poll(pollfds, numFdsToPoll, poll_timer);
        if(rval == -1)
        {
            /* Poll returned error */
            USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"POLL() returned failure, errno = %d ",errno);
            continue;
        }
 #if !defined(PASS_THROUGH_KEY_HANDLING)
        else if (rval == 0)
        {
#ifdef ENABLE_SWIPE_HANDLING_FOR_NON_PASSTHRU_KEY_HANDLING
            /* this is untested piece of code, hence adding the changes under a macro.
            please enable them to work with swipe keys without PASS_THROUGH_KEY_HANDLING feature */

            SHIMHandle_ProcessSwipeKey(-1U,&poll_timer,TRUE);
#endif

            if((keyEventPosted == FALSE) && shimHandlesMultiKey )
            {
                /*for multikey on timeout because of multikey not pressed send the event here if
                is not already posted*/
                SendKeyToCORE();
                poll_timer = POLL_UNTIL_1000MS;
            }
                /*move the !defined(PASS_THROUGH_KEY_HANDLING) check outside to here if shim multikey support is needed for
                projects with PASS_THROUGH_KEY_HANDLING */
            else
            {

                /* Poll got timed out */
                SendKeyRepeatToCORE();

                /* Incase of a key down event, we set the polltimer to some specific duration.
               If poll returns timed out, then it means that the key was not released. Based on this
               information we can send the Key Repeat event to the core */
                /* Incase of humax and zapper, we are waiting for 500+250ms and then sending
               the repeat key. Further repeat key would be send for every 250ms */
                poll_timer = gRemote.keyRepeatTime;
            }
        }
#else
        else if (rval == 0)
        {
            SHIMHandle_ProcessSwipeKey(-1U,&poll_timer,TRUE);
        }

#endif
        else
        {
#ifdef USR_IO_IR_SUPPORTED
            /* If there is any event on the fifo, it means there is a change in the Active IR device */
            if(pollfds[gUsrioPolltable.ir_fifo].revents & POLLIN  )
            {
#ifndef    SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
                read(pollfds[gUsrioPolltable.ir_fifo].fd, ir_buffer,12);
#ifdef USR_IO_RF_REMOTE_SUPPORTED
                if (0 == strcmp(ir_buffer, SHIM_POLL_RESET_RF_DEVICE))
                {
                    HDI_STATUS status = OK;

                    status = SHIM_ProcessResetRFDevice(FALSE);

                    USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH,"USERIO POLL SHIM_POLL_RESET_RF_DEVICE status=%d", status);
                }
                else if(0 == strcmp(ir_buffer, SHIM_POLL_RESET_RF_DEVICE_FACTORY))
                {
                    HDI_STATUS status = OK;

                    status = SHIM_ProcessResetRFDevice(TRUE);

                    USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH,"USERIO POLL SHIM_POLL_RESET_RF_DEVICE_FACTORY status=%d", status);
                }
                else
#endif /* USR_IO_RF_REMOTE_SUPPORTED */
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/

#if (defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_BLUETOOTH_DEVICE_SUPPORT))
                char acUserio_Fifo_buf[SHIM_POLL_FIFO_BUF_MAX] = { 0 };
                SHIM_USERIO_ReadFifo( acUserio_Fifo_buf );
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
                if( 0 == strcmp(acUserio_Fifo_buf, SHIM_POLL_SUSPEND) )
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH,"USERIO POLL SUSPEND");
                    UserioPollState = POLL_SUSPEND;
                }
                else if( 0 == strcmp(acUserio_Fifo_buf, SHIM_POLL_RE_START) )
                {
                    poll_timer = POLL_UNTIL_KEY_PRESSED;
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH,"USERIO POLL RE-START");
                    UserioPollState = POLL_NORMAL;
#ifdef ENABLE_DRIVER_SYNC
                    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
                    OSSemPost(driver_sync_sem);
#endif /* #ifdef ENABLE_DRIVER_SYNC */
                }
                else
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
                if (0 == strcmp(acUserio_Fifo_buf, SHIM_POLL_BT_DEVICE))
                {
                    USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH,"USERIO POLL SHIM_POLL_BT_DEVICE");
                }
                else
#endif /*SHIM_BLUETOOTH_DEVICE_SUPPORT*/
#endif /*(defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_BLUETOOTH_DEVICE_SUPPORT))*/
                {
                    keyDown =FALSE;
                    pollfds[gUsrioPolltable.active_ir].events = 0;
                    pollfds[gUsrioPolltable.active_ir].revents = 0;
                    poll_timer = POLL_UNTIL_KEY_PRESSED;
                }
            }
            else
#endif
            {
                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"poll returned %d ", rval);
#ifdef USR_IO_IR_SUPPORTED

                /* If the key is an IR key process it and inform the core about the key pressed */
                if(pollfds[gUsrioPolltable.active_ir].revents & POLLIN)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_LOW,"IR Key Received");
                    processIRKey((void *)&pollfds[gUsrioPolltable.active_ir],&poll_timer);
                }
#endif
#ifdef USR_IO_RF_REMOTE_SUPPORTED
                if(pollfds[gUsrioPolltable.active_rfzrc].revents & POLLIN)
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_LOW,"RF Key Received");
                    processRFKey(&poll_timer);
                }
		/* POLLPRI event added for OSN project as control events are received with POLLPRI mechanism */
                if(pollfds[gUsrioPolltable.active_rfcontrol].revents & (POLLIN|POLLPRI))
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_LOW,"RF Control Event Received");
                    SHIM_GetRFControlDeviceEvents();
                }
                if(pollfds[gUsrioPolltable.active_rfmso].revents & POLLIN)
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_LOW,"MSO Event Received");
                    SHIM_ProcessMSOEvent();
                }
#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
                if(pollfds[gUsrioPolltable.active_hid].revents & POLLIN)
                {
                    USERIO_DBG(FEATURE_USERIO_RF_KEY_INPUT,SHIM_LOG_DEBUG_LOW,"RF HID Key Received");
                    processHIDEvent();
                }
#endif
#endif
#ifdef USR_IO_FP_KEYS_SUPPORTED
                if (gFrontPanel.fd != -1)
                {
                    /* If the key is an FP key process it and inform the core about the key pressed */
                    if(pollfds[gUsrioPolltable.active_fp].revents & POLLIN)
                    {
                        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_LOW,"FP Key Received");
                        processFPKey((void *)&pollfds[gUsrioPolltable.active_fp],&poll_timer);
                    }
                }
#endif

#ifdef SHIM_EXTERNAL_IR_DEVICE_SUPPORTED
                /* If the key is an FP key process it and inform the core about the key pressed */
                if(pollfds[gUsrioPolltable.active_ext_ir].revents & POLLIN)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_LOW,"EXT IR Key Received");
                    processIRKey((void *)&pollfds[gUsrioPolltable.active_ext_ir],&poll_timer);
                }
#endif

#ifdef SHIM_GENIE_TOOL_SUPPORT
                if(pollfds[gUsrioPolltable.active_userkey].revents & POLLIN)
                {
                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_LOW,"UserKey Key Received");

                    if( IR_KEY == gUserKey.KeyType)
                    {
                        processIRKey((void *)&pollfds[gUsrioPolltable.active_userkey],&poll_timer);
                    }
                    else if( FP_KEY == gUserKey.KeyType)
                    {
                        processFPKey((void *)&pollfds[gUsrioPolltable.active_userkey],&poll_timer);
                    }
                }
#endif /* SHIM_GENIE_TOOL_SUPPORT */

#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
                for (i=gUsrioPolltable.active_bt_start; (i <= gUsrioPolltable.active_bt_end); i++)
                {
                    if((pollfds[i].revents & POLLERR) || (pollfds[i].revents & POLLHUP) || (pollfds[i].revents & POLLNVAL))
                    {
                        /*
                        Recovery form polling error for BT remote, if poll error is detecetd remove the BT remote fd to come out of loop
                        and notify to remove the device.
                        revents is monitord without checking rval as rval can be 1 while revents has err value
                        */
                        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"POLL() error POLLERR|POLLHUP|POLLNVAL revents 0x%x, fd[%d] = %d ",
                        pollfds[i].revents,i, pollfds[i].fd);
                        for (bt_fd_index = 0; bt_fd_index < SHIM_MAX_BT_KEY_DEVICES; bt_fd_index++)/*normal scenarion this loop will not be executed*/
                        {
                            if((pollfds[i].fd == gBTKey.sock_fd[bt_fd_index]) && (gBTKey.sock_fd[bt_fd_index] != -1))/*This is to ensure the pollerr happened for BT device only*/
                            {
                                USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"POLL() error POLLERR|POLLHUP|POLLNVAL poll fd : %d bt fd : %d",
                                pollfds[i].fd, gBTKey.sock_fd[bt_fd_index]);
                                BTMHIDPollErrorHandle(); /*Closing the FD and then resetting structure*/
                            }
                        }
                    }
                    if(pollfds[i].revents & POLLIN)
                    {
                    	   USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_LOW,"UserKeyBT Key Received");
#ifdef SHIM_BLUETOOTH_HID_KEY_SUPPORT
                        processHIDKey((void *)&pollfds[i]);
#else
                        processIRKey((void *)&pollfds[i],&poll_timer);
#endif /*SHIM_BLUETOOTH_HID_KEY_SUPPORT*/
                        break;
                    }
                }
#endif /*SHIM_BLUETOOTH_DEVICE_SUPPORT*/
            }
        }
#endif
        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"poll_timer[%d] ",poll_timer);
    }

    /* Should never get here !!! */
#ifdef USR_IO_IR_SUPPORTED
    USERIO_IR_FP_KEY_CLOSE(gRemote.device[gRemote.activeIR].fd);
#endif

#ifdef USR_IO_FP_KEYS_SUPPORTED
    if (gFrontPanel.fd != -1)
    {
        USERIO_IR_FP_KEY_CLOSE(gFrontPanel.fd);
    }
#endif

#ifdef USR_IO_RF_REMOTE_SUPPORTED
    CloseRFDevice();
#endif

#ifdef SHIM_EXTERNAL_IR_DEVICE_SUPPORTED
    USERIO_IR_FP_KEY_CLOSE(gExtIRDevice.ext_ird_fd);
    unlink(gExtIRDevice.device_name);  /* Unlink the device when the task exits */
#endif

}

#endif

#ifdef SHIM_EXTERNAL_IR_DEVICE_SUPPORTED
static int32_t SHIM_CreateExternalDevice(char *filename)
{
    int32_t  rv=-1;

    int32_t  read_fd = -1;

    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_ENTRY,"  ");

    while(TRUE)
    {
        rv = mkfifo(filename, S_IRWXU | S_IRWXG | S_IRWXO);

        if (rv == 0)
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"Opening external IR *%s*",filename);
            read_fd= open(filename, O_NONBLOCK|O_RDONLY);

            if (read_fd < 0)
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Failed to open *%s*",filename);
            }
            break;
        }
        else
        {
            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Failed to mkfifo *%s, errno : %d*",filename,errno);
            if (errno == EEXIST)
            {
                unlink(filename);
            }
            else
            {
                break;
            }
        }

    }
    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_FUNCTION_EXIT,"Ext IR Device FD : %d",rv);
    return (read_fd);
}
#endif

#if (defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_BLUETOOTH_DEVICE_SUPPORT))
/******************************************************************************
 * Function     :  SHIM_USERIO_ReadFifo
 * Description :  This API Read the userio Information
 * Inputs        :  userio FiFo buffer to read the info
 * Ouputs       :  HDI Status
 * Returns      :  OK on Success  NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_USERIO_ReadFifo ( char acUserio_Fifo_buf[ ] )
{
    HDI_STATUS HDIStatus=NOT_OK;
    int                iRetVal = -1;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");

    iRetVal = read (gRemote.readFifoFD, acUserio_Fifo_buf, SHIM_POLL_FIFO_BUF_MAX);

    if (iRetVal > 0)
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH,"%d bytes read, Data: < %s >", iRetVal, acUserio_Fifo_buf);
        HDIStatus=OK;
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR," Read failed and retval :%d Error message :: %s (errno = %d) ",iRetVal,strerror(errno),errno);
    }

    USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"");

    return HDIStatus;
}
#endif /*(defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_BLUETOOTH_DEVICE_SUPPORT))*/

/******************************************************************************
 * Function     :  SHIM_USERIO_WriteFifo
 * Description :  This API Write the PSTN Information
 * Inputs        :  Userio FiFo buffer to write the FiFo
 * Ouputs       :  HDI Status
 * Returns      :  OK on Success  NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_USERIO_WriteFifo (char acUserio_Fifo_buf[])
{
    HDI_STATUS HDIStatus=NOT_OK;
    int                iRetVal = -1;

    USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");

    iRetVal = write (gRemote.writeFifoFD, acUserio_Fifo_buf, strlen(acUserio_Fifo_buf));

    if (iRetVal > 0)
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH,"%d bytes written, Data: < %s >", iRetVal, acUserio_Fifo_buf);
        HDIStatus=OK;
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR," No data was written, Error message :: %s (errno = %d) ",iRetVal, strerror(errno),errno);
    }

    USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"");

    return HDIStatus;
}

#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
/******************************************************************************
 * Function     :  SHIM_USERIO_AddBTDevice
 * Description :  This API adds a bluetooth device
 * Inputs        :  File decriptor
 * Ouputs       :  None
 * Returns      :  None
 ******************************************************************************/
void SHIM_USERIO_AddBTDevice(int fd)
{
    int i;

    for (i=0;i<SHIM_MAX_BT_KEY_DEVICES;i++)
    {
        if (gBTKey.sock_fd[i] == -1)
        {
            gBTKey.sock_fd[i] = fd;
            SHIM_USERIO_WriteFifo(SHIM_POLL_BT_DEVICE);
            break;
        }
    }
}

/******************************************************************************
 * Function     :  SHIM_USERIO_RemoveBTDevice
 * Description :  This API removes a bluetooth device
 * Inputs        :  File decriptor
 * Ouputs       :  None
 * Returns      :  None
 ******************************************************************************/
void SHIM_USERIO_RemoveBTDevice(int fd)
{
    int i;

    for (i=0;i<SHIM_MAX_BT_KEY_DEVICES;i++)
    {
        if (gBTKey.sock_fd[i] == fd)
        {
            gBTKey.sock_fd[i] = -1;
            SHIM_USERIO_WriteFifo(SHIM_POLL_BT_DEVICE);
            break;
        }
    }
}

/******************************************************************************
 * Function     :  HDISHIM_USERIO_AddBTDevice
 * Description :  Wrapper code to add a bluetooth device
 * Inputs        :  File decriptor
 * Ouputs       :  None
 * Returns      :  None
 ******************************************************************************/
HDI_STATUS HDISHIM_USERIO_AddBTDevice(int fd)
{
    HDI_STATUS HDIStatus=OK;

    if (fd != -1)
    {
        SHIM_USERIO_AddBTDevice(fd);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR,"Failed to open fd\n");
        HDIStatus = NOT_OK;
    }

    USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"");

    return HDIStatus;
}

/******************************************************************************
 * Function     :  HDISHIM_USERIO_AddBTDevice
 * Description :  Wrapper code to remove bluetooth device.
 * Inputs        :  File decriptor
 * Ouputs       :  None
 * Returns      :  None
 ******************************************************************************/
HDI_STATUS HDISHIM_USERIO_RemoveBTDevice(int fd)
{
    HDI_STATUS HDIStatus=OK;

    if (fd != -1)
    {
        SHIM_USERIO_RemoveBTDevice(fd);
    }
    else
    {
        USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR,"Failed to open fd\n");
        HDIStatus = NOT_OK;
    }

    USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"");

    return HDIStatus;

}
#endif /* SHIM_BLUETOOTH_DEVICE_SUPPORT */

int HDISHIM_USERIO_IsVirtalKey(ULONG hdiKey)
{
    int i, status = FALSE;

    for (i = 0; i < user_IO_VIRTUAL_Key_Config_Len; i++)
    {
        if (user_IO_VIRTUAL_Key_Config[i].hdi_val == hdiKey)
        {
            status = TRUE;
            break;
        }
    }
    
    return status;
}


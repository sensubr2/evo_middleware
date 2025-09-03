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
 *  File Name           :  shim_usrio_priv.c
 *  Author               :
 *  Originated          :  16/10/2008
 *
 *  Description         :  Implementation of User input and User output modules
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Oct 16 2008 19:09:29  $
 *******************************************************************************/
/*
CQ=>ULive02394658: RF4CE Battery level in Diagnostic is inconsistent
CQ=>ULive02395434: [MStar] STB is not entering into standby on single key press of reset key - compilation issue for MStar target
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=> ULive00663345 - Front panel LED issues v1.44
CQ=>ULive00761304:compilation error when user IO switch support is enabled for the project-v1.46
CQ=>ULive00770929 - [B&R][LAB] Standby LED is turned off after any RCU key press - v1.58
CQ=>ULive00790375-Control the maximum number of multiple FP key press handling - v1.62
CQ=>ULive00854901-Configuration needed from SHIM for the command LED blinking interval-v1.71
CQ=>ULive01104414 -  segmentation fault occurs when we tried to load the image with invalid FP MULTIKEY macro in userIO.CFG-v2.22
CQ=>ULive01105670:SHIM support for handling the key events from companion devices v2.37
CQ=>ULive01283782 - SHIM 2.0 changes to support Power Management Feature - v2.94
CQ=>ULive01289109 - Avoid IR and FP device open from SHIM for SARFT CI_252
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 (warnings removed)
CQ=>ULive01487786 - A new API to adjust the luminosity level of the Seven Segment Display. vCI_301
CQ=>ULive01497154 - Added new API to control all the segments of LED digits. vCI_306
CQ=>ULive01952651 - Front panel LED behavior is incorrect CI_457
CQ=>ULive02068559  - Genie Tool Support: For (IR & FP) Keys and Front End Support (SAT) CI_479
CQ=>ULive01502019 - Implement the Passive Standby Suspend feature CI_509
CQ=>ULive01952565 - Support For Swipe Key Functionality CI_537_1
*/

#ifndef HDIUSRIO_PRIV_H
#define HDIUSRIO_PRIV_H

#define DBG_ERR_ON
#define DBG_ASSERT_ON
#undef DBG_IOCTL_ON
//#include "hdidebug.h"

#include <stdio.h>
#include <string.h>

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <stropts.h>
#include <stdint.h>
#include <stdbool.h>
#include <poll.h>

/* CDI Headers */
#include <common.h>
#include <userinput.h>
#include <fpindicator.h>
#include <fpsegmenteddisplay.h>

#ifdef USR_IO_RF_REMOTE_SUPPORTED
#include <rf4cecommon.h>
#include <rf4cecontrol.h>
#include <rf4cegenericrw.h>
#include <rf4cehid.h>
#include <rf4cezrc.h>
#include <rf4cemso.h>
#endif

#include "type.h"
#include "hditype.h"
#include "hdiusrio.h"
#include "device.h"

#ifdef SHIM_GENIE_TOOL_SUPPORT
#include"shim_genie.h"
#endif /* SHIM_GENIE_TOOL_SUPPORT */

#ifdef WIN32
#define CDI_IOCTL_DEFINITIONS    "nds/ioctl_magic.h" /* needed for <userinput.h> */
#endif /* ifdef STBS_ENVIRONMENT */

#include "hdievent.h"  /* equivallent HDI Header */
#include "ucos.h"
#include "hdicore.h" /* driver_sync_sem */

#ifdef SHIM_CONFIG_USR_IO_SWITCH_SUPPORT
#include "switch.h"
#include "hdiscart.h"
#endif
#include "swconfig.h"
#include "drvinit.h"
#include "shim_debug.h"
#include "hdiusrio.h"
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"

/******************************************************************************
 *  Variable declaration - USR_IO_FP_LED_SUPPORTED & LED_SPINNER_SUPPORT
 *******************************************************************************/
#ifdef USR_IO_FP_LED_SUPPORTED
#define MAX_LED_CUSTOMIZATIONS 8
#define SHIM_USERIO_FRONTPANEL_LED_LUMINOSITY_DEFAULT (0xffff)
typedef struct _shim_userio_fpindicator_device
{
	int fd;                  /* fd returned on opening the device */
	uint32_t count;    /* Count of front-panel devices */
} SHIM_USERIO_FPINDICATOR_DEVICE;

typedef struct{
	LED_TYPE ledType;
	ULONG cdiLed;
	uint32_t state;
	uint32_t luminosity;
}LED_CUSTOMIZATION_ENTRY;

typedef struct{
	LED_TYPE ledType;
	ULONG cdiLed;
	BOOLEAN state;
	LED_CUSTOMIZATION_ENTRY customization[MAX_LED_CUSTOMIZATIONS];
	int noOfEntries;
}LED_CUSTOMIZATIONS;

/*
LED_CUSTOMIZATIONS ledCustomizations[MAX_LED_CUSTOMIZATIONS];
int noOfLEDCustomizations;
*/

#ifdef LED_SPINNER_SUPPORT
#define LED_PATTERN_ITERATIONS 0 /* Indefinetly */
#endif

#endif /* USR_IO_FP_LED_SUPPORTED */

#if defined( FP_LED_BREATH_SUPPORT )

typedef struct{
    LED_TYPE    ledType;
    ULONG       cdiLed;
    int32_t     max_luminosity;
    int32_t     min_luminosity;
}LED_BREATH_ENTRY;

typedef struct{
    HDI_LED_PATTERN                ledPattern;
    LED_BREATH_ENTRY               customization_breath[MAX_LED_CUSTOMIZATIONS];
    int32_t                        noOfEntries;
    int32_t                        breath_up_time_in_ms;
    int32_t                        sleep_time_in_ms;
}LED_BREATH;

typedef enum SHIM_FP_LED_BREATH_EVENT_
{
    SHIM_FP_LED_BREATH_EVENT_UNDEF = 0,
    SHIM_FP_LED_BREATH_EVENT_START,
    SHIM_FP_LED_BREATH_EVENT_STOP,
    SHIM_FP_LED_BREATH_EVENT_LAST
}SHIM_FP_LED_BREATH_EVENT;

typedef struct SHIM_FP_LED_Payload_t_
{
    LED_BREATH      *led_breath;
}SHIM_FP_LED_Payload_t;

#endif

/******************************************************************************
 *  Variable declarations - Infra Red (IR) Keys (USR_IO_IR_SUPPORTED)
 *******************************************************************************/

typedef struct _shim_userio_ring_led_device
{
   HDI_LED_PATTERN   led_pattern;/*Ring pattern LED to be applied*/
   UBYTE                     intensity_limit; /*Intensity limit of the Ring LED*/
}SHIM_USERIO_RING_LED_PARAMS;

#ifdef USR_IO_IR_SUPPORTED
#define    NUM_IR_REMOTES_SUPPORTED 2
#define    DEFAULT_KEY_HOLD_TIME        500  /* time in ms */
#define    DEFAULT_KEY_REPEAT_TIME    250  /* time in ms */
#define    MAX_NUMBER_OF_MULTIPLE_KEY_PRESS      (10) /* Maximum number of multiple key press allowed for Group key */
#define    DEFAULT_COMMAND_LED_BLINKING_INTERVAL	(1) /* default blinking interval (in terms of ticks) for the command LED*/
#define    NUMBER_OF_MILLI_SECONDS_PER_TICK	(10) /* number of milli seconds per tick */
#define    MAX_COMMAND_LED_BLINKING_INTERVAL	(50) /* maximum blinking interval (in terms of milli seconds) for the command LED */

typedef struct _shim_IR{
	int                     fd;                         /* fd returned on opening the device */
	uint32_t             supportedModes; /* Modes supported by IR device */
	uint32_t             mode;                   /* Mode configured for IR device */
}SHIM_IR;

typedef struct _shim_userio_IR_device{
	int activeIR;                         /* Currently active IR Device */
	int writeFifoFD;                    /* Read/write fifo fds for message passing */
	int readFifoFD;
	int keyHoldTime;                 /* Initial key hold time, before key repeat is activated */
	int keyRepeatTime;             /* The time interval to trigger the key repeat events */
	uint32_t commandLEDBlinkingInterval;     /* Configuration of the blinking interval (in terms of ticks) of the command LED */
	bool ShowCommandLED;     /* Flag if enabled Command LED will be glown for every key event */
	bool generateTone;             /* Flag if enabled Tone will be played for every key event */
    bool   command_led_prevState;
	SHIM_IR device[NUM_IR_REMOTES_SUPPORTED];   /* Stores the device information for all IR devices */
	uint32_t swipe_poll_period;
}SHIM_USERIO_IR_DEVICE;
#endif

#ifdef USR_IO_RF_REMOTE_SUPPORTED
#define MAX_NUM_RF_REMOTES      1
#define RF4CE_VALIDATION_SUCCESS 0x00
#define RF4CE_VALIDATION_PENDING 0xC0
#define RF4CE_VALIDATION_TIMEOUT 0xC1
#define RF4CE_VALIDATION_COLLISION 0xC2
#define RF4CE_VALIDATION_FAILURE 0xC3
#define RF4CE_VALIDATION_ABORT 0xC4
#define RF4CE_VALIDATION_FULL_ABORT 0xC5

#define RF_KEY_UP                   1
#define RF_KEY_DOWN                 2
#define RF_KEY_REPEAT               3
#define RF_KEY_MSO_NONREPEAT        4

#define RF4CE_BATTERY_NORMAL         0x00
#define RF4CE_BATTERY_REPLACED       0x01
#define RF4CE_BATTERY_CHARGING       0x02
#define RF4CE_BATTERY_IMPENDING_DOOM 0x04

#define RF4CE_BATTERY_LEVEL_HUNDRED_PERCENT 100
#define RF4CE_BATTERY_LEVEL_TEN_PERCENT 10

#define RF4CE_BATTERY_LEVEL_ZERO_PERCENT 0

#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
/* Macro to get the LSB bits value from the vendor specific report data */
#define HID_GET_VALUE_FROM_REPORT(report,BitMask) ((report) & BitMask)
#endif

typedef struct _shim_rf_remote{
        USHORT battery_level;
        int rfRemoteHandle;
        bool battery_warning_posted;
        RF4CEIEEEAddress     pairedRFRemoteAddress;
        int16_t              index;
        USHORT             numSupportedProfiles;
        USHORT             profileIds[RF4CE_CTRL_MAX_PROFILES];
        USHORT             sourceNetworkAddress;
        USHORT             destinationNetworkAddress;
        USHORT             panID;
        LONG              logicalChannel;
        UBYTE              nodeCapabilities;
        ULONG             flags;
        ULONG             frameCounter;
        UBYTE              linkKey[16];
}SHIM_RF_REMOTE;


typedef struct _shim_RF4CE_Ctrl_Caps_V1_Tag
{
    uint32_t  features;
    uint32_t  numSupportedProfiles;
    uint32_t  pairingTableEntriesMax;
    uint8_t   nodeCapabilities;
} SHIM_RF_CONTROL_CAP_V1;

typedef struct _shim_rf_control_diagnostics_caps
{
    bool isAgilitySupported;
    bool isLinkQualitySupported;
    bool isTxPowerSupported;
} SHIM_RF_CONTROL_DIAGNOSTICS_CAPS;
typedef struct _shim_rf_control{
        int32_t   fd;                     /* fd returned on opening the device   (Add Pairing Table)*/
        uint32_t  capabilityVersion;
        struct
        {
            SHIM_RF_CONTROL_CAP_V1 capV1;
        } caps;
        HDISHIM_RF4CECtrlNetworkInfo nwInfo;
        SHIM_RF_CONTROL_DIAGNOSTICS_CAPS diagnosticsCaps;
        SHIM_RF_REMOTE       pairedRFRemote[MAX_NUM_RF_REMOTES]; /* Array containing Addresses and handles of Paired Remotes */
}SHIM_RF_CONTROL;

typedef struct _shim_rf_zrc{
        int                  fd;                     /* fd returned on opening the device */
        uint32_t             supportedModes;         /* Modes supported by RF device */
        uint32_t             mode;                   /* Mode configured for RF device */
}SHIM_RF_ZRC;

typedef struct _shim_rf_mso{
        int                  fd;                     /* fd returned on opening the device */
}SHIM_RF_MSO;

#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
typedef struct _shim_rf_hid{
    int32_t   fd;                     /* fd returned on opening the device */
    uint32_t  capabilityVersion;      /* capability version of the HID device */
    uint32_t  reportEventVersion;     /* version of the report event structure used by the HID input device */
}SHIM_RF_HID;

enum HID_PRIVATE_REPORT_DATA
{
    /* according to the SRS document status will be stored in the first byte of the report */
    PRIVATE_REPORT_STATUS=0,
    /* according to the SRS document status will be stored in the second byte of the report */
    PRIVATE_REPORT_DIRECTION
};

enum HID_PRIVATE_REPORT_BIT_MASK
{
    /* according to the SRS document status will be set in the first four LSB bits, so masking with ONE to get the status */
    STATUS_BIT_MASK=1,
    /* according to the SRS document status will be set in the first three LSB bits, so masking with THREE to get direction */
    DIRECTION_BITS_MASK=7
};
#endif

typedef struct _shim_userio_rf_device{
    int keyHoldTime;                 /* Initial key hold time, before key repeat is activated  (Take from IR)*/
    int keyRepeatTime;             /* The time interval to trigger the key repeat events */
    SHIM_RF_CONTROL control_device;   /* Stores the device information for all RF devices */
    SHIM_RF_ZRC zrc_device;   /* Stores the device information for all RF devices */
    SHIM_RF_MSO mso_device;   /* Stores the device information for all RF devices */
#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
    SHIM_RF_HID hid_device;  /* Stores the device information for all RF HID devices */
#endif
}SHIM_USERIO_RF_DEVICE;
#endif

#ifdef SHIM_EXTERNAL_IR_DEVICE_SUPPORTED

#define MAX_LEN_EXTERNAL_IR_DEVICE_NAME  50 /* maximum length of the external IR device name */

typedef struct _shim_external_IR_device{
    char device_name[MAX_LEN_EXTERNAL_IR_DEVICE_NAME];  /* device name */
    int ext_ird_fd;                    /* external device fd */
    int  mode;   /* Stores the mode information - Only cooked key mode is supported */
}SHIM_USERIO_EXT_IR_DEVICE;

#endif  /* SHIM_EXTERNAL_IR_DEVICE_SUPPORTED */

#ifdef SHIM_GENIE_TOOL_SUPPORT
typedef struct shim_Post_User_Keys{
	int writeFifoFD;                    /* Read/write fifo fds for message passing */
	int readFifoFD;
	SHIM_KEY_TYPE 	KeyType;
}SHIM_USER_KEY;
#endif /* SHIM_GENIE_TOOL_SUPPORT */

/******************************************************************************
 *  Variable declarations - Front Panel Keys (USR_IO_FP_KEYS_SUPPORTED)
 *******************************************************************************/

#ifdef USR_IO_FP_KEYS_SUPPORTED
typedef struct _shim_userio_FP_device{
	int                     fd;                         /* fd returned on opening the device */
	uint32_t             supportedModes;  /* Modes supported by Front panel device */
	uint32_t             mode;                    /* Mode configured for Front panel device */
    bool                 IsActive;	              /*  To keep track of whether the device is being used and required to be polled for */
}SHIM_USERIO_FP_DEVICE;
#endif

/******************************************************************************
 *  Variable declaration - SHIM_CONFIG_USR_IO_SSD_SUPPORT
 *******************************************************************************/
/*Seven Segment Display Defintions*/
#ifdef SHIM_CONFIG_USR_IO_SSD_SUPPORT
typedef struct _shim_userio_segmented_device
{
	int fd;                                                    	  /* fd returned on opening the device */
	int	   					Lumnlevel;    /* Luminosity levels supported by FP */
	FPSegmentedDisplayCaps 	SDCaps;         /* Device Capabilities */
	FPSegmentedDisplayControl SDControl;  	 /* Device Control */
}SHIM_USERIO_SEGMENTED_DEVICE;

#endif

/******************************************************************************
 *  Variable declaration - SHIM_CONFIG_USR_IO_SWITCH_SUPPORT
 ********************************************************************************/
#ifdef SHIM_CONFIG_USR_IO_SWITCH_SUPPORT
typedef struct _shim_userio_switch_device{
	int                     fd;                     /* fd returned on opening the device */
	SwitchCapsEx switchCapsEx;     /* Switch extended capabilities */
	SwitchCapsV0 switchCapsV0;     /* Switch capabilities */
}SHIM_USERIO_SWITCH_DEVICE;
void  SHIMSwitchMonitorTask(void *pdata);

#endif


#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
#ifndef SHIM_MAX_BT_KEY_DEVICES
#define 	SHIM_MAX_BT_KEY_DEVICES	(1)
#endif
typedef struct _shim_bt_key
{
    int sock_fd[SHIM_MAX_BT_KEY_DEVICES];
} SHIM_BT_KEY;
#endif

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
int IsDebugEnabled(void);
HDI_STATUS getHDI_IR_KeyValue(unsigned short cdiKey,unsigned long *pHdiKey, char *hdiString);
HDI_STATUS getHDI_RF_CTRL_KeyValue(unsigned short cdiKey,unsigned long *pHdiKey, char *hdiString);
HDI_STATUS getHDI_RF_KYB_KeyValue(unsigned short cdiKey,unsigned long *pHdiKey, char *hdiString);
HDI_STATUS OpenIRDevice(UBYTE remote);
HDI_STATUS OpenFPDevice(void);

#ifdef FP_LED_BREATH_SUPPORT
HDI_STATUS HDISHIM_SetLEDBreathing (HDI_LED_PATTERN led_pattern, BOOLEAN state);
void SHIM_LedBreathing  ( LED_BREATH *led_breath );
LED_BREATH* GetLedBreathPatten(HDI_LED_PATTERN led );
#endif /* FP_LED_BREATH_SUPPORT */

enum
{
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
	USERIO_IR_FIFO_FD,
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
	USERIO_IR_REMOTE,
	USERIO_FRONT_PANEL,
#ifndef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
	USERIO_IR_FIFO_FD,
#endif /*!SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
#ifdef SHIM_EXTERNAL_IR_DEVICE_SUPPORTED
    USERIO_EXT_IR_DEVICE,
#endif
#ifdef USR_IO_RF_REMOTE_SUPPORTED
       USRIO_RF_CTRL_DEVICE,
       USRIO_RF_ZRC_DEVICE,
       USRIO_RF_MSO_DEVICE,
       USRIO_RF_HID_DEVICE,
#endif
#ifdef SHIM_GENIE_TOOL_SUPPORT
    USER_KEY_POST,
#endif /* SHIM_GENIE_TOOL_SUPPORT */

#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
    USER_KEY_BT_START,
    USER_KEY_BT_END = USER_KEY_BT_START + (SHIM_MAX_BT_KEY_DEVICES -1),
#endif /* SHIM_BLUETOOTH_DEVICE_SUPPORT */
	MAX_USERIO_FDS_TO_POLL
};

#ifdef USR_IO_RF_REMOTE_SUPPORTED
enum RF_PAIRING_STATES
{
   USRIO_RF_PAIRING_NOT_INITIATED,
   USRIO_RF_PAIRING_INITIATED,
   USRIO_RF_PAIRING_IN_PROGRESS,
   USRIO_RF_PAIRING_SUCCESSFUL,
   USRIO_RF_PAIRING_UNSUCCESSFUL
};
#endif

#if (defined USR_IO_IR_SUPPORTED) || (defined SHIM_EXTERNAL_IR_DEVICE_SUPPORTED) || defined (USR_IO_IR_SUPPORTED)
typedef struct poll_fd_index_t
{
#ifdef USR_IO_RF_REMOTE_SUPPORTED
int active_rfcontrol;
int active_rfzrc;
int active_rfmso;
#ifdef USR_IO_RF_HID_REMOTE_SUPPORTED
int active_hid;
#endif
#endif
#ifdef USR_IO_IR_SUPPORTED
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
    int ir_fifo;    /* Index in poll table for IR FIFO */
    int active_ir;  /* Index in poll table for IR device*/
#else
    int active_ir;  /* Index in poll table for IR device*/
    int ir_fifo;    /* Index in poll table for IR FIFO */
#endif
#endif
#ifdef USR_IO_FP_KEYS_SUPPORTED
    int active_fp;  /* Index in poll table for FP device*/
#endif
#ifdef SHIM_EXTERNAL_IR_DEVICE_SUPPORTED
    int active_ext_ir; /* Index in poll table for External IR device*/
#endif

#ifdef SHIM_BLUETOOTH_DEVICE_SUPPORT
   int active_bt_start;
   int active_bt_end;
#endif

#ifdef SHIM_GENIE_TOOL_SUPPORT
    int active_userkey; /* Index in poll table for user keys*/
#endif /* SHIM_GENIE_TOOL_SUPPORT */
}SHIM_USERIO_POLLFD_TABLE;
#endif


#define IS_BOOL(x)          ((x == TRUE) || (x == FALSE))
#define CDI_KEY_MASK        (0xFFFF)
#define KEY_DOWN_MASK       (0x00010000)
#define KEY_SIZE (4)

#define USR_O_STR_LEN					           50
#define SINGLE_KEY_PRESSED (1)

#define HDI_CHANNEL_CHANGE_DBG 1
#define USR_IO_FILE_LINE_LEN                             128

#define POLL_UNTIL_1000MS                                  1000
#define POLL_UNTIL_500MS                                    500
#define POLL_UNTIL_KEY_PRESSED                          -1

#define MAXMULTIKEYCOMBINATIONSALLOWED  15
#define MAXMULTIKEYSINANYCOMBINATIONS   15

#endif /* HDIUSRIO_PRIV_H */


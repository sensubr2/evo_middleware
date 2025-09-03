/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdievent.h
*  Author              : 
*  Originated          :
*
*  Description         : 
*                      :
*  
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.25  $$Author:   Sbkim  $$Date:   Jan 04 2010 12:26:34  $
*
******************************************************************************/

#ifndef _HDIEVENT_H
#define _HDIEVENT_H

#include "hdivideo.h"
#include "hdiaudio.h"
#include "hdimodem.h"
#include "hdifront.h"
#include "hdidemux.h"  
#include "hdicable.h"  
#include "hdisys.h"

#define HDI_EV_OFFSET   0x80000000UL


/* RF front end */

#define HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT          (HDI_EV_OFFSET + 0x0000)
typedef struct
{
    XCONNECTION xconnection;
    XCONNECTION_HANDLE xconn_handle;
    SAT_LOCK_FAILURES  sat_lock_failure_reason;
} HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT;

#define HDI_EV_SAT_FRONT_END_LOCKED_XT              (HDI_EV_OFFSET + 0x0001)
typedef struct
{
    XCONNECTION xconnection;
    XCONNECTION_HANDLE xconn_handle;
    TAG locked_rate;
} HDI_PL_SAT_FRONT_END_LOCKED_XT;


/* demultiplexer */

/* Obsolete */
#define HDI_EV_NEW_SUBTITLE_PTS                  (HDI_EV_OFFSET + 0x0002)
typedef struct
{
    PTS     packet_PTS;
    UBYTE   pes_data_filter_id;
    USHORT  filter_qualifier;
} HDI_PL_NEW_SUBTITLE_PTS;

/* Obsolete */
#define HDI_EV_LOW_SPEED_DATA_PACKET_COMPLETE    (HDI_EV_OFFSET + 0x0003)
typedef struct
{
    UBYTE   pes_data_filter_id;
    USHORT  filter_qualifier;
} HDI_PL_LOW_SPEED_DATA_PACKET_COMPLETE;

/* Obsolete */
#define HDI_EV_SUBTITLE_PACKET_COMPLETE          (HDI_EV_OFFSET + 0x0004)
typedef struct
{
    UBYTE   pes_data_filter_id;
    USHORT  filter_qualifier;
} HDI_PL_SUBTITLE_PACKET_COMPLETE;

/* Obsolete */
#define HDI_EV_LOW_SPEED_PACKET_CORRUPT          (HDI_EV_OFFSET + 0x0005)
typedef struct                               
{
    UBYTE   pes_data_filter_id;
    USHORT  filter_qualifier;
} HDI_PL_LOW_SPEED_PACKET_CORRUPT;

/* New ! */
#define HDI_EV_PES_PACKET_CORRUPT_XT           (HDI_EV_OFFSET + 0x0006)
typedef struct
{
    DEVICE_NO device_no;
    UBYTE   pes_data_filter_id;
    USHORT  filter_qualifier;
} HDI_PL_PES_PACKET_CORRUPT_XT;


#define HDI_EV_PES_PACKET_COMPLETE_XT      (HDI_EV_OFFSET + 0x0030)   

typedef struct
{
    DEVICE_NO device_no;
    UBYTE   pes_data_filter_id;
    USHORT  filter_qualifier;
    UBYTE*  transfer_start_p;
    ULONG   number_bytes_transferred;
} HDI_PL_PES_PACKET_COMPLETE_XT;


/* mpeg section reception */

#define HDI_EV_SECTION_ACQUIRED_XT                  (HDI_EV_OFFSET + 0x0007)
typedef struct
{
    XCONNECTION xconnection;
    TAG     request_tag;
    USHORT  event_qualifier;
    TAG     section_buffer_id;
} HDI_PL_SECTION_ACQUIRED_XT;

#define HDI_EV_SECTION_CORRUPTED_XT                 (HDI_EV_OFFSET + 0x0008)
typedef struct
{
    XCONNECTION xconnection;
    TAG     request_tag;
    USHORT  event_qualifier;
} HDI_PL_SECTION_CORRUPTED_XT;

#define HDI_EV_NO_SECTION_BUFFER_XT                 (HDI_EV_OFFSET + 0x0009)
typedef struct
{
    XCONNECTION xconnection;
    TAG     request_tag;
    USHORT  event_qualifier;
} HDI_PL_NO_SECTION_BUFFER_XT;

#define HDI_EV_SECTION_VERSION_UNCHANGED_XT         (HDI_EV_OFFSET + 0x000A)
typedef struct
{
    XCONNECTION xconnection;
    TAG     request_tag;
    USHORT  event_qualifier;
} HDI_PL_SECTION_VERSION_UNCHANGED_XT;



/* video */

#define HDI_EV_VIDEO_STATUS_CHANGED_XT              (HDI_EV_OFFSET + 0x000B)
typedef struct
{
    XCONNECTION xconnection;
    VIDEO_STATUS video_state;
    USHORT       change_mask;
} HDI_PL_VIDEO_STATUS_CHANGED_XT;

#define HDI_EV_SCAN_FREQ_PEAK_XT                    (HDI_EV_OFFSET + 0x000C)
typedef struct
{
    XCONNECTION xconnection;
    DEVICE_NO  device_no;
    ULONG current_frequency;
    UBYTE amount_complete;
    UBYTE signal_strength;
} HDI_PL_SCAN_FREQ_PEAK_XT;

/* audio */

#define HDI_EV_AUDIO_STATUS_CHANGED_XT              (HDI_EV_OFFSET + 0x000D)
typedef struct                                                   
{
    XCONNECTION xconnection;
    AUDIO_STATUS audio_state;
    USHORT       change_mask;
} HDI_PL_AUDIO_STATUS_CHANGED_XT;

/* scart and modulator */

#define HDI_EV_VCR_SCART_PIN_8_ACTIVE            (HDI_EV_OFFSET + 0x000E)
#define HDI_EV_VCR_SCART_PIN_8_INACTIVE          (HDI_EV_OFFSET + 0x000F)


/* modem */

#define HDI_EV_MODEM_DIAL_STATUS                 (HDI_EV_OFFSET + 0x0010)
typedef struct
{
    CONNECTION_STATUSES    connection_status;
    CONNECTION_SPEEDS      connection_speed;
    ERROR_CORRECTION_MODES correction_mode;
    DATA_COMPRESSION_MODES compression_mode;
    MODEM_HOOK_STATUSES    hook_status;
} HDI_PL_MODEM_DIAL_STATUS;

#define HDI_EV_MODEM_TX_COMPLETE                 (HDI_EV_OFFSET + 0x0011)
typedef struct
{
    TAG   request_tag;
    UBYTE event_qualifier;
} HDI_PL_TX_COMPLETE;  /* common to MODEM and RS-232 */
typedef HDI_PL_TX_COMPLETE HDI_PL_MODEM_TX_COMPLETE; /* same as RS-232 */

#define HDI_EV_MODEM_CONNECTION_LOST             (HDI_EV_OFFSET + 0x0012)
typedef struct
{
    CONNECTION_ERRORS   connection_error;
    MODEM_HOOK_STATUSES hook_status;
} HDI_PL_MODEM_CONNECTION_LOST;

#define HDI_EV_MODEM_RESET_COMPLETE              (HDI_EV_OFFSET + 0x0013)
typedef struct
{
    MODEM_STATUS modem_health_state;
    MODEM_HOOK_STATUSES modem_hook;
} HDI_PL_MODEM_RESET_COMPLETE;


/* RS232 Port */

#define HDI_EV_RS232_TX_COMPLETE                 (HDI_EV_OFFSET + 0x0014)
typedef HDI_PL_TX_COMPLETE HDI_PL_RS232_TX_COMPLETE; /* same as Modem */

/* definitions for IR Keyboard demo -bpw- */
/* CORE_EV is 0x12345672, maybe re-def    */
/* if-when proper implementation is used  */
#define HDI_EV_KEYBOARD_DATA              0x12345673
typedef struct
{
    UBYTE keystroke;
} HDI_PL_KEYBOARD_DATA;


/* Still Plane */

#define HDI_EV_FRAME_LOAD_COMPLETE_XT               (HDI_EV_OFFSET + 0x0015)
typedef struct
{
    XCONNECTION xconnection;
    TAG   request_tag;
    UBYTE event_qualifier;
} HDI_PL_FRAME_LOAD_COMPLETE_XT;


#define HDI_EV_STILL_I_FRAME_DECODED_XT             (HDI_EV_OFFSET + 0x0016)
typedef struct
{
    XCONNECTION xconnection;
} HDI_PL_STILL_I_FRAME_DECODED_XT;


#define HDI_EV_VIDEO_I_FRAME_DECODED_XT             (HDI_EV_OFFSET + 0x0017)
typedef struct
{
    XCONNECTION xconnection;
} HDI_PL_VIDEO_I_FRAME_DECODED_XT;


/* User I/O */

#define HDI_EV_IR_TRANSMISSION_COMPLETE          (HDI_EV_OFFSET + 0x0018)

/* OSD */
typedef struct
{
    TAG   AreaTag;
} HDI_PL_OSD_FADE_COMPLETE;

#define HDI_EV_OSD_FADE_COMPLETE                                 (HDI_EV_OFFSET + 0x0019)

/* DTTV front end */
#define HDI_EV_DTTV_FRONT_END_NOT_LOCKED_XT          (HDI_EV_OFFSET + 0x001A)
typedef struct
{
    XCONNECTION xconnection;
    BOOLEAN hardware_reset;
    BOOLEAN sync_failure;
    BOOLEAN afc_lock;
    BOOLEAN tps_lock;
    BOOLEAN threshold_alarm;
    BOOLEAN power_up_fault;
} HDI_PL_DTTV_FRONT_END_NOT_LOCKED_XT;

#define HDI_EV_DTTV_FRONT_END_LOCKED_XT              (HDI_EV_OFFSET + 0x001B)
typedef struct
{
    XCONNECTION xconnection;
    BOOLEAN dttv_lock_changed;
} HDI_PL_DTTV_FRONT_END_LOCKED_XT;


/* DVB Cable front end */
#define HDI_EV_CABLE_FRONT_END_NOT_LOCKED_XT       (HDI_EV_OFFSET + 0x001C)

typedef struct
{
    XCONNECTION xconnection;
} HDI_PL_CABLE_FRONT_END_NOT_LOCKED_XT;

#define HDI_EV_CABLE_FRONT_END_LOCKED_XT           (HDI_EV_OFFSET + 0x001D)
typedef struct
{
    XCONNECTION xconnection;
    DVB_CABLE_PARAMS cable_params;
} HDI_PL_CABLE_FRONT_END_LOCKED_XT;

/* Analogue front end events */
#define HDI_EV_ANALOGUE_FE_NOT_LOCKED                   (HDI_EV_OFFSET + 0x001E)
#define HDI_EV_ANALOGUE_FE_LOCKED                       (HDI_EV_OFFSET + 0x001F)
typedef struct
{
    USHORT  channel_number;
} HDI_PL_ANALOGUE_FE_LOCKED;

typedef struct
{
    ANALOGUE_LOCK_FAILURES  anal_lock_fail_reason;
} HDI_PL_ANALOGUE_FE_NOT_LOCKED;

#define HDI_EV_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT     (HDI_EV_OFFSET + 0x0033)
#define HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT         (HDI_EV_OFFSET + 0x0034)

typedef struct
{
    XCONNECTION xconnection;
    TAG tag;
} HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT;

typedef struct
{
    XCONNECTION xconnection;
    TAG tag;
} HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT;

/* docsis cable modem event payloads */

typedef struct
{
    SFID *sfid;
    /* definition of SFID in hdicable.h */
    USHORT mtu;
    USHORT queue_depth;
    HDI_STATUS status;
} HDI_PL_CM_RANGING_COMPLETE;

typedef struct
{
    DOCSISQOS *sf;
    /* definition of DOCSISQOS in hdicable.h */
    USHORT number_of_sessions;
    HDI_STATUS status;
} HDI_PL_CM_SESSIONS_ESTABLISHED;

/* Cable Modem events (payloads are defined in hdiCable.h) */
#define HDI_EV_CM_CONNECTION_ESTABLISHED        (HDI_EV_OFFSET + 0x0020)
#define HDI_EV_CM_DATA_SENT                     (HDI_EV_OFFSET + 0x0021)
#define HDI_EV_CM_PACKET_RECEIVED               (HDI_EV_OFFSET + 0x0022)

/* docsis cable modem events */
#define HDI_EV_CM_RANGING_COMPLETE              (HDI_EV_OFFSET + 0x0024)
#define HDI_EV_CM_SESSIONS_ESTABLISHED          (HDI_EV_OFFSET + 0x0025)

/* sound event for completion of sound file */
typedef struct
{
    XCONNECTION xconnection;
    ULONG event_qualifier;
} HDI_PL_AUDIO_FILE_COMPLETED_XT;

#define HDI_EV_AUDIO_FILE_COMPLETED_XT          (HDI_EV_OFFSET + 0x0023)

#define HDI_EV_FILE_ERROR_XT                    (HDI_EV_OFFSET + 0x0024)

typedef struct 
{
    XCONNECTION xconnection;
    FILE_STATUS error;
}HDI_PL_FILE_ERROR_XT;


#define HDI_EV_CALLER_ID_DETAILS                (HDI_EV_OFFSET + 0x0035)

/* the fields defined here should match those for */
/* API_PL_CALLER_ID_DETAILS in apimodem.h */
typedef struct 
{
    TAG     session_tag;
    UBYTE   message[59];    /* OS_MAX_PAYLOAD_SIZE - sizeof(TAG) - sizeof(UBYTE) */
    UBYTE   length;
} HDI_PL_CALLER_ID_DETAILS;

#define HDI_EV_MODEM_LINE_STATUS_CHANGE         (HDI_EV_OFFSET + 0x0036)

/* the fields defined here should match those for */
/* MODEM_LINE_STATE in apimodem.h.h */
typedef enum line_state
{
    RING_TERMINATION,
    INCOMING_RINGING,
    LINE_ON_HOOK,
    LINE_OFF_HOOK
} LINE_STATE;

/* the fields defined here should match those for */
/* API_PL_MODEM_LINE_STATUS_CHANGE in apimodem.h */
typedef struct 
{
    LINE_STATE  line_status;
    TAG         session_tag;
} HDI_PL_MODEM_LINE_STATUS_CHANGE;


#define HDI_EV_ETHERNET_STATUS   (HDI_EV_OFFSET + 0x0037)
typedef struct
{
 USHORT mtu; /* The maximum transmission unit size for this connection */
 USHORT queue_depth; /* The maximum number of packets (of MTU size) that the driver is capable of queuing for transmission */
 HDI_STATUS status; /* OK - indicates success of the call. NOT_OK ? indicates that the request failed, or that the connection is no longer active. */
} HDI_PL_ETHERNET_STATUS;

#define HDI_EV_HDMI_DVI_HOTPLUG_XT  (HDI_EV_OFFSET + 0x0038)
typedef struct
{
    DEVICE_NO   decoder;
    AV_PORT     port;
    BOOLEAN     hotplug;
} HDI_PL_HDMI_DVI_HOTPLUG_XT;

#define HDI_EV_COPY_PROTECTION_STATUS_XT    (HDI_EV_OFFSET + 0x0039)
typedef struct
{
    DEVICE_NO   decoder;
    AV_PORT     port_affected;
    HDI_HDCP_STATUS status;
} HDI_PL_COPY_PROTECTION_STATUS_XT;


#define HDI_EV_HDCP_STATUS_XT                            (HDI_EV_OFFSET + 0x003B)
typedef struct 
{
        DEVICE_NO decoder;
        HDCP_STATE hdcp_state;
        AV_PORT av_port;
}HDI_PL_HDCP_STATUS_XT;


#define HDI_EV_OSD_FLIP                 (HDI_EV_OFFSET + 0x003C)

/* Note -  (HDI_EV_OFFSET + 0x0030) has been used by HDI_EV_SUBTITLE_PES_PACKET_COMPLETE */

#define HDI_EV_FP_VIDEO_RESOLUTION_SWITCH_STATUS    (HDI_EV_OFFSET + 0x003D)
typedef struct
{
    HD_OUTPUT_STANDARD mode;
} HDI_PL_FP_VIDEO_RESOLUTION_SWITCH_STATUS;


#define HDI_EV_FP_ANALOG_VIDEO_OUTPUT_SWITCH_STATUS (HDI_EV_OFFSET + 0x003E)
typedef struct
{
    RCA_OUTPUT_MODE rca_mode;
} HDI_PL_FP_ANALOG_VIDEO_OUTPUT_SWITCH_STATUS;

#define HDI_EV_DIAGNOSTIC_ALARM                     (HDI_EV_OFFSET + 0x003F)
typedef struct
{
    DEVICE_NO device_no;
    HDI_DEVICE_TYPE device_type;
    union
    {
        HDI_TEMPERATURE_EXCEEDED temperature_exceeded;
    } alarm_type;
} HDI_PL_DIAGNOSTIC_ALARM;

#define HDI_EV_IP_FRONT_END_LOCKED_XT               (HDI_EV_OFFSET + 0x0040)
typedef struct 
{
    XCONNECTION xconnection; 
} HDI_PL_IP_FRONT_END_LOCKED_XT;

#define HDI_EV_IP_FRONT_END_NOT_LOCKED_XT           (HDI_EV_OFFSET + 0x0041)
typedef struct 
{ 
    XCONNECTION xconnection; 
} HDI_PL_IP_FRONT_END_NOT_LOCKED_XT;

/* ISDB-Tb events */
#define HDI_EV_DIGITAL_TUNE_ISDBT_EAW_CHANGED_XT    (HDI_EV_OFFSET + 0x0042)
typedef struct 
{ 
    XCONNECTION xconnection; 
    TAG tag;
    UBYTE eaw; 
} HDI_PL_DIGITAL_TUNE_ISDBT_EAW_CHANGED_XT;

#define HDI_EV_DIGITAL_TUNE_ISDBT_TMCC_CHANGED_XT    (HDI_EV_OFFSET + 0x0043)
typedef struct 
{ 
    XCONNECTION xconnection; 
    TAG tag;
} HDI_PL_DIGITAL_TUNE_ISDBT_TMCC_CHANGED_XT;

/* RF4CE events */
#define HDI_EV_RF4CE_DEVICE_INITIATE_PAIRING_EVENT      (HDI_EV_OFFSET + 0x0044)

#define HDI_EV_RF4CE_DEVICE_PAIRING_KEY_EVENT           (HDI_EV_OFFSET + 0x0045)
typedef struct
{
    USHORT device_handle;
    UBYTE  pairing_keys[4];
} HDI_PL_RF4CE_DEVICE_PAIRING_INFO;

#define HDI_EV_RF4CE_DEVICE_PAIRING_STATUS_EVENT        (HDI_EV_OFFSET + 0x0046)

typedef enum rf4ce_device_pairing_status
{
    HDI_RF4CE_DEVICE_PAIRING_STATUS_SUCCESS,
    HDI_RF4CE_DEVICE_PAIRING_STATUS_TIMEOUT,
    HDI_RF4CE_DEVICE_PAIRING_STATUS_FAILURE,
    HDI_RF4CE_DEVICE_PAIRING_STATUS_COLLISION,
    HDI_RF4CE_DEVICE_PAIRING_STATUS_ABORT,
    HDI_RF4CE_DEVICE_PAIRING_STATUS_FULL_ABORT,
    HDI_RF4CE_DEVICE_PAIRING_STATUS_PENDING
} HDI_RF4CE_DEVICE_PAIRING_STATUS;

typedef struct
{
    USHORT device_handle;
    HDI_RF4CE_DEVICE_PAIRING_STATUS pairing_status;
} HDI_PL_RF4CE_DEVICE_PAIRING_STATUS;

/* RF4CE remote control battery level in percentage value */
typedef struct
{
    USHORT device_handle;
    UBYTE  battery_level;             
} HDI_PL_RF4CE_DEVICE_BATTERY_INFO;

#define HDI_EV_RF4CE_DEVICE_BATTERY_STATUS_EVENT        (HDI_EV_OFFSET + 0x0047)

typedef struct 
{
    ULONG lnb_status;
} HDI_PL_LNB_OVERCURRENT_STATUS;

#define HDI_EV_LNB_OVERCURRENT_EVENT                    (HDI_EV_OFFSET + 0x0048)

typedef enum smatv_carrier_status
{
    SMATV_CARRIER_FOUND = 0,
    SMATV_CARRIER_NOT_FOUND = 1
} SMATV_CARRIER_STATUS;

#define HDI_EV_SAT_FRONT_END_SMATV_CARRIER_STATUS       (HDI_EV_OFFSET + 0x0049)

typedef struct
{
    ULONG carrier_freq;
    SMATV_CARRIER_STATUS carrier_status;
} HDI_PL_SAT_FRONT_END_SMATV_CARRIER_STATUS;

#define HDI_EV_CLOCK_PRIMED_XT                          (HDI_EV_OFFSET + 0x004A)
typedef struct
{
    XCONNECTION xconnection;
} HDI_PL_CLOCK_PRIMED_XT;

#define HDI_EV_VIDEO_PARAMS_UPDATES_XT              (HDI_EV_OFFSET + 0x004B)
typedef struct
{
    XCONNECTION xconnection;
    VIDEO_STATUS video_state;
} HDI_PL_VIDEO_PARAMS_UPDATES_XT;


#define HDI_EV_KEY_HCI                                  (HDI_EV_OFFSET + 0x003A)

/* Key Stroke Events */  

#define HDI_EV_KEY_PRESS                0x80001000UL

#define HDI_EV_IR_KEY_STANDBY           0x80001000UL
#define HDI_EV_IR_KEY_TV                0x80001030UL
#define HDI_EV_IR_KEY_MENU              0x80001040UL
#define HDI_EV_IR_KEY_INFO              0x80001050UL
#define HDI_EV_IR_KEY_CANCEL            0x800010F0UL
#define HDI_EV_IR_KEY_MOSAIC            0x80001090UL       
#define HDI_EV_IR_KEY_GUIDE             0x800010A0UL
#define HDI_EV_IR_KEY_HELP              0x80001091UL

#define HDI_EV_IR_KEY_MUTE              0x80001020UL
#define HDI_EV_IR_KEY_VOLUME_UP         0x80001022UL 
#define HDI_EV_IR_KEY_VOLUME_DN         0x80001024UL 

#define HDI_EV_IR_KEY_ZERO              0x80001060UL
#define HDI_EV_IR_KEY_ONE               0x80001061UL
#define HDI_EV_IR_KEY_TWO               0x80001062UL
#define HDI_EV_IR_KEY_THREE             0x80001063UL
#define HDI_EV_IR_KEY_FOUR              0x80001064UL
#define HDI_EV_IR_KEY_FIVE              0x80001065UL
#define HDI_EV_IR_KEY_SIX               0x80001066UL
#define HDI_EV_IR_KEY_SEVEN             0x80001067UL
#define HDI_EV_IR_KEY_EIGHT             0x80001068UL
#define HDI_EV_IR_KEY_NINE              0x80001069UL

#define HDI_EV_IR_KEY_UP                0x80001070UL
#define HDI_EV_IR_KEY_DOWN              0x80001071UL
#define HDI_EV_IR_KEY_LEFT              0x80001072UL
#define HDI_EV_IR_KEY_RIGHT             0x80001073UL

#define HDI_EV_IR_KEY_SELECT            0x80001080UL
#define HDI_EV_IR_KEY_PLAY              0x80001081UL
#define HDI_EV_IR_KEY_RECORD            0x80001082UL
#define HDI_EV_IR_KEY_STOP              0x80001083UL
#define HDI_EV_IR_KEY_PAUSE             0x80001084UL
#define HDI_EV_IR_KEY_REWIND            0x80001085UL
#define HDI_EV_IR_KEY_FASTFORWARD       0x80001086UL
#define HDI_EV_IR_KEY_SKIP_REWIND       0x80001087UL
#define HDI_EV_IR_KEY_SKIP_FORWARD      0x80001088UL
#define HDI_EV_IR_KEY_FACE_HAPPY        0x80001089UL
#define HDI_EV_IR_KEY_FACE_SAD          0x8000108AUL

#define HDI_EV_IR_KEY_RED               0x800010B0UL
#define HDI_EV_IR_KEY_GREEN             0x800010C0UL
#define HDI_EV_IR_KEY_YELLOW            0x800010D0UL
#define HDI_EV_IR_KEY_BLUE              0x800010E0UL 

#define HDI_EV_IR_KEY_CHAN_UP           0x800010F1UL
#define HDI_EV_IR_KEY_CHAN_DN           0x800010F2UL 

#define HDI_EV_IR_KEY_BOX_OFFICE        0x800010F3UL
#define HDI_EV_IR_KEY_CUST_SERV         0x800010F4UL

#define HDI_EV_IR_KEY_INTERACTIVE       0x800010F5UL
#define HDI_EV_IR_KEY_PARENTAL          0x800010F6UL
#define HDI_EV_IR_KEY_LIST              0x800010F7UL
#define HDI_EV_IR_KEY_ENTER             0x800010F8UL
#define HDI_EV_IR_KEY_DASH              0x800010F9UL
#define HDI_EV_IR_KEY_LOW_BATTERY       0x800010FAUL
#define HDI_EV_IR_KEY_PREV_CHAN         0x800010FBUL
/* Switch Position Events */

                                                            /* Key */
#define HDI_EV_IR_TV_UNI_ONLY_KEY           0x800010A1UL    /* 51  */
#define HDI_EV_IR_AV1_UNI_ONLY_KEY          0x800010A2UL    /* 52  */
#define HDI_EV_IR_AV2_UNI_ONLY_KEY          0x800010A3UL    /* 53  */
#define HDI_EV_IR_TVAV_UNI_ONLY_KEY         0x800010A4UL    /* 5A  */
#define HDI_EV_IR_SAT_TV_NOT_PROGRAMMED     0x800010A5UL    /* 5B  */
#define HDI_EV_IR_TVAV_TV_NOT_PROGRAMMED    0x800010A6UL    /* 5C  */
#define HDI_EV_IR_TV_SAT_ONLY_KEY           0x800010A7UL    /* 5D  */
#define HDI_EV_IR_AV1_SAT_ONLY_KEY          0x800010A8UL    /* 5E  */
#define HDI_EV_IR_AV2_SAT_ONLY_KEY          0x800010A9UL    /* 5F  */

/* Remote IR receiver events */

#define HDI_EV_REMOTE_KEY_STANDBY           0x80001100UL

/* front panel key press events */

#define HDI_EV_FP_KEY_STANDBY           0x80001200UL
#define HDI_EV_FP_KEY_TV                0x80001201UL 
#define HDI_EV_FP_KEY_MENU              0x80001202UL
#define HDI_EV_FP_KEY_INFO              0x80001203UL
#define HDI_EV_FP_KEY_CANCEL            0x80001204UL 
#define HDI_EV_FP_KEY_SELECT            0x80001205UL 
#define HDI_EV_FP_KEY_MOSAIC            0x80001206UL  
#define HDI_EV_FP_KEY_GUIDE             0x80001207UL 
#define HDI_EV_FP_KEY_HELP              0x80001208UL
           
#define HDI_EV_FP_KEY_MUTE              0x80001209UL
#define HDI_EV_FP_KEY_VOLUME_UP         0x8000120AUL
#define HDI_EV_FP_KEY_VOLUME_DN         0x8000120BUL  
    
#define HDI_EV_FP_KEY_ZERO              0x8000120CUL        
#define HDI_EV_FP_KEY_ONE               0x8000120DUL 
#define HDI_EV_FP_KEY_TWO               0x8000120EUL 
#define HDI_EV_FP_KEY_THREE             0x8000120FUL 
#define HDI_EV_FP_KEY_FOUR              0x80001210UL
#define HDI_EV_FP_KEY_FIVE              0x80001211UL
#define HDI_EV_FP_KEY_SIX               0x80001212UL 
#define HDI_EV_FP_KEY_SEVEN             0x80001213UL 
#define HDI_EV_FP_KEY_EIGHT             0x80001214UL 
#define HDI_EV_FP_KEY_NINE              0x80001215UL
       
#define HDI_EV_FP_KEY_UP                0x80001216UL 
#define HDI_EV_FP_KEY_DOWN              0x80001217UL 
#define HDI_EV_FP_KEY_LEFT              0x80001218UL 
#define HDI_EV_FP_KEY_RIGHT             0x80001219UL 
    
#define HDI_EV_FP_KEY_RED               0x8000121AUL
#define HDI_EV_FP_KEY_GREEN             0x8000121BUL 
#define HDI_EV_FP_KEY_YELLOW            0x8000121CUL 
#define HDI_EV_FP_KEY_BLUE              0x8000121DUL 

#define HDI_EV_FP_KEY_PLAY              0x80001281UL
#define HDI_EV_FP_KEY_RECORD            0x80001282UL
#define HDI_EV_FP_KEY_STOP              0x80001283UL
#define HDI_EV_FP_KEY_PAUSE             0x80001284UL
#define HDI_EV_FP_KEY_REWIND            0x80001285UL
#define HDI_EV_FP_KEY_FASTFORWARD       0x80001286UL
#define HDI_EV_FP_KEY_SKIP_REWIND       0x80001287UL
#define HDI_EV_FP_KEY_SKIP_FORWARD      0x80001288UL
#define HDI_EV_FP_KEY_FACE_HAPPY        0x80001289UL
#define HDI_EV_FP_KEY_FACE_SAD          0x8000128AUL

#define HDI_EV_FP_KEY_CHAN_UP           0x8000121EUL 
#define HDI_EV_FP_KEY_CHAN_DN           0x8000121FUL 

#define HDI_EV_FP_KEY_BOX_OFFICE        0x80001220UL
#define HDI_EV_FP_KEY_CUST_SERV         0x80001221UL

#define HDI_EV_FP_KEY_INTERACTIVE       0x80001222UL
#define HDI_EV_FP_KEY_PARENTAL          0x80001223UL


/* user defined infra-red key press events */

#define HDI_EV_IR_KEY_PRIVATE_000       0x80001300UL
#define HDI_EV_IR_KEY_PRIVATE_001       0x80001301UL
#define HDI_EV_IR_KEY_PRIVATE_002       0x80001302UL
#define HDI_EV_IR_KEY_PRIVATE_003       0x80001303UL
#define HDI_EV_IR_KEY_PRIVATE_004       0x80001304UL
#define HDI_EV_IR_KEY_PRIVATE_005       0x80001305UL
#define HDI_EV_IR_KEY_PRIVATE_006       0x80001306UL
#define HDI_EV_IR_KEY_PRIVATE_007       0x80001307UL
#define HDI_EV_IR_KEY_PRIVATE_008       0x80001308UL
#define HDI_EV_IR_KEY_PRIVATE_009       0x80001309UL
#define HDI_EV_IR_KEY_PRIVATE_010       0x8000130AUL
#define HDI_EV_IR_KEY_PRIVATE_011       0x8000130BUL
#define HDI_EV_IR_KEY_PRIVATE_012       0x8000130CUL
#define HDI_EV_IR_KEY_PRIVATE_013       0x8000130DUL
#define HDI_EV_IR_KEY_PRIVATE_014       0x8000130EUL
#define HDI_EV_IR_KEY_PRIVATE_015       0x8000130FUL

#define HDI_EV_IR_KEY_PRIVATE_016       0x80001310UL
#define HDI_EV_IR_KEY_PRIVATE_017       0x80001311UL
#define HDI_EV_IR_KEY_PRIVATE_018       0x80001312UL
#define HDI_EV_IR_KEY_PRIVATE_019       0x80001313UL
#define HDI_EV_IR_KEY_PRIVATE_020       0x80001314UL
#define HDI_EV_IR_KEY_PRIVATE_021       0x80001315UL
#define HDI_EV_IR_KEY_PRIVATE_022       0x80001316UL
#define HDI_EV_IR_KEY_PRIVATE_023       0x80001317UL
#define HDI_EV_IR_KEY_PRIVATE_024       0x80001318UL
#define HDI_EV_IR_KEY_PRIVATE_025       0x80001319UL
#define HDI_EV_IR_KEY_PRIVATE_026       0x8000131AUL
#define HDI_EV_IR_KEY_PRIVATE_027       0x8000131BUL
#define HDI_EV_IR_KEY_PRIVATE_028       0x8000131CUL
#define HDI_EV_IR_KEY_PRIVATE_029       0x8000131DUL
#define HDI_EV_IR_KEY_PRIVATE_030       0x8000131EUL
#define HDI_EV_IR_KEY_PRIVATE_031       0x8000131FUL

#define HDI_EV_IR_KEY_PRIVATE_032       0x80001320UL
#define HDI_EV_IR_KEY_PRIVATE_033       0x80001321UL
#define HDI_EV_IR_KEY_PRIVATE_034       0x80001322UL
#define HDI_EV_IR_KEY_PRIVATE_035       0x80001323UL
#define HDI_EV_IR_KEY_PRIVATE_036       0x80001324UL
#define HDI_EV_IR_KEY_PRIVATE_037       0x80001325UL
#define HDI_EV_IR_KEY_PRIVATE_038       0x80001326UL
#define HDI_EV_IR_KEY_PRIVATE_039       0x80001327UL
#define HDI_EV_IR_KEY_PRIVATE_040       0x80001328UL
#define HDI_EV_IR_KEY_PRIVATE_041       0x80001329UL
#define HDI_EV_IR_KEY_PRIVATE_042       0x8000132AUL
#define HDI_EV_IR_KEY_PRIVATE_043       0x8000132BUL
#define HDI_EV_IR_KEY_PRIVATE_044       0x8000132CUL
#define HDI_EV_IR_KEY_PRIVATE_045       0x8000132DUL
#define HDI_EV_IR_KEY_PRIVATE_046       0x8000132EUL
#define HDI_EV_IR_KEY_PRIVATE_047       0x8000132FUL

#define HDI_EV_IR_KEY_PRIVATE_048       0x80001330UL
#define HDI_EV_IR_KEY_PRIVATE_049       0x80001331UL
#define HDI_EV_IR_KEY_PRIVATE_050       0x80001332UL
#define HDI_EV_IR_KEY_PRIVATE_051       0x80001333UL
#define HDI_EV_IR_KEY_PRIVATE_052       0x80001334UL
#define HDI_EV_IR_KEY_PRIVATE_053       0x80001335UL
#define HDI_EV_IR_KEY_PRIVATE_054       0x80001336UL
#define HDI_EV_IR_KEY_PRIVATE_055       0x80001337UL
#define HDI_EV_IR_KEY_PRIVATE_056       0x80001338UL
#define HDI_EV_IR_KEY_PRIVATE_057       0x80001339UL
#define HDI_EV_IR_KEY_PRIVATE_058       0x8000133AUL
#define HDI_EV_IR_KEY_PRIVATE_059       0x8000133BUL
#define HDI_EV_IR_KEY_PRIVATE_060       0x8000133CUL
#define HDI_EV_IR_KEY_PRIVATE_061       0x8000133DUL
#define HDI_EV_IR_KEY_PRIVATE_062       0x8000133EUL
#define HDI_EV_IR_KEY_PRIVATE_063       0x8000133FUL

#define HDI_EV_IR_KEY_PRIVATE_064       0x80001340UL
#define HDI_EV_IR_KEY_PRIVATE_065       0x80001341UL
#define HDI_EV_IR_KEY_PRIVATE_066       0x80001342UL
#define HDI_EV_IR_KEY_PRIVATE_067       0x80001343UL
#define HDI_EV_IR_KEY_PRIVATE_068       0x80001344UL
#define HDI_EV_IR_KEY_PRIVATE_069       0x80001345UL
#define HDI_EV_IR_KEY_PRIVATE_070       0x80001346UL
#define HDI_EV_IR_KEY_PRIVATE_071       0x80001347UL
#define HDI_EV_IR_KEY_PRIVATE_072       0x80001348UL
#define HDI_EV_IR_KEY_PRIVATE_073       0x80001349UL
#define HDI_EV_IR_KEY_PRIVATE_074       0x8000134AUL
#define HDI_EV_IR_KEY_PRIVATE_075       0x8000134BUL
#define HDI_EV_IR_KEY_PRIVATE_076       0x8000134CUL
#define HDI_EV_IR_KEY_PRIVATE_077       0x8000134DUL
#define HDI_EV_IR_KEY_PRIVATE_078       0x8000134EUL
#define HDI_EV_IR_KEY_PRIVATE_079       0x8000134FUL

#define HDI_EV_IR_KEY_PRIVATE_080       0x80001350UL
#define HDI_EV_IR_KEY_PRIVATE_081       0x80001351UL
#define HDI_EV_IR_KEY_PRIVATE_082       0x80001352UL
#define HDI_EV_IR_KEY_PRIVATE_083       0x80001353UL
#define HDI_EV_IR_KEY_PRIVATE_084       0x80001354UL
#define HDI_EV_IR_KEY_PRIVATE_085       0x80001355UL
#define HDI_EV_IR_KEY_PRIVATE_086       0x80001356UL
#define HDI_EV_IR_KEY_PRIVATE_087       0x80001357UL
#define HDI_EV_IR_KEY_PRIVATE_088       0x80001358UL
#define HDI_EV_IR_KEY_PRIVATE_089       0x80001359UL
#define HDI_EV_IR_KEY_PRIVATE_090       0x8000135AUL
#define HDI_EV_IR_KEY_PRIVATE_091       0x8000135BUL
#define HDI_EV_IR_KEY_PRIVATE_092       0x8000135CUL
#define HDI_EV_IR_KEY_PRIVATE_093       0x8000135DUL
#define HDI_EV_IR_KEY_PRIVATE_094       0x8000135EUL
#define HDI_EV_IR_KEY_PRIVATE_095       0x8000135FUL

#define HDI_EV_IR_KEY_PRIVATE_096       0x80001360UL
#define HDI_EV_IR_KEY_PRIVATE_097       0x80001361UL
#define HDI_EV_IR_KEY_PRIVATE_098       0x80001362UL
#define HDI_EV_IR_KEY_PRIVATE_099       0x80001363UL
#define HDI_EV_IR_KEY_PRIVATE_100       0x80001364UL
#define HDI_EV_IR_KEY_PRIVATE_101       0x80001365UL
#define HDI_EV_IR_KEY_PRIVATE_102       0x80001366UL
#define HDI_EV_IR_KEY_PRIVATE_103       0x80001367UL
#define HDI_EV_IR_KEY_PRIVATE_104       0x80001368UL
#define HDI_EV_IR_KEY_PRIVATE_105       0x80001369UL
#define HDI_EV_IR_KEY_PRIVATE_106       0x8000136AUL
#define HDI_EV_IR_KEY_PRIVATE_107       0x8000136BUL
#define HDI_EV_IR_KEY_PRIVATE_108       0x8000136CUL
#define HDI_EV_IR_KEY_PRIVATE_109       0x8000136DUL
#define HDI_EV_IR_KEY_PRIVATE_110       0x8000136EUL
#define HDI_EV_IR_KEY_PRIVATE_111       0x8000136FUL

#define HDI_EV_IR_KEY_PRIVATE_112       0x80001370UL
#define HDI_EV_IR_KEY_PRIVATE_113       0x80001371UL
#define HDI_EV_IR_KEY_PRIVATE_114       0x80001372UL
#define HDI_EV_IR_KEY_PRIVATE_115       0x80001373UL
#define HDI_EV_IR_KEY_PRIVATE_116       0x80001374UL
#define HDI_EV_IR_KEY_PRIVATE_117       0x80001375UL
#define HDI_EV_IR_KEY_PRIVATE_118       0x80001376UL
#define HDI_EV_IR_KEY_PRIVATE_119       0x80001377UL
#define HDI_EV_IR_KEY_PRIVATE_120       0x80001378UL
#define HDI_EV_IR_KEY_PRIVATE_121       0x80001379UL
#define HDI_EV_IR_KEY_PRIVATE_122       0x8000137AUL
#define HDI_EV_IR_KEY_PRIVATE_123       0x8000137BUL
#define HDI_EV_IR_KEY_PRIVATE_124       0x8000137CUL
#define HDI_EV_IR_KEY_PRIVATE_125       0x8000137DUL
#define HDI_EV_IR_KEY_PRIVATE_126       0x8000137EUL
#define HDI_EV_IR_KEY_PRIVATE_127       0x8000137FUL

#define HDI_EV_IR_KEY_PRIVATE_128       0x80001380UL
#define HDI_EV_IR_KEY_PRIVATE_129       0x80001381UL
#define HDI_EV_IR_KEY_PRIVATE_130       0x80001382UL
#define HDI_EV_IR_KEY_PRIVATE_131       0x80001383UL
#define HDI_EV_IR_KEY_PRIVATE_132       0x80001384UL
#define HDI_EV_IR_KEY_PRIVATE_133       0x80001385UL
#define HDI_EV_IR_KEY_PRIVATE_134       0x80001386UL
#define HDI_EV_IR_KEY_PRIVATE_135       0x80001387UL
#define HDI_EV_IR_KEY_PRIVATE_136       0x80001388UL
#define HDI_EV_IR_KEY_PRIVATE_137       0x80001389UL
#define HDI_EV_IR_KEY_PRIVATE_138       0x8000138AUL
#define HDI_EV_IR_KEY_PRIVATE_139       0x8000138BUL
#define HDI_EV_IR_KEY_PRIVATE_140       0x8000138CUL
#define HDI_EV_IR_KEY_PRIVATE_141       0x8000138DUL
#define HDI_EV_IR_KEY_PRIVATE_142       0x8000138EUL
#define HDI_EV_IR_KEY_PRIVATE_143       0x8000138FUL

#define HDI_EV_IR_KEY_PRIVATE_144       0x80001390UL
#define HDI_EV_IR_KEY_PRIVATE_145       0x80001391UL
#define HDI_EV_IR_KEY_PRIVATE_146       0x80001392UL
#define HDI_EV_IR_KEY_PRIVATE_147       0x80001393UL
#define HDI_EV_IR_KEY_PRIVATE_148       0x80001394UL
#define HDI_EV_IR_KEY_PRIVATE_149       0x80001395UL
#define HDI_EV_IR_KEY_PRIVATE_150       0x80001396UL
#define HDI_EV_IR_KEY_PRIVATE_151       0x80001397UL
#define HDI_EV_IR_KEY_PRIVATE_152       0x80001398UL
#define HDI_EV_IR_KEY_PRIVATE_153       0x80001399UL
#define HDI_EV_IR_KEY_PRIVATE_154       0x8000139AUL
#define HDI_EV_IR_KEY_PRIVATE_155       0x8000139BUL
#define HDI_EV_IR_KEY_PRIVATE_156       0x8000139CUL
#define HDI_EV_IR_KEY_PRIVATE_157       0x8000139DUL
#define HDI_EV_IR_KEY_PRIVATE_158       0x8000139EUL
#define HDI_EV_IR_KEY_PRIVATE_159       0x8000139FUL

#define HDI_EV_IR_KEY_PRIVATE_160       0x800013A0UL
#define HDI_EV_IR_KEY_PRIVATE_161       0x800013A1UL
#define HDI_EV_IR_KEY_PRIVATE_162       0x800013A2UL
#define HDI_EV_IR_KEY_PRIVATE_163       0x800013A3UL
#define HDI_EV_IR_KEY_PRIVATE_164       0x800013A4UL
#define HDI_EV_IR_KEY_PRIVATE_165       0x800013A5UL
#define HDI_EV_IR_KEY_PRIVATE_166       0x800013A6UL
#define HDI_EV_IR_KEY_PRIVATE_167       0x800013A7UL
#define HDI_EV_IR_KEY_PRIVATE_168       0x800013A8UL
#define HDI_EV_IR_KEY_PRIVATE_169       0x800013A9UL
#define HDI_EV_IR_KEY_PRIVATE_170       0x800013AAUL
#define HDI_EV_IR_KEY_PRIVATE_171       0x800013ABUL
#define HDI_EV_IR_KEY_PRIVATE_172       0x800013ACUL
#define HDI_EV_IR_KEY_PRIVATE_173       0x800013ADUL
#define HDI_EV_IR_KEY_PRIVATE_174       0x800013AEUL
#define HDI_EV_IR_KEY_PRIVATE_175       0x800013AFUL

#define HDI_EV_IR_KEY_PRIVATE_176       0x800013B0UL
#define HDI_EV_IR_KEY_PRIVATE_177       0x800013B1UL
#define HDI_EV_IR_KEY_PRIVATE_178       0x800013B2UL
#define HDI_EV_IR_KEY_PRIVATE_179       0x800013B3UL
#define HDI_EV_IR_KEY_PRIVATE_180       0x800013B4UL
#define HDI_EV_IR_KEY_PRIVATE_181       0x800013B5UL
#define HDI_EV_IR_KEY_PRIVATE_182       0x800013B6UL
#define HDI_EV_IR_KEY_PRIVATE_183       0x800013B7UL
#define HDI_EV_IR_KEY_PRIVATE_184       0x800013B8UL
#define HDI_EV_IR_KEY_PRIVATE_185       0x800013B9UL
#define HDI_EV_IR_KEY_PRIVATE_186       0x800013BAUL
#define HDI_EV_IR_KEY_PRIVATE_187       0x800013BBUL
#define HDI_EV_IR_KEY_PRIVATE_188       0x800013BCUL
#define HDI_EV_IR_KEY_PRIVATE_189       0x800013BDUL
#define HDI_EV_IR_KEY_PRIVATE_190       0x800013BEUL
#define HDI_EV_IR_KEY_PRIVATE_191       0x800013BFUL

#define HDI_EV_IR_KEY_PRIVATE_192       0x800013C0UL
#define HDI_EV_IR_KEY_PRIVATE_193       0x800013C1UL
#define HDI_EV_IR_KEY_PRIVATE_194       0x800013C2UL
#define HDI_EV_IR_KEY_PRIVATE_195       0x800013C3UL
#define HDI_EV_IR_KEY_PRIVATE_196       0x800013C4UL
#define HDI_EV_IR_KEY_PRIVATE_197       0x800013C5UL
#define HDI_EV_IR_KEY_PRIVATE_198       0x800013C6UL
#define HDI_EV_IR_KEY_PRIVATE_199       0x800013C7UL
#define HDI_EV_IR_KEY_PRIVATE_200       0x800013C8UL
#define HDI_EV_IR_KEY_PRIVATE_201       0x800013C9UL
#define HDI_EV_IR_KEY_PRIVATE_202       0x800013CAUL
#define HDI_EV_IR_KEY_PRIVATE_203       0x800013CBUL
#define HDI_EV_IR_KEY_PRIVATE_204       0x800013CCUL
#define HDI_EV_IR_KEY_PRIVATE_205       0x800013CDUL
#define HDI_EV_IR_KEY_PRIVATE_206       0x800013CEUL
#define HDI_EV_IR_KEY_PRIVATE_207       0x800013CFUL

#define HDI_EV_IR_KEY_PRIVATE_208       0x800013D0UL
#define HDI_EV_IR_KEY_PRIVATE_209       0x800013D1UL
#define HDI_EV_IR_KEY_PRIVATE_210       0x800013D2UL
#define HDI_EV_IR_KEY_PRIVATE_211       0x800013D3UL
#define HDI_EV_IR_KEY_PRIVATE_212       0x800013D4UL
#define HDI_EV_IR_KEY_PRIVATE_213       0x800013D5UL
#define HDI_EV_IR_KEY_PRIVATE_214       0x800013D6UL
#define HDI_EV_IR_KEY_PRIVATE_215       0x800013D7UL
#define HDI_EV_IR_KEY_PRIVATE_216       0x800013D8UL
#define HDI_EV_IR_KEY_PRIVATE_217       0x800013D9UL
#define HDI_EV_IR_KEY_PRIVATE_218       0x800013DAUL
#define HDI_EV_IR_KEY_PRIVATE_219       0x800013DBUL
#define HDI_EV_IR_KEY_PRIVATE_220       0x800013DCUL
#define HDI_EV_IR_KEY_PRIVATE_221       0x800013DDUL
#define HDI_EV_IR_KEY_PRIVATE_222       0x800013DEUL
#define HDI_EV_IR_KEY_PRIVATE_223       0x800013DFUL

#define HDI_EV_IR_KEY_PRIVATE_224       0x800013E0UL
#define HDI_EV_IR_KEY_PRIVATE_225       0x800013E1UL
#define HDI_EV_IR_KEY_PRIVATE_226       0x800013E2UL
#define HDI_EV_IR_KEY_PRIVATE_227       0x800013E3UL
#define HDI_EV_IR_KEY_PRIVATE_228       0x800013E4UL
#define HDI_EV_IR_KEY_PRIVATE_229       0x800013E5UL
#define HDI_EV_IR_KEY_PRIVATE_230       0x800013E6UL
#define HDI_EV_IR_KEY_PRIVATE_231       0x800013E7UL
#define HDI_EV_IR_KEY_PRIVATE_232       0x800013E8UL
#define HDI_EV_IR_KEY_PRIVATE_233       0x800013E9UL
#define HDI_EV_IR_KEY_PRIVATE_234       0x800013EAUL
#define HDI_EV_IR_KEY_PRIVATE_235       0x800013EBUL
#define HDI_EV_IR_KEY_PRIVATE_236       0x800013ECUL
#define HDI_EV_IR_KEY_PRIVATE_237       0x800013EDUL
#define HDI_EV_IR_KEY_PRIVATE_238       0x800013EEUL
#define HDI_EV_IR_KEY_PRIVATE_239       0x800013EFUL

#define HDI_EV_IR_KEY_PRIVATE_240       0x800013F0UL
#define HDI_EV_IR_KEY_PRIVATE_241       0x800013F1UL
#define HDI_EV_IR_KEY_PRIVATE_242       0x800013F2UL
#define HDI_EV_IR_KEY_PRIVATE_243       0x800013F3UL
#define HDI_EV_IR_KEY_PRIVATE_244       0x800013F4UL
#define HDI_EV_IR_KEY_PRIVATE_245       0x800013F5UL
#define HDI_EV_IR_KEY_PRIVATE_246       0x800013F6UL
#define HDI_EV_IR_KEY_PRIVATE_247       0x800013F7UL
#define HDI_EV_IR_KEY_PRIVATE_248       0x800013F8UL
#define HDI_EV_IR_KEY_PRIVATE_249       0x800013F9UL
#define HDI_EV_IR_KEY_PRIVATE_250       0x800013FAUL
#define HDI_EV_IR_KEY_PRIVATE_251       0x800013FBUL
#define HDI_EV_IR_KEY_PRIVATE_252       0x800013FCUL
#define HDI_EV_IR_KEY_PRIVATE_257       0x800013FDUL
#define HDI_EV_IR_KEY_PRIVATE_258       0x800013FEUL
#define HDI_EV_IR_KEY_PRIVATE_255       0x800013FFUL

/* front panel user defined key press events */

#define HDI_EV_FP_KEY_PRIVATE_000       0x80001400UL
#define HDI_EV_FP_KEY_PRIVATE_001       0x80001401UL
#define HDI_EV_FP_KEY_PRIVATE_002       0x80001402UL
#define HDI_EV_FP_KEY_PRIVATE_003       0x80001403UL
#define HDI_EV_FP_KEY_PRIVATE_004       0x80001404UL
#define HDI_EV_FP_KEY_PRIVATE_005       0x80001405UL
#define HDI_EV_FP_KEY_PRIVATE_006       0x80001406UL
#define HDI_EV_FP_KEY_PRIVATE_007       0x80001407UL
#define HDI_EV_FP_KEY_PRIVATE_008       0x80001408UL 
#define HDI_EV_FP_KEY_PRIVATE_009       0x80001409UL

#define HDI_EV_FP_KEY_PRIVATE_010       0x8000140AUL
#define HDI_EV_FP_KEY_PRIVATE_011       0x8000140BUL
#define HDI_EV_FP_KEY_PRIVATE_012       0x8000140CUL
#define HDI_EV_FP_KEY_PRIVATE_013       0x8000140DUL
#define HDI_EV_FP_KEY_PRIVATE_014       0x8000140EUL
#define HDI_EV_FP_KEY_PRIVATE_015       0x8000140FUL
#define HDI_EV_FP_KEY_PRIVATE_016       0x80001410UL
#define HDI_EV_FP_KEY_PRIVATE_017       0x80001411UL
#define HDI_EV_FP_KEY_PRIVATE_018       0x80001412UL
#define HDI_EV_FP_KEY_PRIVATE_019       0x80001413UL

#define HDI_EV_FP_KEY_PRIVATE_020       0x80001414UL
#define HDI_EV_FP_KEY_PRIVATE_021       0x80001415UL
#define HDI_EV_FP_KEY_PRIVATE_022       0x80001416UL
#define HDI_EV_FP_KEY_PRIVATE_023       0x80001417UL
#define HDI_EV_FP_KEY_PRIVATE_024       0x80001418UL
#define HDI_EV_FP_KEY_PRIVATE_025       0x80001419UL
#define HDI_EV_FP_KEY_PRIVATE_026       0x8000141AUL
#define HDI_EV_FP_KEY_PRIVATE_027       0x8000141BUL
#define HDI_EV_FP_KEY_PRIVATE_028       0x8000141CUL
#define HDI_EV_FP_KEY_PRIVATE_029       0x8000141DUL

#define HDI_EV_FP_KEY_PRIVATE_030       0x8000141EUL
#define HDI_EV_FP_KEY_PRIVATE_031       0x8000141FUL
#define HDI_EV_FP_KEY_PRIVATE_032       0x80001420UL
#define HDI_EV_FP_KEY_PRIVATE_033       0x80001421UL
#define HDI_EV_FP_KEY_PRIVATE_034       0x80001422UL
#define HDI_EV_FP_KEY_PRIVATE_035       0x80001423UL
#define HDI_EV_FP_KEY_PRIVATE_036       0x80001424UL
#define HDI_EV_FP_KEY_PRIVATE_037       0x80001425UL
#define HDI_EV_FP_KEY_PRIVATE_038       0x80001426UL
#define HDI_EV_FP_KEY_PRIVATE_039       0x80001427UL

#define HDI_EV_FP_KEY_PRIVATE_040       0x80001428UL
#define HDI_EV_FP_KEY_PRIVATE_041       0x80001429UL
#define HDI_EV_FP_KEY_PRIVATE_042       0x8000142AUL
#define HDI_EV_FP_KEY_PRIVATE_043       0x8000142BUL
#define HDI_EV_FP_KEY_PRIVATE_044       0x8000142CUL
#define HDI_EV_FP_KEY_PRIVATE_045       0x8000142DUL
#define HDI_EV_FP_KEY_PRIVATE_046       0x8000142EUL
#define HDI_EV_FP_KEY_PRIVATE_047       0x8000142FUL
#define HDI_EV_FP_KEY_PRIVATE_048       0x80001430UL
#define HDI_EV_FP_KEY_PRIVATE_049       0x80001431UL

#define HDI_EV_FP_KEY_PRIVATE_050       0x80001432UL
#define HDI_EV_FP_KEY_PRIVATE_051       0x80001433UL
#define HDI_EV_FP_KEY_PRIVATE_052       0x80001434UL
#define HDI_EV_FP_KEY_PRIVATE_053       0x80001435UL
#define HDI_EV_FP_KEY_PRIVATE_054       0x80001436UL
#define HDI_EV_FP_KEY_PRIVATE_055       0x80001437UL
#define HDI_EV_FP_KEY_PRIVATE_056       0x80001438UL
#define HDI_EV_FP_KEY_PRIVATE_057       0x80001439UL
#define HDI_EV_FP_KEY_PRIVATE_058       0x8000143AUL
#define HDI_EV_FP_KEY_PRIVATE_059       0x8000143BUL

#define HDI_EV_FP_KEY_PRIVATE_060       0x8000143CUL
#define HDI_EV_FP_KEY_PRIVATE_061       0x8000143DUL
#define HDI_EV_FP_KEY_PRIVATE_062       0x8000143EUL
#define HDI_EV_FP_KEY_PRIVATE_063       0x8000143FUL
#define HDI_EV_FP_KEY_PRIVATE_064       0x80001440UL
#define HDI_EV_FP_KEY_PRIVATE_065       0x80001441UL
#define HDI_EV_FP_KEY_PRIVATE_066       0x80001442UL
#define HDI_EV_FP_KEY_PRIVATE_067       0x80001443UL
#define HDI_EV_FP_KEY_PRIVATE_068       0x80001444UL
#define HDI_EV_FP_KEY_PRIVATE_069       0x80001445UL

#define HDI_EV_FP_KEY_PRIVATE_070       0x80001446UL
#define HDI_EV_FP_KEY_PRIVATE_071       0x80001447UL
#define HDI_EV_FP_KEY_PRIVATE_072       0x80001448UL
#define HDI_EV_FP_KEY_PRIVATE_073       0x80001449UL
#define HDI_EV_FP_KEY_PRIVATE_074       0x8000144AUL
#define HDI_EV_FP_KEY_PRIVATE_075       0x8000144BUL
#define HDI_EV_FP_KEY_PRIVATE_076       0x8000144CUL
#define HDI_EV_FP_KEY_PRIVATE_077       0x8000144DUL
#define HDI_EV_FP_KEY_PRIVATE_078       0x8000144EUL
#define HDI_EV_FP_KEY_PRIVATE_079       0x8000144FUL

#define HDI_EV_FP_KEY_PRIVATE_080       0x80001450UL
#define HDI_EV_FP_KEY_PRIVATE_081       0x80001451UL
#define HDI_EV_FP_KEY_PRIVATE_082       0x80001452UL
#define HDI_EV_FP_KEY_PRIVATE_083       0x80001453UL
#define HDI_EV_FP_KEY_PRIVATE_084       0x80001454UL
#define HDI_EV_FP_KEY_PRIVATE_085       0x80001455UL
#define HDI_EV_FP_KEY_PRIVATE_086       0x80001456UL
#define HDI_EV_FP_KEY_PRIVATE_087       0x80001457UL
#define HDI_EV_FP_KEY_PRIVATE_088       0x80001458UL
#define HDI_EV_FP_KEY_PRIVATE_089       0x80001459UL

#define HDI_EV_FP_KEY_PRIVATE_090       0x8000145AUL
#define HDI_EV_FP_KEY_PRIVATE_091       0x8000145BUL
#define HDI_EV_FP_KEY_PRIVATE_092       0x8000145CUL
#define HDI_EV_FP_KEY_PRIVATE_093       0x8000145DUL
#define HDI_EV_FP_KEY_PRIVATE_094       0x8000145EUL
#define HDI_EV_FP_KEY_PRIVATE_095       0x8000145FUL
#define HDI_EV_FP_KEY_PRIVATE_096       0x80001460UL
#define HDI_EV_FP_KEY_PRIVATE_097       0x80001461UL
#define HDI_EV_FP_KEY_PRIVATE_098       0x80001462UL
#define HDI_EV_FP_KEY_PRIVATE_099       0x80001463UL

#define HDI_EV_FP_KEY_PRIVATE_100       0x80001464UL
#define HDI_EV_FP_KEY_PRIVATE_101       0x80001465UL
#define HDI_EV_FP_KEY_PRIVATE_102       0x80001466UL
#define HDI_EV_FP_KEY_PRIVATE_103       0x80001467UL
#define HDI_EV_FP_KEY_PRIVATE_104       0x80001468UL
#define HDI_EV_FP_KEY_PRIVATE_105       0x80001469UL
#define HDI_EV_FP_KEY_PRIVATE_106       0x8000146AUL
#define HDI_EV_FP_KEY_PRIVATE_107       0x8000146BUL
#define HDI_EV_FP_KEY_PRIVATE_108       0x8000146CUL
#define HDI_EV_FP_KEY_PRIVATE_109       0x8000146DUL

#define HDI_EV_FP_KEY_PRIVATE_110       0x8000146EUL
#define HDI_EV_FP_KEY_PRIVATE_111       0x8000146FUL
#define HDI_EV_FP_KEY_PRIVATE_112       0x80001470UL
#define HDI_EV_FP_KEY_PRIVATE_113       0x80001471UL
#define HDI_EV_FP_KEY_PRIVATE_114       0x80001472UL
#define HDI_EV_FP_KEY_PRIVATE_115       0x80001473UL
#define HDI_EV_FP_KEY_PRIVATE_116       0x80001474UL
#define HDI_EV_FP_KEY_PRIVATE_117       0x80001475UL
#define HDI_EV_FP_KEY_PRIVATE_118       0x80001476UL
#define HDI_EV_FP_KEY_PRIVATE_119       0x80001477UL

#define HDI_EV_FP_KEY_PRIVATE_120       0x80001478UL
#define HDI_EV_FP_KEY_PRIVATE_121       0x80001479UL
#define HDI_EV_FP_KEY_PRIVATE_122       0x8000147AUL
#define HDI_EV_FP_KEY_PRIVATE_123       0x8000147BUL
#define HDI_EV_FP_KEY_PRIVATE_124       0x8000147CUL
#define HDI_EV_FP_KEY_PRIVATE_125       0x8000147DUL
#define HDI_EV_FP_KEY_PRIVATE_126       0x8000147EUL
#define HDI_EV_FP_KEY_PRIVATE_127       0x8000147FUL
#define HDI_EV_FP_KEY_PRIVATE_128       0x80001480UL
#define HDI_EV_FP_KEY_PRIVATE_129       0x80001481UL 

#define HDI_EV_FP_KEY_PRIVATE_130       0x80001482UL
#define HDI_EV_FP_KEY_PRIVATE_131       0x80001483UL
#define HDI_EV_FP_KEY_PRIVATE_132       0x80001484UL
#define HDI_EV_FP_KEY_PRIVATE_133       0x80001485UL
#define HDI_EV_FP_KEY_PRIVATE_134       0x80001486UL
#define HDI_EV_FP_KEY_PRIVATE_135       0x80001487UL
#define HDI_EV_FP_KEY_PRIVATE_136       0x80001488UL
#define HDI_EV_FP_KEY_PRIVATE_137       0x80001489UL
#define HDI_EV_FP_KEY_PRIVATE_138       0x8000148AUL
#define HDI_EV_FP_KEY_PRIVATE_139       0x8000148BUL

#define HDI_EV_FP_KEY_PRIVATE_140       0x8000148CUL
#define HDI_EV_FP_KEY_PRIVATE_141       0x8000148DUL
#define HDI_EV_FP_KEY_PRIVATE_142       0x8000148EUL
#define HDI_EV_FP_KEY_PRIVATE_143       0x8000148FUL
#define HDI_EV_FP_KEY_PRIVATE_144       0x80001490UL
#define HDI_EV_FP_KEY_PRIVATE_145       0x80001491UL
#define HDI_EV_FP_KEY_PRIVATE_146       0x80001492UL
#define HDI_EV_FP_KEY_PRIVATE_147       0x80001493UL
#define HDI_EV_FP_KEY_PRIVATE_148       0x80001494UL
#define HDI_EV_FP_KEY_PRIVATE_149       0x80001495UL
                        
#define HDI_EV_FP_KEY_PRIVATE_150       0x80001496UL
#define HDI_EV_FP_KEY_PRIVATE_151       0x80001497UL
#define HDI_EV_FP_KEY_PRIVATE_152       0x80001498UL
#define HDI_EV_FP_KEY_PRIVATE_153       0x80001499UL
#define HDI_EV_FP_KEY_PRIVATE_154       0x8000149AUL
#define HDI_EV_FP_KEY_PRIVATE_155       0x8000149BUL
#define HDI_EV_FP_KEY_PRIVATE_156       0x8000149CUL
#define HDI_EV_FP_KEY_PRIVATE_157       0x8000149DUL
#define HDI_EV_FP_KEY_PRIVATE_158       0x8000149EUL
#define HDI_EV_FP_KEY_PRIVATE_159       0x8000149FUL

#define HDI_EV_FP_KEY_PRIVATE_160       0x800014A0UL
#define HDI_EV_FP_KEY_PRIVATE_161       0x800014A1UL
#define HDI_EV_FP_KEY_PRIVATE_162       0x800014A2UL
#define HDI_EV_FP_KEY_PRIVATE_163       0x800014A3UL
#define HDI_EV_FP_KEY_PRIVATE_164       0x800014A4UL
#define HDI_EV_FP_KEY_PRIVATE_165       0x800014A5UL
#define HDI_EV_FP_KEY_PRIVATE_166       0x800014A6UL
#define HDI_EV_FP_KEY_PRIVATE_167       0x800014A7UL
#define HDI_EV_FP_KEY_PRIVATE_168       0x800014A8UL
#define HDI_EV_FP_KEY_PRIVATE_169       0x800014A9UL

#define HDI_EV_FP_KEY_PRIVATE_170       0x800014AAUL
#define HDI_EV_FP_KEY_PRIVATE_171       0x800014ABUL
#define HDI_EV_FP_KEY_PRIVATE_172       0x800014ACUL
#define HDI_EV_FP_KEY_PRIVATE_173       0x800014ADUL
#define HDI_EV_FP_KEY_PRIVATE_174       0x800014AEUL
#define HDI_EV_FP_KEY_PRIVATE_175       0x800014AFUL
#define HDI_EV_FP_KEY_PRIVATE_176       0x800014B0UL
#define HDI_EV_FP_KEY_PRIVATE_177       0x800014B1UL
#define HDI_EV_FP_KEY_PRIVATE_178       0x800014B2UL
#define HDI_EV_FP_KEY_PRIVATE_179       0x800014B3UL
                        
#define HDI_EV_FP_KEY_PRIVATE_180       0x800014B4UL
#define HDI_EV_FP_KEY_PRIVATE_181       0x800014B5UL
#define HDI_EV_FP_KEY_PRIVATE_182       0x800014B6UL
#define HDI_EV_FP_KEY_PRIVATE_183       0x800014B7UL
#define HDI_EV_FP_KEY_PRIVATE_184       0x800014B8UL
#define HDI_EV_FP_KEY_PRIVATE_185       0x800014B9UL
#define HDI_EV_FP_KEY_PRIVATE_186       0x800014BAUL
#define HDI_EV_FP_KEY_PRIVATE_187       0x800014BBUL
#define HDI_EV_FP_KEY_PRIVATE_188       0x800014BCUL
#define HDI_EV_FP_KEY_PRIVATE_189       0x800014BDUL

#define HDI_EV_FP_KEY_PRIVATE_190       0x800014BEUL
#define HDI_EV_FP_KEY_PRIVATE_191       0x800014BFUL
#define HDI_EV_FP_KEY_PRIVATE_192       0x800014C0UL
#define HDI_EV_FP_KEY_PRIVATE_193       0x800014C1UL
#define HDI_EV_FP_KEY_PRIVATE_194       0x800014C2UL
#define HDI_EV_FP_KEY_PRIVATE_195       0x800014C3UL
#define HDI_EV_FP_KEY_PRIVATE_196       0x800014C4UL
#define HDI_EV_FP_KEY_PRIVATE_197       0x800014C5UL
#define HDI_EV_FP_KEY_PRIVATE_198       0x800014C6UL
#define HDI_EV_FP_KEY_PRIVATE_199       0x800014C7UL

#define HDI_EV_FP_KEY_PRIVATE_200       0x800014C8UL
#define HDI_EV_FP_KEY_PRIVATE_201       0x800014C9UL
#define HDI_EV_FP_KEY_PRIVATE_202       0x800014CAUL
#define HDI_EV_FP_KEY_PRIVATE_203       0x800014CBUL
#define HDI_EV_FP_KEY_PRIVATE_204       0x800014CCUL
#define HDI_EV_FP_KEY_PRIVATE_205       0x800014CDUL
#define HDI_EV_FP_KEY_PRIVATE_206       0x800014CEUL
#define HDI_EV_FP_KEY_PRIVATE_207       0x800014CFUL
#define HDI_EV_FP_KEY_PRIVATE_208       0x800014D0UL
#define HDI_EV_FP_KEY_PRIVATE_209       0x800014D1UL

#define HDI_EV_FP_KEY_PRIVATE_210       0x800014D2UL
#define HDI_EV_FP_KEY_PRIVATE_211       0x800014D3UL
#define HDI_EV_FP_KEY_PRIVATE_212       0x800014D4UL
#define HDI_EV_FP_KEY_PRIVATE_213       0x800014D5UL
#define HDI_EV_FP_KEY_PRIVATE_214       0x800014D6UL
#define HDI_EV_FP_KEY_PRIVATE_215       0x800014D7UL
#define HDI_EV_FP_KEY_PRIVATE_216       0x800014D8UL
#define HDI_EV_FP_KEY_PRIVATE_217       0x800014D9UL
#define HDI_EV_FP_KEY_PRIVATE_218       0x800014DAUL
#define HDI_EV_FP_KEY_PRIVATE_219       0x800014DBUL

#define HDI_EV_FP_KEY_PRIVATE_220       0x800014DCUL
#define HDI_EV_FP_KEY_PRIVATE_221       0x800014DDUL
#define HDI_EV_FP_KEY_PRIVATE_222       0x800014DEUL
#define HDI_EV_FP_KEY_PRIVATE_223       0x800014DFUL
#define HDI_EV_FP_KEY_PRIVATE_224       0x800014E0UL
#define HDI_EV_FP_KEY_PRIVATE_225       0x800014E1UL
#define HDI_EV_FP_KEY_PRIVATE_226       0x800014E2UL
#define HDI_EV_FP_KEY_PRIVATE_227       0x800014E3UL
#define HDI_EV_FP_KEY_PRIVATE_228       0x800014E4UL
#define HDI_EV_FP_KEY_PRIVATE_229       0x800014E5UL 

#define HDI_EV_FP_KEY_PRIVATE_230       0x800014E6UL
#define HDI_EV_FP_KEY_PRIVATE_231       0x800014E7UL
#define HDI_EV_FP_KEY_PRIVATE_232       0x800014E8UL
#define HDI_EV_FP_KEY_PRIVATE_233       0x800014E9UL
#define HDI_EV_FP_KEY_PRIVATE_234       0x800014EAUL
#define HDI_EV_FP_KEY_PRIVATE_235       0x800014EBUL
#define HDI_EV_FP_KEY_PRIVATE_236       0x800014ECUL
#define HDI_EV_FP_KEY_PRIVATE_237       0x800014EDUL
#define HDI_EV_FP_KEY_PRIVATE_238       0x800014EEUL
#define HDI_EV_FP_KEY_PRIVATE_239       0x800014EFUL

#define HDI_EV_FP_KEY_PRIVATE_240       0x800014F0UL
#define HDI_EV_FP_KEY_PRIVATE_241       0x800014F1UL
#define HDI_EV_FP_KEY_PRIVATE_242       0x800014F2UL
#define HDI_EV_FP_KEY_PRIVATE_243       0x800014F3UL
#define HDI_EV_FP_KEY_PRIVATE_244       0x800014F4UL
#define HDI_EV_FP_KEY_PRIVATE_245       0x800014F5UL
#define HDI_EV_FP_KEY_PRIVATE_246       0x800014F6UL
#define HDI_EV_FP_KEY_PRIVATE_247       0x800014F7UL
#define HDI_EV_FP_KEY_PRIVATE_248       0x800014F8UL
#define HDI_EV_FP_KEY_PRIVATE_249       0x800014F9UL

#define HDI_EV_FP_KEY_PRIVATE_250       0x800014FAUL
#define HDI_EV_FP_KEY_PRIVATE_251       0x800014FBUL
#define HDI_EV_FP_KEY_PRIVATE_252       0x800014FCUL
#define HDI_EV_FP_KEY_PRIVATE_253       0x800014FDUL
#define HDI_EV_FP_KEY_PRIVATE_254       0x800014FEUL
#define HDI_EV_FP_KEY_PRIVATE_255       0x800014FFUL

/* fixed IR keyboard events */

#define HDI_EV_IR_KEYBOARD_KEY_ESCAPE       0x80001600UL
#define HDI_EV_IR_KEYBOARD_KEY_DELETE       0x80001601UL
#define HDI_EV_IR_KEYBOARD_KEY_BACKSPACE    0x80001602UL
#define HDI_EV_IR_KEYBOARD_KEY_ENTER        0x80001603UL
#define HDI_EV_IR_KEYBOARD_KEY_CAPS         0x80001604UL
#define HDI_EV_IR_KEYBOARD_KEY_SPACE        0x80001605UL
#define HDI_EV_IR_KEYBOARD_KEY_UP           0x80001606UL       
#define HDI_EV_IR_KEYBOARD_KEY_DOWN         0x80001607UL
#define HDI_EV_IR_KEYBOARD_KEY_LEFT         0x80001608UL
#define HDI_EV_IR_KEYBOARD_KEY_RIGHT        0x80001609UL

/* fixed IR keyboard events */

#define HDI_EV_IR_KEYBOARD_KEY_001          0x80001701UL
#define HDI_EV_IR_KEYBOARD_KEY_002          0x80001702UL
#define HDI_EV_IR_KEYBOARD_KEY_003          0x80001703UL
#define HDI_EV_IR_KEYBOARD_KEY_004          0x80001704UL
#define HDI_EV_IR_KEYBOARD_KEY_005          0x80001705UL
#define HDI_EV_IR_KEYBOARD_KEY_006          0x80001706UL
#define HDI_EV_IR_KEYBOARD_KEY_007          0x80001707UL
#define HDI_EV_IR_KEYBOARD_KEY_008          0x80001708UL
#define HDI_EV_IR_KEYBOARD_KEY_009          0x80001709UL
#define HDI_EV_IR_KEYBOARD_KEY_010          0x8000170AUL
#define HDI_EV_IR_KEYBOARD_KEY_011          0x8000170bUL
#define HDI_EV_IR_KEYBOARD_KEY_012          0x8000170cUL
#define HDI_EV_IR_KEYBOARD_KEY_013          0x8000170dUL
#define HDI_EV_IR_KEYBOARD_KEY_014          0x8000170eUL
#define HDI_EV_IR_KEYBOARD_KEY_015          0x8000170fUL


#define HDI_EV_IR_KEYBOARD_KEY_016          0x80001710UL
#define HDI_EV_IR_KEYBOARD_KEY_017          0x80001711UL
#define HDI_EV_IR_KEYBOARD_KEY_018          0x80001712UL
#define HDI_EV_IR_KEYBOARD_KEY_019          0x80001713UL
#define HDI_EV_IR_KEYBOARD_KEY_020          0x80001714UL
#define HDI_EV_IR_KEYBOARD_KEY_021          0x80001715UL
#define HDI_EV_IR_KEYBOARD_KEY_022          0x80001716UL
#define HDI_EV_IR_KEYBOARD_KEY_023          0x80001717UL
#define HDI_EV_IR_KEYBOARD_KEY_024          0x80001718UL
#define HDI_EV_IR_KEYBOARD_KEY_025          0x80001719UL
#define HDI_EV_IR_KEYBOARD_KEY_026          0x8000171aUL
#define HDI_EV_IR_KEYBOARD_KEY_027          0x8000171bUL
#define HDI_EV_IR_KEYBOARD_KEY_028          0x8000171cUL
#define HDI_EV_IR_KEYBOARD_KEY_029          0x8000171dUL
#define HDI_EV_IR_KEYBOARD_KEY_030          0x8000171eUL
#define HDI_EV_IR_KEYBOARD_KEY_031          0x8000171fUL


#define HDI_EV_IR_KEYBOARD_KEY_032          0x80001720UL
#define HDI_EV_IR_KEYBOARD_KEY_033          0x80001721UL
#define HDI_EV_IR_KEYBOARD_KEY_034          0x80001722UL
#define HDI_EV_IR_KEYBOARD_KEY_035          0x80001723UL
#define HDI_EV_IR_KEYBOARD_KEY_036          0x80001724UL
#define HDI_EV_IR_KEYBOARD_KEY_037          0x80001725UL
#define HDI_EV_IR_KEYBOARD_KEY_038          0x80001726UL
#define HDI_EV_IR_KEYBOARD_KEY_039          0x80001727UL
#define HDI_EV_IR_KEYBOARD_KEY_040          0x80001728UL
#define HDI_EV_IR_KEYBOARD_KEY_041          0x80001729UL
#define HDI_EV_IR_KEYBOARD_KEY_042          0x8000172aUL
#define HDI_EV_IR_KEYBOARD_KEY_043          0x8000172bUL
#define HDI_EV_IR_KEYBOARD_KEY_044          0x8000172cUL
#define HDI_EV_IR_KEYBOARD_KEY_045          0x8000172dUL
#define HDI_EV_IR_KEYBOARD_KEY_046          0x8000172euL
#define HDI_EV_IR_KEYBOARD_KEY_047          0x8000172fUL
#define HDI_EV_IR_KEYBOARD_KEY_048          0x80001730UL

#define HDI_EV_IR_KEYBOARD_KEY_049          0x80001731UL
#define HDI_EV_IR_KEYBOARD_KEY_050          0x80001732UL
#define HDI_EV_IR_KEYBOARD_KEY_051          0x80001733UL
#define HDI_EV_IR_KEYBOARD_KEY_052          0x80001734UL
#define HDI_EV_IR_KEYBOARD_KEY_053          0x80001735UL
#define HDI_EV_IR_KEYBOARD_KEY_054          0x80001736UL
#define HDI_EV_IR_KEYBOARD_KEY_055          0x80001737UL
#define HDI_EV_IR_KEYBOARD_KEY_056          0x80001738UL
#define HDI_EV_IR_KEYBOARD_KEY_057          0x80001739UL
#define HDI_EV_IR_KEYBOARD_KEY_058          0x8000173AUL
#define HDI_EV_IR_KEYBOARD_KEY_059          0x8000173BUL
#define HDI_EV_IR_KEYBOARD_KEY_060          0x8000173CUL
#define HDI_EV_IR_KEYBOARD_KEY_061          0x8000173DUL
#define HDI_EV_IR_KEYBOARD_KEY_062          0x8000173eUL
#define HDI_EV_IR_KEYBOARD_KEY_063          0x8000173FUL

#define HDI_EV_IR_KEYBOARD_KEY_064          0x80001740UL
#define HDI_EV_IR_KEYBOARD_KEY_065          0x80001741UL
#define HDI_EV_IR_KEYBOARD_KEY_066          0x80001742UL
#define HDI_EV_IR_KEYBOARD_KEY_067          0x80001743UL
#define HDI_EV_IR_KEYBOARD_KEY_068          0x80001744UL
#define HDI_EV_IR_KEYBOARD_KEY_069          0x80001745UL
#define HDI_EV_IR_KEYBOARD_KEY_070          0x80001746UL
#define HDI_EV_IR_KEYBOARD_KEY_071          0x80001747UL
#define HDI_EV_IR_KEYBOARD_KEY_072          0x80001748UL
#define HDI_EV_IR_KEYBOARD_KEY_073          0x80001749UL
#define HDI_EV_IR_KEYBOARD_KEY_074          0x8000174AUL
#define HDI_EV_IR_KEYBOARD_KEY_075          0x8000174BUL
#define HDI_EV_IR_KEYBOARD_KEY_076          0x8000174CUL
#define HDI_EV_IR_KEYBOARD_KEY_077          0x8000174DUL
#define HDI_EV_IR_KEYBOARD_KEY_078          0x8000174EUL
#define HDI_EV_IR_KEYBOARD_KEY_079          0x8000174FUL

#define HDI_EV_IR_KEYBOARD_KEY_080          0x80001750UL
#define HDI_EV_IR_KEYBOARD_KEY_081          0x80001751UL
#define HDI_EV_IR_KEYBOARD_KEY_082          0x80001752UL
#define HDI_EV_IR_KEYBOARD_KEY_083          0x80001753UL
#define HDI_EV_IR_KEYBOARD_KEY_084          0x80001754UL
#define HDI_EV_IR_KEYBOARD_KEY_085          0x80001755UL
#define HDI_EV_IR_KEYBOARD_KEY_086          0x80001756UL
#define HDI_EV_IR_KEYBOARD_KEY_087          0x80001757UL
#define HDI_EV_IR_KEYBOARD_KEY_088          0x80001758UL
#define HDI_EV_IR_KEYBOARD_KEY_089          0x80001759UL
#define HDI_EV_IR_KEYBOARD_KEY_090          0x8000175AUL
#define HDI_EV_IR_KEYBOARD_KEY_091          0x8000175BUL
#define HDI_EV_IR_KEYBOARD_KEY_092          0x8000175CUL
#define HDI_EV_IR_KEYBOARD_KEY_093          0x8000175DUL
#define HDI_EV_IR_KEYBOARD_KEY_094          0x8000175EUL
#define HDI_EV_IR_KEYBOARD_KEY_095          0x8000175FUL

#define HDI_EV_IR_KEYBOARD_KEY_096          0x80001760UL
#define HDI_EV_IR_KEYBOARD_KEY_097          0x80001761UL
#define HDI_EV_IR_KEYBOARD_KEY_098          0x80001762UL
#define HDI_EV_IR_KEYBOARD_KEY_099          0x80001763UL
#define HDI_EV_IR_KEYBOARD_KEY_100          0x80001764UL
#define HDI_EV_IR_KEYBOARD_KEY_101          0x80001765UL
#define HDI_EV_IR_KEYBOARD_KEY_102          0x80001766UL
#define HDI_EV_IR_KEYBOARD_KEY_103          0x80001767UL
#define HDI_EV_IR_KEYBOARD_KEY_104          0x80001768UL
#define HDI_EV_IR_KEYBOARD_KEY_105          0x80001769UL
#define HDI_EV_IR_KEYBOARD_KEY_106          0x8000176AUL
#define HDI_EV_IR_KEYBOARD_KEY_107          0x8000176BUL
#define HDI_EV_IR_KEYBOARD_KEY_108          0x8000176CUL
#define HDI_EV_IR_KEYBOARD_KEY_109          0x8000176DUL
#define HDI_EV_IR_KEYBOARD_KEY_110          0x8000176EUL
#define HDI_EV_IR_KEYBOARD_KEY_111          0x8000176FUL

#define HDI_EV_IR_KEYBOARD_KEY_112          0x80001770UL
#define HDI_EV_IR_KEYBOARD_KEY_113          0x80001771UL
#define HDI_EV_IR_KEYBOARD_KEY_114          0x80001772UL
#define HDI_EV_IR_KEYBOARD_KEY_115          0x80001773UL
#define HDI_EV_IR_KEYBOARD_KEY_116          0x80001774UL
#define HDI_EV_IR_KEYBOARD_KEY_117          0x80001775UL
#define HDI_EV_IR_KEYBOARD_KEY_118          0x80001776UL
#define HDI_EV_IR_KEYBOARD_KEY_119          0x80001777UL
#define HDI_EV_IR_KEYBOARD_KEY_120          0x80001778UL
#define HDI_EV_IR_KEYBOARD_KEY_121          0x80001779UL
#define HDI_EV_IR_KEYBOARD_KEY_122          0x8000177AUL
#define HDI_EV_IR_KEYBOARD_KEY_123          0x8000177BUL
#define HDI_EV_IR_KEYBOARD_KEY_124          0x8000177CUL
#define HDI_EV_IR_KEYBOARD_KEY_125          0x8000177DUL
#define HDI_EV_IR_KEYBOARD_KEY_126          0x8000177EUL
#define HDI_EV_IR_KEYBOARD_KEY_127          0x8000177FUL

#define HDI_EV_IR_KEYBOARD_KEY_128          0x80001780UL
#define HDI_EV_IR_KEYBOARD_KEY_129          0x80001781UL
#define HDI_EV_IR_KEYBOARD_KEY_130          0x80001782UL
#define HDI_EV_IR_KEYBOARD_KEY_131          0x80001783UL
#define HDI_EV_IR_KEYBOARD_KEY_132          0x80001784UL
#define HDI_EV_IR_KEYBOARD_KEY_133          0x80001785UL
#define HDI_EV_IR_KEYBOARD_KEY_134          0x80001786UL
#define HDI_EV_IR_KEYBOARD_KEY_135          0x80001787UL
#define HDI_EV_IR_KEYBOARD_KEY_136          0x80001788UL
#define HDI_EV_IR_KEYBOARD_KEY_137          0x80001789UL
#define HDI_EV_IR_KEYBOARD_KEY_138          0x8000178AUL
#define HDI_EV_IR_KEYBOARD_KEY_139          0x8000178BUL
#define HDI_EV_IR_KEYBOARD_KEY_140          0x8000178CUL
#define HDI_EV_IR_KEYBOARD_KEY_141          0x8000178DUL
#define HDI_EV_IR_KEYBOARD_KEY_142          0x8000178EUL
#define HDI_EV_IR_KEYBOARD_KEY_143          0x8000178FUL

#define HDI_EV_IR_KEYBOARD_KEY_144          0x80001790UL
#define HDI_EV_IR_KEYBOARD_KEY_145          0x80001791UL
#define HDI_EV_IR_KEYBOARD_KEY_146          0x80001792UL
#define HDI_EV_IR_KEYBOARD_KEY_147          0x80001793UL
#define HDI_EV_IR_KEYBOARD_KEY_148          0x80001794UL
#define HDI_EV_IR_KEYBOARD_KEY_149          0x80001795UL
#define HDI_EV_IR_KEYBOARD_KEY_150          0x80001796UL
#define HDI_EV_IR_KEYBOARD_KEY_151          0x80001797UL
#define HDI_EV_IR_KEYBOARD_KEY_152          0x80001798UL
#define HDI_EV_IR_KEYBOARD_KEY_153          0x80001799UL
#define HDI_EV_IR_KEYBOARD_KEY_154          0x8000179AUL
#define HDI_EV_IR_KEYBOARD_KEY_155          0x8000179BUL
#define HDI_EV_IR_KEYBOARD_KEY_156          0x8000179CUL
#define HDI_EV_IR_KEYBOARD_KEY_157          0x8000179DUL
#define HDI_EV_IR_KEYBOARD_KEY_158          0x8000179EUL
#define HDI_EV_IR_KEYBOARD_KEY_159          0x8000179FUL

#define HDI_EV_IR_KEYBOARD_KEY_160          0x800017A0UL
#define HDI_EV_IR_KEYBOARD_KEY_161          0x800017A1UL
#define HDI_EV_IR_KEYBOARD_KEY_162          0x800017A2UL
#define HDI_EV_IR_KEYBOARD_KEY_163          0x800017A3UL
#define HDI_EV_IR_KEYBOARD_KEY_164          0x800017a4UL
#define HDI_EV_IR_KEYBOARD_KEY_165          0x800017A5UL
#define HDI_EV_IR_KEYBOARD_KEY_166          0x800017A6UL
#define HDI_EV_IR_KEYBOARD_KEY_167          0x800017A7UL
#define HDI_EV_IR_KEYBOARD_KEY_168          0x800017A8UL
#define HDI_EV_IR_KEYBOARD_KEY_169          0x800017A9UL
#define HDI_EV_IR_KEYBOARD_KEY_170          0x800017AAUL
#define HDI_EV_IR_KEYBOARD_KEY_171          0x800017ABUL
#define HDI_EV_IR_KEYBOARD_KEY_172          0x800017ACUL
#define HDI_EV_IR_KEYBOARD_KEY_173          0x800017ADUL
#define HDI_EV_IR_KEYBOARD_KEY_174          0x800017AEUL
#define HDI_EV_IR_KEYBOARD_KEY_175          0x800017AFUL

#define HDI_EV_IR_KEYBOARD_KEY_176          0x800017B0UL
#define HDI_EV_IR_KEYBOARD_KEY_177          0x800017B1UL
#define HDI_EV_IR_KEYBOARD_KEY_178          0x800017B2UL
#define HDI_EV_IR_KEYBOARD_KEY_179          0x800017B3UL
#define HDI_EV_IR_KEYBOARD_KEY_180          0x800017B4UL
#define HDI_EV_IR_KEYBOARD_KEY_181          0x800017B5UL
#define HDI_EV_IR_KEYBOARD_KEY_182          0x800017B6UL
#define HDI_EV_IR_KEYBOARD_KEY_183          0x800017B7UL
#define HDI_EV_IR_KEYBOARD_KEY_184          0x800017B8UL
#define HDI_EV_IR_KEYBOARD_KEY_185          0x800017B9UL
#define HDI_EV_IR_KEYBOARD_KEY_186          0x800017BAUL
#define HDI_EV_IR_KEYBOARD_KEY_187          0x800017BBUL
#define HDI_EV_IR_KEYBOARD_KEY_188          0x800017BCUL
#define HDI_EV_IR_KEYBOARD_KEY_189          0x800017BDUL
#define HDI_EV_IR_KEYBOARD_KEY_190          0x800017BEUL
#define HDI_EV_IR_KEYBOARD_KEY_191          0x800017BFUL

#define HDI_EV_IR_KEYBOARD_KEY_192          0x800017C0UL
#define HDI_EV_IR_KEYBOARD_KEY_193          0x800017C1UL


#define HDI_EV_FP_KEY_GROUP             0x80001FFFUL

typedef struct
{
    USHORT num_keys;
    ULONG  event_name[10];
} HDI_PL_FP_KEY_GROUP;

/*
** END of Old Style interface.
** 
** Start of New remote interface !
*/
#define HDI_EV_KEY_STANDBY           0x80001000UL
#define HDI_EV_KEY_TV                0x80001030UL
#define HDI_EV_KEY_MENU              0x80001040UL
#define HDI_EV_KEY_INFO              0x80001050UL
#define HDI_EV_KEY_INFO_B            0x80001051UL
#define HDI_EV_KEY_CANCEL            0x800010F0UL
#define HDI_EV_KEY_MOSAIC            0x80001090UL
#define HDI_EV_KEY_GUIDE_B           0x80001098UL       
#define HDI_EV_KEY_GUIDE             0x800010A0UL
#define HDI_EV_KEY_HELP              0x80001091UL
#define HDI_EV_KEY_MUTE              0x80001020UL
#define HDI_EV_KEY_VOLUME_UP         0x80001022UL 
#define HDI_EV_KEY_VOLUME_DN         0x80001024UL 
#define HDI_EV_KEY_ZERO              0x80001060UL
#define HDI_EV_KEY_ONE               0x80001061UL
#define HDI_EV_KEY_TWO               0x80001062UL
#define HDI_EV_KEY_THREE             0x80001063UL
#define HDI_EV_KEY_FOUR              0x80001064UL
#define HDI_EV_KEY_FIVE              0x80001065UL
#define HDI_EV_KEY_SIX               0x80001066UL
#define HDI_EV_KEY_SEVEN             0x80001067UL
#define HDI_EV_KEY_EIGHT             0x80001068UL
#define HDI_EV_KEY_NINE              0x80001069UL
#define HDI_EV_KEY_UP                0x80001070UL
#define HDI_EV_KEY_DOWN              0x80001071UL
#define HDI_EV_KEY_LEFT              0x80001072UL
#define HDI_EV_KEY_RIGHT             0x80001073UL
#define HDI_EV_KEY_SELECT            0x80001080UL
#define HDI_EV_KEY_PLAY              0x80001081UL
#define HDI_EV_KEY_RECORD            0x80001082UL
#define HDI_EV_KEY_STOP              0x80001083UL
#define HDI_EV_KEY_PAUSE             0x80001084UL
#define HDI_EV_KEY_REWIND            0x80001085UL
#define HDI_EV_KEY_FASTFORWARD       0x80001086UL
#define HDI_EV_KEY_SKIP_REWIND       0x80001087UL
#define HDI_EV_KEY_SKIP_FORWARD      0x80001088UL
#define HDI_EV_KEY_FACE_HAPPY        0x80001089UL
#define HDI_EV_KEY_FACE_SAD          0x8000108AUL
#define HDI_EV_KEY_PLAY_B            0x80001099UL
#define HDI_EV_KEY_RECORD_B          0x8000109AUL
#define HDI_EV_KEY_PAUSE_B           0x8000109BUL
#define HDI_EV_KEY_REWIND_B          0x8000109CUL
#define HDI_EV_KEY_FASTFORWARD_B     0x8000109DUL
#define HDI_EV_KEY_SKIP_REWIND_B     0x8000109EUL
#define HDI_EV_KEY_SKIP_FORWARD_B    0x8000109FUL
#define HDI_EV_KEY_RED               0x800010B0UL
#define HDI_EV_KEY_RED_B             0x800010B1UL
#define HDI_EV_KEY_GREEN             0x800010C0UL
#define HDI_EV_KEY_GREEN_B           0x800010C1UL
#define HDI_EV_KEY_YELLOW            0x800010D0UL
#define HDI_EV_KEY_YELLOW_B          0x800010D1UL
#define HDI_EV_KEY_BLUE              0x800010E0UL 
#define HDI_EV_KEY_BLUE_B            0x800010E1UL 
#define HDI_EV_KEY_CHAN_UP           0x800010F1UL
#define HDI_EV_KEY_CHAN_DN           0x800010F2UL 
#define HDI_EV_KEY_BOX_OFFICE        0x800010F3UL
#define HDI_EV_KEY_CUST_SERV         0x800010F4UL
#define HDI_EV_KEY_INTERACTIVE       0x800010F5UL
#define HDI_EV_KEY_PARENTAL          0x800010F6UL
#define HDI_EV_KEY_LIST              0x800010F7UL
#define HDI_EV_KEY_ENTER             0x800010F8UL
#define HDI_EV_KEY_DASH              0x800010F9UL
#define HDI_EV_KEY_LOW_BATTERY       0x800010FAUL
#define HDI_EV_KEY_PREV_CHAN         0x800010FBUL
#define HDI_EV_KEY_TV_ON             0x800010FCUL       /* 0x80  */
#define HDI_EV_KEY_TV_OFF            0x800010FDUL       /* 0x81  */
#define HDI_EV_KEY_LIST_B            0x800010FEUL
#define HDI_EV_KEY_DIMMING           0x800010FFUL       /* 0x58  */
#define HDI_EV_TV_UNI_ONLY_KEY           0x800010A1UL    /* 0x51  */
#define HDI_EV_AV1_UNI_ONLY_KEY          0x800010A2UL    /* 0x52  */
#define HDI_EV_AV2_UNI_ONLY_KEY          0x800010A3UL    /* 0x53  */
#define HDI_EV_TVAV_UNI_ONLY_KEY         0x800010A4UL    /* 0x5A  */
#define HDI_EV_SAT_TV_NOT_PROGRAMMED     0x800010A5UL    /* 0x5B  */
#define HDI_EV_TVAV_TV_NOT_PROGRAMMED    0x800010A6UL    /* 0x5C  */
#define HDI_EV_TV_SAT_ONLY_KEY           0x800010A7UL    /* 0x5D  */
#define HDI_EV_AV1_SAT_ONLY_KEY          0x800010A8UL    /* 0x5E  */
#define HDI_EV_AV2_SAT_ONLY_KEY          0x800010A9UL    /* 0x5F  */
#define HDI_EV_KEY_FORMAT                0x800010BAUL
#define HDI_EV_KEY_FORMAT_B              0x800010BBUL
/* new _B keys as of Issue 9 */
#define HDI_EV_KEY_MENU_B            0x80001140UL
#define HDI_EV_KEY_ZERO_B            0x80001160UL
#define HDI_EV_KEY_ONE_B             0x80001161UL
#define HDI_EV_KEY_TWO_B             0x80001162UL
#define HDI_EV_KEY_THREE_B           0x80001163UL
#define HDI_EV_KEY_FOUR_B            0x80001164UL
#define HDI_EV_KEY_FIVE_B            0x80001165UL
#define HDI_EV_KEY_SIX_B             0x80001166UL
#define HDI_EV_KEY_SEVEN_B           0x80001167UL
#define HDI_EV_KEY_EIGHT_B           0x80001168UL
#define HDI_EV_KEY_NINE_B            0x80001169UL
#define HDI_EV_KEY_INTERACTIVE_B     0x800011F5UL
#define HDI_EV_KEY_ENTER_B           0x800011F8UL
#define HDI_EV_KEY_DASH_B            0x800011F9UL
typedef enum
{
    HCI_RF_REMOTE,
    HCI_IR_REMOTE,
    HCI_FRONT_PANEL,
    HCI_IR_KEYBOARD,
    HCI_IR_REMOTE_EYE
} INPUT_SOURCE;

typedef enum
{
    HCI_KEY_UP,
    HCI_KEY_DOWN,
    HCI_KEY_REPEAT
} BUTTON_STATE;

typedef struct
{
    ULONG button_pressed;
    BUTTON_STATE button_state;
    INPUT_SOURCE input_source;
    ULONG reserved;
} HDI_PL_KEY_HCI;



#endif /* #ifndef _HDIEVENT_H */


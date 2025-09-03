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
*  File Name           :  hdishim_common.h
*  Author               :
*  Originated          :  23/04/2012
*
*  Description         :  Implementation of Demux Sharing
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:
*  $Revision:   1.1  $$Author:   Abhiram                  $$Date:   April 23 2012 19:09:29
*******************************************************************************/

/*CQ=>ULive01461492 - SHIM2.0 changes to provide DRM support for ABR streaming - vCI_262 */
/*CQ=>ULive01487786 - A new API to adjust the luminosity level of the Seven Segment Display. vCI_301 */
/*CQ=>ULive01497154 - Added new API to control all the segments of LED digits. vCI_306*/
/*CQ=>ULive01487786 - A new API to adjust the luminosity level of the Seven Segment Display. vCI_308 */
/*CQ=>ULive01932132-New HDI interface to attach the given LNB index to Tuner device CI_429 */
/*CQ=>ULive02085192 - CLONE of 1954086:[SHIM] API Get Position from position origin CI_467*/
/*CQ=>ULive01952565 - Support For Swipe Key Functionality CI_474*/
/*CQ=>ULive02380547 - CLONE of 1747241: [SHIM]Power management Passive standby suspend support*/
#ifndef HDISHIM_COMMON_H
#define HDISHIM_COMMON_H

#include "hx_vcr.h"
#include "clocksync.h"
#include "hdiusrio.h"


#define HDI_EV_SWIPE_KEY_HCI			(HDI_EV_OFFSET + 0x00F9)

/* Event to notify the RF4CE device un-pairing status */
#define HDISHIM_EV_RF4CE_DEVICE_UNPAIRING_STATUS_EVENT  (HDI_EV_OFFSET + 0x0120)

/* Event to notify the RF4CE device reset status */
#define HDISHIM_EV_RF4CE_DEVICE_RESET_STATUS_EVENT  (HDI_EV_OFFSET + 0x0121)

/* Event to notify the RF4CE generic device data read*/
#define HDISHIM_EV_RF4CE_GENERICRW_DEVICE_DATA  (HDI_EV_OFFSET + 0x0122)

/* Event to notify clearing cappress TTML decoder device is needed */
#define HDISHIM_EV_CLEAR_TTML_DEVICE  (HDI_EV_OFFSET + 0x0123)

/* Length of RF4CE device address, Refering RF4CEIEEEAddress @ rf4cecommon.h */
#define RF4CE_DEVICE_ADDRESS_LENGTH   8

#define MAX_RF4CE_CTRL_PROFILES_SUPPORTED 10

#define HDI_RF4CE_DEVICE_PAIRING_STATUS_DUPLICATE_PAIR_FOUND (HDI_RF4CE_DEVICE_PAIRING_STATUS_PENDING + 1)
#define HDI_RF4CE_DEVICE_PAIRING_STATUS_MULTIPLE_DEVICE_FOUND (HDI_RF4CE_DEVICE_PAIRING_STATUS_PENDING + 2)

typedef enum param_info_type
{
    PARAM_DRM_LICENSE_IDENTIFIER = 0

} PARAM_INFO_TYPE;

typedef enum
{
	/* 0000*/	LUMN_LEVEL_OFF,
       /* 0001*/      LUMN_LEVEL_LOW,
  	/* 0002*/      LUMN_LEVEL_NORMAL,
  	/* 0003*/      LUMN_LEVEL_HIGH,
}SSDLuminosityLevel;

typedef enum
{
	HCI_SPEED_LOW,
	HCI_SPEED_MEDIUM,
	HCI_SPEED_HIGH
}SPEED_LEVEL;

typedef enum
{
    HCI_DIR_LEFT,
    HCI_DIR_RIGHT,
    HCI_DIR_UP,
    HCI_DIR_DOWN,
    HCI_DIAGNAL_RIGHT_UP,
    HCI_DIAGNAL_RIGHT_DOWN,
    HCI_DIAGNAL_LEFT_UP,
    HCI_DIAGNAL_LEFT_DOWN
}GESTURE_DIRECTION;

typedef struct
{
	SPEED_LEVEL  speed_level;
	GESTURE_DIRECTION direction_side;
}HDI_SWIPE_KEY_HCI;

typedef enum
{
	SHIM_WAKE_UP_SOURCE_POWER_ON = 0x00000001,
	SHIM_WAKE_UP_SOURCE_IR = 0x00000002,
	SHIM_WAKE_UP_SOURCE_FP = 0x00000004,
	SHIM_WAKE_UP_SOURCE_ALARM = 0x00000008,
	SHIM_WAKE_UP_SOURCE_WATCHDOG = 0x000000010,
	SHIM_WAKE_UP_SOURCE_AUTH_FAILURE = 0x000000020,
	SHIM_WAKE_UP_SOURCE_CLIENT_RESET = 0x000000040,
	SHIM_WAKE_UP_SOURCE_ON_LAN = 0x000000080,
	SHIM_WAKE_UP_SOURCE_ON_MOCA = 0x00000100,
	SHIM_WAKE_UP_SOURCE_DRIVER_INTERNAL = 0x00000200

}SHIM_WAKE_UP_SOURCES;

typedef enum
{
    HDISHIM_VC_COMMAND_AUDIO_STOP,
    HDISHIM_VC_COMMAND_AUDIO_START,
    HDISHIM_VC_COMMAND_AUDIO_CLOSE,
    HDISHIM_VC_COMMAND_AUDIO_OPEN,
    HDISHIM_VC_COMMAND_AUDIO_DECODER_0_RELEASED,
    HDISHIM_VC_COMMAND_AUDIO_DECODER_0_ACQUIRED
}HDISHIM_VC_COMMANDS;

typedef struct _hdishim_rf_remote
{
    int     handle;
    UBYTE   address[RF4CE_DEVICE_ADDRESS_LENGTH];
	USHORT  numSupportedProfiles;
	USHORT  profileIds[MAX_RF4CE_CTRL_PROFILES_SUPPORTED];
	USHORT  sourceNetworkAddress;
	USHORT  destinationNetworkAddress;
} HDISHIM_RF_REMOTE;

typedef enum _rf4ce_device_unpairing_status
{
    HDI_RF4CE_DEVICE_UNPAIRING_STATUS_SUCCESS
} HDI_RF4CE_DEVICE_UNPAIRING_STATUS;

typedef struct _hdi_pl_rf4ce_device_unpairing_status
{
    USHORT device_handle;
    HDI_RF4CE_DEVICE_UNPAIRING_STATUS unpairing_status;
} HDI_PL_RF4CE_DEVICE_UNPAIRING_STATUS;

typedef enum _rf4ce_status
{
    HDI_RF4CE_STATUS_SUCCESS,
    HDI_RF4CE_STATUS_FAILED
} HDI_RF4CE_STATUS;

typedef struct _hdi_pl_rf4ce_reset_status
{
    HDI_RF4CE_STATUS reset_status;
} HDI_PL_RF4CE_RESET_STATUS;

typedef struct _TTML_Segment_Timeline
{
    ClockValue segment_pts;
    ClockValue segment_start;
} TTML_Segment_Timeline;

HDI_STATUS HDISHIM_SetSevenSegmentDisplayLuminosityLevel( SSDLuminosityLevel	Lumnlevel );
HDI_STATUS HDISHIM_GetSevenSegmentDisplayLuminosityLevel( SSDLuminosityLevel *pLumnlevel );
HDI_STATUS HDISHIM_SetXconnParam(XCONNECTION xconnection , PARAM_INFO_TYPE param_info_type, void *param_info);
/****************************************************************************
*
*  Function Name : HDISHIM_SendAppInfo
*  Description   : Passthrough to send app info to CD
*  Parameters    : xconnection - xconn of that streaming connection
                   app_info    - app info to be sent
*                  is_update   - TRUE if the app info is to be updated
                                 FALSE if the app info is not to be updated but just to be appended
*  Returns       : OK when app info is added to the app info buffer
*
*****************************************************************************/

HDI_STATUS HDISHIM_SendAppInfo(XCONNECTION xconnection, char *app_info, BOOLEAN is_update);
HDI_STATUS HDISHIM_SetGrowingStatus(XCONNECTION xconnection, BOOLEAN growing_status);
HDI_STATUS HDISHIM_SetFileVirtualBoundary (TAG tag, ULONG start_pos_in_ms, ULONG end_pos_in_ms);
HDI_STATUS HDISHIM_DemuxRouteXt(DEVICE_NO demux_device,
								 XCONNECTION xconnection,
								 PRODUCER_DEV_TYPE prod_type,
								 DEVICE_NO prod_device,
								 CONSUMER_DEV_TYPE cons_type,
								 DEVICE_NO cons_device);

HDI_STATUS HDISHIM_DemuxUnrouteXt(DEVICE_NO demux_device, XCONNECTION xconnection);
HDI_STATUS HDISHIM_SetConsumerPidsXt(DEVICE_NO vdemux_id, XCONNECTION xconnection, UBYTE no_components, ESDESC *pid_list);
HDI_STATUS HDISHIM_AttachLNB( DEVICE_NO device_no, int lnb_index );
HDI_STATUS HDISHIM_GetPlayPosition(TAG tag, OFFSET_TYPE offset_type,LONG *offset_p);
#ifdef USR_IO_RF_REMOTE_SUPPORTED
#ifdef RF_RCU_MSO_VALIDATION_SUPPORT
HDI_STATUS HDISHIM_RFSetPairingStatus( int remote_handle,USHORT pairing_status );
#endif
HDI_STATUS HDISHIM_RFStartScanForRemotes ( int profile_id,int pairing_timeout );
HDI_STATUS HDISHIM_RFGetBatteryLevel ( int remote_handle,USHORT *battery_level );
HDI_STATUS HDISHIM_RFGetCurrentActiveHandle( int profile_id,USHORT *remote_handle );
HDI_STATUS HDISHIM_RFGetNumPairedDevice(USHORT *num_remote);
HDI_STATUS HDISHIM_RFGetPairedDeviceList(HDISHIM_RF_REMOTE *rf_remote,
                                         USHORT *num_remote);
HDI_STATUS HDISHIM_RF_UnPairDevice(HDISHIM_RF_REMOTE *rf_remote);

#endif

typedef struct _pcm_data{
        USHORT   sampleSize;
        USHORT   sampleRate;
        USHORT   channels;     /* No. of channels of the PCM Audio*/
        int      pitch;        /* the Pitch of the audio */
        int      length;       /* Length of the PCM Buffer */
        char*    pcmBuffer;    /*Buffer Containing the PCM Data*/
}PCM_Data;
#ifdef SHIM_ENABLE_PCM_MIXING
HDI_STATUS HDISHIM_PcmPlayerStartStop(BOOLEAN start,PCM_Data* pcmData);
#endif
HDI_STATUS HDISHIM_PcmPlayerInjectData (PCM_Data* pcmData);
HDI_STATUS HDISHIM_PcmPlayerStopInjectingData (void);


HDI_STATUS HDISHIMSetXconnHandle(PRODUCER_DEV_TYPE device_type,
                                                                    DEVICE_NO device_no,
                                                                    XCONNECTION xconn,
                                                                    XCONNECTION_HANDLE xconn_handle);

XCONNECTION_HANDLE HDISHIMGetXconnHandle(PRODUCER_DEV_TYPE device_type,
                                                                                        DEVICE_NO device_no,
                                                                                        XCONNECTION xconn);

HDI_STATUS HDISHIMReSetXconnHandle(PRODUCER_DEV_TYPE device_type,
                                                                            DEVICE_NO device_no,
                                                                            XCONNECTION xconn);

HDI_STATUS HDISHIM_GetEsFilterPath(DEVICE_NO device_no, UBYTE* es_filter_path);

HDI_STATUS HDISHIM_ConfigureTpidFilter(DEVICE_NO device_no, UBYTE pes_data_filter_id, USHORT pid);

HDI_STATUS HDISHIM_DmxGetTpid(DEVICE_NO device_no, int pid, UBYTE *tpid);

HDI_STATUS HDISHIM_GetClockValue(DEVICE_NO demux_device, ClockValue *clock_value);

HDI_STATUS HDISHIMConfigurePesFifoFilter(DEVICE_NO device_no, UBYTE pes_data_filter_id,
                                  USHORT filter_qualifier,
                                  USHORT pid,
                                  XCONNECTION xconn);
HDI_STATUS HDISHIMDisablePesFifoFilter(DEVICE_NO device_no,
                                UBYTE pes_data_filter_id,
                                XCONNECTION xconnection);
HDI_STATUS HDISHIM_ConfigureTTMLSubtitle(XCONNECTION xconnection,USHORT pid);
HDI_STATUS HDISHIM_DisableTTMLSubtitle(XCONNECTION xconnection);
HDI_STATUS HDISHIM_GetDashSegTime(TAG tag, TTML_Segment_Timeline *seg_timeline);

#ifdef FP_LED_BREATH_SUPPORT
HDI_STATUS HDISHIM_SetLEDBreathing (HDI_LED_PATTERN led_pattern, BOOLEAN state);
#endif /* FP_LED_BREATH_SUPPORT */

USHORT HDISHIM_GetDiseqcLength(void);
HDI_STATUS HDISHIM_RequestCarrierTone(DEVICE_NO device_no,ULONG frequency,ULONG requested_range,ULONG resolution);
/**************************************************************************************************************/
/*  FUNCTION    :    HDISHIM_SetConsumerPidsOnPmtUpdate()                                                     */
/*  DESCRIPTION :    Updates ES pids to SHIM and MS,                                                          */
/*                   on DASH MPD period(adaptation-set)change for user content playback.                      */
/*  INPUTS      :    pid    :    PID for filtering data                                                       */
/*                   xconnection       :   The xconnection associate with the demux device (vdemux_id)        */
/*  VALID RANGE :    pid    :    0x20 to 0x1ffe                                                               */
/*  OUTPUTS     :    None.                                                                                    */
/*  RETURNS     :    HDI_STATUS                                                                               */
/*                   OK - Success.                                                                            */
/*                   NOT_OK  -Otherwise                                                                       */
/*  NOTES        :   None.                                                                                    */
/*  Called By    :   Core                                                                                     */
/**************************************************************************************************************/

HDI_STATUS HDISHIM_SetConsumerPidsOnPmtUpdate(XCONNECTION xconnection, UBYTE no_components, ESDESC *pid_list);

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
HDI_STATUS HDISHIM_SWTSP_SetVideoBaseLineForUnSupportedAudio (int cons_dev_no,
                                                              uint32_t jittermode,
                                                              BOOLEAN UserJitter);
#endif  /* SHIM_ENABLE_DAI_SDK_SWTSP  */

#endif


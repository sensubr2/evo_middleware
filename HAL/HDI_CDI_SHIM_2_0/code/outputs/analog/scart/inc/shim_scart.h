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
*  File Name           :  shim_scart.h
*  Author              :  
*  Originated          :  20/11/2008
*
*  Description         :  Scart and Remod code
*
*******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00899271-New DENC configuration DENC_SD_YUV_CVBS and DENC_HD_YUV_SD_CVBS needed in SHIM..v1.92
CQ=>ULive00981310 - Scart Set Slow Switching failure v2.11
*/

#define INVALID_FD -1

#define SCRT_DBG         SCART_DBG

#define SCART_NTRY        SHIM_LOG_INTERNAL_ENTRY
#define SCART_XIT         SHIM_LOG_INTERNAL_EXIT
#define SCART_MSG         SHIM_LOG_DEBUG_HIGH
#define SCART_ERR         SHIM_LOG_ERROR

#define SCART_POLL    poll
#define SCART_MALLOC  malloc
#define SCART_FREE    free
#define SCRT_IOCTL    SCART_IOCTL

typedef enum state
{
    SCART_CLOSED,
    SCART_OPENED,
    SCART_CONFIGURED,
}SCART_DEVICE_STATE;

typedef  struct scart_device
{
    int                 fd;
    SCARTCapsV2         scartCaps;
    AV_ROUTING_MODES    mode;
    SCART_PIN8_LEVELS   Pin8Level;
    SCART_VIDEO_FORMATS VideoFormat;
    SCART_DEVICE_STATE  ScartState;
    uint8_t             mute_status;
    uint8_t             SlowSwitchMode;/*To store the slow switching mode of the SCART */
}SCART_DEVICE;

HDI_STATUS SHIM_SetScartAudioAttenuation(int scart,BYTE left_level,int min_level,int max_level);
HDI_STATUS SHIM_SetScartAudioMuteControl(int scart ,uint8_t scart_mute_control);
HDI_STATUS SHIMScart_AudioMuteControl(int scart ,uint8_t scart_mute_control);
HDI_STATUS SHIM_SetScartVideoMuteControl(int scart ,uint8_t scart_mute_control);
void SHIM_ScartGetMuteStatus(int scart,int *Scart_MuteStatus);


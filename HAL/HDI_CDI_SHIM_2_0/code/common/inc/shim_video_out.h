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
 *  File Name           :  shim_video_out.h
 *  Author              :  
 *  Originated          :  17/11/2008
 *
 *  Description         :  Header file for Video out module  definitions, macros and prototypes
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sitaramm  $$Date:  Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/
/*
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 
CQ=>ULive00872470: constraining video output on analog ports whenever CIT bit is enabled for an AV service -v1.98
CQ=>ULive00971961 - Compilation error in projects without HDMI support v2.08 
CQ=>ULive01131235-Enhance CGMS support for 576p and NTSC standards v2.50 
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive02248962 - 4k resolution Support from SHIM CI_515
*/

#ifndef SHIM_VIDEOOUT_H
#define SHIM_VIDEOOUT_H
#include <vbi.h>
#include "shim_buffer_manager.h"
#include <denc.h>
#include <shim_vbi.h>



#define IS_ODD(x)           ((x)&0x01)

#define IS_BOOL(x)          ((x == TRUE) || (x == FALSE))

#define IS_AV_PORT(x)       ((x == DVI) || (x == HDMI) || \
                             (x == RGBHV) || (x == YPrPb) || \
                             (x == SD))
                             
#define IS_HDMIDVI_PORT(x)  ((x == DVI) || (x == HDMI))
#define IS_ANALOG_PORT(x)   ((x == RGBHV) || (x == YPrPb) || (x == SD))
#define AV_PORT_TO_BIT(x)   (1 << x)


/* These are in units of 0.01 Hz */
#define FREQ_2398               (2398)
#define FREQ_24                 (2400)
#define FREQ_25                 (2500)
#define FREQ_2997               (2997)
#define FREQ_30                 (3000)
#define FREQ_50                 (5000)
#define FREQ_5994               (5994)
#define FREQ_60                 (6000)


#define X_TO_SCALAR(x,blender)  \
    (uint32_t)((x * WINDOW_100_PERCENT) / g_SHIM_blenders[blender].dimension.width)
#define Y_TO_SCALAR(y,blender)  \
    (uint32_t)((y * WINDOW_100_PERCENT) / g_SHIM_blenders[blender].dimension.height)

#define CLOSE close

/* Videoout  function Prototypes */
/* Refer corresponding definitions for more details about the API like description, input parameters and other  */

HDI_STATUS VOInit(void);

HDI_STATUS VOExit(void);

HDI_STATUS VOSetOpMode(OPERATING_MODES mode);

HDI_STATUS yuv_to_rgb(uint8_t  y,  uint8_t  u,  uint8_t  v,
                             uint8_t *r, uint8_t *g, uint8_t *b);

HDI_STATUS VOGetDecoderOutputCapabilities(DECODER_OUTPUT_CAPABILITY *pDecOpCaps);

BOOLEAN SHIM_AV_Get_Decoder_Port_Status(AV_PORT port);

BOOLEAN SHIM_AV_Get_Port_Reserve_Status(AV_PORT port);

HDI_STATUS HDISetMixScreenOffsetXt ( DEVICE_NO device,
                                                                       BYTE horizontal,
                                                                       BYTE vertical
                                                                     );

HDI_STATUS HDISetClosedCaptioningModeXt( DEVICE_NO decoder,
                                         BOOLEAN captioning_state
                                       );

extern BOOLEAN SHIM_HDMI_Get_StandByMode_Status (void);

#ifdef SHIM_HDMI_SUPPORT
extern HDI_STATUS SHIM_HDMI_Init(void);

extern HDI_STATUS SHIM_HDMI_HandleOpMode(OPERATING_MODES mode);

extern HDI_STATUS SHIM_HDMI_Setup(void);

extern HDI_STATUS SHIM_HDMI_ReservePort (BOOLEAN reserve);

extern HDI_STATUS SHIM_HDMI_SetHDResolution (HD_RESOLUTION *resolution, VIDEO_SCAN_MODE scan_mode);

extern void SHIM_HDMI_GetResolution(USHORT *pBlender_Height,USHORT *pBlender_Width);

extern void SHIM_HDMI_Exit(void);
#ifdef SHIM_HDMI_DEVICE_DIAGNOSTICS_SUPPORT
extern HDI_STATUS SHIM_HDMI_GetNumberofDevices (DEVICE_NO *pNum_devices_p);
extern HDI_STATUS SHIM_HDMI_GetDeviceCapability (DEVICE_NO device_no,
                                                 HDI_DEVICE_CAPABILITY *capability_p);
#endif

#endif /* SHIM_HDMI_SUPPORT */
void SHIM_SaveCurrentResolution(AV_PORT port, SHIM_DISPLAY_RESOLUTION disp_resolution);
#endif /* SHIM_VIDEOOUT_H */



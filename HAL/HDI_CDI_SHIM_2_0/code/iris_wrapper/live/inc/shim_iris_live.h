/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS SHIM IMPLEMENTATION
*  Task/Module Name    : SHIM_IRIS_WRAPPER
*  File Name           : shim_iris_live.h
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of SHIM IRIS LIVE
*
******************************************************************************/
/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */

#include <stdbool.h>
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"


/* ========================================================================= */
/*        SHIM IRIS Live Common for ESP and TSP API FUNCTIONS                */
/* ========================================================================= */


/*============================================================================*/
void SHIM_PostClockPrimedToCore(DEVICE_NO decoder);

bool SHIMIsNewFramePresentedEvent(DEVICE_NO decoder, int events);

bool SHIM_IsAttachAudioDecoderAsClockSource (XCONNECTION xconnection,
                                            USHORT es_pid);

void Demux_DaiSdkSetDeviceConfigParams(uint32_t clock_user_jitter_in_ms,
                                    bool is_config_descrambler_in_pb_chain,
                                    bool is_config_pcr_baseline );

void SHIM_Iris_NotifyVideoDecoderStarted ( DEVICE_NO decoder );

#ifdef IRIS_LIVE_FIX_VIDEO_PARAMS
void SHIM_Iris_CheckVideoParamsValid ( DEVICE_NO decoder, unsigned long int *p_timeout );
bool SHIM_Iris_IsWaitForValidPictureParamEvent (void );
#endif /* IRIS_LIVE_FIX_VIDEO_PARAMS_FIX */

#ifdef DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE
void HDISHIM_DEMUX_UpdateSubtitleCAEnableStatus(BOOLEAN ca_status);
BOOLEAN HDISHIM_DEMUX_GetSubtitleCAEnableStatus (void);
#endif /* DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE */



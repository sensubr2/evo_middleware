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
*  File Name           : shim_iris_live_Priv.h
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of SHIM IRIS LIVE private header file
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */

#include "mdm_device.h"
#include "shim_dmx_priv.h"

/* ========================================================================= */
/*                         SHIM IRIS SWTSP LIVE API FUNCTIONS                */
/* ========================================================================= */

#ifdef IRIS_LIVE_SWTSP
DEVICE_NO SHIM_GetReservedDemuxForLiveViaSWTSP(void);
static int SHIM_GetFDByDeviceType (MDM_DEVICE_TYPE device_type, int *p_dev_fd, uint8_t **p_device_mmap_buff);
bool SHIM_SWTSP_IsBaselineSwitchEnabled (void);
HDI_STATUS HDISHIM_SWTSP_SetVideoBaseLineForUnSupportedAudio (int cons_dev_no,
                                                              uint32_t jittermode,
                                                              BOOLEAN UserJitter);
bool SHIM_SwtspGetConfigDescramblerInPlaybackChain (void);
HDI_STATUS SHIM_Iris_SwitchTschannelForPlayback (XCONNECTION xconnection, UBYTE  pid_type, int *p_tschannel_no,int *p_dmx_group_no, SHIM_DMX_TSCHANNEL  *p_tschannel);
bool SHIM_SWTSP_IsAvoidDolbyPlusSupport ( void );

bool SHIM_Iris_IsConfigureClockFilterSource (XCONNECTION xconnection,int IsPluggableTuner);
void SHIM_Iris_ConfigureClockSyncJitter(XCONNECTION xconnection, uint8_t clkSourceIndex, uint32_t *p_jittermode,BOOLEAN *p_UserJitter, BOOLEAN *p_ConfigurePCRMode );
bool SHIM_Iris_IsPCRBaseLineConfiguredForIrisService (XCONNECTION xconnection);
void SHIM_Iris_IsClockFilterAttachedInLiveTschannel(XCONNECTION xconnection, int dmx_group_no, SHIM_DMX_TSCHANNEL   *p_tschannel,int  *p_found);
HDI_STATUS SHIM_Iris_GetPlaybackTschannel( int xconnection, SHIM_DMX_TSCHANNEL**pp_tschannel );
void SHIM_Iris_ConfigurePidForDecramblerInPlaybackChain(XCONNECTION xconnection, DEVICE_NO vdemux_id,USHORT  es_pid, UBYTE type);
HDI_STATUS shim_dai_swtsp_remove_remux_tpid (DEVICE_NO device_no, uint32_t tpid);
#elif defined (IRIS_LIVE_SWESP)
HDI_STATUS SHIM_Iris_ResetVideoDecoderToDemuxSource (DEVICE_NO decoder );
HDI_STATUS SHIM_Iris_ResetAudioDecoderToDemuxSource (DEVICE_NO decoder);
HDI_STATUS SHIM_Iris_ConfigureEsfilterAsAlternate(XCONNECTION xconnection,
                                                SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type,
                                                SHIM_DMX_ESFILTER *es_filter);
void SHIM_Iris_ConfigureClockSyncJitter(XCONNECTION xconnection,
                                        uint8_t clkSourceIndex,
                                        uint32_t *p_jittermode,
                                        BOOLEAN *p_UserJitter,
                                        BOOLEAN *p_ConfigurePCRMode );
HDI_STATUS SHIM_Iris_NotifyAudioDecoderStart(XCONNECTION xConnection,
                                             DEVICE_NO decoder );
void SHIM_Iris_NotifyAudioDecoderStop(XCONNECTION xConnection );
void SHIM_UpdateLastServicePCRAvailableStatus  (bool pcr_status);
void SHIM_Iris_CheckAndRestartClockFilter(XCONNECTION xconnection, SHIM_DMX_CLOCK_FILTER *clockfilter);
#endif



/*============================================================================*/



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
*  File Name           :  shim_dmx_interface.h
*  Author              :  Srinivas Chandupatla
*  Originated          :  20/09/2008
*
*  Description         :  Prototype Definition of APIs used by MS
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:   srinivasc  $$Date:   Oct 11 2008 19:09:29  $
*
******************************************************************************/
/*CQ =>ULive00680153 - Teletext Stop Start Handling not proper v1.31*/
/*CQ=> ULive00794529-CLONE of 778267: A change required in the CDI Shim v1.72*/

#ifndef __SHIM_DMX_INTERFACE_H
#define __SHIM_DMX_INTERFACE_H
#include <stdio.h>
#include <fcntl.h>
#include <semaphore.h>
#include <pthread.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>

#include "xtvtypes_new_xi64.h"
#include "type.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hdisectn.h"
#include "ucos.h"
#include "hdicore.h" /* driver sync sem */
#include "common.h"
#include "demuxcommon.h"
#include "demuxcontrol.h"
#include "demuxelementaryfilter.h"
#include "demuxsectionfilter.h"
#include "demuxclockfilter.h"
#include "demuxtpidfilter.h"
#include "demuxtschannel.h"
#include "demuxremux.h"
#include "clocksync.h"
#include "drvinit.h"
#include "vbi.h"

#include "hx_vcr.h"
#include "ms.h"
#include "shim_ip.h"
#include "shim_mswrapper.h"
#include "mdm_device.h"

#include "shim_dmx_common.h"
#include "shim_dmx_priv.h"
#include "shim_debug.h"


#define DEMUX_INPUT                           "/input"
#define DEMUX_INPUT_ID                        (0)
#define DEMUX_CHUNK_INPUT                     "/chunkinput"
#define DEMUX_CHUNK_INPUT_ID                  (0)
#define DEMUX_OUTPUT                          "/output"
#define DEMUX_CHUNK_INPUT                     "/chunkinput"
#define EMM_FILTER                            "/icamemmfilter"
#define ECM_FILTER                            "/icamecmfilter"
#define A3_ECM_FILTER                         "/a3ecmfilter"
#define ECM_CORRUPTOR                         "/ecmcorruptor"
#define RASP                                  "/rasp"
#define SMART_CARD_DEVICE_NAME                DRIVER_BASE"screader"
#define SECONDARY_SCRAMBLING_DEVICE_NAME      DRIVER_BASE"secondaryscrambling"
#define SECONDARY_SCRAMBLING_CHANNEL          "/channel"
#define AV_CHIP                               DRIVER_BASE"avchip"
#define DEMUX_INPUT_DEVICE_ID                 (0)
#define DEMUX_OUTPUT_DEVICE_0                 (0)
#define DEMUX_OUTPUT_DEVICE_1                 (1)
#define DEMUX_CHUNK_INPUT_DEVICE_ID           (0)
#define DEMUX_RASP_DEVICE_0                   (0)
#define DEMUX_RASP_DEVICE_1                   (1)
#define SMART_CARD_DEVICE_ID                  (0)
#define SECONDARY_SCRAMBLING_GROUP_DEVICE_ID  (0)
#define SECONDARY_SCRAMBLING_CHANNEL_DEVICE_0 (0)
#define SECONDARY_SCRAMBLING_CHANNEL_DEVICE_1 (1)
#define SECONDARY_SCRAMBLING_CHANNEL_DEVICE_2 (2)
#define INVALID_TRANSPORT_MODE                (0xFF)
#define SHIM_INVALID_TTXT_DEVICE_NO		(0xffff)

#define INVALID_DEVICE_ID                     (-1)
#define UNNUMBERED_DEVICE                     (-2)
/* MDM_DEVICE_ extensions */
#define MDM_DEVICE_SECONDARY_SCRAMBLING_GROUP MDM_DEVICE_LAST

typedef struct {
    char *deviceName;
    MDM_DEVICE_TYPE groupDeviceType;
} MDM_DEVICE_PATH;

int iMDM_DEVICE_ResolveName ( uint32_t h_media_connection, MDM_DEVICE_TYPE device_type, char *device_name);
int iMDM_DEVICE_ResolveID (uint32_t h_media_connection, MDM_DEVICE_TYPE device_type, uint32_t *device_id);

/* BEGIN_IRIS_LIVE */
/* PURPOSE: For resolving name by xconnection */
#ifdef IRIS_LIVE
int iMDM_DEVICE_ResolveNameByXcon(uint32_t h_media_connection,
                                  MDM_DEVICE_TYPE device_type,
                                  char *device_name);
#endif /* IRIS_LIVE */
/* END_IRIS_LIVE */

/* BEGIN_IRIS_DATA_VIA_REMUX */
/* PURPOSE: Get device name using xonnection, demux number and type  */
#ifdef IRIS_DATA_VIA_REMUX
int iMDM_DEVICE_ResolveNameForSCD(uint32_t h_media_connection,
                                  DEVICE_NO        vdemux_no,
                                  MDM_DEVICE_TYPE device_type,
                                  char *device_name);
#endif /* IRIS_DATA_VIA_REMUX */
/* END_IRIS_DATA_VIA_REMUX */

#ifdef FEATURE_DAI_SDK
/* This function is same as iMDM_DEVICE_ResolveName but not dependent on MS
   session so it can be used on any xconnection */
int iMDM_DEVICE_ResolveNameByXcon(uint32_t h_media_connection,
                                  MDM_DEVICE_TYPE device_type,
                                  char *device_name);

int Demux_GetFDByDeviceType (MDM_DEVICE_TYPE device_type, int *p_dev_fd, uint8_t **p_device_mmap_buff);
int Demux_RemuxRemoveConfiguredTpid (void);
void Demux_DaiSdkSetDeviceConfigParams(uint32_t clock_user_jitter_in_ms,
                                       bool is_config_descrambler_in_pb_chain,
                                       bool is_config_pcr_baseline );
int Demux_RoutePlaybackChain(XCONNECTION xconnection,
                             uint32_t *p_chunk_ip_max_queue_size,
                             uint32_t *p_chunk_ip_alignment,
                             uint32_t *p_chunk_ip_max_buffer_size);
int Demux_UnRoutePlaybackChain (XCONNECTION xconnection);
int Demux_GetElementaryFilterFD (XCONNECTION xconn, int *p_aud_es_fd, int *p_vid_es_fd);
#endif /* FEATURE_DAI_SDK */


int Demux_StartStopVideoElementryFilter(XCONNECTION xconn, unsigned char start);
int Demux_StartStopAudioElementryFilter(XCONNECTION xconn, unsigned char start);
HDI_STATUS  DemuxStartStopTtxtFilter(BOOLEAN control);
#endif /* __SHIM_DMX_INTERFACE_H */


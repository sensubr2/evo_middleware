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
*  File Name           :  shim_dmx_rmx.c
*  Author              :  Srinivas Chandupatla
*  Originated          :  20/09/2008
*
*  Description         :  Implementation of Remux Module
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:   srinivasc  $$Date:   Oct 11 2008 19:09:29  $
*
******************************************************************************/
/*
CQ=>ULive00609749 - Clone of 446327 [Handilng runtime errors from MS] Version 1.17
CQ=>ULive00670965: Video freeze observed while performing RB Playback & playback of recorded content crashes-version 1.29
CQ=> ULive00758382-DR_HDPVR_#67: Signal outage impacts HD recording, PB stuck v1.53
CQ=>ULive00776707 - CLONE of 776397: During 2 SR if the STB is rebooted, the AV is not available after resolving the live tuner conflict-v1.55
CQ=>ULive00795607-PVR/DVRLite changes on shim 2.0 for ST v1.72
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00877590 - Implementing the NonTS playback related changes v1.89
CQ=>ULive00899170 - SHIM2.0 changes needed for IP UDP VOD Support in SCTV Project - v2.10
CQ=>ULive00998462 - SHIM changes for NSK2.0 support - v2.38
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01257582 - Stubs needs to be added for having compatability with NSK2.0 verifier on zapper builds - v2.63
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 (warnings removed)
CQ=>ULive01493858 - Adding debug statements to improve the readability v3.65_CI_298
CQ=> ULive01916756- Live streaming support for both Gateway server STB and IP Client STB CI_410
CQ=>ULive01925091 - Live streaming MS interface updates CI_454
CQ=>CSCux43601 - [UHDPVR] -  DEMUX_REMUX_RESET to be called before remux_release call
*/

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <string.h>
#include <pthread.h>
#include <poll.h>
#include <errno.h>
#include <sys/select.h>
#include <stdarg.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <fcntl.h>        /* open() */
#include <unistd.h>        /* close() */
#include <stropts.h>    /* ioctl() */
#include <poll.h>

#ifdef REMUX_CORRUPTION_SUPPORTED
#include "ndstypes.h"
#include "recctl.h"
#endif
#ifdef PVR_SUPPORTED
#include "xtvtypes_new_xi64.h"
#include "type.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hdisectn.h"
#include "ucos.h"
#include "hdicore.h"
#include "hx_vcr.h"
#include "ms.h"
#include "shim_ip.h"
#include "shim_mswrapper.h"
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

#include "shim_dmx_common.h"
#include "shim_dmx_priv.h"
#include "shim_debug.h"
#include "drvinit.h"
#include "cdi_proxy.h"
#include "ndstypes.h"


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(REMUX_SHIM)
XDEBUG_DEFINE_FILE("shim_dmx_rmx.c", REMUX_SHIM)
static const char *shim_ver = "REMUX_SHIM 2.0";
SHIM_XDebugLog(remux,REMUX_SHIM)
#endif

#ifdef ENABLE_BDL_SUPPORT
#define ESD_PRIVATE_DATA  0x16  /* for BDL Type */
#endif


#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
extern HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type);
#endif /* IP_FRONTEND_SUPPORTED,  SHIM_MEMORY_FRONDEND_SUPPORTED */


static HDI_STATUS shim_remux_open(int device_no, bool use_cmchannel_lower_path);
HDI_STATUS shim_remux_attach_tschannel(DEVICE_NO device_no);
HDI_STATUS shim_remux_configure(DEVICE_NO demux_no,int mode);
HDI_STATUS shim_remux_configureEx(DEVICE_NO demux_no,int mode);
HDI_STATUS shim_remux_attach_sink(DEVICE_NO device_no);
HDI_STATUS shim_remux_release(int tschannel_no, int dmx_group_no );
HDI_STATUS shim_config_remux_tpid(DEVICE_NO device_no,uint32_t tpid);
HDI_STATUS shim_set_remux_tpidfilter(DEVICE_NO device_no,XCONNECTION xconnection, UBYTE no_components, ESDESC *pid_list);
HDI_STATUS shim_get_remux_tpid_config_list(DEVICE_NO demux_no, int* no_components, ESDESC *pid_list);
HDI_STATUS shim_allocate_record_device(DEVICE_NO demux_no, bool is_remux_reuse);
HDI_STATUS shim_record_device_open(DEVICE_NO vdemux_id,
                                   bool is_remux_reuse,
                                   bool use_cmchannel_lower_path);
HDI_STATUS shim_record_device_prepare(DEVICE_NO vdemux_id);
HDI_STATUS shim_deallocate_record_device(DEVICE_NO demux_no);
HDI_STATUS shim_remux_device_open(DEVICE_NO vdemux_id, bool is_remux_reuse);
HDI_STATUS shim_remux_prepare(DEVICE_NO vdemux_id);
static HDI_STATUS shim_remove_remux_tpid(DEVICE_NO device_no,uint32_t tpid);

#ifdef REMUX_CORRUPTION_SUPPORTED
NDS_STATUS32 StopRecordnCorruption(NDS_ULONG handle);
#endif
static HDI_STATUS shim_remux_close(SHIM_DMX_REMUX *RemuxDev, XCONNECTION xcon);
#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT
HDI_STATUS shim_record_device_reuse(DEVICE_NO demux_no, XCONNECTION xcon);
#endif

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
HDI_STATUS shim_dai_swtsp_remove_remux_tpid (DEVICE_NO device_no, uint32_t tpid);
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

static HDI_STATUS shim_remux_open(int device_no, bool use_cmchannel_lower_path)
{
    HDI_STATUS status=OK;
    char Remux_base_path[NDS_MAX_DEV_LENGTH];
    int phy_demux_id;
    int phy_remux_id;
    int fd = -1, rv = -1,remux_no = SHIM_INVALID_REMUX_ID, dmx_group_no = 0, tschannel_no = 0;

    /* BEGIN_IRIS_LIVE_SWTSP_RMX_CM_PATH_SEL */
    /* PURPOSE: To configure CM channel lower path to remux to get clear content */
#if defined (CONFIGURE_LOWER_PATH_FOR_REMUX) || defined(IRIS_LIVE_SWTSP_RMX_CM_PATH_SEL)
    uint8_t demux_remux_cm_data_path_config = DEMUX_CM_DATA_PATH_LOWER;
#endif
    /* END_IRIS_LIVE_SWTSP_RMX_CM_PATH_SEL */
    SHIM_DMX_REMUX *RemuxDev;

    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;


    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
        return NOT_OK;
    }
    VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);

    RemuxDev = (shim_vdmx[dmx_group_no].remux_data + remux_no);

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"device_no = %d, remux_no = %d, dmx_group_no = %d",device_no, remux_no, dmx_group_no);
    phy_demux_id = shim_vdmx[dmx_group_no].demux_phys_id;
    phy_remux_id = RemuxDev->phy_remux_id;

    REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"phy_remux_id = RemxDev->phy_remux_id = %d",phy_remux_id);

    RemuxDev->SourceDev.device.name = NULL;

    memset(Remux_base_path, 0, NDS_MAX_DEV_LENGTH);
    sprintf(Remux_base_path, "%s%u%s%u", DEMUX_DEVICE_NAME, phy_demux_id, REMUX, phy_remux_id);

    REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Remux Device = %s",Remux_base_path);
    fd = iCDIP_open(Remux_base_path, O_RDWR);
    if(fd != -1)
    {
        RemuxDev->fd = fd;
        RemuxDev->state = SHIM_DMX_FILTER_OPENED;

        /* IRIS_LIVE_SWTSP_RMX_CM_PATH_SEL */
        /* PURPOSE: To configure CM channel lower path to remux to get clear content */
#if defined (CONFIGURE_LOWER_PATH_FOR_REMUX) || defined(IRIS_LIVE_SWTSP_RMX_CM_PATH_SEL)
        if (TRUE == use_cmchannel_lower_path)
        {
            /* Select CMCHANNEL Lower path for the clear stream */
            if((rv = REMUX_IOCTL(RemuxDev->fd,
                                 DEMUX_CHOOSE_CMCHANNEL_PATH,
                                 &demux_remux_cm_data_path_config)) != 0)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"DEMUX_CHOOSE_CMCHANNEL_PATH ioctl failed! rv:%d", rv);
            }
        }
#endif /* CONFIGURE_LOWER_PATH_FOR_REMUX */
        /* END_IRIS_LIVE_SWTSP_RMX_CM_PATH_SEL */

        if((rv = REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_GET_CAPS,&(RemuxDev->remuxCaps))) == -1)
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"ERROR: shim_remux_open: IOCTL DEMUX_REMUX_GET_CAPS failed, error no = %d ",errno);
            status = NOT_OK;
        }
        else
        {
            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," Remuxcaps [fd %d] {\n \
                    Number Of TPID filters = %d\n \
                    Number Of Sink Devices = %d\n \
                    Functionality Mask = %d \
                    }",\
                    fd, RemuxDev->remuxCaps.numTpidsMax,RemuxDev->remuxCaps.numSinkConnections,RemuxDev->remuxCaps.functionalityMask);
/*Below REMUX_IOCTL driver API is failing for Desmart cable box(7405). Desmart cable box(7405) has no driver support form pace.
  REMUX_CORRUPTION_SUPPORTED is enabled whenever FEATURE_PVR_SUPPORT is enabled. So TMP_REMUX_CORRUPTION_SUPPORTED is defined for
  Dsmart cable profile, so below REMUX_IOCTL driver API will not execute. Other platforms it will work as it is.
  */
#if ((defined REMUX_CORRUPTION_SUPPORTED) && (! defined TMP_REMUX_CORRUPTION_SUPPORTED))

#if defined(ENABLE_LP64_SUPPORT) || defined(ENABLE_VSTB_PROFILE)
            if(RemuxDev->remuxCaps.functionalityMask & DEMUX_REMUX_CAP_CORRUPTION)
#else
            if(RemuxDev->remuxCaps.functionalityMask && DEMUX_REMUX_CAP_CORRUPTION)
#endif
            {
                if((rv=REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_CORRUPTION_GET_CAPS,&RemuxDev->remux_corruption_caps)) == -1)
                {
                    REMUX_DBG(ALL_FEATURES,LOG_ERROR," IOCTL DEMUX_REMUX_CORRUPTION_GET_CAPS failed errno = %d ",errno);
                    status= NOT_OK;
                }
                else
                {
                    REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," IOCTL DEMUX_REMUX_CORRUPTION_GET_CAPS Success. Max number of tpids that can be simultaneously corrupted = %d",RemuxDev->remux_corruption_caps.numTpids);
                }

            }
            else
            {

                REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"DEMUX REMUX CORRUPTION is not supported: Functionality Mask = 0x%x",RemuxDev->remuxCaps.functionalityMask);

            }
#endif /* REMUX_CORRUPTION_SUPPORTED  &&  !TMP_REMUX_CORRUPTION_SUPPORTED*/

            if (RemuxDev->remuxCaps.numTpidsMax > MAX_RECORD_ITEMS)
            {
                /* Limiting the maximum possible tpids for a remux device to MAX_RECORD_ITEMS */
                RemuxDev->remuxCaps.numTpidsMax = MAX_RECORD_ITEMS;
            }


            RemuxDev->SourceDev.connectionIndex = phy_remux_id;
            RemuxDev->SourceDev.device.name = malloc(NDS_MAX_DEV_LENGTH);
            RemuxDev->SourceDev.device.length = NDS_MAX_DEV_LENGTH;
            if(RemuxDev->SourceDev.device.name != NULL)
            {
                if((rv = REMUX_IOCTL(RemuxDev->fd,DEMUX_GET_SINK_CONNECTION_NAME,&RemuxDev->SourceDev)) == -1)
                {
                    REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_remux_open ioctl DEMUX_REMUX_GET_CAPS failed ");
                    status = NOT_OK;
                }
            }
            else
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_remux_open malloc failed");
                status = NOT_OK;
            }
        }
    }
    else
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"DEMUX - shim_remux_open() Unable to open()  =%s ", Remux_base_path);
        status = NOT_OK;
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status  :%d",status);
    return status;
}

static HDI_STATUS shim_remux_close(SHIM_DMX_REMUX *RemuxDev, XCONNECTION xcon)
{
    uint32_t tpid;
    int i =0,rv = -1;

    REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG, "TRACE: xcon(%d) state(%d) fd(%d) user count (%d)",
                xcon,
                RemuxDev->state,
                RemuxDev->fd ,
                RemuxDev->user);
    for(i = 0; i < RemuxDev->numTpids; ++i)
    {
        tpid = RemuxDev->pid_list[i].es_pid;
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"removing TPID %d xcon %u", tpid, xcon);
        if((rv = REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_REMOVE_TPID,&tpid)) == -1)
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"ioctl DEMUX_REMUX_REMOVE_TPID failed");
        }
        if(RemuxDev->tpidfilterIds[i] != 0xff)
        {
            //arun.. assuming external tpids are not used
            //dmx_tpid_close(dmx_group_no, tschannel_no, SHIM_DMX_FILTER_TYPE_ES_FILTER, RemuxDev->tpidfilterIds[i]);
        }
    }

/* BEGIN_IRIS_LIVE_SWTSP */
/* PURPOSE: Reset remux device before closing it */
#if defined (SHIM_ENABLE_REMUX_RESET_BEFORE_CLOSE) || \
    defined (SHIM_ENABLE_DAI_SDK_SWTSP) || \
    defined (FEATURE_SCD_FROM_REMUX) || \
    defined (IRIS_LIVE_SWTSP)
    REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_RESET,NULL);
#endif
/* END_IRIS_LIVE_SWTSP */
    iCDIP_close(RemuxDev->fd);

    /* RemuxDev->user will be reset to zero when the xconnection is disassoicate from demux device
    by calling the shim_reset_record_device_userinfo() API from HDIDemuxUnrouteXt() API.
    In case of append mode we can reuse the remux device. */

    RemuxDev->state = SHIM_DMX_FILTER_CLOSED;
    RemuxDev->fd = -1;
    RemuxDev->pidConfigure = 0x0;

    /*check if its is NULL before freeing*/
    if(RemuxDev->SourceDev.device.name != NULL)
    {
        free(RemuxDev->SourceDev.device.name);
        RemuxDev->SourceDev.device.name = NULL;
    }

    return OK;
}
HDI_STATUS shim_remux_attach_tschannel(DEVICE_NO device_no)
{
    HDI_STATUS status = OK;
    SHIM_DMX_REMUX *RemuxDev = NULL;
    SHIM_DMX_TSCHANNEL *tschannel;
    uint8_t tschannelid;
    int rv = -1, tschannel_no = 0, remux_no = SHIM_INVALID_REMUX_ID, dmx_group_no = 0;

    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d",device_no);

    tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);
    tschannelid = tschannel->tschannel_phys_id;

    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;

    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
        return NOT_OK;
    }
    VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);

    RemuxDev = shim_vdmx[dmx_group_no].remux_data + remux_no;
    REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"tschannelid: %d, RemuxDev->phy_remux_id: %d",tschannelid, RemuxDev->phy_remux_id);
    if((rv = REMUX_IOCTL(RemuxDev->fd,DEMUX_ATTACH_TSCHANNEL,&tschannelid)) == -1)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"ERROR: shim_remux_attach_tschannel: IOCTL DEMUX_ATTACH_TSCHANNEL failed\n");
        status = NOT_OK;
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %d",status);
    return status;
}


HDI_STATUS shim_allocate_record_device(DEVICE_NO demux_no, bool is_remux_reuse)
{
    HDI_STATUS status=OK;
    int i = 0, remux_no = SHIM_INVALID_REMUX_ID, dmx_group_no = 0, tschannel_no = 0;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d",demux_no);

    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_no, tschannel_no, dmx_group_no);

    if (TRUE == is_remux_reuse)
    {
        /* validating the remux device and try to reuse it if available */
        remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
        if (SHIM_INVALID_REMUX_ID != remux_no)
        {
            VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);
            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Remux Reuse remux_device[%d].user = %d",
            remux_no,shim_vdmx[dmx_group_no].remux_data[remux_no].user);

            if ( shim_vdmx[dmx_group_no].remux_data[remux_no].user == 0)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Remux device is not in use!! remux_device[%d].user = %d",
                            remux_no,shim_vdmx[dmx_group_no].remux_data[remux_no].user);

                remux_no = SHIM_INVALID_REMUX_ID;
            }
        }
        else
        {
            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Remux device Not in use remux_device[%d] and Demux group :%d",remux_no,dmx_group_no);
        }
    }

    if (SHIM_INVALID_REMUX_ID == remux_no)
    {

        for(i = 0;i < shim_vdmx[dmx_group_no].nb_remux_dev; ++i)
        {
            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"remux_device[%d].user = %d",i,shim_vdmx[dmx_group_no].remux_data[i].user);
            if(shim_vdmx[dmx_group_no].remux_data[i].user == 0)
            {
                break;
            }
        }

        if(i < shim_vdmx[dmx_group_no].nb_remux_dev)
        {
            shim_vdmx[dmx_group_no].remux_data[i].user++;
            shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no = i;
            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"remux_device[%d].user = %d",i,shim_vdmx[dmx_group_no].remux_data[i].user);
        }
        else
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Free REMUX device not found");
            status = NOT_OK;
        }
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status  :%d",status);
    return status;
}

HDI_STATUS shim_remux_configure(DEVICE_NO demux_no,int mode)
{
    HDI_STATUS status=OK;
    SHIM_DMX_REMUX *RemuxDev = NULL;
    int rv = -1, remux_no = SHIM_INVALID_REMUX_ID, dmx_group_no = 0, tschannel_no = 0;

    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_no, tschannel_no, dmx_group_no);

    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No:%d Mode:%d",demux_no,mode);
    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
        return NOT_OK;
    }

    RemuxDev = shim_vdmx[dmx_group_no].remux_data + remux_no;
    if( RemuxDev->state != SHIM_DMX_FILTER_STOPPED )
    {
        if((rv=REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_CONFIGURE, (void *)mode)) == -1)
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_remux_configure: IOCTL DEMUX_REMUX_CONFIGURE failed for Mode = %d",mode);
            status = NOT_OK;
        }
        else
        {
            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"shim_remux_configure: configure of %d",mode);
            RemuxDev->state = SHIM_DMX_FILTER_STOPPED;
            status = OK;
        }
    }
    else
    {
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"shim_remux_configure: Already configured ..!");
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status :%d",status);
    return status;
}

HDI_STATUS shim_remux_configureEx(DEVICE_NO demux_no,int mode)
{
    HDI_STATUS status=OK;
    SHIM_DMX_REMUX *RemuxDev = NULL;
    int rv = -1, remux_no = SHIM_INVALID_REMUX_ID, dmx_group_no = 0, tschannel_no = 0;

    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_no, tschannel_no, dmx_group_no);

    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No:%d Mode:%d",demux_no,mode);
    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
        return NOT_OK;
    }

    VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);

    RemuxDev = shim_vdmx[dmx_group_no].remux_data + remux_no;

    if( RemuxDev->state != SHIM_DMX_FILTER_STOPPED )
    {
        if((rv=REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_CONFIGURE_EX, (void *)mode)) == -1)
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_remux_configure: IOCTL DEMUX_REMUX_CONFIGURE_EX failed for Mode = %d",mode);
            status = NOT_OK;
        }
        else
        {
            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"shim_remux_configure: configure of %d",mode);
            RemuxDev->state = SHIM_DMX_FILTER_STOPPED;
            status = OK;
        }
    }
    else
    {
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"shim_remux_configure: Already configured ..!");
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status :%d",status);
    return status;
}

HDI_STATUS shim_remux_attach_sink(DEVICE_NO device_no)
{
    HDI_STATUS status=OK;
    SHIM_DMX_REMUX *RemuxDev;
    int rv = -1, remux_no = SHIM_INVALID_REMUX_ID, dmx_group_no = 0, tschannel_no = 0;

    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d, Remux No: %d",device_no, remux_no);
    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
        return NOT_OK;
    }
    VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);
    RemuxDev = shim_vdmx[dmx_group_no].remux_data + remux_no;

    REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"RemuxDev->SourceDev.device = %s", RemuxDev->SourceDev.device.name);
    if( RemuxDev->state != SHIM_DMX_FILTER_ATTACHED )
    {
        if((rv = REMUX_IOCTL(RemuxDev->fd,DEMUX_ATTACH_SINK,&RemuxDev->SourceDev.device)) == -1)
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"ERROR: shim_remux_attach_sink: IOCTL DEMUX_ATTACH_SINK failed %s",RemuxDev->SourceDev.device.name);
            status = NOT_OK;;
        }
        else
        {
            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"shim_remux_attach_sink: remux device is attached to %s",RemuxDev->SourceDev.device.name);
            RemuxDev->state = SHIM_DMX_FILTER_ATTACHED;
        }
    }
    else
    {
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"shim_remux_attach_sink: Sink Already Attached...!");
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status  :%d",status);
    return status;
}

#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT
HDI_STATUS shim_record_device_reuse(DEVICE_NO demux_no, XCONNECTION xcon)
{
    int remux_no = SHIM_INVALID_REMUX_ID;
    int dmx_group_no = 0;
    int tschannel_no = 0;
    HDI_STATUS status = NOT_OK;
    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d",demux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_no, tschannel_no, dmx_group_no);

    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;

    if ((remux_no != SHIM_INVALID_REMUX_ID) && (xcon == shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn) && (shim_vdmx[dmx_group_no].remux_data[remux_no].user == 1))
    {
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Closing remux device");
        shim_remux_close(&shim_vdmx[dmx_group_no].remux_data[remux_no], shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn);
        status = OK;
    }

    return status;
}
#endif /*SHIM_CONFIG_REMUX_SHARING_SUPPORT*/
/******************************************************************************
 * Function:   shim_remux_reset_userinfo( )
 * Inputs:      tschannel_no - describes tschannel number
 *                dmx_group_no - describes demux group number
 * Outputs:        None
 * Returns:       On success returns OK else returns NOT_OK
 * Description:   To reset the remux device user information
 ******************************************************************************/
HDI_STATUS shim_remux_release(int tschannel_no, int dmx_group_no)
{
    HDI_STATUS status=OK;
    SHIM_DMX_REMUX *RemuxDev = NULL;
    int  remux_no = SHIM_INVALID_REMUX_ID;

    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux Group No :%d, ",dmx_group_no);
    REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG, "remux no = %d, tschannel_no = %d",
    remux_no, tschannel_no);
    REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG, "TRACE: dmx_group_no(%d) tschannel_no(%d) xcon(%d) remux_no(%d)",
                dmx_group_no,
                tschannel_no,
                shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn,
                remux_no);
    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
	  return NOT_OK;
    }
    RemuxDev = shim_vdmx[dmx_group_no].remux_data + remux_no;

    if(RemuxDev == NULL)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Remux Device is freed already");
        status=NOT_OK;
    }
    else
    {
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG, "TRACE: dmx_group_no(%d) tschannel_no(%d) xcon(%d) state(%d) fd(%d) user count (%d)",
                    dmx_group_no,
                    tschannel_no,
                    shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn,
                    RemuxDev->state,
                    RemuxDev->fd ,
                    RemuxDev->user);
#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT
        if (RemuxDev->user > 0)
        {
        RemuxDev->user--;
        if (RemuxDev->user <=0)
        {
            if ((RemuxDev->state != SHIM_DMX_FILTER_CLOSED) &&(RemuxDev->fd != -1))
            {
                    status = shim_remux_close(RemuxDev, shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn);
            }
            shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no = SHIM_INVALID_REMUX_ID;
                RemuxDev->user = 0;
            }
        }
#else
        RemuxDev->user=0;
        shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no = SHIM_INVALID_REMUX_ID;
#endif
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG, "remux userinfo reset: remux_no[%d]", remux_no);
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %d",status);
    return status;
}

HDI_STATUS shim_remux_device_open(DEVICE_NO vdemux_id, bool is_remux_reuse) //, bool is_remux_shared
{
    HDI_STATUS status = OK;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d", vdemux_id);

    /* reusing the remux device */
    if((status = shim_allocate_record_device(vdemux_id, is_remux_reuse)) != OK)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_remux_device_open RemuxDeviceOpen failed \n");
    }
    else
    {
        if((status = shim_remux_open(vdemux_id, FALSE)) != OK)
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDIDemuxRouteXt : shim_remux_open() failed ");
        }
        else
        {
            if((status = shim_remux_attach_tschannel(vdemux_id)) != OK)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDIDemuxRouteXt : shim_remux_open() failed ");
            }
        }
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status  :%d",status);
    return status;
}


HDI_STATUS shim_record_device_open(DEVICE_NO vdemux_id,
                                   bool is_remux_reuse,
                                   bool use_cmchannel_lower_path)
{
    HDI_STATUS status = OK;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d", vdemux_id);

    /* reusing the remux device */
    if((status = shim_allocate_record_device(vdemux_id, is_remux_reuse)) != OK)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_record_device_open RemuxDeviceOpen failed \n");
    }
    else
    {
        if((status = shim_remux_open(vdemux_id, use_cmchannel_lower_path)) != OK)
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDIDemuxRouteXt : shim_remux_open() failed ");
        }
        else
        {
            if((status = shim_remux_attach_tschannel(vdemux_id)) != OK)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDIDemuxRouteXt : shim_remux_open() failed ");
            }
        }
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status  :%d",status);
    return status;
}


HDI_STATUS shim_remux_prepare(DEVICE_NO vdemux_id)
{
    HDI_STATUS status = OK;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d", vdemux_id);
    if((status = shim_remux_attach_sink(vdemux_id)) == NOT_OK)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDISetConsumerPidXt() :  shim_remux_attach_sink() failed for demux =%d",(int)vdemux_id);
    }
    else
    {
        int  remux_no = SHIM_INVALID_REMUX_ID, dmx_group_no = 0, tschannel_no = 0;
        SHIM_DMX_REMUX *RemuxDev;

        VALIDATE_DMX_TSCHANNEL_NO(vdemux_id);
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_id, tschannel_no, dmx_group_no);

        remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
        if (SHIM_INVALID_REMUX_ID == remux_no)
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
            return NOT_OK;
        }
        VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);
        RemuxDev = (shim_vdmx[dmx_group_no].remux_data + remux_no);


        if ( RemuxDev->remuxCaps.functionalityMask & DEMUX_REMUX_CAP_SCRAMBLED_OUTPUT )
        {
            /* If only the scrambled output can be done by the Remuxer */
            if((status = shim_remux_configureEx(vdemux_id, DEMUX_REMUX_OUTMODE_SCRAMBLED))!=OK)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDISetConsumerPidXt() : shim_remux_configure() failed for demux =%d",(int)vdemux_id);
            }
        }
        else if ( RemuxDev->remuxCaps.functionalityMask & DEMUX_REMUX_CAP_DESCRAMBLED_OUTPUT )
        {
            /* If only the TS output is dependent on the descrambler */
            if((status = shim_remux_configureEx(vdemux_id, DEMUX_REMUX_OUTMODE_DESCRAMBLER_DEPEND ))!=OK)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDISetConsumerPidXt() : shim_remux_configure() failed for demux =%d",(int)vdemux_id);
            }
        }
#ifdef REMUX_CORRUPTION_SUPPORTED
        else if ( RemuxDev->remuxCaps.functionalityMask & DEMUX_REMUX_CAP_CMCHANNEL_OUTPUT )
        {
            /*  This case will happen only if NSK2.0 is used  */
            if((status = shim_remux_configureEx(vdemux_id, DEMUX_REMUX_OUTMODE_CMCHANNEL_CONTROLLED ))!=OK)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDISetConsumerPidXt() : shim_remux_configure() failed for demux =%d",(int)vdemux_id);
            }
        }
#endif /* REMUX_CORRUPTION_SUPPORTED */
        else
        {
            if((status = shim_remux_configure(vdemux_id, DEMUX_REMUX_MODE_NORMAL))!=OK)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDISetConsumerPidXt() : shim_remux_configure() failed for demux =%d",(int)vdemux_id);
            }
			REMUX_DBG(ALL_FEATURES,LOG_ERROR,"This is not supposed to hit , check if this is NSK2.0 and REMUX_CORRUPTION_SUPPORTED macro enabled ?");
        }
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status  :%d",status);
    return status;
}

HDI_STATUS shim_record_device_prepare(DEVICE_NO vdemux_id)
{
    HDI_STATUS status = OK;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d", vdemux_id);
    if((status = shim_remux_attach_sink(vdemux_id)) == NOT_OK)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDISetConsumerPidXt() :  shim_remux_attach_sink() failed for demux =%d",(int)vdemux_id);
    }
    else
    {
        int  remux_no = SHIM_INVALID_REMUX_ID, dmx_group_no = 0, tschannel_no = 0;
        SHIM_DMX_REMUX *RemuxDev;

        VALIDATE_DMX_TSCHANNEL_NO(vdemux_id);
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_id, tschannel_no, dmx_group_no);

        remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
        if (SHIM_INVALID_REMUX_ID == remux_no)
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
            return NOT_OK;
        }
        VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);
        RemuxDev = (shim_vdmx[dmx_group_no].remux_data + remux_no);


        if ( RemuxDev->remuxCaps.functionalityMask & DEMUX_REMUX_CAP_SCRAMBLED_OUTPUT )
        {
            /* If only the scrambled output can be done by the Remuxer */
            if((status = shim_remux_configureEx(vdemux_id, DEMUX_REMUX_OUTMODE_SCRAMBLED))!=OK)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDISetConsumerPidXt() : shim_remux_configure() failed for demux =%d",(int)vdemux_id);
            }
        }
        else if ( RemuxDev->remuxCaps.functionalityMask & DEMUX_REMUX_CAP_DESCRAMBLED_OUTPUT )
        {
            /* If only the TS output is dependent on the descrambler */
            if((status = shim_remux_configureEx(vdemux_id, DEMUX_REMUX_OUTMODE_DESCRAMBLER_DEPEND ))!=OK)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDISetConsumerPidXt() : shim_remux_configure() failed for demux =%d",(int)vdemux_id);
            }
        }
#ifdef REMUX_CORRUPTION_SUPPORTED
        else if ( RemuxDev->remuxCaps.functionalityMask & DEMUX_REMUX_CAP_CMCHANNEL_OUTPUT )
        {
            /*  This case will happen only if NSK2.0 is used  */
            if((status = shim_remux_configureEx(vdemux_id, DEMUX_REMUX_OUTMODE_CMCHANNEL_CONTROLLED ))!=OK)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDISetConsumerPidXt() : shim_remux_configure() failed for demux =%d",(int)vdemux_id);
            }
        }
#endif /* REMUX_CORRUPTION_SUPPORTED */
        else
        {
            if((status = shim_remux_configure(vdemux_id, DEMUX_REMUX_MODE_NORMAL))!=OK)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"HDISetConsumerPidXt() : shim_remux_configure() failed for demux =%d",(int)vdemux_id);
            }
			REMUX_DBG(ALL_FEATURES,LOG_ERROR,"This is not supposed to hit , check if this is NSK2.0 and REMUX_CORRUPTION_SUPPORTED macro enabled ?");
        }
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status  :%d",status);
    return status;
}

HDI_STATUS	shim_config_remux_tpid(DEVICE_NO device_no,uint32_t tpid)
{
    SHIM_DMX_REMUX *RemuxDev=NULL;
    HDI_STATUS status = OK;
    int rv = -1, remux_no = SHIM_INVALID_REMUX_ID, dmx_group_no = 0, tschannel_no = 0;

    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
        return NOT_OK;
    }
    VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d, TPID  :%d",device_no,tpid);
    RemuxDev = shim_vdmx[dmx_group_no].remux_data + remux_no;

    if((rv = REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_ADD_TPID,&tpid)) == -1)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"ERROR:shim_config_remux_tpid: IOCTL DEMUX_REMUX_ADD_TPID failed for tpid %d ",tpid);
        return NOT_OK;
    }

    REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"  Tpid :[%d]  added to the remux Tpid list successfully",tpid);
    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status  :%d",status);
    return status;
}

HDI_STATUS shim_set_remux_tpidfilter(DEVICE_NO device_no,XCONNECTION xconnection, UBYTE no_components, ESDESC *pid_list)
{
    HDI_STATUS status=OK;
    SHIM_DMX_GROUP *    vdemux = NULL;
    SHIM_DMX_REMUX *remuxDev = NULL;
    int idx;
    SHIM_DMX_TSCHANNEL *tschannel = NULL;
    int tschannel_no = 0, remux_no = SHIM_INVALID_REMUX_ID, dmx_group_no = 0;
    SHIM_HDI2MS_COMPONENT hdi2ms_component = SHIM_HDI2MS_INVALID_COMPONENT;
    SHIM_HDI2MS_COMPONENT_ENCODING component_encoding = SHIM_HDI2MS_ENCODING_INVALID;
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif

    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

    vdemux = &shim_vdmx[dmx_group_no];
    tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);

    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
        return NOT_OK;
    }
    VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);
    remuxDev = shim_vdmx[dmx_group_no].remux_data + remux_no;

    if (no_components > remuxDev->remuxCaps.numTpidsMax)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Remux device has lesser number of tpid support than the required.  Remux Id: %d Demux Group :%d Max tpids : %d, Required tpids :",remux_no,dmx_group_no,remuxDev->remuxCaps.numTpidsMax,no_components);
        return HARDWARE_RESTRICTION;
    }

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    status =  COREGetProducerDevInfo(
                        xconnection,
                        &prod_dev_type,
                        &prod_sub_type);

    if (OK != status )
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR," COREGetProducerDevInfo failed xconnection %d",shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn);
        return NOT_OK;
    }
#endif/*#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK))*/


    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No:%d, Num of components :%d, Es Pid : %d, Pid Type : %d",device_no,no_components,pid_list->es_pid,pid_list->type);
    /*check if the PIDS are already set, if they are already set
    it means core is setting the new pids for recording again, it could be because of PMT change during record,
    in such case remove all the existing PIDs from remux and add the new PIDs to the remux
    */
    if(remuxDev->pidConfigure != 0x01)
    {
        remuxDev->numTpids = 0;
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Pids already removed or not set ");
    }

    if((remuxDev->numTpids>0 )
#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT 
       /*Pid shall be removed and added only for PMT update*/
       /*in case of remux sharing pid was being removed for other shared xconn*/
       && (shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn == xconnection )
#endif
    )
    {
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"shim_set_remux_tpidfilter called again for xconnection=%d PMT UPDATE",shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn);
        for(idx=0;idx<remuxDev->numTpids;idx++)
        {
            status = shim_remove_remux_tpid(device_no,remuxDev->pid_list[idx].es_pid);
            if(status != OK)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_remove_remux_tpid Failed ..vdemux %d PID %d ",device_no,pid_list->es_pid);
            }
        }

        remuxDev->numTpids=0;
    }

    while((no_components--) && (status==OK))
    {
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"hdidemux.c  shim_set_remux_tpidfilter: PID = %d", pid_list->es_pid);

        switch(pid_list->type)
        {
            case ESD_VIDEO:
            case ESD_VIDEO_MPEG4:
            case ESD_VIDEO_MPEG4_HD:
	    case ESD_VIDEO_HEVC:
                hdi2ms_component = SHIM_HDI2MS_VIDEO;
                component_encoding = ((ESD_VIDEO == pid_list->type) ? SHIM_HDI2MS_ENCODING_VIDEO_MPEG2 : (ESD_VIDEO_HEVC == pid_list->type) ? SHIM_HDI2MS_ENCODING_VIDEO_HEVC : SHIM_HDI2MS_ENCODING_VIDEO_MPEG4);
                break;
            case ESD_AUDIO:
            case ESD_AUDIO_AC3:
            case ESD_AUDIO_DOLBY_PLUS:
            case ESD_AUDIO_MPEG4:
            case ESD_AUDIO_MPEG4_HE_AAC:
            case ESD_AUDIO_MPEG2_AAC:
                hdi2ms_component = SHIM_HDI2MS_AUDIO;
                component_encoding = SHIM_HDI2MS_ENCODING_AUDIO_ANY;
                break;
            case ESD_TELETEXT:
            case ESD_SUBTITLE:
            case ECM_PID:
            case ESD_DSMCC_OBJ_CAROUSEL:
#if (defined(ENABLE_BDL_SUPPORT) || defined(ENABLE_LIVESTREAMING_WITH_PAT_PMT)||defined(SHIM_USBCAM_DEVICE_SUPPORT))
            case ESD_PRIVATE_DATA:
                if(pid_list->type == ESD_PRIVATE_DATA)
                {
                REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"hdidemux.c  setRemuxTpidFilter: ESD_USER_DATA Component received!!!");
                }
#endif /*(defined(ENABLE_BDL_SUPPORT) || defined(ENABLE_LIVESTREAMING_WITH_PAT_PMT))*/

                hdi2ms_component = SHIM_HDI2MS_INVALID_COMPONENT;
                status = OK;
                break;

#if defined (SHIM_LIVE_TO_NET_STREAMING)
			 case ESD_PCR:
				hdi2ms_component = SHIM_HDI2MS_INVALID_COMPONENT;
				status = OK;
				break;
#endif

            default:
                pid_list++;
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Remux PID set for unknown PID Type = %d",pid_list->type);
                continue;
        }

#ifndef SHIM_CONFIG_DEMUX_SHARING_SUPPORT

        if(((tschannel->prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED) */
		 ) &&
        (hdi2ms_component != SHIM_HDI2MS_INVALID_COMPONENT) &&
        (component_encoding != SHIM_HDI2MS_ENCODING_INVALID))
        {
            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"calling HDI2MSItemConfigComponent for xcon:%d ,hdi2ms_component=%d,COMPONENT_ADD",xconnection,hdi2ms_component);
            status = HDI2MSItemConfigComponent(xconnection,
                                                                hdi2ms_component,
                                                                component_encoding,
                                                                COMPONENT_ADD);
            if(status != OK)
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"hdidemux.c,\t ERROR !! setRemuxTpidFilter() - HDI2MS_ItemConfigComponent(%d) - Enc = %d ; status = %d", hdi2ms_component, component_encoding, status);
            }
            else
            {
                REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"hdidemux.c,\t SUCCESS !! setRemuxTpidFilter() - Comp = %d - Enc = %d ", hdi2ms_component, component_encoding);
            }
        }
#endif /* SHIM_CONFIG_DEMUX_SHARING_SUPPORT   */
        if(status == OK)
        {
            if(!(remuxDev->remuxCaps.functionalityMask & DEMUX_REMUX_CAP_INTERNAL_TPID_FILTERS))
            {
              /* Not using external tpid filters for recording in BRCM.. so, complete this code later
                phy_tschannel_id = tschannel->tschannel_phys_id;

                un_filter.es_filter.isDecoder_or_Pes = TRUE;
                status = dmx_tpid_rsrce_open(dmx_group_no, phy_tschannel_id,
                                  SHIM_DMX_FILTER_TYPE_ES_FILTER, &un_filter.es_filter, tag);
                remuxDev->pid_list[remuxDev->numTpids].es_pid = pid_list->es_pid;
                remuxDev->pid_list[remuxDev->numTpids].type = pid_list->type;
                remuxDev->tpidfilterIds[remuxDev->numTpids] = tpidfilter_id;
                status = dmx_tpid_set_pid(dmx_group_no, phy_tschannel_id,
                                    tag[0],
                                    SHIM_DMX_FILTER_TYPE_ES_FILTER,
                                    pid_list->es_pid);
                if(status == OK)
                {
                    status = shim_config_remux_tpid(device_no,pid_list->es_pid);
                }
                else
                {
                    REMUX_DBG(ALL_FEATURES,LOG_ERROR,"ERROR: setRemuxTpidFilter: not able to get a TPID filter");
                }
                */
            }
            else
            {
		UBYTE isPidAlreadySet = FALSE;
#if defined(SHIM_PVR_WITH_DRM)
                UBYTE indexcount = 0;
		for(indexcount = 0; indexcount < remuxDev->numTpids; indexcount++)
		{
		   if(remuxDev->pid_list[indexcount].es_pid == pid_list->es_pid)
		   {
		        isPidAlreadySet = TRUE;
	                REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Pid is already set! No need to configure remux!! existing type:%d requested type:%d",
						 		remuxDev->pid_list[indexcount].type,pid_list->type);
			break;
		    }
		}
#endif
		if(isPidAlreadySet ==  FALSE)
		{
                if((status = shim_config_remux_tpid(device_no,pid_list->es_pid))==OK)
                 {
                     remuxDev->pid_list[remuxDev->numTpids].es_pid = pid_list->es_pid;
                     remuxDev->pid_list[remuxDev->numTpids].type = pid_list->type;
                     remuxDev->tpidfilterIds[remuxDev->numTpids] = 0xff;
                     remuxDev->numTpids++;
                     REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"remuxDev->pid_list[%d].type:%d,Es_PID:%d",
                            remuxDev->numTpids,remuxDev->pid_list[remuxDev->numTpids].type,remuxDev->pid_list[remuxDev->numTpids].es_pid);
                 }
                else
                 {
                    REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_config_remux_tpid failed for pid %d",pid_list->es_pid);
                 }
              }
          }
        }
        else
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"ConfigTpidFilter Is not performed Due to Error.....!");
        }

        pid_list++;
    }

    if(remuxDev->numTpids>0)
    {
        remuxDev->pidConfigure = 0x01;
    }

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status  :%d",status);
    return status;
}

HDI_STATUS shim_get_remux_tpid_config_list(DEVICE_NO demux_no, int* no_components, ESDESC *pid_list)
{
    HDI_STATUS status = NOT_OK;
    UBYTE indexcount = 0;
    SHIM_DMX_REMUX *remux;
    int remux_no = SHIM_INVALID_REMUX_ID, dmx_group_no = 0, tschannel_no = 0;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No:%d",demux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_no, tschannel_no, dmx_group_no);

    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
        return NOT_OK;
    }

    VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);

    remux = shim_vdmx[dmx_group_no].remux_data + remux_no;
    if(remux->pidConfigure == 0x01)
    {
        REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"getRemuxTpidConfigList: PID is configured already");
        *no_components = 0;
        return OK;
    }

    if(remux->numTpids > 0)
    {
        if(remux->numTpids <= *no_components)
        {
            for(indexcount = 0; indexcount < remux->numTpids; indexcount++)
            {
                pid_list->es_pid = remux->pid_list[indexcount].es_pid;
                pid_list->type = remux->pid_list[indexcount].type;
                pid_list++;
            }
            status = OK;
            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"getRemuxTpidList: PID List is available");
        }
        else
        {
            REMUX_DBG(ALL_FEATURES,LOG_ERROR,"getRemuxTpidList: No enough space in the ESDESC list return error expected size = %d actual = %d",remux->numTpids,*no_components);
        }
        *no_components = remux->numTpids;
    }
    else
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"PID configuration list not available");
        status=NOT_OK;
    }
    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status  :%d",status);
    return status;
}

#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT
/******************************************************************************
 * Function:   shim_share_remux_device( )
 * Inputs:      demux_no - demux number
 *              cons_dev_type - consumer device type
 * Outputs:       is_remux_shared FALSE when no remux is found to share, TRUE when remux is shared
 * Returns:       On success returns OK else returns NOT_OK
 * Description:   To find a remux device to share, if found the remux device is shared
 ******************************************************************************/
HDI_STATUS  shim_share_remux_device(DEVICE_NO demux_no, CONSUMER_DEV_TYPE cons_dev_type, BOOLEAN is_remux_reuse,BOOLEAN *is_remux_opened)
{
    HDI_STATUS  status = NOT_OK;
    int remux_no = SHIM_INVALID_REMUX_ID;

    int dmx_group_no = 0;
    int tschannel_no = 0;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d cons_dev_type: %d",demux_no, cons_dev_type);

    *is_remux_opened = FALSE;

    if (cons_dev_type == CDT_FILE || cons_dev_type == CDT_DRM_TO_NETWORK)
    {
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_no, tschannel_no, dmx_group_no);

        VALIDATE_DMX_GROUP(dmx_group_no);
        VALIDATE_DMX_TSCHANNEL_NO(tschannel_no);

        /* validating the remux device and try to reuse it if available */
        remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;

        if (SHIM_INVALID_REMUX_ID != remux_no)
        {
            VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);

            if (shim_vdmx[dmx_group_no].remux_data[remux_no].user > 0)
            {
                if (is_remux_reuse == FALSE)
                {
                ++shim_vdmx[dmx_group_no].remux_data[remux_no].user;
                }
                if (shim_vdmx[dmx_group_no].remux_data[remux_no].state != SHIM_DMX_FILTER_CLOSED)
                {
                    *is_remux_opened = TRUE;
                }

                status = OK;

                REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Remux Reuse remux_device[%d].user = %d",
                        remux_no,shim_vdmx[dmx_group_no].remux_data[remux_no].user);

            }
            else
            {
                REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Remux device Not in use remux_device[%d] and Demux group :%d",remux_no,dmx_group_no);
            }
        }
        else
        {
            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"No Remux Device associated to the demux :%d",demux_no);
        }
    }

    return status;
}
#endif /*SHIM_CONFIG_REMUX_SHARING_SUPPORT*/
static HDI_STATUS shim_free_record_device(DEVICE_NO demux_no)
{
    HDI_STATUS status=OK;

    SHIM_DMX_REMUX *RemuxDev = NULL;
    int remux_no = SHIM_INVALID_REMUX_ID, tschannel_no = 0,dmx_group_no = 0;


    VALIDATE_DMX_TSCHANNEL_NO(demux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_no, tschannel_no, dmx_group_no);

    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No :%d, ",demux_no);
    REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG, "remux no = %d, tschannel_no = %d",
        remux_no, tschannel_no);
    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d And It might be already freed",remux_no,tschannel_no,dmx_group_no);
        return OK;
    }

    VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);

    RemuxDev = shim_vdmx[dmx_group_no].remux_data + remux_no;
    if(RemuxDev == NULL)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Remux Device is freed already");
        return OK;
    }

#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT
    if ((RemuxDev->user <= 0) &&(RemuxDev->fd != -1))
#endif /*SHIM_CONFIG_REMUX_SHARING_SUPPORT*/
    {
        status = shim_remux_close(RemuxDev, shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn);
    }
#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT
    else
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Remux Device Not Closed/ Already Closed. demux %d remux %d RemuxDev->user %u RemuxDev->fd %u",demux_no, remux_no, RemuxDev->user, RemuxDev->fd);
    }
#endif

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %d",status);
    return status;

}

HDI_STATUS shim_deallocate_record_device(DEVICE_NO demux_no)
{
	REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No:%d",demux_no);

    /*arunm: time being.. may need to revisit */
	 shim_free_record_device(demux_no);

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status  :OK");
    return OK;
}

static HDI_STATUS shim_remove_remux_tpid(DEVICE_NO device_no,uint32_t tpid)
{

       HDI_STATUS status=OK;
	SHIM_DMX_REMUX *remuxDev = NULL;
	int rv=-1,remux_no=SHIM_INVALID_REMUX_ID,dmx_group_no=0,tschannel_no=0;
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);
    remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
    if (SHIM_INVALID_REMUX_ID == remux_no)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
	  return NOT_OK;
    }
    remuxDev = shim_vdmx[dmx_group_no].remux_data + remux_no;

   	REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Demux No: %d, TPID  :%d",device_no,tpid);


	if((rv=REMUX_IOCTL(remuxDev->fd,DEMUX_REMUX_REMOVE_TPID,&tpid)) == -1)
	{
		   	REMUX_DBG(ALL_FEATURES,LOG_ERROR," IOCTL DEMUX_REMUX_REMOVE_TPID failed for PID = %d x-connection = %d errno = %d ",tpid,shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn,errno);
		status= NOT_OK;
	}
    else
    {
	    REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Pid = %d   xconnection = %d  removed from the remux Tpid list successfully ",tpid,shim_vdmx[dmx_group_no].ts_channel[tschannel_no].xconn);
    }

	REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %d ",status);
	return status;


}

#if defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(FEATURE_SCD_FROM_REMUX)
HDI_STATUS shim_dai_swtsp_remove_remux_tpid (DEVICE_NO device_no, uint32_t tpid)
{
    HDI_STATUS status = OK;

    status = shim_remove_remux_tpid (device_no, tpid);
    if (status != OK)
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_dai_swtsp_remove_remux_tpid Failed. PID %d", tpid);
    }

    return status;
}
#endif /* defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(FEATURE_SCD_FROM_REMUX) */

#ifdef REMUX_CORRUPTION_SUPPORTED

NDS_STATUS32 StopRecordnCorruption(NDS_ULONG handle)
{
	NDS_STATUS32 status = RECCTL_OK;
	int pid_index,retval = -1;
    SHIM_DMX_REMUX *RemuxDev;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

	do
	{

		RemuxDev = (SHIM_DMX_REMUX *)handle;

		if(RemuxDev->remux_corruption_params.num_pids != 0)
		{
			   for(pid_index = 0; pid_index < RemuxDev->remux_corruption_params.num_pids ;pid_index++)
			   {
				  if(RemuxDev->remux_corruption_params.tpid_data[pid_index].corrupt == TRUE)
				  {

					  if((retval=REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_CORRUPTION_STOP,&RemuxDev->remux_corruption_params.tpid_data[pid_index].tpid)) == -1)
					  {
						  REMUX_DBG(ALL_FEATURES,LOG_ERROR," IOCTL DEMUX_REMUX_CORRUPTION_STOP failed errno = %d ",errno);
						  status= RECCTL_FAIL;
						  break;
					  }
					  else
					  {
						  REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," IOCTL DEMUX_REMUX_CORRUPTION_STOP Success.");
					  }

				  }
				  if(RemuxDev->remux_corruption_params.tpid_data[pid_index].record == TRUE)
				  {
					  if((retval=REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_REMOVE_TPID,&RemuxDev->remux_corruption_params.tpid_data[pid_index].tpid)) == -1)
					  {
						  REMUX_DBG(ALL_FEATURES,LOG_ERROR," IOCTL DEMUX_REMUX_ADD_TPID failed errno = %d ",errno);
						  status= RECCTL_FAIL;
						  break;
					  }
					  else
					  {
						  REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," IOCTL DEMUX_REMUX_ADD_TPID Success.");
					  }
				  }

			   }
			   RemuxDev->remux_corruption_params.num_pids = 0;
			   free(RemuxDev->remux_corruption_params.tpid_data);
		}
		else
		{
			REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"No Pids to Close");
		}

	}while(0);

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %d ",status);
    return status;
}


NDS_STATUS32 RECCTL_OpenRecordControl(NDS_ULONG x_connection,NDS_ULONG *handle)
{
	HDI_STATUS status = RECCTL_OK;
    int retval = -1,dmx_group_no = 0, tschannel_no = 0,remux_no = SHIM_INVALID_REMUX_ID;
    DEVICE_NO demux, producer, consumer;
    PRODUCER_DEV_TYPE prod_dev_type;
    CONSUMER_DEV_TYPE cons_dev_type;
    SHIM_DMX_REMUX *RemuxDev;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

    do
    {

    	/* Get the vdemux_id i.e demux using the handle*/
    	retval = COREResolveXconnectionXt(x_connection, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer);
    	if(retval != OK)
    	{
    		REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "COREResolveXconnectionXt returned NOT_OK - Status = %d !! ", status);
    		status = RECCTL_FAIL;
    		break;
    	}
    	else
    	{
    		REMUX_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "COREResolveXconnectionXt returned OK - XConn = %d Demux = %d PT = %d Prod = %d CT = %d Cons = %d !! ",
    											x_connection,
    											demux,
    											prod_dev_type,
    											producer,
    											cons_dev_type,
    											consumer);
    	}

    	DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux, tschannel_no, dmx_group_no);

    	remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;

    	VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);

    	if (SHIM_INVALID_REMUX_ID == remux_no)
    	{
    		REMUX_DBG(ALL_FEATURES,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
    		status = RECCTL_FAIL;
    		break;
    	}
    	 RemuxDev = (shim_vdmx[dmx_group_no].remux_data + remux_no);
		 RemuxDev->remux_corruption_params.num_pids = 0;
    	*handle = (NDS_ULONG)(shim_vdmx[dmx_group_no].remux_data + remux_no);
    }while(0);

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %d ",status);
    return status;
}

NDS_STATUS32 RECCTL_GetProperties(NDS_ULONG handle, NDS_ULONG property_id, NDS_UBYTE *ret_desc_list, NDS_ULONG *ret_desc_list_len)
{
	NDS_STATUS32 status = RECCTL_OK;
    SHIM_DMX_REMUX *RemuxDev;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

    do
    {

        RemuxDev = (SHIM_DMX_REMUX *)handle;
		if(RemuxDev == NULL)
		{
			status = RECCTL_INVALID_HANDLE;
			REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid handle = %x passed ",handle);
			break;
		}
#if defined(ENABLE_LP64_SUPPORT) || defined(ENABLE_VSTB_PROFILE)
        if(RemuxDev->remuxCaps.functionalityMask & DEMUX_REMUX_CAP_CORRUPTION)
#else
        if(RemuxDev->remuxCaps.functionalityMask && DEMUX_REMUX_CAP_CORRUPTION)
#endif
        {
		   switch(property_id)
		   {
			   case RECCTL_PROP_GET_MAX_NUM_OF_PIDS:

					ret_desc_list[0] = RECCTL_MAX_NUM_PIDS_DESC_TAG;
					ret_desc_list[1] = 1; //Need to define a macro for this and use instead of magic number
					ret_desc_list[2] = RemuxDev->remux_corruption_caps.numTpids;
					*ret_desc_list_len = 3; //Need to define a macro for this and use instead of magic number

			   break;
			   default:
				   status = RECCTL_INVALID_REQUEST;
				   REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid property_id = %d passed ",property_id);
			   break;

		   }
		}
		else
		{

		    REMUX_DBG(ALL_FEATURES,LOG_ERROR,"DEMUX REMUX CORRUPTION is not supported: Functionality Mask = 0x%x",RemuxDev->remuxCaps.functionalityMask);
            status = RECCTL_FAIL;
            break;

		}
    }while(0);

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %d ",status);
    return status;

}


NDS_STATUS32 RECCTL_SetCorruptionParams(NDS_ULONG handle, NDS_UBYTE filler_value, NDS_UBYTE start_position)
{
   NDS_STATUS32 status = RECCTL_OK;
   DemuxRemuxCorruptionParams corruption_params;
   int retval = -1;
   SHIM_DMX_REMUX *RemuxDev;

   REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

   do
   {

       RemuxDev = (SHIM_DMX_REMUX *)handle;
		if(RemuxDev == NULL)
		{
			status = RECCTL_INVALID_HANDLE;
			REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid handle = %x passed ",handle);
			break;
		}

       RemuxDev->remux_corruption_params.value = filler_value;
       RemuxDev->remux_corruption_params.startbyte = start_position;

	   corruption_params.value = RemuxDev->remux_corruption_params.value;
       corruption_params.startByte = RemuxDev->remux_corruption_params.startbyte;

#if defined(ENABLE_LP64_SUPPORT) || defined(ENABLE_VSTB_PROFILE)
       if(RemuxDev->remuxCaps.functionalityMask & DEMUX_REMUX_CAP_CORRUPTION)
#else
       if(RemuxDev->remuxCaps.functionalityMask && DEMUX_REMUX_CAP_CORRUPTION)
#endif
       {

           if((retval=REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_CORRUPTION_SET_PARAMS,&corruption_params)) == -1)
           {
               REMUX_DBG(ALL_FEATURES,LOG_ERROR," IOCTL DEMUX_REMUX_CORRUPTION_SET_PARAMS failed errno = %d ",errno);
               status= RECCTL_FAIL;
               break;
           }
           else
           {
               REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," IOCTL DEMUX_REMUX_CORRUPTION_SET_PARAMS Success.");
           }

       }
       else
       {
           REMUX_DBG(ALL_FEATURES,LOG_ERROR,"DEMUX REMUX CORRUPTION is not supported: Functionality Mask = 0x%x",RemuxDev->remuxCaps.functionalityMask);
           status = RECCTL_FAIL;
           break;
       }
   	}while(0);

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %d ",status);
    return status;

}

NDS_STATUS32 RECCTL_SetupPidsForRecord(NDS_ULONG handle, NDS_UBYTE *descriptors,NDS_ULONG descriptors_length)
{

	 NDS_STATUS32 status = RECCTL_OK;
	 int pid_index,retval = -1;
	 NDS_ULONG temp_descriptors_index;
     NDS_ULONG temp_descriptors_length;
     NDS_ULONG num_descriptor_bytes_to_jump;
	 NDS_ULONG valid_descriptor_index_to_be_read;
	 SHIM_DMX_REMUX *RemuxDev;

	 REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

	 do
	 {

		 RemuxDev = (SHIM_DMX_REMUX *)handle;

         if(RemuxDev == NULL)
         {
             status = RECCTL_INVALID_HANDLE;
             REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid handle = %x passed ",handle);
             break;
         }
#if defined(ENABLE_LP64_SUPPORT) || defined(ENABLE_VSTB_PROFILE)
 	 if(RemuxDev->remuxCaps.functionalityMask & DEMUX_REMUX_CAP_CORRUPTION)
#else
 	 if(RemuxDev->remuxCaps.functionalityMask && DEMUX_REMUX_CAP_CORRUPTION)
#endif
 	 {
             status = StopRecordnCorruption(handle);
             if(status == NOT_OK)
             {
				REMUX_DBG(ALL_FEATURES,LOG_ERROR,"StopRecordnCorruption returned error");
                break;
             }

             temp_descriptors_index = 0;

               while(descriptors_length > temp_descriptors_index)
               {
                      temp_descriptors_length = 0;
       		 num_descriptor_bytes_to_jump = 0;
       		 valid_descriptor_index_to_be_read = 0;
      			 switch(descriptors[temp_descriptors_index])
      			 {
      				 case RECCTL_PID_LIST_DESC_TAG:
                                            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," Entered Case RECCTL_PID_LIST_DESC_TAG");

                                            temp_descriptors_index++;
  						  temp_descriptors_length = descriptors[temp_descriptors_index];
  						  if(descriptors[temp_descriptors_index] >= 5)
  						  {
                                                     REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," Descriptor Length = %d",descriptors[temp_descriptors_index]);

                                                     temp_descriptors_index++;

                                                     RemuxDev->remux_corruption_params.num_pids = descriptors[temp_descriptors_index];
                                                     REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," Number of pids = %d", RemuxDev->remux_corruption_params.num_pids);

                                                     if(RemuxDev->remux_corruption_params.num_pids == 0)
                                                     {
                                                         status = RECCTL_FAIL;
                                                         REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid data. No pids to set");
                                                         break;
                                                     }

                                                     if(temp_descriptors_length > ((RemuxDev->remux_corruption_params.num_pids * 3) + 2 ))
                                                     {
                                                          num_descriptor_bytes_to_jump = (temp_descriptors_length - ((RemuxDev->remux_corruption_params.num_pids * 3) + 2 ));
                       			           }
                                                     valid_descriptor_index_to_be_read = temp_descriptors_length + temp_descriptors_index - 1;

                                                     RemuxDev->remux_corruption_params.tpid_data = (SHIM_RMX_TPID_DATA *)malloc(sizeof(SHIM_RMX_TPID_DATA) * RemuxDev->remux_corruption_params.num_pids);
                                                     if(RemuxDev->remux_corruption_params.tpid_data == NULL)
                                                     {
                                                         REMUX_DBG(ALL_FEATURES,LOG_ERROR,"remux corruption tpid data malloc failed");
                                                         status = RECCTL_FAIL;
                                                         break;
                                                     }
                                                     else
                                                     {
                                                         memset(RemuxDev->remux_corruption_params.tpid_data,0,(sizeof(SHIM_RMX_TPID_DATA) * RemuxDev->remux_corruption_params.num_pids));
                                                     }

                                                     if(temp_descriptors_length > ((RemuxDev->remux_corruption_params.num_pids * 3) + 2 ))
                                                     {
                                                         num_descriptor_bytes_to_jump = (temp_descriptors_length - ((RemuxDev->remux_corruption_params.num_pids * 3) + 2 ));
                                                     }
                                                     REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," Number of bytes to jump = %d", num_descriptor_bytes_to_jump);

                                                      for(pid_index = 0; pid_index < ((RemuxDev->remux_corruption_params.num_pids) && (temp_descriptors_index < valid_descriptor_index_to_be_read));pid_index++)
                                                      {

                                                            USHORT temp_pid = 0;
                                                            temp_descriptors_index++;

                                                            REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," PID definition block length = %d ", descriptors[temp_descriptors_index]);

                                                            temp_pid = descriptors[++temp_descriptors_index];
                                                            temp_pid <<= 8;
                                                            temp_pid = temp_pid | descriptors[++temp_descriptors_index] ;
                                                            temp_descriptors_index++;
                                                            RemuxDev->remux_corruption_params.tpid_data[pid_index].tpid = temp_pid;

       								  switch(descriptors[temp_descriptors_index])
       								  {
                                                                     case RECCTL_FLAG_RECORD:
                                                                          RemuxDev->remux_corruption_params.tpid_data[pid_index].record = TRUE;
                                                                          RemuxDev->remux_corruption_params.tpid_data[pid_index].corrupt = FALSE;

                                                                          if((retval=REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_ADD_TPID,&RemuxDev->remux_corruption_params.tpid_data[pid_index].tpid)) == -1)
                                                                          {
                                                                              REMUX_DBG(ALL_FEATURES,LOG_ERROR," IOCTL DEMUX_REMUX_ADD_TPID failed errno = %d ",errno);
                                                                              status= RECCTL_FAIL;
                                                                              break;
                                                                          }
                                                                          else
                                                                          {
                                                                              REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," IOCTL DEMUX_REMUX_ADD_TPID Success.");
                                                                          }

                                                                          break;

                                                                     case RECCTL_FLAG_CORRUPT | RECCTL_FLAG_RECORD:
                                                                          RemuxDev->remux_corruption_params.tpid_data[pid_index].record = TRUE;
                                                                          RemuxDev->remux_corruption_params.tpid_data[pid_index].corrupt = TRUE;

                                                                           if((retval=REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_ADD_TPID,&RemuxDev->remux_corruption_params.tpid_data[pid_index].tpid)) == -1)
                                                                           {
                                                                               REMUX_DBG(ALL_FEATURES,LOG_ERROR," IOCTL DEMUX_REMUX_ADD_TPID failed errno = %d ",errno);
                                                                               status= RECCTL_FAIL;
                                                                               break;
                                                                           }
                                                                           else
                                                                           {
                                                                               REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," IOCTL DEMUX_REMUX_ADD_TPID Success.");
                                                                           }

                                                                           if((retval=REMUX_IOCTL(RemuxDev->fd,DEMUX_REMUX_CORRUPTION_START,&RemuxDev->remux_corruption_params.tpid_data[pid_index].tpid)) == -1)
                                                                           {
                                                                               REMUX_DBG(ALL_FEATURES,LOG_ERROR," IOCTL DEMUX_REMUX_CORRUPTION_START failed errno = %d ",errno);
                                                                               status= RECCTL_FAIL;
                                                                               break;
                                                                           }
                                                                           else
                                                                           {
                                                                               REMUX_DBG(ALL_FEATURES,LOG_DEBUG_MSG," IOCTL DEMUX_REMUX_CORRUPTION_START Success.");
                                                                           }

                                                                          break;
                                                                     case RECCTL_FLAG_CORRUPT:
                                                                           REMUX_DBG(ALL_FEATURES,LOG_ERROR,"TPID Not added for record ");
                                                                          break;
                                                                     default:

                                                                           REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR," descriptors[temp_descriptors_index] = %d ",descriptors[temp_descriptors_index]);
                                                                           break;

                                                        }


                                                         if(status != RECCTL_OK)
                                                         {
                                                            REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Breaking! ");

                                                            break;

                                                         }

                                                      }
                                                      temp_descriptors_index+=num_descriptor_bytes_to_jump;
                       			          temp_descriptors_index++;
  					       }
                                            else
                                            {
                                                REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid Descriptor length = %d passed ",descriptors[temp_descriptors_index]);
                                                temp_descriptors_index+=descriptors[temp_descriptors_index];
                                                temp_descriptors_index++;
                                            }
      				 break;
      				 default:
      					  REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Unknown descriptor tag = %d passed. Hence ignoring it");
  					      temp_descriptors_index++;
  					      temp_descriptors_index = temp_descriptors_index + descriptors[temp_descriptors_index] + 1;  /* Ignore the unknown descriptor and jump to next descriptor */
      					     //status = RECCTL_INVALID_REQUEST;

      				 break;

      			 }
               }

            }
            else
            {
                REMUX_DBG(ALL_FEATURES,LOG_ERROR,"DEMUX REMUX CORRUPTION is not supported: Functionality Mask = 0x%x",RemuxDev->remuxCaps.functionalityMask);
                status = RECCTL_FAIL;
                break;
            }
	  }while(0);

	  REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %d ",status);
	  return status;

}





NDS_STATUS32 RECCTL_CloseRecordControl(NDS_ULONG  handle)
{
	NDS_STATUS32 status = RECCTL_OK;
	SHIM_DMX_REMUX *RemuxDev;

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

	do
	{

		RemuxDev = (SHIM_DMX_REMUX *)handle;

        if(RemuxDev == NULL)
        {
            status = RECCTL_INVALID_HANDLE;
            REMUX_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Invalid handle = %x passed ",handle);
            break;
        }

#if defined(ENABLE_LP64_SUPPORT) || defined(ENABLE_VSTB_PROFILE)
    	if(RemuxDev->remuxCaps.functionalityMask & DEMUX_REMUX_CAP_CORRUPTION)
#else
    	if(RemuxDev->remuxCaps.functionalityMask && DEMUX_REMUX_CAP_CORRUPTION)
#endif
    	{
			status = StopRecordnCorruption(handle);
			if(status == RECCTL_FAIL)
			{
			   REMUX_DBG(ALL_FEATURES,LOG_ERROR,"StopRecordnCorruption returned error");
			   break;
			}

		}
		else
		{
			REMUX_DBG(ALL_FEATURES,LOG_ERROR,"DEMUX REMUX CORRUPTION is not supported: Functionality Mask = 0x%x",RemuxDev->remuxCaps.functionalityMask);
			status = RECCTL_FAIL;
			break;
		}

	}while(0);

    REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %d ",status);
    return status;
}

#endif /* REMUX_CORRUPTION_SUPPORTED */
#else /*PVR_SUPPORTED*/

#ifdef REMUX_CORRUPTION_SUPPORTED
NDS_STATUS32 RECCTL_OpenRecordControl(NDS_ULONG x_connection,NDS_ULONG *handle)
{
    return RECCTL_FAIL;
}

NDS_STATUS32 RECCTL_GetProperties(NDS_ULONG handle, NDS_ULONG property_id, NDS_UBYTE *ret_desc_list, NDS_ULONG *ret_desc_list_len)
{
    return RECCTL_FAIL;
}

NDS_STATUS32 RECCTL_SetCorruptionParams(NDS_ULONG handle, NDS_UBYTE filler_value, NDS_UBYTE start_position)
{
    return RECCTL_FAIL;
}

NDS_STATUS32 RECCTL_SetupPidsForRecord(NDS_ULONG handle, NDS_UBYTE *descriptors,NDS_ULONG descriptors_length)
{
	  return RECCTL_FAIL;
}

NDS_STATUS32 RECCTL_CloseRecordControl(NDS_ULONG  handle)
{
    return RECCTL_FAIL;
}
#endif /*REMUX_CORRUPTION_SUPPORTED*/
#endif /*PVR_SUPPORTED*/




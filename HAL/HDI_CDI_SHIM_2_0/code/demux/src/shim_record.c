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
*  File Name           :  shim_record.c
*  Author              :  Srinivas Chandupatla
*  Originated          :  20/09/2008
*
*  Description         :  Implementation of Record Module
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
CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59
CQ=> ULive00795607-PVR/DVRLite changes on shim 2.0 for ST v1.72
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.73
CQ=>ULive00860220 - During recording if the feed is disconnected and later reconnected, the recording is stopped v1.74
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00899739 - Adding Stub function for HDISkipRecordXt call as per HDI Document - v1.92
CQ=>ULive01129916- CLONE of 456708: Need support for BDL v2.39
CQ=>ULive01137606 - Handling of REMUX RESET request in SHIM for BDL feature v2.59
CQ=>ULive01253333 - Add new swconfig file,folder and resolve issues seen during Integration for GET 7230 IP/Cable platforms - v2.60
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
CQ=>ULive01913053 - Transcoding to disk support in SHIM CI_401
CQ=>ULive01925091 - Live streaming MS interface updates CI_454
*/
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stropts.h>
#include <pthread.h>
#include <semaphore.h>
#include <errno.h>
#include <poll.h>
#include <time.h>

#include "type.h"
#include "ucos.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "common.h"
#include "hx_vcr.h"
#include "ms.h"
#include "shim_ip.h"
#include "shim_mswrapper.h"
#include "hdicore.h"
#include "shim_debug.h"
#include "shim_dmx_priv.h"
#include "hdishim_pvr.h"
#include "demuxcommon.h"
#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(PVR_SHIM)
XDEBUG_DEFINE_FILE("shim_record.c", PVR_SHIM)
static const char *shim_ver = "PVR_SHIM 2.0";
SHIM_XDebugLog(pvr,PVR_SHIM)
#endif

extern HDI_STATUS shim_record_device_open(DEVICE_NO vdemux_id, bool is_remux_reuse, bool use_cmchannel_lower_path);

#ifdef PVR_SUPPORTED
extern HDI_STATUS shim_config_remux_tpid(DEVICE_NO device_no,uint32_t tpid);
extern HDI_STATUS shim_get_remux_tpid_config_list(DEVICE_NO demux_no, int* no_components, ESDESC *pid_list);
extern HDI_STATUS shim_record_device_prepare(DEVICE_NO vdemux_id);
extern HDI_STATUS shim_deallocate_record_device(DEVICE_NO demux_no);

#endif
extern SHIM_RF_FRONTEND gTunerInfo[];
extern XCONNECTION xconnection_playback;

#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT
HDI_STATUS shim_record_device_reuse(DEVICE_NO demux_no, XCONNECTION xcon);
#endif /*SHIM_CONFIG_REMUX_SHARING_SUPPORT*/
static HDI_STATUS SHIM_PrepareRecord(XCONNECTION xconnection,bool is_remux_reuse);

#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
extern HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type);
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED)*/

HDI_STATUS HDIOpenRecordXt(XCONNECTION xconnection,
                           UBYTE *path,
                           FILE_OPEN_MODE mode,
                           TAG *tag_p)
{
#ifndef RECORD_SUPPORTED
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Status  : FEATURE_NOT_IMPLEMENTED");
    return FEATURE_NOT_IMPLEMENTED;
#else

    HDI_STATUS status = NOT_OK;
    SHIM_HDI2MS_OPEN_PARAMS record_open_params;
    bool is_remux_reuse = FALSE;


    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d DiskPath = %s Mode = %d ", xconnection, (path == NULL)?"NULL":(char *)path, mode);

    do
    {
        if(XCONNECTION_INVALID == xconnection)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Invalid xConnection !! ");
            status = PARAMETER_ERROR;
            break;
        }

        if((NULL == tag_p)
#ifndef ENABLE_BDL_SUPPORT
        || (NULL == path)
#endif
        )
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "Invalid PATH or TAG !! ");
            status = PARAMETER_ERROR;
            break;
        }

        if((mode != FILE_LINEAR_NEW) && (mode != FILE_LINEAR_APPEND))
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Invalid mode !! ");
            status = PARAMETER_ERROR;
            break;
        }

        *tag_p = (void *) xconnection;

#ifdef ENABLE_BDL_SUPPORT
        if(NULL == path)
        {
           PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH,"record_open_params.conn_type is MS_XCON_TYPE_LOCAL_BDL_RECORD");
           record_open_params.conn_type = MS_XCON_TYPE_LOCAL_BDL_RECORD;
        }
        else
        {

           record_open_params.conn_type = MS_XCON_TYPE_LOCAL_RECORD;
        }
#else
        record_open_params.conn_type = MS_XCON_TYPE_LOCAL_RECORD;
#endif
        record_open_params.open_params.rec_params.disk_path = (char *)path;
        record_open_params.open_params.rec_params.open_mode = mode;

        status = HDI2MSOpenItem(xconnection, record_open_params, NULL);

        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDI2MSOpenItem failed - Status = %d !! ", status);
            break;
        }

        if (FILE_LINEAR_APPEND == mode)
        {
            /* reuse the remux device if available */
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "Remux Reuse- Append Mode");

            is_remux_reuse = TRUE;
        }

        status = SHIM_PrepareRecord(xconnection,is_remux_reuse);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "SHIM_PrepareRecord failed - Status = %d !! ", status);
            break;
        }
    }while(FALSE);

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_EXIT, "Status = %d !! ", status);
    return status;
#endif
}
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
HDI_STATUS HDISHIM_OpenLiveFromUSBCAM(XCONNECTION xconnection,            TAG *tag_p)
{
    HDI_STATUS status = NOT_OK;
    SHIM_HDI2MS_OPEN_PARAMS open_params;
    DEVICE_NO  demuxDevice;
    DEVICE_NO demuxDevice_pb;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    PRODUCER_DEV_TYPE t_prod_dev_type;
    PRODUCER_DEV_SUB_TYPE t_prod_sub_type = PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;
    int  tschannelno_pb = 0;
    int  dmx_group_no_pb = 0;
    SHIM_DMX_TSCHANNEL       *tschannel_pb = NULL;

    HDI_STATUS retval = OK;
    
    do
    {
        if(XCONNECTION_INVALID == xconnection)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"Invalid XConnection !! ");
            break;
        }
        /*I need to ask which device number core will send for demux device
        How is core planning to pass second demux channel */
        status = COREResolveXconnectionXt(xconnection, &demuxDevice, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %u\n", status);
            return  NOT_OK;
        }

        if (NULL == tag_p)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"Invalid Path or Tag !! ");
            break;
        }

        status = COREGetProducerDevInfo(
                        xconnection,
                        &t_prod_dev_type,
                        &t_prod_sub_type );

        if (OK != status )
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR," xconnection :%d status:%d",xconnection,status);
            break;
        }
        else
        {
            PVR_DBG(FEATURE_PVR_RECORD,LOG_DEBUG_MSG," xconnection :%d status:%d t_prod_dev_type:%d t_prod_sub_type:%d",xconnection,status,t_prod_dev_type,t_prod_sub_type);
        }

        /* Perform Opening of record devices. */
        if( (status = shim_record_device_open(demuxDevice, FALSE, FALSE))!= NOT_OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "Record device open is successfull");
        }
        else
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Record device open not successfull");
            break;
        }

        /*Start USB CAM Playback Implementation*/
        retval = CoreResolveDemuxUsbCam (xconnection, &demuxDevice_pb);

        VALIDATE_DMX_TSCHANNEL_NO(demuxDevice_pb);
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(demuxDevice_pb, tschannelno_pb, dmx_group_no_pb);
        tschannel_pb = (shim_vdmx[dmx_group_no_pb].ts_channel + tschannelno_pb);
        tschannel_pb->isRouted = true;
        tschannel_pb->xconn = xconnection;
        xconnection_playback = xconnection;

        retval =  SHIM_ConfigureChunkInput_USBCAM ( tschannel_pb, demuxDevice_pb, xconnection,
                                                        x_prod_type, x_prod_dev_no,
                                                        x_cons_type, x_cons_dev_no);
           if ( OK != retval )
        {
           DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "SHIM_ConfigureChunkInput_USBCAM  failed");
           return retval;
        }

        if ( OK == status)
        {
            SHIM_HDI2MS_XCONN_DEVICE_INFO xconn_devices_info;

            xconn_devices_info.consumer = x_cons_dev_no;
            xconn_devices_info.cons_dev_type =x_cons_type;
            xconn_devices_info.demux = demuxDevice;
            xconn_devices_info.demux_usbcamplayback = demuxDevice_pb;
            xconn_devices_info.prepareItemCount = 1;
            xconn_devices_info.producer = x_prod_dev_no;
            xconn_devices_info.prod_dev_type = x_prod_type;

            open_params.conn_type = MS_XCON_TYPE_USB_CAM_LIVE;
            status = HDI2MSOpenItem(xconnection, open_params, &xconn_devices_info);
            if(status != OK)
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"HDISHIM_IPOpenPlayXt returned NOT_OK - Status = %d !! ", status);
                break;
            }

            status = HDI2MSPrepareItem(xconnection, xconn_devices_info);
            if(status != OK)
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "<critical> HDI2MSPrepareItem failed after HDI2MSOpenItem! Status = %d", status);
                *tag_p = (TAG)xconnection;
                break;
            }

            if((status = shim_record_device_prepare(demuxDevice))!= NOT_OK)
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "HDIOpenRecordXt: Record device configure is successfull");
            }
            else
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDIOpenRecordXt: Record device configure is not successfull");
                break;
            }

        }

        *tag_p = (TAG)xconnection;
    }while(FALSE);
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_EXIT," Status = %d Tag  :%d",status,*tag_p);
    return status;
}

HDI_STATUS HDISHIM_StartLiveFromUSBCAM(TAG *tag)
{
    HDI_STATUS status = NOT_OK;
    int no_components=MAX_RECORD_ITEMS,pid_count,dmx_group_no=0,tschannel_no=0;
    int remux_no=SHIM_INVALID_REMUX_ID;

    ESDESC pid_list[MAX_RECORD_ITEMS];
    DEVICE_NO            x_demux_dev_no;
    PRODUCER_DEV_TYPE    x_prod_type;
    DEVICE_NO            x_prod_dev_no;
    CONSUMER_DEV_TYPE    x_cons_type;
    DEVICE_NO            x_cons_dev_no;
    SHIM_DMX_REMUX *remux;

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", (XCONNECTION)tag);

    do
    {
        if(NULL == tag)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Invalid TAG !! ");
            status = PARAMETER_ERROR;
            break;
        }

        /* Perform Core resolve xconnection to get the demux number */
        status = COREResolveXconnectionXt( (XCONNECTION)tag,
                                                            &x_demux_dev_no,
                                                            &x_prod_type,
                                                            &x_prod_dev_no,
                                                            &x_cons_type,
                                                            &x_cons_dev_no);

        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, " COREResolveXconnectionXt returned %u", status);
            return  NOT_OK;
        }

        /* Check whether PID is configured if not then get it and perform the PID configuration. */
        if(shim_get_remux_tpid_config_list(x_demux_dev_no,&no_components,pid_list) == OK)
        {
            DMX_MAIN_FORMULATE_TSCHANNEL_NO(x_demux_dev_no, tschannel_no, dmx_group_no);

            remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
            if (SHIM_INVALID_REMUX_ID == remux_no)
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
                status = NOT_OK;
                break;
            }
            remux = shim_vdmx[dmx_group_no].remux_data + remux_no;

            if(remux->pidConfigure== 0x0 )/* If there are no components then setconsumer pid is done by core otherwise it is required */
            {
                for(pid_count=0; pid_count < remux->numTpids; pid_count++)
                {
                    status |= shim_config_remux_tpid(x_demux_dev_no,pid_list[pid_count].es_pid);
                    if(status != OK)
                    {
                        PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"shim_config_remux_tpid failed for pid =%d in HDIStartRecordXt ..\n",pid_list[pid_count].es_pid);
                        status = NOT_OK;
                    }
                    else
                    {
                        PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH,"shim_config_remux_tpid successfulfor pid=%d",pid_list[pid_count].es_pid);
                    }
                }

                if(status==OK)
                {
                    remux->pidConfigure=0x01;
                    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH,"All the pids are configured successfully");
                }
            }
            else
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH,"RemuxPids are already configured ..\n");
            }
        }
        else
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"No Tpids are available to set ");
            status = NOT_OK;
            break;
        }
        status = HDI2MSRunItem((XCONNECTION)tag);

        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDI2MSRunItem failed - Status = %d !! ", status);
            break;
        }
    }while(FALSE);
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_EXIT, "Status = %d !! ", status);
    return status;

}
HDI_STATUS HDISHIM_StopLiveFromUSBCAM(TAG *tag_p)
{
    HDI_STATUS status = NOT_OK;

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", (XCONNECTION)tag_p);
    do
    {
        if(NULL == tag_p)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Invalid TAG !! ");
            break;
        }

        status = HDI2MSStopItem((XCONNECTION)tag_p);

        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDI2MSStopItem returned NOT_OK - Status = %d !! ", status);
            break;
        }

    }while(FALSE);

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_EXIT,"Status : %d",status);
    return status;
}
HDI_STATUS HDISHIM_CloseLiveFromUSBCAM(TAG *tag_p)
{
    HDI_STATUS status = NOT_OK;
    MS_XCON_TYPE xconn_type;
    DEVICE_NO demuxDevice_pb;
    int  tschannelno_pb = 0;
    int  dmx_group_no_pb = 0;
    SHIM_DMX_TSCHANNEL       *tschannel_pb = NULL;
    DEVICE_NO            x_demux_dev_no;
    PRODUCER_DEV_TYPE    x_prod_type;
    DEVICE_NO            x_prod_dev_no;
    CONSUMER_DEV_TYPE    x_cons_type;
    DEVICE_NO            x_cons_dev_no;
    int dmx_group_no=0,tschannel_no=0;

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", (XCONNECTION)tag_p);
    do
    {
        if(NULL == tag_p)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Invalid TAG !! ");
            status = PARAMETER_ERROR;
            break;
        }

        if(HDI2MSGetItemType((XCONNECTION)tag_p, &xconn_type) != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Unable to get Xconn Type / Item Type !! ");
            status = OK;
            break;
        }

        status = HDI2MSCloseItem((XCONNECTION)tag_p);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDI2MSCloseItem failed - Status = %d !! ", status);
            break;
        }        

        /* Perform Core resolve xconnection to get the demux number */
        status = COREResolveXconnectionXt( (XCONNECTION)tag_p,
                                                            &x_demux_dev_no,
                                                            &x_prod_type,
                                                            &x_prod_dev_no,
                                                            &x_cons_type,
                                                            &x_cons_dev_no);

        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, " COREResolveXconnectionXt returned %u", status);
            return  NOT_OK;
        }
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(x_demux_dev_no, tschannel_no, dmx_group_no);
        status = shim_remux_release(tschannel_no, dmx_group_no);
        if (OK != status)
        {
            DEMUX_DBG(FEATURE_PVR_RECORD,DMX_ERR,"shim_remux_release failed. tschannel_no:%d dmx_group_no:%d", tschannel_no, dmx_group_no);
        }
        status = CoreResolveDemuxUsbCam((XCONNECTION)tag_p, &demuxDevice_pb);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, " CoreResolveDemuxUsbCam returned %u", status);
            return  NOT_OK;
        }

        VALIDATE_DMX_TSCHANNEL_NO(demuxDevice_pb);
        DMX_MAIN_FORMULATE_TSCHANNEL_NO(demuxDevice_pb, tschannelno_pb, dmx_group_no_pb);
        if(dmx_tschannel_close(demuxDevice_pb,(XCONNECTION)tag_p) != SHIM_DMX_OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "Error returned from dmx_tschannel_close");
            return NOT_OK;
        }
        tschannel_pb = (shim_vdmx[dmx_group_no_pb].ts_channel + tschannelno_pb);
        tschannel_pb->isRouted = false;

    }while(FALSE);

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_EXIT,"Status = %d !! ", status);
    return status;
}
#endif
HDI_STATUS HDISHIM_OpenRecordXt(XCONNECTION xconnection,
                           SHIM_OPEN_PARAMS *params,
                           TAG *tag_p)
{
#ifndef RECORD_SUPPORTED
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Status  : FEATURE_NOT_IMPLEMENTED");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = NOT_OK;
    SHIM_HDI2MS_OPEN_PARAMS record_open_params;
    SHIM_HDI2MS_XCONN_DEVICE_INFO xconn_devices_info;
    SHIM_HDI2MS_XCONN_DEVICE_INFO *p_xconn_devices_info = NULL;
    DEVICE_NO demux;
    DEVICE_NO producer;
    DEVICE_NO consumer;
    PRODUCER_DEV_TYPE prod_dev_type;
    CONSUMER_DEV_TYPE cons_dev_type;
    BOOLEAN is_remux_opened = FALSE;
    bool is_remux_reuse = FALSE;

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", xconnection);

    do
    {
        if(XCONNECTION_INVALID == xconnection)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Invalid xConnection !! ");
            status = PARAMETER_ERROR;
            break;
        }
        if((NULL == tag_p)
#ifndef ENABLE_BDL_SUPPORT
        || (NULL == params)
#endif
        )
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "Invalid PARAM or TAG !! ");
            status = PARAMETER_ERROR;
            break;
        }
        if(( params->open_params.rec_params.open_mode != FILE_LINEAR_NEW) && (params->open_params.rec_params.open_mode != FILE_LINEAR_APPEND))
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Invalid mode !! ");
            status = PARAMETER_ERROR;
            break;
        }
        *tag_p = (void *) xconnection;

        status = COREResolveXconnectionXt(xconnection, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "COREResolveXconnectionXt returned NOT_OK - Status = %d !! ", status);
            break;
        }
        else
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "COREResolveXconnectionXt returned OK - XConn = %d Demux = %d PT = %d Prod = %d CT = %d Cons = %d !! ",
                                                xconnection,
                                                demux,
                                                prod_dev_type,
                                                producer,
                                                cons_dev_type,
                                                consumer);
        }
        if (FILE_LINEAR_APPEND == params->open_params.rec_params.open_mode)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "Remux Reuse- Append Mode");
            is_remux_reuse = TRUE;
        }
#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT

        if ((is_remux_reuse == FALSE) || (shim_record_device_reuse(demux, xconnection) != OK))
        {
            shim_share_remux_device(demux, cons_dev_type, is_remux_reuse, &is_remux_opened);
        }

        p_xconn_devices_info = &xconn_devices_info;
        xconn_devices_info.producer = producer;
        xconn_devices_info.consumer = consumer;
        xconn_devices_info.demux = demux;
        xconn_devices_info.cons_dev_type = cons_dev_type;
        xconn_devices_info.prod_dev_type = prod_dev_type;
        xconn_devices_info.prepareItemCount = 0;
#endif /*SHIM_CONFIG_REMUX_SHARING_SUPPORT*/

        if (is_remux_opened == FALSE)
        {
            /* Perform Opening of record devices. */
            if( (status = shim_record_device_open(demux, is_remux_reuse, FALSE))!= NOT_OK)
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "Record device open is successfull");
            }
            else
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Record device open not successfull");
                break;
            }
        }


#ifdef ENABLE_BDL_SUPPORT
        if(NULL == params->open_params.rec_params.disk_path)
        {
           PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH,"record_open_params.conn_type is MS_XCON_TYPE_LOCAL_BDL_RECORD");
           record_open_params.conn_type = MS_XCON_TYPE_LOCAL_BDL_RECORD;
        }
        else
        {
           record_open_params.conn_type = MS_XCON_TYPE_LOCAL_RECORD;
        }
#else
        record_open_params.conn_type = MS_XCON_TYPE_LOCAL_RECORD;
#endif
        record_open_params.open_params.rec_params.disk_path = (char *)params->open_params.rec_params.disk_path;
        record_open_params.open_params.rec_params.open_mode = params->open_params.rec_params.open_mode;
        record_open_params.open_params.rec_params.content_encryption_type=params->open_params.rec_params.content_encryption_type;

        status = HDI2MSOpenItem(xconnection, record_open_params, p_xconn_devices_info);

        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDI2MSOpenItem failed - Status = %d !! ", status);
            break;
        }


        xconn_devices_info.producer = producer;
        xconn_devices_info.consumer = consumer;
        xconn_devices_info.demux = demux;
        xconn_devices_info.cons_dev_type = cons_dev_type;
        xconn_devices_info.prod_dev_type = prod_dev_type;
        xconn_devices_info.prepareItemCount = 1;

        status = HDI2MSPrepareItem(xconnection, xconn_devices_info);

        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDI2MSPrepareItem failed - Status = %d !! ", status);
            break;
        }

        if (is_remux_opened == FALSE)
        {
            if((status = shim_record_device_prepare(demux))!= NOT_OK)
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "HDIOpenRecordXt: Record device configure is successfull");
            }
            else
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDIOpenRecordXt: Record device configure is not successfull");
                break;
            }
        }

    }while(FALSE);

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_EXIT, "Status = %d !! ", status);
    return status;
#endif
}



static HDI_STATUS SHIM_PrepareRecord(XCONNECTION xconnection,bool is_remux_reuse)
{
#ifndef RECORD_SUPPORTED
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Status  : FEATURE_NOT_IMPLEMENTED");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = NOT_OK;

    SHIM_HDI2MS_XCONN_DEVICE_INFO xconn_device_info;
    DEVICE_NO demux, producer, consumer;
    PRODUCER_DEV_TYPE prod_dev_type;
    CONSUMER_DEV_TYPE cons_dev_type;

    BOOLEAN is_remux_shared = FALSE;

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERNAL_ENTRY,"XCon = %d  is_remux_reuse : %d", xconnection, is_remux_reuse);

    do
    {
        /* Demux has been routed - So this is OK */
        status = COREResolveXconnectionXt(xconnection, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "COREResolveXconnectionXt returned NOT_OK - Status = %d !! ", status);
            break;
        }
        else
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "COREResolveXconnectionXt returned OK - XConn = %d Demux = %d PT = %d Prod = %d CT = %d Cons = %d !! ",
                                                xconnection,
                                                demux,
                                                prod_dev_type,
                                                producer,
                                                cons_dev_type,
                                                consumer);
        }

#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT
        shim_share_remux_device(demux, cons_dev_type, &is_remux_shared);
        if (is_remux_shared == FALSE)
#endif /*SHIM_CONFIG_REMUX_SHARING_SUPPORT*/
        {
            /* Perform Opening of record devices. */
            if( (status = shim_record_device_open(demux, is_remux_reuse, FALSE))!= NOT_OK)
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "Record device open is successfull");
            }
            else
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Record device open not successfull");
                break;
            }
        }

        xconn_device_info.producer = producer;
        xconn_device_info.consumer = consumer;
        xconn_device_info.demux = demux;
        xconn_device_info.cons_dev_type = cons_dev_type;
        xconn_device_info.prod_dev_type = prod_dev_type;
        xconn_device_info.prepareItemCount = 1;

        status = HDI2MSPrepareItem(xconnection, xconn_device_info);

        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDI2MSPrepareItem failed - Status = %d !! ", status);
            break;
        }
        if (is_remux_shared == FALSE)
        {
            if( (status = shim_record_device_prepare(demux))!= NOT_OK)
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "HDIOpenRecordXt: Record device configure is successfull");
            }
            else
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDIOpenRecordXt: Record device configure is not successfull");
                break;
            }
        }

    }while (0);
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERNAL_EXIT, "Status = %d !! ", status);
    return status;
#endif
}

HDI_STATUS  HDISHIMPrepareRecordXt(TAG tag)
{
#ifndef ENABLE_BDL_SUPPORT
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = NOT_OK;
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", (XCONNECTION)tag);
    MS_XCON_TYPE xconn_type;

    do
    {
        if(NULL == tag)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Invalid TAG !! ");
            status = PARAMETER_ERROR;
            break;
        }

           if(HDI2MSGetItemType((XCONNECTION)tag, &xconn_type) != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Unable to get Xconn Type / Item Type !! ");
            status = OK;
            break;
        }

        /* Don't Call Media Streamer  if this is not a BDL record xconnection */
        if( xconn_type != MS_XCON_TYPE_LOCAL_BDL_RECORD)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Unexpected xconn type (%#x) for HDIPrepareRecordXt ",xconn_type);
            break;
        }


        /* is_remux_reuse flag shall always be true for BDL
           In the remux reset scenario CORE does not set the PIDS again, SHIM needs to identify the PIDS thats set before reset
           Since the PIDS are stored in the internal remux data structures, its necessary to identify and allocate the same REMUX device*/
        status = SHIM_PrepareRecord((XCONNECTION)tag, TRUE);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "SHIM_PrepareRecord failed - Status = %d !! ", status);
            break;
        }
    }while(0);
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERNAL_EXIT, "Status = %d !! ", status);
    return status;
#endif
}

HDI_STATUS  HDISHIMFreeRecordXt(TAG tag)
{
#ifndef ENABLE_BDL_SUPPORT
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = OK;
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", (XCONNECTION)tag);

    do
    {
        if(NULL == tag)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Invalid TAG !! ");
            status = PARAMETER_ERROR;
            break;
        }
        status = HDI2MSFreeItem((XCONNECTION)tag);
        if (status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDI2MSFreeItem () failed !! ");
            break;
        }

        PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "SUCCESS !! ");

    }while(0);
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_EXIT, "Status = %d !! ", status);

    return status;
#endif
}

HDI_STATUS HDIStartRecordXt(TAG tag)
{
#ifndef RECORD_SUPPORTED
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = NOT_OK;
    int no_components=MAX_RECORD_ITEMS,pid_count,dmx_group_no=0,tschannel_no=0;
    int remux_no=SHIM_INVALID_REMUX_ID;

    ESDESC pid_list[MAX_RECORD_ITEMS];
    DEVICE_NO            x_demux_dev_no;
    PRODUCER_DEV_TYPE    x_prod_type;
    DEVICE_NO            x_prod_dev_no;
    CONSUMER_DEV_TYPE    x_cons_type;
    DEVICE_NO            x_cons_dev_no;
    SHIM_DMX_REMUX *remux;

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", (XCONNECTION)tag);

    do
    {
        if(NULL == tag)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Invalid TAG !! ");
            status = PARAMETER_ERROR;
            break;
        }

        /* Perform Core resolve xconnection to get the demux number */
        status = COREResolveXconnectionXt( (XCONNECTION)tag,
                                                            &x_demux_dev_no,
                                                            &x_prod_type,
                                                            &x_prod_dev_no,
                                                            &x_cons_type,
                                                            &x_cons_dev_no);

        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, " COREResolveXconnectionXt returned %u", status);
            return  NOT_OK;
        }

        /* Check whether PID is configured if not then get it and perform the PID configuration. */
        if(shim_get_remux_tpid_config_list(x_demux_dev_no,&no_components,pid_list) == OK)
        {
            DMX_MAIN_FORMULATE_TSCHANNEL_NO(x_demux_dev_no, tschannel_no, dmx_group_no);

            remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;
            if (SHIM_INVALID_REMUX_ID == remux_no)
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
                status = NOT_OK;
                break;
            }
            remux = shim_vdmx[dmx_group_no].remux_data + remux_no;

            if(remux->pidConfigure== 0x0 )/* If there are no components then setconsumer pid is done by core otherwise it is required */
            {
                for(pid_count=0; pid_count < remux->numTpids; pid_count++)
                {
                    status |= shim_config_remux_tpid(x_demux_dev_no,pid_list[pid_count].es_pid);
                    if(status != OK)
                    {
                        PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"shim_config_remux_tpid failed for pid =%d in HDIStartRecordXt ..\n",pid_list[pid_count].es_pid);
                        status = NOT_OK;
                    }
                    else
                    {
                        PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH,"shim_config_remux_tpid successfulfor pid=%d",pid_list[pid_count].es_pid);
                    }
                }

                if(status==OK)
                {
                    remux->pidConfigure=0x01;
                    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH,"All the pids are configured successfully");
                }
            }
            else
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH,"RemuxPids are already configured ..\n");
            }
        }
        else
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"No Tpids are available to set ");
            status = NOT_OK;
            break;
        }

        status = HDI2MSRunItem((XCONNECTION)tag);

        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDI2MSRunItem failed - Status = %d !! ", status);
            break;
        }
    }while(FALSE);

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_EXIT, "Status = %d !! ", status);
    return status;
#endif
}

HDI_STATUS HDIStopRecordXt(TAG tag)
{
#ifndef RECORD_SUPPORTED
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = NOT_OK;

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", (XCONNECTION)tag);

    do
    {
        if(NULL == tag)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Invalid TAG !! ");
            break;
        }

        status = HDI2MSStopItem((XCONNECTION)tag);

        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDI2MSStopItem returned NOT_OK - Status = %d !! ", status);
            break;
        }

    }while(FALSE);

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_EXIT,"Status : %d",status);
    return status;
#endif
}

HDI_STATUS HDICloseFileXt(TAG tag)
{
#if (!defined(RECORD_SUPPORTED)) && (!defined(PLAYBACK_SUPPORTED)) /* Since this is a common function used for playback and record. */
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = NOT_OK;
    MS_XCON_TYPE xconn_type;

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", (XCONNECTION)tag);
    do
    {
        if(NULL == tag)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Invalid TAG !! ");
            status = PARAMETER_ERROR;
            break;
        }

        if(HDI2MSGetItemType((XCONNECTION)tag, &xconn_type) != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Unable to get Xconn Type / Item Type !! ");
            status = OK;
            break;
        }

        /* Don't Call Media Streamer  if this is a record xconnection */
        if( (xconn_type != MS_XCON_TYPE_LOCAL_RECORD)
#ifdef SHIM_SYNC_AND_GO_FEATURE
            && (MS_XCON_TYPE_TRANSFER_TO_NET != xconn_type )
#endif
#ifdef SHIM_IP_UDP_MULTICAST
            && (xconn_type != MS_XCON_TYPE_UDP_TO_DEMUX)
#endif
#ifdef ENABLE_BDL_SUPPORT
             && (xconn_type != MS_XCON_TYPE_LOCAL_BDL_RECORD)
#endif
#ifdef SHIM_LIVE_TO_NET_STREAMING
        &&(xconn_type!=MS_XCON_TYPE_LIVE_TO_NET)
        &&(xconn_type!=MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT)
#endif
        &&(xconn_type!=MS_XCON_TYPE_PLAYBACK_TO_NETWORK)
        &&(xconn_type!=MS_XCON_TYPE_PLAYBACK_TO_CD)
        )
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemConfigComponent for xcon:%d ,SHIM_HDI2MS_INVALID_COMPONENT,COMPONENT_REMOVE_ALL",(XCONNECTION)tag);
            status = HDI2MSItemConfigComponent((XCONNECTION)tag, SHIM_HDI2MS_INVALID_COMPONENT, SHIM_HDI2MS_ENCODING_INVALID, COMPONENT_REMOVE_ALL);
            if(status != OK)
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, " HDICloseFileXt() - HDI2MS_ItemConfigComponent returned %d", status);
                break;
            }
            else
            {
                PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "HDICloseFileXt() - HDI2MS_ItemConfigComponent returned %d", status);
            }
        }
        status = HDI2MSCloseItem((XCONNECTION)tag);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "HDI2MSCloseItem failed - Status = %d !! ", status);
            break;
        }

    }while(FALSE);

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_EXIT,"Status = %d !! ", status);
    return status;
#endif
}

HDI_STATUS HDISavePmtDataXt(XCONNECTION xconnection, USHORT data_length, UBYTE *pmt_data)
{
#ifndef RECORD_SUPPORTED
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = NOT_OK;

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d PMTLen = %d", (XCONNECTION)xconnection, data_length);

    do
    {
        if(XCONNECTION_INVALID == xconnection)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"Invalid xConnection !!! ");
            status = PARAMETER_ERROR;
            break;
        }

        if((data_length <= 0) || (NULL == pmt_data))
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR,"Datalength <= 0 or NULL pmt_data !!! ");
            status = PARAMETER_ERROR;
            break;
        }

        status = MS_StoreRecordingPrivateData(xconnection, data_length, pmt_data);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH,"MS_StoreRecordingPrivateData != OK - Status = %d !!! ", status);
            break;
        }

    }while(FALSE);

    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_INTERFACE_EXIT,"Status = %d !! ", status);
    return status;
#endif
}

HDI_STATUS HDISkipRecordXt (TAG handle, ULONG *last_written_offset_p, ULONG *last_buffered_offset_p)
{
    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR," Returning FEATURE_NOT_SUPPORTED ");
    return FEATURE_NOT_SUPPORTED;
}

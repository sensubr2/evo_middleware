/************************************************************
*  Copyright (c) 1995  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmvideo.c
*  Author              :  John Wood
*  Originated          :  17/01/96 16:07:21
*
*  Description         :  Video Component control and monitoring
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.38  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:54:52  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdifront.h"
#include "hdisectn.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apicontext.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "dvb.h"
#include "plbsvm.h"
#include "coredbg.h"
#include "core_cfg.h"
#include "drv_adapt.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "compctrl.h"
#include "svmvideo.h"
#include "svmnvram.h"
#include "svmopctl.h"
#include "file_hdl.h"

#ifdef ENABLE_DAI_SDK_SESSION
#include "api_dai_sdk.h"
#endif


/* api_video_stopped flag set in ActionStopVideoDecoding and cleared */
/* in ActionStartVideoDecoding to maintain state of current API selection */

/* Function prototypes */
static void GetVideoPid(MODULE *self, USHORT service_id, USHORT *es_pid);
static HDI_STATUS SetVideoPid(MODULE *self);
static HDI_STATUS StartVideo(MODULE *self);
static HDI_STATUS StopVideoFZB(MODULE *self);
static HDI_STATUS StopVideoFZF(MODULE *self);
static HDI_STATUS StopVideoDefault(MODULE *self);

STATUS GetCurrentFreezeFrameMode(VIDEO_STOP_MODES *mode, MODULE *self);

static struct ComponentControl f_video_control =
{
    SetVideoPid,
    StartVideo,
    StopVideoFZB,
    IsPidValidModule
};
static struct DecodeStatus decode_status =
{
    ComponentRunning,
    ComponentNotRunning
};
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
static struct UpdateMethods f_update_video_methods[XC_MAX_NUM_CONSUMERS];
static struct ModuleMethods f_video_methods[XC_MAX_NUM_CONSUMERS];
static struct VideoData f_video_data[XC_MAX_NUM_CONSUMERS];

static MODULE f_video_module[XC_MAX_NUM_CONSUMERS];

/*******************************************************************************
 *
 *  Function Name : InitSVMVideoModule
 *  Description   : Used to initialise Video module in SVM
 *  Arguments     : None
 *  Modifies      : f_video_module
 *  Returns       : Nothing
 *
 ******************************************************************************/
void InitSVMVideoModule(void)
{
    UBYTE module_indx;
    HDI_STATUS (*StopDecoding)(MODULE *self) = StopVideoFZB;
    struct VideoData video_data = {{0, 0, (ASPECT_RATIOS)0xFF, (FRAME_RATES)0xFF, (BOOLEAN)0}};

    for (module_indx= 0; module_indx < XC_MAX_NUM_CONSUMERS; module_indx++)
    {
        /*Populate Video Data in Video module structure*/
        f_video_data[module_indx] = video_data;
        f_video_module[module_indx].extra_module_data.video_data = &f_video_data[module_indx];

        /*Populate Video methods in Video module structure*/
        f_update_video_methods[module_indx].Pids   = UpdatePid;
        f_update_video_methods[module_indx].pids.GetDefault    = GetVideoPid;
        f_update_video_methods[module_indx].pids.Get           = GetVideoPid;
        f_video_methods[module_indx].Disable   = DisableModule;
        f_video_methods[module_indx].update    = &f_update_video_methods[module_indx];
        f_video_methods[module_indx].control   = &f_video_control;
        f_video_methods[module_indx].status    = &decode_status;
        f_video_module[module_indx].method = &f_video_methods[module_indx];
        f_video_module[module_indx].method->control->StopDecoding = StopDecoding;

        f_video_module[module_indx].type             = CT_VIDEO;
        f_video_module[module_indx].running_status   = CS_NOT_RUNNING;
        f_video_module[module_indx].pdc              = NULL;
        f_video_module[module_indx].current_es_pid           = NOT_PRESENT;
        f_video_module[module_indx].waiting_running_timeout  = VIDEO_RUNNING_MAX_WAIT;
        f_video_module[module_indx].stream_type              = MPEG_2_VIDEO;
        f_video_module[module_indx].component_tag            = 0;
        f_video_module[module_indx].api_component_enabled    = (UBYTE)TRUE;
        f_video_module[module_indx].timer_id                 = NULL_TIMER;
    }
}

/*******************************************************************************
 *
 *  Function Name : GetSVMVideoModule
 *  Description   : Returns pointer to Video module corresponding to module_indx
 *  Arguments     : module_indx
 *  Modifies      : None
 *  Returns       : MODULE *
 *
 ******************************************************************************/
MODULE * GetSVMVideoModule (UBYTE module_indx)
{
    /* This interface shall only be called during svmtask init*/
    MODULE *video_module = NULL;

    if(module_indx < XC_MAX_NUM_CONSUMERS)
    {
        video_module = &f_video_module[module_indx];
    }
    return video_module;
}

/*******************************************************************************
 *
 *  Function Name : SetVideoPid
 *  Description   : sets up parameters to call HDISetConsumerPids for decoding video
 *
 *  Parameters    : In: ptr to MODULE
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
static HDI_STATUS SetVideoPid(MODULE *self)
{
    ESDESC es_desc;
    HDI_STATUS status;
    UBYTE stream_type;
    UBYTE aac_type_byte;
    UBYTE ac3_type = 0;
    CORE_CONNECTION  *pcc = self->pdc->cons.pcc;
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif

    if(OK==ExtractStreamTypeFromPid(XCGetServiceId(pcc), &stream_type,&aac_type_byte, &ac3_type, self->current_es_pid, pcc->xconnection))
    {
        XCGetLock();
        self->stream_type = stream_type;
        XCFreeLock();
    }
    es_desc.es_pid = self->current_es_pid;
    /* Set the ES descriptor video type as appropriate */
    switch (self->stream_type)
    {
        case HEVC_VIDEO:
            es_desc.type = ESD_VIDEO_HEVC;
            break;

        case MPEG_4_VIDEO:
            es_desc.type = ESD_VIDEO_MPEG4;
            break;

        case MPEG_4_PART2_VIDEO:
            es_desc.type = ESD_VIDEO_MPEG4_P2;
            break;

        default:
            /* Before MPG4, everything was ESD_VIDEO, so default to this case */
            es_desc.type = ESD_VIDEO;
            break;
    }

    STREAM_FROM_VERTICAL_DEVICE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetVideoPid",
                                                                "Stream type[%x] ES PID[%x]",
                                                                 self->stream_type, self->current_es_pid));

#ifdef ENABLE_DAI_SDK_SESSION
    (void)XCONN_GetDAISessionCallback(&callback);
    if((callback != NULL) && (pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
    {
        data.xconn = pcc->xconnection;
        data.encoding_type = es_desc.type;
        data.stream_type = self->stream_type;
        data.es_pid = es_desc.es_pid;
        data.comp_type = CT_VIDEO;
        data.pcr_pid = pcc->pdemux->pcr_pid;
        callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_SELECT, data);
    }
#endif

    /* BEGIN_IRIS_LIVE */
    /* PURPOSE: To notify XCONN event with selected component info */
#ifdef IRIS_LIVE
    XCON_IRIS_HandleCompSelect(pcc, self->type,
                            es_desc.es_pid, es_desc.type,
                            self->stream_type);
#endif
    /* END_IRIS_LIVE */
#ifdef ENABLE_USBCAM_SUPPORT
    if(pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
    {
        status = HDISetConsumerPidsUsbCamXt(pcc->dev_no_usbcam, 1, &es_desc,USB_CAM_PLAY);
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetVideoPid","pcc->dev_no_usbcam=%d status %d",pcc->dev_no_usbcam,status));
    }
    else
#endif
    {
    /* CR 1273069 - IP PVR - Demux Sharing support */
    status = SetConsumerPids (pcc->pdemux->demux_device.dev_no,
                            pcc->xconnection,
                            1, &es_desc);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StartVideo
 *  Description   :  call HDIStartVideoXt for relevant video decoder
 *
 *  Parameters    : In: ptr to MODULE
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
static HDI_STATUS StartVideo(MODULE *self)
{
    HDI_STATUS          status = NOT_OK;
    CORE_CONNECTION     *pcc = self->pdc->cons.pcc;
    CONSUMER_DEV_TYPE   cons_dev_type;
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
#endif

    if(self->current_es_pid != NOT_PRESENT)
    {
        /*CQ780652
        * Core needs to identify whether is there any es pid for video
        * before sending driver request for video module.
        */
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StartVideo","self->current_es_pid=0X%x",self->current_es_pid));
        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 21-1", "Calling HDIStartVideoXt Xconnection %u", pcc->xconnection));

        /* BEGIN_IRIS_LIVE_SWESP_FIX_DECODER_START_STOP_ORDER */
        /* PURPOSE: In SWESP, start decoders after ClockPrimed with VIDEO first */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP_FIX)
        /* When SWESP enabled, dai-sdk will call HDIStartVideoXt on DAI services */
        if (!(XCIsLiveSubstitutionAvailable(self->pdc->cons.pcc->xconnection)))
        {
            status = HDIStartVideoXt(self->pdc->cons.cons_device.dev_no);
        }
        else
        {
            /* In SWEP platform, For DAI enabled service decoder start will be
             * called from IRIS-SDK. So keep status as OK to proceed further.
             */
            status = OK;
        }
#else
        status = HDIStartVideoXt(self->pdc->cons.cons_device.dev_no);
#endif
        /* END_IRIS_LIVE_SWESP_FIX_DECODER_START_STOP_ORDER */

        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 21-2", "HDIStartVideoXt returned Xconnection %u", pcc->xconnection));

        ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);

        if((IsCCVBIReinsertionEnabled() == TRUE)&& (cons_dev_type == CDT_DECODER))
        {
            /* Enable VBI reinsertion of 608 Closed Caption Data */
            if(OK != HDISetClosedCaptioningModeXt(self->pdc->cons.cons_device.dev_no , TRUE))
            {
                XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StartVideo","HDISetClosedCaptioningModeXt Failed"));
            }
        }

#ifdef ENABLE_DAI_SDK_SESSION
        if (OK == status)
        {
            (void)XCONN_GetDAISessionCallback(&callback);
            if ((callback != NULL) && (self->pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING))
            {
                data.xconn = self->pdc->cons.pcc->xconnection;
                data.xconn_type = XCONNTYPE_LIVE_VIEWING;
                data.comp_type = self->type;
                data.comp_control = E_XCONN_DAI_SESSION_CONTROL_START;
                callback(E_XCONN_DAI_SESSION_EVENT_ON_COMP_CONTROL, data);
            }
        }
#endif /* ENABLE_DAI_SDK_SESSION */

        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: XCONN event needed by IRIS-WRAPPER to start injection in SWESP/SWTSP */
#ifdef IRIS_LIVE
        if (OK == status)
        {
            XCON_IRIS_HandleStartDecoding(self->pdc->cons.pcc, self->type);
        }
#endif
        /* END_IRIS_LIVE */
    }
    else
    {
        XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StartVideo","es_pid is not present."));
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetPreferedVideoPid
 *  Description   : extracts  pid of the video stream if any
 *
 *  Parameters    : In: ptr to section, out ptr to es_pid & component_tag,
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void GetPreferedVideoPid(UBYTE *section, USHORT *es_pid,UBYTE *component_tag)
{
    do
    {
        if (GetEsPidFromSectionData(section, MPEG_4_VIDEO, es_pid, component_tag) == OK)
        {
            break;
        }
        if (GetEsPidFromSectionData(section, MPEG_2_VIDEO, es_pid, component_tag) == OK)
        {
            break;
        }
        if (GetEsPidFromSectionData(section, MPEG_1_VIDEO, es_pid, component_tag) == OK)
        {
            break;
        }
        if (GetEsPidFromSectionData(section, HEVC_VIDEO, es_pid, component_tag) == OK)
        {
            break;
        }
        if (GetEsPidFromSectionData(section, MPEG_4_PART2_VIDEO, es_pid, component_tag) == OK)
        {
            break;
        }
    }while(0);

}

/*******************************************************************************
 *
 *  Function Name : GetVideoPid
 *  Description   : extracts  pid of the video stream if any
 *
 *  Parameters    : In: ptr to MODULE, service_id, *es_pid,
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

static void GetVideoPid(MODULE *self, USHORT service_id, USHORT *es_pid)
{
    UBYTE component_tag;

    if (ExtractEsPid(service_id, MPEG_4_VIDEO, es_pid, &component_tag, self->pdc->cons.pcc->xconnection) != OK)
    {
        /* if a pid not found for MPEG4 video try again for MPEG2 video */
        if (ExtractEsPid(service_id, MPEG_2_VIDEO, es_pid, &component_tag, self->pdc->cons.pcc->xconnection) != OK)
        {
            /* if a pid not found for MPEG2 video try again for MPEG1 video */
            if (ExtractEsPid(service_id, MPEG_1_VIDEO, es_pid, &component_tag, self->pdc->cons.pcc->xconnection) != OK)
            {
                /* if a pid not found for MPEG1 video try again for HEVC video */
                if (ExtractEsPid(service_id, HEVC_VIDEO, es_pid, &component_tag, self->pdc->cons.pcc->xconnection) != OK)
                {
                    /* if a pid not found for HEVC video try again for MPEG_4_PART2_VIDEO video */
                    if (ExtractEsPid(service_id, MPEG_4_PART2_VIDEO, es_pid, &component_tag, self->pdc->cons.pcc->xconnection) != OK)
                    {
                       /*
                        * THE SELECTED SERVICE DOES NOT INCLUDE A VIDEO COMPONENT
                        * the multi-standard display remains configured for display of the last
                        * successfully decoded video stream. In order to force the TV display into the
                        * default line standard, as set with APISetDefLineStandard(), we need to call
                        * SetDefaultVideoStatus().
                        */
                        /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
                        SetDefaultVideoStatus(self);
                    }
            }
        }
    }
}
}


/*******************************************************************************
 *
 *  Function Name : SetVideoStopMode
 *  Description   :   Sets video stop mode relevant to the given video module
 *
 *  Parameters    : In: video_stop_mode, xconnection
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void SetVideoStopMode(VIDEO_STOP_MODES video_stop_mode, XCONNECTION xconn)
{
    CORE_CONNECTION *pcc = NULL;
    XC_DECODER_CONSUMER *dec_cons = NULL;
    MODULE *video_mod = NULL;

    XCGetLock();

    if (XCGetCoreConnection(xconn, &pcc) == OK)
    {
        if(pcc->state > XC_PENDING)
        {
            dec_cons = XCGetDecoderConsumer(pcc);
            video_mod = dec_cons->modules[CT_VIDEO];
        }
        else
        {
            /* if xconnection is in pending state, get video module for decoder id 0 */
            video_mod = XCGetVideoModule(0);
        }

        if(NULL != video_mod)
        {
            switch (video_stop_mode)
            {
                case FZ_FRAME:
                    video_mod->method->control->StopDecoding = StopVideoFZF;
                    break;
                case FZ_BLACK:
                    video_mod->method->control->StopDecoding = StopVideoFZB;
                    break;
                case FZ_DEFAULT:
                    video_mod->method->control->StopDecoding = StopVideoDefault;
                    break;
                default:
                    /* do nothing */
                break;
            }
        }
    }

    XCFreeLock();
    return;
}
/*******************************************************************************
 *
 *  Function Name :   SetXconnVideoStopMode
 *  Description   :   Sets video stop mode relevant to the given xconnection
 *                    associated to the video module
 *                    It is different from SetVideoStopMode that here we set
 *                    the stop mode only if the xconnection is configured fully
 *
 *  Parameters    : In: video_stop_mode, pcc associated with the xconn
 *  Changes       :
 *  Returns       : OK, NOT_OK , ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS SetXconnVideoStopMode(VIDEO_STOP_MODES video_stop_mode, CORE_CONNECTION *pcc)
{
    MODULE *video_mod = NULL;
    STATUS status  = NOT_OK;
    XC_DECODER_CONSUMER *dec_cons;
    XCGetLock();

    if (pcc)
    {
        /* get the video module from the consumer if it is configured only */
        if(pcc->state > XC_PENDING)
        {
            dec_cons = XCGetDecoderConsumer(pcc);
            video_mod = dec_cons->modules[CT_VIDEO];
        }

        if(NULL != video_mod)
        {
            switch (video_stop_mode)
            {
                case FZ_FRAME:
                    video_mod->method->control->StopDecoding = StopVideoFZF;
                    status = OK;
                    break;
                case FZ_BLACK:
                    video_mod->method->control->StopDecoding = StopVideoFZB;
                    status = OK;
                    break;
                case FZ_DEFAULT:
                    video_mod->method->control->StopDecoding = StopVideoDefault;
                    status = OK;
                    break;
                default:
                    status = ILLEGAL_PARAMETER;
                    break;
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    XCFreeLock();

    XCONN_LEVEL2_DBG((CORE_SEVERITY_EXIT,
                      INS_FILE_LINE,"SetXconnVideoStopMode",
                      "Returns status = %d",status));

    return status;
}

/***************************************************************************
 Name:          ActionStopVideoDecoding
 Function:      Halt further decoding of the video & audio stream.

 Parameters:    None.
 Changes:       Module activity state and PID value held.
 Returns:       Success.
 ***************************************************************************/

STATUS ActionStopVideoDecoding(void *payload)
{
    SVM_PL_STOP_VIDEO_DECODING *video = payload;
    CORE_CONNECTION *pcc;
    MODULE * audio_mod, *video_mod;
    XC_DECODER_CONSUMER *dec_cons = NULL;
    STATUS status = NOT_OK;

    if ((XCGetCoreConnection(video->xconnection, &pcc) == OK))
    {
        if( (XCONNTYPE_LIVE_VIEWING == pcc->conn_type) ||
            (XCONNTYPE_PLAYBACK == pcc->conn_type) ||
            (XCONNTYPE_NETWORK_FILE_PLAYBACK == pcc->conn_type) ||
            (XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE == pcc->conn_type) ||
            (XCONNTYPE_VOD_PLAYBACK == pcc->conn_type))
        {
            SetVideoStopMode(video->stop_mode, video->xconnection);
            if (pcc->state > XC_PENDING)
            {
                dec_cons = XCGetDecoderConsumer(pcc);
                /*CQ 81953 - Check xconnection state before calling SetVideoStopMode*/
                /* temporarily set stop mode to mode specified in payload */
                /* to be reset in ActionStartVideoDecoding */
                audio_mod = dec_cons->modules[CT_AUDIO];
                video_mod = dec_cons->modules[CT_VIDEO];

                /* Disable api component status irrespective of the XConnection staus */
                /* The API status needs to be updated even if the video is not running */
                /* This would result in retaining the API status till the next status change request */

                XCGetLock();
                if(NULL  != audio_mod)
                {
                    audio_mod->api_component_enabled = (UBYTE)FALSE;
                }
                if(NULL  != video_mod)
                {
                    video_mod ->api_component_enabled = (UBYTE)FALSE;
                }
                XCFreeLock();

                /* BEGIN_IRIS_LIVE_SWESP_FIX_DECODER_START_STOP_ORDER */
                /* PURPOSE: In SWESP, stop VIDEO decoder before AUDIO */
                /*
                 * For SWESP where decoder running in memory mode need video decoding
                 * to stop before audio decoding
                 */
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP_FIX)
                if(pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
                {
                    status = RequestToStopDecoding(video_mod);
                    RequestToStopDecoding(audio_mod);
                }
                else
#endif
                /* END_IRIS_LIVE_SWESP_FIX_DECODER_START_STOP_ORDER */
                {
                    RequestToStopDecoding(audio_mod);
                    status = RequestToStopDecoding(video_mod);
                }
  #ifndef COMP_ENABLE_NEW_HANDLING
                /* Notify CA with new list of PIDs */
                UpdateCaSystem(pcc->xconnection);
  #endif /* COMP_ENABLE_NEW_HANDLING */
            }
            else
            {
                /* stop audio/video decoding when xconnection is pending */
                status = XCSetAVComponentAPIState (FALSE);
            }
        }
#ifdef COMP_ENABLE_NEW_HANDLING
        else
        {
            /* with the new handling update module status even the xconn is not valid. */
            status = XCSetAVComponentAPIState (FALSE);
        }
#endif /* COMP_ENABLE_NEW_HANDLING */
    }
#ifdef COMP_ENABLE_NEW_HANDLING
    else
    {
        /**/
        status = XCSetAVComponentAPIState (FALSE);
    }
#endif /* COMP_ENABLE_NEW_HANDLING */
    return(status);
}

/***************************************************************************
 Name:          ActionStopAudioVideoInternal
 Function:      Stop decoding of audio and video on request.

 Parameters:    void *payload.
 Returns:       STATUS.
 ***************************************************************************/

STATUS ActionStopAudioVideoInternal(void *payload)
{
    STATUS                          status = NOT_OK;
    SVM_PL_STOP_VIDEO_DECODING      *stop_video = payload;
    CORE_CONNECTION                 *pcc;
    XC_DECODER_CONSUMER             *dec_cons = NULL;

    if ((status = XCGetCoreConnection(stop_video->xconnection, &pcc)) == OK)
    {
        if( (XCONNTYPE_LIVE_VIEWING == pcc->conn_type) ||
            (XCONNTYPE_PLAYBACK == pcc->conn_type) ||
            (XCONNTYPE_NETWORK_FILE_PLAYBACK == pcc->conn_type) ||
            (XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE == pcc->conn_type) ||
            (XCONNTYPE_VOD_PLAYBACK == pcc->conn_type))
        {
            if (pcc->state > XC_PENDING)
            {
                SetVideoStopMode(stop_video->stop_mode, stop_video->xconnection);
                if((dec_cons = XCGetDecoderConsumer(pcc)) != NULL)
                {
                    status = RequestToStopDecoding(dec_cons->modules[CT_AUDIO]);
                    status = RequestToStopDecoding(dec_cons->modules[CT_VIDEO]);
                }
                else
                {
                    status = NOT_OK;
                }
            }
        }
    }

    return status;
}

/***************************************************************************
 *  Function Name : ActionStartVideoDecoding
 *  Description   : Activate decoding of the video stream.
 *
 *  Parameters:   : payload.
 *  Changes:      :
 *  Returns:      : Status
 ***************************************************************************/

STATUS ActionStartVideoDecoding(void *payload)
{
    VIDEO_STOP_MODES default_stop_mode;
    CORE_CONNECTION *pcc;
    SVM_PL_START_VIDEO_DECODING *start_video_decode;
    MODULE *video_mod, *audio_mod;
    XC_DECODER_CONSUMER *dec_cons = NULL;
    STATUS status = NOT_OK;
    BOOLEAN do_start_decoding = TRUE;

    start_video_decode = payload;
    if(XCGetCoreConnection(start_video_decode->xconnection, &pcc) == OK)
    {
        if((XCONNTYPE_LIVE_VIEWING == pcc->conn_type) ||
           (XCONNTYPE_PLAYBACK == pcc->conn_type) ||
           (XCONNTYPE_NETWORK_FILE_PLAYBACK == pcc->conn_type) ||
           (XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE == pcc->conn_type) ||
           (XCONNTYPE_VOD_PLAYBACK == pcc->conn_type))
        {
            /*CQ 81953 - Check xconnection state before calling SetVideoStopMode*/
            /* restore default video stop mode */
            if (pcc->state > XC_ESTABLISHED)
            {
                dec_cons = XCGetDecoderConsumer(pcc);
                audio_mod = dec_cons->modules[CT_AUDIO];
                video_mod = dec_cons->modules[CT_VIDEO];
                XCGetLock();
                if(NULL  != audio_mod)
                {
                    audio_mod->api_component_enabled = (UBYTE)TRUE;
                }
                if(NULL  != video_mod)
                {
                    video_mod ->api_component_enabled = (UBYTE)TRUE;
                }
                XCFreeLock();
#ifdef ENABLE_PVR_WITH_DRM
                if((XCONNTYPE_PLAYBACK == pcc->conn_type) && !(XCIsContentAuthorisedForDecoding(pcc)))
                {
                    do_start_decoding = FALSE;
                }
#endif

/* BEGIN_IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH */
/* PURPOSE: Start Decoder only after getting CA Authorization */
                /* In case of DVR Off along with PMT cache, start module shouldn't
                 * called before getting valid control word status from CA
                 */
#if defined(AVOID_DECODER_START_WITHOUT_CA_STATUS) || defined(IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH)
                if( (do_start_decoding) && ( audio_mod->running_status != CS_AWAITING_CW_VALID)
                                        && ( video_mod->running_status != CS_AWAITING_CW_VALID) &&
                                           ( audio_mod->running_status != CS_RUNNING) &&
                                           ( video_mod->running_status != CS_RUNNING))
#else
                if(do_start_decoding)
#endif /* AVOID_DECODER_START_WITHOUT_CA_STATUS */
/* END_IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH */
                {
                    GetFreezeFrameMode(&default_stop_mode);
                    SetVideoStopMode(default_stop_mode, start_video_decode->xconnection);
                    /*
                     * For SWESP where decoder running in memory mode need video decoding
                     * to start before audio decoding
                    */
#ifdef FEATURE_DAI_SDK_SWESP
                if(pcc->conn_type == XCONNTYPE_LIVE_VIEWING)
                {
                    status = RequestToStartDecoding(video_mod);
                    RequestToStartDecoding(audio_mod);
                }
                else
#endif /*FEATURE_DAI_SDK_SWESP*/
                {
                    RequestToStartDecoding(audio_mod);
                    status = RequestToStartDecoding(video_mod);
                }

#ifndef COMP_ENABLE_NEW_HANDLING
                    /* Notify CA with new list of PIDs */
                    UpdateCaSystem(pcc->xconnection);
#endif /* COMP_ENABLE_NEW_HANDLING */
                }
                else
                {
                    /*we come here because DRM license is not yet set.
                    Will need to call start module whenever the license is set*/
                    status = XCSetAVComponentAPIState (TRUE);

/* BEGIN_IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH */
/* PURPOSE: Start Decoder only after getting CA Authorization */
#if defined(AVOID_DECODER_START_WITHOUT_CA_STATUS) || defined(IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH)
                    {
                        UBYTE loop = 0;

                        for (loop = CT_VIDEO; loop <= CT_AUDIO; loop ++)
                        {
                            if ((dec_cons->modules[loop]->running_status != CS_RUNNING) &&
                                (dec_cons->modules[loop]->running_status != CS_WAITING_RUNNING) &&
                                (dec_cons->modules[loop]->running_status != CS_RUNNING_TIMEOUT))
                            {
                                UpdateComponentStatus(dec_cons->modules[loop],
                                                    CS_AWAITING_CW_VALID);
                            }
                        }
                    }
#else
                    UpdateComponentStatus(audio_mod, CS_AWAITING_CW_VALID);
                    UpdateComponentStatus(video_mod, CS_AWAITING_CW_VALID);
#endif /* AVOID_DECODER_START_WITHOUT_CA_STATUS */
/* END_IRIS_LIVE_FIX_DECODE_START_AFTER_CAAUTH */

                }
            }
            else
            {
                /* start audio/video decoding when xconnection is pending */
                status = XCSetAVComponentAPIState (TRUE);
            }
        }
#ifdef COMP_ENABLE_NEW_HANDLING
        else
        {
            status = XCSetAVComponentAPIState (TRUE);
        }
#endif /* !COMP_ENABLE_NEW_HANDLING */
    }
#ifdef COMP_ENABLE_NEW_HANDLING
    else
    {
        status = XCSetAVComponentAPIState (TRUE);
    }
#endif /* COMP_ENABLE_NEW_HANDLING */

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : VideoRunning
 *  Description   : Function called in svmopctrl.c to signal that video decoder
 *                    has started or has stopped decoding video.
 *
 *  Parameters    :    BOOLEAN video_running
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void VideoRunning(BOOLEAN video_running, MODULE *video_mod)
{

    /* this is ultimately called by the drivers. This routine eventually results in EOF/BOF */
    /* being raised to the PSC */

    /* Notify playback task */
    if ((video_mod->pdc->cons.pcc->conn_type == XCONNTYPE_PLAYBACK)
    || (video_mod->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
    || (video_mod->pdc->cons.pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    || (XCIsIPCPlayback(video_mod->pdc->cons.pcc) == TRUE)
#endif /*ENABLE_MEDIA_GATEWAY_CLIENT*/
    )
    {
        if (video_running)
        {
            PlbNewVideoStatus(video_mod->pdc->cons.pcc->xconnection, PLAYBACK_ES_RUNNING);
        }
        else
        {
            PlbNewVideoStatus(video_mod->pdc->cons.pcc->xconnection, PLAYBACK_ES_STOPPED);
        }
    }
    ProcessDecodeStatus(video_mod, video_running);
}


/*******************************************************************************
 *
 *  Function Name : StopVideoFZB
 *  Description   :  calls driver function to stop video in FZB mode
 *
 *  Parameters    : ptr to MODULE
 *  Changes       :
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/

HDI_STATUS StopVideoFZB(MODULE *self)
{
    CORE_CONNECTION     *pcc = self->pdc->cons.pcc;
    CONSUMER_DEV_TYPE   cons_dev_type;

    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
    if ((IsCCVBIReinsertionEnabled() == TRUE) && (cons_dev_type == CDT_DECODER))
    {
        /* Disable VBI reinsertion of 608 Closed Caption Data */
        if(OK != HDISetClosedCaptioningModeXt(self->pdc->cons.cons_device.dev_no, FALSE))
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StopVideoFZB","HDISetClosedCaptioningModeXt Failed"));
        }
    }

    return(HDIStopVideoXt(self->pdc->cons.cons_device.dev_no, FZ_BLACK));
}


/*******************************************************************************
 *
 *  Function Name : StopVideoFZF
 *  Description   :  calls driver function to stop video in FZF mode
 *
 *  Parameters    : ptr to MODULE
 *  Changes       :
 *  Returns       : hdi_status
 *
 ******************************************************************************/

HDI_STATUS StopVideoFZF(MODULE *self)
{
    CORE_CONNECTION     *pcc = self->pdc->cons.pcc;
    CONSUMER_DEV_TYPE   cons_dev_type;

    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
    if ((IsCCVBIReinsertionEnabled() == TRUE) && (cons_dev_type == CDT_DECODER))
    {
        /* Disable VBI reinsertion of 608 Closed Caption Data */
        if(OK != HDISetClosedCaptioningModeXt(self->pdc->cons.cons_device.dev_no, FALSE))
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StopVideoFZF","HDISetClosedCaptioningModeXt Failed"));
        }
    }

    return(HDIStopVideoXt(self->pdc->cons.cons_device.dev_no, FZ_FRAME));
}

/*******************************************************************************
 *
 *  Function Name : StopVideoDefault
 *  Description   :  calls driver function to stop video in default mode
 *
 *  Parameters    : ptr to MODULE
 *  Changes       :
 *  Returns       : hdi_status
 *
 ******************************************************************************/

HDI_STATUS StopVideoDefault(MODULE *self)
{
    CORE_CONNECTION     *pcc = self->pdc->cons.pcc;
    CONSUMER_DEV_TYPE   cons_dev_type;

    ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
    if ((IsCCVBIReinsertionEnabled() == TRUE) && (cons_dev_type == CDT_DECODER))
    {
        /* Disable VBI reinsertion of 608 Closed Caption Data */
        if(OK != HDISetClosedCaptioningModeXt(self->pdc->cons.cons_device.dev_no, FALSE))
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"StopVideoDefault","HDISetClosedCaptioningModeXt Failed"));
        }
    }

    return(HDIStopVideoXt(self->pdc->cons.cons_device.dev_no, FZ_DEFAULT));
}

/*******************************************************************************
 *
 *  Function Name : SetFreezeFrameMode
 *  Description   : Updates stop mode used when not decoding video ES.
 *
 *  Parameters    : VIDEO_STOP_MODES mode
 *  Changes       : Stop mode held in NVRAM.
 *  Returns       : OK, NOT_OK, PARAMETER_ERROR, NVRAM_WRITE_FAIL
 *
 ******************************************************************************/
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
STATUS SetFreezeFrameMode(VIDEO_STOP_MODES stop_mode)
{
    HDI_STATUS      status = NOT_OK;
    HDI_STATUS (*StopDecoding_Func)(MODULE *self) = StopVideoDefault;
    UBYTE module_indx;

    if ((status = HDISetDefaultStopModeXt(stop_mode)) == OK)
    {
        /* store new mode in cache */
        status = SetDefaultFreezeFrameMode(stop_mode);
    }
    switch(stop_mode)
    {
        case FZ_FRAME:
             StopDecoding_Func = StopVideoFZF;
        break;

        case FZ_BLACK:
             StopDecoding_Func = StopVideoFZB;
        break;

        default:
             StopDecoding_Func = StopVideoDefault;
        break;
    }
    for (module_indx= 0; module_indx< XC_MAX_NUM_CONSUMERS; module_indx++)
    {
        f_video_module[module_indx].method->control->StopDecoding = StopDecoding_Func;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : GetCurrentFreezeFrameMode
 *  Description   : Obtains stop mode used when not decoding video ES.
 *
 *  Parameters    : VIDEO_STOP_MODES mode
 *  Changes       :
 *  Returns       : OK, NOT_OK, PARAMETER_ERROR, NVRAM_WRITE_FAIL
 *
 ******************************************************************************/
STATUS GetCurrentFreezeFrameMode(VIDEO_STOP_MODES *mode, MODULE *video_mod)
{
        if (video_mod->method->control->StopDecoding == StopVideoFZF)
        {
             *mode = FZ_FRAME;
        }
        else if (video_mod->method->control->StopDecoding == StopVideoFZB)
        {
            *mode = FZ_BLACK;
        }
        else
        {
            *mode = FZ_DEFAULT;
        }

    return OK;
}


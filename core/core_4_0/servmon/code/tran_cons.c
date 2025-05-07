/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 4.0
*  Task/Module Name    :  Service Monitor
*  File Name           :  tran_cons.c
*  Author              :
*  Originated          :
*
*  Description         :  Contains functions which implement transcoder consumer.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*Ansi includes*/
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"
#include "hdivideo.h"
#include "hdidemux.h"
#include "hdishim_common.h"
#include "hdishim_transcoder.h"
#include "shimip.h"
/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apicontext.h"
#include "apisienq.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "coredbg.h"
#include "database.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "sienq.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "compctrl.h"

/* Intramodule includes*/
#include "svm_trans.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "dec_cons.h"
#include "context.h"
#include "transcoder.h"
#include "tran_cons.h"
#include "svmdrm.h"

#ifdef ENABLE_PVR_WITH_DRM
#include "file_hdl.h"
#endif

#ifdef ENABLE_CONTENT_STREAMING
#define MAX_TRANSCODER_CONSUMER     MAX_NUMBER_OF_TRANSCODER_SESSIONS


XC_TRANSCODER_CONSUMER  xc_transcoders[MAX_TRANSCODER_CONSUMER];

void XCTranscoderInitConstruct(XC_TRANSCODER_CONSUMER *ptc, DEVICE_NO index);
STATUS XCUnLinkTranscoderFromDecoder(DEVICE_NO transcoder);
static STATUS XCTranscoderConfig(XC_CONSUMER * pcons);
static void XCTranscoderAllocate (XC_CONSUMER * pcons);
static STATUS XCTranscoderRun (XC_CONSUMER * pcons);
static STATUS XCTranscoderStopRun (XC_CONSUMER * pcons);
static void XCTranscoderEnd (XC_CONSUMER * pcons);
static void XCTranscoderNotifyNewPmt (XC_CONSUMER * pcons);
static STATUS XCTranscoderCARun (XC_CONSUMER * pcons, USHORT elementary_pid);
static STATUS XCTranscoderCAStop (XC_CONSUMER * pcons, USHORT elementary_pid);
static STATUS XCTranscoderGetCompInfo(XC_CONSUMER * pcons, MW_XSTREAM_TYPE  psc_stream_type,
                                        COMPONENT_STATUS *comp_status, USHORT *pid);
/*******************************************************************************
 *
 *  Function Name : XCTranscoderInitMethods
 *  Description   : Initialises Function pointers for Transcoder
 *
 *  Parameters    :
 *        CONSUMER_CLASS *: pointer to the structure to be initialised.
 *  Changes       :
 *        None.
 *  Returns       :
 *        None.
 *
 ******************************************************************************/
void XCTranscoderInitMethods(CONSUMER_CLASS * cons_class)
{
    /* Initialise internal consumer methods */
    cons_class->config = XCTranscoderConfig;
    cons_class->allocate = XCTranscoderAllocate;
    cons_class->xconn_run = XCTranscoderRun;
    cons_class->xconn_stop = XCTranscoderStopRun;
    cons_class->end = XCTranscoderEnd;
    cons_class->ca_run = XCTranscoderCARun;
    cons_class->ca_stop = XCTranscoderCAStop;
    cons_class->cons_notify_new_pmt = XCTranscoderNotifyNewPmt;
    cons_class->get_comp_info = XCTranscoderGetCompInfo;
}

/*******************************************************************************
 *
 *  Function Name : XCTranscoderInitConstruct
 *  Description   : Initialises pointers to XC_TRANSCODER_CONSUMER structure
 *                  member functions.
 *
 *  Parameters    :
 *      XC_TRANSCODER_CONSUMER *: pointer to the structure to be initialised.
 *  Changes       :
 *      None.
 *  Returns       :
 *      None.
 *
 ******************************************************************************/
void XCTranscoderInitConstruct(XC_TRANSCODER_CONSUMER *ptc, DEVICE_NO index)
{
    XCGetLock();

    ptc->cons.cons_device.dev_no = index;
    ptc->cons.ca_enable_service     = CA_EnableServiceContentStreaming;

    /* Set initial state of this consumer as RES_UNALLOCATED */
    ptc->cons.cons_device.dev_state = DEVICE_UNALLOCATED;

    /*
     * Transcoder device is a logical group of devices.
     * So consumer device type is decided based on the
     * xconnection on with the transcoder device is used
     */
    ptc->cons.cons_device.dev_type      = DEVICE_TYPE_TRANSCODER;
    ptc->cons.cons_device.dev_sub_type  = DEVICE_TRANSCODER_DRM_TO_NETWORK;
    ptc->dec_cons       = NULL;

    XCFreeLock();
}


/*******************************************************************************
 *
 *  Function Name : XCTranscoderConfig
 *  Description   : Initialise the Transcoder device
 *
 *  Parameters    :
 *          XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       :
 *          None
 *  Returns       :
 *          STATUS: indicate if transcoder has been properly initialised.
 *
 ******************************************************************************/
static STATUS XCTranscoderConfig (XC_CONSUMER *pcons)
{
    HDI_STATUS hdi_status = NOT_OK;

    STATUS status = NOT_OK;
    XC_TRANSCODER_CONSUMER  *ptc;
    CONTEXT *pContext = NULL;
    CONSUMER_CLASS *cons_class;

    XSTATUS (*xconn_notify_connected)(ULONG xconn,XCONN_CONNECT_RESULT reason);

#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    ptc = (XC_TRANSCODER_CONSUMER *)pcons;

    if(pcons->cons_device.dev_state == DEVICE_UNALLOCATED)
    {
        if (ptc->dec_cons != NULL)
        {
            /*
             * Any failure in the decoder config is reported to the corresponding
             * clients by the decoder consumer.
             */
            (void)RESGetConsumerClass(DEVICE_TYPE_DECODER, &cons_class);
             status = (*(cons_class->config))((XC_CONSUMER*)ptc->dec_cons);

            if (status == OK)
            {

                status = CONTEXT_GetContextByXconnection(ptc->cons.pcc->xconnection, &pContext);
                if(OK == status)
                {
                    hdi_status = HDISHIM_EnableTranscoderXt(ptc->cons.cons_device.dev_no, ptc->cons.pcc->xconnection);

                    if (hdi_status == OK)
                    {
                        status = TRANSCODER_SetTranscoderParams(ptc->cons.cons_device.dev_no, pContext->transcoder_context.transcoding_profile_id);

                        if (status != OK)
                        {
                            HDISHIM_DisableTranscoderXt(ptc->cons.cons_device.dev_no, ptc->cons.pcc->xconnection);
                        }
                    }
                    else
                    {
                        status  = NOT_OK;
                        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,
                                        INS_FILE_LINE,
                                        "XCTranscoderConfig",
                                        "Attaching transcoder %d on %d failed",
                                        ptc->cons.cons_device.dev_no,
                                        pcons->pcc->xconnection));
                    }
                }

                if (status == OK)
                {
                    pcons->cons_device.dev_state = DEVICE_CONFIGURED;
                    XCGetLock();

                    if (pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
                    {
#ifdef ENABLE_PVR_WITH_DRM
                        /*For content streaming of drm recorded content*/
                        if(TRUE == XCIsContentDRMProtected(ptc->cons.pcc))
                        {
                            ptc->cons.ca_enable_service = CA_EnableServiceDRMContentStreaming;
                            ptc->dec_cons->cons.ca_enable_service = CA_EnableServiceDRMContentStreaming;
                        }
                        else
#endif
                        {
                            ptc->cons.ca_enable_service = CA_EnableServiceContentStreaming;
                            ptc->dec_cons->cons.ca_enable_service = CA_EnableServiceContentStreaming;
                        }
                    }
                    else if (pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
                    {
#ifdef ENABLE_PVR_WITH_DRM
                        /*For content streaming of drm recorded content*/
                        if(TRUE == XCIsContentDRMProtected(ptc->cons.pcc))
                        {
                            ptc->cons.ca_enable_service = CA_EnableServiceDRMTranscoding;
                            ptc->dec_cons->cons.ca_enable_service = CA_EnableServiceDRMTranscoding;
                        }
                        else
#endif
                        {
                            ptc->cons.ca_enable_service = CA_EnableServiceTranscode;
                            ptc->dec_cons->cons.ca_enable_service = CA_EnableServiceTranscode;
                        }
                    }
                    else
                    {}

                    XCFreeLock();
                }
            }
        }
    }
    else if (pcons->cons_device.dev_state == DEVICE_CONFIGURED)
    {
        status = OK;    /* If it was initialised or it had been already initialised */
    }

    if ((status != OK) && (pcons->pcc->notify_client))
    {
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
        {
            xconn_notify_connected  = (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected);
            if(NULL != xconn_notify_connected)
            {
                (void)(*xconn_notify_connected)(pcons->pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_UNKNOWN);
            }
        }
#else
        xconn_notify_connected = (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_connected);
        if(NULL != xconn_notify_connected)
        {
            (void)(*xconn_notify_connected)(pcons->pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_UNKNOWN);
        }
#endif
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCTranscoderConfig", "Notify error transcoder %d", pcons->pcc->xconnection));
    }


    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCTranscoderAllocate
 *  Description   : Change status of the transcoder. Now it is assigned to an
 *                  active xconnection (not pending).
 *
 *  Parameters    :
 *          XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       :
 *          None
 *  Returns       :
 *          None
 *
 ******************************************************************************/
static void XCTranscoderAllocate(XC_CONSUMER *pcons)
{
    XC_TRANSCODER_CONSUMER  *ptc = (XC_TRANSCODER_CONSUMER *)pcons;
    CONSUMER_CLASS * cons_class;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCTranscoderAllocate","[CONTENT STREAMING/ CONTENT TRANSCODING]- at[%u] XCTranscoderAllocate ", OSTimeGet() ));

    XCGetLock();

    if (ptc->cons.cons_device.dev_state == DEVICE_CONFIGURED)
    {
        ptc->cons.cons_device.dev_state = DEVICE_ALLOCATED;
    }
    XCFreeLock();

    if (ptc->dec_cons != NULL)
    {
        (void)RESGetConsumerClass(DEVICE_TYPE_DECODER, &cons_class);
         (*(cons_class->allocate))((XC_CONSUMER*)ptc->dec_cons);

    }
}


/*******************************************************************************
 *
 *  Function Name : XCTranscoderRun
 *  Description   : It only checks if the state-machine is in the correct
 *              state to be started. If everything is correct, it sends the
 *              notification of xconnection running to PSC.
 *
 *  Parameters    :
 *          XC_CONSUMER *: pointer to the consumer to be started.
 *  Changes       :
 *          None.
 *  Returns       :
 *          STATUS: notifying if decoder has been started properly.
 *
 ******************************************************************************/
static STATUS XCTranscoderRun (XC_CONSUMER *pcons)
{
    XC_TRANSCODER_CONSUMER *ptc = (XC_TRANSCODER_CONSUMER *)pcons;
    STATUS  status = NOT_OK;

    CONSUMER_CLASS *cons_class;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCTrancoderRun","[CONTENT STREAMING/ CONTENT TRANSCODING] - at[%u] XCTrancoderRun", OSTimeGet() ));


    if (ptc->dec_cons != NULL)
    {
        (void)RESGetConsumerClass(DEVICE_TYPE_DECODER, &cons_class);
         status =(*(cons_class->xconn_run))((XC_CONSUMER*)ptc->dec_cons);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCTranscoderStopRun
 *  Description   : stops the transcoder.
 *
 *  Parameters    :
 *      XC_CONSUMER *: transcoder-consumer to be stopped.
 *  Changes       :
 *      None
 *  Returns       :
 *      STATUS: notifing if the transcoder has been stopped properly.
 *
 ******************************************************************************/
static STATUS XCTranscoderStopRun (XC_CONSUMER *pcons)
{
    XC_TRANSCODER_CONSUMER *ptc = (XC_TRANSCODER_CONSUMER *)pcons;
    STATUS  status = NOT_OK;
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCTranscoderStopRun","[CONTENT STREAMING/ CONTENT TRANSCODING] - at[%u] XCTranscoderStopRun", OSTimeGet() ));
    CONSUMER_CLASS *cons_class;
#ifdef ENABLE_SUBTITLE_TRANSCODING
    XC_DECODER_CONSUMER *dec_cons = NULL;
#endif

    /* Transcoding will stop automatically once the decoder is stopped. */
    if (ptc->dec_cons != NULL)
    {
        (void)RESGetConsumerClass(DEVICE_TYPE_DECODER, &cons_class);
         status = (*(cons_class->xconn_stop))((XC_CONSUMER*)ptc->dec_cons);
#ifdef ENABLE_SUBTITLE_TRANSCODING
        if ((pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
            || (pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE))
        {
            dec_cons = XCGetDecoderConsumer(pcons->pcc);
            if(dec_cons->modules[CT_SUBTITLES]->type == CT_SUBTITLES)
            {
                SVM_CAPTRANS_DisableCaptionData(pcons);
            }
        }
#endif
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : XCTranscoderEnd
 *  Description   : Disable the transcoder and free the resource. It also changes
 *      the state machine to UNALLOCATED.
 *      Careful, when this fuction is called, the xconnection has been destroyed!!!
 *
 *  Parameters    :
 *          XC_CONSUMER * : pointer to the consumer to be freed.
 *  Changes       :
 *          None.
 *  Returns       :
 *          None.
 *
 ******************************************************************************/
static void XCTranscoderEnd (XC_CONSUMER *pcons)
{
    XC_TRANSCODER_CONSUMER *ptc = (XC_TRANSCODER_CONSUMER *)pcons;
    CONSUMER_CLASS *cons_class;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCTranscoderEnd","[CONTENT STREAMING/ CONTENT TRANSCODING] - at[%u] XCTranscoderEnd", OSTimeGet() ));

    HDISHIM_DisableTranscoderXt(ptc->cons.cons_device.dev_no, ptc->cons.pcc->xconnection);

    if (ptc->dec_cons != NULL)
    {
        (void)RESGetConsumerClass(DEVICE_TYPE_DECODER, &cons_class);
         (*(cons_class->end))((XC_CONSUMER*)ptc->dec_cons);
    }
    XCGetLock();
    pcons->cons_device.dev_state = DEVICE_UNALLOCATED;
    XCFreeLock();
    XCUnLinkTranscoderFromDecoder(ptc->cons.cons_device.dev_no);

    XCSetTranscoderConsumerDevType(ptc->cons.cons_device.dev_no, DEVICE_TYPE_NULL_CONSUMER);
}


/*******************************************************************************
 *
 *  Function Name : XCTranscoderNotifyNewPmt
 *  Description   : It is called when a PMT arrives. If it is the first PMT,
 *          a notification of xconnection established is sent to PSC.
 *
 *  Parameters    :
 *          XC_CONSUMER * : pointer to the consumer to be initialised.
 *  Changes       :
 *          None.
 *  Returns       :
 *          None.
 *
 ******************************************************************************/
static void XCTranscoderNotifyNewPmt(XC_CONSUMER *pcons)
{
    XC_TRANSCODER_CONSUMER *ptc = (XC_TRANSCODER_CONSUMER *)pcons;
    CONTEXT *pContext = NULL;
    CONSUMER_CLASS *cons_class;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCTranscoderNotifyNewPmt",
                      "[CONTENT STREAMING/ CONTENT TRANSCODING] xconn:%d; state:%d",pcons->pcc->xconnection, pcons->pcc->state));

    if (ptc->cons.pcc->state == XC_CONFIGURED) /* 1st PMT in this xconnection */
    {
        if(OK == CONTEXT_GetContextByXconnection(ptc->cons.pcc->xconnection, &pContext))
        {
            if (TRANSCODER_GeneratePSI(ptc->cons.cons_device.dev_no, pContext->transcoder_context.transcoding_profile_id) == OK)
            {
                HDISHIM_SetPATPMTHandle(ptc->cons.pcc->xconnection);
            }
        }
    }

    if (ptc->dec_cons != NULL)
    {
        (void)RESGetConsumerClass(DEVICE_TYPE_DECODER, &cons_class);
         (*(cons_class->cons_notify_new_pmt))((XC_CONSUMER *)ptc->dec_cons);
    }

}

/*******************************************************************************
 *
 *  Function Name : XCTranscoderCARun
 *  Description   : Called when CASM (Verifier) enable the decoding of some stream.
 *
 *  Parameters    :
 *          XC_CONSUMER * : pointer to the consumer.
 *        USHORT elementary_pid
 *  Changes       :
 *          None.
 *  Returns       :
 *          STATUS.
 *
 ******************************************************************************/
static STATUS XCTranscoderCARun (XC_CONSUMER *pcons, USHORT elementary_pid)
{
    STATUS status = OK;
    XC_TRANSCODER_CONSUMER *ptc = (XC_TRANSCODER_CONSUMER *)pcons;
    CONSUMER_CLASS *cons_class;
    BOOLEAN first_pid = FALSE;
    MODULE *module_loc = NULL;
    XC_DECODER_CONSUMER *dec_cons = NULL;
    ISO639 curr_audio_lang = {{0}};
    ISO639 curr_subtitle_lang = {{0}};
#ifdef ENABLE_MHC_SUPPORT
    int client_index;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCTranscoderCARun","[CONTENT STREAMING/ CONTENT TRANSCODING] - at[%u] XCTranscoderCARun", OSTimeGet()));

    if (pcons->pcc->state == XC_WAITING_CA)
    {
        status = VGSS_SetDRMLicenseId(pcons->pcc->xconnection);

        if (status == OK)
        {
            XCGetLock();
            pcons->pcc->state = XC_RUNNING;
            XCFreeLock();
            first_pid = TRUE;

            /* Notify the PSC that the xconnection is running */
            if (pcons->pcc->notify_client)
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCFileConsumerCARun", "[CONTENT STREAMING/ CONTENT TRANSCODING] Notify running %d", pcons->pcc->xconnection));

#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_OKAY);
                    }
                 }
#else
                if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                {
                    (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_OKAY);
                }
#endif
            }
        }
    }

    if (status == OK)
    {
        if (ptc->dec_cons != NULL)
        {
            (void)RESGetConsumerClass(DEVICE_TYPE_DECODER, &cons_class);
             status = (*(cons_class->ca_run))((XC_CONSUMER *)ptc->dec_cons, elementary_pid);
        }

        /* Store the license data in Xcatalog for Transcode Xconnection only once */
        if ((pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE) &&
            (first_pid == TRUE))

        {
            VGSS_UpdateLicenseData(pcons->pcc->xconnection);

            dec_cons = XCGetDecoderConsumer(pcons->pcc);
            /* Extract the current language info */
            module_loc = dec_cons->modules[CT_AUDIO];
            curr_audio_lang = module_loc->extra_module_data.audio_data->language_data->current_language;

            module_loc = dec_cons->modules[CT_SUBTITLES];
            curr_subtitle_lang = module_loc->extra_module_data.subtitles_data->language_data->current_language;

            if (SetTranscodeLanguageInCatalog(pcons->pcc->xconnection, &curr_audio_lang, &curr_subtitle_lang) != OK)
            {
                XCONN_LEVEL3_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "XCTranscoderCARun",
                                  "Failed to set the Transcoding Audio language to catalog !!!"));
            }
        }

#ifdef ENABLE_SUBTITLE_TRANSCODING
        if ((pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
            || (pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE))
        {
            dec_cons = XCGetDecoderConsumer(pcons->pcc);
            if(dec_cons->modules[CT_SUBTITLES]->type == CT_SUBTITLES)
            {
                if(dec_cons->modules[CT_SUBTITLES]->current_es_pid == elementary_pid)
                {
                    SVM_CAPTRANS_ConfigureCaptionData(pcons,elementary_pid);
                }
            }
        }
#endif
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCDecoderCAStop
 *  Description   : Called when CASM (Verifier) disable the decoding of some stream.
 *
 *  Parameters    :
 *          XC_CONSUMER * : pointer to the consumer.
 *  Changes       :
 *          None.
 *  Returns       :
 *          None.
 *
 ******************************************************************************/
static STATUS XCTranscoderCAStop (XC_CONSUMER *pcons, USHORT elementary_pid)
{
    STATUS status = NOT_OK;
    XC_TRANSCODER_CONSUMER *ptc = (XC_TRANSCODER_CONSUMER *)pcons;
    CONSUMER_CLASS *cons_class;

    if (ptc->dec_cons != NULL)
    {
        (void)RESGetConsumerClass(DEVICE_TYPE_DECODER, &cons_class);
         status = (*(cons_class->ca_stop))((XC_CONSUMER *)ptc->dec_cons, elementary_pid);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCTranscoderGetCompInfo
 *  Description   : Get status and PID of given component (XTV only)
 *
 *  Parameters    :
 *          XC_CONSUMER * pcons IN
 *          MW_XSTREAM_TYPE psc_stream_type IN
 *          COMPONENT_STATUS *comp_status OUT
 *          USHORT *pid OUT
 *  Changes       :
 *          None.
 *  Returns       : STATUS
 *
 *
 ******************************************************************************/
static STATUS XCTranscoderGetCompInfo(XC_CONSUMER *pcons, MW_XSTREAM_TYPE  psc_stream_type,
                                        COMPONENT_STATUS *comp_status, USHORT *pid)
{
    STATUS status = NOT_OK;
    XC_TRANSCODER_CONSUMER *ptc = (XC_TRANSCODER_CONSUMER *)pcons;
    CONSUMER_CLASS *cons_class;

    if (ptc->dec_cons != NULL)
    {
        (void)RESGetConsumerClass(DEVICE_TYPE_DECODER, &cons_class);
         status = (*(cons_class->get_comp_info))((XC_CONSUMER *)ptc->dec_cons, psc_stream_type, comp_status, pid);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCLinkTranscoderToDecoder
 *  Description   :
 *
 *  Parameters    :
 *          DEVICE_NO   - transcoder device number
 *          XC_DECODER_CONSUMER *decoder consumer
 *  Changes       :
 *                  xc_transcoders[transcoder].dec_cons
 *  Returns       : STATUS
 *
 *
 ******************************************************************************/
STATUS XCLinkTranscoderToDecoder(DEVICE_NO transcoder, XC_DECODER_CONSUMER *dec_cons)
{
    xc_transcoders[transcoder].dec_cons = dec_cons;
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : XCSetTranscoderConsumerDevType
 *  Description   :
 *
 *  Parameters    :
 *          DEVICE_NO   - transcoder device number
 *          ULONG       - transcoder device type (logical)
 *  Changes       :
 *          xc_transcoders[transcoder].cons.cons_type
 *  Returns       : STATUS
 *
 *
 ******************************************************************************/
STATUS XCSetTranscoderConsumerDevType(DEVICE_NO transcoder, ULONG dev_type)
{

    xc_transcoders[transcoder].cons.cons_device.dev_sub_type = dev_type;
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : XCUnLinkTranscoderFromDecoder
 *  Description   : Unlinks the transcoder device from the decoder device
 *
 *  Parameters    : transcoder
 *  Changes       : xc_transcoders
 *
 *  Returns       : STATUS
 *
 *
 ******************************************************************************/
STATUS XCUnLinkTranscoderFromDecoder(DEVICE_NO transcoder)
{
    if (transcoder < MAX_TRANSCODER_CONSUMER)
    {
        xc_transcoders[transcoder].dec_cons = NULL;
    }
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : XCGetAvailableTranscoder
 *  Description   : Returns a free transcoder consumer device
 *
 *  Parameters    : transcoder
 *  Changes       : transcoder
 *
 *  Returns       : STATUS
 *
 *
 ******************************************************************************/
STATUS XCGetAvailableTranscoder(DEVICE_NO *transcoder)
{
    STATUS status = NOT_OK;
    UBYTE transcoder_no;

    if(transcoder != NULL)
    {
        for(transcoder_no=0;transcoder_no<xc_num_transcoders;transcoder_no++)
        {
            if(DEVICE_UNALLOCATED == xc_transcoders[transcoder_no].cons.cons_device.dev_state)
            {
                *transcoder = transcoder_no;
                status = OK;
                break;
            }
        }
    }
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGetAvailableTranscoder","[CONTENT STREAMING/ CONTENT TRANSCODING] - at[%u] XCGetAvailableTranscoder returns 0x%X",
                        OSTimeGet(),
                        *transcoder));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCGetTranscoderCons
 *  Description   : returns the transcoder consumer associated with a given
 *                  decoder
 *
 *  Parameters    : decoder_no
 *  Changes       : None.
 *
 *  Returns       : STATUS
 *
 *
 ******************************************************************************/
XC_CONSUMER *XCGetTranscoderCons(DEVICE_NO decoder_no)
{
    int i;
    XC_CONSUMER *pcons = NULL;

    for (i=0; i<MAX_TRANSCODER_CONSUMER; i++)
    {
        if (xc_transcoders[i].dec_cons != NULL)
        {
            if (xc_transcoders[i].dec_cons->cons.cons_device.dev_no == decoder_no)
            {
                pcons = (XC_CONSUMER *)&xc_transcoders[i].cons;
                break;
            }
        }
    }
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCGetTranscoderCons","[CONTENT STREAMING/ CONTENT TRANSCODING] - at[%u] XCGetTranscoderCons returns 0x%X",
                        OSTimeGet(),
                        pcons));

    return pcons;
}

/*******************************************************************************
 *
 *  Function Name : SVM_TranscoderInit
 *  Description   : Initialises the transcoder related sub modules
 *
 *
 *  Parameters    : decoder_no
 *  Changes       : None.
 *
 *  Returns       : STATUS
 *
 *
 ******************************************************************************/
void SVM_TranscoderInit(void)
{
    int i;
    CONSUMER_CLASS  * cons_class;

    TRANSCODER_Init();

    (void)RESGetConsumerClass(DEVICE_TYPE_TRANSCODER, &cons_class);
    XCTranscoderInitMethods(cons_class);

    for (i=0; i<MAX_NUMBER_OF_TRANSCODER_SESSIONS; i++)
    {
        XCTranscoderInitConstruct(
                    &xc_transcoders[i],
                    i);
    }
}

/*******************************************************************************
 *
 *  Function Name : XCSetTranscodingError
 *  Description   : Sets the last error on the transcoding
 *
 *
 *  Parameters    : pcons, error_code
 *  Changes       :
 *
 *  Returns       :
 *
 *
 ******************************************************************************/
void XCSetTranscodingError(XC_CONSUMER *pcons, ULONG error_code)
{
    XC_TRANSCODER_CONSUMER *ptc = (XC_TRANSCODER_CONSUMER *)pcons;
    ptc->last_error = error_code;
}

/*******************************************************************************
 *
 *  Function Name : XCGetTranscodingError
 *  Description   : Gets the last error on the transcoding
 *
 *
 *  Parameters    : pcons, error_code
 *  Changes       :
 *
 *  Returns       :
 *
 *
 ******************************************************************************/
void XCGetTranscodingError(XC_CONSUMER *pcons, ULONG *error_code)
{
    XC_TRANSCODER_CONSUMER *ptc = (XC_TRANSCODER_CONSUMER *)pcons;
    *error_code = ptc->last_error;
}

/*******************************************************************************
 *
 *  Function Name : XCGetDecoderConsumerbyTranscoder
 *  Description   : Gets the decoder consumer associated with transcoding
 *
 *
 *  Parameters    : transcoder
 *  Changes       :
 *
 *  Returns       : XC_DECODER_CONSUMER *
 *
 ******************************************************************************/
XC_DECODER_CONSUMER *XCGetDecoderConsumerbyTranscoder(DEVICE_NO transcoder)
{
    XC_DECODER_CONSUMER *dec_cons = NULL;

    if (transcoder < MAX_TRANSCODER_CONSUMER)
    {
        dec_cons = xc_transcoders[transcoder].dec_cons;
    }

    return dec_cons;
}


#endif /* ENABLE_CONTENT_STREAMING */


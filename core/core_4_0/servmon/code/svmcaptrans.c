/*****************************************************************************
*  Copyright (c) 2016  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  SVM Captrans
*  Task/Module Name    :  Servmon
*  File Name           :  svmcaptrans.c
*  Author              :  Pooja S
*  Originated          :
*
*  Description         : This file is having the interfaces to invoke calls to captrans
*                        module for initiating the subtitle transcoding
*
******************************************************************************/

#ifdef ENABLE_SUBTITLE_TRANSCODING

/* Standard Includes */
#include "stdint.h"
#include "stdbool.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "uplayer.h"

/* CMCF Includes */
#include "systemutil_thread.h"
#include "system_common.h"
#include "systemlocator.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "systemconfig.h"
#include "systemobject.h"
#include "systemobject_sti.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"
#include "hdidemux.h"
#include "hdishim_common.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "apisienq.h"
#include "apirtc.h"
#include "api_cmm.h"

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
#include "dfiltbuf.h"
#include "context.h"

/* Intramodule includes*/
#include "svm_trans.h"
#include "mcm_common.h"
#include "svm_captrans_esdecode.h"
#include "captrans.h"
#include "svmcaptrans.h"

/*ssm upnp  include */
#include "ssm_upnp.h"

#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"

/******************************************************************************
                                          Extern Functions
******************************************************************************/
extern STATUS HNSMS_SessionGetDeviceIpByContextID(CONTEXT_ID context_id, UBYTE* dev_ip_addr);
extern USHORT HNSMS_GetMaxTransferSessions(void);

/* The subtitle file name which shall be saved in disk after transcoding. Adding "\\" as prefix to
   file name as it will be concatenated with folder name with a single '\' to form a path as,
   (Ex: A:\<trans_prog_id>\<subt_file_name>)*/
#define SUBTITLE_FILE_NAME "\\Subt.ttm"
#define SVM_CAPTRANS_FILENAME_MAX_SIZE  50

static ULONG                                      f_max_es_decoders; /* Maximum number of es decoders that can be used for caption processing */
static ULONG                                      f_max_concurrent_conn; /* Maximum number of concurrent media connections supported. */
static ULONG                                      f_es_decoder_handle;
static ES_DECODER                            *f_es_decoder = NULL ;
static ES_DECODER_INSTANCE           *f_es_decoder_instance = NULL;
static CAPTRANS_TRANSFER_PARAM                  transfer_param = {NULL};
static CAPTRANS_SUBTITLE_TRANSFER_INSTANCE      *f_captrans_transfer_instance;

/******************************************************************************
                                          STATIC FUNCTIONS
******************************************************************************/

static void InitialiseEsDecoderInfo(ES_DECODER *es_decoder);

static void InitialiseEsDecoderInstanceInfo(ES_DECODER_INSTANCE *es_decoder_instance);

static void InitialiseTransferInstance(CAPTRANS_SUBTITLE_TRANSFER_INSTANCE *transfer_instance);
static ES_DECODER_INSTANCE* CreateEsDecoderInstance(XCONNECTION xconnection,MCM_MEDIACONN_TYPE mediaconn_type);

static CAPTRANS_SUBTITLE_TRANSFER_INSTANCE * CreateTransferInstance(XCONNECTION xconnection, ULONG stream_handle);
static ES_DECODER_INSTANCE* RetrieveEsDecoderInstance(XCONNECTION xconnection);

static CAPTRANS_SUBTITLE_TRANSFER_INSTANCE* RetrieveTransferInstance(XCONNECTION xconnection);
static STATUS InvalidateEsDecoderInstance(XCONNECTION xconnection);

static STATUS InvalidateTransferInstance(XCONNECTION xconnection);
static STATUS InitiateDecodingData(XC_CONSUMER *pcons, ES_DECODER_INSTANCE* es_decoder_instance);

static STATUS ConfigureEsDecoderDevice(XC_CONSUMER *pcons,ES_DECODER_INSTANCE* es_decoder_instance,UBYTE connection_type);

static STATUS ConfigureTpidFilter(ES_DECODER_INSTANCE* es_decoder_instance, USHORT elementary_pid);

static void EsDecoderInit(void);

static ULONG GenerateEsDecoderHandle(void);

static ULONG ConvertPtsToMilliSeconds(ClockValue val);

static ULONG CalculateDelay(ClockValue pts, ClockValue stc );

static void TimerCallback(ULONG tag, ULONG handle);


/***********************************************************************************
                                             APIs Exposed
***********************************************************************************/
void SVM_CAPTRANS_Initialise(void)
{
    USHORT max_transfer_sessions = 0;
    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_CAPTRANS_Initialise","Entry"));

    max_transfer_sessions = HNSMS_GetMaxTransferSessions();
    f_max_es_decoders = f_max_concurrent_conn = MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS + max_transfer_sessions;

   TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_CAPTRANS_Initialise"," f_max_es_decoders%d, f_max_concurrent_conn %d ", f_max_es_decoders, f_max_concurrent_conn));

    if (f_max_es_decoders > 0)
    {
        EsDecoderInit();
        CAPTRANS_Initialise();
    }
}

STATUS SVM_CAPTRANS_ConfigureCaptionData(XC_CONSUMER *pcons, USHORT elementary_pid)
{
    STATUS status = NOT_OK;
    ES_DECODER_INSTANCE* es_decoder_instance = NULL;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t connection_type = (uintptr_t)MCM_MEDIACONN_TYPE_BASE;
#else
    UBYTE connection_type = MCM_MEDIACONN_TYPE_BASE;
#endif

    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_CAPTRANS_ConfigureCaptionData","Entry"));

    if (NULL != pcons)
    {
        if (pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
        {
#ifdef ENABLE_LP64_SUPPORT
            connection_type = (uintptr_t)MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP;
#else
            connection_type = MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP;
#endif
        }
        else if (pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
        {
#ifdef ENABLE_LP64_SUPPORT
            connection_type = (uintptr_t)MCM_MEDIACONN_TYPE_TRANSCODE_TO_DISK;
#else
            connection_type = MCM_MEDIACONN_TYPE_TRANSCODE_TO_DISK;
#endif
        }
#ifdef ENABLE_LP64_SUPPORT
        if (connection_type != (uintptr_t)MCM_MEDIACONN_TYPE_BASE)
#else
        if (connection_type != MCM_MEDIACONN_TYPE_BASE)
#endif
        {
            es_decoder_instance = CreateEsDecoderInstance(pcons->pcc->xconnection,connection_type);
        }

        if (NULL != es_decoder_instance)
        {
            es_decoder_instance->es_decoder_handle = GenerateEsDecoderHandle();
            es_decoder_instance->device_no = pcons->pcc->pdemux->demux_device.dev_no;

            status = ConfigureTpidFilter(es_decoder_instance,elementary_pid);
            if (status != NOT_OK)
            {
                status = ConfigureEsDecoderDevice(pcons,es_decoder_instance, connection_type);
                if (status != NOT_OK)
                {
                    status = InitiateDecodingData(pcons,es_decoder_instance);
                }
                else
                {
                    TRANS_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SVM_CAPTRANS_ConfigureCaptionData"," ConfigureEsDecoderDevice failed"));
                }
            }
            else
            {
                TRANS_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"SVM_CAPTRANS_ConfigureCaptionData" ,"ConfigureTpidFilter failed"));
            }
        }
    }
    return status;
}

STATUS SVM_CAPTRANS_DisableCaptionData(XC_CONSUMER *pcons)
{
    STATUS status = NOT_OK;
    ES_DECODER *es_decoder = NULL;
    ES_DECODER_INSTANCE *es_decoder_instance = NULL;
    ULONG indx;

   TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_CAPTRANS_DisableCaptionData","Entry"));

    for (indx= 0U; indx < f_max_concurrent_conn; indx++)
    {
        if (f_es_decoder_instance[indx].media_connection == pcons->pcc->xconnection)
        {
            es_decoder = f_es_decoder_instance[indx].es_decoder;
            es_decoder_instance = &f_es_decoder_instance[indx];
            break;
        }
    }

    if (es_decoder != NULL)
    {
        es_decoder->pfn_stop_decoding(es_decoder_instance->es_decoder_handle);
        es_decoder->pfn_stop_filtering(es_decoder_instance->es_decoder_handle);
        es_decoder->pfn_flush_buffer(es_decoder_instance->es_decoder_handle);
        es_decoder->pfn_close(es_decoder_instance->es_decoder_handle);
        SYSTEMOBJECT_Delete(es_decoder_instance->data_system_object);
        InvalidateEsDecoderInstance(pcons->pcc->xconnection);
        status = OK;
    }
    return status;
}

/* This function is used to register the callback functions to SVM to allow for decoding which is specific to Connection type.
 * depending on the connection type the decoder to be used will be decided */
SYSTEM_STATUS SVM_CAPTRANS_ESDECODE_RegisterMCType(MCM_MEDIACONN_TYPE            mc_type,
                                          ULONG                      supported_types,
                                          SVM_CAPTRANS_ESDECODE_OPEN             pfn_open,
                                          SVM_CAPTRANS_ESDECODE_CONFIGURE        pfn_configure,
                                          SVM_CAPTRANS_ESDECODE_START_FILTERING  pfn_start_filtering,
                                          SVM_CAPTRANS_ESDECODE_START_DECODING   pfn_start_decoding,
                                          SVM_CAPTRANS_ESDECODE_FLUSH_BUFFER     pfn_flush_buffer,
                                          SVM_CAPTRANS_ESDECODE_STOP_FILTERING   pfn_stop_filtering,
                                          SVM_CAPTRANS_ESDECODE_STOP_DECODING    pfn_stop_decoding,
                                          SVM_CAPTRANS_ESDECODE_CLOSE            pfn_close,
                                          SVM_CAPTRANS_ESDECODE_STREAM_HANDLE *comp_handle)
{
    SYSTEM_STATUS   status = NOT_OK;
    ULONG        idx;

    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_CAPTRANS_ESDECODE_RegisterMCType","Entry"));

    if(mc_type==MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP || mc_type==MCM_MEDIACONN_TYPE_TRANSCODE_TO_DISK)
    {
        if ((supported_types & (SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES |
                                SVM_CAPTRANS_ESDECODE_DATA_TYPE_TELETEXT |
                                SVM_CAPTRANS_ESDECODE_DATA_TYPE_CC_608 |
                                SVM_CAPTRANS_ESDECODE_DATA_TYPE_CC_708 |
                                SVM_CAPTRANS_ESDECODE_DATA_TYPE_SUBTITLE_FILE |
                                SVM_CAPTRANS_ESDECODE_DATA_TYPE_TTML)) &&
            (pfn_open != NULL) &&
            (pfn_configure != NULL) &&
            (pfn_start_filtering != NULL) &&
            (pfn_start_decoding != NULL) &&
            (pfn_flush_buffer != NULL) &&
            (pfn_stop_filtering != NULL) &&
            (pfn_stop_decoding != NULL) &&
            (pfn_close != NULL) &&
            (comp_handle != NULL))
        {
            ULONG l_free_index = SVM_CAPTRANS_ESDECODE_COMP_HANDLE_INVALID;
            *comp_handle = SVM_CAPTRANS_ESDECODE_COMP_HANDLE_INVALID;

            /* First check that this type doesn't already exist */
            for (idx = 0U; idx < f_max_es_decoders; idx++)
            {
                if (f_es_decoder[idx].comp_handle != SVM_CAPTRANS_ESDECODE_COMP_HANDLE_INVALID)
                {
                    if ((f_es_decoder[idx].mc_type == mc_type) &&
                        ((f_es_decoder[idx].type & supported_types) != 0U))
                    {
                        /* Found one, oops not supposed to allow more than one of each type */
                        break;
                    }
                }
                else if (SVM_CAPTRANS_ESDECODE_COMP_HANDLE_INVALID == l_free_index)
                {
                    l_free_index = idx;
                }
                else
                {
                    /* No action to take in this case */
                }
            }

            /* If we didn't find this type already registered... */
            if (idx >= f_max_es_decoders)
            {
                if (SVM_CAPTRANS_ESDECODE_COMP_HANDLE_INVALID != l_free_index)
                {
                    ES_DECODER *l_new_decoder = &f_es_decoder[l_free_index];

                    /* Add new es decoders */
                    l_new_decoder->type                 = supported_types;
#ifdef ENABLE_LP64_SUPPORT
                    l_new_decoder->mc_type              = (uintptr_t)mc_type;
#else
                    l_new_decoder->mc_type              = mc_type;
#endif
                    l_new_decoder->pfn_open             = pfn_open;
                    l_new_decoder->pfn_configure        = pfn_configure;
                    l_new_decoder->pfn_start_filtering  = pfn_start_filtering;
                    l_new_decoder->pfn_start_decoding   = pfn_start_decoding;
                    l_new_decoder->pfn_flush_buffer     = pfn_flush_buffer;
                    l_new_decoder->pfn_stop_filtering   = pfn_stop_filtering;
                    l_new_decoder->pfn_stop_decoding    = pfn_stop_decoding;
                    l_new_decoder->pfn_close            = pfn_close;

                    /* Set comp_handle to the array index */
                    l_new_decoder->comp_handle  = l_free_index;
                    *comp_handle                = l_new_decoder->comp_handle;
                    status = OK;
                }
            }
        }
        else
        {
            status = NOT_OK;
        }
    }
    else if(mc_type==MCM_MEDIACONN_TYPE_TRANSFER_TO_HTTP)
    {
        transfer_param.pfn_open = pfn_open;
        transfer_param.pfn_close= pfn_close;
        transfer_param.pfn_configure = pfn_configure;
    }

    return status;
}
SYSTEM_STATUS SVM_CAPTRANS_ESDECODE_RegisterLocatorConfigForTransfer(
                                      SVM_CAPTRANS_ESDECODE_SET_LOCATORS          pfn_set_locators)
{
    SYSTEM_STATUS status = OK;
    transfer_param.pfn_set_locators = pfn_set_locators;
    return status;
}

/* Allows external decoders to register those additional callbacks
      required for the processing of particular caption types */
SYSTEM_STATUS SVM_CAPTRANS_ESDECODE_RegisterEx(
                                      SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE comp_handle,
                                      SVM_CAPTRANS_ESDECODE_SET_LOCATORS          pfn_set_locators)
{
    SYSTEM_STATUS status = NOT_OK;

   TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_CAPTRANS_ESDECODE_RegisterEx","Entry comp_handle 0x%x",comp_handle));

    if (comp_handle >= f_max_es_decoders)
    {
        TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"comp_handle out of range -"," 0x%x", comp_handle));
    }
    else
    {
        f_es_decoder[comp_handle].pfn_set_locators = pfn_set_locators;
        status = OK;
    }
    if(status!=NOT_OK)
    {
        transfer_param.pfn_set_locators = pfn_set_locators;
    }
    return status;
}

/* Allows external decoders to deregister the callbacks */
SYSTEM_STATUS SVM_CAPTRANS_ESDECODE_UnRegister(SVM_CAPTRANS_ESDECODE_COMPONENT_HANDLE comp_handle)
{
    SYSTEM_STATUS   status = NOT_OK;

   TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_CAPTRANS_ESDECODE_UnRegister","Entry"));

    if (comp_handle >= f_max_es_decoders)
    {
        TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"comp_handle out of range - 0x%x", comp_handle));
    }
    else if (f_es_decoder[comp_handle].comp_handle == comp_handle)
    {
        /* Nothing using this so reset it */
        InitialiseEsDecoderInfo(&f_es_decoder[comp_handle]);
        status = OK;
    }
    else
    {
        /* If comp_id doesn't match then we must already have freed this es decoder */
    }

    return status;
}

SYSTEM_STATUS SVM_CAPTRANS_STC_SetPtsAlarm(MCM_MEDIACONN_HANDLE  mc_handle,
                                  ClockValue            pts,
                                  SVM_CAPTRANS_STC_ALARM         alarm_func,
                                  SVM_CAPTRANS_STC_USER_COOKIE   user_cookie,
                                  SVM_CAPTRANS_STC_TAG           *tag)
{
    SYSTEM_STATUS status = NOT_OK;
    ULONG delay;
    SYSTEMALARM_ALARM_HANDLE handle = SYSTEMALARM_HANDLE_ILLEGAL;
    ClockValue stc;
    ES_DECODER_INSTANCE *es_decoder_instance = NULL;

    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_CAPTRANS_STC_SetPtsAlarm","Entry"));
    SVM_CAPTRANS_STC_GetCurrentStreamTime(mc_handle,&stc);
    delay = CalculateDelay(pts, stc);

    es_decoder_instance = RetrieveEsDecoderInstance(mc_handle);
    if (es_decoder_instance != NULL)
    {
        es_decoder_instance->timer_callback = (void*) alarm_func;
        es_decoder_instance->user_cookie = user_cookie;
        es_decoder_instance->pts = pts;
    }

    status = APISetTimerCallback(delay,(TAG) mc_handle, TimerCallback, (ULONG*) &handle);
    *tag = handle;

    return status;
}

SYSTEM_STATUS SVM_CAPTRANS_STC_GetCurrentStreamTime(MCM_MEDIACONN_HANDLE mc_handle,
                                           ClockValue           *stc)
{
    ES_DECODER_INSTANCE *es_decoder_instance = NULL;
    STATUS status= NOT_OK;

    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_CAPTRANS_STC_GetCurrentStreamTime Entry with mc_handle", "%d ", mc_handle));

    es_decoder_instance = RetrieveEsDecoderInstance(mc_handle);

    if (es_decoder_instance != NULL)
    {
        status = HDISHIM_GetClockValue(es_decoder_instance->device_no, stc);
    }
    return status;
}

SYSTEM_STATUS SVM_CAPTRANS_STC_AbortPtsAlarm(SVM_CAPTRANS_STC_TAG tag)
{
    STATUS status = NOT_OK;

    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SVM_CAPTRANS_STC_AbortPtsAlarm","Entry"));
    status =  APIClearTimerCallback(tag);

    return status;
}

/*
 *  This function is used to trigger captrans transfer session
 *  this function is called from dummy consumer on xconnection configuration
 */
SYSTEM_STATUS   SVM_CAPTRANS_InitiateTransfer(CORE_CONNECTION *pcc)
{
    STATUS                  status = NOT_OK;
    SYSTEMLOCATOR_Handle    src_locator_handle = 0UL;
    SYSTEMLOCATOR_Handle    dst_locator_handle = 0UL;
    unsigned char           file_name[SVM_CAPTRANS_FILENAME_MAX_SIZE];
    unsigned char           file_open_mode;
    XDATA                   file_name_data;
    XSTATUS                 xstatus=X_OK;
    XULONG                  context_id;
    UBYTE                   dev_ip_address[SVM_CAPTRANS_REMOTE_DEVICE_IP_MAX_LENGTH];
    ULONG                   stream_handle;
    SVM_CAPTRANS_ESDECODE_DATA_SOURCE    unused_data_source;
    file_name_data.data = (unsigned char*) file_name;
    file_name_data.length = sizeof(file_name);
    xstatus = XMW_LOCATOR_ReadFile(
                            &pcc->src_cfg,
                            &file_open_mode,
                            &file_name_data );
    if(xstatus==X_OK)
    {
        xstatus = XMW_LOCATOR_ReadContext(
                        &pcc->dest_cfg,
                        &context_id);
    }
    if ((OK == HNSMS_SessionGetDeviceIpByContextID(context_id, dev_ip_address)) &&
        (X_OK==xstatus))
    {
		/* Construct the source and destination locators for captrans transfer session */
        if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_URI, SYSTEMLOCATOR_TYPE_FILE, &src_locator_handle))
        {
            TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator creation failed for "," src_locator"));
        }
        else if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty(src_locator_handle, SYSTEMLOCATOR_PROPID_S_FILE, (uint8_t *)file_name))
        {
            TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator setting integer property failed for "," network id"));
        }
        else if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL, SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION,&dst_locator_handle))
        {
            TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator creation failed for","  dst_locator"));
        }
        else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty(dst_locator_handle,SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS,dev_ip_address))
        {
            TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator setting string property failed "," for horizontal_dev_ip_addr "));
        }
        else
        {
            TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Set the Locators "," Start Filtering and Decoding"));
			/*Generatr a unique session handle, this session handle will be used as a reference to captrans transfer session */
            stream_handle = GenerateEsDecoderHandle();
            if(transfer_param.pfn_open!=NULL && transfer_param.pfn_configure!=NULL && transfer_param.pfn_set_locators!=NULL)
            {
                transfer_param.pfn_open((ULONG)stream_handle, false);
                transfer_param.pfn_configure(pcc->xconnection, (ULONG)stream_handle, unused_data_source, MCM_MEDIACONN_TYPE_TRANSFER_TO_HTTP);
                transfer_param.pfn_set_locators((ULONG)stream_handle, src_locator_handle, dst_locator_handle);
                if(CreateTransferInstance(pcc->xconnection, stream_handle)==NULL)
                {
                    transfer_param.pfn_close((ULONG)stream_handle);
                }
                else
                {
                    status = OK;
                }
            }
        }
    }
    return status;
}
/*
 *  This function is used to stop captrans transfer session
 *  this function is called from dummy consumer on xconnection termination
 */
SYSTEM_STATUS   SVM_CAPTRANS_TerminateTransfer(CORE_CONNECTION *pcc)
{
    CAPTRANS_SUBTITLE_TRANSFER_INSTANCE *f_transfer_instance = NULL;
    STATUS  status=NOT_OK;
    f_transfer_instance = RetrieveTransferInstance(pcc->xconnection);
    if(f_transfer_instance!=NULL)
    {
        transfer_param.pfn_close(f_transfer_instance->stream_handle);
        InvalidateTransferInstance(pcc->xconnection);
        status = OK;
    }
    return status;
}
static void InitialiseEsDecoderInfo(ES_DECODER *es_decoder)
{
    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitialiseEsDecoderInfo","Entry"));

    es_decoder->mc_type                = MCM_MEDIACONN_TYPE_BASE;
    es_decoder->type                      = SVM_CAPTRANS_ESDECODE_DATA_TYPE_NONE;
    es_decoder->pfn_open               = NULL;
    es_decoder->pfn_configure         = NULL;
    es_decoder->pfn_start_filtering   = NULL;
    es_decoder->pfn_start_decoding = NULL;
    es_decoder->pfn_flush_buffer     = NULL;
    es_decoder->pfn_stop_filtering    = NULL;
    es_decoder->pfn_stop_decoding  = NULL;
    es_decoder->pfn_close               = NULL;
    es_decoder->comp_handle          = SVM_CAPTRANS_ESDECODE_COMP_HANDLE_INVALID;
    es_decoder->pfn_set_locators     = NULL;
}

static void InitialiseEsDecoderInstanceInfo(ES_DECODER_INSTANCE *es_decoder_instance)
{
    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitialiseEsDecoderInstanceInfo","Entry"));

    es_decoder_instance->es_decoder              = NULL;
    es_decoder_instance->es_decoder_handle   = SVM_CAPTRANS_ESDECODE_STREAM_HANDLE_INVALID;
    es_decoder_instance->media_connection     = XCONNECTION_INVALID;
    es_decoder_instance->device_no                = 0;
    es_decoder_instance->timer_callback          = NULL;
    es_decoder_instance->user_cookie              = 0;
    es_decoder_instance->pts.high                    = 0;
    es_decoder_instance->pts.low                     = 0;
}

static void InitialiseTransferInstance(CAPTRANS_SUBTITLE_TRANSFER_INSTANCE *transfer_instance)
{
    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitialiseCaptransInstance","Entry"));
    transfer_instance->media_connection     = XCONNECTION_INVALID;
    transfer_instance->stream_handle = SVM_CAPTRANS_ESDECODE_STREAM_HANDLE_INVALID;
    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitialiseCaptransInstance","Exit"));
}
static ULONG GenerateEsDecoderHandle(void)
{
    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GenerateEsDecoderHandle","Entry"));

    f_es_decoder_handle++;

    if (f_es_decoder_handle == SVM_CAPTRANS_ESDECODE_STREAM_HANDLE_INVALID)
    {
        f_es_decoder_handle++;
    }

    return f_es_decoder_handle;
}

static void EsDecoderInit(void)
{
    ULONG idx;

    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EsDecoderInit","Entry"));
     f_es_decoder = APIMalloc(sizeof(ES_DECODER) * f_max_es_decoders);
     f_es_decoder_instance = APIMalloc(sizeof(ES_DECODER_INSTANCE) * f_max_concurrent_conn);
    f_captrans_transfer_instance = APIMalloc(sizeof(CAPTRANS_SUBTITLE_TRANSFER_INSTANCE)*f_max_concurrent_conn);

     if (NULL != f_es_decoder && NULL != f_es_decoder_instance)
    {
        memset((void*)f_es_decoder, 0, sizeof(ES_DECODER) * f_max_es_decoders);
        memset((void*)f_es_decoder_instance, 0, sizeof(ES_DECODER_INSTANCE) * f_max_concurrent_conn);
        memset((void*)f_captrans_transfer_instance, 0, sizeof(CAPTRANS_SUBTITLE_TRANSFER_INSTANCE)*f_max_concurrent_conn);
        for (idx = 0U; idx  < f_max_es_decoders; idx++)
        {
            /* initialise es decoder */
            InitialiseEsDecoderInfo(&f_es_decoder[idx]);
        }

        for (idx= 0U; idx< f_max_concurrent_conn; idx++)
        {
            /* initialise es decoder instance */
            InitialiseEsDecoderInstanceInfo(&f_es_decoder_instance[idx]);
        }
        for (idx= 0U; idx< f_max_concurrent_conn; idx++)
        {
            InitialiseTransferInstance(&f_captrans_transfer_instance[idx]);
        }
    }
}

static STATUS InvalidateEsDecoderInstance(XCONNECTION xconnection)
{
    UBYTE indx = 0;
    ES_DECODER_INSTANCE *es_decoder_instance = NULL;
    STATUS status = NOT_OK;

   TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InvalidateEsDecoderInstance","Entry"));

    for (indx= 0U; indx < f_max_concurrent_conn; indx++)
    {
        if(f_es_decoder_instance[indx].media_connection == xconnection)
        {
            es_decoder_instance = &f_es_decoder_instance[indx];
            es_decoder_instance->es_decoder          = NULL;
            es_decoder_instance->media_connection = XCONNECTION_INVALID;
            es_decoder_instance->device_no            = 0;
            es_decoder_instance->timer_callback      = NULL;
            es_decoder_instance->user_cookie          = 0;
            es_decoder_instance->pts.high                = 0;
            es_decoder_instance->pts.low                 = 0;
            status = OK;
            break;
        }
    }
    return status;
}

static STATUS InvalidateTransferInstance(XCONNECTION xconnection)
{
     UBYTE indx = 0;
     CAPTRANS_SUBTITLE_TRANSFER_INSTANCE *f_captrans_instance= NULL;
     STATUS status = NOT_OK;
    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"InvalidateEsDecoderInstance","Entry"));
     for (indx= 0U; indx < f_max_concurrent_conn; indx++)
     {
         if(f_captrans_transfer_instance[indx].media_connection == xconnection)
         {
             f_captrans_instance = &f_captrans_transfer_instance[indx];
             f_captrans_instance->media_connection = XCONNECTION_INVALID;
             f_captrans_instance->stream_handle = SVM_CAPTRANS_ESDECODE_STREAM_HANDLE_INVALID;
             status = OK;
             break;
         }
     }
     return status;
}
static CAPTRANS_SUBTITLE_TRANSFER_INSTANCE* RetrieveTransferInstance(XCONNECTION xconnection)
{
    UBYTE indx = 0;
    CAPTRANS_SUBTITLE_TRANSFER_INSTANCE *f_transfer_instance = NULL;
   TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrieveTransferInstance","Entry"));
    for (indx= 0U; indx < f_max_concurrent_conn; indx++)
    {
        if(f_captrans_transfer_instance[indx].media_connection == xconnection)
        {
            f_transfer_instance = &f_captrans_transfer_instance[indx];
            break;
        }
    }
    return f_transfer_instance;
}
static ES_DECODER_INSTANCE* RetrieveEsDecoderInstance(XCONNECTION xconnection)
{
    UBYTE indx = 0;
    ES_DECODER_INSTANCE *es_decoder_instance = NULL;

   TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrieveEsDecoderInstance","Entry"));

    for (indx= 0U; indx < f_max_concurrent_conn; indx++)
    {
        if(f_es_decoder_instance[indx].media_connection == xconnection)
        {
            es_decoder_instance = &f_es_decoder_instance[indx];
            break;
        }
    }
    return es_decoder_instance;
}

static ES_DECODER_INSTANCE* CreateEsDecoderInstance(XCONNECTION xconnection,MCM_MEDIACONN_TYPE mediaconn_type)
{
    ES_DECODER *es_decoder = NULL;
    ES_DECODER_INSTANCE *es_decoder_instance = NULL;
    ULONG indx;

   TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateEsDecoderInstance","Entry"));

    for (indx= 0U; indx < f_max_es_decoders; indx++)
    {
        if((f_es_decoder[indx].comp_handle != SVM_CAPTRANS_ESDECODE_COMP_HANDLE_INVALID) &&
            (f_es_decoder[indx].mc_type == mediaconn_type))
        {
            es_decoder = &f_es_decoder[indx];
            break;
        }
    }

    if(es_decoder != NULL)
    {
        for (indx= 0U; indx < f_max_concurrent_conn; indx++)
        {
            if(f_es_decoder_instance[indx].media_connection == XCONNECTION_INVALID)
            {
                f_es_decoder_instance[indx].media_connection = xconnection;
                f_es_decoder_instance[indx].es_decoder = es_decoder;
                es_decoder_instance = &f_es_decoder_instance[indx];
                break;
            }
        }
    }

    return es_decoder_instance;
}
static CAPTRANS_SUBTITLE_TRANSFER_INSTANCE * CreateTransferInstance(XCONNECTION xconnection, ULONG stream_handle)
{
    CAPTRANS_SUBTITLE_TRANSFER_INSTANCE *f_transfer_instance = NULL;
    ULONG indx;
   TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateTransferInstance","Entry"));
   TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateTransferInstance","xconnection:%d stream_handle :%d", xconnection, stream_handle));
    for (indx= 0U; indx < f_max_concurrent_conn; indx++)
    {
        TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateTransferInstance","indx(%d)", indx));
        if(f_captrans_transfer_instance[indx].media_connection == XCONNECTION_INVALID)
        {
            TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateTransferInstance","Freee entry found"));
            f_transfer_instance = &f_captrans_transfer_instance[indx];
            f_transfer_instance->media_connection = xconnection;
            f_transfer_instance->stream_handle = stream_handle;
            break;
        }
    }
    return f_transfer_instance;
}

static STATUS ConfigureTpidFilter( ES_DECODER_INSTANCE* es_decoder_instance, USHORT elementary_pid)
{
    STATUS status = NOT_OK;

   TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConfigureTpidFilter Entry","Demux No %d",es_decoder_instance->device_no));
    status = HDISHIM_ConfigureTpidFilter(es_decoder_instance->device_no, SUBTITLE_DATA_FILTER_ID, elementary_pid);
    if (status != NOT_OK)
    {
        es_decoder_instance->elementary_pid = elementary_pid;
        TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConfigureTpidFilter","PID =%d", elementary_pid));
    }
    return status;
}

static STATUS ConfigureEsDecoderDevice(XC_CONSUMER *pcons,ES_DECODER_INSTANCE* es_decoder_instance,UBYTE connection_type)
{
    STATUS status = NOT_OK;
    SVM_CAPTRANS_ESDECODE_DATA_SOURCE data_source = {0};
    XC_DECODER_CONSUMER *dec_cons = NULL;
    SYSTEMLANG_ISO639 lang;

    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConfigureEsDecoderDevice","Entry"));

    HDISHIM_GetEsFilterPath(es_decoder_instance->device_no, data_source.data_locator.pes_locator.es_filter_path);
    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConfigureEsDecoderDevice:"," ES Filter Path: %s",data_source.data_locator.pes_locator.es_filter_path));

    if (data_source.data_locator.pes_locator.es_filter_path != NULL)
    {
        status = HDISHIM_DmxGetTpid(es_decoder_instance->device_no, es_decoder_instance->elementary_pid, &data_source.data_locator.pes_locator.tpid_filter_id);
        if (status == OK)
        {
            dec_cons = XCGetDecoderConsumer(pcons->pcc);
            if (dec_cons != NULL)
            {
                /* Reset the status and set it according to the following func calls to reflect appropriate return status */
                status = NOT_OK;

                /* Create a system object and set the required attributes */
                if (SYSTEMOBJECT_STATUS_OK != SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_STI, &es_decoder_instance->data_system_object))
                {
                    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SYSTEMOBJECT_Create failed for","  data_source"));
                }
                else if (SYSTEMOBJECT_STATUS_OK != SYSTEMOBJECT_SetInteger(es_decoder_instance->data_system_object, SYSTEMOBJECT_STI_PROPID_I_TYPE, SYSTEMOBJECT_STI_SUBTITLE_TYPE_STANDARD_4_TO_3))
                {
                    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SYSTEMOBJECT_SetInteger failed for "," SYSTEMOBJECT_STI_PROPID_I_TYPE"));
                }
                else if (SYSTEMOBJECT_STATUS_OK != SYSTEMOBJECT_SetInteger(es_decoder_instance->data_system_object, SYSTEMOBJECT_STI_PROPID_I_ANCILLARY_PAGE_ID, dec_cons->modules[CT_SUBTITLES]->extra_module_data.subtitles_data->page_info.stream_data.dvb.ancillary_page_id))
                {
                    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SYSTEMOBJECT_SetInteger failed for "," SYSTEMOBJECT_STI_PROPID_I_ANCILLARY_PAGE_ID"));
                }
                else if (SYSTEMOBJECT_STATUS_OK != SYSTEMOBJECT_SetInteger(es_decoder_instance->data_system_object, SYSTEMOBJECT_STI_PROPID_I_COMPOSITION_PAGE_ID, dec_cons->modules[CT_SUBTITLES]->extra_module_data.subtitles_data->page_info.stream_data.dvb.composition_page_id))
                {
                    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SYSTEMOBJECT_SetInteger failed for","  SYSTEMOBJECT_STI_PROPID_I_COMPOSITION_PAGE_ID"));
                }
                else if (SYSTEMLANG_STATUS_OK != SYSTEMLANG_MapIso639((uint8_t*)&dec_cons->modules[CT_SUBTITLES]->extra_module_data.subtitles_data->language_data->current_language.lang, &lang))
                {
                    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SYSTEMLANG_MapIso639 failed"," for SYSTEMOBJECT_STI_PROPID_LANG_ISO639"));
                }
                else if (SYSTEMOBJECT_STATUS_OK != SYSTEMOBJECT_SetLanguage(es_decoder_instance->data_system_object, SYSTEMOBJECT_STI_PROPID_LANG_ISO639, lang))
                {
                    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SYSTEMOBJECT_SetLanguage failed for "," SYSTEMOBJECT_STI_PROPID_LANG_ISO639"));
                }
                else
                {
                    data_source.data_type               = SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES;
                    data_source.data_system_object      = es_decoder_instance->data_system_object;
                    data_source.data_behaviour_flags    = SVM_CAPTRANS_ESDECODE_BEHAVIOUR_FLAGS_NONE;

                    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Open "," and configure the Decoder"));
                    es_decoder_instance->es_decoder->pfn_open(es_decoder_instance->es_decoder_handle, true);
                    es_decoder_instance->es_decoder->pfn_configure(es_decoder_instance->media_connection, es_decoder_instance->es_decoder_handle, data_source, MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
                    status = OK;
                }
            }
            else
            {
                status = NOT_OK;
            }
        }
        else
        {
            TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HDIDmxGetTpid failed with","  status 0x%x ",status));
        }
    }
    else
    {
        TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HDIGetEsFilterPath "," failed"));
    }
    return status;
}

static STATUS InitiateDecodingData(XC_CONSUMER *pcons,ES_DECODER_INSTANCE* es_decoder_instance)
{
    STATUS status = NOT_OK;
    DVB_EVENT_REF dvb_event_ref = {0};
    SYSTEMLOCATOR_Handle src_locator = 0UL;
    SYSTEMLOCATOR_Handle dst_locator = 0UL;
    UBYTE dev_ip_address[SVM_CAPTRANS_REMOTE_DEVICE_IP_MAX_LENGTH];
    UBYTE *dest_folder_name = NULL;
    CONTEXT *pcontext = NULL;

    ConvertXLocatorToDVB(&(pcons->pcc->src_cfg.type.event), &dvb_event_ref);

    /* Create a source system locator and populate the same */
    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_PROGRAMME, &src_locator))
    {
        TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator creation failed for "," src_locator"));
    }
    else if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty(src_locator, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, dvb_event_ref.original_network_id))
    {
        TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator setting integer property failed for "," network id"));
    }
    else if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty(src_locator, SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, dvb_event_ref.transport_stream_id))
    {
        TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator setting integer property failed for "," transport_stream_id"));
    }
    else if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty(src_locator, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, dvb_event_ref.service_id))
    {
        TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator setting integer property failed for","  service_id"));
    }
    else if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty(src_locator, SYSTEMLOCATOR_PROPID_I_EVENT_ID, dvb_event_ref.event_id))
    {
        TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator setting integer property failed for "," event_id"));
    }
    else
    {
        // Create destination locator
        if (pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
        {
            if (OK == HNSMS_SessionGetDeviceIpByContextID(pcons->pcc->dest_cfg.type.context.context_id, dev_ip_address))
            {
                TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HNSMS_SessionGetDeviceIpByContextID success "," ip_addr %s",dev_ip_address));
                if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL, SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION,&dst_locator))
                {
                    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator creation failed for","  dst_locator"));
                }
                else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty(dst_locator,SYSTEMLOCATOR_PROPID_S_DESTINATION_IP_ADDRESS,dev_ip_address))
                {
                    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator setting string property failed "," for horizontal_dev_ip_addr "));
                }
                else
                {
                    status = OK;
                }
            }
            else
            {
                TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HNSMS_SessionGetDeviceIpByContextID "," returned ERROR "));
            }
        }
        else if (pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)
        {
            if (CONTEXT_GetContextByXconnection(pcons->pcc->xconnection, &pcontext) != OK)
            {
                TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CONTEXT_GetContextByXconnection "," returns ERROR "));
            }
            else
            {
                /* Form the destination path in disk (Ex: A:\<trans_prog_id>\<subt_file_name>)to dump the transcoded subtitle data */
                dest_folder_name = pcontext->player_context.param.transcode.dest_folder_name;
                strncat((char*)dest_folder_name, SUBTITLE_FILE_NAME, strlen((const char *)SUBTITLE_FILE_NAME));
            }

            if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_URI, SYSTEMLOCATOR_TYPE_FILE,&dst_locator))
            {
                TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator creation failed for"," FILE dst_locator"));
            }
            else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty(dst_locator,SYSTEMLOCATOR_PROPID_S_FILE,dest_folder_name))
            {
                TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Systemlocator setting string property failed "," for file_name "));
            }
            else
            {
                status = OK;
            }
        }

        if (status == OK)
        {
            TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Set the Locators "," Start Filtering and Decoding"));
            es_decoder_instance->es_decoder->pfn_set_locators(es_decoder_instance->es_decoder_handle,src_locator,dst_locator);

            es_decoder_instance->es_decoder->pfn_start_filtering(es_decoder_instance->es_decoder_handle);

            es_decoder_instance->es_decoder->pfn_start_decoding(es_decoder_instance->es_decoder_handle);

            SYSTEMLOCATOR_Delete(dst_locator);
            SYSTEMLOCATOR_Delete(src_locator);
        }

    }
    return status;
}

static ULONG ConvertPtsToMilliSeconds(ClockValue val)
{
    ULONG millis;

    /* There are 90 PTS ticks per millisecond. This function works by first
    doing a right shift on the ClockValue, thereby allowing it to fit into
    a uint32_t, and then dividing the result by 45 to give a total division
    factor of 90. */

    millis = (val.low >> 1U) & 0x7FFFFFFFU; /* ensures that bit 31 = 0 as bits introduced by right shifted are undefined */
    millis |= (val.high << 31U); /* Ensure that bit 31 is set if val.high LSB is set */

    millis /= 45U;

    return millis;
}

static ULONG CalculateDelay(ClockValue pts, ClockValue stc )
{
    ULONG diff;
    ULONG pts_milli;
    ULONG stc_milli;
    ULONG diff_ms = 0;

    /* High part may only be 0 or 1 - raise an error if it isn't */
    if ((pts.high > 1U) || (stc.high > 1U))
    {
        TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"pts or","  stc out of range"));
    }
    else
    {
        pts_milli = ConvertPtsToMilliSeconds(pts);
        stc_milli = ConvertPtsToMilliSeconds(stc);

        if (pts_milli > stc_milli)
        {
            diff = pts_milli - stc_milli;
                diff_ms = (int32_t)diff;
        }
        else
        {
            diff = stc_milli - pts_milli;
            diff_ms = (0 - (int32_t)diff);
        }
    }
    TRANS_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CalculateDelay: "," Delay is %ld",diff_ms));
    return diff_ms;
}

static void TimerCallback(ULONG tag, ULONG handle)
{
    ES_DECODER_INSTANCE *es_decoder_instance = NULL;

    es_decoder_instance = RetrieveEsDecoderInstance(handle);
    if (es_decoder_instance != NULL)
    {
         es_decoder_instance->timer_callback(tag, es_decoder_instance->pts, es_decoder_instance->user_cookie) ;
    }
}

#endif


/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Context and Control Services
*  Task/Module Name    : SP CCS
*  File Name           : vwss_sp_ccs_resp.c
*  Author              : Vamsi Krishna U
*  Originated          : 04-July-2014
*
*  Description         : This file provides the interfaces to interact
*                        with the CCS module

*
******************************************************************************/
    /* standard library includes */
#include "time.h"
#include "sqlite3.h"
    /* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"


#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidev.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"
#include "apierror.h"
#include "apiplay.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* APP ENGINE INCLUDES */
#include "storage.h"
#include "vws_mem.h"
#include "mediaplayer.h"

    /* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"

#include "vws_platform.h"
#include "appbase.h"
#include "streamstate.h"
#include "parental.h"
#include "remoteaction.h"
#include "transportstream.h"
#include "videoguard.h"
#include "vwss_sp_ccs.h"
#ifdef ENABLE_RCE_SUPPORT
#include "ceb_api.h"
#include "uplayer.h"
#endif
#include "vws_cmn_cfg.h"
#include "apidlddg.h"
#include "diagnostics.h"
#include "stream.h"
#include "threadpool_api.h"
#include "lpsapi_common.h"
#include "dpp_pvr_api.h"
#include "vwss_sp_ccs_async_resp.h"
#include "vwss_ctx_cache.h"


/***************Static Macros*****************************************/

#define IS_REQ_TYPE_MAIN(req) (req == CCS_REQ_TYPE_MAIN_PLAYOUT)
#define IS_REQ_TYPE_MAIN_OR_SPEED_OR_POS(req) (req == CCS_REQ_TYPE_MAIN_PLAYOUT || req == CCS_REQ_TYPE_MAIN_SPEED ||  req == CCS_REQ_TYPE_MAIN_POSITION)
#define IS_REQ_TYPE_MAIN_OR_SPEED(req) (req == CCS_REQ_TYPE_MAIN_PLAYOUT || req == CCS_REQ_TYPE_MAIN_SPEED )
#define IS_REQ_TYPE_MAIN_OR_POS(req) (req == CCS_REQ_TYPE_MAIN_PLAYOUT || req == CCS_REQ_TYPE_MAIN_POSITION )
#define IS_REQ_TYPE_UI_DIALOG(req) (req == CCS_REQ_TYPE_UI_DIALOG)
#ifdef ENABLE_RCE_SUPPORT
#define IS_REQ_TYPE_SNAPSHOT(req) (req == CCS_REQ_TYPE_MAIN_SNAPSHOT)
#define CCS_IMAGE_FORMAT_BMP      "bmp"
#endif
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
#define VWSS_CCS_NAMESPACE     "ns:ccs"
#define VWSS_CCS_NAMESPACE_URL "http://www.cisco.com/ccs"
#define VWSS_CCS_NODE_NAME     "ccs-sync-results"
#endif

#define STREAM_TYPE_HTTP_LOCAL_PLAYBACK     (const char *)"HTTP_LOCAL_PLAYBACK"

/***************Static functions Declarations*****************************/

static SYSTEM_STATUS FramePlayoutMainJSONResponse(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS FramePlayoutObjectsJSONResponse(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS FramePlayoutVolumeJSONResponse(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS AddPlayoutObjectsInfoToJson(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS AddVolumeInfoToJson(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS GetCommonInfo(SP_CCS_CONTEXT *ctx);
#ifdef ENABLE_RCE_SUPPORT
static SYSTEM_STATUS ProcessSnapShotRequestAndFrameJSONResponse(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS ConvertImageFormatToCebImageEncodingType(char *format ,
                                                             CEB_IMAGE_ENCODING_TYPE *encoding_type);
#endif
static SYSTEM_STATUS ProcessFtiSetup(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS VWSSFifoWrite(SP_CCS_CONTEXT *ctx );
static SYSTEM_STATUS ProcessCCSPutRequest(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS AddPlayerStateItemType(STREAM_TYPE streamtype,SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS AddPlayBackEOFAndErrorStateObject(STREAM_TYPE stream_type,STREAM_STATE StreamState,SP_CCS_CONTEXT *ctx,LONG speed);
static SYSTEM_STATUS  AddInstanceToPlayOutMain(SP_CCS_CONTEXT *ctx,LOCATOR locator);
static SYSTEM_STATUS GetErrorState(SP_CCS_CONTEXT *ctx,STREAM_TYPE stream_type,char* error_code,BOOLEAN *error_status,char* msg,BOOLEAN *input_object);
static SYSTEM_STATUS GetCAErrorState(SP_CCS_CONTEXT *ctx, STREAM_TYPE stream_type, char* error_code, BOOLEAN *error_status, char* msg,BOOLEAN *input_object);
static SYSTEM_STATUS GetTunerErrorState(SP_CCS_CONTEXT *ctx, STREAM_TYPE stream_type, char* error_code, BOOLEAN *error_status, char* msg,BOOLEAN *input_object);
static SYSTEM_STATUS AddPlayBackStateObject(BOOLEAN error_status,STREAM_TYPE stream_type,STREAM_STATE stream,LONG speed,SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS AddEOFBOFObjectToPlayerState(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS AddErrorObjectToPlayerState(SP_CCS_CONTEXT *ctx,char *error_code,char *osd_msg);

static SYSTEM_STATUS PrepareInstanceJsonResponse(SP_CCS_CONTEXT *ctx,LOCATOR locator, GRID_EVENT_INFO event_info);
static SYSTEM_STATUS PreparePVRInstanceJsonResponse(VWS_JSON_Context_t *json_resp, LOCATOR locator, DP_PVR_CATALOG_ITEM_DETAILS *catalog_item);

static void MapAudioTypeToString(AUDIO_COMPONENT_TYPE type, AUDIO_COMPONENT_CONTENT_TYPE content_type, _out_ char *audio_content_string);
static SYSTEM_STATUS AddAudioTracksInfo(SP_CCS_CONTEXT *ctx,XCONNECTION xconn);
static void GetTunerErrorSignalLoss(char* error_code, char* msg);
static void GetTunerErrorSignalError(char* error_code, char* msg);
static void GetTunerErrorNoPlayOut(char* error_code, char* msg);
static void GetTunerErrorTunerNonExistent(char* error_code, char* msg);
static SYSTEM_STATUS InitialiseSPNotificationContext(SP_CCS_CONTEXT *ctx);
static SYSTEM_STATUS GetDeviceID (UBYTE *ChipsetId );

static APP_CA_MSG_PRIORITY_AND_TEXT f_err_no[VWSS_TOTAL_ERROR_NUM]=VWSS_ERROR_TABLE;
static const char f_vwss_config_filename[] = "vwss.cfg";

typedef struct _TUNER_ERROR_STATUS
{
    STREAM_TYPE stream_type;
    TUNING_STATUS tuning_status;
    void (*get_tuning_error_state_func)(char* error_code, char* msg);
} TUNER_ERROR_STATUS;

/******************************************************************************
 *  Function Name : VWSS_SP_CCS_ExecReqAndFrameJSONResp
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_CCS_ExecReqAndFrameJSONResp(SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();
    if (!ctx)
    {
        VWSS_LOG_ERROR(("VWSS_SP_CCS_ExecReqAndFrameJSONResp Invalid parameters failed.."));
        return status;
    }
    /*Add PUT method response*/
    if(strcmp(ctx->request_params->method, HTTP_REQ_PUT) == 0)
    {
        status = ProcessCCSPutRequest(ctx);
        VWSS_LOG_INFO(("ProcessCCSPutRequest  =%x",status));
    }
    else
    {
    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = GetCommonInfo(ctx)))
        {
            VWSS_LOG_ERROR(("GetCommonInfo failed.."));
        }
        else if (IS_REQ_TYPE_MAIN(ctx->ccs_req_type) &&
            !SYSTEM_STATUS_IS_OK(status = FramePlayoutMainJSONResponse(ctx)))   /*This Adds URI and instance to playout/main response*/
        {
            VWSS_LOG_ERROR(("FramePlayoutMainJSONResponse failed.."));
        }
        else if (IS_REQ_TYPE_MAIN_OR_SPEED_OR_POS(ctx->ccs_req_type) &&
            !SYSTEM_STATUS_IS_OK(status = FramePlayoutObjectsJSONResponse(ctx)))    /*This add all the playerstate objects like speed,position and other optional objects*/
        {
            VWSS_LOG_ERROR(("FramePlayoutObjectsJSONResponse failed.."));
        }
        else if (IS_REQ_TYPE_MAIN(ctx->ccs_req_type) &&
            !SYSTEM_STATUS_IS_OK(status = FramePlayoutVolumeJSONResponse(ctx)))
        {
            VWSS_LOG_ERROR(("FramePlayoutVolumeJSONResponse failed.."));
        }
        else if (IS_REQ_TYPE_UI_DIALOG(ctx->ccs_req_type) &&
            !SYSTEM_STATUS_IS_OK(status = FrameInputObjectJSONResponse(ctx)))
        {
            VWSS_LOG_ERROR(("FrameInputObjectJSONResponse failed.."));
        }
#ifdef ENABLE_RCE_SUPPORT
        else if (IS_REQ_TYPE_SNAPSHOT(ctx->ccs_req_type)  &&
            !SYSTEM_STATUS_IS_OK(status = ProcessSnapShotRequestAndFrameJSONResponse(ctx)))
        {
            VWSS_LOG_ERROR(("ProcessSnapShotRequestAndFrameJSONResponse failed.."));
        }
#endif
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed.."));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
   }
   VWSS_LOG_INFO(("VWSS_SP_CCS_ExecReqAndFrameJSONResp -- Exit  STATUS[0x%x]", status));
   return status;
}

SYSTEM_STATUS VWSS_SP_CCS_FrameNotificationJSONResp(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS *notification)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SP_CCS_CONTEXT ctx = {0};
    VWSS_SP_REQUEST_PARAMS request_params={{0},NULL,0,NULL,0,NULL,0,NULL,NULL};
    UBYTE uri[VWSS_MAX_URI_LENGHT]={0};



    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("\n speed %ld pos %ld stream_type %ld ,notification %ld, viewing_problem =%ld,pin_status=%ld event_type=%s tuning_status=%d \n",
                                                            notification->speed,notification->position,notification->stream_type,
                                        notification->notification,notification->viewing_problem,notification->pin_status,notification->event_type,notification->tuning_status));


    do
    {
        ctx.request_params=&request_params;
        request_params.path=uri;
        memcpy(&ctx.payload_params.ccs_notifcation_params,notification,sizeof(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS));
        if(!SYSTEM_STATUS_IS_OK(status = InitialiseSPNotificationContext(&ctx)))
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("InitJsonContext failed.."));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx.json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx.json_resp,JSON_STRING_EVENTTYPE,(const char*)notification->event_type)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
            status = VWSS_API_STATUS_ERROR;
        }
        if (!SYSTEM_STATUS_IS_OK(status = GetCommonInfo(&ctx)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_CCS_FrameNotificationJSONResp GetCommonInfo failed.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = FramePlayoutMainJSONResponse(&ctx)))
        {
            VWSS_LOG_ERROR(("FramePlayoutMainJSONResponse failed.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = FramePlayoutObjectsJSONResponse(&ctx)))
        {
            VWSS_LOG_ERROR(("FramePlayoutObjectsJSONResponse failed.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = FramePlayoutVolumeJSONResponse(&ctx)))
        {
            VWSS_LOG_ERROR(("FramePlayoutVolumeJSONResponse failed.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx.json_resp)))
        {
             VWSS_LOG_ERROR(("VWS_JSON_EndObject failed.."));
             status = VWSS_API_STATUS_ERROR;
             break;
        }
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
        /* Call RNC function with JSON string ,size and eventType */
        RNC_XMPP_ADPT_Publishnode(VWSS_CCS_NODE_NAME, VWSS_CCS_NAMESPACE, VWSS_CCS_NAMESPACE_URL, notification->event_type, ctx.json_resp.buffer);
#endif
    }while(0);

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(&ctx.json_resp)))
    {
        VWSS_LOG_ERROR(("TermJsonContext failed"));
        status = VWSS_API_STATUS_ERROR;
    }

    if (!SYSTEM_STATUS_IS_OK(VWS_free(notification)))
    {
         VWSS_LOG_ERROR(("VWSS_SP_CCS_FrameNotificationJSONResp: VWS_free failed 0x%x", status));
    }
    else
    {
        notification = NULL;
    }

    VWSS_LOG_INFO(("VWSS_SP_CCS_FrameNotificationJSONResp -- Exit  STATUS[0x%x]", status));
    return status;

}


/*************************Static Functions Definitions **************************/

static SYSTEM_STATUS ProcessCCSPutRequest(SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_LOG_FN_ENTRY();

    if (ctx->ccs_req_type == CCS_REQ_TYPE_CONTROL_KEY)
    {
            if(!SYSTEM_STATUS_IS_OK(status = VWSSFifoWrite(ctx)))
            {
                VWSS_LOG_ERROR(("FIFO Write  failed.."));
            }
    }
    if (ctx->ccs_req_type == CCS_REQ_TYPE_MAIN_SPEED)
    {
            if(!SYSTEM_STATUS_IS_OK(status =  VWSS_ProcessSetSpeedRequest(ctx)))
            {
                    VWSS_LOG_ERROR(("VWSS_ProcessSetSpeedRequest... "));
            }
    }
    if (ctx->ccs_req_type == CCS_REQ_TYPE_MAIN_POSITION)
    {
        if(!SYSTEM_STATUS_IS_OK(status =  VWSS_ProcessSetPositionRequest(ctx)))
        {
            VWSS_LOG_ERROR((" ProcessSetPositionRequest... "));
        }
    }
    if(ctx->ccs_req_type == CCS_REQ_TYPE_MAIN_VOLUME)
    {
            if(!SYSTEM_STATUS_IS_OK(status =  VWSS_ProcessSetVolumeAndMuteRequest(ctx)))
            {
                    VWSS_LOG_ERROR((" ProcessSetVolumeAndMuteRequest... "));
            }
     }
     if (ctx->ccs_req_type == CCS_REQ_TYPE_MAIN_PLAYOUT)
     {
            if(!SYSTEM_STATUS_IS_OK(status =  VWSS_ProcessStartPlayoutRequest(ctx)))
            {
                    VWSS_LOG_ERROR((" ProcessStartPlayoutRequest... "));
            }
    }
    if (ctx->ccs_req_type == CCS_REQ_TYPE_PLATFORM_FTI_SETUP)
    {
            if(!SYSTEM_STATUS_IS_OK(status = ProcessFtiSetup(ctx)))
            {
                    VWSS_LOG_ERROR(("ProcessFtiSetup Failed.."));
            }
    }

    VWSS_LOG_INFO(("Process_CCS_PutRequest -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS VWSSFifoWrite(SP_CCS_CONTEXT *ctx )
{
     SYSTEM_STATUS status = VWSS_API_STATUS_OK;
     uint32_t    key_to_write = 0;
     int VWSS_fifo_WriteFD=-1;

     VWSS_LOG_FN_ENTRY();

    if(ctx->payload_params.control_key.down_flag)
    {
        key_to_write |= KEY_DOWN_BIT_SET;
    }
    key_to_write |= ctx->payload_params.control_key.key_val;

    VWSS_SP_GetFifoconfiguration(&VWSS_fifo_WriteFD);

    if((uint32_t)write((int)VWSS_fifo_WriteFD, (char*)&key_to_write,sizeof(key_to_write)) != sizeof(key_to_write))
    {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("Error writing to fifo fd "));
    }

    VWSS_LOG_INFO(("VWSS_FifoWrite -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS FramePlayoutMainJSONResponse(SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    LOCATOR locator      = {0};

    VWSS_LOG_FN_ENTRY();

    if(ctx->payload_params.ccs_notifcation_params.notification)
    {
         memcpy(&locator,&(ctx->payload_params.ccs_notifcation_params.locator),sizeof(LOCATOR));
    }
    else
    {
        if (OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(ctx->context_id, &locator))
        {
            /* In case of error while getting decoder locator, stream might not
               be running(for example : bootup scenario). Hence not returing error */
            VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderLocator failed.."));
        }
    }

    if(locator.loc_type == LOCATOR_TYPE_DVB_SERVICE || locator.loc_type == LOCATOR_TYPE_DVB_REF_SERVICE ||locator.loc_type == LOCATOR_TYPE_DVB_TS_SERVICE)
    {
        if (OK != ENGAPIDvbEimGetCurrentEventInfo(&locator))
        {
            VWSS_LOG_ERROR(("ENGAPIDvbEimGetCurrentEventInfo failed..So Get Service CI "));
        }
    }

    if (!SYSTEM_STATUS_IS_OK(status =
            VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            JSON_STRING_URI, (char*)ctx->request_params->path)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =AddInstanceToPlayOutMain(ctx, locator)))
    {
        VWSS_LOG_ERROR(("AddInstanceToPlayOutMain ."));
    }

    VWSS_LOG_INFO(("FramePlayoutMainJSONResponse -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS  AddInstanceToPlayOutMain(SP_CCS_CONTEXT *ctx,LOCATOR locator)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    GRID_EVENT_INFO event_info={0};
    UBYTE event_description[VWS_MAX_SYNOPSIS_LENGHT]={0};
    UBYTE event_name[VWS_MAX_EVENT_TITLE_LENGTH]={0};
    int synopsis_max_size=VWS_MAX_SYNOPSIS_LENGHT;
    DP_PVR_CATALOG_ITEM_DETAILS catalog_item ={0};

    VWSS_LOG_FN_ENTRY();

    event_info.event_title=event_name;
    event_info.synopsis=event_description;

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,JSON_STRING_INSTANCE)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem.."));
        status=VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status=VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
    }
    else
    {
        if(locator.loc_type==LOCATOR_TYPE_DVB_EVENT)
        {
            if(SYSTEM_STATUS_IS_OK(status=DPPEvent_API_GetSchEventInfoByEventID(locator.loc.evt_ref,&event_info,synopsis_max_size,VWS_MAX_EVENT_TITLE_LENGTH)))
            {
                if(!SYSTEM_STATUS_IS_OK(status=PrepareInstanceJsonResponse(ctx,locator,event_info)))
                {
                     VWSS_LOG_ERROR(("PrepareInstanceJsonResponse.."));
                             status  = VWSS_API_STATUS_ERROR;
                }
            }
        }
        else if(locator.loc_type==LOCATOR_TYPE_XTV_EVENT)   /*When STB boots up there may be delay in event acquistion*/
        {
            if(SYSTEM_STATUS_IS_OK(status = DPPPVR_API_GetLocatedProgramInfo(&catalog_item, locator.loc.xtv_prog_id)))
            {
                if(!SYSTEM_STATUS_IS_OK(status = PreparePVRInstanceJsonResponse(&ctx->json_resp, locator, &catalog_item)))
                {
                     VWSS_LOG_ERROR(("PreparePVRInstanceJsonResponse failed."));
                     status  = VWSS_API_STATUS_ERROR;
                }
            }
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_End failed."));
        }
    }
    VWSS_LOG_INFO(("AddInstanceToPlayOutMain -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS PrepareInstanceJsonResponse(SP_CCS_CONTEXT *ctx,LOCATOR locator, GRID_EVENT_INFO event_info)
{
    uint64_t start_date_time = 0U;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char genre_buf[16]={0};
    int left_nibble=0, right_nibble=0;
    VIDEOGUARD_CA_STATUS  ca_status={0};
    UBYTE broadcaster_name[MAX_STRING_LENG]={0};
    struct vws_cfg_element cfg_elem = { "VWSS_COMMON","VWSS_BROADCASTER_NAME" ,VWS_CFG_EL_TYPE_STRING,(void*)broadcaster_name };

        VWSS_LOG_FN_ENTRY();

    /* CONTENTID = dvb_reference */
    status|=VWS_JSON_AddItem(&ctx->json_resp, JSON_RESULT_FIELD_EVENT_CONTENTID);
    sprintf((char *)locator.content_identifier,"dvb://%04X.%04X.%04X",
                                                           locator.loc.evt_ref.original_network_id,
                                                           locator.loc.evt_ref.transport_stream_id,
                                                           locator.loc.evt_ref.service_id);

    status|=VWS_JSON_AddString(&ctx->json_resp, locator.content_identifier);

            /* EVENTID */
        status|=VWS_JSON_AddItem(&ctx->json_resp, JSON_RESULT_FIELD_EVENT_EVENTID);
        status|=VWS_JSON_AddUint32(&ctx->json_resp, locator.loc.evt_ref.event_id);

                   /* DURATION */
        status|=VWS_JSON_AddItem(&ctx->json_resp, JSON_RESULT_FIELD_EVENT_DURATION);
        status|=VWS_JSON_AddUint32(&ctx->json_resp, event_info.event_duration);

                    /* EVENT START_DATE_TIME */
        start_date_time = event_info.start_date_time.mutc;
        start_date_time = start_date_time * 1000U;
        status|=VWS_JSON_AddItem(&ctx->json_resp, JSON_RESULT_FIELD_EVENT_BROADCAST_DATE_TIME);
        status|=VWS_JSON_Add64Bits(&ctx->json_resp, start_date_time);

                    /* EVENT NAME */
        status|=VWS_Format_DvbString_Property_To_JSON(&ctx->json_resp,JSON_RESULT_FIELD_EVENT_TITLE,event_info.event_title);

        status|=VWS_JSON_AddItem(&ctx->json_resp, JSON_RESULT_FIELD_EVENT_SOURCE);
        status|=VWS_JSON_AddString(&ctx->json_resp, "ltv");

            /* EVENT PARENTAL RATING */
        status|=VWS_JSON_AddItem(&ctx->json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING);
        status|=VWS_JSON_StartObject(&ctx->json_resp);
        {
            status|=VWS_JSON_AddItem(&ctx->json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME);
                status|=VWS_JSON_AddString(&ctx->json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME_VALUE);
                status|=VWS_JSON_AddItem(&ctx->json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_RATING);
                status|=VWS_JSON_AddUint32(&ctx->json_resp, event_info.event_rating);
        }
        status|=VWS_JSON_EndObject(&ctx->json_resp);

             /* EVENT GENRE */
        status|=VWS_JSON_AddItem(&ctx->json_resp, JSON_RESULT_FIELD_EVENT_GENRE);
        status|=VWS_JSON_StartArray(&ctx->json_resp);
        left_nibble=((event_info.user_nibble >> 4) & 0x0F);
        right_nibble=(event_info.user_nibble & 0x0F);
        sprintf(genre_buf, "%01x~%01x", left_nibble, right_nibble);
        status|=VWS_JSON_AddString(&ctx->json_resp, genre_buf);

        status|=VWS_JSON_EndArray(&ctx->json_resp);

        /* EVENT ATTRIBUTES: TO BE VERIFIED */
        /*TO DO*/

       if (OK!=ENGAPIVideoguardGetCAStatus (ctx->context_id,&ca_status))
       {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCAStatus failed."));
            status=VWSS_API_STATUS_ERROR;
       }
       else
       {
            status|=VWS_JSON_AddItem(&ctx->json_resp, JSON_RESULT_FIELD_NDSDRMATTRIBUTES);
                status|=VWS_JSON_StartObject(&ctx->json_resp);
        {
                    status|=VWS_JSON_AddItem(&ctx->json_resp, "isIppv");
            status|=VWS_JSON_AddBool(&ctx->json_resp, ((ca_status.entitlement_type == CA_ENTITLEMENT_PPV)?1:0));

                        status|=VWS_JSON_AddItem(&ctx->json_resp, "isOppv");
            status|=VWS_JSON_AddBool(&ctx->json_resp, ((ca_status.entitlement_type == CA_ENTITLEMENT_OPPV)?1:0));

                        status|=VWS_JSON_AddItem(&ctx->json_resp, "isSubscription");
            status|=VWS_JSON_AddBool(&ctx->json_resp, ((ca_status.entitlement_type == CA_ENTITLEMENT_SUBSCRIPTION)?1:0));

                        status|=VWS_JSON_AddItem(&ctx->json_resp, "isDrmFree");
            status|=VWS_JSON_AddBool(&ctx->json_resp, false);
                 }
             status|=VWS_JSON_EndObject(&ctx->json_resp);
    }
         /* EVENT SYNOPSIS */
       status|=VWS_Format_DvbString_Property_To_JSON(&ctx->json_resp,JSON_RESULT_FIELD_EVENT_SYNOPSIS,event_info.synopsis);

                    /* EVENT BROADCASTER */
        status|=VWS_JSON_AddItem(&ctx->json_resp, JSON_RESULT_FIELD_EVENT_BROADCASTER);
    if (VWS_CMN_ReadConfiguration(f_vwss_config_filename, &cfg_elem, 1) == VWS_STATUS_OK)
        {
            status|=VWS_JSON_AddString(&ctx->json_resp, broadcaster_name);
        }
    else
    {
        VWSS_LOG_ERROR(("VWS_CMN_ReadConfiguration failed."));
            status=VWSS_API_STATUS_ERROR;
    }

       VWSS_LOG_INFO(("PrepareInstanceJsonResponse -- Exit  STATUS[0x%x]", status));
       return status;
}

static SYSTEM_STATUS PreparePVRInstanceJsonResponse(VWS_JSON_Context_t *json_resp, LOCATOR locator, DP_PVR_CATALOG_ITEM_DETAILS *catalog_item)
{
    SYSTEM_STATUS       status = VWSS_API_STATUS_OK;
    char genre_buf[VWSS_GENRE_BUFFER_LENGTH] = {0};
    VWSS_LOG_FN_ENTRY();

    /*uri for PVR Instance*/
    if(catalog_item->uri[0] != 0)
    {
        status |= VWS_JSON_AddItem(json_resp, JSON_STRING_URI);
        status |= VWS_JSON_AddString(json_resp, (char*)catalog_item->uri);
    }
    /*created time - YYYY-MM-DDThh:mm:ssZ*/
    if(catalog_item->time_created != 0)
    {
        status |= VWS_Format_PPS_TIMEDATE_To_JSON(json_resp,JSON_RESULT_FIELD_EVENT_CREATED,catalog_item->time_created);
    }
    /*last modified time - YYYY-MM-DDThh:mm:ssZ*/
    if(catalog_item->time_lastmodified != 0)
    {
        status |= VWS_Format_PPS_TIMEDATE_To_JSON(json_resp,JSON_RESULT_FIELD_EVENT_LASTMODIFIED,catalog_item->time_lastmodified);
    }
    /*type - LINEAR-RECORDING, REMINDER, PDL, RECURRENCE*/
    if(catalog_item->type[0] != 0)
    {
        status |= VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_TYPE);
        status |= VWS_JSON_AddString(json_resp, (char*)catalog_item->type);
    }
    /*state - BOOKED, RECORDING, RECORDED, DOWNLOADING, DOWNLOADED, FAILED, DELETED, EXPIRED, ACTIVE*/
    if(catalog_item->state[0] != 0)
    {
        status |= VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_STATE);
        status |= VWS_JSON_AddString(json_resp, (char*)catalog_item->state);
    }
    /*title - title of the event*/
    if(catalog_item->title[0] != 0)
    {
        /*title in UTF-8 format*/
        status |= VWS_Format_String_Property_To_JSON(json_resp, JSON_RESULT_FIELD_EVENT_TITLE,(char*)catalog_item->title);
    }
    /*content details*/
    if((catalog_item->event_type == DP_PVR_BOOKING_TYPE_DOWNLOAD) || ((catalog_item->event_type == DP_PVR_BOOKING_TYPE_RECORD) && (catalog_item->booking_strategy != DP_PVR_BOOKING_STRATEGY_TIME)))  /*content details not valid for TBR*/
    {
        status |= VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_CONTENT_DETAILS);
        status |= VWS_JSON_StartObject(json_resp);
        if(catalog_item->content.synopsis[0] != 0)
        {
            /*synopsis in UTF-8 format*/
            status |= VWS_Format_String_Property_To_JSON(json_resp, JSON_RESULT_FIELD_EVENT_SYNOPSIS,(char*)catalog_item->content.synopsis);
        }
        /* EVENT PARENTAL RATING */
        status|=VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING);
        status|=VWS_JSON_StartObject(json_resp);
        {
            status|=VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME);
            status|=VWS_JSON_AddString(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME_VALUE);
            status|=VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_RATING);
            status|=VWS_JSON_AddUint32(json_resp, catalog_item->content.rating);
        }
        status |= VWS_JSON_EndObject(json_resp);
        /* GENREE ADD*/
        status|=VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_GENRE);
        status|=VWS_JSON_StartArray(json_resp);
        snprintf(genre_buf,VWSS_GENRE_BUFFER_LENGTH,"%01x~%01x", catalog_item->content.genre, catalog_item->content.sub_genre);
        status|=VWS_JSON_AddString(json_resp, genre_buf);
        status|=VWS_JSON_EndArray(json_resp);
        status |= VWS_JSON_EndObject(json_resp);
    }
    /*start time - YYYY-MM-DDThh:mm:ssZ*/
    if(catalog_item->start_time != 0)
    {
        status |= VWS_Format_PPS_TIMEDATE_To_JSON(json_resp,JSON_RESULT_FIELD_EVENT_START_TIME,catalog_item->start_time);
    }
    /*duration - hh:mm:ss*/
    if(catalog_item->duration != 0)
    {
        status |= VWS_Format_PPS_Duration_To_JSON(json_resp,JSON_RESULT_FIELD_EVENT_DURATION,catalog_item->duration);
    }
    /*channelID of catalog item */
    if(catalog_item->channel_id[0] != 0)
    {
        status |= VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_CHANNELID);
        status |= VWS_JSON_AddString(json_resp, (char*)catalog_item->channel_id);
    }
    /*scheduleInstance of catalog item*/
    if(catalog_item->scheduleInstance[0] != 0)
    {
        status |= VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_SCHEDULEINSTANCE);
        status |= VWS_JSON_AddString(json_resp, (char*)catalog_item->scheduleInstance);
    }
    /*booking start time - YYYY-MM-DDThh:mm:ssZ*/
    if(catalog_item->booking_start_time != 0)
    {
        status |= VWS_Format_PPS_TIMEDATE_To_JSON(json_resp,JSON_RESULT_FIELD_EVENT_BOOKING_START_TIME,catalog_item->booking_start_time);
    }
    /*boking duration - hh:mm:ss*/
    if(catalog_item->booking_duration != 0)
    {
        status |= VWS_Format_PPS_Duration_To_JSON(json_resp,JSON_RESULT_FIELD_EVENT_BOOKING_DURATION,catalog_item->booking_duration);
    }
    /*series ID - series ID*/
    if(catalog_item->series_id[0] != 0)
    {
        status |= VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_SERIESID);
        status |= VWS_JSON_AddString(json_resp, (char*)catalog_item->series_id);
    }
    /*type of recurrence*/
    if(catalog_item->recurrence[0] != 0)
    {
        status |= VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_RECURRENCE);
        status |= VWS_JSON_AddString(json_resp, (char*)catalog_item->recurrence);
    }
    /*keep - keep flag for content in disk*/
    status |= VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_KEEP);
    if(catalog_item->keep)
    {
        status |= VWS_JSON_AddBool(json_resp, true);
    }
    else
    {
        status |= VWS_JSON_AddBool(json_resp, false);
    }
    /*booking type - EVENT/TIME*/
    if(catalog_item->booking_type[0] != 0)
    {
        status |= VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_BOOKING_TYPE);
        status |= VWS_JSON_AddString(json_resp, (char*)catalog_item->booking_type);
    }
    /*size on disk - in bytes*/
    if(catalog_item->size_on_disk != 0)
    {
        status |= VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_SIZE_ON_DISK);
        status |= VWS_JSON_AddUint32(json_resp, catalog_item->size_on_disk);
    }
    /*playable - enough content for PDL playback*/
    if(catalog_item->event_type == DP_PVR_BOOKING_TYPE_DOWNLOAD)
    {
        status |= VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PLAYABLE);
        if(catalog_item->playable)
        {
            status |= VWS_JSON_AddBool(json_resp, true);
        }
        else
        {
            status |= VWS_JSON_AddBool(json_resp, false);
        }
    }
    /*viewed object*/
    if(catalog_item->last_viewed_position != 0)
    {
        status |= VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_VIEWED);
        status |= VWS_JSON_StartObject(json_resp);
        status |= VWS_Format_PPS_Duration_To_JSON(json_resp,JSON_RESULT_FIELD_EVENT_VIEWED_POSITION,catalog_item->last_viewed_position);
        status |= VWS_JSON_EndObject(json_resp);
    }

    VWSS_LOG_INFO(("PreparePVRInstanceJsonResponse -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS FramePlayoutObjectsJSONResponse(SP_CCS_CONTEXT *ctx)
{
        SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
        VWSS_LOG_FN_ENTRY();


    if (!SYSTEM_STATUS_IS_OK(status =
            VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_PLAYERSTATE)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = AddPlayoutObjectsInfoToJson(ctx)))
    {
        VWSS_LOG_ERROR(("AddPlayoutObjectsInfoToJson failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }

    VWSS_LOG_INFO(("FramePlayoutObjectsJSONResponse -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS FramePlayoutVolumeJSONResponse(SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status  = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status =
        VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_VOLUMESTATE)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = AddVolumeInfoToJson(ctx)))
    {
        VWSS_LOG_ERROR(("AddVolumeInfoToJson failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }

    VWSS_LOG_INFO(("FramePlayoutVolumeJSONResponse -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS AddPlayoutObjectsInfoToJson(SP_CCS_CONTEXT *ctx)
{
    LONG            position = 0;
    LONG            speed = 0;
    XCONNECTION     xconnection = XCONNECTION_INVALID;
    STREAM_TYPE     stream_type = STREAM_TYPE_NONE;
    STREAM_STATE    current_stream_state = STREAM_STATE_NONE;
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    char            speed_str[VWSS_SPEED_STRING_LENGTH]={0};

    VWSS_LOG_FN_ENTRY();

    if (XSTATUS_ERROR == ENGAPIStreamStateGetCurrentDecoderInfoEx(
                ctx->context_id, &xconnection, &stream_type))
    {
                /* In case of error, stream is not running, hence not returning error.
                     But instead returning player state as none at the end */
                VWSS_LOG_ERROR(("STREAM_GetStreamType failed."));
                stream_type = STREAM_TYPE_NONE;
    }
    if(ctx->payload_params.ccs_notifcation_params.notification)
    {
        stream_type = ctx->payload_params.ccs_notifcation_params.stream_type;
    }

    if (ctx->ccs_req_type == CCS_REQ_TYPE_MAIN_PLAYOUT)
    {
        if(!SYSTEM_STATUS_IS_OK(status = AddPlayerStateItemType(stream_type, ctx)))
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("AddPlayerStateItemType failed."));
        }
    }

    if(SYSTEM_STATUS_IS_OK(status) && STREAM_TYPE_NONE != stream_type
                            && IS_REQ_TYPE_MAIN_OR_POS(ctx->ccs_req_type))
    {
        if(ctx->payload_params.ccs_notifcation_params.notification == E_XPVR_NOTIFY_OFFSET)
        {
                position=ctx->payload_params.ccs_notifcation_params.position;
        }
        else
        {
            if (XSTATUS_OK != ENGAPIStreamStateGetPlayPosition(xconnection, &position))
            {
                VWSS_LOG_ERROR(("ENGAPIStreamGetPlayPosition failed."));
                status = VWSS_API_STATUS_ERROR;
            }
        }
        if(SYSTEM_STATUS_IS_OK(status))
        {

              if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                    JSON_STRING_POSITION, position/1000)))      /*position is in second from start time  as per VDSCP API 09 doc*/
                {
                     VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed."));
                }

        }

    }

    if(SYSTEM_STATUS_IS_OK(status) && STREAM_TYPE_NONE != stream_type
                        && IS_REQ_TYPE_MAIN_OR_SPEED(ctx->ccs_req_type))
    {
        if(ctx->payload_params.ccs_notifcation_params.notification == E_XPVR_NOTIFY_SPEED)
        {
            speed= ctx->payload_params.ccs_notifcation_params.speed;
        }
        else
        {
            if(XSTATUS_ERROR == ENGAPIStreamStateGetSpeed(xconnection, &speed))   /*Without HDD this call may return error*/
            {
                 VWSS_LOG_WARN(("ENGAPIStreamStateGetSpeed failed."));
            }
        }
        if(speed >=1000 || speed<=-1000 || speed==0)
        {
            speed=speed/1000;
            sprintf(speed_str, "%ld",speed);
        }
        else
        {
            speed=1000/speed;
            if(speed < 0)
            {
                sprintf(speed_str, "-1/%d",abs(speed));
            }
            else
            {
               sprintf(speed_str, "1/%d",abs(speed));
            }
        }
            status |= VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_PLAYBACK_SPEED);
            status |= VWS_JSON_AddString(&ctx->json_resp,speed_str);
     }
    if(SYSTEM_STATUS_IS_OK(status) && IS_REQ_TYPE_MAIN(ctx->ccs_req_type))
    {

        if((ctx->payload_params.ccs_notifcation_params.notification == E_XPVR_NOTIFY_STOP_PLAY)
            ||(ctx->payload_params.ccs_notifcation_params.notification == E_XPVR_NOTIFY_STOP_LIVE))
        {
                current_stream_state=STREAM_STATE_STOPPED;
        }
        else if((ctx->payload_params.ccs_notifcation_params.notification == E_XPVR_NOTIFY_START_PLAY)
            ||(ctx->payload_params.ccs_notifcation_params.notification == E_XPVR_NOTIFY_START_LIVE))
        {
                current_stream_state=STREAM_STATE_STARTED;

        }
         else
        {
            if( XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderStreamState(ctx->context_id, &current_stream_state))
            {
                    VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderStreamState failed."));
                    status= VWSS_API_STATUS_ERROR;

            }
        }
        if(SYSTEM_STATUS_IS_OK(status))
        {
            status = AddPlayBackEOFAndErrorStateObject(stream_type, current_stream_state, ctx, speed);
        }
    }

    if(SYSTEM_STATUS_IS_OK(status) && IS_REQ_TYPE_MAIN(ctx->ccs_req_type))
    {
        if((status = AddAudioTracksInfo(ctx, xconnection)) != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("AddAudioTracksInfo failed."));
        }
    }

     VWSS_LOG_INFO(("AddPlayoutObjectsInfoToJson -- Exit  STATUS[0x%x]", status));
     return status;

}

static void MapAudioTypeToString(AUDIO_COMPONENT_TYPE type, AUDIO_COMPONENT_CONTENT_TYPE content_type, _out_ char *audio_content_string)
{
    VWSS_LOG_FN_ENTRY();

    if((type == AC3_AUDIO))
    {
        strcpy(audio_content_string, (const char*)"dolby digital");
    }
    else
    {
        switch ( content_type )
        {
            case AUDIO_COMPONENT_CONTENT_TYPE_NONE:
            strcpy(audio_content_string, (const char*)"no sound");
            break;

            case AUDIO_COMPONENT_CONTENT_TYPE_SINGLE_MONO:
            strcpy(audio_content_string, (const char*)"mono");
            break;

            case AUDIO_COMPONENT_CONTENT_TYPE_STEREO:
            strcpy(audio_content_string, (const char*)"stereo");
            break;

            case AUDIO_COMPONENT_CONTENT_TYPE_SURROUND_SOUND:
            strcpy(audio_content_string, (const char*)"surround");
            break;

            default:
            strcpy(audio_content_string, (const char*)"");
            break;
        }
    }

    VWSS_LOG_INFO(("MapAudioTypeToString  -- audio_content_string[%s]", audio_content_string));
}
static SYSTEM_STATUS AddAudioTracksInfo(SP_CCS_CONTEXT *ctx,XCONNECTION xconn)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT audio_tracks_count = 0;
    USHORT active_idx = 0;
    USHORT idx= 0;
    ENGINE_AUDIO_DESC engine_audio_desc  = {0};
    char audio_content_buf[VWS_MAX_AUDIO_CONTENT_LENGTH]={0};
    UBYTE audio_id_buf[VWS_MAX_AUDIO_ID_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    xstatus = ENGAPIStreamGetAudioTrackCount(&audio_tracks_count, xconn);

    if((xstatus == XSTATUS_OK) && (audio_tracks_count > 0))
    {
        xstatus = ENGAPIStreamGetActiveAudioTrack(&active_idx, xconn);

        if( xstatus == XSTATUS_OK)
        {
            status =VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_AUDIO_TRACKS);
            status|=VWS_JSON_StartArray(&ctx->json_resp);

            for(idx=0; idx < audio_tracks_count; idx++)
            {
                VWS_JSON_AddItem(&ctx->json_resp,NULL);
                status|=VWS_JSON_StartObject(&ctx->json_resp);
                xstatus = ENGAPIStreamGetAudioTrackDesc(idx, &engine_audio_desc, xconn);

                 /*To do - Audio Tracks fields kind and label*/
                 APPBASE_Itoa(idx, (UBYTE *)&(audio_id_buf), DECIMAL_BASE);
                 status|= VWS_Format_String_Property_To_JSON(&ctx->json_resp, JSON_RESULT_FIELD_AUDIO_ID, (const char*)audio_id_buf);
                 status|= VWS_Format_String_Property_To_JSON(&ctx->json_resp, JSON_RESULT_FIELD_AUDIO_LANGUAGE, (const char*)engine_audio_desc.lang.lang);
                 status|= VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, JSON_RESULT_FIELD_AUDIO_ENABLED, ((idx == active_idx)?1:0));
                 MapAudioTypeToString(engine_audio_desc.type,engine_audio_desc.content_type, audio_content_buf);
                 status|= VWS_Format_String_Property_To_JSON(&ctx->json_resp, JSON_RESULT_FIELD_AUDIO_TYPE, (const char*)audio_content_buf);

                status|=VWS_JSON_EndObject(&ctx->json_resp);
            }

            status|=VWS_JSON_EndArray(&ctx->json_resp);
        }

    }

    VWSS_LOG_INFO(("AddAudioTracksInfo  -- Exit  STATUS[0x%x]", status));
    return status;
}

/*PLAYBACK STATE as per VDSCP API09

STOPPED
TRANSITIONING
PLAYING (playbackSpeed provides the real speed)
PAUSED
ERROR

*/
static SYSTEM_STATUS AddPlayBackEOFAndErrorStateObject(STREAM_TYPE stream_type,STREAM_STATE stream,SP_CCS_CONTEXT *ctx,LONG speed)
{
    SYSTEM_STATUS status  = VWSS_API_STATUS_OK;
    char error_code[VWSS_MAX_PLAYERSTATE_ITEM_LENGHT]={0};
    BOOLEAN error_status=false,input_object=false;
    char osd_msg[VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT]={0};

    VWSS_LOG_FN_ENTRY();

    status = GetErrorState(ctx,stream_type,error_code,&error_status,osd_msg,&input_object);
    if(status == VWSS_API_STATUS_OK)
    {
        status=AddPlayBackStateObject(error_status,stream_type,stream,speed,ctx);
    }
    if(status == VWSS_API_STATUS_OK)
    {
        status=AddEOFBOFObjectToPlayerState(ctx);
    }
    if((error_status == true) && (status == VWSS_API_STATUS_OK))
    {
        status = AddErrorObjectToPlayerState(ctx,error_code,osd_msg);
    }
    VWSS_LOG_INFO(("AddPlayBackEOFAndErrorStateObject -- Exit  STATUS[0x%x]", status));
    return status;

}
static SYSTEM_STATUS AddErrorObjectToPlayerState(SP_CCS_CONTEXT *ctx,char *error_code,char *osd_msg)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_ERROR)))        /*error : */
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))                  /*  { */
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =  VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_STRING_CODE,error_code)))   /*"code" : "ERROR_CA"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_DvbString_Property_To_JSON(&ctx->json_resp,JSON_STRING_MESSAGE,osd_msg)))   /*osd message"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_DvbString_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))                        /* } End of error */
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        status=VWSS_API_STATUS_OK;
    }
    VWSS_LOG_INFO(("AddErrorObjectToPlayerState  -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS AddEOFBOFObjectToPlayerState(SP_CCS_CONTEXT *ctx)
{
        SYSTEM_STATUS status=VWSS_API_STATUS_OK;
        PLAYBACK_POSITION reason = STREAM_PLAYBACK_NONE;
        XSTATUS   xstatus = XSTATUS_ERROR;

        VWSS_LOG_FN_ENTRY();

        if(ctx->payload_params.ccs_notifcation_params.notification == E_XPVR_NOTIFY_REACHED_END)
        {
            reason = STREAM_PLAYBACK_EOF;
        }
        if(ctx->payload_params.ccs_notifcation_params.notification == E_XPVR_NOTIFY_REACHED_BEGIN)
        {
            reason = STREAM_PLAYBACK_BOF;
        }

        if(reason == STREAM_PLAYBACK_NONE)
        {
            xstatus = ENGAPIStreamStateGetPausedReason(ctx->context_id,&reason);
        }

        if(xstatus != XSTATUS_ERROR )
        {

            if(reason == STREAM_PLAYBACK_BOF )
            {
                if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, JSON_STRING_BOF,true) )) /*.beginOfFileReached. : false*/
                {
                    VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON."));
                    status = VWSS_API_STATUS_ERROR;
                }
            }
            if(reason == STREAM_PLAYBACK_EOF )
            {
                if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, JSON_STRING_EOF,true) )) /*.endOfFileReached. : false */
                {
                    VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON."));
                    status = VWSS_API_STATUS_ERROR;
                }
            }

        }

        VWSS_LOG_INFO(("AddEOFBOFObjectToPlayerState  Exit  STATUS[0x%x]", status));
        return status;
}

static SYSTEM_STATUS AddPlayBackStateObject(BOOLEAN error_status,STREAM_TYPE stream_type,STREAM_STATE stream,LONG speed,SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    char stream_state[VWSS_MAX_PLAYERSTATE_ITEM_LENGHT]={0};
        VWSS_LOG_FN_ENTRY();
    strcpy(stream_state,"ERROR");
      /*Determine state if it not error state as stream state from Engine doesnot give error state for  CA/DRM/signal error*/
    if(error_status == false)
    {
        switch(stream)
        {
            case STREAM_STATE_STARTED:
                    if((speed == 0) && (stream_type != STREAM_TYPE_LIVE))
                {
                    strcpy(stream_state,"PAUSED");
                }
                else
                {
                    strcpy(stream_state,"PLAYING");
                }
            break;
            case STREAM_STATE_STOPPED:
                strcpy(stream_state,"STOPPED");
            break;
            case STREAM_STATE_START_FAILED:
            case STREAM_STATE_STOP_FAILED:
            case STREAM_STATE_NONE:
                strcpy(stream_state,"ERROR");
            break;
            case STREAM_STATE_STARTING:
            case STREAM_STATE_STOPPING:
            case STREAM_STATE_CREATED:
                strcpy(stream_state,"TRANSITIONING");
            break;
            default:
                status=VWSS_API_STATUS_ERROR;
            break;
        }
    }

    if (status == VWSS_API_STATUS_OK)
    {
        if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_STRING_PLAYBACK_STATE, (const char*)stream_state) ))
            {
            VWSS_LOG_ERROR(("VWS_Format_string_Property_To_JSON."));
                    status = VWSS_API_STATUS_ERROR;
            }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    VWSS_LOG_INFO(("AddPlayBackStateObject-- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS GetErrorState(SP_CCS_CONTEXT *ctx,STREAM_TYPE stream_type,char* error_code,BOOLEAN *error_status,char* msg,BOOLEAN *input_object)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = GetCAErrorState(ctx, stream_type, error_code, error_status,
                                                                            msg, input_object)))
    {
        VWSS_LOG_ERROR(("GetCAErrorState Falied"));
    }
        /*Tuner status will have higher priotity as CA will be authorized again after signal restore*/
    else if (!SYSTEM_STATUS_IS_OK(status = GetTunerErrorState(ctx, stream_type, error_code, error_status,
                                                                            msg, input_object)))
    {
        VWSS_LOG_ERROR(("GetTunerErrorState Falied"));
    }

    VWSS_LOG_INFO(("GetErrorState -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS GetCAErrorState(SP_CCS_CONTEXT *ctx, STREAM_TYPE stream_type,
                                        char* error_code, BOOLEAN *error_status,
                                        char* msg,BOOLEAN *input_object)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    VIDEOGUARD_CA_STATUS  ca_status={0};
    int i=0;
    int msg_len=VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT;

    VWSS_LOG_FN_ENTRY();

    if (OK !=ENGAPIVideoguardGetCAStatus (ctx->context_id,&ca_status))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCAStatus failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        for(i=0;i<VWSS_CA_TOTAL_ERROR_NUM; ++i)
        {
            if(f_err_no[i].msg_number == ca_status.msg_number)
            {
                if((ca_status.msg_number == APP_CA_MSG_PARENTAL_RATING_EXCEEDED) ||    /*These CA error will be come under input required object not error object*/
                        (ca_status.msg_number == APP_CA_MSG_SPENDING_LIMIT_EXCEEDED) ||
                         (ca_status.msg_number == APP_CA_MSG_CHANNEL_BLOCKED) ||
                         (ca_status.msg_number == APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED))
                {
                    *input_object=true;
                    strcpy(error_code,VWSS_CCS_INPUT_OBJECT_NUMENTRY);
                }
                else
                {
                    *error_status=true;
                    strcpy(error_code,VWSS_CCS_ERROR_OBJECT_CA);
                }
                if(msg_len>strlen((const char*)f_err_no[i].msg_text))
                {
                    msg_len=strlen((const char*)f_err_no[i].msg_text);
                }
                memcpy(msg,f_err_no[i].msg_text,msg_len);
            }
        }
    }

    VWSS_LOG_INFO(("GetCAErrorState -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS GetTunerErrorState(SP_CCS_CONTEXT *ctx, STREAM_TYPE stream_type,
                                            char* error_code, BOOLEAN *error_status,
                                            char* msg,BOOLEAN *input_object)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    TUNING_STATUS tuning_status=TUNING_STATUS_LOCKED;
    TUNING_STATUS l_index = 0;
    TUNER_ERROR_STATUS tuner_error_status[] = {
                                        {STREAM_TYPE_LIVE, TUNING_STATUS_NOT_LOCKED, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_LIVE, TUNING_STATUS_SERVICE_UNAVAILABLE, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_LIVE, TUNING_STATUS_NOT_AVAILABLE, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_NOT_LOCKED, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_SERVICE_UNAVAILABLE, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_NOT_AVAILABLE, GetTunerErrorSignalError},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_LOCKED, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_SERVICE_RUNNING, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_TS_ID_MISMATCH, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_TUNING_ALT_FREQ, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_PMT_PID_UNAVAILABLE, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_TUNER_NON_EXISTENT, GetTunerErrorTunerNonExistent},
                                        {STREAM_TYPE_HTTP_PLAYBACK, TUNING_STATUS_NOT_LOCKED, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_HTTP_PLAYBACK, TUNING_STATUS_SERVICE_UNAVAILABLE, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_HTTP_PLAYBACK, TUNING_STATUS_NOT_AVAILABLE, GetTunerErrorSignalError}
                                                };

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPITransportStreamGetContextTuningStatus(ctx->context_id, &tuning_status))
    {
         VWSS_LOG_ERROR(("ENGAPITransportStreamGetContextTuningStatus."));
                         status = VWSS_API_STATUS_ERROR;
    }
    /* Added STREAM_TYPE_HTTP_PLAYBACK here to update error object in playerState
     * when http local playback happening.
     * Note: This flow won't hit for VOD playback because of local playback check
     *       (is_http_local_playback) added in AddPlayerStateItemType()
     */
    else if (stream_type == STREAM_TYPE_NONE || stream_type == STREAM_TYPE_LIVE
        || stream_type == STREAM_TYPE_HTTP_PLAYBACK)
    {
        for (l_index = 0; l_index < NELEMENTS(tuner_error_status); l_index++)
        {
            if (tuner_error_status[l_index].stream_type == stream_type &&
                tuner_error_status[l_index].tuning_status == tuning_status)
            {
                *input_object=false;
                *error_status=true;
                memset(error_code,0,VWSS_MAX_PLAYERSTATE_ITEM_LENGHT);      /*Reset as there could be CA error also along with signal loss but signal loss has priority*/
                memset(msg,0,VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT);
                tuner_error_status[l_index].get_tuning_error_state_func(error_code, msg);
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_INFO(("GetTunerErrorState -- Exit  STATUS[0x%x]", status));
    return status;
}

static void GetTunerErrorSignalLoss(char* error_code, char* msg)
{
    strcpy(error_code, VWSS_CCS_ERROR_OBJECT_SIGNAL_LOSS);
    memcpy(msg,f_err_no[VWSS_SIGNAL_LOSS_ERROR_INDEX].msg_text, strlen((const char*)f_err_no[VWSS_SIGNAL_LOSS_ERROR_INDEX].msg_text));
}

static void GetTunerErrorSignalError(char* error_code, char* msg)
{
    strcpy(error_code, VWSS_CCS_ERROR_OBJECT_SIGNAL);
    memcpy(msg,f_err_no[VWSS_SIGNAL_ERROR_INDEX].msg_text, strlen((const char*)f_err_no[VWSS_SIGNAL_ERROR_INDEX].msg_text));
}

static void GetTunerErrorNoPlayOut(char* error_code, char* msg)
{
    strcpy(error_code, VWSS_CCS_ERROR_OBJECT_NO_PLAYOUT);
    memcpy(msg,f_err_no[VWSS_NO_PLAYOUT_ERROR_INDEX].msg_text, strlen((const char*)f_err_no[VWSS_NO_PLAYOUT_ERROR_INDEX].msg_text));
}

static void GetTunerErrorTunerNonExistent(char* error_code, char* msg)
{
    /* Currently nothing has been defined */
}

/*Itemtype as per VSDCP API 09 doc

LINEARTV  -> Broadcast content
RECORDING -> Recorded content (could be local or cDVR)
DOWNLOADEDVOD -> Downloaded content (local)
LINEAROTT -> Linear OTT from head end
VODOTT -> VOD from head end
REVIEWBUFFER -> Review buffer is being played.
CATCHUP -> Catchup content
RESTART -> Restart TV
TIMESHIFT -> Time shift TV

*/
static SYSTEM_STATUS AddPlayerStateItemType(STREAM_TYPE stream,SP_CCS_CONTEXT *ctx)
{
     SYSTEM_STATUS status  = VWSS_API_STATUS_OK;
     MEDIAPLAYER_STREAMING_INFO streaming_info = {0};
     char stream_type[VWSS_MAX_PLAYERSTATE_ITEM_LENGHT]={0};
     LOCATOR locator  = {0};
     int is_download=-1;

    VWSS_LOG_FN_ENTRY();
    switch(stream)
    {
        case STREAM_TYPE_LIVE:
            strcpy(stream_type,"LINEARTV");
            break;
        case STREAM_TYPE_PLAYBACK:
            if(ctx->payload_params.ccs_notifcation_params.notification)
            {
                memcpy(&locator,&(ctx->payload_params.ccs_notifcation_params.locator),sizeof(LOCATOR));
            }
            else
            {
                if (OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(ctx->context_id, &locator))
                {
                    VWSS_LOG_ERROR((" AddPlayerStateItemType, ENGAPIStreamStateGetCurrentDecoderLocator failed.."));
                    status = VWSS_API_STATUS_ERROR;
                }
            }
            if(status == VWSS_API_STATUS_OK)
            {
                if(XSTATUS_OK != ENGAPIXtvEimIsDownloadEvent(&locator,&is_download))                 /*Verify if it is PDL event or not */
                {
                    VWSS_LOG_ERROR((" AddPlayerStateItemType, ENGAPIXtvEimIsDownloadEvent"));
                    status = VWSS_API_STATUS_ERROR;
                }
                else if(is_download)
                {
                    strcpy(stream_type,"DOWNLOADEDVOD");
                }
                else
                {
                    strcpy(stream_type,"RECORDING");
                }
            }
            break;
        case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
            strcpy(stream_type,"REVIEWBUFFER");
            break;

        case STREAM_TYPE_HTTP_PLAYBACK:
            /* Added support for http local playback now. VOD playback is not supported as of now. */
            if ((OK == ENGAPIMEDIAPLAYERGetCurrentStreamingInfo(ctx->context_id, &streaming_info)) &&
                (MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY == streaming_info.content_type) &&
                (TRUE == streaming_info.is_http_local_playback))
            {
                if (ERR_IS_NOTOK(strncpy_s(stream_type,
                        VWSS_MAX_PLAYERSTATE_ITEM_LENGHT,
                        STREAM_TYPE_HTTP_LOCAL_PLAYBACK,
                        VWSS_MAX_PLAYERSTATE_ITEM_LENGHT)))
                {
                    status = VWSS_API_STATUS_ERROR;
                    VWSS_LOG_ERROR(("AddPlayerStateItemType - strncpy_s failed."));
                }
            }
            else
            {
                status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_WARN(("AddPlayerStateItemType - VOD playback not supported"));
            }
            break;

        case STREAM_TYPE_NONE :
            strcpy(stream_type, "NONE");
            break;
        default:
        status=VWSS_API_STATUS_ERROR;
        break;
    }

    if (status == VWSS_API_STATUS_OK)
    {
       status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_STRING_ITEM_TYPE, (char*)stream_type);
    }
    VWSS_LOG_INFO(("AddPlayerStateItemType -- Exit  STATUS[0x%x]", status));
     return status;
}

static SYSTEM_STATUS AddVolumeInfoToJson(SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status  = VWSS_API_STATUS_ERROR;
    USHORT audio_percentage_level = 0;
    BOOLEAN is_mute = FALSE;

    VWSS_LOG_FN_ENTRY();

    if (OK == ENGAPISystemGetMuteState(&is_mute))
    {
        status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, JSON_STRING_MUTE, is_mute);
    }

    if (SYSTEM_STATUS_IS_OK(status) && (OK == ENGAPIStorageGetAudioVolume(&audio_percentage_level)))
    {
        status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp, JSON_STRING_LEVEL, audio_percentage_level);
    }

    VWSS_LOG_INFO(("AddVolumeInfoToJson -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS GetCommonInfo(SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(IsCCSRequestTypePrimary(ctx->ccs_req_type))
    {
        if (OK != ENGAPIContextGetPrimaryContextID(&ctx->context_id))
        {
            VWSS_LOG_ERROR(("ENGAPIContextGetPrimaryContextID failed."));
            status = VWSS_API_STATUS_ERROR;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("For Now Only Primary Context is Supported "));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_INFO(("GetCommonInfo -- Exit STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS ProcessFtiSetup(SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (TRUE == ENGAPIStorageIsSetupDone())
    {
        VWSS_LOG_ERROR(("FTI is laready done.."));
    }
    else if(OK != ENGAPIStorageSetupDone(TRUE))
    {
        VWSS_LOG_ERROR(("Failed for ENGAPIStorageSetupDone"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        TRANSPORTSTREAM_Init();
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(status);

    return status;
}


SYSTEM_STATUS VWSS_ProcessPlayoutMainEventNotification(void *input)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    THREADPOOL_API_JOB_HANDLE job_handle=0;

    VWSS_LOG_FN_ENTRY();

#ifdef THREAD_POOL_ENABLE

    (void) THREADPOOL_API_AddJob(VWSS_SP_GetThreadPoolHandle(),
                                                   THREADPOOL_HIGH_PRIORITY,
                                                   (THREADPOOL_JOB_FUNC)VWSS_SP_CCS_FrameNotificationJSONResp,
                                                   (void *)input,
                                                   NULL,
                                                   &job_handle);
#else
    status=VWSS_SP_CCS_FrameNotificationJSONResp((void *)input);
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDeviceID (UBYTE *ca_stb_id_str )
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG  number_of_valid_bytes=0;
    UBYTE stb_id[VWSS_HEX_BYTE_STRING_LEN + 1]={0};
    USHORT idx = 0;
    UBYTE ca_stb_id[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK == ENGAPIDiagnosticsGetCaChipId(ca_stb_id,&number_of_valid_bytes))
    {
        /* Each byte would be considered as 2 hexadecimal digits */
        number_of_valid_bytes = (number_of_valid_bytes < (CA_STB_MAX_DATA_LENGTH/VWSS_HEX_BYTE_STRING_LEN))?
            number_of_valid_bytes:CA_STB_MAX_DATA_LENGTH/VWSS_HEX_BYTE_STRING_LEN;

        if (ca_stb_id_str != NULL)
        {
             memset (ca_stb_id_str, 0x00, ((number_of_valid_bytes * VWSS_HEX_BYTE_STRING_LEN)+1));
             for (idx = 0; idx < number_of_valid_bytes; idx++)
             {
                 sprintf((char *)stb_id, "%02x",ca_stb_id[idx]);
                 APIStrCat(ca_stb_id_str, stb_id);
             }
        }

    }
    else
    {
        status = VWSS_API_STATUS_ERROR;
        VWSS_LOG_ERROR(("GetDeviceID ENGAPIDiagnosticsGetCaChipId failed"));

    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS InitialiseSPNotificationContext(SP_CCS_CONTEXT *ctx)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE uri[VWSS_MAX_URI_LENGHT]={0};
    UBYTE ChipsetId[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&ctx->json_resp)))
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("InitialiseJSONContext failed.."));
            break;
        }
        if(!SYSTEM_STATUS_IS_OK(status = GetDeviceID(ChipsetId )))
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("GetDeviceID failed.."));
            break;
        }
        else
        {
            sprintf((char*)uri,"http:/%s/%s%s",CCS_PATH_DEVICES,ChipsetId,CCS_PATH_PLAYOUT_MAIN);
            ctx->json_resp.respCb = NULL;
            ctx->json_resp.userData = NULL;
            ctx->ccs_req_type=CCS_REQ_TYPE_MAIN_PLAYOUT;
            memcpy(ctx->request_params->path,uri,sizeof(uri));
        }
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}



#ifdef ENABLE_RCE_SUPPORT
static SYSTEM_STATUS ProcessSnapShotRequestAndFrameJSONResponse(SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    STATUS player_status = PLAYER_STATUS_ERROR;
    CEB_API_STATUS ceb_status = CEB_API_STATUS_ERROR;
    CEB_IN_PARAM in_params = {0};
    CEB_IN_PARAM_SNAPSHOT snapshot = {0};
    char local_uri[CEB_MAX_SNAPSHOT_URI_LEN] = {0};
    char remote_uri[CEB_MAX_SNAPSHOT_URI_LEN] = {0};
    UBYTE uri_len = CEB_MAX_SNAPSHOT_URI_LEN;
    CEB_PLAYER_SESSION_HANDLE player_handle = 0;

    VWSS_LOG_FN_ENTRY();

    do
    {
        in_params.param_type = CEB_IN_PARAM_TYPE_SNAPSHOT;
        snapshot.resolution.width = ctx->payload_params.snapshot.width;
        snapshot.resolution.height = ctx->payload_params.snapshot.height;

        status = ConvertImageFormatToCebImageEncodingType(ctx->payload_params.snapshot.format, &snapshot.format);

        if(status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ConvertImageFormatToCebImageEncodingType failed with status = %d",status));
            break;
        }

        player_status = PLAYER_GetSessionHandle(ctx->context_id, (PLAYER_SESSION_HANDLE*)&player_handle);

        if(player_status != PLAYER_STATUS_OK)
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("PLAYER_GetSessionHandle failed with player_status = %d",player_status));
            break;
        }

        in_params.param.p_snapshot = &snapshot;

        ceb_status = CEB_API_CreateSnapshot(player_handle,
                                            &in_params,
                                            1,
                                            (uint8_t*)local_uri,
                                            (uint8_t*)&uri_len);

        if( ceb_status != CEB_API_STATUS_OK)
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("CEB_API_CreateSnapshot failed with ceb_status = %d",ceb_status));
            break;
        }

        uri_len = CEB_MAX_SNAPSHOT_URI_LEN;

        ceb_status =  CEB_API_GenerateRemoteUri((uint8_t*)local_uri,
                                                 CEB_REMOTE_URI_TYPE_SNAPSHOT,
                                                 (uint8_t*)remote_uri,
                                                 (uint8_t*)&uri_len);

        if( ceb_status != CEB_API_STATUS_OK)
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("CEB_API_GenerateRemoteUri failed with ceb_status = %d",ceb_status));
            break;
        }

        status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                            JSON_STRING_URI, (char*)remote_uri);

       if(!SYSTEM_STATUS_IS_OK(status))
       {
           status = VWSS_API_STATUS_ERROR;
           VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed to add uri"));
           break;
       }

       status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                            JSON_STRING_MEDIA_FORMAT,
                                            (char*)ctx->payload_params.snapshot.format);

       if(!SYSTEM_STATUS_IS_OK(status))
       {
           status = VWSS_API_STATUS_ERROR;
           VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed to add format"));
           break;
       }

       sprintf(ctx->json_resp.additional_header, "Location: %s\r\n",
                 (char*)remote_uri);

       VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_201);

       status = VWSS_API_STATUS_OK;

    }while(0);

    if(status != VWSS_API_STATUS_OK)
    {
        if(strlen(local_uri) != 0)
        {
              (void)CEB_API_DeleteSnapshot((uint8_t*)local_uri);
        }

    }

    VWSS_LOG_INFO(("ProcessSnapShotRequestAndFrameJSONResponse -- Exit STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS ConvertImageFormatToCebImageEncodingType(char *format , CEB_IMAGE_ENCODING_TYPE *encoding_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;

    VWSS_LOG_FN_ENTRY();

    if(format != NULL)
    {
        if(!(strcmp(format,CCS_IMAGE_FORMAT_BMP)))
        {
            *encoding_type = CEB_IMAGE_ENCODING_TYPE_BMP;
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            VWSS_LOG_ERROR(("Unsupported Image format for creating snapshot"));
        }
    }

    return status;
}
#endif


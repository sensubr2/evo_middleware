/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Panorama                                            *
*  File Name           :  remotediag.c                                        *
*  Author              :  Ashwin Nagaraja                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module which deals with remote diagnostics of STB   *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#include "type.h"

#ifdef FEATURE_REMOTEDIAG_PANORAMA

#include <ctype.h>
#include <string.h>
#include <stdio.h>

#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "apidlddg.h"
#include "apidld.h"
#include "apihdtv.h"
#include "apiinit.h"
#include "apicagen.h"
#include "pan_params.h"
#include "corediag_client.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apiofs.h"
#include "locator.h"

#include "appmgr.h"

/* General includes */
#include "ucos.h"


/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "memcfg.h"
#include "appbase.h"
#include "appevent.h"
#include "states.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "stream.h"
#include "apimodem.h"
#include "system.h"
#include "networksearch.h"
#include "onsim.h"
#include "favourites.h"
#include "parental.h"
#include "videoguard.h"
#include "diagnostics.h"
#include "onstore.h"
#include "remoteaction.h"
#include "remotediag.h"
#include "xtvcontrol.h"
#ifdef FEATURE_PANORAMA_ENABLE_SOFT_LAUNCH
#include "system_common.h"
#include "rnc_soft_launch.h"
#endif /* FEATURE_PANORAMA_ENABLE_SOFT_LAUNCH */

/* For Logging */
#include "applog.h"

/* Macro Definitions */
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_REMOTEDIAG_DBG(params)
#else
	#define EPGE_DBG(params)
#endif

#define BASE_TEN       (10)
#define MULTIPLIER_TWO  (2)
#define MULTIPLIER_ONE  (1)

/* Unique handle given by CoreDiag to every client */
static COREDIAG_API_REQ_H f_client_handle;
static OS_EVENT *f_sem_REMOTEDIAG_DB_flush = NULL;

/* Callback functions called by Core Diag */
/* Gets the number of read parameters supported by Engine */
static COREDIAG_API_STATUS GetNumberofReadParametersSupportedCallBack(_out_ int32_t *number_of_params);
/* Gets the list of read parameters supported by Engine */
static COREDIAG_API_STATUS GetSupportedReadParameterListCallBack(_out_ int32_t *items, _out_ COREDIAG_API_PARAM *param_list);
/* Gets the number of write(set) parameters supported by Engine */
static COREDIAG_API_STATUS GetNumberofWriteParametersSupportedCallBack(_out_ int32_t *number_of_params);
/* Gets the list of write(set) parameters supported by Engine */
static COREDIAG_API_STATUS GetSupportedWriteParameterListCallBack(_out_ int32_t *items, _out_ COREDIAG_API_PARAM *param_list);
/* Get number of action parameters supported by Engine*/
static COREDIAG_API_STATUS GetNumberofActionParametersSupportedCallBack(_out_ int32_t *number_of_params);
/* Get list of action parameters supported by Engine*/
static COREDIAG_API_STATUS GetSupportedActionListCallBack(_out_ int32_t *items, _out_ COREDIAG_API_ACTION_TYPE *action_list);
/* Get the number of instances of a particular parameter supported by Engine */
static COREDIAG_API_STATUS GetNumberofInstancesSupportedCallBack(_in_ COREDIAG_API_PARAM param, _in_ int32_t dimension, _out_ int32_t *instances);
/* Get the value of a particular parameter */
static COREDIAG_API_STATUS GetParameterCallBack(_in_ COREDIAG_API_REQ_H handle, _in_ COREDIAG_API_PARAM param, _in_ const COREDIAG_PARAM_IVECTOR_t ivec, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value);
/* Set the value of a particular parameter */
static COREDIAG_API_STATUS SetParameterCallBack(_in_ COREDIAG_API_REQ_H handle, _in_ COREDIAG_API_PARAM param, _in_ const COREDIAG_PARAM_IVECTOR_t ivec, _in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value);
/* Set the action */
static COREDIAG_API_STATUS RemoteActionCallBack(_in_ COREDIAG_API_REQ_H handle, _in_ COREDIAG_API_ACTION_TYPE action);

/* Engine internal functions */
static void InitialiseCoreDiagHandlerList(_out_ COREDIAG_HANDLER_LIST *handler_list);
static STATUS HandleSetParameterRequest(_in_ REMOTE_DIAG_PAYLOAD *remote_diag_payload);
static STATUS HandleActionRequest(_in_ REMOTE_DIAG_PAYLOAD *remote_diag_payload);

static STATUS GetRemoteDiagEventTypeFromAppActionType(_in_ ULONG remote_action, _out_ ULONG *type);
static STATUS ConvertCoreDiagActionTypeToAppActionType(_in_ ULONG core_diag_action, _out_ REMOTE_ACTION_TYPE *app_action);
static STATUS ConvertCoreDiagSetParamTypeToAppActionType(_in_ ULONG core_diag_param, _out_ REMOTE_ACTION_TYPE *app_action);
static STATUS GetVideoGroupIdFromVideoOutputType(_out_ UBYTE *video_group_id,
                                                                _in_ VIDEO_OUTPUT_TYPE video_output_type);
static void ConvertSTBIDByteArrayToString(_in_ CA_STB_IDENTITY ca_stb_identity, _out_ UBYTE *stb_id_string);
static STATUS GetServiceParameterValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static STATUS GetAudioParameterValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static STATUS GetVideoParameterValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static STATUS GetGeneralParameterValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static STATUS GetSTBParameterValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static STATUS GetCAParameterValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static void GetSerialNumberUsingLuhnAlgorithm(_in_ ULONG serial_number, _out_ UBYTE *stb_serial_number);

/* Engine internal functions used to map values of parameters from Engine to CoreDiag */
static STATUS MapStandbyStatusToCoreDiagValue(_in_ OPERATING_MODES stb_mode, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static STATUS MapMuteStatusToCoreDiagValue(_in_ BOOLEAN mute, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static STATUS MapAspectRatioToCoreDiagValue(_in_ TV_ASPECT_RATIOS aspect_ratio, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static STATUS MapScartVideoFormatToCoreDaig(_in_ SCART_VIDEO_FORMATS video_format, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value);
static STATUS MapDisplayFormatToCoreDiagValue(_in_ DISPLAY_FORMAT display_format, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value);
static STATUS MapPin8LevelToCoreDiagValue(_in_ SCART_PIN8_LEVELS scart_pin8_level, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value);
static STATUS MapAutoTuneOptionToCoreDiagValue(_in_ AUTO_TUNE_OPTION option, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static STATUS MapCardAuthorisationStatusToCoreDiagValue(_in_ UBYTE authorised, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value);
static STATUS MapSmartCardPairedStatusToCoreDiagValue(_in_ BOOLEAN is_paired, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value);
static STATUS MapRCUStatusToCoreDiagValue(_in_ UBYTE ir_unit, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value);
static STATUS MapSPDIFMuteStatusToCoreDiagValue(_in_ BOOLEAN mute, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static STATUS MapCoreDiagSPDIFOutputFormatTypeToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE* value, _out_ ULONG* format);
static STATUS MapCoreDiagRCUStatusToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE* value, _out_ ULONG* rcu_status);
static STATUS MapCorePDLStartModeToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE* value, _out_ ULONG* mode);

static STATUS MapResolutionToCoreDiagValue(_in_ VIDEO_MODE video_mode, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value);
#ifdef FEATURE_AUTO_STANDBY
static STATUS MapAutoStandbyStatusToCoreDiagValue(_in_ UBYTE mode, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value);
#endif /* FEATURE_AUTO_STANDBY */

/* Engine internal functions used to map values of parameters from CoreDiag to Engine */
static STATUS MapCoreDiagDiskManagementModeValueToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ ULONG *mode);
static STATUS MapCoreDiagStandbyValueToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ BOOLEAN *enable);
static STATUS MapCoreDiagDisplayResolutionTypeToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ VIDEO_MODE *video_mode);
static STATUS MapCoreDiagDisplayFormatTypeToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ ULONG *format);
static STATUS MapCoreDiagScartFormatToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ ULONG *format);
static STATUS MapCoreDiagBooleanValueToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ BOOLEAN *enable);
static STATUS MapCoreDiagAspectRatioValueToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ ULONG *aspect_ratio);
static STATUS MapCoreDiagReminderAutoTuneValueToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE* value, _out_ ULONG* auto_tune_option);
static STATUS MapCoreDiagHDMIDigitalOutputFormatTypeToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE* value, _out_ ULONG* format);
static STATUS MapCoreDiagSubtitleActivationStatusToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE* value, _out_ BOOLEAN* enable);
static STATUS MapDeletionModeToCoreDiagValue(_in_ XDEL_MODE diskDelMode, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static STATUS GetPdlPlayStartMode(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);
static STATUS GetGuardXTVControlValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value);

/* RemoteDiag init function : Register all callback functions with CoreDiag */
void REMOTEDIAG_Init(void)
{
    STATUS status = ERROR;
    COREDIAG_API_STATUS corediag_status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_HANDLER_LIST handler_list = {0};

    EPGE_ENTRY_DBG(("REMOTEDIAG_Init"));
    EPGE_DBG(("REMOTEDIAG_Init"));

    corediag_status = COREDIAG_API_Init();

    if (corediag_status == COREDIAG_API_STATUS_OK)
    {
        InitialiseCoreDiagHandlerList(&handler_list);
        corediag_status = COREDIAG_API_CLIENT_Register(handler_list, &f_client_handle);
        EPGE_DBG(("REMOTEDIAG_Init : f_client_handle : [%u] corediag_status : [%d]", f_client_handle, corediag_status));
        status = (corediag_status == COREDIAG_API_STATUS_CLIENT_REGISTER_SUCCESS) ? OK : ERROR;
    }
/* ULive01469605 - PAN_Init() initialization in Engine.*/
        status |= EVO_PAN_Init();
        OSSemPost(f_sem_REMOTEDIAG_DB_flush);

    EPGE_DBG(("REMOTEDIAG_Init : status : [%d]", status));
    EPGE_EXIT_DBG(("REMOTEDIAG_Init"));
}


/***************************************************************************
Description:	Does the initialization required for Panorama Interface to handle
                     deleteing the database on full nvram clear

****************************************************************************/
void REMOTEDIAG_INTERFACE_INIT(void)
{
    EPGE_ENTRY_DBG(("REMOTEDIAG_INTERFACE_INIT"));
    EPGE_DBG(("REMOTEDIAG_INTERFACE_INIT : Entry"));

    /* Semaphore to synchronise Panorama initialization with CASM NVRAM clear
           for which Panorama database need to be deleted  */

    if (f_sem_REMOTEDIAG_DB_flush == NULL)
    {
        /* Create semaphore */
        f_sem_REMOTEDIAG_DB_flush = OSSemCreate(0);
        if(NULL == f_sem_REMOTEDIAG_DB_flush)
        {
            EPGE_DBG(("Failed to create DB Flush Semaphore"));
        }
    }
    else
    {
        EPGE_DBG((" DB Flush Semaphore existes already"));
    }
    EPGE_DBG(("REMOTEDIAG_INTERFACE_INIT : Exit"));
    EPGE_EXIT_DBG(("REMOTEDIAG_INTERFACE_INIT"));
}



/**********************************************************************************
Description:	Deletes Panoram database files pan.db and pan.set while full NVRAM area is cleared

**********************************************************************************/

STATUS REMOTEDIAG_DeleteDatabase(void)
{
    UBYTE os_err = OS_NO_ERR;
    STATUS status = ERROR;
    char db_file[PAN_DB_FILE_PATH_LEN]={0};
    char set_file[PAN_SET_FILE_PATH_LEN]={0};

    EPGE_ENTRY_DBG(("REMOTEDIAG_DeleteDatabase"));
    EPGE_DBG(("REMOTEDIAG_DeleteDatabase : Entry"));

    /* Pend on f_sem_REMOTEDIAG_DB_flush , if it is use by Panorama init call
       ie) if the Nvram clear is triggerred from CASM,
       CASM should pend on this semaphore for the pnaorama initialization to get complete*/

    OSSemPend(f_sem_REMOTEDIAG_DB_flush, OS_NO_TIMEOUT, &os_err);
    EVO_PAN_GetDBFilePaths(db_file,set_file);
    EVO_PAN_Term();
    status = unlink(db_file);
    if(status !=OK)
    {
        EPGE_DBG(("unlink of pan.db fails with return status %d  ",status));
    }
    status = unlink(set_file);
    if(status !=OK)
    {
        EPGE_DBG(("unlink of pan.set fails with return status %d  ",status));
    }
    sync();
    EPGE_DBG(("REMOTEDIAG_DeleteDatabase : Exit status : [%d]", status));
    EPGE_EXIT_DBG(("REMOTEDIAG_DeleteDatabase"));
    return status;
}



/* Handles the Panorama event */
void REMOTEDIAG_Handler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = ERROR;
    REMOTE_DIAG_PAYLOAD *remote_diag_payload = (REMOTE_DIAG_PAYLOAD *)payload;

    EPGE_ENTRY_DBG(("REMOTEDIAG_Handler"));
    EPGE_DBG(("REMOTEDIAG_Handler : event : [%lu], payload : [%p]", event, payload));

    if (remote_diag_payload != NULL)
    {
        EPGE_DBG(("REMOTEDIAG_Handler : remote_diag_payload.event : [%d]", remote_diag_payload->event));
        switch (remote_diag_payload->event)
        {
            case REMOTE_DIAG_SET_PARAMETER :
                status = HandleSetParameterRequest(remote_diag_payload);
                break;

            case REMOTE_DIAG_SET_ACTION :
                status = HandleActionRequest(remote_diag_payload);
                break;

            default :
                EPGE_DBG(("REMOTEDIAG_Handler : Unknown event"));
                break;
        }
    }

    EPGE_DBG(("REMOTEDIAG_Handler : status : [%d]", status));
    EPGE_EXIT_DBG(("REMOTEDIAG_Handler"));
    return;
}

/* Set the set param/action status which was requested by
        Panorama agent/CoreDiag and notify CoreDiag */
STATUS REMOTEDIAG_SetRemoteActionStatus(
    _in_ REMOTE_ACTION_RESPONSE_EVENT *response_event)
{
    ULONG type = 0;
    STATUS status = ERROR;
    COREDIAG_API_STATUS core_diag_status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_API_STATUS core_diag_return_status = COREDIAG_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("REMOTEDIAG_SetRemoteActionStatus"));
    EPGE_DBG(("REMOTEDIAG_SetRemoteActionStatus : remote_action : [%lu], handle : [%lu],"
        "action_status : [%d]", response_event->request_event.action_type,
        response_event->request_event.handle, response_event->status));

    status = GetRemoteDiagEventTypeFromAppActionType(
        response_event->request_event.action_type, &type);

    if ((status == OK) && (response_event->status == REMOTE_ACTION_STATUS_SUCCESS))
    {
        core_diag_status = COREDIAG_API_STATUS_SET_PARAM_SUCCESS;
    }

    switch (type)
    {
        case REMOTE_DIAG_SET_PARAMETER:
            core_diag_return_status = COREDIAG_API_PARAM_Set_Response(
                (COREDIAG_API_REQ_H)response_event->request_event.handle, core_diag_status);
            break;

        case REMOTE_DIAG_SET_ACTION :
            core_diag_return_status = COREDIAG_API_ACTION_Response(
                (COREDIAG_API_REQ_H)response_event->request_event.handle, core_diag_status);
            break;

        default :
            EPGE_DBG(("REMOTEDIAG_SetRemoteActionStatus : Remote_diag event not matched"));
            break;
    }
    EPGE_DBG(("REMOTEDIAG_SetRemoteActionStatus : core_diag_return_status [%d]", core_diag_return_status));
    EPGE_EXIT_DBG(("HandleSetParameterRequest"));
    return ((core_diag_return_status == COREDIAG_API_STATUS_OK) ? OK : ERROR);
}

/***************************************************/
/* Static functions internal to engine and callbacks to CoreDaig */
/**************************************************/

static STATUS HandleSetParameterRequest(_in_ REMOTE_DIAG_PAYLOAD *remote_diag_payload)
{
    STATUS status = OK;
    COREDIAG_API_STATUS core_diag_status = COREDIAG_API_STATUS_NOT_OK;
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};

    EPGE_ENTRY_DBG(("HandleSetParameterRequest"));

    remote_action_payload.source = REMOTE_ACTION_SOURCE_PANORAMA;
    remote_action_payload.handle = remote_diag_payload->client_payload;

    status = ConvertCoreDiagSetParamTypeToAppActionType(remote_diag_payload->action, &(remote_action_payload.action_type));

    EPGE_DBG(("HandleSetParameterRequest : action_type : [%d], handle : [%lu]",
                    remote_action_payload.action_type, remote_action_payload.handle));

    if (status == OK)
    {
        switch (remote_action_payload.action_type)
        {
            case REMOTE_ACTION_SET_AUDIO_DELAY :
            case REMOTE_ACTION_SET_SCART_TV_VIDEO_OUTPUT_FORMAT :
            case REMOTE_ACTION_SET_RECORD_START_GUARD_TIME :
            case REMOTE_ACTION_SET_RECORD_END_GUARD_TIME :
            case REMOTE_ACTION_SET_DISK_MANAGEMENT_MODE :
            case REMOTE_ACTION_SET_REVIEW_BUFFER_DEPTH :
            case REMOTE_ACTION_SET_SD_VIDEO_ASPECT_RATIO :
            case REMOTE_ACTION_SET_HD_VIDEO_ASPECT_RATIO :
            case REMOTE_ACTION_SET_SD_VIDEO_CONVERSION_SETTING :
            case REMOTE_ACTION_SET_HD_VIDEO_CONVERSION_SETTING :
            case REMOTE_ACTION_SET_SCART_VCR_VIDEO_OUTPUT_FORMAT :
            case REMOTE_ACTION_SET_REMINDER_NOTIFICATION_TIME :
            case REMOTE_ACTION_SET_REMINDER_AUTO_TUNE_STATUS :
            case REMOTE_ACTION_SET_CHANNEL_BANNER_TIMEOUT :
            case REMOTE_ACTION_SET_PARENTAL_LEVEL :
            case REMOTE_ACTION_SET_HDMI_DIGITAL_AUDIO_FORMAT :
            case REMOTE_ACTION_SET_SPDIF_AUDIO_FORMAT:
            case REMOTE_ACTION_SET_HDMI_AUDIO_DELAY:
            case REMOTE_ACTION_SET_RCU_PROTOCOL:
            case REMOTE_ACTION_SET_PDL_PLAYSTART_MODE:
                remote_action_payload.data.value = (remote_diag_payload->data).value;
                break;

            case REMOTE_ACTION_SET_HDMI_VIDEO_OUTPUT_RESOLUTION :
                remote_action_payload.data.video_mode = (remote_diag_payload->data).video_mode;
                break;

            case REMOTE_ACTION_SET_AUDIO_STATUS :
            case REMOTE_ACTION_SET_SUBTITLE_STATUS :
            case REMOTE_ACTION_SET_HDMI_OUTPUT_STATUS :
            case REMOTE_ACTION_SET_STANDBY_STATUS :
            case REMOTE_ACTION_SET_URGENT_MESSAGES_ICON_ENABLE_STATUS :
            case REMOTE_ACTION_SET_AUTO_STANDBY_STATUS :
            case REMOTE_ACTION_SET_SPDIF_AUDIO_OUTPUT :
                remote_action_payload.data.enable = (remote_diag_payload->data).enable;
                break;

            case REMOTE_ACTION_SET_PRIMARY_AUDIO_LANGUAGE :
            case REMOTE_ACTION_SET_SECONDARY_AUDIO_LANGUAGE :
            case REMOTE_ACTION_SET_PRIMARY_SUBTITLE_LANGUAGE :
            case REMOTE_ACTION_SET_SECONDARY_SUBTITLE_LANGUAGE :
            case REMOTE_ACTION_SET_EPG_LANGUAGE :
                strncpy((char *)remote_action_payload.data.string, (char *)(remote_diag_payload->data).string, LANG_CODE_STR_LEN);
                remote_action_payload.data.string[LANG_CODE_STR_LEN] = '\0';
                break;

            default :
                status = ERROR;
                break;
        } /* end switch(remote_action_payload.action_type) */

        if (status == OK)
        {
            status = REMOTEACTION_NotifyRemoteAction(&remote_action_payload);
        }
    }

    if (status != OK)
    {
        core_diag_status = COREDIAG_API_PARAM_Set_Response((COREDIAG_API_REQ_H)remote_action_payload.handle, COREDIAG_API_STATUS_NOT_OK);
        EPGE_DBG(("HandleSetParameterRequest : core_diag_status : [%u]", core_diag_status));
    }
    EPGE_DBG(("HandleSetParameterRequest : status : [%d]", status));
    EPGE_EXIT_DBG(("HandleSetParameterRequest"));

    return status;
}

static STATUS HandleActionRequest(_in_ REMOTE_DIAG_PAYLOAD *remote_diag_payload)
{
    STATUS status = OK;
    COREDIAG_API_STATUS core_diag_status = COREDIAG_API_STATUS_NOT_OK;
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};

    EPGE_ENTRY_DBG(("HandleActionRequest"));

    EPGE_DBG(("HandleActionRequest : remote_diag_payload.action : [%lu]", remote_diag_payload->action));

    remote_action_payload.source = REMOTE_ACTION_SOURCE_PANORAMA;
    remote_action_payload.handle = remote_diag_payload->client_payload;

    status = ConvertCoreDiagActionTypeToAppActionType(remote_diag_payload->action, &(remote_action_payload.action_type));

    if (status == OK)
    {
        status = REMOTEACTION_NotifyRemoteAction(&remote_action_payload);
    }
    if (status != OK)
    {
        core_diag_status = COREDIAG_API_ACTION_Response((COREDIAG_API_REQ_H)remote_action_payload.handle, COREDIAG_API_STATUS_NOT_OK);
        EPGE_DBG(("HandleActionRequest : core_diag_status : [%u]", core_diag_status));
    }

    EPGE_DBG(("HandleActionRequest : status : [%d]", status));
    EPGE_EXIT_DBG(("HandleActionRequest"));
    return status;
}

static void InitialiseCoreDiagHandlerList(_out_ COREDIAG_HANDLER_LIST *handler_list)
{
    EPGE_ENTRY_DBG(("InitialiseCoreDiagHandlerList"));

    handler_list->GetNumberOfReadParametersCB = GetNumberofReadParametersSupportedCallBack;
    handler_list->GetReadParameterListCB = GetSupportedReadParameterListCallBack;
    handler_list->GetNumberOfWriteParametersCB = GetNumberofWriteParametersSupportedCallBack;
    handler_list->GetWriteParameterListCB = GetSupportedWriteParameterListCallBack;
    handler_list->GetNumberOfActionParametersCB = GetNumberofActionParametersSupportedCallBack;
    handler_list->GetActionListCB = GetSupportedActionListCallBack;
    handler_list->GetParameterCB = GetParameterCallBack;
    handler_list->SetParameterCB = SetParameterCallBack;
    handler_list->GetNumberofInstancesCB = GetNumberofInstancesSupportedCallBack;
    handler_list->CreateListCB = NULL;
    handler_list->GetInstanceRangeCB = NULL;
    handler_list->DestroyListCB = NULL;
    handler_list->RemoteActionCB = RemoteActionCallBack;

    EPGE_EXIT_DBG(("InitialiseCoreDiagHandlerList"));
}

static STATUS GetRemoteDiagEventTypeFromAppActionType(_in_ ULONG remote_action,
                                            _out_ ULONG *type)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("GetRemoteDiagEventTypeFromAppActionType"));
    EPGE_DBG(("GetRemoteDiagEventTypeFromAppActionType remote_action : [%lu]", remote_action));

    switch (remote_action)
    {
        case REMOTE_ACTION_REBOOT :
        case REMOTE_ACTION_FACTORY_RESET :
        case REMOTE_ACTION_FORMAT_HARDDISK :
            *type = REMOTE_DIAG_SET_ACTION;
            break;

        case REMOTE_ACTION_SET_AUDIO_DELAY :
        case REMOTE_ACTION_SET_AUDIO_STATUS :
        case REMOTE_ACTION_SET_PRIMARY_AUDIO_LANGUAGE :
        case REMOTE_ACTION_SET_SECONDARY_AUDIO_LANGUAGE :
        case REMOTE_ACTION_SET_SCART_TV_VIDEO_OUTPUT_FORMAT :
        case REMOTE_ACTION_SET_RECORD_START_GUARD_TIME :
        case REMOTE_ACTION_SET_RECORD_END_GUARD_TIME :
        case REMOTE_ACTION_SET_DISK_MANAGEMENT_MODE :
        case REMOTE_ACTION_SET_REVIEW_BUFFER_DEPTH :
        case REMOTE_ACTION_SET_PRIMARY_SUBTITLE_LANGUAGE :
        case REMOTE_ACTION_SET_SECONDARY_SUBTITLE_LANGUAGE :
        case REMOTE_ACTION_SET_SUBTITLE_STATUS :
        case REMOTE_ACTION_SET_SD_VIDEO_ASPECT_RATIO :
        case REMOTE_ACTION_SET_SD_VIDEO_CONVERSION_SETTING :
        case REMOTE_ACTION_SET_HD_VIDEO_ASPECT_RATIO :
        case REMOTE_ACTION_SET_HD_VIDEO_CONVERSION_SETTING :
        case REMOTE_ACTION_SET_STANDBY_STATUS :
        case REMOTE_ACTION_SET_HDMI_OUTPUT_STATUS :
        case REMOTE_ACTION_SET_HDMI_VIDEO_OUTPUT_RESOLUTION :
        case REMOTE_ACTION_SET_SCART_VCR_VIDEO_OUTPUT_FORMAT :
        case REMOTE_ACTION_SET_URGENT_MESSAGES_ICON_ENABLE_STATUS :
        case REMOTE_ACTION_SET_REMINDER_NOTIFICATION_TIME :
        case REMOTE_ACTION_SET_REMINDER_AUTO_TUNE_STATUS :
        case REMOTE_ACTION_SET_CHANNEL_BANNER_TIMEOUT :
        case REMOTE_ACTION_SET_EPG_LANGUAGE :
        case REMOTE_ACTION_SET_PARENTAL_LEVEL :
        case REMOTE_ACTION_SET_AUTO_STANDBY_STATUS :
        case REMOTE_ACTION_SET_HDMI_DIGITAL_AUDIO_FORMAT :
        case REMOTE_ACTION_SET_SPDIF_AUDIO_FORMAT:
        case REMOTE_ACTION_SET_SPDIF_AUDIO_OUTPUT:
        case REMOTE_ACTION_SET_HDMI_AUDIO_DELAY:
        case REMOTE_ACTION_SET_PDL_PLAYSTART_MODE:
        case REMOTE_ACTION_SET_RCU_PROTOCOL:
            *type = REMOTE_DIAG_SET_PARAMETER;
            break;

        default :
            status = ERROR;
            break;
    }

    EPGE_DBG(("GetRemoteDiagEventTypeFromAppActionType : status : [%d]", status));
    return status;
}

static STATUS ConvertCoreDiagSetParamTypeToAppActionType(_in_ ULONG core_diag_param,
                                                            _out_ REMOTE_ACTION_TYPE *app_action)
{
    STATUS         status = OK;

    switch (core_diag_param)
    {
        case PAN_PARAM_U_AV_SPDIF_AUDIO_DELAY :
            *app_action = REMOTE_ACTION_SET_AUDIO_DELAY;
            break;

        case PAN_PARAM_S_AV_AUDIO_OUTPUT :
            *app_action = REMOTE_ACTION_SET_AUDIO_STATUS;
            break;

        case PAN_PARAM_S_AV_PRI_AUDIO_LANGUAGE :
            *app_action = REMOTE_ACTION_SET_PRIMARY_AUDIO_LANGUAGE;
            break;

        case PAN_PARAM_S_AV_SEC_AUDIO_LANGUAGE :
            *app_action = REMOTE_ACTION_SET_SECONDARY_AUDIO_LANGUAGE;
            break;

        case PAN_PARAM_S_AV_SCART_TV_FORMAT :
            *app_action = REMOTE_ACTION_SET_SCART_TV_VIDEO_OUTPUT_FORMAT;
            break;

        case PAN_PARAM_U_PVR_SETTINGS_RECORD_SGT :
            *app_action = REMOTE_ACTION_SET_RECORD_START_GUARD_TIME;
            break;

        case PAN_PARAM_U_PVR_SETTINGS_RECORD_EGT :
            *app_action = REMOTE_ACTION_SET_RECORD_END_GUARD_TIME;
            break;

        case PAN_PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT :
            *app_action = REMOTE_ACTION_SET_DISK_MANAGEMENT_MODE;
            break;

        case PAN_PARAM_U_PVR_SETTINGS_RB_DEPTH :
            *app_action = REMOTE_ACTION_SET_REVIEW_BUFFER_DEPTH;
            break;

        case PAN_PARAM_S_USER_PRI_SUBTITLE_LANGUAGE:
            *app_action = REMOTE_ACTION_SET_PRIMARY_SUBTITLE_LANGUAGE;
            break;

        case PAN_PARAM_S_USER_SEC_SUBTITLE_LANGUAGE:
            *app_action = REMOTE_ACTION_SET_SECONDARY_SUBTITLE_LANGUAGE;
            break;

        case PAN_PARAM_B_USER_SUBTITLES_ACTIVE :
            *app_action = REMOTE_ACTION_SET_SUBTITLE_STATUS;
            break;

        case PAN_PARAM_S_AV_SD_ASPECT_RATIO :
            *app_action = REMOTE_ACTION_SET_SD_VIDEO_ASPECT_RATIO;
            break;

#ifdef FEATURE_HDSUPPORT
        case PAN_PARAM_S_AV_HD_ASPECT_RATIO :
            *app_action = REMOTE_ACTION_SET_HD_VIDEO_ASPECT_RATIO;
            break;

        case PAN_PARAM_S_AV_HD_CONVERSION_MODE :
            *app_action = REMOTE_ACTION_SET_HD_VIDEO_CONVERSION_SETTING;
            break;

        case PAN_PARAM_S_AV_HDMI_RESOLUTION :
            *app_action = REMOTE_ACTION_SET_HDMI_VIDEO_OUTPUT_RESOLUTION;
            break;
#endif /* FEATURE_HDSUPPORT */

        case PAN_PARAM_S_AV_SD_CONVERSION_MODE :
            *app_action = REMOTE_ACTION_SET_SD_VIDEO_CONVERSION_SETTING;
            break;

        case PAN_PARAM_S_STANDBY :
            *app_action = REMOTE_ACTION_SET_STANDBY_STATUS;
            break;

        case PAN_PARAM_S_HDMI_STATUS :
            *app_action = REMOTE_ACTION_SET_HDMI_OUTPUT_STATUS;
            break;

        case PAN_PARAM_S_AV_SCART_AUX_VIDEO_FORMAT :
            *app_action = REMOTE_ACTION_SET_SCART_VCR_VIDEO_OUTPUT_FORMAT;
            break;

        case PAN_PARAM_B_EPG_URGENT_MESSAGE_ICON :
            *app_action = REMOTE_ACTION_SET_URGENT_MESSAGES_ICON_ENABLE_STATUS;
            break;

        case PAN_PARAM_U_EPG_REMINDER_NOTIFICATION_TIME :
            *app_action = REMOTE_ACTION_SET_REMINDER_NOTIFICATION_TIME;
            break;

        case PAN_PARAM_B_EPG_REMINDER_AUTO_TUNE :
            *app_action = REMOTE_ACTION_SET_REMINDER_AUTO_TUNE_STATUS;
            break;

        case PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT :
            *app_action = REMOTE_ACTION_SET_CHANNEL_BANNER_TIMEOUT;
            break;

        case PAN_PARAM_S_EPG_LANGUAGE :
            *app_action = REMOTE_ACTION_SET_EPG_LANGUAGE;
            break;

        case PAN_PARAM_U_USER_PARENTAL_CONTROL_LEVEL :
            *app_action = REMOTE_ACTION_SET_PARENTAL_LEVEL;
            break;

        case PAN_PARAM_S_USER_AUTO_STBY_MODE :
            *app_action = REMOTE_ACTION_SET_AUTO_STANDBY_STATUS;
            break;

        case PAN_PARAM_S_AV_HDMI_DIGITAL_AUDIO_FORMAT :
            *app_action = REMOTE_ACTION_SET_HDMI_DIGITAL_AUDIO_FORMAT;
            break;

        case PAN_PARAM_S_AV_SPDIF_FORMAT :
            *app_action = REMOTE_ACTION_SET_SPDIF_AUDIO_FORMAT;
            break;

        case PAN_PARAM_S_AV_SPDIF_OUTPUT :
            *app_action = REMOTE_ACTION_SET_SPDIF_AUDIO_OUTPUT;
            break;
        case PAN_PARAM_U_AV_HDMI_AUDIO_DELAY :
            *app_action = REMOTE_ACTION_SET_HDMI_AUDIO_DELAY;
            break;
        case PAN_PARAM_S_USER_RCU_PROTOCOL :
            *app_action = REMOTE_ACTION_SET_RCU_PROTOCOL;
            break;
        case PAN_PARAM_S_USER_PDL_PLAY_START_MODE :
            *app_action = REMOTE_ACTION_SET_PDL_PLAYSTART_MODE;
            break;


        default :
            status = ERROR;
            break;
    }
        return status;
}

static STATUS ConvertCoreDiagActionTypeToAppActionType(_in_ ULONG core_diag_action,
                                                        _out_ REMOTE_ACTION_TYPE *app_action)
{
    STATUS         status = OK;

    switch (core_diag_action)
    {
        case COREDIAG_API_ACTION_TYPE_REBOOT :
            *app_action = REMOTE_ACTION_REBOOT;
            break;

        case COREDIAG_API_ACTION_TYPE_RESTORE_FACTORY_DEFAULTS :
            *app_action = REMOTE_ACTION_FACTORY_RESET;
            break;

        case COREDIAG_API_ACTION_TYPE_FORMAT_HARDDISK :
            *app_action = REMOTE_ACTION_FORMAT_HARDDISK;
            break;

        default :
            status = ERROR;
            break;
    }

    return status;
}

static STATUS GetVideoGroupIdFromVideoOutputType(_out_ UBYTE *video_group_id,
                                                    _in_ VIDEO_OUTPUT_TYPE video_output_type)
{
    STATUS status = ERROR;
    AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups = {0};
    UBYTE loop_index = 0;

    EPGE_DBG(("GetVideoGroupIdFromVideoOutputType : video_output_type : [%d]", video_output_type));

    status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);

    if (status == OK)
    {
        status = ERROR;
        for (loop_index = 0; loop_index < video_output_groups.num_video_out_groups; loop_index++)
        {
            if (video_output_groups.video_out_group[loop_index].video_out_group_type == video_output_type)
            {
                *video_group_id = video_output_groups.video_out_group[loop_index].video_out_group_id;
                status = OK;
                break;
            }
        }
    }

    EPGE_DBG(("GetVideoGroupIdFromVideoOutputType : *video_group_id : [%d], status : [%d]",
                    *video_group_id, status));
    return status;
}

static COREDIAG_API_STATUS GetNumberofReadParametersSupportedCallBack(_out_ int32_t *number_of_params)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_API_PARAM read_list[] = REMOTE_DAIG_READ_PARAM_LIST;

    EPGE_ENTRY_DBG(("GetNumberofReadParametersSupportedCallBack"));
    EPGE_DBG(("GetNumberofReadParametersSupportedCallBack : number_of_params addr : [%p]", number_of_params));

    if (number_of_params != NULL)
    {
        *number_of_params = (int32_t)(sizeof(read_list) / sizeof(read_list[0]));
        status = COREDIAG_API_STATUS_OK;
        EPGE_DBG(("GetNumberofReadParametersSupportedCallBack : *number_of_params : [%d]", *number_of_params));
    }

    EPGE_DBG(("GetNumberofReadParametersSupportedCallBack : status : [%d]", status));
    EPGE_EXIT_DBG(("GetNumberofReadParametersSupportedCallBack"));

    return status;
}

static COREDIAG_API_STATUS GetSupportedReadParameterListCallBack(_out_ int32_t *number_of_params,
                                                _out_ COREDIAG_API_PARAM *read_param_list)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_API_PARAM read_list[] = REMOTE_DAIG_READ_PARAM_LIST;
    USHORT loop_index = 0;

    EPGE_ENTRY_DBG(("GetSupportedReadParameterListCallBack"));
    EPGE_DBG(("GetSupportedReadParameterListCallBack : number_of_params addr : [%p], read_param_list addr : [%p]",
                                                                                            number_of_params, read_param_list));

    if ((number_of_params != NULL) && (read_param_list != NULL))
    {
        *number_of_params = (int32_t)(sizeof(read_list) / sizeof(read_list[0]));

        for (loop_index = 0; loop_index < *number_of_params; loop_index++)
        {
            *(read_param_list + loop_index) = read_list[loop_index];
        }
        status = COREDIAG_API_STATUS_OK;
        EPGE_DBG(("GetSupportedReadParameterListCallBack : *number_of_params : [%d]", *number_of_params));
    }

    EPGE_DBG(("GetSupportedReadParameterListCallBack : status : [%d]", status));
    EPGE_EXIT_DBG(("GetSupportedReadParameterListCallBack"));

    return status;
}

static COREDIAG_API_STATUS GetNumberofWriteParametersSupportedCallBack(_out_ int32_t *number_of_params)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_API_PARAM write_list[] = REMOTE_DAIG_WRITE_PARAM_LIST;

    EPGE_ENTRY_DBG(("GetNumberofWriteParametersSupportedCallBack"));
    EPGE_DBG(("GetNumberofWriteParametersSupportedCallBack : number_of_params addr : [%p]", number_of_params));

    if (number_of_params != NULL)
    {
        *number_of_params = (int32_t)(sizeof(write_list) / sizeof(write_list[0]));
        status = COREDIAG_API_STATUS_OK;
        EPGE_DBG(("GetNumberofWriteParametersSupportedCallBack : *number_of_params : [%d]", *number_of_params));
    }

    EPGE_DBG(("GetNumberofWriteParametersSupportedCallBack : status : [%d]", status));
    EPGE_EXIT_DBG(("GetNumberofWriteParametersSupportedCallBack"));

    return status;
}

static COREDIAG_API_STATUS GetSupportedWriteParameterListCallBack(_out_ int32_t *number_of_params,
                                                _out_ COREDIAG_API_PARAM *write_param_list)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_API_PARAM write_list[] = REMOTE_DAIG_WRITE_PARAM_LIST;
    USHORT loop_index = 0;

    EPGE_ENTRY_DBG(("GetSupportedWriteParameterListCallBack"));
    EPGE_DBG(("GetSupportedWriteParameterListCallBack : number_of_params addr : [%p], read_param_list addr : [%p]",
                                                                                            number_of_params, write_param_list));

    if ((number_of_params != NULL) && (write_param_list != NULL))
    {
        *number_of_params = (int32_t)(sizeof(write_list) / sizeof(write_list[0]));

        for (loop_index = 0; loop_index < *number_of_params; loop_index++)
        {
            *(write_param_list + loop_index) = write_list[loop_index];
        }
        status = COREDIAG_API_STATUS_OK;
        EPGE_DBG(("GetSupportedWriteParameterListCallBack : *number_of_params : [%d]", *number_of_params));
    }

    EPGE_DBG(("GetSupportedWriteParameterListCallBack : status : [%d]", status));
    EPGE_EXIT_DBG(("GetSupportedWriteParameterListCallBack"));
    return status;
}

static COREDIAG_API_STATUS GetNumberofActionParametersSupportedCallBack(_out_ int32_t *number_of_params)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_API_ACTION_TYPE action_list[] = REMOTE_DIAG_REMOTE_ACTION_LIST;

    EPGE_ENTRY_DBG(("GetNumberofActionParametersSupportedCallBack"));
    EPGE_DBG(("GetNumberofActionParametersSupportedCallBack : number_of_params addr : [%p]", number_of_params));

    if (number_of_params != NULL)
    {
        *number_of_params = (int32_t)(sizeof(action_list) / sizeof(action_list[0]));
        status = COREDIAG_API_STATUS_OK;
        EPGE_DBG(("GetNumberofActionParametersSupportedCallBack : *number_of_params : [%d]", *number_of_params));
    }

    EPGE_DBG(("GetNumberofActionParametersSupportedCallBack : status : [%d]", status));
    EPGE_EXIT_DBG(("GetNumberofActionParametersSupportedCallBack"));

    return status;
}

static COREDIAG_API_STATUS GetSupportedActionListCallBack(_out_ int32_t *number_of_actions,
                                    _out_ COREDIAG_API_ACTION_TYPE *remote_action_list)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;
    COREDIAG_API_ACTION_TYPE action_list[] = REMOTE_DIAG_REMOTE_ACTION_LIST;
    USHORT loop_index = 0;

    EPGE_ENTRY_DBG(("GetSupportedActionListCallBack"));
    EPGE_DBG(("GetSupportedActionListCallBack : number_of_actions addr : [%p], remote_action_list addr : [%p]",
                                                                number_of_actions, remote_action_list));

    if ((number_of_actions != NULL) && (remote_action_list != NULL))
    {
        *number_of_actions = (int32_t)(sizeof(action_list) / sizeof(action_list[0]));

        for (loop_index = 0; loop_index < *number_of_actions; loop_index++)
        {
            *(remote_action_list + loop_index) = action_list[loop_index];
        }
        status = COREDIAG_API_STATUS_OK;
        EPGE_DBG(("GetSupportedActionListCallBack : *number_of_actions : [%d]", *number_of_actions));
    }

    EPGE_DBG(("GetSupportedActionListCallBack : status : [%d]", status));
    EPGE_EXIT_DBG(("GetSupportedActionListCallBack"));

    return status;
}

static COREDIAG_API_STATUS GetNumberofInstancesSupportedCallBack(_in_ COREDIAG_API_PARAM param,
                                                    _in_ int32_t dimension,_out_ int32_t *instances)
{
    COREDIAG_API_STATUS status = COREDIAG_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("GetNumberofInstancesSupportedCallBack"));
    EPGE_DBG(("GetNumberofInstancesSupportedCallBack : param : [%d], instances addr : [%p]", param, instances));

    if ((instances != NULL) && (dimension == REMOTEDIAG_SUPPORTED_DIMENSION))
    {
        switch (param)
        {
            case PAN_PARAM_S_USER_AUTO_STBY_MODE :
            case PAN_PARAM_S_STB_ID :
            case PAN_PARAM_S_CASC_ZIPCODE :
            case PAN_PARAM_S_STB_MANUFACTURER :
            case PAN_PARAM_S_STB_MODEL_NAME :
            case PAN_PARAM_S_STB_HW_VERSION :
            case PAN_PARAM_S_STB_BOOT_LOADER_VERSION :
            case PAN_PARAM_S_STB_EPG_VERSION :
            case PAN_PARAM_S_STB_SW_VERSION :
            case PAN_PARAM_S_STB_SW_IMAGE_ID :
            case PAN_PARAM_S_STB_CA_STB_ID :
            case PAN_PARAM_S_INFO_MANUFACTURER_OUI :
            case PAN_PARAM_S_STANDBY :
            case PAN_PARAM_S_AV_AUDIO_OUTPUT :
            case PAN_PARAM_S_HDMI_AUDIO_SETTING :
            case PAN_PARAM_S_AV_SPDIF_OUTPUT :
            case PAN_PARAM_U_AV_SPDIF_AUDIO_DELAY :
            case PAN_PARAM_S_AV_PRI_AUDIO_LANGUAGE :
            case PAN_PARAM_S_AV_SEC_AUDIO_LANGUAGE :
            case PAN_PARAM_S_AV_SCART_TV_FORMAT :
            case PAN_PARAM_S_AV_SD_ASPECT_RATIO :
            case PAN_PARAM_S_AV_SD_CONVERSION_MODE :
#ifdef FEATURE_HDSUPPORT
            case PAN_PARAM_S_AV_HD_ASPECT_RATIO :
            case PAN_PARAM_S_AV_HD_CONVERSION_MODE :
            case PAN_PARAM_S_AV_HDMI_RESOLUTION :
#endif /* FEATURE_HDSUPPORT */
            case PAN_PARAM_S_USER_PRI_SUBTITLE_LANGUAGE :
            case PAN_PARAM_S_USER_SEC_SUBTITLE_LANGUAGE :
            case PAN_PARAM_S_AV_SCART_AV_CONTROL :
            case PAN_PARAM_S_AV_SCART_AUX_STATUS :
            case PAN_PARAM_S_STB_MANUFACTURER_ID :
            case PAN_PARAM_U_AV_HDMI_AUDIO_DELAY :
            case PAN_PARAM_B_EPG_URGENT_MESSAGE_ICON :
            case PAN_PARAM_U_EPG_REMINDER_NOTIFICATION_TIME :
            case PAN_PARAM_B_EPG_REMINDER_AUTO_TUNE :
            case PAN_PARAM_S_EPG_LANGUAGE :
            case PAN_PARAM_U_USER_PARENTAL_CONTROL_LEVEL :
            case PAN_PARAM_S_CASC_ACTIVATION_STATE :
            case PAN_PARAM_S_CASC_CARD_ID :
            case PAN_PARAM_S_CASC_PAIRING_STATUS :
            case PAN_PARAM_S_CASC_CAS_ID :
            case PAN_PARAM_D_TIME_LOCAL_CURRENT :
            case PAN_PARAM_S_TIME_LOCAL_ZONE :
            case PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT :
            case PAN_PARAM_S_AV_SCART_AUX_VIDEO_FORMAT :
            case PAN_PARAM_S_USER_RCU_PROTOCOL :
            case PAN_PARAM_S_STAND_BY_DATA:	/* To be removed */
            case PAN_PARAM_B_USER_SUBTITLES_ACTIVE:
                *instances = REMOTE_DIAG_PARAMETER_ZERO_INSTANCE;
                status = COREDIAG_API_STATUS_OK;
                EPGE_DBG(("GetNumberofInstancesSupportedCallBack : *instances :  [%d]", *instances));
                break;

#ifdef FEATURE_IP_PDL
            case PAN_PARAM_S_LAN_i_OIG_IP_ADDRESS :
                *instances = REMOTE_DIAG_PARAMETER_SINGLE_INSTANCE;
                status = COREDIAG_API_STATUS_OK;
                EPGE_DBG(("GetNumberofInstancesSupportedCallBack : *instances :  [%d]", *instances));
                break;
#endif /* FEATURE_IP_PDL */

            default :
                EPGE_DBG(("GetNumberofInstancesSupportedCallBack : Parameter not supported"));
                break;
        }
    }

    EPGE_DBG(("GetNumberofInstancesSupportedCallBack : status : [%d]", status));
    EPGE_EXIT_DBG(("GetNumberofInstancesSupportedCallBack"));
    return status;
}

static COREDIAG_API_STATUS GetParameterCallBack(_in_ COREDIAG_API_REQ_H handle,
    _in_ COREDIAG_API_PARAM param, _in_ const COREDIAG_PARAM_IVECTOR_t ivec, _in_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value)
{
    STATUS status = ERROR;
    COREDIAG_API_STATUS core_diag_status = COREDIAG_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("GetParameterCallBack"));
    EPGE_DBG(("GetParameterCallBack : param : [%u], value addr: [%p], handle : [%lu]",
                                                        param, value, handle));

    if ((value != NULL) && (ivec != NULL))
    {
        if (ivec[0] == REMOTE_DIAG_PARAMETER_ZERO_INSTANCE)
        {
            switch (param)
            {
                case PAN_PARAM_S_AV_AUDIO_OUTPUT :
                case PAN_PARAM_S_HDMI_AUDIO_SETTING :
                case PAN_PARAM_S_AV_SPDIF_OUTPUT :
                case PAN_PARAM_U_AV_SPDIF_AUDIO_DELAY :
                case PAN_PARAM_S_AV_PRI_AUDIO_LANGUAGE :
                case PAN_PARAM_S_AV_SEC_AUDIO_LANGUAGE :
                case PAN_PARAM_U_AV_HDMI_AUDIO_DELAY :
                    status = GetAudioParameterValue(param, value);
                    break;

                case PAN_PARAM_S_AV_SCART_TV_FORMAT :
                case PAN_PARAM_S_AV_SCART_AUX_VIDEO_FORMAT :
                case PAN_PARAM_S_AV_SD_ASPECT_RATIO :
                case PAN_PARAM_S_AV_SD_CONVERSION_MODE :
#ifdef FEATURE_HDSUPPORT
                case PAN_PARAM_S_AV_HD_ASPECT_RATIO :
                case PAN_PARAM_S_AV_HD_CONVERSION_MODE :
                case PAN_PARAM_S_AV_HDMI_RESOLUTION :
#endif /* FEATURE_HDSUPPORT */

                case PAN_PARAM_S_AV_SCART_AV_CONTROL :
                case PAN_PARAM_S_AV_SCART_AUX_STATUS :
                    status = GetVideoParameterValue(param, value);
                    break;

                case PAN_PARAM_S_USER_PDL_PLAY_START_MODE :
                    status = GetPdlPlayStartMode(param, value);
                    break;

                case PAN_PARAM_S_CASC_ZIPCODE :
                case PAN_PARAM_S_STB_CA_STB_ID :
                case PAN_PARAM_S_CASC_ACTIVATION_STATE :
                case PAN_PARAM_S_CASC_CARD_ID :
                case PAN_PARAM_S_CASC_PAIRING_STATUS :
                case PAN_PARAM_S_CASC_CAS_ID :
                case PAN_PARAM_U_USER_PARENTAL_CONTROL_LEVEL :
                    status = GetCAParameterValue(param, value);
                    break;

                case PAN_PARAM_S_STB_MANUFACTURER :
                case PAN_PARAM_S_STB_MODEL_NAME :
                case PAN_PARAM_S_STB_HW_VERSION :
                case PAN_PARAM_S_STB_ID :
                case PAN_PARAM_S_STB_BOOT_LOADER_VERSION :
                case PAN_PARAM_S_STB_EPG_VERSION :
                case PAN_PARAM_S_STB_SW_VERSION :
                case PAN_PARAM_S_STB_SW_IMAGE_ID :
                case PAN_PARAM_S_INFO_MANUFACTURER_OUI :
                case PAN_PARAM_S_STB_MANUFACTURER_ID :
                case PAN_PARAM_S_STAND_BY_DATA:		/* To be removed */
                    status = GetSTBParameterValue(param, value);
                    break;

                case PAN_PARAM_S_STANDBY :
                case PAN_PARAM_S_USER_PRI_SUBTITLE_LANGUAGE :
                case PAN_PARAM_S_USER_SEC_SUBTITLE_LANGUAGE :
                case PAN_PARAM_B_EPG_URGENT_MESSAGE_ICON :
                case PAN_PARAM_U_EPG_REMINDER_NOTIFICATION_TIME :
                case PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT :
                case PAN_PARAM_B_EPG_REMINDER_AUTO_TUNE :
                case PAN_PARAM_S_EPG_LANGUAGE :
                case PAN_PARAM_S_TIME_LOCAL_ZONE :
                case PAN_PARAM_D_TIME_LOCAL_CURRENT :
                case PAN_PARAM_S_USER_RCU_PROTOCOL :
                case PAN_PARAM_S_USER_AUTO_STBY_MODE :
                case PAN_PARAM_B_USER_SUBTITLES_ACTIVE :
                    status = GetGeneralParameterValue(param, value);
                    break;

                default :
                    break;
            }
        }
        else if (ivec[0] == REMOTE_DIAG_PARAMETER_SINGLE_INSTANCE)
        {
            switch (param)
            {
#ifdef FEATURE_IP_PDL
                case PAN_PARAM_S_LAN_i_OIG_IP_ADDRESS :
                    status = GetGeneralParameterValue(param, value);
                    break;
#endif /* FEATURE_IP_PDL */

                default :
                EPGE_DBG(("No param available "));
                break;
            }
        }

    }
    if (status == OK)
    {
        core_diag_status = COREDIAG_API_STATUS_OK;
    }

    EPGE_DBG(("GetParameterCallBack : status : [%d]", status));
    EPGE_EXIT_DBG(("GetParameterCallBack"));
    return core_diag_status;
}

static COREDIAG_API_STATUS SetParameterCallBack(_in_ COREDIAG_API_REQ_H handle,
    _in_ COREDIAG_API_PARAM param, _in_ const COREDIAG_PARAM_IVECTOR_t ivec, _in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value)
{
    STATUS status = ERROR;
    COREDIAG_API_STATUS core_diag_status = COREDIAG_API_STATUS_NOT_OK;
    REMOTE_DIAG_PAYLOAD payload = {0};

    EPGE_ENTRY_DBG(("SetParameterCallBack"));
    EPGE_DBG(("SetParameterCallBack : param : [%d], value addr : [%p], handle : [%lu]",
                                                                                param, value, handle));

    if ((value != NULL) && (ivec != NULL) && (ivec[0] == REMOTE_DIAG_PARAMETER_ZERO_INSTANCE))
    {
        payload.event = REMOTE_DIAG_SET_PARAMETER;
        payload.client_payload = (ULONG)handle;
        payload.action = param;

        switch (param)
        {
            case PAN_PARAM_U_AV_SPDIF_AUDIO_DELAY :
            case PAN_PARAM_U_PVR_SETTINGS_RECORD_SGT :
            case PAN_PARAM_U_PVR_SETTINGS_RECORD_EGT :
            case PAN_PARAM_U_PVR_SETTINGS_RB_DEPTH :
            case PAN_PARAM_U_EPG_REMINDER_NOTIFICATION_TIME :
            case PAN_PARAM_U_USER_PARENTAL_CONTROL_LEVEL :
            case PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT :
            case PAN_PARAM_U_AV_HDMI_AUDIO_DELAY:
                payload.data.value = (ULONG)value->uint32;
                status = OK;
                break;

            case PAN_PARAM_S_AV_PRI_AUDIO_LANGUAGE :
            case PAN_PARAM_S_AV_SEC_AUDIO_LANGUAGE :
            case PAN_PARAM_S_USER_PRI_SUBTITLE_LANGUAGE :
            case PAN_PARAM_S_USER_SEC_SUBTITLE_LANGUAGE :
            case PAN_PARAM_S_EPG_LANGUAGE :
                if (value->string != NULL)
                {
                    strncpy((char *)payload.data.string, value->string, LANG_CODE_STR_LEN);
                    payload.data.string[LANG_CODE_STR_LEN] = '\0';
                    status = OK;
                }
                break;


            case PAN_PARAM_S_AV_AUDIO_OUTPUT :
            case PAN_PARAM_S_HDMI_STATUS :
            case PAN_PARAM_S_USER_AUTO_STBY_MODE :
            case PAN_PARAM_S_AV_SPDIF_OUTPUT:
                status = MapCoreDiagBooleanValueToEngine(value, &(payload.data.enable));
                break;

            case PAN_PARAM_S_AV_SCART_TV_FORMAT :
                status = MapCoreDiagScartFormatToEngine(value, &(payload.data.value));
                break;

            case PAN_PARAM_S_PVR_SETTINGS_DISK_MANAGEMENT :
                status = MapCoreDiagDiskManagementModeValueToEngine(value, &(payload.data.value));
                break;

            case PAN_PARAM_S_AV_SD_ASPECT_RATIO :
                status = MapCoreDiagAspectRatioValueToEngine(value, &(payload.data.value));
                break;

            case PAN_PARAM_S_AV_SD_CONVERSION_MODE :
                status = MapCoreDiagDisplayFormatTypeToEngine(value, &(payload.data.value));
                break;

#ifdef FEATURE_HDSUPPORT
            case PAN_PARAM_S_AV_HD_ASPECT_RATIO :
                status = MapCoreDiagAspectRatioValueToEngine(value, &(payload.data.value));
                break;

            case PAN_PARAM_S_AV_HD_CONVERSION_MODE :
                status = MapCoreDiagDisplayFormatTypeToEngine(value, &(payload.data.value));
                break;

            case PAN_PARAM_S_AV_HDMI_RESOLUTION :
                status = MapCoreDiagDisplayResolutionTypeToEngine(value, &(payload.data.video_mode));
                break;
#endif /* FEATURE_HDSUPPORT */

            case PAN_PARAM_S_STANDBY :
                status = MapCoreDiagStandbyValueToEngine(value, &(payload.data.enable));
                break;

            case PAN_PARAM_B_EPG_REMINDER_AUTO_TUNE :
                status = MapCoreDiagReminderAutoTuneValueToEngine(value, &(payload.data.value));
                break;

            case PAN_PARAM_S_AV_HDMI_DIGITAL_AUDIO_FORMAT :
                status = MapCoreDiagHDMIDigitalOutputFormatTypeToEngine(value, &(payload.data.value));
                break;

            case PAN_PARAM_S_AV_SCART_AUX_VIDEO_FORMAT :
                status = MapCoreDiagScartFormatToEngine(value, &(payload.data.value));
                break;

            case PAN_PARAM_B_USER_SUBTITLES_ACTIVE :
            case PAN_PARAM_B_EPG_URGENT_MESSAGE_ICON :
                status = MapCoreDiagSubtitleActivationStatusToEngine(value, &(payload.data.enable));
                break;

            case PAN_PARAM_S_AV_SPDIF_FORMAT :
                status = MapCoreDiagSPDIFOutputFormatTypeToEngine(value, &(payload.data.value));
                break;

            case PAN_PARAM_S_USER_PDL_PLAY_START_MODE :
                status = MapCorePDLStartModeToEngine(value, &(payload.data.value));
                break;

            case PAN_PARAM_S_USER_RCU_PROTOCOL :
                status = MapCoreDiagRCUStatusToEngine(value, &(payload.data.value));
                break;

            default :
                break;
        }
    }
    if (status == OK)
    {
        status = APISendSelfEvent(AP_EV_MISC_PANORAMA_NOTIFICATION, &payload, sizeof(REMOTE_DIAG_PAYLOAD));
        if (status == OK)
        {
            core_diag_status = COREDIAG_API_STATUS_OK;
        }
    }
    return core_diag_status;
}

static COREDIAG_API_STATUS RemoteActionCallBack(COREDIAG_API_REQ_H handle,
                        COREDIAG_API_ACTION_TYPE action)
{
    REMOTE_DIAG_PAYLOAD payload = {0};
    COREDIAG_API_STATUS core_diag_status = COREDIAG_API_STATUS_NOT_OK;
    STATUS status = OK;

    EPGE_ENTRY_DBG(("RemoteActionCallBack"));
    EPGE_DBG(("RemoteActionCallBack : action : [%d], handle : [%ld]", action, handle));

    payload.client_payload = (ULONG)handle;
    payload.event = REMOTE_DIAG_SET_ACTION;
    switch (action)
    {
        case COREDIAG_API_ACTION_TYPE_REBOOT :
            payload.action = REMOTE_ACTION_REBOOT;
            break;

        case COREDIAG_API_ACTION_TYPE_RESTORE_FACTORY_DEFAULTS :
            payload.action = REMOTE_ACTION_FACTORY_RESET;
            break;

        case COREDIAG_API_ACTION_TYPE_FORMAT_HARDDISK :
            payload.action = REMOTE_ACTION_FORMAT_HARDDISK;
            break;

        default :
            status = ERROR;
            break;
    }
    if (status == OK)
    {
        status = APISendSelfEvent(AP_EV_MISC_PANORAMA_NOTIFICATION, &payload, sizeof(REMOTE_DIAG_PAYLOAD));
        if (status == OK)
        {
            core_diag_status = COREDIAG_API_STATUS_OK;
        }
    }
    return core_diag_status;
}

static STATUS GetAudioParameterValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = ERROR;
    PERSISTENT_AUDIO_CONTROL audio_control = {{{{0}}}};
    BOOLEAN mute = FALSE;
    ISO639 iso_lang = {{0}};

    switch (param)
    {
        case PAN_PARAM_S_AV_AUDIO_OUTPUT :
        case PAN_PARAM_S_HDMI_AUDIO_SETTING :
            status = APIGetMuteStatus(&mute);
            if (status == OK)
            {
                status = MapMuteStatusToCoreDiagValue(mute, value);
            }
            break;

        case PAN_PARAM_S_AV_SPDIF_OUTPUT :
            status = APIGetMuteStatus(&mute);
            if (status == OK)
            {
                status = MapSPDIFMuteStatusToCoreDiagValue(mute, value);
            }
            break;

        case PAN_PARAM_U_AV_SPDIF_AUDIO_DELAY :
            audio_control.audioDeviceType = DIGITAL_AUDIO_DEVICE_IEC958;
            status = ENGAPIStorageGetAudioControl(&audio_control);
            if (status == OK)
           {
                value->uint32 = (uint32_t)(audio_control.defaultDelay);
            }
            break;

        case PAN_PARAM_S_AV_PRI_AUDIO_LANGUAGE :
            status = STORAGE_GetPreferenceLanguage(LANG_TYPE_AUDIO, PREF1_LANG,
                    &iso_lang);
            if (status == OK && (value->string != NULL))
            {
                strncpy(value->string, (char *)(iso_lang.lang), LANG_CODE_STR_LEN);
                *((value->string) + LANG_CODE_STR_LEN) = '\0';
            }
            else
            {
                status = ERROR;
            }
            break;

        case PAN_PARAM_S_AV_SEC_AUDIO_LANGUAGE :
            status = STORAGE_GetPreferenceLanguage(LANG_TYPE_AUDIO, PREF3_LANG,
                    &iso_lang);     /*PREF3_LANG is used due to project requirement. New preference PRI_LANG_2 can be used if needed in future*/
            if (status == OK && (value->string != NULL))
            {
                strncpy(value->string, (char *)(iso_lang.lang), LANG_CODE_STR_LEN);
                *((value->string) + LANG_CODE_STR_LEN) = '\0';
            }
            else
            {
                status = ERROR;
            }
            break;

        case PAN_PARAM_U_AV_HDMI_AUDIO_DELAY :
            audio_control.audioDeviceType = DIGITAL_AUDIO_DEVICE_HDMI;
            status = ENGAPIStorageGetAudioControl(&audio_control);
            if (status == OK)
            {
                value->uint32 = (uint32_t)(audio_control.defaultDelay);
            }
            break;

        default :
            break;
    }

    return status;
}

static STATUS GetVideoParameterValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = ERROR;
    TV_ASPECT_RATIOS aspect_ratio = TV_4_3;
    DISPLAY_FORMAT display_format = DF_INVALID_FORMAT;
    UBYTE video_group_id = 0;
    SCART_VIDEO_FORMATS vcr_video_format = V_COMPOSITE_AND_RGB;
    SCART_VIDEO_FORMATS tv_video_format = V_COMPOSITE_AND_RGB;
    SCART_PIN8_LEVELS scart_pin8_level = PIN_8_INACTIVE;
    PERSISTENT_HD_PORT hd_port = {{0}};
    VIDEO_MODE video_mode = {0};

    switch (param)
    {
        case PAN_PARAM_S_AV_SCART_TV_FORMAT :
            status = APIGetScartVideoFormat (&vcr_video_format, &tv_video_format);
            if (status == OK)
            {
                status = MapScartVideoFormatToCoreDaig(tv_video_format, value);
            }
            break;

        case PAN_PARAM_S_AV_SCART_AUX_VIDEO_FORMAT :
            status = APIGetScartVideoFormat (&vcr_video_format, &tv_video_format);
            if (status == OK)
            {
                status = MapScartVideoFormatToCoreDaig(vcr_video_format, value);
            }
            break;

        case PAN_PARAM_S_AV_SD_ASPECT_RATIO :
            status = GetVideoGroupIdFromVideoOutputType(&video_group_id, STANDARD_DEFINITION);
            if (status == OK)
            {
                status = APIGetCurrentDisplayFormat (video_group_id,
                                            &aspect_ratio, &display_format);
                if (status == OK)
                {
                    status = MapAspectRatioToCoreDiagValue(aspect_ratio, value);
                }
            }
            break;

        case PAN_PARAM_S_AV_SD_CONVERSION_MODE :
            status = GetVideoGroupIdFromVideoOutputType(&video_group_id, STANDARD_DEFINITION);
            if (status == OK)
            {
                status = APIGetCurrentDisplayFormat (video_group_id,
                                            &aspect_ratio, &display_format);
                if (status == OK)
                {
                    status = MapDisplayFormatToCoreDiagValue(display_format, value);
                }
            }
            break;

#ifdef FEATURE_HDSUPPORT
        case PAN_PARAM_S_AV_HD_ASPECT_RATIO :
            status = GetVideoGroupIdFromVideoOutputType(&video_group_id, HIGH_DEFINITION);
            if (status == OK)
            {
                status = APIGetCurrentDisplayFormat (video_group_id,
                                            &aspect_ratio, &display_format);
                if (status == OK)
                {
                    status = MapAspectRatioToCoreDiagValue(aspect_ratio, value);
                }
            }
            break;

        case PAN_PARAM_S_AV_HD_CONVERSION_MODE :
            status = GetVideoGroupIdFromVideoOutputType(&video_group_id, HIGH_DEFINITION);
            if (status == OK)
            {
                status = APIGetCurrentDisplayFormat (video_group_id,
                                            &aspect_ratio, &display_format);
                if (status == OK)
                {
                    status = MapDisplayFormatToCoreDiagValue(display_format, value);
                }
            }
            break;

        case PAN_PARAM_S_AV_HDMI_RESOLUTION :
            hd_port.port_type = HDMI_AV_PORT;
            status = ENGAPIStorageGetHDPort(&hd_port);
            if (status == OK)
            {
                video_mode.resolution = (((hd_port.active_video_mode) & RESOLUTION_MASK) >> BIT_TO_SHIFT);
                video_mode.refresh_rate = ((hd_port.active_video_mode) & REFRESH_RATE_MASK);
                status = MapResolutionToCoreDiagValue(video_mode, value);
            }
            break;
#endif /* FEATURE_HDSUPPORT */

        case PAN_PARAM_S_AV_SCART_AV_CONTROL :
            status = ENGAPIStorageGetScartScreenFormat(SCART_DEVICE_TYPE_TV, &scart_pin8_level);
            if (status == OK)
            {
                status = MapPin8LevelToCoreDiagValue(scart_pin8_level, value);
            }
            break;

        case PAN_PARAM_S_AV_SCART_AUX_STATUS :
            status = ENGAPIStorageGetScartScreenFormat(SCART_DEVICE_TYPE_VCR, &scart_pin8_level);
            if (status == OK)
            {
                status = MapPin8LevelToCoreDiagValue(scart_pin8_level, value);
            }
            break;

        default :
            break;
        }

    return status;
}

static STATUS GetGeneralParameterValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = ERROR;
    OPERATING_MODES stb_mode = NORMAL_MODE;
    ISO639 iso_lang = {{0}};
    PERSISTENT_OSD_CONTROL osd_control = {{{0}}};
    AUTO_TUNE_OPTION auto_tune_option = REMIND;
    PERSISTENT_LOCALE_CONTROL locale_control = {0};
    PERSISTENT_VIDEO_CONTROL video_control = {{{{0}}}};
    ULONG ansi_time = 0;
    UBYTE ir_unit = 0;
#ifdef FEATURE_AUTO_STANDBY
    PERSISTENT_AUTO_STANDBY_CONTROL auto_standby_control = {0};
#endif /* FEATURE_AUTO_STANDBY */
#ifdef FEATURE_IP_PDL
    OCT_SERVER_INFO oct_server_info = {{0}};
#endif /* FEATURE_IP_PDL */
    SUBTITLE_USER_PREF subtitle_preference = PREF_ENABLE_NONE;

    switch (param)
    {
        case PAN_PARAM_S_STANDBY :
            status = ENGAPISystemGetSTBOpertingMode(&stb_mode);
            if (status == OK)
            {
                status = MapStandbyStatusToCoreDiagValue(stb_mode, value);
            }
            break;

        case PAN_PARAM_S_USER_PRI_SUBTITLE_LANGUAGE :
            status = STORAGE_GetPreferenceLanguage(LANG_TYPE_SUBTITLE, PREF1_LANG,
                    &iso_lang);
            if (status == OK && (value->string != NULL))
            {
                strncpy(value->string, (char *)(iso_lang.lang), LANG_CODE_STR_LEN);
                *((value->string) + LANG_CODE_STR_LEN) = '\0';
            }
            else
            {
                status = ERROR;
            }
            break;

        case PAN_PARAM_S_USER_SEC_SUBTITLE_LANGUAGE :
            status = STORAGE_GetPreferenceLanguage(LANG_TYPE_SUBTITLE, PREF3_LANG,
                    &iso_lang);     /*PREF3_LANG is used due to project requirement. New preference PRI_LANG_2 can be used if needed in future*/
            if (status == OK && (value->string != NULL))
            {
                strncpy(value->string, (char *)(iso_lang.lang), LANG_CODE_STR_LEN);
                *((value->string) + LANG_CODE_STR_LEN) = '\0';
            }
            else
            {
                status = ERROR;
            }
            break;

        case PAN_PARAM_B_EPG_URGENT_MESSAGE_ICON :
            status = ENGAPIStorageGetVideoControl(&video_control);
            if (status == OK)
            {
                value->boolean = video_control.urgentMailEnable;
            }
            break;

        case PAN_PARAM_U_EPG_REMINDER_NOTIFICATION_TIME :
            status = ENGAPIStorageGetOSDControl(&osd_control);
            value->uint32 = (uint32_t)(osd_control.eventReminderNotificationTimeSecs);
            break;

        case PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT :
            status = ENGAPIStorageGetOSDControl(&osd_control);
            value->uint32 = (uint32_t)(osd_control.channelBannerTimeSecs);
            break;

        case PAN_PARAM_B_EPG_REMINDER_AUTO_TUNE :
            status = STORAGE_GetAutoTuneOption (&auto_tune_option);
            if (status == OK)
            {
                status = MapAutoTuneOptionToCoreDiagValue(auto_tune_option, value);
            }
            break;

        case PAN_PARAM_S_EPG_LANGUAGE :
            status = ENGAPIStorageGetLocaleControl (&locale_control);
            if (status == OK && (value->string != NULL))
            {
                strncpy(value->string, (char *)(locale_control.boxLanguage.lang), LANG_CODE_STR_LEN);
                *((value->string) + LANG_CODE_STR_LEN) = '\0';
            }
            else
            {
                status = ERROR;
            }
            break;

        case PAN_PARAM_S_TIME_LOCAL_ZONE :
            status = ENGAPIStorageGetLocaleControl (&locale_control);
            if (status == OK && (value->string != NULL))
            {
                snprintf(value->string, PARAM_MAX_LENGTH, "%d", (int)(locale_control.timeZoneOffset));
            }
            else
            {
                status = ERROR;
            }
            break;

        case PAN_PARAM_D_TIME_LOCAL_CURRENT :
            status = ENGAPIAppBaseGetCurrentLocalTimeAsLong(&ansi_time);
            if (status == OK)
            {
                value->dateTime = ansi_time;
            }
            else
            {
                status = ERROR;
            }
            break;

        case PAN_PARAM_S_USER_AUTO_STBY_MODE :
#ifdef FEATURE_AUTO_STANDBY
            status = ENGAPIStorageGetAutoStandbyControl(&auto_standby_control);
            if (status == OK)
            {
                status = MapAutoStandbyStatusToCoreDiagValue(auto_standby_control.autoStandbyMode, value);
            }
#else /* FEATURE_AUTO_STANDBY */
            strncpy(value->string, "Feature Not Available.", PARAM_MAX_LENGTH);
            status = OK;
#endif /* FEATURE_AUTO_STANDBY */
            break;

#ifdef FEATURE_IP_PDL
        case PAN_PARAM_S_LAN_i_OIG_IP_ADDRESS :
            status = ENGAPIStorageGetOCTServerInfo(SERVER_TYPE_OIG, &oct_server_info);
            if (status == OK && (value->string != NULL))
            {
                strncpy(value->string, (char *)(oct_server_info.serverName), PARAM_MAX_LENGTH);
            }
            else
            {
                status = ERROR;
            }
            break;
#endif /* FEATURE_IP_PDL */

        case PAN_PARAM_S_USER_RCU_PROTOCOL :
            status = ENGAPIStorageGetActiveIRUnitProtocol(&ir_unit);
            if (status == OK)
            {
               status = MapRCUStatusToCoreDiagValue(ir_unit,value);
            }
            break;
        case PAN_PARAM_B_USER_SUBTITLES_ACTIVE:
            status = ENGAPIStorageGetSubtitlePreference(&subtitle_preference);
            if (status == OK && subtitle_preference != PREF_ENABLE_INVALID)
            {
                value->boolean = (subtitle_preference == PREF_ENABLE_NONE)? FALSE : TRUE;
            }
        default :
            break;
    }

    return status;
}

static STATUS GetSTBParameterValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = ERROR;
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};
    DIAGNOSTICS_SOFTWARE software_diagnostics = {{0}};
    ULONG oui_ssu_provider_value = 0;
    ULONG length = 0;
    USHORT loop_index = 0;

    if(value->string != NULL)
    {
        switch (param)
        {
            case PAN_PARAM_S_STB_MANUFACTURER_ID :
                status = ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics);
                if (status == OK)
                {
                    snprintf(value->string, PARAM_MAX_LENGTH, "%x", (int)(hardware_diagnostics.manufacturerID));
                }
                break;

            case PAN_PARAM_S_STB_MODEL_NAME :
                status = ENGAPIDiagnosticsGetSTBProperty(PROPERTY_MODEL_NAME, (UBYTE *)value->string, &length);
                break;

            case PAN_PARAM_S_STB_HW_VERSION :
                status = ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics);
                if (status == OK)
                {
                    snprintf(value->string, PARAM_MAX_LENGTH, "%x", (int)(hardware_diagnostics.hardwareID));
                }
                break;

            case PAN_PARAM_S_STB_ID :
                status = ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics);
                if (status == OK)
                {
                   GetSerialNumberUsingLuhnAlgorithm(hardware_diagnostics.serialNumber,( UBYTE *)value->string);
                }
                break;

            case PAN_PARAM_S_STB_BOOT_LOADER_VERSION :
                status = ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics);
                if ((status == OK) && (hardware_diagnostics.is_valid_bl2))
                {
                    snprintf(value->string, PARAM_MAX_LENGTH, "%d", hardware_diagnostics.software_version_id_bl2);
                }
                else
                {
                    status = OK;
                    snprintf(value->string, PARAM_MAX_LENGTH, "%s", "Not Available");
                }
                break;

            case PAN_PARAM_S_STB_EPG_VERSION :
                status = ENGAPIDiagnosticsGetSoftwareDiagnostics(&software_diagnostics, APPLICATION);
                if (status == OK)
                {
                    strncpy(value->string, (char *)(software_diagnostics.componentVersionID), PARAM_MAX_LENGTH);
                }
                break;

            case PAN_PARAM_S_STB_SW_VERSION :
                status = ENGAPIDiagnosticsGetSoftwareDiagnostics(&software_diagnostics, MIDDLEWARE);
                if (status == OK)
                {
                    strncpy(value->string, (char *)(software_diagnostics.componentVersionID), PARAM_MAX_LENGTH);
                }
                break;

            case PAN_PARAM_S_STAND_BY_DATA:		/* To be removed */
                    strncpy(value->string, "Not Available", PARAM_MAX_LENGTH);
                break;

            case PAN_PARAM_S_STB_SW_IMAGE_ID :
                status = ENGAPIDiagnosticsGetSoftwareDiagnostics(&software_diagnostics, RECVSOFTWARE);
                if (status == OK)
                {
                    strncpy(value->string, (char *)(software_diagnostics.componentVersionID), PARAM_MAX_LENGTH);
                }
                break;

            case PAN_PARAM_S_INFO_MANUFACTURER_OUI :
                oui_ssu_provider_value = CLIENT_GetDownloadSpoofing_OUI_SSU_ProviderValue ();
                snprintf(value->string, PARAM_MAX_LENGTH, "%06x", (unsigned int) oui_ssu_provider_value);
                for (loop_index = 0; loop_index < strlen(value->string); loop_index++)
               {
                   value->string[loop_index] = toupper(value->string[loop_index]);
               }
                status = OK;
                break;

            case PAN_PARAM_S_STB_MANUFACTURER :
                status = ENGAPIDiagnosticsGetSTBProperty(PROPERTY_MANUFACTURER_NAME, (UBYTE *)value->string, &length);
                break;

            default  :
                break;
        }
    }

return status;
}

static STATUS GetCAParameterValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = ERROR;
    CA_STB_IDENTITY ca_stb_identity = {{0}};
    UBYTE stb_id_string[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE card_authorised = 0;
    UBYTE card_id[PARAM_MAX_LENGTH]= {0};
    UBYTE check_digit [PARAM_MAX_LENGTH]= {0};
    BOOLEAN is_paired = FALSE;
    USHORT ca_system_id = 0;
    PERSISTENT_VIDEOGUARD_CONTROL video_guard_control = {{{{0}}}};
    UBYTE card_status = CA_CARD_INVALID;
    DIAGNOSTICS_CA  ca_diagnostics = {0};

    switch (param)
    {
        case PAN_PARAM_S_STB_CA_STB_ID :
            status = APICaGetCaSTBID(&ca_stb_identity);
            if (status == OK && (value->string != NULL))
            {
                ConvertSTBIDByteArrayToString(ca_stb_identity, stb_id_string);
                strncpy(value->string, (char *)stb_id_string, PARAM_MAX_LENGTH);
            }
            else
            {
                status = ERROR;
            }
            break;

        case PAN_PARAM_U_USER_PARENTAL_CONTROL_LEVEL :
            status = ENGAPIStorageGetVideoGuardControl(&video_guard_control);
            if (status == OK)
            {
                value->uint32 = (uint32_t)(video_guard_control.parentalRating);
            }
            break;

        default :
            break;
    }

/* We need to check for Card status for all other CA params */
    if (status != OK)
    {
        status = ENGAPIVideoguardGetCardStatus(&card_status);

        if ((status == OK) && (card_status == CA_CARD_READY))
        {
            switch (param)
            {
                case PAN_PARAM_S_CASC_ZIPCODE :
                    status = ENGAPIVideoguardGetZipCode((UBYTE *)value->string);
                    if (status == OK && (value->string != NULL))
                    {
                        *((value->string) + MAX_ZIPCODE_STRING_LENGTH) = '\0';
                    }
                    else
                    {
                        status = ERROR;
                    }
                    break;

                case PAN_PARAM_S_CASC_ACTIVATION_STATE :
                    status = VIDEOGUARD_GetCardAuthorisationStatus(&card_authorised);
                    if (status == OK)
                    {
                        status = MapCardAuthorisationStatusToCoreDiagValue(card_authorised, value);
                    }
                    break;

                case PAN_PARAM_S_CASC_CARD_ID :
                    status = ENGAPIDiagnosticsGetCADiagnostics(&ca_diagnostics);
                    if (status == OK && (value->string != NULL))
                    {
                        /* To concatinate cardID and cardIDCheckdigit */
                        snprintf((char *) card_id,PARAM_MAX_LENGTH,"%lu",ca_diagnostics.cardID);
                        snprintf((char *) check_digit,PARAM_MAX_LENGTH,"%u",ca_diagnostics.cardIDCheckdigit);

#ifdef PANORAMA_ADD_CHECKDIGIT /* only if Check Digit required */
                        strcat((char *) card_id,(char *) check_digit);
#endif
                        strncpy(value->string, (char *)card_id, PARAM_MAX_LENGTH);
                    }
                    else
                    {
                        status = ERROR;
                    }
                    break;

                case PAN_PARAM_S_CASC_PAIRING_STATUS :
                    status = ENGAPIVideoguardGetSmartCardPairedStatus(&is_paired);
                    if (status == OK)
                    {
                        status = MapSmartCardPairedStatusToCoreDiagValue(is_paired, value);
                    }
                    break;

                case PAN_PARAM_S_CASC_CAS_ID :
                    status = ENGAPIVideoguardGetCASystemId(&ca_system_id);
                    if (status == OK && (value->string != NULL))
                    {
                        snprintf(value->string, PARAM_MAX_LENGTH, "%d", ca_system_id);
                    }
                    else
                    {
                        status = ERROR;
                    }
                    break;

                default :
                    status = ERROR;
                    break;
            }
        }
        else
        {
            status = ERROR;
        }
    }

    return status;
}

static STATUS MapStandbyStatusToCoreDiagValue(_in_ OPERATING_MODES stb_mode, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = ERROR;
    EPGE_DBG(("MapStandbyStatusToCoreDiagValue : stb_mode : [%d]", stb_mode));

    if (value->string != NULL)
    {
        switch (stb_mode)
        {
            case NORMAL_MODE :
                strncpy(value->string, "Active", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case STANDBY_MODE :
                strncpy(value->string, "Standby", PARAM_MAX_LENGTH);
                status = OK;
                break;
            default :
                break;
        }
    }

    EPGE_DBG(("MapStandbyStatusToCoreDiagValue : status : [%d]", status));
    return status;
}

static STATUS MapMuteStatusToCoreDiagValue(_in_ BOOLEAN mute, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = OK;
    EPGE_DBG(("MapMuteStatusToCoreDiagValue : mute : [%d]", mute));
    switch (mute)
    {
        case TRUE :
            strncpy(value->string, "Off", PARAM_MAX_LENGTH);
            break;
        case FALSE :
            strncpy(value->string, "On", PARAM_MAX_LENGTH);
            break;
        default :
            status = ERROR;
            break;
    }
    EPGE_DBG(("MapMuteStatusToCoreDiagValue : status : [%d]", status));
    return status;
}

static STATUS MapSPDIFMuteStatusToCoreDiagValue(_in_ BOOLEAN mute, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = OK;
    EPGE_DBG(("MapSPDIFMuteStatusToCoreDiagValue : mute : [%d]", mute));
    switch (mute)
    {
        case TRUE :
            strncpy(value->string, "Off", PARAM_MAX_LENGTH);
            break;
        case FALSE :
            strncpy(value->string, "On", PARAM_MAX_LENGTH);
            break;
        default :
            status = ERROR;
            break;
    }
    EPGE_DBG(("MapSPDIFMuteStatusToCoreDiagValue : status : [%d]", status));
    return status;
}

static STATUS MapAspectRatioToCoreDiagValue(_in_ TV_ASPECT_RATIOS aspect_ratio, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = ERROR;

    EPGE_DBG(("MapAspectRatioToCoreDiagValue : aspect_ratio : [%d]", aspect_ratio));

    if (value->string != NULL)
    {
        switch (aspect_ratio)
        {
            case TV_4_3 :
                strncpy(value->string, "4:3", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case TV_16_9 :
                strncpy(value->string, "16:9", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case TV_ALL_RATIOS :
                strncpy(value->string, "All", PARAM_MAX_LENGTH);
                status = OK;
                break;
            default :
                break;
        }
    }

    EPGE_DBG(("MapAspectRatioToCoreDiagValue : status : [%d]", status));
    return status;
}

static STATUS MapScartVideoFormatToCoreDaig(_in_ SCART_VIDEO_FORMATS video_format, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value)
{
    STATUS status = ERROR;

    EPGE_DBG(("MapScartVideoFormatToCoreDaig : video_format : [%d]", video_format));

    if (value->string != NULL)
    {
        switch (video_format)
        {
            case V_COMPOSITE_AND_RGB :
                strncpy(value->string, "RGB", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case V_COMPOSITE_ONLY :
                strncpy(value->string, "CVBS", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case V_COMPOSITE_AND_Y_C :
            case V_Y_C :
                strncpy(value->string, "S-VHS", PARAM_MAX_LENGTH);
                status = OK;
                break;
            default :
                break;
        }
    }

    EPGE_DBG(("MapScartVideoFormatToCoreDaig : status : [%d]", status));
    return status;
}

static STATUS MapDisplayFormatToCoreDiagValue(_in_ DISPLAY_FORMAT display_format, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value)
{
    STATUS status = ERROR;

    EPGE_DBG(("MapDisplayFormatToCoreDiagValue : display_format : [%d]", display_format));

    if (value->string != NULL)
    {
        switch (display_format)
        {
            case DF_LETTER_BOX :
                strncpy(value->string, "Letter Box", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case DF_PILLAR_BOX :
                strncpy(value->string, "Pillar Box", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case DF_FIT_TO_SCREEN :
                strncpy(value->string, "Fit To Screen", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case DF_CENTER_CUT_12_5_PERCENT :
                strncpy(value->string, "Center Cut", PARAM_MAX_LENGTH);
                status = OK;
                break;
            default :
                break;
        }
    }

    EPGE_DBG(("MapDisplayFormatToCoreDiagValue : status : [%d]", status));
    return status;
}

static STATUS MapResolutionToCoreDiagValue(_in_ VIDEO_MODE video_mode, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value)
{
    STATUS status = OK;

    EPGE_DBG(("MapResolutionToCoreDiagValue : resolution : [%d],  refresh_rate : [%d] ", video_mode.resolution, video_mode.refresh_rate));

    if (value->string != NULL)
    {
        switch (video_mode.resolution)
        {
            case DR_PASS_THROUGH :
                strncpy(value->string, "Auto", PARAM_MAX_LENGTH);
                break;
            case DR_720X576I :
                strncpy(value->string, "576i", PARAM_MAX_LENGTH);
                break;
            case DR_720X576P :
                strncpy(value->string, "576p", PARAM_MAX_LENGTH);
                break;
            case DR_1280X720P :
                strncpy(value->string, "720p", PARAM_MAX_LENGTH);
                break;
            case DR_1920X1080I :
                strncpy(value->string, "1080i", PARAM_MAX_LENGTH);
                break;
	     case DR_1920X1080P :
                strncpy(value->string, "1080p", PARAM_MAX_LENGTH);
                break;
            case DR_3840X2160P :
                strncpy(value->string, "2160p", PARAM_MAX_LENGTH);
                switch (video_mode.refresh_rate)
                {
                    case RF_25HZ:
                        strcat(value->string, " 25Hz");
                        break;
                    case RF_50HZ:
                        strcat(value->string, " 50Hz");
                        break;
                    default : // Not supported
                        break;
                }
                break;
            default :
                status = ERROR;
                break;
        }
    }
    EPGE_DBG(("MapResolutionToCoreDiagValue : status : [%d]", status));
    return status;
}

STATUS MapPin8LevelToCoreDiagValue(_in_ SCART_PIN8_LEVELS scart_pin8_level, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value)
{
    STATUS status = ERROR;

    EPGE_DBG(("MapPin8LevelToCoreDiagValue : scart_pin8_level : [%d]", scart_pin8_level));

    if (value->string != NULL)
    {
        switch (scart_pin8_level)
        {
            case PIN_8_INACTIVE :
                strncpy(value->string, "Off", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case ASPECT_RATIO_4_3 :
                strncpy(value->string, "On", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case ASPECT_RATIO_16_9 :
                strncpy(value->string, "On", PARAM_MAX_LENGTH);
                status = OK;
                break;
            default :
                break;
        }
    }

    EPGE_DBG(("MapPin8LevelToCoreDiagValue : status : [%d]", status));
    return status;
}

static STATUS MapAutoTuneOptionToCoreDiagValue(_in_ AUTO_TUNE_OPTION option, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = ERROR;

    EPGE_DBG(("MapAutoTuneOptionToCoreDiagValue : option : [%d]", option));

    if (value->string != NULL)
    {
        switch (option)
        {
            case REMIND :
                value->boolean = false;
                status = OK;
                break;
            case AUTO_TUNE :
            case WAKEUP :
                value->boolean = true;
                status = OK;
                break;
            default :
                break;
        }
    }

    return status;
}

static STATUS MapCardAuthorisationStatusToCoreDiagValue(_in_ UBYTE authorised, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value)
{
    STATUS status = ERROR;

    EPGE_DBG(("MapCardAuthorisationStatusToCoreDiagValue : authorised : [%d]", authorised));

    if (value->string != NULL)
    {
        if (authorised == CARD_AUTHORIZED)
        {
            strncpy(value->string, "Authorised", PARAM_MAX_LENGTH);
            status = OK;
        }
        else
        {
            strncpy(value->string, "Unauthorised", PARAM_MAX_LENGTH);
            status = OK;
        }
    }

    return status;
}

static STATUS MapSmartCardPairedStatusToCoreDiagValue(_in_ BOOLEAN is_paired, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value)
{
    STATUS status = ERROR;

    EPGE_DBG(("MapSmartCardPairedStatusToCoreDiagValue : is_paired : [%d]", is_paired));

    if(value->string != NULL)
    {
        switch (is_paired)
        {
            case TRUE :
                strncpy(value->string, "Paired", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case FALSE :
                strncpy(value->string, "Unpaired", PARAM_MAX_LENGTH);
                status = OK;
                break;
            default :
                break;
        }
    }

    return status;
}

#ifdef FEATURE_AUTO_STANDBY
static STATUS MapAutoStandbyStatusToCoreDiagValue(_in_ UBYTE mode, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value)
{
    STATUS status = ERROR;

    EPGE_DBG(("MapAutoStandbyStatusToCoreDiagValue : mode : [%d]", mode));

    if (value->string != NULL)
    {
        switch (mode)
        {
            case 0 :
                strncpy(value->string, "Off", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case 1 :
                strncpy(value->string, "On", PARAM_MAX_LENGTH);
                status = OK;
                break;
            default :
                break;
        }
    }

    return status;
}
#endif /* FEATURE_AUTO_STANDBY */

static STATUS MapRCUStatusToCoreDiagValue(_in_ UBYTE ir_unit, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE *value)
{
    STATUS status = ERROR;

    EPGE_DBG(("MapRCUStatusToCoreDiagValue : ir_unit : [%d]", ir_unit));

    if (value->string != NULL)
    {
        switch (ir_unit)
        {
            case 1 :
                strncpy(value->string, "XMP", PARAM_MAX_LENGTH);
                status = OK;
                break;
            case 2 :
                strncpy(value->string, "NEC", PARAM_MAX_LENGTH);
                status = OK;
                break;
            default :
                break;
        }
    }

    return status;
}

static STATUS MapCoreDiagScartFormatToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ ULONG *format)
{
    STATUS status = OK;

    EPGE_DBG(("MapCoreDiagScartFormatToEngine : *value : [%s]", value->string));

    if (value->string != NULL)
    {
        if (strcmp(value->string, "RGB") == 0)
        {
            *format = V_COMPOSITE_AND_RGB;
        }
        else if (strcmp(value->string, "CVBS") == 0)
        {
            *format = V_COMPOSITE_ONLY;
        }
        else if (strcmp(value->string, "S-VHS") == 0)
        {
            *format = V_Y_C;
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("MapCoreDiagScartFormatToEngine : status : [%d]", status));
    return status;
}

static STATUS MapCoreDiagDiskManagementModeValueToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ ULONG *mode)
{
    STATUS status = OK;

    EPGE_DBG(("MapCoreDiagDiskManagementModeValueToEngine : *value : [%s]", value->string));

    if (value->string != NULL)
    {
        if (strcmp(value->string, "AUTOMATIC") == 0)
        {
            *mode = E_XDEL_MODE_AUTO;
        }
        else if (strcmp(value->string, "WARNING") == 0)
        {
            *mode = E_XDEL_MODE_WARN;
        }
        else if (strcmp(value->string, "MANUAL") == 0)
        {
            *mode = E_XDEL_MODE_MANUAL;
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("MapCoreDiagDiskManagementModeValueToEngine : status : [%d]", status));
    return status;
}

static STATUS MapCoreDiagBooleanValueToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ BOOLEAN *enable)
{
    STATUS status = OK;

    EPGE_DBG(("MapCoreDiagBooleanValueToEngine : *value : [%s]", value->string));

    if (value->string != NULL)
    {
        if (strcmp(value->string, "On") == 0)
        {
            *enable = TRUE;
        }
        else if (strcmp(value->string, "Off") == 0)
        {
            *enable = FALSE;
        }
        else if (strcmp(value->string, "Enable") == 0)
        {
            *enable = TRUE;
        }
        else if (strcmp(value->string, "Disable") == 0)
        {
            *enable = FALSE;
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("MapCoreDiagBooleanValueToEngine : status : [%d]", status));
    return status;
}

static STATUS MapCoreDiagAspectRatioValueToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ ULONG *aspect_ratio)
{
    STATUS status = OK;

    EPGE_DBG(("MapCoreDiagAspectRatioValueToEngine : *value : [%s]", value->string));

    if (value->string != NULL)
    {
        if (strcmp(value->string, "4:3") == 0)
        {
            *aspect_ratio = TV_4_3;
        }
        else if (strcmp(value->string, "16:9") == 0)
        {
            *aspect_ratio = TV_16_9;
        }
        else if (strcmp(value->string, "All") == 0)
        {
            *aspect_ratio = TV_ALL_RATIOS;
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("MapCoreDiagAspectRatioValueToEngine : status : [%d]", status));
    return status;
}

static STATUS MapCoreDiagDisplayFormatTypeToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ ULONG *format)
{
    STATUS status = OK;

    EPGE_DBG(("MapCoreDiagDisplayFormatTypeToEngine : *value : [%s]", value->string));

    if (value->string != NULL)
    {
        if (strcmp(value->string, "Letter Box") == 0)
        {
            *format = DISPLAY_FORMAT_LETTER_BOX;
        }
        else if (strcmp(value->string, "Pillar Box") == 0)
        {
            *format = DISPLAY_FORMAT_PILLAR_BOX;
        }
        else if (strcmp(value->string, "Fit To Screen") == 0)
        {
            *format = DISPLAY_FORMAT_FIT_TO_SCREEN;
        }
        else if (strcmp(value->string, "Center Cut") == 0)
        {
            *format = DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT;
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("MapCoreDiagDisplayFormatTypeToEngine : status : [%d]", status));
    return status;
}

static STATUS MapCoreDiagDisplayResolutionTypeToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ VIDEO_MODE *video_mode)
{
    STATUS status = OK;

    EPGE_DBG(("MapCoreDiagDisplayResolutionTypeToEngine : *value : [%s]", value->string));

    if ((value->string != NULL) && (video_mode != NULL))
    {
        video_mode->resolution = DR_PASS_THROUGH;
        video_mode->refresh_rate = RF_AUTO;

        if (strcmp(value->string, "576i") == 0)
        {
            video_mode->resolution = DR_720X576I;
        }
        else if (strcmp(value->string, "576p") == 0)
        {
            video_mode->resolution = DR_720X576P;
        }
        else if (strcmp(value->string, "720p") == 0)
        {
            video_mode->resolution = DR_1280X720P;
        }
        else if (strcmp(value->string, "1080i") == 0)
        {
            video_mode->resolution = DR_1920X1080I;
        }
        else if (strcmp(value->string, "1080p") == 0)
        {
            video_mode->resolution = DR_1920X1080P;
        }
        else if (strcmp(value->string, "2160p") == 0)
        {
            video_mode->resolution = DR_3840X2160P;
        }
        else if (strcmp(value->string, "2160p 25Hz") == 0)
        {
            video_mode->resolution = DR_3840X2160P;
            video_mode->refresh_rate = RF_25HZ;
        }
        else if (strcmp(value->string, "2160p 50Hz") == 0)
        {
            video_mode->resolution = DR_3840X2160P;
            video_mode->refresh_rate = RF_50HZ;
        }
        else if (strcmp(value->string, "Auto") == 0)
        {
            video_mode->resolution = DR_PASS_THROUGH;
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("MapCoreDiagDisplayResolutionTypeToEngine : status : [%d]", status));
    return status;
}

static STATUS MapCoreDiagStandbyValueToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE *value, _out_ BOOLEAN *enable)
{
    STATUS status = OK;

    EPGE_DBG(("MapCoreDiagStandbyValueToEngine : *value : [%s]", value->string));

    if (value->string != NULL)
    {
        if (strcmp(value->string, "Active") == 0)
        {
            *enable = FALSE;
        }
        else if (strcmp(value->string, "Standby") == 0)
        {
            *enable = TRUE;
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("MapCoreDiagStandbyValueToEngine : status : [%d]", status));
    return status;
}

static STATUS MapCoreDiagReminderAutoTuneValueToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE* value, _out_ ULONG* auto_tune_option)
{
    STATUS status = OK;

    EPGE_DBG(("MapCoreDiagReminderAutoTuneValueToEngine : *value : [%d]", value->boolean));


        if (value->boolean == false)
        {
            *auto_tune_option = REMIND;
        }
        else
        {
            *auto_tune_option = AUTO_TUNE;
        }

    EPGE_DBG(("MapCoreDiagReminderAutoTuneValueToEngine : status : [%d]", status));
    return status;
}

static STATUS MapCoreDiagHDMIDigitalOutputFormatTypeToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE* value, _out_ ULONG* format)
{
    STATUS status = OK;

    EPGE_DBG(("MapCoreDiagHDMIDigitalOutputFormatTypeToEngine : *value : [%s]", value->string));

    if (value->string != NULL)
    {
        if (strcmp(value->string, "PCM") == 0)
        {
            *format = (AUDIO_DEVICE_OUTPUT_MODE_MASK | DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF);
        }
        else if (strcmp(value->string, "AC3") == 0)
        {
            *format = (AUDIO_DEVICE_OUTPUT_MODE_MASK | DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF);
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("MapCoreDiagHDMIDigitalOutputFormatTypeToEngine : status : [%d]", status));
    return status;
}
static STATUS MapCoreDiagSPDIFOutputFormatTypeToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE* value, _out_ ULONG* format)
{
    STATUS status = OK;


    if (value->string != NULL)
    {
        EPGE_DBG(("MapCoreDiagSPDIFOutputFormatTypeToEngine : *value : [%s]", value->string));
        if (strcmp(value->string, "PCM") == 0)
        {
            *format = (AUDIO_DEVICE_OUTPUT_MODE_MASK | DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF);
        }
        else if (strcmp(value->string, "AC3") == 0)
        {
            *format = (AUDIO_DEVICE_OUTPUT_MODE_MASK | DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF);
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("MapCoreDiagSPDIFOutputFormatTypeToEngine : status : [%d]", status));
    return status;
}


static STATUS MapCoreDiagRCUStatusToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE* value, _out_ ULONG* rcu_status)
{
    STATUS status = OK;


    if (value->string != NULL)
    {
        EPGE_DBG(("MapCoreDiagRCUStatusToEngine : *value : [%s]", value->string));
        if (strcmp(value->string, "XMP") == 0)
        {
            *rcu_status = 1;
        }
        else if (strcmp(value->string, "NEC") == 0)
        {
            *rcu_status = 2;
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("MapCoreDiagRCUStatusToEngine : status : [%d]", status));
    return status;
}

static STATUS MapCorePDLStartModeToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE* value, _out_ ULONG* mode)
{
    STATUS status = OK;


    if (value->string != NULL)
    {
        EPGE_DBG(("MapCorePDLStartModeToEngine : *value : [%s]", value->string));
        if (strcmp(value->string, "Wait") == 0)
        {
            *mode = 0;
        }
        else if (strcmp(value->string, "Auto") == 0)
        {
            *mode = 1;
        }
        else if (strcmp(value->string, "Remind") == 0)
        {
            *mode = 2;
        }
        else if (strcmp(value->string, "Invalid") == 0)
        {
            *mode = 3;
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("MapCorePDLStartModeToEngine : status : [%d]", status));
    return status;
}
static STATUS MapCoreDiagSubtitleActivationStatusToEngine(_in_ const COREDIAG_API_ABSTRACT_DATA_STORAGE* value, _out_ BOOLEAN* enable)
{
    STATUS status = OK;

    EPGE_DBG(("MapCoreDiagSubtitleActivationStatusToEngine : *value : [%d]", value->boolean));

    switch (value->boolean)
    {
        case true :
            *enable = TRUE;
            break;

        case false :
            *enable = FALSE;
            break;

        default :
            status = ERROR;
            break;
    }

    EPGE_DBG(("MapCoreDiagSubtitleActivationStatusToEngine : status : [%d]", status));
    return status;

}

static void ConvertSTBIDByteArrayToString(_in_ CA_STB_IDENTITY ca_stb_identity,
                                                        _out_ UBYTE *stb_id_string)
{
    USHORT loop_index = 0;

    while (loop_index < ca_stb_identity.numOfDigits)
    {
        stb_id_string[loop_index] = ((ca_stb_identity.CA_STB_ID[(loop_index / 2)] & 0xF0) >> 4 )+ '0';
        loop_index++;
        if (loop_index == ca_stb_identity.numOfDigits)
        {
            break;
        }

        stb_id_string[loop_index] = (ca_stb_identity.CA_STB_ID[(loop_index/2)] & 0x0F) + '0';
        loop_index++;
        if (loop_index == ca_stb_identity.numOfDigits)
        {
            break;
        }
    }

    stb_id_string[loop_index] = '\0';
}

static void GetSerialNumberUsingLuhnAlgorithm(_in_ ULONG serial_number, _out_ UBYTE *stb_serial_number)
{
    USHORT sum = 0;
    ULONG  temp_serial_number = 0;
    USHORT check_digit = 0;
    USHORT current_digit = 0;
    UBYTE temp_str[PARAM_MAX_LENGTH] ={0};
    UBYTE multiplier = MULTIPLIER_TWO;

    for(temp_serial_number = serial_number;temp_serial_number >0;temp_serial_number /= BASE_TEN)
    {
        current_digit =temp_serial_number % BASE_TEN;
        current_digit *= multiplier;
        if (current_digit < BASE_TEN)
        {
        sum += current_digit;
        }
        else
        {
        sum += (current_digit % BASE_TEN) + MULTIPLIER_ONE;
        }
        multiplier = (multiplier == MULTIPLIER_ONE) ? MULTIPLIER_TWO: MULTIPLIER_ONE;
    }

    check_digit =(BASE_TEN - (sum %BASE_TEN))%BASE_TEN;
    snprintf((char *) stb_serial_number, PARAM_MAX_LENGTH, "%lu", serial_number);
    snprintf((char *) temp_str, PARAM_MAX_LENGTH, "%u", check_digit);
    strcat((char *) stb_serial_number, (char *)  temp_str);

}

static STATUS MapPdlPlayStartModeValue(_in_ UBYTE epg_buffer, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = OK;
    EPGE_DBG(("MapPdlPlayStartModeValue : epg_buffer : [%d]", epg_buffer));
    switch (epg_buffer)
    {
        case 1 :    /*Value set by EPG is '1' if PDL start mode is 'Wait'*/
            strncpy(value->string, "Wait", PARAM_MAX_LENGTH);
            break;
        case 2 :    /*Value set by EPG is '2' if PDL start mode is 'Auto'*/
            strncpy(value->string, "Auto", PARAM_MAX_LENGTH);
            break;
        case 3 :    /*Value set by EPG is '3' if PDL start mode is 'Remind'*/
            strncpy(value->string, "Remind", PARAM_MAX_LENGTH);
            break;
        default :
            strncpy(value->string, "Invalid", PARAM_MAX_LENGTH);
            status = ERROR;
            break;
    }
    EPGE_DBG(("MapPdlPlayStartModeValue : status : [%d], epg_buffer: %d, value->string: %s", status,epg_buffer, value->string));
    return status;
}


static STATUS GetPdlPlayStartMode(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = OK;
    UBYTE epg_buffer[EPGE_NV_MAX_EPG_BUFFER_SIZE];
    USHORT start_index=4; /*  Note: This value is obtained from default configuration in EPG..  Pls check PersistentStoreManager()::setEPGBuffer  */
    USHORT length = 1;  /* Note:  This value is obtained from default configuration in EPG..  Pls check PersistentStoreManager()::setEPGBuffer  */

    switch (param)
    {
        case PAN_PARAM_S_USER_PDL_PLAY_START_MODE :

	     if (OK == ENGAPIStorageGetEpgBuffer(epg_buffer,start_index, length))
            {
                status = MapPdlPlayStartModeValue(epg_buffer[0], value);
            }
            break;

        default :
	     status = ERROR;
	     EPGE_DBG(("Param 0x%x not supported.. ", param, status));
            break;
    }

    EPGE_DBG(("param : 0x%x, status: 0x%x (%d)", param,status,status));

    return status;
}

static STATUS GetGuardXTVControlValue(_in_ COREDIAG_API_PARAM param, _out_ COREDIAG_API_ABSTRACT_DATA_STORAGE* value)
{
    STATUS status = ERROR;
    XSTATUS xstatus     =   XSTATUS_ERROR;
    XLONG    lTempBuf    =   0;

    switch (param)
    {
        case PAN_PARAM_U_PVR_SETTINGS_RECORD_SGT  :
	     xstatus = XTVCONTROL_GetRecordGuardTime(START_EXTENSION,(XLONG*)&lTempBuf);
            break;

        case PAN_PARAM_U_PVR_SETTINGS_RECORD_EGT  :
	     xstatus = XTVCONTROL_GetRecordGuardTime(END_EXTENSION,(XLONG*)&lTempBuf);
            break;

        case PAN_PARAM_U_PVR_SETTINGS_RB_DEPTH  :
	     xstatus = XTVCONTROL_GetReviewBufferDuration((XLONG*)&lTempBuf);
            break;

        default :
	     EPGE_DBG(("Param 0x%x not supported.. ", param));
            break;
    }

    if (XSTATUS_OK == xstatus)
    {
        value->uint32= (uint32_t) lTempBuf;
        status = OK;
    }

    EPGE_DBG(("param : 0x%x, value: %lu, status: 0x%x (%d)", param, value->uint32,status,status));
    return status;
}

#ifdef FEATURE_PANORAMA_ENABLE_SOFT_LAUNCH
STATUS REMOTEDIAG_HandlePanoramaSoftLaunch(_in_ FEATURE_ID feature_id)
{
    NDS_TIME nds_time = {0};
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    RNC_UTIL_HANDLE_SOFT_LAUNCH opt = RNC_UTIL_HANDLE_SOFT_LAUNCH_INVALID;
    BOOLEAN is_authorized = FALSE;
    STATUS status = ERROR;
    UBYTE card_status = CA_CARD_FAILURE;

    /* pre-condition: Check whether the time is available and also card should be ready*/
    ENGAPIVideoguardGetCardStatus(&card_status);

    status = APIGetLocalNdsCurrentTime(&nds_time);

    if ((status == OK) &&
            (CA_CARD_READY == card_status))
    {
        is_authorized = SYSTEM_IsFeatureAuthorized(feature_id);

        if (TRUE == is_authorized)
        {
            opt = RNC_UTIL_HANDLE_SOFT_LAUNCH_ENABLE;
        }
        else
        {
            opt = RNC_UTIL_HANDLE_SOFT_LAUNCH_DISABLE;
        }

        sys_status = RNC_UTILS_HandleSoftLaunch(opt);

        if(sys_status == SYSTEM_STATUS_OK)
        {
            status = OK;
        }
    }

    EPGE_DBG(("REMOTEDIAG_HandlePanoramaSoftLaunch feature_id[%d] is_authorized[%d] opt[%d] sys_status[0x%X] card_status[0x%X] status[0x%X]", 
                feature_id, is_authorized, opt,sys_status, card_status, status));

    return status;
}
#endif /* FEATURE_PANORAMA_ENABLE_SOFT_LAUNCH */

#endif /* FEATURE_REMOTEDIAG_PANORAMA */


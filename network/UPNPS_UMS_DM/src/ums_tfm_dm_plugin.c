/*****************************************************************************
*  Copyright (c) 2013  : CISCO Video Technologies Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Content Streaming And Transcoding
*  Task/Module Name       : UMS Data Manager, Transform Plugin
*  File Name              : ums_tfm_dm_plugin.c
*  Author                 : Suresh Gani
*  Originated             :
*
*  Description            : This source file contains Transform Plugin
                            module implementation, init/term routins
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "type.h"
#include "ucos.h"

#include "systemtime.h"

#include "apitype.h"
#include "apievent.h"
#include "api_upnp.h"
#include "apixdbg.h"

#include "coredbg.h"
#include "enqutils.h"
#include "descutils.h"
#include "coretask.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "upnp_mgr.h"
#include "ums_dm_mw_if.h"

#include "pcdbif_ext.h"
#include "pcdbif.h"

#include "ums_cds.h"
#include "ums_tfm.h"
#include "ums_dm.h"

#include "ums_dm_init_handler.h"
#include "ums_tfm_dm_plugin_cbs.h"
#include "ums_tfm_dm_if.h"
#include "ums_tfm_dm_plugin.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/* Action ID(2 Bytes ) + Desc Length(2 Bytes) + Private Data(4 Bytes) + Program_id(4) + profile_id(4) + res(1)*/
#define TFM_START_TRANSFORM_DESC_SIZE   (2u + 2u + 4u + 4u + 4u + 1u)

/* Action ID(2 Bytes) + Desc Lenght(2 Bytes) + Private Data(4 Bytes) + Transform/Program ID(4 Bytes) */
#define TFM_CANCEL_TRANSFORM_DESC_SIZE  (2u + 2u + 4u + 4u)

/* Action ID(2 Bytes) + Desc Lenght(2 Bytes) + Private Data(4 Bytes) + Transform/Program ID(4 Bytes) */
#define TFM_GET_TRANSCODE_POSITION_DESC_SIZE  (2u + 2u + 4u + 4u)

/* Action ID(2 Bytes) + Desc Lenght(2 Bytes) + Private Data(4 Bytes) + Transform/Program ID(4 Bytes) + queue position(4 Bytes) */
#define TFM_SET_TRANSCODE_POSITION_DESC_SIZE  (2u + 2u + 4u + 4u + 4u)

/* Action ID Size */
#define TFM_ACTION_ID_SIZE         (2u)

/* Action Desc Length Size */
#define TFM_ACTION_DESC_LEN_SIZE   (2u)

/* initialization status of the tfm plugin */
static bool f_tfm_plugin_initialised = false;

/* CDS Transform feature version */
#define CDS_TFM_FEATURE_VERSION     (1)

/* pointer validation */
#define IS_VALID_POINTER(pointer)   (NULL != pointer)

/* The parameters supported and exposed for Transcoding feature */
const char *f_param_HorizontalSize = "HorizontalSize";
const char *f_param_VerticalSize = "VerticalSize";
const char *f_param_OutputVideoMimeExtendedType = "OutputVideoMimeExtendedType";
const char *f_param_OutputMimeExtendedType = "OutputMimeExtendedType";
const char *f_param_OutputAudioMimeExtendedType = "OutputAudioMimeExtendedType";
const char *f_param_Aspectratio = "AspectRatio";
const char *f_param_VideoFrameRate = "VideoFrameRate";
const char *f_param_bitRateEncoding = "BitrateEncoding";
const char *f_param_TargetBitrate = "TargetBitrate";
const char *f_param_MinBitrate = "MinBitrate";
const char *f_param_MaxBitrate = "MaxBitrate";

#define MAX_SIZE_OF_OUTPUT_VIDEO_MIME_TYPE_STRING   (40)
#define MAX_SIZE_OF_OUTPUT_AUDIO_MIME_TYPE_STRING   (12)
#define MAX_SIZE_OF_OUTPUT_MIME_TYPE_STRING         (24)
#define MAX_SIZE_OF_BIT_RATE_ENC_TYPE_STRING        (4)

/* Reviewer: will change this once core exposes the same param */
#define NOT_USED_ASPECT_RATIO   (16)

/* Number of Transform params used for Transcoding */
#define UMS_TFM_DM_NO_OF_VALUE_LIST_PARAMS      (11u) /* Transcoding uses only 3 params */

#define UMS_TFM_DM_PARAM_VALUE_SIZE             (10u)
#define UMS_TFM_DM_NO_OF_ALLOWED_VALUES         (1u) /* read form config */

/* initialisation routines */
void InitListHandles(void);
static STATUS UMS_TFM_DM_UMS_Init(void);
static STATUS UMS_TFM_DM_UMS_Term(void);
static STATUS UMS_TFM_DM_PLUGIN_PCDB_Init(void);
static STATUS UMS_TFM_DM_PLUGIN_PCDB_Term(void);
static STATUS UMS_TFM_DM_PLUGIN_Err_Text_Init(void);
static STATUS UMS_TFM_DM_ReadTransformsParameters(void);
static XSTATUS UMS_TFM_DM_PLUGIN_PCDBDbStatusHandler(PCDB_DB_STATUS db_status);

/* Register Transform Feature */
STATUS UMS_TFM_DM_RegisterFeature(void);

/* static function prototypes */
static UMS_TFM_DM_STATUS GetTransformName(UMS_String *name);
static UMS_TFM_DM_STATUS GetTransformFriendlyName(UMS_String *frndname);
static UMS_TFM_DM_STATUS FillULongValueParam(const char *param_name, ULONG value,
                                        const char *unit,struct UMS_TFM_ValueListParam *value_list);
static UMS_TFM_DM_STATUS FillStringValueParam(const char *param_name, const char *value,
                                        const char *unit, struct UMS_TFM_ValueListParam *value_list);

static UMS_TFM_DM_STATUS FillValueListParams(UMS_DM_TRANSCODER_PROFILE *cfg_profile,
                                                struct UMS_TFM_ValueListParam **value_list,
                                                uint32_t *list_param,
                                                uint32_t *range_param);
static UMS_TFM_DM_STATUS PopulateTransformsDetails(UMS_DM_TRANSCODER_PROFILE *profile,
                                                            struct UMS_TFM_Transfm *transform);
void UMS_TFM_DM_TransformsParametersFree(void *request_data);

/* global transform data structure */
static struct UMS_TFM_TransformList *f_tfms_list = NULL;

#ifdef TFM_UNIT_TESTING
STATUS PostStartTransformActionReply(void *p);
STATUS PostCancelTransformActionReply(void *params);
static void PrintDesc(void *payload, UBYTE payload_size);
#endif

/* Global list handler to control SYNC and GO feature enable/diable */
struct UMS_TFM_Callbacks  g_transform_cbs;
/* CISCO Vendor defined error code if any */
static UMS_TFM_DM_ERROR_INFO f_tfm_error_list [] =
{
    {UPNP_ERROR_TRANSCODE_INVALID_REQUEST,          "Invalid Request"},
    {UPNP_ERROR_MAX_BOOKING_LIMIT_REACHED,          "Bookings Limit Reached"},
    {UPNP_ERROR_TRANSCODE_QUEUE_FULL,               "Transcode Queue Is Full"},
    {UPNP_ERROR_TRANSCODE_FEATURE_NOT_SUPPORTED,    "Feature Not Supported"},
    {UPNP_ERROR_CANNOT_PROCESS_THE_REQUEST,         "Cannot Procees Request"},
    {UPNP_ERROR_NO_SUCH_TFM_RESOURCE,               "No such resource"},
    {UPNP_ERROR_NO_SUCH_TRANSFORM_TASK,             "No Transform Task"},
    {UPNP_ERROR_INVALID_TRANSFORM_TASK,             "Invalid Transform Task"},
    {UPNP_ERROR_TRANSFORM_TASK_ACTIVE,              "Transform Task Active"},
    {UPNP_ERROR_TOO_MANY_TRANSOFRMS,                "Transform Queue Full"},
    {UPNP_ERROR_TOO_MANY_TRANSOFRM_TASKS,           "Max Transcode booking Reached"},
    {UPNP_ERROR_TIME_NOT_AVAILABLE,                 "Time Not Available"},
    {UPNP_ERROR_AWAITING_SOURCE_COMPLETION,         "Awaiting Source Completion"}
};

/* global master variable holds data throughout plugin lifetime */
UMS_TFM_DM_PLUGIN_MASTER g_tfm_plugin_master =
{
    /* search semaphore */
    NULL,
    /* PCDB Client */
    {
        PCDB_INVALID_CLIENT_HANDLE,/* PCDB Client Handle */
        {
            UMS_TFM_DM_PLUGIN_PCDB_CLIENT_NAME,
            UMS_TFM_DM_PLUGIN_MAX_PCDB_SEARCH_SESSIONS,
            1,
            0,
            NULL,
            UMS_TFM_DM_PLUGIN_PCDBSearchStatusCB,
            NULL,
            NULL,
            UMS_TFM_DM_PLUGIN_PCDBDbStatusHandler,
            UMS_TFM_DM_PLUGIN_PCDBNotifyBatchUpdateCB
        }
    },
    /* Monitor Session handle */
    PCDB_INVALID_SESSION_HANDLE,
    /* PCDB Search Info */
    {
        {
            0,
            PCDB_SEARCH_STATUS_UNDEF,
            PCDB_INVALID_SESSION_HANDLE
        }
    },
    /* TFM List Handles */
    {
         {
             PCDB_INVALID_SESSION_HANDLE,
             0,
             0
         }
    }
};

/* initialisation and termination modules */
static UMS_DM_SUB_MODULE f_tfm_sub_modules[] =
{
    {"UMS TFM Init",        UMS_TFM_DM_UMS_Init,            UMS_TFM_DM_UMS_Term},
    {"PCDB Init",           UMS_TFM_DM_PLUGIN_PCDB_Init,    UMS_TFM_DM_PLUGIN_PCDB_Term},
    {"Error Text Init",     UMS_TFM_DM_PLUGIN_Err_Text_Init, NULL}, /* can be deprecated */
    {"Read Transcoder Config Form Tfm Parameters", UMS_TFM_DM_ReadTransformsParameters, NULL}
};

/** @brief Transform action UMS callbacks */
static const struct UMS_TFM_Callbacks f_ums_tfm_dm_cbs =
{
    UMS_TFM_DM_Plugin_GetAllAvailableTransformsCb, /* get_all_avail_transfm */
    UMS_TFM_DM_Plugin_GetAllowedTransformsCb, /* get_allowed_transfms */
    UMS_TFM_DM_Plugin_StartTransformTaskCb, /* start_transfm_task */
    UMS_TFM_DM_Plugin_CancelTransformTaskCb, /* cancel_transfm_task */
    UMS_TFM_DM_Plugin_GetTransformCb, /* get_transfms */
    UMS_TFM_DM_Plugin_GetTransformTaskResultCb, /* get_transfm_task_result */
    UMS_TFM_DM_Plugin_GetCurTransformStListCb, /* get_cur_transfm_st_list */
    UMS_TFM_DM_Plugin_GetTransformStatusCb, /* get_transfm_status */
    UMS_TFM_DM_Plugin_FreeTransformStatusCb, /* free_transfm_status */
    UMS_TFM_DM_Plugin_GetTransfmTaskQueuePositionCb, /* get_transfm_task_position */
    UMS_TFM_DM_Plugin_SetTransfmTaskQueuePositionCb /* set_transfm_task_position */
};
/*******************************************************************************
 *  @func UMS_DM_SetTransformHandlers
 *  @brief Registering function pointers to handle feature enable or disable
 *  @param NONE
 *  @retval NONE
 *******************************************************************************/
STATUS UMS_DM_SetTransformHandlers(ULONG feature,
                                               BOOLEAN enabled)
{
    if(UMS_DM_FEATURE_SYNC_AND_GO == feature &&
       TRUE == enabled)
    {
#ifndef DISABLE_TRANSFORM
/* this is to block the Transcoding related UPNP APIs */
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"Sync and Go Feature callbacks  Enabled"));
        g_transform_cbs.get_all_avail_transfm = UMS_TFM_DM_Plugin_GetAllAvailableTransforms;        /* get_all_avail_transfm */
        g_transform_cbs.get_allowed_transfms = UMS_TFM_DM_Plugin_GetAllowedTransforms;              /* get_allowed_transfms */
        g_transform_cbs.start_transfm_task = UMS_TFM_DM_Plugin_StartTransformTask;                  /* start_transfm_task */
        g_transform_cbs.cancel_transfm_task = UMS_TFM_DM_Plugin_CancelTransformTask;                /* cancel_transfm_task */
        g_transform_cbs.get_transfms = UMS_TFM_DM_Plugin_GetTransform;                              /* get_transfms */
        g_transform_cbs.get_transfm_task_result = UMS_TFM_DM_Plugin_GetTransformTaskResult;         /* get_transfm_task_result */
        g_transform_cbs.get_cur_transfm_st_list = UMS_TFM_DM_Plugin_GetCurTransformStList;          /* get_cur_transfm_st_list */
        g_transform_cbs.get_transfm_status = UMS_TFM_DM_Plugin_GetTransformStatus;                  /* get_transfm_status */
        g_transform_cbs.free_transfm_status = UMS_TFM_DM_Plugin_FreeTransformStatus;                /* free_transfm_status */
        g_transform_cbs.get_transfm_task_position = UMS_TFM_DM_Plugin_GetTransfmTaskQueuePosition;  /* get_transfm_task_position */
        g_transform_cbs.set_transfm_task_position = UMS_TFM_DM_Plugin_SetTransfmTaskQueuePosition;  /* set_transfm_task_position */
    }
    else
    {
#endif /* DISABLE_TRANSFORM */
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"Sync and Go Feature callbacks  Disabled"));
        g_transform_cbs.get_all_avail_transfm = UMS_TFM_DM_Plugin_GetAllAvailableTransformsNullCb;          /* NULL get_all_avail_transfm */
        g_transform_cbs.get_allowed_transfms = UMS_TFM_DM_Plugin_GetAllowedTransformsNullCb;                /*NULL  get_allowed_transfms */
        g_transform_cbs.start_transfm_task = UMS_TFM_DM_Plugin_StartTransformTaskNullCb;                    /* NULL start_transfm_task */
        g_transform_cbs.cancel_transfm_task = UMS_TFM_DM_Plugin_CancelTransformTaskNullCb;                  /* NULL cancel_transfm_task */
        g_transform_cbs.get_transfms = UMS_TFM_DM_Plugin_GetTransformNullCb;                                /* NULL get_transfms */
        g_transform_cbs.get_transfm_task_result = UMS_TFM_DM_Plugin_GetTransformTaskResultNullCb;           /*NULL  get_transfm_task_result */
        g_transform_cbs.get_cur_transfm_st_list = UMS_TFM_DM_Plugin_GetCurTransformStListNullCb;            /* NULL get_cur_transfm_st_list */
        g_transform_cbs.get_transfm_status = UMS_TFM_DM_Plugin_GetTransformStatusNullCb;                    /* NULL get_transfm_status */
        g_transform_cbs.free_transfm_status = UMS_TFM_DM_Plugin_FreeTransformStatusNullCb;                  /* NULL free_transfm_status */
        g_transform_cbs.get_transfm_task_position = UMS_TFM_DM_Plugin_GetTransfmTaskQueuePositionNullCb;    /* NULL get_transfm_task_position */
        g_transform_cbs.set_transfm_task_position = UMS_TFM_DM_Plugin_SetTransfmTaskQueuePositionNullCb;    /* NULL set_transfm_task_position */
    }
    return OK;
}


/*******************************************************************************
 *  @func UMS_TFM_DM_Init
 *  @brief Initialises UMS Transform Plugin sub component
 *  @param NONE
 *  @retval #OK => Results successfully handled
 *          #NOT_OK => Failed to handle the result
 *******************************************************************************/
STATUS UMS_TFM_DM_Init(void)
{
    STATUS status = NOT_OK;

    UMS_TFM_DM_FUNC_ENTRY();

    if(OK != UMS_DM_Init_Handler(f_tfm_sub_modules,ARRAY_SIZE(f_tfm_sub_modules)))
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"UMS_DM_Init_Handler, failed"));
    }
    else
    {
        /* Initialise all list handles */
        InitListHandles();

        status = OK;
        f_tfm_plugin_initialised = true;

        /* Search response Semaphore initialization */
        if (g_tfm_plugin_master.ums_tfm_dm_pcdb_sync_sem == NULL)
        {
            g_tfm_plugin_master.ums_tfm_dm_pcdb_sync_sem = OSSemCreate(0);

            if (g_tfm_plugin_master.ums_tfm_dm_pcdb_sync_sem == NULL)
            {
                status = NOT_OK;
                f_tfm_plugin_initialised = false;
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"OSSemCreate, failed"));
            }
            else
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_DM_Init, Successful"));
            }
        }
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func InitListHandles
 *  @brief Initialises list handles
 *  @param NONE
 *  @retval void
 *******************************************************************************/
void InitListHandles(void)
{
    int indx = 0u;

    /* Free the list handles */
    for (indx = 0u; indx < UMS_TFM_PLUGIN_MAX_NUM_OF_LIST_HANDLES; indx++)
    {
        UMS_TFM_FreeListHandle(&g_tfm_plugin_master.tfms_list_handles[indx]);
    }
}

/*******************************************************************************
 *
 *  Function Name : StartTFMStatusMonitorSession
 *  Description   : Creates and starts a monitor session with
 *                  PCDB which will be active to receive update notifications from PCDB
 *  Parameters    : None
 *
 *
 *
 *  Changes       : None
 *  Returns       : OK - If successful
 *                  NOT_OK - On Failure
 ******************************************************************************/
static STATUS StartTFMStatusMonitorSession(void)
{
    STATUS status = NOT_OK;
    XSTATUS pcdb_stat;
    PCDB_SESSION_DATA session_data;

    UMS_TFM_DM_FUNC_ENTRY();

    if (g_tfm_plugin_master.update_monitor_session_handle == PCDB_INVALID_SESSION_HANDLE)
    {
        session_data.session_type = PCDB_SESSION_TYPE_UPDATE;
        pcdb_stat = PCDB_CreateSessionEx(g_tfm_plugin_master.pcdb_client.handle,
                                         session_data,
                                         &g_tfm_plugin_master.update_monitor_session_handle);

        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                       __FUNCTION__, "update_session_handle = %u",
                       g_tfm_plugin_master.update_monitor_session_handle));

       if (pcdb_stat != XSTATUS_OK)
       {
           UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,
                           "PCDB_CreateSessionEx failed pcdb_stat = %u", pcdb_stat));
       }
       else
       {
           status = OK;
       }
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : StopTFMStatusMonitorSession
 *  Description   : Stops the monitor session created with PCDB to receive
 *                  TransformStatus update notifications
 *  Parameters    : None
 *
 *
 *
 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/
static void StopTFMStatusMonitorSession(void)
{
    if (g_tfm_plugin_master.update_monitor_session_handle != PCDB_INVALID_SESSION_HANDLE)
    {
        (void)PCDB_ReleaseSession(g_tfm_plugin_master.update_monitor_session_handle);
        g_tfm_plugin_master.update_monitor_session_handle  = PCDB_INVALID_SESSION_HANDLE;
    }
    return;
}

/*******************************************************************************
 *  PCDB Callback registered for for DB status notification
 *
 *  param[in] db_status - Status of the DB maintained by PCDB
 *  Returns #XSTATUS_OK - If successful
 *  Returns #XSTATUS_ERROR - If failed
 *
 ******************************************************************************/
static XSTATUS UMS_TFM_DM_PLUGIN_PCDBDbStatusHandler(PCDB_DB_STATUS db_status)
{
    XSTATUS status = XSTATUS_OK;

    UMS_TFM_DM_DBG((CORE_SEVERITY_ENTRY ,INS_FILE_LINE,__FUNCTION__,
                    "entry db_status = 0x%x", db_status));

    switch(db_status)
    {
        case PCDB_DB_STATUS_REBUILDING_DB:
            StopTFMStatusMonitorSession();
            break;
        case PCDB_DB_STATUS_POPULATED_LIVE_DB:
        case PCDB_DB_STATUS_POPULATED_PVR_DB:
            StartTFMStatusMonitorSession();
            break;
        case PCDB_DB_STATUS_POPULATING_LIVE_DB:
        case PCDB_DB_STATUS_POPULATING_PVR_DB:
            status = XSTATUS_OK;
            break;
        case PCDB_DB_STATUS_UNDEF:
        case PCDB_DB_STATUS_LAST_VALUE:
        default:
            status = XSTATUS_ERROR;
            break;
    }
    UMS_TFM_DM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                    __FUNCTION__,
                    "exit status = 0x%x", status));
    return status;
}

/*******************************************************************************
 *  @func UMS_TFM_DM_UMS_Init
 *  @brief Initialises UMS Transform Sub Module
 *  @param NONE
 *  @retval #OK => Successfully Initialised the Module
 *          #NOT_OK => Failed to initialise
 *******************************************************************************/
static STATUS UMS_TFM_DM_UMS_Init(void)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = UMS_TFM_STATUS_FAILED;

    /* UMS routine initialises Transform Interface */
    sys_status = UMS_TFM_Init();

    if(UMS_TFM_STATUS_OK == sys_status)
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_Init, Successful"));

        /* Register Transform Golbal Handler */
        UMS_DM_SetTransformHandlers(UMS_DM_FEATURE_SYNC_AND_GO,UMS_DM_IsFeatureEnabled(UMS_DM_FEATURE_SYNC_AND_GO));

        /* Register Transforms callbacks with UMS */
        sys_status = UMS_TFM_RegisterCallbacks(&f_ums_tfm_dm_cbs);

        if(UMS_TFM_STATUS_OK == sys_status)
        {
            /* Register Feature */
            if(OK == UMS_TFM_DM_RegisterFeature())
            {
                status = OK;
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"TFM Plugin initialization Successful"));
            }
        }
        else
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_RegisterCallbacks failed !"));
        }
    }

    return (status);
}

/*******************************************************************************
 *  @func UMS_TFM_DM_UMS_Term
 *  @brief Terminates UMS Transform Sub Module
 *  @param NONE
 *  @retval #OK => Successfully terminated
 *          #NOT_OK => Failed to terminate the module
 *******************************************************************************/
static STATUS UMS_TFM_DM_UMS_Term(void)
{
    STATUS status = OK;
    SYSTEM_STATUS sys_status = UMS_TFM_STATUS_FAILED;

    sys_status = UMS_TFM_Term();

    if(UMS_TFM_STATUS_OK != sys_status)
    {
        status = NOT_OK;
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_Term failed !"));
    }

    return (status);
}

/*******************************************************************************
 *  @func UMS_TFM_DM_Plugin_Term
 *  @brief Terminates the TFM Plugin
 *  @param None
 *
 *  @retval #OK - If Termination was successful
 *          #NOT_OK - If failed to terminate
 ******************************************************************************/
STATUS UMS_TFM_DM_Term(void)
{
    STATUS status = OK;
    UBYTE indx = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    if(f_tfm_plugin_initialised == true)
    {
        status = UMS_DM_Term_Handler(f_tfm_sub_modules, ARRAY_SIZE(f_tfm_sub_modules));

        /* Free the search session handles */
        for (indx = 0u; indx < UMS_TFM_DM_PLUGIN_MAX_PCDB_SEARCH_SESSIONS; indx++)
        {
            UMS_TFM_FreeSearchSessionHandle(&g_tfm_plugin_master.pcdb_search[indx]);
        }

        /* Free the list handles */
        for (indx = 0u; indx < UMS_TFM_PLUGIN_MAX_NUM_OF_LIST_HANDLES; indx++)
        {
            UMS_TFM_FreeListHandle(&g_tfm_plugin_master.tfms_list_handles[indx]);
        }

        /* Free memory allocated */
        UMS_TFM_DM_TransformsParametersFree((void *)f_tfms_list);

        f_tfm_plugin_initialised = false;
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  @func UMS_TFM_DM_PLUGIN_PCDB_Init
 *  @brief Registers the TFM plugin as a client with PCDB and starts
                    the Monitor session for handling dynamic updates if PCDB DB
                    is ready, else registers with XINIT for PVR ready notification
 *  @param None
 *
 *  @retval #OK - If Successfully registers itself as a client to PCDB
 *          #NOT_OK - If failed to register as a client
 ******************************************************************************/
static STATUS UMS_TFM_DM_PLUGIN_PCDB_Init(void)
{
    STATUS  status = NOT_OK;
    XBOOL pIs_db_ready = XFALSE;
    PCDB_SESSION_DATA session_data;
    XSTATUS pcdb_stat;

    UMS_TFM_DM_FUNC_ENTRY();

    /* Register with PCDB */
    if(XSTATUS_OK != PCDB_RegisterClient( &(g_tfm_plugin_master.pcdb_client.info),
                                   &(g_tfm_plugin_master.pcdb_client.handle)))
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"PCDB_RegisterClient, failed"));
    }
    else if((XSTATUS_OK != PCDB_IsDBReady(&pIs_db_ready)))
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"PCDB_IsDBReady failed"));
    }
    else
    {
        status = OK;
        if (pIs_db_ready == XTRUE)
        {
            status = StartTFMStatusMonitorSession();
        }
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  @func UMS_TFM_DM_PLUGIN_PCDB_Term
 *  @brief UnRegisters the TFM plugin from PCDB
 *  @param None
 *
 *  @retval #OK - If  successful
 *          #NOT_OK - If failed
 ******************************************************************************/
static STATUS UMS_TFM_DM_PLUGIN_PCDB_Term(void)
{
    STATUS status = OK;

    StopTFMStatusMonitorSession();

    if (g_tfm_plugin_master.pcdb_client.handle != PCDB_INVALID_CLIENT_HANDLE)
    {
        if(XSTATUS_OK != PCDB_UnRegisterClient(g_tfm_plugin_master.pcdb_client.handle))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,"PCDB_UnRegisterClient"));
            status = NOT_OK;
        }
        g_tfm_plugin_master.pcdb_client.handle = PCDB_INVALID_CLIENT_HANDLE;
    }

    return status;
}

/*******************************************************************************
 *  @func UMS_DM_PLANNER_PLUGIN_Err_Text_Init
 *  @brief Registers the UPNP error text used by TFM plugin with UMS
 *  @param None
 *
 *  @retval #OK - If  Successful registration of error codes/texts
 *          #NOT_OK - If failed to register error codes/texts
 ******************************************************************************/
static STATUS UMS_TFM_DM_PLUGIN_Err_Text_Init(void)
{
    UBYTE indx = 0u;

    /* register the error code and text used by PVR plugin with UMS */
    for(indx = 0u; indx < ARRAY_SIZE(f_tfm_error_list); indx++)
    {
        /* Ignore the status here because UMS might already have the same
           standard error code in its list */
        (void)UMS_CDS_SetUpnpErrorText(f_tfm_error_list[indx].error_code,
                                       (const UMS_String)f_tfm_error_list[indx].upnp_error_text);
    }

    return OK;
}

/*******************************************************************************
 *  @func TFM_RegisterFeature
 *  @brief This function registers TRANSFORMS feature with UMS
 *
 *  @retval #OK => If the feature is registered successfully
            else #NOT_OK
 ******************************************************************************/
STATUS UMS_TFM_DM_RegisterFeature(void)
{
    STATUS status = NOT_OK;
    uint8_t container_str[STR_FORMATTED_UINT_STORAGE] = {0};
    uint32_t *cont_ids = NULL;
    uint32_t pvr_cont_id = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    /* get container ID's */
    cont_ids = UMS_DM_CDS_GetContainerIds();

    /* access only PVR container id */
    pvr_cont_id = cont_ids[PVR_CONT_ID_INDEX];

    if(UMS_CDS_INVALID_CONTAINER_ID != pvr_cont_id)
    {
        snprintf((char *)container_str, STR_FORMATTED_UINT_STORAGE,"%lu", (long unsigned int)pvr_cont_id);

        if(SYSTEM_STATUS_IS_OK(UMS_CDS_RegisterFeature((const UMS_String)UMS_DM_TFM_PLUGIN_TRANSFORMS_FEATURE_NAME,
                                        container_str,CDS_TFM_FEATURE_VERSION)))

        {
            status = OK;
        }
        else
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"UMS_CDS_RegisterFeature falied for Transforms feature !!"));
        }
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"Invalid PVR container ID !!"));
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  @func   GetTransformName
 *  @brief Function to format Transform's Name
 *  @param[out] name - name of the transform.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS GetTransformName(UMS_String *name)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    UBYTE tfm_name_len = 0u;

    tfm_name_len = strlen(UMS_TFM_DM_TRANSFORM_NAME); /*'+1' For NULL character*/

    /* allocate memory for transform name */
    *name = (UMS_String)UPNP_MGR_MemoryAllocate(tfm_name_len + 1u);

    if(NULL != *name)
    {
        UMS_TFM_DM_Strncpy((char *)*name, (char *)UMS_TFM_DM_TRANSFORM_NAME, tfm_name_len);

        status = UMS_TFM_DM_STATUS_OK;
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !"));
    }

    return (status);
}

/*******************************************************************************
 *  @func   GetTransformFriendlyName
 *  @brief Function to formats Transform's Friendly Name
 *  @param[out] frnd_name - friendly name of the transform.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS GetTransformFriendlyName(UMS_String *frnd_name)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    UBYTE tfm_name_len = 0u;

    /* transform friendly name lenght +1 */
    tfm_name_len = strlen(UMS_TFM_DM_TRANSFORM_FRIENDLY_NAME);

    /* allocate memory for tfm friendly name */
    *frnd_name = (UMS_String)UPNP_MGR_MemoryAllocate(tfm_name_len + 1u);/*'+1' For NULL character*/

    if(NULL != *frnd_name)
    {
        UMS_TFM_DM_Strncpy((char *)*frnd_name, (char *)UMS_TFM_DM_TRANSFORM_FRIENDLY_NAME, tfm_name_len);

        status = UMS_TFM_DM_STATUS_OK;
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL ,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !"));
    }

    return (status);
}

/*******************************************************************************
 *  @func   FillULongValueParam
 *  @brief Function fills parameters of a profile in ValueList structure
 *  @param[in] param_name - name of the profile parameter.
 *  @param[in] value - value of the parameter.
 *  @param[in] unit - unit type used for measuring parameter.
 *  @param[in] scale - scale of parameter.
 *  @param[in] required - checking whether the param is required.
 *  @param[out] value_list - transform structure holds transcoder profile value
                            list params.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS FillULongValueParam(const char *param_name, ULONG value,
                                        const char *unit,
                                        struct UMS_TFM_ValueListParam *value_list)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    const char *scale = LINEAR_SCALE_STR;
    bool required = true;

    UMS_TFM_DM_FUNC_ENTRY();

    /* allocate memory for param name */
    value_list->param_name = (UMS_String)UPNP_MGR_MemoryAllocate(strlen(param_name) + 1u);/* +1 for NULL char */
    if(NULL != value_list->param_name)
    {
        strcpy((char *)value_list->param_name, (const char *)param_name);
    }

    /* all parameters are required */
    value_list->required = required;

    /* allocate memory for unit */
    value_list->unit = (UMS_String)UPNP_MGR_MemoryAllocate(strlen(unit) + 1u);/* +1 for NULL char */
    if(NULL != value_list->unit)
    {
        strcpy((char *)value_list->unit, (const char *)unit);
    }

    /* allocate memory for scale */
    value_list->scale = (UMS_String)UPNP_MGR_MemoryAllocate(strlen(scale) + 1u);/* +1 for NULL char */
    if(NULL != value_list->scale)
    {
        strcpy((char *)value_list->scale, (const char *)scale);
    }

    /* memory allocation for holding pointers */
    value_list->allowed_value_array = (UMS_String *)UPNP_MGR_MemoryAllocate(sizeof(value_list->allowed_value_array));
    if(NULL != value_list->allowed_value_array)
    {
        value_list->allowed_value_array[0] = (UMS_String)UPNP_MGR_MemoryAllocate((UMS_TFM_DM_PARAM_VALUE_SIZE + 1u));
        if(NULL != value_list->allowed_value_array[0])
        {
            /* single value is allowed now */
            sprintf((char*)(value_list->allowed_value_array[0]), "%02u", (unsigned int)value);
        }
    }

    value_list->num_allowed_values = UMS_TFM_DM_NO_OF_ALLOWED_VALUES;

    value_list->default_value = (UMS_String)UPNP_MGR_MemoryAllocate(UMS_TFM_DM_PARAM_VALUE_SIZE + 1u);
    if(NULL != value_list->default_value)
    {
        sprintf((char*)&(value_list->default_value[0]), "%02u", (unsigned int)value);
    }

    /* validates whether all pointers allocated memory */
    if(IS_VALID_POINTER(value_list->param_name) && IS_VALID_POINTER(value_list->unit) &&
            IS_VALID_POINTER(value_list->scale) && IS_VALID_POINTER(value_list->allowed_value_array) &&
            IS_VALID_POINTER(value_list->default_value))
    {
        status = UMS_TFM_DM_STATUS_OK;
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func   FillStringValueParam
 *  @brief Function fills mapped string parameters of a profile in ValueList structure
 *  @param[in] param_name - name of the profile parameter.
 *  @param[in] value - value of the parameter.
 *  @param[out] value_list - transform structure holds transcoder profile value
                            list params.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS FillStringValueParam(const char *param_name, const char *value,
                                        const char *unit, struct UMS_TFM_ValueListParam *value_list)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    const char *scale = LINEAR_SCALE_STR;
    bool required = true;
    USHORT param_value_size = strlen(value);

    UMS_TFM_DM_FUNC_ENTRY();

    /* allocate memory for param name */
    value_list->param_name = (UMS_String)UPNP_MGR_MemoryAllocate(strlen(param_name) + 1u);/* +1 for NULL char */
    if(NULL != value_list->param_name)
    {
        strcpy((char *)value_list->param_name, (const char *)param_name);
    }

    /* all parameters are required */
    value_list->required = required;

    /* allocate memory for unit */
    value_list->unit = (UMS_String)UPNP_MGR_MemoryAllocate(strlen(unit) + 1u);/* +1 for NULL char */
    if(NULL != value_list->unit)
    {
        strcpy((char *)value_list->unit, (const char *)unit);
    }

    /* allocate memory for scale */
    value_list->scale = (UMS_String)UPNP_MGR_MemoryAllocate(strlen(scale) + 1u);/* +1 for NULL char */
    if(NULL != value_list->scale)
    {
        strcpy((char *)value_list->scale, (const char *)scale);
    }

    /* memory allocation for holding pointers */
    value_list->allowed_value_array = (UMS_String *)UPNP_MGR_MemoryAllocate(sizeof(value_list->allowed_value_array));
    if(NULL != value_list->allowed_value_array)
    {
        value_list->allowed_value_array[0] = (UMS_String)UPNP_MGR_MemoryAllocate(param_value_size + 1u);
        if(NULL != value_list->allowed_value_array[0])
        {
            /* single value is allowed now */
            strcpy((char *)(value_list->allowed_value_array[0]), (const char *)value);
        }
    }

    value_list->num_allowed_values = UMS_TFM_DM_NO_OF_ALLOWED_VALUES;

    value_list->default_value = (UMS_String)UPNP_MGR_MemoryAllocate(param_value_size + 1u);
    if(NULL != value_list->allowed_value_array)
    {
        strcpy((char *)&(value_list->default_value[0]), (const char *)value);
    }

    /* validates whether all pointers allocated memory */
    if(IS_VALID_POINTER(value_list->param_name) && IS_VALID_POINTER(value_list->unit) &&
            IS_VALID_POINTER(value_list->scale) && IS_VALID_POINTER(value_list->allowed_value_array) &&
            IS_VALID_POINTER(value_list->default_value))
    {
        status = UMS_TFM_DM_STATUS_OK;
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func   GetVideoMimeTypeString
 *  @brief Function maps audio format to a audio mime type
 *  @param[in] video_format - audio format.
 *  @param[out] mime_type_str - mime type string holder.

 *  @retval #OK/NOT_OK
********************************************************************************/
static STATUS GetVideoMimeTypeString(ULONG video_format, char *mime_type_str)
{
    STATUS status = OK;

    switch(video_format)
    {
        case TRANSCODER_PROF_VIDEO_ENCODING_FORMAT_MPEG4_AVC:
            UMS_TFM_DM_Strncpy(mime_type_str, VIDEO_MIME_TYPE_STRING, strlen(VIDEO_MIME_TYPE_STRING));
            break;

        /* not supported now */
        case TRANSCODER_PROF_VIDEO_ENCODING_FORMAT_MPEG2:
        default:
            status = NOT_OK;
            break;
    }

    return (status);
}

/*******************************************************************************
 *  @func   FillOutputVideoMimeType
 *  @brief Function fills Output Video MimeType parameter
 *  @param[in] video_format - video format.
 *  @param[out] list_param - transform structure holds transcoder profile value
                            list params.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS FillOutputVideoMimeType(ULONG video_format,
                                                struct UMS_TFM_ValueListParam *list_param)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    char mime_type_str[MAX_SIZE_OF_OUTPUT_VIDEO_MIME_TYPE_STRING] = {0};

    /* Get the output video mime type string */
    if(OK == GetVideoMimeTypeString(video_format, mime_type_str))
    {
        return (FillStringValueParam((const char *)f_param_OutputVideoMimeExtendedType,
                                                    (const char *)mime_type_str,
                                                    (const char *)" ",
                                                    list_param));
    }

    return (status);
}

/*******************************************************************************
 *  @func   GetAudioMimeTypeString
 *  @brief Function maps audio format to a audio mime type
 *  @param[in] audio_format - audio format.
 *  @param[out] mime_type_str - mime type string holder.

 *  @retval #OK/NOT_OK
********************************************************************************/
static STATUS GetAudioMimeTypeString(ULONG audio_format, char *mime_type_str)
{
    STATUS status = OK;

    switch(audio_format)
    {
        case TRANSCODER_PROF_AUDIO_ENCODING_AAC_ADTS:
        case TRANSCODER_PROF_AUDIO_ENCODING_AAC_LOAS:
            UMS_TFM_DM_Strncpy((char *)mime_type_str, AUDIO_MIME_TYPE_STRING, strlen(AUDIO_MIME_TYPE_STRING));
        break;

        /* not supported now */
        case TRANSCODER_PROF_AUDIO_ENCODING_MPEG_ISO:
        default:
            status = NOT_OK;
            break;
    }

    return (status);
}

/*******************************************************************************
 *  @func   FillOutputAudioMimeType
 *  @brief Function fills Output Audio MimeType parameter
 *  @param[in] audio_format - audio format.
 *  @param[out] list_param - transform structure holds transcoder profile value
                            list params.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS FillOutputAudioMimeType(ULONG audio_format,
                                                struct UMS_TFM_ValueListParam *list_param)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    char mime_type_str[MAX_SIZE_OF_OUTPUT_AUDIO_MIME_TYPE_STRING] = {0};

    /* Get the output audio mime type string */
    if(OK == GetAudioMimeTypeString(audio_format, mime_type_str))
    {
        return (FillStringValueParam((const char *)f_param_OutputAudioMimeExtendedType,
                                    (const char *)mime_type_str,
                                    (const char *)" ",
                                    list_param));
    }

    return (status);
}

/*******************************************************************************
 *  @func   GetOutputMimeTypeString
 *  @brief Function maps audio format to a audio mime type
 *  @param[in] container_type - conainer type of the media.
 *  @param[out] mime_type_str - mime type string holder.

 *  @retval #OK/NOT_OK
********************************************************************************/
static STATUS GetOutputMimeTypeString(ULONG container_type, char *mime_type_str)
{
    STATUS status = OK;

    switch(container_type)
    {
        case TRANSCODER_PROF_MUXER_CONTAINER_TYPE_MPEG2_TS:
            UMS_TFM_DM_Strncpy(mime_type_str, OUTPUT_MIME_TYPE_STRING, strlen(OUTPUT_MIME_TYPE_STRING));
        break;

        default:
            status = NOT_OK;
            break;
    }

    return (status);
}

/*******************************************************************************
 *  @func   FillOutputMimeExtendedType
 *  @brief Function fills Output Mime Extended Type parameter
 *  @param[in] audio_format - audio format.
 *  @param[out] list_param - transform structure holds transcoder profile value
                            list params.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS FillOutputMimeExtendedType(ULONG container_type,
                                                struct UMS_TFM_ValueListParam *list_param)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    char mime_type_str[MAX_SIZE_OF_OUTPUT_MIME_TYPE_STRING] = {0};

    /* Get the output mime type string */
    if(OK == GetOutputMimeTypeString(container_type, mime_type_str))
    {
        return (FillStringValueParam((const char *)f_param_OutputMimeExtendedType,
                                    (const char *)mime_type_str,
                                    (const char *)" ",
                                    list_param));
    }

    return (status);
}

/*******************************************************************************
 *  @func   FillAspectRatioParam
 *  @brief Function fills aspect ratio
 *  @param[in] aspect_ratio - aspect ration of video format.
 *  @param[out] list_param - transform structure holds transcoder profile value
                            list params.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS FillAspectRatioParam(ULONG aspect_ratio,
                                                struct UMS_TFM_ValueListParam *list_param)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;

    /* Reviewer: Hardcoding the values till core exposes this param */
    char *aspect_ratio_str = "16:9";

    /* Get the output audio mime type string */
    if(1)
    {
        return (FillStringValueParam((const char *)f_param_Aspectratio,
                                    (const char *)aspect_ratio_str,
                                    (const char *)" ",
                                    list_param));
    }

    return (status);
}

/*******************************************************************************
 *  @func   GetBitRateEncTypeString
 *  @brief Function maps bit rate value to C string
 *  @param[in] container_type - conainer type of the media.
 *  @param[out] mime_type_str - mime type string holder.

 *  @retval #OK/NOT_OK
********************************************************************************/
static STATUS GetBitRateEncTypeString(ULONG bit_rate_enc_type, char *bit_rate_string)
{
    STATUS status = OK;

    switch(bit_rate_enc_type)
    {
        case TRANSCODER_PROF_BIT_RATE_CONSTANT:
            UMS_TFM_DM_Strncpy(bit_rate_string, CONSTANT_BIT_RATE, strlen(CONSTANT_BIT_RATE));
        break;

        case TRANSCODER_PROF_BIT_RATE_VARIABLE:
             UMS_TFM_DM_Strncpy(bit_rate_string, VARIABLE_BIT_RATE, strlen(VARIABLE_BIT_RATE));
        break;

        default:
            status = NOT_OK;
            break;
    }

    return (status);
}

/*******************************************************************************
 *  @func   FillBitRateEncoding
 *  @brief Function fills bita rate encoding parameter
 *  @param[in] bit_rate_enc_type - bit rate encoding type.
 *  @param[out] list_param - transform structure holds transcoder profile value
                            list params.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS FillBitRateEncoding(ULONG bit_rate_enc_type,
                                                struct UMS_TFM_ValueListParam *list_param)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    char bit_rate_string[MAX_SIZE_OF_BIT_RATE_ENC_TYPE_STRING] = {0};

    /* Get the output mime type string */
    if(OK == GetBitRateEncTypeString(bit_rate_enc_type, bit_rate_string))
    {
        if(UMS_TFM_DM_STATUS_OK == FillStringValueParam((const char *)f_param_bitRateEncoding,
                                                    (const char *)bit_rate_string,
                                                    (const char *)UNIT_BPS,
                                                    list_param))
        {
            status = UMS_TFM_DM_STATUS_OK;
        }

    }

    return (status);
}

/*******************************************************************************
 *  @func   FillValueListParams
 *  @brief Function fills ValueList parameters of a profile
 *  @param[in] profile -  transcoder profile.
 *  @param[out] value_list - transform structure holds transcoder profile value
                            list params.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS FillValueListParams(UMS_DM_TRANSCODER_PROFILE *cfg_profile,
                                                struct UMS_TFM_ValueListParam **value_list,
                                                uint32_t *list_param,
                                                uint32_t *range_param)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    ULONG value_list_param_size = 0u;
    struct UMS_TFM_ValueListParam *local_value_list = NULL;
    UBYTE param_indx = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    /* size of value list structure */
    value_list_param_size = (UMS_TFM_DM_NO_OF_VALUE_LIST_PARAMS *
                                                        sizeof(struct UMS_TFM_ValueListParam));

    /* Allocate memory */
    local_value_list = (struct UMS_TFM_ValueListParam *)UPNP_MGR_MemoryAllocate(value_list_param_size);

    if(NULL != local_value_list)
    {
        /* reset memory */
        memset((void *)local_value_list, 0, (size_t)value_list_param_size);

            /* HorizontalSize */
        if(UMS_TFM_DM_STATUS_OK != FillULongValueParam((const char *)f_param_HorizontalSize,
                                                    cfg_profile->vid_resolution.width,
                                                    (const char *)UNIT_PX, /* pixels */
                                                    (struct UMS_TFM_ValueListParam*)&(local_value_list[param_indx++])))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"FillULongValueParam(HorizontalSize) Failed !"));
        }/* VerticalSize */
        else if(UMS_TFM_DM_STATUS_OK != FillULongValueParam((const char *)f_param_VerticalSize,
                                                        cfg_profile->vid_resolution.height,
                                                        (const char *)UNIT_PX, /* pixels */
                                                        (struct UMS_TFM_ValueListParam*)&(local_value_list[param_indx++])))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"FillULongValueParam(VerticalSize) Failed !"));
        }/* OutputVideoMimeExtendedtype */
        else if(UMS_TFM_DM_STATUS_OK != FillOutputVideoMimeType(cfg_profile->video_format,
                                                    (struct UMS_TFM_ValueListParam*)&(local_value_list[param_indx++])))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"FillOutputVideoMimeType Failed !"));
        }/* OutputMimeExtendedType */
        else if(UMS_TFM_DM_STATUS_OK != FillOutputMimeExtendedType(
                                                        cfg_profile->container_type,
                                                        (struct UMS_TFM_ValueListParam*)&(local_value_list[param_indx++])))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"FillOutputMimeExtendedType Failed !"));
        }/* OutputMimeExtendedType */
        else if(UMS_TFM_DM_STATUS_OK != FillOutputAudioMimeType(cfg_profile->audio_format,
                                                        (struct UMS_TFM_ValueListParam*)&(local_value_list[param_indx++])))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"FillOutputAudioMimeType Failed !"));
        }/* Aspectratio */
        else if(UMS_TFM_DM_STATUS_OK != FillAspectRatioParam(NOT_USED_ASPECT_RATIO,
                                                        (struct UMS_TFM_ValueListParam*)&(local_value_list[param_indx++])))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"FillULongValueParam Failed !"));
        }/* VideoFrameRate */
        else if(UMS_TFM_DM_STATUS_OK != FillULongValueParam((const char *)f_param_VideoFrameRate,
                                                        30,
                                                        (const char *)UNIT_FPS, /* frames/sec */
                                                        (struct UMS_TFM_ValueListParam*)&(local_value_list[param_indx++])))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"FillULongValueParam(VideoFrameRate) Failed !"));
        }/* bitRateEncoding */
        else if(UMS_TFM_DM_STATUS_OK != FillBitRateEncoding(cfg_profile->output_bit_rate_control,
                                                        (struct UMS_TFM_ValueListParam*)&(local_value_list[param_indx++])))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"FillULongValueParam Failed !"));
        }/* TargetBitrate */
        else if(UMS_TFM_DM_STATUS_OK != FillULongValueParam((const char *)f_param_TargetBitrate,
                                                        cfg_profile->output_max_bit_rate,
                                                        (const char *)UNIT_BPS, /* bits/sec */
                                                        (struct UMS_TFM_ValueListParam*)&(local_value_list[param_indx++])))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"FillULongValueParam(TargetBitrate) Failed !"));
        }/* MinBitrate */
        else if(UMS_TFM_DM_STATUS_OK != FillULongValueParam((const char *)f_param_MinBitrate,
                                                        cfg_profile->output_max_bit_rate,
                                                        (const char *)UNIT_BPS, /* bits/sec */
                                                        (struct UMS_TFM_ValueListParam*)&(local_value_list[param_indx++])))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"FillULongValueParam(MinBitrate) Failed !"));
        }/* MaxBitrate */
        else if(UMS_TFM_DM_STATUS_OK != FillULongValueParam((const char *)f_param_MaxBitrate,
                                                        cfg_profile->output_max_bit_rate,
                                                        (const char *)UNIT_BPS, /* bits/sec */
                                                        (struct UMS_TFM_ValueListParam*)&(local_value_list[param_indx++])))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"FillULongValueParam(MaxBitrate) Failed !"));
        }
        else
        {
            /* store local pointer in outgoing one */
             *value_list = local_value_list;

            /* number of value list params */
            *list_param = UMS_TFM_DM_NO_OF_VALUE_LIST_PARAMS;

            /* There are no ValueRange params used for transcoding now */
            *range_param = 0u;
            status = UMS_TFM_DM_STATUS_OK;
        }
        if(status != UMS_TFM_DM_STATUS_OK)
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL ,INS_FILE_LINE,__FUNCTION__,"local_value_list Read  failed!"));
        }
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL ,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !"));
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  @func   PopulateTransformsDetails
 *  @brief Function convertstransfrom profile to ValueList and ValueRange parameters
 *  @param[in] cfg_profile -  transcoder profile.
 *  @param[out] transform - transform structure holds transcoder profile.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS PopulateTransformsDetails(UMS_DM_TRANSCODER_PROFILE *cfg_profile,
                                                    struct UMS_TFM_Transfm *transform)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;

    UMS_TFM_DM_FUNC_ENTRY();

    /* Get Transform Name */
    if(UMS_TFM_DM_STATUS_OK != GetTransformName(&(transform->name)))
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"GetTransformName Failed !"));
    }
    else if(UMS_TFM_DM_STATUS_OK != GetTransformFriendlyName(&(transform->friendly_name)))
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"GetTransformFriendlyName Failed !"));
    }
    else
    {
        /* Get The Transform Parameter Details */
        if(UMS_TFM_DM_STATUS_OK != FillValueListParams(cfg_profile,
                                                    &(transform->list_param_array),
                                                    &(transform->num_list_params),
                                                    &(transform->num_range_params)))
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"GetValueListParams Failed !"));
        }
        else
        {
            status = UMS_TFM_DM_STATUS_OK;
        }
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func   UMS_TFM_DM_ReadTransformsParameters
 *  @brief Function forms transform parameters.
 *  @retval #NOT_OK
            #OK
********************************************************************************/
static STATUS UMS_TFM_DM_ReadTransformsParameters()
{
    STATUS status = NOT_OK;
    struct UMS_TFM_Transfm *transforms_arr = NULL;
    UMS_DM_TRANSCODER_CONFIG *transcoder_config = NULL;
    UMS_DM_TRANSCODER_PROFILE *profiles = NULL;
    USHORT num_profiles = 0u;
    USHORT profile_indx = 0u;
    USHORT tfm_len;

    UMS_TFM_DM_FUNC_ENTRY();

    /* get transcoder configuration */
    transcoder_config = UMS_DM_GetTranscoderConfig();

    /* number of profiles enabled now */
    num_profiles = transcoder_config->num_profiles;

    /* array of transcoder profiles */
    profiles = transcoder_config->profiles;
    tfm_len = (size_t)(sizeof(struct UMS_TFM_Transfm) * num_profiles);
    if(0u != num_profiles)
    {
        /* Allocate memory for Transform struct */
        f_tfms_list = (struct UMS_TFM_TransformList*)UPNP_MGR_MemoryAllocate(sizeof(struct UMS_TFM_TransformList));

        if(NULL != f_tfms_list)
        {
            /* reset memory */
            memset((void *)f_tfms_list, 0, (size_t)(sizeof(struct UMS_TFM_TransformList)));

            /* Allocate memory for Transforms Array */
            transforms_arr = (struct UMS_TFM_Transfm *)UPNP_MGR_MemoryAllocate(tfm_len);
            if(NULL != transforms_arr)
            {
                status = OK;
                /* reset memory */
                memset((void *)transforms_arr, 0, tfm_len);

                /* Fill information of each parameter in each Transform from Profile */
                for(profile_indx = 0u; profile_indx < num_profiles; profile_indx++)
                {
                    if(UMS_TFM_DM_STATUS_OK != PopulateTransformsDetails(
                                                        &(profiles[profile_indx]),
                                                        &(transforms_arr[profile_indx])))
                    {
                        status = NOT_OK;
                        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"GetAllAvailableTransforms failed !"));
                        break;
                    }
                }

                /* transforms list */
                f_tfms_list->transform_list = (struct UMS_TFM_Transfm *)transforms_arr;

                /* transforms creation success */
                if(OK == status)
                {
                    /* number of profiles is nothing but number of transforms */
                    f_tfms_list->num_transform_list_entries = num_profiles;
                    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"f_tfms_list->num_transform_list_entries = %d", f_tfms_list->num_transform_list_entries));
                }
            }
            else
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"Memory Allocation failed !"));
            }
        }
        else
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"Memory Allocation failed !"));
        }
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"num_profiles is zero!"));
    }

    if((OK != status) && (NULL != f_tfms_list))
    {
        /* number of profiles is nothing but number of transforms */
        f_tfms_list->num_transform_list_entries = profile_indx;

        /* Free memory allocated */
        UMS_TFM_DM_TransformsParametersFree((void *)f_tfms_list);
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func FreeListParamMemory
 *  @brief function to free one param at a time.
 *  @param[in] list - pointer to the value list param struct.
 *  @retval #OK
********************************************************************************/
static STATUS FreeListParamMemory(struct UMS_TFM_ValueListParam *list)
{
    STATUS status = OK;
    USHORT indx;

    if(NULL != list->param_name)
    {
        /* parameter name */
        status |= UPNP_MGR_MemoryFree(list->param_name);
    }

    if(NULL != list->unit)
    {
        /* parameter unit */
        status |= UPNP_MGR_MemoryFree(list->unit);
    }

    if(NULL != list->scale)
    {
        /* parameter scale */
        status |= UPNP_MGR_MemoryFree(list->scale);
    }

    if(NULL != list->allowed_value_array)
    {
        /* parameter array of values */
        for (indx = 0u; indx < list->num_allowed_values; indx++)
        {
            if (NULL != list->allowed_value_array[indx])
            {
                        status |= UPNP_MGR_MemoryFree(list->allowed_value_array[indx]);
                        list->allowed_value_array[indx] = NULL;
            }
        }
        status |= UPNP_MGR_MemoryFree(list->allowed_value_array);
    }

    if(NULL != list->default_value)
    {
        /* parameter default value */
        status |= UPNP_MGR_MemoryFree(list->default_value);
    }

    return (status);
}

/*******************************************************************************
 *  @func FreeTransformName
 *  @brief function to free memory allocated for transform name.
 *  @param[in] transform - pointer to the transform structure.
 *  @retval #OK
********************************************************************************/
static STATUS FreeTransformName(struct UMS_TFM_Transfm *transform)
{
    STATUS status = OK;
    if(NULL != transform->name)
    {
        /* transform name */
        status |= UPNP_MGR_MemoryFree(transform->name);
    }

    if(NULL != transform->friendly_name)
    {
        /* transform friendly name */
        status |= UPNP_MGR_MemoryFree(transform->friendly_name);
    }

    return (status);
}

/*******************************************************************************
 *  @func FreeValueRangeParamMemory
 *  @brief function to free memory allocated for value range parameters.
 *  @param[in] transform - pointer to the transform struct.
 *  @retval #OK
********************************************************************************/
static STATUS FreeValueRangeParamMemory(struct UMS_TFM_Transfm *transform)
{
    STATUS status = OK;

    /* Right now there are nmo value range params used */
    return (status);
}

/*******************************************************************************
 *  @func FreeValueListParamMemory
 *  @brief function to free memory allocated for value list parameters.
 *  @param[in] transform - pointer to the transform struct.
 *  @retval #OK
********************************************************************************/
static STATUS FreeValueListParamMemory(struct UMS_TFM_Transfm *transform)
{
    STATUS status = OK;
    struct UMS_TFM_ValueListParam *list_param = transform->list_param_array;
    uint32_t list_param_indx = 0u;

    if(NULL != list_param)
    {
        for(list_param_indx = 0u; list_param_indx < (transform->num_list_params); list_param_indx++)
        {
            FreeListParamMemory(&list_param[list_param_indx]);
        }
    }

    return (status);
}

/*******************************************************************************
 *  @brief free memory allocated for transforms.
 *  @param[in] request_data - pointer to the to memory allocated.
 *  @retval #void
********************************************************************************/
void UMS_TFM_DM_TransformsParametersFree(void *request_data)
{
    STATUS status = OK;
    struct UMS_TFM_TransformList *tfm_list = (struct UMS_TFM_TransformList *)request_data;
    struct UMS_TFM_Transfm *transforms_arr = NULL;
    struct UMS_TFM_Transfm *transform = NULL;
    uint32_t profile_indx = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    if(tfm_list == NULL)
    {
        /* memory leak is possible if UMS is wrong in passing pointer */
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING ,INS_FILE_LINE,__FUNCTION__,"Invalid Parameter !"));
    }
    else
    {
        /* free the memory from Leaf to the Root */
        transforms_arr = (struct UMS_TFM_Transfm *)tfm_list->transform_list;
        if(NULL != transforms_arr)
        {
            for(profile_indx = 0; profile_indx < tfm_list->num_transform_list_entries; profile_indx++)
            {
                transform = &(transforms_arr[profile_indx]);

                /* free memory of each transform here */
                if(NULL != transform)
                {
                    /* free transform and friendly name */
                    status |= FreeTransformName(transform);

                    /* free transform's range parameters memory  */
                    status |= FreeValueRangeParamMemory(transform);

                    /* free transform's list parameters memory */
                    status |= FreeValueListParamMemory(transform);
                }
            }

            /* free Transform struct memory */
            status |= UPNP_MGR_MemoryFree((void *)transforms_arr);
        }

        /* free Transform struct memory */
        status |= UPNP_MGR_MemoryFree((void *)tfm_list);

        f_tfms_list = NULL;
    }

    UMS_TFM_DM_FUNC_EXIT(status);
}

/* function returns already formed transforms pointer */
struct UMS_TFM_TransformList *UMS_TFM_DM_GetTransformsList(void)
{
    return (f_tfms_list);
}

/*******************************************************************************
 *  @func   UMS_TFM_DM_SendStartTransformReq
 *  @brief Function prepares start transform descriptor and posts event to Engine.
 *  @param[in] object_id - object is of the resource to be transcoded.
 *  @param[in] profile_id - profile id of the transcoding profile to be used.
 *  @param[in] private_data - private data used in response.

 *  @retval #UMS_TFM_DM_STATUS_FAILED
            #UMS_TFM_DM_STATUS_OK
********************************************************************************/
UMS_TFM_DM_STATUS UMS_TFM_DM_SendStartTransformReq(ULONG object_id,
                                                   ULONG profile_id,
                                                   void *private_data)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    PL_CDS_ACTION_REQUEST desc = {NULL};
    ULONG payload_size = 0u;
    USHORT bytes_added = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    /* start transform descriptor size */
    payload_size = (TFM_START_TRANSFORM_DESC_SIZE);

    /* Allocate memory for descriptor */
    desc.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(payload_size);
    if(NULL != (desc.desc_buffer))
    {
        memset(desc.desc_buffer, 0, payload_size);

        /* Add action ID */
        AddShortToDescriptor(desc.desc_buffer, CDS_ACTION_TFM_TRANSCODE_OBJECT, &bytes_added);

        /* desc_len, excluding action_id and desc_length field sizes */
        AddShortToDescriptor(desc.desc_buffer, (payload_size -
                                                        (TFM_ACTION_ID_SIZE +
                                                        TFM_ACTION_DESC_LEN_SIZE)),
                                                        &bytes_added);

        /* priv data(request_handle) */
        AddLongToDescriptor(desc.desc_buffer, (ULONG)private_data, &bytes_added);

        /* object id */
        AddLongToDescriptor(desc.desc_buffer, object_id, &bytes_added);

        /* profile id */
        AddLongToDescriptor(desc.desc_buffer, profile_id, &bytes_added);

        /* Post the descriptor to Engine */
        if(OK == UMS_TFM_DM_PostEvent(&desc, sizeof(desc), EV_UMS_CDS_ACTION_REQUEST))
        {
            status = UMS_TFM_DM_STATUS_OK;
        }
        else
        {
            /* Freeing descriptor memory */
           UPNP_MGR_MemoryFree((void *)desc.desc_buffer);
        }
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL ,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !"));
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func   UMS_TFM_DM_SendCancelTransformReq
 *  @brief Function prepares cancel transform descripotr and posts event to app Q.
 *  @param[in] program_id - object is of the resource to be transcoded.
 *  @param[in] private_data - private data used in response.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
UMS_TFM_DM_STATUS UMS_TFM_DM_SendCancelTransformReq(ULONG program_id, void *private_data)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    PL_CDS_ACTION_REQUEST desc = {NULL};
    USHORT bytes_added = 0u;
    USHORT desc_len = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    /* cancel transcoding desc_len */
    desc_len = (TFM_CANCEL_TRANSFORM_DESC_SIZE - (TFM_ACTION_ID_SIZE + TFM_ACTION_DESC_LEN_SIZE));

    /* Allocate memory for descriptor */
    desc.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(TFM_CANCEL_TRANSFORM_DESC_SIZE);
    if(NULL != (desc.desc_buffer))
    {
        memset(desc.desc_buffer, 0, TFM_CANCEL_TRANSFORM_DESC_SIZE);

        /* Add action ID */
        AddShortToDescriptor(desc.desc_buffer, CDS_ACTION_TFM_CANCEL_TRANSCODE_OBJECT, &bytes_added);

        /* desc_len */
        AddShortToDescriptor(desc.desc_buffer, desc_len, &bytes_added);

        /* private data(request handle) */
        AddLongToDescriptor(desc.desc_buffer, (ULONG)private_data, &bytes_added);

        /* program id */
        AddLongToDescriptor(desc.desc_buffer, program_id, &bytes_added);

        /* Post the descriptor to Engine */
        if(OK == UMS_TFM_DM_PostEvent(&desc, sizeof(desc), EV_UMS_CDS_ACTION_REQUEST))
        {
            status = UMS_TFM_DM_STATUS_OK;
        }
        else
        {
            /* Freeing descriptor memory */
           UPNP_MGR_MemoryFree((void *)desc.desc_buffer);
        }
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL ,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !"));
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func   UMS_TFM_DM_SendGetQueuePosReq
 *  @brief Function posts event to app Q to get item's queue position.
 *  @param[in] trans_program_id - object id of the item to which postion is queried.
 *  @param[in] private_data - private data used in response.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
UMS_TFM_DM_STATUS UMS_TFM_DM_SendGetQueuePosReq(ULONG trans_program_id, void *private_data)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    PL_CDS_ACTION_REQUEST desc = {NULL};
    USHORT bytes_added = 0u;
    USHORT desc_len = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    /* get transcoding item queue position desc_len */
    desc_len = (TFM_GET_TRANSCODE_POSITION_DESC_SIZE - (TFM_ACTION_ID_SIZE + TFM_ACTION_DESC_LEN_SIZE));

    /* Allocate memory for descriptor */
    desc.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(TFM_GET_TRANSCODE_POSITION_DESC_SIZE);
    if(NULL != (desc.desc_buffer))
    {
        memset(desc.desc_buffer, 0, TFM_GET_TRANSCODE_POSITION_DESC_SIZE);

        /* Add action ID */
        AddShortToDescriptor(desc.desc_buffer, CDS_ACTION_TFM_GET_TRANSCODE_POSITION, &bytes_added);

        /* desc_len */
        AddShortToDescriptor(desc.desc_buffer, desc_len, &bytes_added);

        /* private data(request handle) */
        AddLongToDescriptor(desc.desc_buffer, (ULONG)private_data, &bytes_added);

        /* transcode program id */
        AddLongToDescriptor(desc.desc_buffer, (ULONG)trans_program_id, &bytes_added);

        /* Post the descriptor to Engine */
        if(OK == UMS_TFM_DM_PostEvent(&desc, sizeof(desc), EV_UMS_CDS_ACTION_REQUEST))
        {
            status = UMS_TFM_DM_STATUS_OK;
        }
        else
        {
            /* Freeing descriptor memory */
           UPNP_MGR_MemoryFree((void *)desc.desc_buffer);
        }
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL ,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !"));
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func   UMS_TFM_DM_SendSetQueuePosReq
 *  @brief Function posts event to app Q to set item's queue position.
 *  @param[in] trans_program_id - object id of the item to which postion is set.
 *  @param[in] queue_pos - position in queue.
 *  @param[in] private_data - private data used in response.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
UMS_TFM_DM_STATUS UMS_TFM_DM_SendSetQueuePosReq(ULONG trans_program_id,
                                                ULONG queue_pos,
                                                void *private_data)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    PL_CDS_ACTION_REQUEST desc = {NULL};
    USHORT bytes_added = 0u;
    USHORT desc_len = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    /* set transcoding item queue position desc_len */
    desc_len = (TFM_SET_TRANSCODE_POSITION_DESC_SIZE - (TFM_ACTION_ID_SIZE + TFM_ACTION_DESC_LEN_SIZE));

    /* Allocate memory for descriptor */
    desc.desc_buffer = (UBYTE *)UPNP_MGR_MemoryAllocate(TFM_SET_TRANSCODE_POSITION_DESC_SIZE);
    if(NULL != (desc.desc_buffer))
    {
        memset(desc.desc_buffer, 0, TFM_SET_TRANSCODE_POSITION_DESC_SIZE);

        /* Add action ID */
        AddShortToDescriptor(desc.desc_buffer, CDS_ACTION_TFM_SET_TRANSCODE_POSITION, &bytes_added);

        /* desc_len */
        AddShortToDescriptor(desc.desc_buffer, desc_len, &bytes_added);

        /* private data(request handle) */
        AddLongToDescriptor(desc.desc_buffer, (ULONG)private_data, &bytes_added);

        /* transcode program id */
        AddLongToDescriptor(desc.desc_buffer, (ULONG)trans_program_id, &bytes_added);

        /* queue position */
        AddLongToDescriptor(desc.desc_buffer, (ULONG)queue_pos, &bytes_added);

        /* Post the descriptor to Engine */
        if(OK == UMS_TFM_DM_PostEvent(&desc, sizeof(desc), EV_UMS_CDS_ACTION_REQUEST))
        {
            status = UMS_TFM_DM_STATUS_OK;
        }
        else
        {
            /* Freeing descriptor memory */
           UPNP_MGR_MemoryFree((void *)desc.desc_buffer);
        }
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL ,INS_FILE_LINE,__FUNCTION__,"Memory Allocation Failed !"));
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func  UMS_TFM_IsValidListHandle
 *  @brief Checks whether the passed list handle is valid or not
 *  @param [In] list_handle - Search Filter
 *  @retval #true - if list handle is valid
 *          #false -if list handle is not valid
 ******************************************************************************/
bool UMS_TFM_IsValidListHandle(UMS_TFM_DM_LIST_HANDLE *list_handle)
{
    bool status = false;
    UBYTE indx = 0;

    for(indx= 0; indx < UMS_TFM_PLUGIN_MAX_NUM_OF_LIST_HANDLES; indx++)
    {
        if (list_handle == &(g_tfm_plugin_master.tfms_list_handles[indx]))
        {
            status = true;
            break;
        }
    }

    UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,"status %d ", status));
    return status;
}

/*******************************************************************************
 *  @funcTFM_GetFreeSearchSessionHandle
 *  @brief Get a free search session handle from the list
 *
 *  @param[in_out]: handle - Search session handle
 *  @retval #OK - if successfull
 *          #NOT_OK - On Failure
 ******************************************************************************/
STATUS UMS_TFM_GetFreeSearchSessionHandle(UMS_TFM_DM_PLUGIN_PCDB_SEARCH_INFO **handle)
{
    STATUS status = NOT_OK;
    UBYTE indx = 0u;

    /* restore NULL to make handle invalid first */
    *handle = NULL;

    for(indx = 0u; indx < UMS_TFM_DM_PLUGIN_MAX_PCDB_SEARCH_SESSIONS; indx++)
    {
        if(PCDB_INVALID_SESSION_HANDLE ==
                              g_tfm_plugin_master.pcdb_search[indx].search_handle)
        {
            *handle = &(g_tfm_plugin_master.pcdb_search[indx]);
            status = OK;
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *  @func UMS_TFM_FreeSearchSessionHandle
 *  @brief Frees a search session handle from the list
 *  @param[in] handle - Search session handle
 *  @retval None
 ******************************************************************************/
void UMS_TFM_FreeSearchSessionHandle(UMS_TFM_DM_PLUGIN_PCDB_SEARCH_INFO *handle)
{
    handle->search_handle = PCDB_INVALID_SESSION_HANDLE;
    handle->actual_num_results = 0;
    handle->search_status = PCDB_SEARCH_STATUS_UNDEF;
}

/*******************************************************************************
 *  @func UMS_TFM_GetFreeListHandle
 *  @brief Get a free list handle from the list
 *  @param[in_out] list_handle - List handle
 *  @retval #OK - if successfull
 *          #NOT_OK - On Failure
 ******************************************************************************/
STATUS UMS_TFM_GetFreeListHandle(UMS_TFM_DM_LIST_HANDLE **list_handle)
{
    UBYTE indx;
    STATUS status = NOT_OK;

    *list_handle = NULL;

    for (indx = 0; indx < UMS_TFM_PLUGIN_MAX_NUM_OF_LIST_HANDLES; indx++)
    {
        if (g_tfm_plugin_master.tfms_list_handles[indx].PcdbSessionHandle
                                           == PCDB_INVALID_SESSION_HANDLE)
        {
            *list_handle = &(g_tfm_plugin_master.tfms_list_handles[indx]);
            status = OK;
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *  @func TFM_FreeListHandle
 *  @brief Frees a list handle from the list
 *  @param [in] list_handle - object list handle
 *  @retval  None
 ******************************************************************************/
void UMS_TFM_FreeListHandle(UMS_TFM_DM_LIST_HANDLE *list_handle)
{
    list_handle->PcdbSessionHandle = PCDB_INVALID_SESSION_HANDLE;
    list_handle->start_index = 0;
    list_handle->total_num_items = 0;
}

#ifdef TFM_UNIT_TESTING
/*==============================================================================
                UNIT TESTING CODE
===============================================================================*/
STATUS PostStartTransformActionReply(void *params)
{
    UBYTE result[13] = {0};
    UBYTE i = 0;
    ULONG priv;
    UBYTE *req = (UBYTE *)params;

    PrintDesc(params, TFM_START_TRANSFORM_DESC_SIZE);

    result[i++] = MSB_ONLY(CDS_ACTION_REPLY);
    result[i++] = LSB_ONLY(CDS_ACTION_REPLY);

    result[i++] = MSB_ONLY(0x000Bu);
    result[i++] = LSB_ONLY(0x000Bu);

    result[i++] = req[4];
    result[i++] = req[5];
    result[i++] = req[6];
    result[i++] = req[7];

    result[i++] = MSB_ONLY(CDS_ACTION_TFM_TRANSCODE_OBJECT);
    result[i++] = LSB_ONLY(CDS_ACTION_TFM_TRANSCODE_OBJECT);

    result[i++] = ACTION_SUCCESS; /* transcoded prog id */

    result[i++] = 00;
    result[i++] = 00;
    result[i++] = 00;
    result[i++] = 15;
    printf("StartTransform: REPLY\n");

    PrintDesc(result, 15);

    APIUmsCdsSendActionReply(result);

    return OK;

}

STATUS PostCancelTransformActionReply(void *params)
{
    UBYTE result[13] = {0};
    UBYTE i = 0;
    ULONG priv;
    UBYTE *req = (UBYTE *)params;

    PrintDesc(params, TFM_CANCEL_TRANSFORM_DESC_SIZE);

    result[i++] = MSB_ONLY(CDS_ACTION_REPLY);
    result[i++] = LSB_ONLY(CDS_ACTION_REPLY);

    result[i++] = MSB_ONLY(0x0007u);
    result[i++] = LSB_ONLY(0x0007u);

    result[i++] = req[4];
    result[i++] = req[5];
    result[i++] = req[6];
    result[i++] = req[7];

    result[i++] = MSB_ONLY(CDS_ACTION_TFM_CANCEL_TRANSCODE_OBJECT);
    result[i++] = LSB_ONLY(CDS_ACTION_TFM_CANCEL_TRANSCODE_OBJECT);

    result[i++] = ACTION_SUCCESS; /* transcoded prog id */

    printf("CancelTransform: REPLY\n");

    PrintDesc(result, 11);

    APIUmsCdsSendActionReply(result);

    return OK;

}

static void PrintDesc(void *payload, UBYTE payload_size)
{
    UBYTE indx = 0;
    UBYTE *desc = (UBYTE *)payload;

    printf("\n payload_size = %u \n", payload_size);

    for(; indx < payload_size; indx++)
    {
        printf("Desc 0x%x \t", desc[indx]);
        if(((indx+1) % 4) == 0)
        {
            printf("\n");
        }
    }
}
#endif

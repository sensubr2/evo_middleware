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
*  File Name              : ums_tfm_dm_plugin_common.c
*  Author                 : Suresh Gani
*  Originated             :
*
*  Description            : This source file contains common functions implementation
                            Transform Plugin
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
#include "device.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"
#include "x37_common.h"

#include "systemtime.h"

#include "apitype.h"
#include "apievent.h"
#include "api_upnp.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisvm.h"

/* This is defined to remove redefinition error */
#define BASICTYPES_H

/* msp header file */
#include "msptypes.h"

#include "tv_core.h"
#include "coredbg.h"
#include "enqutils.h"
#include "coretask.h"
#include "upnp_mgr.h"

#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "ums_fmt.h"
#include "ums_dm_mw_if.h"

#include "ums_tfm.h"
#include "ums_tfm_dm_plugin.h"
#include "ums_tfm_dm_plugin_cbs.h"
/*PPM*/
#ifdef ENABLE_UNIFIED_PLANNER_SUPPORT
#include "apippm.h"
#endif

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

typedef struct tfm_task_state_mapping
{
    enum UMS_TFM_TransformTaskState task_state;
    const char *task_state_msg;
}TRANFORM_TASK_STATE_PROGRESS_MSG;

typedef struct tfm_disable_reason_mapping
{
    MSP_DISABLE_REASON disable_reason;
    const char *disable_reason_msg;
}TRANFORM_DISABLE_PROGRESS_MSG;

typedef struct tfm_sched_reason_mapping
{
    MEDIA_SESSION_SCHEDULE_REASON sched_reason;
    const char *sched_reason_msg;
}TRANFORM_SCHED_PROGRESS_MSG;

typedef struct tfm_complete_msg_mapping
{
    XCONTENT_STATUS  complete_status;
    const char *complete_status_msg;
}TRANSFORM_COMPLETE_PROGRESS_MSG;

typedef struct tfm_error_reason_mapping
{
    TRANSCODE_ERROR_REASON error_reason;
    const char *error_reason_msg;
}TRANSFORM_ERROR_PROGRESS_MSG;

typedef struct tfm_suspend_reason_mapping
{
    MEDIA_SESSION_SUSPEND_REASON  suspend_reason;
    const char *suspend_reason_msg;
}TRANSFORM_SUSPEND_PROGRESS_MSG;

/* structure to map transform task state id to string */
static TRANFORM_TASK_STATE_PROGRESS_MSG f_tfm_task_state_map[]=
{
    {UMS_TFM_ST_UNDEF,                                      NULL},
    {UMS_TFM_ST_NOT_STARTED,                                "NOT_STARTED"},
    {UMS_TFM_ST_IN_PROGRESS,                                "IN_PROGRESS"},
    {UMS_TFM_ST_STOPPED,                                    "STOPPED"},
    {UMS_TFM_ST_PAUSED,                                     "PAUSED"},
    {UMS_TFM_ST_ERROR,                                      "ERROR"},
    {UMS_TFM_ST_COMPLETED,                                  "COMPLETED"},
    {UMS_TFM_ST_LASTVALUE,                                  NULL}
};

/* structure to map transform task state disable reason to string */
static TRANFORM_DISABLE_PROGRESS_MSG f_tfm_disable_reason[]=
{
    {E_MSP_DISABLE_REASON_INVALID,                          NULL},
    {E_MSP_DISABLE_REASON_UNEXPECTED_ERR,                   NULL},
    {E_MSP_DISABLE_REASON_USER_REQUEST,                     NULL},
    {E_MSP_DISABLE_REASON_SMART_CARD_NOT_READY,             "DISABLE_REASON_SMART_CARD_NOT_INSERTED"},
    {E_MSP_DISABLE_REASON_SESSION_ERROR,                    NULL},
    {E_MSP_DISABLE_REASON_DISK_CONFLICT,                    "DISABLE_REASON_DISK_CONFLICT"},
    {E_MSP_DISABLE_REASON_IP_NW_UNAVAILABLE,                NULL},
    {E_MSP_DISABLE_REASON_INIT_FAILED,                      "DISABLE_REASON_PVR_NOT_READY"},
    {E_MSP_DISABLE_REASON_NOT_ENTITLED_XTV,                 "DISABLE_REASON_NOT_ENTITLED_XTV"},
    {E_MSP_DISABLE_REASON_NOT_ENTITLED_PDL,                 "DISABLE_REASON_NOT_ENTITLED_PDL"},
    {E_MSP_DISABLE_REASON_TIME_UNAVAILABLE,                 "DISABLE_REASON_TIME_UNAVAILABLE"},
    {E_MSP_DISABLE_REASON_NOT_IN_PVR_MODE,                  "DISABLE_REASON_PVR_NOT_READY"},
    {E_MSP_DISABLE_REASON_NOT_ENTITLED_SIDELOADING,         "DISABLE_REASON_NOT_ENTITLED_SIDELOADING"},
    {E_MSP_DISABLE_REASON_SMART_CARD_NOT_PAIRED,            "DISABLE_REASON_SMART_CARD_NOT_PAIRED"},
    {E_MSP_DISABLE_REASON_DRM_NOT_READY,                    "DISABLE_REASON_DRM_NOT_READY"},
    {E_MSP_DISABLE_REASON_DRM_SERVER_TIMEDOUT,              NULL},
    {E_MSP_DISABLE_REASON_DRM_SERVER_COMMUNICATION_FAILED,  "DISABLE_REASON_DRM_COMMUNICATION_ERROR"},
    {E_MSP_DISABLE_REASON_DRM_INVALID_CREDENTIALS,          "DISABLE_REASON_DRM_INVALID_CREDENTIALS"},
    {E_MSP_DISABLE_REASON_DRM_SERVER_ERROR,                 "DISABLE_REASON_DRM_SERVER_ERROR"},
    {E_MSP_DISABLE_REASON_DRM_SECURITY_DEVICE_ERROR,        "DISABLE_REASON_DRM_SECURITY_DEVICE_ERROR"},
    {E_MSP_DISABLE_REASON_DRM_ONLINE_REQUIRED,              "DISABLE_REASON_DRM_ONLINE_REQUIRED"}
};

/* structure to map transform task state schedule reason to string */
static TRANFORM_SCHED_PROGRESS_MSG f_tfm_sched_reason[]=
{
    {E_SCHEDULE_REASON_INVALID,                             NULL},
    {E_SCHEDULE_REASON_AWAITING_SOURCE_COMPLETION,          "AWAITING_SOURCE_COMPLETION"},
    {E_SCHEDULE_REASON_AWAITING_CA_VIEWED,                  "AWAITING_PURCHASE"},
    {E_SCHEDULE_REASON_AWAITING_START_TIME,                 NULL}
};

/* structure to map transform task state complete to string */
static TRANSFORM_COMPLETE_PROGRESS_MSG f_tfm_complete_msg[]=
{
    {E_XCONTENT_STATUS_ILLEGAL,     NULL},
    {E_XCONTENT_STATUS_NO_CONTENT,  "NO_CONTENT"},
    {E_XCONTENT_STATUS_PARTIAL,     "COMPLETED_PARTIAL"},
    {E_XCONTENT_STATUS_ALL,         "COMPLETED"},
    {E_XCONTENT_STATUS_CORRUPTED,   "FILE_CORRUPTED"},
    {E_XCONTENT_STATUS_LAST,        NULL}
};

/* structure to map transform task state ERROR reason to string */
static TRANSFORM_ERROR_PROGRESS_MSG f_tfm_error_reason_msg[]=
{
    {TRANSCODE_ERR_SOURCE_FAILED,                           "TRANSCODE_ERR_SOURCE_FAILED"},
    {TRANSCODE_ERR_SOURCE_NOT_FOUND,                        "TRANSCODE_ERR_SOURCE_NOT_FOUND"},
    {TRANSCODE_ERR_CONTENT_NOT_AUTHORISED,                  "TRANSCODE_ERR_CONTENT_NOT_AUTHORISED"},
    {TRANSCODE_ERR_NO_PROGRAM_INFO,                         "TRANSCODE_ERR_NO_PROGRAM_INFO"},
    {TRANSCODE_ERR_DRM_LICENSE_LOCALIZATION_ERROR,          "TRANSCODE_ERR_DRM_LICENSE_LOCALIZATION_ERROR"},
    {TRANSCODE_ERR_DRM_LICENSE_CONTENT_NOT_ENTITLED,       "TRANSCODE_ERR_DRM_LICENSE_CONTENT_NOT_ENTITILED"},
    {TRANSCODE_ERR_DRM_LICENSE_CONTENT_EXPIRED,             "TRANSCODE_ERR_DRM_LICENSE_CONTENT_EXPIRED"},
    {TRANSCODE_ERR_DRM_LICENSE_PLAYBACK_NOT_ALLOWED,        "TRANSCODE_ERR_DRM_LICENSE_PLAYBACK_NOT_ALLOWED"},
    {TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_MISSING,            "TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_MISSING"},
    {TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_INVALID,            "TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_INVALID"},
    {TRANSCODE_ERR_DISK_READ_FAILED,                        NULL},
    {TRANSCODE_ERR_DISK_WRITE_FAILED,                       NULL},
    {TRANSCODE_ERR_DEVICE_FAILED,                           NULL},
    {TRANSCODE_ERR_MW_SHUTDOWN,                             NULL},
    {TRANSCODE_ERR_UNKNOWN,                                 "TRANSCODE_ERR_UNKNOWN"}
};

/* structure to map transform task state suspend reason to string */
static TRANSFORM_SUSPEND_PROGRESS_MSG f_tfm_suspend_reason_msg[]=
{

    {E_SUSPEND_REASON_UNKNOWN,                  NULL},
    {E_SUSPEND_REASON_STOPPED_BY_USER,          "SUSPEND_REASON_STOPPED_BY_USER"},
    {E_SUSPEND_REASON_NON_RETRYABLE_ERROR,      NULL},
    {E_SUSPEND_REASON_STOPPED_RETRY_FAILED,     NULL},
    {E_SUSPEND_REASON_STOPPED_FOR_DELETION,     NULL},
    {E_SUSPEND_REASON_DEFERRED,                 NULL},
    {E_SUSPEND_REASON_RECOVERABLE_ERROR,        NULL},
    {E_SUSPEND_REASON_INSUFFICIENT_CREDIT,      NULL},
    {E_SUSPEND_REASON_IPPV_SLOT_FULL,           NULL},
    {E_SUSPEND_REASON_INSUFFICIENT_DISK_SPACE,  NULL},
    {E_SUSPEND_REASON_ABORTED_BY_USER,          NULL}
};

/* MSP Session Last Error*/
#define TRANSCODE_SESSION_LAST_ERROR            "TRANSCODE_ERR_DECODER_UNAVAILABLE"
#define TRANSFORM_STATE_ARR_SIZE                (sizeof(f_tfm_task_state_map) / sizeof(f_tfm_task_state_map[0]))
#define TRANSFORM_DISABLE_REASON_ARR_SIZE       (sizeof(f_tfm_disable_reason) / sizeof(f_tfm_disable_reason[0]))
#define TRANSFORM_SCHEDULE_REASON_ARR_SIZE      (sizeof(f_tfm_sched_reason) / sizeof(f_tfm_sched_reason[0]))
#define TRANSFORM_TFM_COMPLETE_ARR_SIZE         (sizeof(f_tfm_complete_msg) / sizeof(f_tfm_complete_msg[0]))
#define TRANSFORM_ERROR_REASON_ARR_SIZE         (sizeof(f_tfm_error_reason_msg) / sizeof(f_tfm_error_reason_msg[0]))
#define TRANSFORM_SUSPEND_REASON_ARR_SIZE       (sizeof(f_tfm_suspend_reason_msg) / sizeof(f_tfm_suspend_reason_msg[0]))

static STATUS  MapTranscodeState(ULONG transcode_status, enum UMS_TFM_TransformTaskState *tfm_state);
static STATUS  MapTfmDisableReasonToProgressMsg(MSP_DISABLE_REASON reason, BYTE* progress_msg,ULONG msg_len);
static STATUS  MapTfmSuspendReasonToProgressMsg(MEDIA_SESSION_SUSPEND_REASON reason, BYTE* progress_msg,ULONG msg_len);
static STATUS  MapTfmSchedReasonToProgressMsg(MEDIA_SESSION_SCHEDULE_REASON reason, BYTE* progress_msg,ULONG msg_len);
static STATUS  MapTfmCompleteMsgToProgressMsg(XCONTENT_STATUS reason, BYTE* progress_msg,ULONG msg_len);
static STATUS  MapTfmErrorReasonToProgressMsg(TRANSCODE_ERROR_REASON reason, BYTE* progress_msg,ULONG msg_len);
 /*******************************************************************************
  *  @func MapTranscodeState
  *  @brief function maps transcode status of an item.
  *  @param[in] PcdbSessionHandle- PCDB session handle
  *  @param[in] transcode_status - program id for which transcode status is queried
  *  @param[out] tfm_state - transform state

  * @retval #OK/NOT_OK
 ********************************************************************************/
static STATUS MapTranscodeState(ULONG transcode_status,
                                     enum UMS_TFM_TransformTaskState  *tfm_state)
 {
     STATUS status = OK;
     UMS_TFM_DM_FUNC_ENTRY();

     UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,"transcode_status = %u", transcode_status));

     /* map state here */
     switch(transcode_status)
     {
         case E_SESSION_STATE_QUEUED:
         case E_SESSION_STATE_SCHEDULED:
             *tfm_state = UMS_TFM_ST_NOT_STARTED;
         break;

         case E_SESSION_STATE_ACTIVE:
             *tfm_state = UMS_TFM_ST_IN_PROGRESS;
         break;

         case E_SESSION_STATE_SUSPENDED:
             *tfm_state = UMS_TFM_ST_PAUSED;
         break;

 /*        case
             *tfm_state = UMS_TFM_ST_STOPPED;
         break;

   */      default:
             status = NOT_OK;
             *tfm_state = UMS_TFM_ST_UNDEF;
             UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"Invalid status !"));
         break;
     }

     UMS_TFM_DM_FUNC_EXIT(status);
     return status;
 }
/*******************************************************************************
 *  @func MapTfmDisableReasonToProgressMsg
 *  @brief function maps transcode status of an item.
 *  @param[in] reason - progress message reason
 *  @param[out] progress_msg - progress message

 * @retval #OK/NOT_OK
********************************************************************************/

static STATUS  MapTfmDisableReasonToProgressMsg(MSP_DISABLE_REASON reason,
                                                           BYTE* progress_msg,
                                                           ULONG msg_len)
{
    UBYTE j;
    STATUS status = NOT_OK;

    UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,"reason = %u", reason));
    for(j=0;j<TRANSFORM_DISABLE_REASON_ARR_SIZE;j++)
    {
        if(reason == f_tfm_disable_reason[j].disable_reason)
        {
            if(NULL != f_tfm_disable_reason[j].disable_reason_msg)
            {
                strncpy((char *)progress_msg,(char *)f_tfm_disable_reason[j].disable_reason_msg,msg_len);
            }
            status = OK;
            break;
        }
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}
/*******************************************************************************
 *  @func MapTfmSchedReasonToProgressMsg
 *  @brief function maps transcode status of an item.
 *  @param[in] reason - progress message reason
 *  @param[out] progress_msg - progress message

 * @retval #OK/NOT_OK
********************************************************************************/

static STATUS  MapTfmSchedReasonToProgressMsg(MEDIA_SESSION_SCHEDULE_REASON reason,
                                                         BYTE* progress_msg,
                                                         ULONG msg_len)
 {
     UBYTE j;
     STATUS status = NOT_OK;
     UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,"reason = %u", reason));
     for(j=0;j<TRANSFORM_SCHEDULE_REASON_ARR_SIZE;j++)
     {
         if(reason == f_tfm_sched_reason[j].sched_reason)
         {
             if(NULL != f_tfm_sched_reason[j].sched_reason_msg)
             {
                 strncpy((char *)progress_msg,(char *)f_tfm_sched_reason[j].sched_reason_msg,msg_len);
             }
             status = OK;
             break;
         }
     }
     UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,"status = %u", status));
     return status;
 }

/*******************************************************************************
 *  @func MapTfmCompleteMsgToProgressMsg
 *  @brief function maps transcode status of an item.
 *  @param[in] reason - progress message reason
 *  @param[out] progress_msg - progress message

 * @retval #OK/NOT_OK
********************************************************************************/

static STATUS  MapTfmCompleteMsgToProgressMsg(XCONTENT_STATUS reason,
                                                         BYTE* progress_msg,
                                                         ULONG msg_len)
 {
     UBYTE j;
     STATUS status = NOT_OK;
     UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,"reason = %u", reason));
     for(j=0;j<TRANSFORM_TFM_COMPLETE_ARR_SIZE;j++)
     {
         if(reason == f_tfm_complete_msg[j].complete_status)
         {
             if(NULL != f_tfm_complete_msg[j].complete_status_msg)
             {
                 strncpy((char *)progress_msg,(char *)f_tfm_complete_msg[j].complete_status_msg,msg_len);
             }
             status = OK;
             break;
         }
     }
     UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,"status = %u", status));
     return status;
 }

/*******************************************************************************
 *  @func MapTfmErrorReasonToProgressMsg
 *  @brief function maps transcode status of an item.
 *  @param[in] reason - progress message reason
 *  @param[out] progress_msg - progress message

 * @retval #OK/NOT_OK
********************************************************************************/

static STATUS  MapTfmErrorReasonToProgressMsg(TRANSCODE_ERROR_REASON reason,
                                                        BYTE* progress_msg,
                                                        ULONG msg_len)
{
      UBYTE j;
      STATUS status = NOT_OK;

      UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,"reason = %u", reason));

      for(j=0;j<TRANSFORM_ERROR_REASON_ARR_SIZE;j++)
      {
          if(reason == f_tfm_error_reason_msg[j].error_reason)
          {
              if(NULL != f_tfm_error_reason_msg[j].error_reason_msg)
              {
                  strncpy((char *)progress_msg,(char *)f_tfm_error_reason_msg[j].error_reason_msg,msg_len);
              }
              status = OK;
              break;
          }
      }
      UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"status = %u", status));
      return status;
  }

/*******************************************************************************
 *  @func MapTfmSuspendReasonToProgressMsg
 *  @brief function maps transcode status of an item.
 *  @param[in] reason - progress message reason
 *  @param[out] progress_msg - progress message

 * @retval #OK/NOT_OK
********************************************************************************/

static STATUS  MapTfmSuspendReasonToProgressMsg(MEDIA_SESSION_SUSPEND_REASON reason,
                                                            BYTE* progress_msg,
                                                            ULONG msg_len)
 {
     UBYTE j;
     STATUS status = NOT_OK;
     UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"reason = %u", reason));
     for(j=0;j<TRANSFORM_SUSPEND_REASON_ARR_SIZE;j++)
     {
         if(reason == f_tfm_suspend_reason_msg[j].suspend_reason)
         {
             if(NULL != f_tfm_suspend_reason_msg[j].suspend_reason_msg)
             {
                 strncpy((char *)progress_msg,(char *)f_tfm_suspend_reason_msg[j].suspend_reason_msg,msg_len);
             }
             status = OK;
             break;
         }
     }
     UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"status = %u", status));
     return status;
 }

 /*******************************************************************************
  *  @func   UMS_TFM_DM_Strncpy
  *  @brief Function copies n bytes from src to dst location
  *  @param[in] dst - destination location pointer.
  *  @param[out] src - source location pointer.
  *  @param[out] n - number of characters to copy.

  *  @retval #void
 ********************************************************************************/
void UMS_TFM_DM_Strncpy(char *dst, const char *src, size_t n)
{
    strncpy(dst, src, n);
    dst[n] = '\0'; /* terminator char at the end */
    return;
}

 /*******************************************************************************
  *  @func   UMS_TFM_DM_Atoi
  *  @brief Function coverts ascii string to integer
  *  @param[in] s - pointer to ascii string

  *  @retval #converted int value
 ********************************************************************************/
ULONG UMS_TFM_DM_Atoi(const char *s)
{
     ULONG n;
     bool neg;

     /* skip over tabs and spaces   */
     while((*s == ' ') || (*s == '\t'))
         s++;

     n = 0;
     neg = false;

     if(*s == '-')
     {
         neg = true;
         s++;
     }

     while(*s && (*s >= '0' && *s <= '9'))
     {
         n = n * 10;
         n += ((long)*s - '0');
         s++;
     }

     if(neg)
         n = 0 - n;

     return(n);
}


/*******************************************************************************
 *  @func   UMS_TFM_DM_CreateTransformID
 *  @brief Function formats format id from program id
 *  @param[in] prog_id - transcoded program id.
 *  @param[out] transform_id - formatted transform id.

 *  @retval #OK - on success
            #NOT_OK - on failure
********************************************************************************/
STATUS UMS_TFM_DM_CreateTransformID(ULONG prog_id, char *transform_id)
{
    STATUS status = NOT_OK;

    if(NULL != transform_id)
    {
        /* copy prefix  and program ID to transform id */
        sprintf((char*)transform_id,"%s%u",TFM_ID_PREFIX,prog_id);
        status = OK;
    }

    return (status);
}

 /*******************************************************************************
  *  @func PrepareIndexBasedPCDBQueryDataParam
  *  @brief function gets transcode status of an item.
  *  @param [in] record_prog_id - record prog id for which transcode item prop  is queried
  *  @param [in] indx - index of the transcode item
  *  @param [in] prop_num - property to be queried
  *  @param [in] query_data - query param of pcdb routine

  *@retval #void
 ********************************************************************************/
 void PrepareIndexBasedPCDBQueryDataParam(ULONG record_prog_id,
                                         USHORT indx,
                                         ULONG prop_num,
                                         PCDB_QUERY_DATA *query_data)
 {
     /* prepare input arg */
     query_data->content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
     query_data->ref_type.program_id = record_prog_id;
     query_data->pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
     query_data->data.index = indx;

     /* property to be queried */
     query_data->prop_num = prop_num;
 }

static uint8_t* Print64bitVal(xuint64_t val)
{
    static uint8_t buff[20+1] = {0};
    memset(buff, 0 , sizeof(buff));
    UMS_FMT_FormatXuint64(val, (UMS_String)buff);
    return buff;
}

 /*******************************************************************************
  *  @func UMS_TFM_DM_GetErrorReasonSet
  *  @brief function checks whether error reason set for this transcode.
  *  @param [in] PcdbSessionHandle - pcdb session handle created for search
  *  @param [in] prog_id - program id for which transcode status is queried
  *  @param [in] indx - index of the transcode item
  *  @param [out] error_reason - error reason of the transcode item

  *@retval #OK/NOT_OK
 ********************************************************************************/
STATUS UMS_TFM_DM_GetErrorReasonSet(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                 ULONG record_prog_id,
                                 USHORT indx,
                                 ULONG *error_reason)
 {
     STATUS status = NOT_OK;
     XSTATUS pcdb_status = XSTATUS_ERROR;
     PCDB_QUERY_DATA query_data = {0};
     ULONG l_error_reason = 0u;

     UMS_TFM_DM_FUNC_ENTRY();
     /* get query data param */
     PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_ERROR_REASON, &query_data);

     /* fetching transcode status from PCDB */
     pcdb_status = PCDB_GetPropLongEx(PcdbSessionHandle, &query_data, (XULONG *)&l_error_reason);

     if(XSTATUS_OK == pcdb_status)
     {
         *error_reason = l_error_reason;
         status = OK;
     }

     UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"pcdb_status = 0x%x, l_error_reason = %u !", pcdb_status, l_error_reason));

     return (status);
 }

 /*******************************************************************************
  *  @func UMS_TFM_DM_GetTranscodeState
  *  @brief function gets transcode status of an item.
  *  @param [in] PcdbSessionHandle - pcdb session handle created for search
  *  @param [in] prog_id - program id for which transcode status is queried
  *  @param [in] transcode_status - transcode status of the item

  *@retval #OK/NOT_OK
 ********************************************************************************/
STATUS UMS_TFM_DM_GetTranscodeState(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                         ULONG record_prog_id,
                                         USHORT indx,
                                         enum UMS_TFM_TransformTaskState *tfm_state)
 {
     STATUS status = NOT_OK;
     XSTATUS pcdb_status = XSTATUS_ERROR;
     PCDB_QUERY_DATA query_data = {0};
     ULONG transcode_status = 0u;
     ULONG error_reason = 0u;

     UMS_TFM_DM_FUNC_ENTRY();

     /* get query data param */
     PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_SESSION_STATE, &query_data);

     /* fetching transcode status from PCDB */
     pcdb_status = PCDB_GetPropLongEx(PcdbSessionHandle, &query_data, (XULONG *)&transcode_status);
     UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,"pcdb_status = %u transcode_status=%u", pcdb_status,transcode_status));

     if(XSTATUS_OK == pcdb_status)
     {
         if(E_SESSION_STATE_COMPLETED == transcode_status)
         {
             status = OK;
             /* is error reason present */
             if(OK == UMS_TFM_DM_GetErrorReasonSet(PcdbSessionHandle, record_prog_id, indx, &error_reason))
             {
                 /* TODO: Setting Suspend And Disable Reasons */
                 if(error_reason)
                 {
                     /* transcode is failed */
                     *tfm_state = UMS_TFM_ST_ERROR;
                 }
                 else
                 {
                     *tfm_state = UMS_TFM_ST_COMPLETED;
                 }
             }
             else
             {
                 UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Invalid Error Reason!"));
             }
         }
         else
         {
             /* Map Transcode status to Transform status */
             if(OK == MapTranscodeState(transcode_status, tfm_state))
             {
                 /* creating a transform status is successful */
                 status = OK;
             }
             else
             {
                 UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"MapTranscodeState failed !"));
             }
         }
     }
     else
     {
         UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"prop value retrieval failed for prog_id = %d", record_prog_id));
     }

     UMS_TFM_DM_FUNC_EXIT(status);
     return status;
 }

 /*******************************************************************************
  *  @func UMS_TFM_DM_GetNumTranscodeEntries
  *  @brief function fetches number of transcode entries present for this record id.
  *  @param [in] record_prog_id - record program id
  *  @param [out] num_transcode_ids - number of transcode entries present for this rec prog id

  *  @retval #OK/NOT_OK
 ********************************************************************************/
STATUS UMS_TFM_DM_GetNumTranscodeEntries(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                                 ULONG record_prog_id,
                                                 USHORT *num_transcode_ids)
 {
     STATUS status = NOT_OK;
     XSTATUS pcdb_status = XSTATUS_ERROR;
     PCDB_QUERY_DATA retrieve_count = {0};
     XUSHORT trans_id_count = 0u;

     UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"record_prog_id = %u !", record_prog_id));

     /* input param prepare */
    retrieve_count.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
    retrieve_count.ref_type.program_id = record_prog_id;
    retrieve_count.prop_num = E_PCDB_PROP_TRANSCODE_PROGRAM_ID;
    retrieve_count.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;

     /* Request PCDB for Number of transcode entries */
     pcdb_status = PCDB_GetPropShortEx(PcdbSessionHandle,(PCDB_QUERY_DATA *)&retrieve_count,&trans_id_count);

     if(XSTATUS_OK == pcdb_status)
     {
         *num_transcode_ids = trans_id_count;
         status = OK;
     }

     UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"pcdb_status = 0x%x, trans_id_count = %d!", pcdb_status, trans_id_count));

     return (status);
 }

 /*******************************************************************************
  *  @func UMS_TFM_DM_GetTranscodeID
  *  @brief function fetches transcode id present for this record id in a perticular index.
  *  @param[] PcdbSessionHandle- pcdb session handle
  *  @param[in] record_prog_id - record program id
  *  @param[in] indx - idex from which need to fetch the transcode id
  *  @param[out] transcode_id - transcode id present at the index

  *  @retval #OK/NOT_OK
 ********************************************************************************/
 STATUS UMS_TFM_DM_GetTranscodeID(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                             ULONG record_prog_id,
                                             ULONG indx,
                                             ULONG *transcode_id)
 {
     STATUS status = NOT_OK;
     XSTATUS pcdb_status = XSTATUS_ERROR;
     PCDB_QUERY_DATA query_data = {0};
     XULONG pVal = 0u;

     /* get query data param */
     PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_PROGRAM_ID, &query_data);

     /* query from pcdb */
     pcdb_status = PCDB_GetPropLongEx(PcdbSessionHandle, &query_data, &pVal);

     if(XSTATUS_OK == pcdb_status)
     {
         /* transcode id corresponds to this perticular index */
         *transcode_id = pVal;
         status = OK;
     }

     UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,"pcdb_status = 0x%x, transcode_id = %u !", pcdb_status, *transcode_id));

     return (status);
 }

 /*******************************************************************************
  *  @func UMS_TFM_DM_GetTranscodeFolderName
  *  @brief function fetches transcode folder name present for this record id in a perticular index.
  *  @param[] PcdbSessionHandle- pcdb session handle
  *  @param[in] record_prog_id - record program id
  *  @param[in] indx - idex from which need to fetch the transcode id
  *  @param[out] transcode_folder_name - transcode id present at the index

  *  @retval #OK/NOT_OK
 ********************************************************************************/
 STATUS UMS_TFM_DM_GetTranscodeFolderName(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                                       ULONG record_prog_id,
                                                       ULONG indx,
                                                       UBYTE* transcode_folder_name,
                                                       ULONG len)
 {
     STATUS status = NOT_OK;
     XSTATUS pcdb_status = XSTATUS_ERROR;
     PCDB_QUERY_DATA query_data = {0};

     PCDB_STRING_DATA property_value;
     UMS_TFM_DM_FUNC_ENTRY();

     property_value.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
     property_value.string.plain_string.pString = (XUCHAR*)transcode_folder_name;
     property_value.string.plain_string.string_len = len;

     /* get query data param */
     PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_FOLDER_NAME, &query_data);

     /* query from pcdb */
     pcdb_status = PCDB_GetPropStringEx(PcdbSessionHandle, &query_data, (PCDB_STRING_DATA*)(&property_value));

     if(XSTATUS_OK == pcdb_status)
     {
         status = OK;
     }

     UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,"pcdb_status = 0x%x, transcode_folder_name = %s !", pcdb_status, transcode_folder_name));

     return (status);
 }

 /*******************************************************************************
  *  @func UMS_TFM_DM_GetTranscodeProfileID
  *  @brief function fetches transcode profile id present for this record id in a perticular index.
  *  @param[] PcdbSessionHandle- pcdb session handle
  *  @param[in] record_prog_id - record program id
  *  @param[in] indx - idex from which need to fetch the transcode id
  *  @param[out] transcode_id - transcode id present at the index

  *  @retval #OK/NOT_OK
 ********************************************************************************/
 STATUS UMS_TFM_DM_GetTranscodeProfileID(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                             ULONG record_prog_id,
                                             ULONG indx,
                                             ULONG *profile_id)
 {
     STATUS status = NOT_OK;
     XSTATUS pcdb_status = XSTATUS_ERROR;
     PCDB_QUERY_DATA query_data = {0};
     XULONG pVal = 0u;
     UMS_TFM_DM_FUNC_ENTRY();

     /* get query data param */
     PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_PROFILE_ID, &query_data);

     /* query from pcdb */
     pcdb_status = PCDB_GetPropLongEx(PcdbSessionHandle, &query_data, &pVal);

     if(XSTATUS_OK == pcdb_status)
     {
         /* transcode id corresponds to this perticular index */
         *profile_id = pVal;
         status = OK;
     }

     UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,"pcdb_status = 0x%x, profile_id = %u !", pcdb_status, *profile_id));

     return (status);
 }

 /*******************************************************************************
  *  @func UMS_TFM_DM_PostEvent
  *  @brief Function for posting an event to Engine
  *  @param [in] payload => payload data to be sent
  *  @param [in] payload_size => payload size
  *  @param [in] msg_ev => event number
  *  @retval #NOT_OK => If the event posting failed
  *          #OK => posting success
  ******************************************************************************/
 STATUS UMS_TFM_DM_PostEvent(void *payload,
                                     UBYTE payload_size,
                                     ULONG msg_ev)
 {
     STATUS status = NOT_OK;

     UMS_TFM_DM_FUNC_ENTRY();

     /* Add event to the Application Q */
    if (OS_NO_ERR == OSQEasyPost(payload, payload_size, APP_EV_QUEUE, OSGetTaskID(), APP_TASK, msg_ev))
    {
        status = OK;
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,"ERROR: OSQEasyPost failed !!"));
    }

    /* With feature PPM on transcoding and transfer are handled in PPM task */
#ifdef ENABLE_UNIFIED_PLANNER_SUPPORT
    if (PPM_API_STATUS_OK != PPM_API_PostExtEvent(msg_ev, payload, (ULONG)payload_size))
    {
        status = ERROR;
    }
#endif

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
 }


/*******************************************************************************
   *  @func UMS_TFM_DM_GetTranscodeProgSize
 *  @brief function fetches size of transcoding for perticular index.
 *  @param[in] PcdbSessionHandle- pcdb session handle
 *  @param[in] record_prog_id - record program id
 *  @param[in] indx - idex from which need to fetch the transcode id
 *  @param[out] size - transcode szie present at the index

   *@retval #OK/NOT_OK
  ********************************************************************************/
 STATUS UMS_TFM_DM_GetTranscodeProgSize(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                          ULONG record_prog_id,
                                       ULONG indx,
                                       xuint64_t *size)
  {
      STATUS status = NOT_OK;
      XSTATUS pcdb_status = XSTATUS_ERROR;
      PCDB_QUERY_DATA query_data = {0};
    XI64 pVal;

      UMS_TFM_DM_FUNC_ENTRY();

      /* get query data param */
      PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODED_SIZE, &query_data);

    /* query from pcdb */

    pcdb_status = PCDB_GetPropXI64Ex(PcdbSessionHandle, &query_data, &pVal);

      if(XSTATUS_OK == pcdb_status)
      {
        /* transcode size corresponds to this perticular index */
        *size = u32_to_xuint64_t((uint32_t)pVal.DontUseIt[1],(uint32_t)pVal.DontUseIt[0]);
          status = OK;
      }

      UMS_TFM_DM_FUNC_EXIT(status);

    return (status);
  }

/*******************************************************************************
   *  @func UMS_TFM_DM_GetTranscodeProgDuration
   *  @brief function gets transcode status of an item.
   *  @param [in] PcdbSessionHandle - pcdb session handle created for search
   *  @param [in] prog_id - program id for which transcode status is queried
   *  @param [in] transcode_status - transcode status of the item

   *@retval #OK/NOT_OK
  ********************************************************************************/
STATUS UMS_TFM_DM_GetTranscodeProgDuration(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                                             ULONG record_prog_id,
                                                             USHORT indx,
                                                             ULONG *duration)
{
      STATUS status = NOT_OK;
      XSTATUS pcdb_status = XSTATUS_ERROR;
      PCDB_QUERY_DATA query_data = {0};
      xuint64_t transcode_size = 0u;
      xuint64_t size = 0;
      const xuint64_t multiplier = 1024u;

      UMS_TFM_DM_FUNC_ENTRY();

     /* get query data param */
     PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_DURATION_REAL, &query_data);

    /* querying property value from PCDB */
    pcdb_status = PCDB_GetPropLongEx(PcdbSessionHandle,
                                    &query_data,
                                    (ULONG *)duration);

    if(XSTATUS_OK == pcdb_status)
    {
        status = OK;
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"Get Transcode Duration failed for prog_id = %d", record_prog_id));
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
   *  @func UMS_TFM_DM_GetTranscodePercentage
   *  @brief function gets transcode percentage of an item.
   *  @param [in] PcdbSessionHandle - pcdb session handle created for search
   *  @param [in] prog_id - program id for which transcode status is queried
   *  @param [out] percentage - transcode percentage of the item
   *
   *@retval #OK/NOT_OK
  ********************************************************************************/
STATUS UMS_TFM_DM_GetTranscodePercentage(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                         ULONG record_prog_id,
                                         USHORT indx,
                                         xuint64_t *percentage)
{
      STATUS status = NOT_OK;
      PCDB_QUERY_DATA query_data = {0};
      XULONG transcode_estimated_size = 0u;
      XI64 transcoded_size = {{0}};
      xuint64_t estimated_size_xuint64 = {0};
      xuint64_t kilo = u32_to_xuint64_t(0u, 1024u);
      xuint64_t hundred = u32_to_xuint64_t(0u, 100u);
      xuint64_t transcoded_size_xuint = {{0}};

      UMS_TFM_DM_FUNC_ENTRY();

      do
      {
          *percentage = u64zero;

          /* get query data param */
          PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODED_SIZE, &query_data);

          /* querying property transcoded_size from PCDB */
          if(XSTATUS_OK != PCDB_GetPropXI64Ex(PcdbSessionHandle,
                                              &query_data,
                                              (XI64 *)&transcoded_size))
          {
              UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,
                              "PCDB_GetPropLongEx Failed "));
              break;
          }

          /* prepare input arg */

          PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_PROGRAM_SIZE_KB, &query_data);

          /* querying property transcode_estimated_size from PCDB */
          if(XSTATUS_OK != PCDB_GetPropLongEx(PcdbSessionHandle,
                                              &query_data,
                                              (XULONG *)&transcode_estimated_size))
          {
              UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              __FUNCTION__,"PCDB_GetPropLongEx Failed "));
              break;
          }

          if (transcode_estimated_size == 0u)
          {
              UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,
                                "Estimated size is 0 !! "));
              break;
          }

          /* Convert estimated size from 32bit to 64bit */
          estimated_size_xuint64 = u32_to_xuint64_t(0 , (uint32_t)transcode_estimated_size);

          /* Convert estimated size from KB to Bytes */
          estimated_size_xuint64 = xuint64_t_mult(&estimated_size_xuint64, &kilo);

          UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                          "Estimated size is %s bytes",
                          Print64bitVal(estimated_size_xuint64)));

          /* Convert XI64 to xuint64_t */
          transcoded_size_xuint = u32_to_xuint64_t((uint32_t)transcoded_size.DontUseIt[1],
                                                   (uint32_t)transcoded_size.DontUseIt[0]);

          UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                          "Transcoded size is %s bytes",
                          Print64bitVal(transcoded_size_xuint)));

          /* Round-off to 100 incase transcoded size exceeds estimated size */
          if (xuint64_t_cmp(&transcoded_size_xuint, &estimated_size_xuint64) >= 0)
          {
              *percentage = hundred;
          }
          else
          {
              /* Calculate percentage using
                 Percentage = (Transcoded_size * 100) / Estimated size */
              transcoded_size_xuint = xuint64_t_mult(&transcoded_size_xuint, &hundred);

              *percentage = xuint64_t_div(&transcoded_size_xuint,
                                          &estimated_size_xuint64);

              UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                              "Transcoded Percentage is %s",
                              Print64bitVal(*percentage)));
          }

          status = OK;

      }while(0);

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
   *  @func UMS_DM_GetTranscodeBookingStatus
   *  @brief function gets transcode status of an item.
   *  @param [in] PcdbSessionHandle - pcdb session handle created for search
   *  @param [in] prog_id - program id for which transcode status is queried
   *  @param [out] booking_status - transcode booking status of the item

   *@retval #OK/NOT_OK
  ********************************************************************************/
STATUS UMS_DM_GetTranscodeBookingStatus(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                          ULONG record_prog_id,
                                          USHORT indx,
                                          PCDB_TRANSCODE_BOOKING_STATUS *booking_status)
{
    STATUS status = NOT_OK;

    XSTATUS pcdb_status = XSTATUS_ERROR;
    PCDB_QUERY_DATA query_data = {0};
    PCDB_TRANSCODE_BOOKING_STATUS trans_booking_status = PCDB_TRANSCODE_BOOKING_STATUS_ILLEGAL;

    UMS_TFM_DM_FUNC_ENTRY();

    /* get query data param */
    PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_BOOKING_STATUS, &query_data);

    /* fetching transcode status from PCDB */
    pcdb_status = PCDB_GetPropLongEx(PcdbSessionHandle, &query_data, (XULONG *)&trans_booking_status);

    if(XSTATUS_OK == pcdb_status)
    {
            *booking_status = trans_booking_status;
            status = OK;
    }

    UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                        "prop value Booking status retrieval booking_status = %d and trans_booking_status = %d",
                        *booking_status,trans_booking_status));
    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
   *  @func UMS_DM_PrepareProgressMsg
   *  @brief function gets transcode status of an item.
   *  @param [in] PcdbSessionHandle - pcdb session handle created for search
   *  @param [in] prog_id - program id for which transcode status is queried
   *  @param [out] progress_msg - progress message of transcoded event

   *@retval #OK/NOT_OK
  ********************************************************************************/

STATUS UMS_DM_PrepareProgressMsg(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                          ULONG record_prog_id,
                                          USHORT indx,
                                          BYTE *progress_msg,
                                          ULONG msg_len)
{
    STATUS status = NOT_OK;

    XSTATUS pcdb_status = XSTATUS_ERROR;
    PCDB_QUERY_DATA query_data = {0};
    MEDIA_SESSION_STATE session_status = E_SESSION_STATE_UNDEF ;
    MSP_DISABLE_REASON disable_reason = E_MSP_DISABLE_REASON_INVALID;
    ULONG lastErr = 0;
    PCDB_TRANSCODE_BOOKING_STATUS bookingStatus = PCDB_TRANSCODE_BOOKING_STATUS_ILLEGAL;
    XCONTENT_STATUS contentStatus = E_XCONTENT_STATUS_ILLEGAL;
    TRANSCODE_ERROR_REASON errorReason = TRANSCODE_ERR_SOURCE_FAILED;
    MEDIA_SESSION_SUSPEND_REASON suspend_reason = E_SUSPEND_REASON_UNKNOWN;
    MEDIA_SESSION_SCHEDULE_REASON schedReason = E_SCHEDULE_REASON_INVALID;

    UMS_TFM_DM_FUNC_ENTRY();

    /* get query data param */
    PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_SESSION_STATE, &query_data);

    /* fetching transcode status from PCDB */
    pcdb_status = PCDB_GetPropLongEx(PcdbSessionHandle, &query_data, (XULONG *)&session_status);

    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"pcdb_status = %u session_status=%u", pcdb_status,session_status));

    if(XSTATUS_OK == pcdb_status)
    {
        switch(session_status)
        {
            case E_SESSION_STATE_QUEUED:
            {
                if(OK == MSP_GetProperty(E_MSP_PROP_TRANSCODE_SESSIONS_DISABLED_REASON,&disable_reason))
                {
                    status = MapTfmDisableReasonToProgressMsg(disable_reason,progress_msg,msg_len);
                    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"disable_reason = %u and Progress msg: %s", disable_reason,progress_msg));
                }
                else
                {
                    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"MSP_GetProperty failed "));
                }
                break;
            }
            case E_SESSION_STATE_ACTIVE:
            {
                /* get query data param */
                PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_SESSION_LAST_ERROR, &query_data);

                /* fetching transcode status from PCDB */
                pcdb_status = PCDB_GetPropLongEx(PcdbSessionHandle, &query_data, (XULONG *)&lastErr);
                if(XSTATUS_OK == pcdb_status)
                {
                    if(XSTATUS_TRANSCODE_ERR_DECODER_UNAVAILABLE == lastErr)
                    {
                        strncpy((char *)progress_msg,(char *)TRANSCODE_SESSION_LAST_ERROR,msg_len);
                        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"lastErr = %u and Progress msg: %s", lastErr,progress_msg));
                        status = OK;
                    }
                }
                else
                {
                    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"pcdb_status = %u ", pcdb_status));
                }
                break;
            }
            case E_SESSION_STATE_SUSPENDED:
            {   /* get query data param */
                PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_SUSPEND_REASON, &query_data);

                /* fetching transcode status from PCDB */
                pcdb_status = PCDB_GetPropLongEx(PcdbSessionHandle, &query_data, (XULONG *)&suspend_reason);
                if(XSTATUS_OK == pcdb_status)
                {
                    status = MapTfmSuspendReasonToProgressMsg(suspend_reason,progress_msg,msg_len);
                    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"suspend_reason = %u and Progress msg: %s", suspend_reason,progress_msg));
                }
                else
                {
                    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"pcdb_status = %u ", pcdb_status));
                }
                break;
            }
            case E_SESSION_STATE_SCHEDULED:
            {   /* get query data param */
                PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_MSP_SCHEDULE_REASON, &query_data);

                /* fetching transcode status from PCDB */
                pcdb_status = PCDB_GetPropLongEx(PcdbSessionHandle, &query_data, (XULONG *)&schedReason);
                if(XSTATUS_OK == pcdb_status)
                {
                    status = MapTfmSchedReasonToProgressMsg(schedReason,progress_msg,msg_len);
                    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"schedReason = %u and Progress msg: %s", schedReason,progress_msg));
                }
                else
                {
                    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"pcdb_status = %u ", pcdb_status));
                }
                break;
            }
            case E_SESSION_STATE_COMPLETED:
            {
                if( OK == UMS_DM_GetTranscodeBookingStatus(PcdbSessionHandle,record_prog_id,indx,&bookingStatus))
                {
                    if(PCDB_TRANSCODE_BOOKING_STATUS_FAILED == bookingStatus)
                    {
                        /* get query data param */
                        PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_ERROR_REASON, &query_data);

                        /* fetching transcode status from PCDB */
                        pcdb_status = PCDB_GetPropLongEx(PcdbSessionHandle, &query_data, (XULONG *)&errorReason);
                        if(XSTATUS_OK == pcdb_status)
                        {
                            status = MapTfmErrorReasonToProgressMsg(errorReason,progress_msg,msg_len);
                            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"errorReason = %u and Progress msg: %s", errorReason,progress_msg));
                        }
                        else
                        {
                            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"pcdb_status = %u ", pcdb_status));
                        }
                    }
                    else if(bookingStatus > PCDB_TRANSCODE_BOOKING_STATUS_ILLEGAL &&
                            bookingStatus < PCDB_TRANSCODE_BOOKING_STATUS_LAST)
                    {
                        /* get query data param */
                        PrepareIndexBasedPCDBQueryDataParam(record_prog_id, indx, E_PCDB_PROP_TRANSCODE_CONTENT_PARTIAL_STATUS, &query_data);

                        /* fetching transcode status from PCDB */
                        pcdb_status = PCDB_GetPropLongEx(PcdbSessionHandle, &query_data, (XULONG *)&contentStatus);
                        if(XSTATUS_OK == pcdb_status)
                        {
                            if(E_XCONTENT_STATUS_PARTIAL == contentStatus ||
                                E_XCONTENT_STATUS_ALL == contentStatus )
                            {
                                status = MapTfmCompleteMsgToProgressMsg(contentStatus,progress_msg,msg_len);
                                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"contentStatus = %u and Progress msg: %s", contentStatus,progress_msg));
                            }
                            else
                            {
                                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"Content Status = %u ", contentStatus));
                            }
                        }
                        else
                        {
                            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"pcdb_status = %u ", pcdb_status));
                        }
                    }
                    else
                    {
                        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"Invalid Booking Status = %u ", bookingStatus));
                    }
                }
                else
                {
                    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__," Transcode Booking Status retrieval failed "));
                }
                break;
            }
            default:
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__," Invalid Session Status = %d ",session_status));
                break;
            }
        }
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
   *  @func UMS_DM_MapTfmTaskStateToString
   *  @brief function gets transcode status of an item.
   *  @param [in] state - pcdb session handle created for search
   *  @param [out] progress_msg - progress message of transcoded event

   *@retval #OK/NOT_OK
  ********************************************************************************/

STATUS UMS_DM_MapTfmTaskStateToString(enum UMS_TFM_TransformTaskState state,
                                                 UBYTE* progress_msg,
                                                 ULONG len)
{
    UBYTE i;
    STATUS status = NOT_OK;
    UMS_TFM_DM_FUNC_ENTRY();

    for(i=0;i<TRANSFORM_STATE_ARR_SIZE;i++)
    {
        if(state == f_tfm_task_state_map[i].task_state)
        {
            strncpy((char *)progress_msg,(char *)f_tfm_task_state_map[i].task_state_msg,len);
            status = OK;
            UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__," TFM state = %s", (char *)progress_msg));
            break;
        }
    }
    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}



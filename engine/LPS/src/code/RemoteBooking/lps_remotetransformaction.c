/******************************************************************************
*       Copyright (c) 2014       : CISCO                                      *
*                                                                             *
*           P R O P R I E T A R Y       C O N F I D E N T I A L               *
*******************************************************************************
* The copyright of this document is vested in CVTIPL                  .       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  LPS                                                 *
*  Task/Module Name    :  Remote Transform action Handling Module             *
*  File Name           :  lps_remotetransformaction                           *
*  Author              :  Ashwin N                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with transform action module      *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#include "type.h"
#ifdef FEATURE_SYNC_AND_GO
#include "device.h"
#include <string.h>
#include <stdio.h>

/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"

/* Middleware headers */
#include "apitype.h"
#include "apievent.h"
#include "apicommon.h"
#include "api_srs.h"
#include "api_upnp.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apigui.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apimodem.h"
#include "apidld.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "locator.h"

/* MSP Headers */
#include "mspif.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "sdbm.h"

#include "coredbg.h"

#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_util.h"
#include "lpsapi_manrec.h"
#include "remotebookhelper.h"
#include "lpsapi_remotecdsaction.h"
#include "lpsapi_remotesrsaction.h"
#include "lpsapi_remotetransformaction.h"
#include "lps_config.h"
#include "lps_debug.h"

/* MSP Headers */
#include "mspif.h"
#include "list.h"

/******************************Defines*****************************************/
/* Action desc program id  size */
#define DESC_PROGRAM_ID_FIELD_SIZE 4
/* Action desc profile field size */
#define DESC_PROFILE_ID_FIELD_SIZE 4
/* Action desc program id type size */
#define DESC_PROGRAM_ID_TYPE_FIELD_SIZE 1
/* Action desc QueuePosition  size */
#define DESC_QUEUE_POSITION_FIELD_SIZE 4
/* Action desc book by schedule and transcode */
#define DESC_SRS_BOOKBY_SCHDULE_TRANSCODE_LENGTH 17 /* In Bytes */
/* Action desc book series and transcode */
#define SRS_BOOKBY_SERIESID_TRANSCODE_DESC_LENGTH 28 /* In Bytes */
/* Action desc book series and transcode */
#define SRS_UPDATE_SCHEDULE_DESC_LENGTH 18 /* In Bytes */
/* Actual length of book series and transcode */
#define SRS_SERIES_TRANSCODE_ACTUAL_PAYLOAD_LENGTH 24 /* In Bytes */
/* Event locator desc length */
#define DESC_SRS_EVENT_LOC_DESC_LENGTH 8 /* In Bytes */
/* Action desc booking type size */
#define DESC_BOOKING_TYPE_FIELD_SIZE 1
/* Srs Booking type defines */
#define DESC_SRS_BOOKING_TYPE_MASK (0xC0)
#define BITS_PER_UBYTE (8)
#define BOOKING_TYPE_DESC_SIZE (2)

/* Max supported transcode profile value is derived from xtv define */
#define MAX_NO_PROPERTY_DESCRIPTOR             (0x03)
#define VALID_CURRENT_PROP_LIST_SIZE           (0x01)
#define SUPPORTED_PROP_LIST_SIZE               (0x01)
#define ILLEGAL_PROFILE_ID                     (0X00)
#define INVALID_LIST_SIZE                      (0X00)

#define DBP_INVALID_TRANS_ID                   (0X00)
#define INVALID_VIEW_HANDLE     (0)
/****************************Enumurations**************************************/
/*Update schedule actions for series transform actions*/
typedef enum _TRANSFORM_UPDATE_ACTION
{
    TRANSFORM_UPDATE_ACTION_NONE = 0,
    TRANSFORM_UPDATE_ACTION_ADD_SIGNUP,
    TRANSFORM_UPDATE_ACTION_DEL_SIGNUP,

}TRANSFORM_UPDATE_ACTION;

typedef enum _PROFILE_LIST_STATUS
{
    PROFILE_LIST_STATUS_EQUAL = 0x0,
    PROFILE_LIST_STATUS_UPDATED = 0x1,
    PROFILE_LIST_STATUS_INVALID = 0x2,
}PROFILE_LIST_STATUS;
/****************************Structures****************************************/
typedef struct _PROFILE_ID_LIST
{
    UBYTE num_of_profiles;
    ULONG transcode_profile_ids[MAX_TRANSCODE_PROFILES];
}PROFILE_ID_LIST;

typedef struct _SRS_PROPERTY_DESCRIPTOR_DATA
{
    USHORT descriptor_id;
    USHORT length;
    union
    {
        PROFILE_ID_LIST profile_list;
        UBYTE booking_save_option;
    }data;
}SRS_PROPERTY_DESCRIPTOR_DATA;

typedef struct _SRS_UPDATE_INFO
{
    TRANSFORM_UPDATE_ACTION action;
    ULONG transcode_profile_id;
    XTV_TRANSCODE_EVENT_DELETE_OPTION booking_save_option;
}SRS_UPDATE_INFO;

/* Session filter */
typedef struct _SESSION_LIST_FILTER
    {
        SESSION_FILTER  filter_type;
        SESSION_SORT_ORDER  sort_order;
        ULONG session_type;
    }SESSION_LIST_FILTER;


static MSP_VIEW_HANDLE f_set_position_view_handle = INVALID_VIEW_HANDLE;

/***************************Static API declarations****************************/
static UBYTE MapErrorStatusToUpnpStatus(_in_ STATUS xstatus);

static XSTATUS DeleteTrascodeEventFromCatalog(_in_ ULONG xtv_prog_id);

static UBYTE MapSessionReorderStatusToUpnpStatus(_in_ UBYTE* status);

static UBYTE MapSeriesTranscodeErrorStatusToUpnpStatus(_in_ XSTATUS xstatus);

static UBYTE MapTranscodeBookingStatusToSrsStatus(_in_ STATUS status);

static STATUS GetSessionIdFromProgramId(_in_ XULONG source_prog_id,
    _out_ MEDIA_SESSION_HANDLE* session_handle);

static STATUS ParseScheduleBookAndTranscodeDesc(
    _in_ UBYTE* srs_desc,_in_ USHORT desc_length,_out_ LOCATOR* evt_locator,
    _out_ XTV_BOOKING_TYPE* booking_type,_out_ ULONG* profile_id);

static STATUS ParseSeriesTranscodeBookDesc(_in_ UBYTE *srs_desc,
    _in_ USHORT desc_length,_out_ SRS_SERIES_BOOKING_PAYLOAD *cmd_payload,
    _out_ PROFILE_ID_LIST* profile_id);

static UBYTE ParseUpdateScheduleDesc(_in_ UBYTE *srs_desc,
    _in_ USHORT desc_length,_out_ SRS_UPDATE_INFO *srs_update_info,
    _out_ ULONG* series_id);

static PROFILE_LIST_STATUS CompareProfileIdList(_in_ PROFILE_ID_LIST* src_profile_list,
    _in_ PROFILE_ID_LIST* desc_profile_list, _out_ ULONG* profile_id);

static UBYTE ValidateSrsPropertyList(PROFILE_ID_LIST* srs_profile_list,ULONG signup_id);

static UBYTE ProcessPropertyDescriptorInfo(
    _in_ SRS_PROPERTY_DESCRIPTOR_DATA* srs_current_list,
    _in_ SRS_PROPERTY_DESCRIPTOR_DATA* srs_new_list,
    _in_ UBYTE new_list_size,_out_ SRS_UPDATE_INFO* update_info);

static void ParsePropertyDescriptorInfo(_in_ UBYTE **srs_desc,
    _out_ SRS_PROPERTY_DESCRIPTOR_DATA* srs_descriptor_list,
    _out_ UBYTE* descriptor_list_size);

static BOOLEAN IsFeatureSyncAndGoAuthorized( void );

static STATUS GetSessionList(_in_ SESSION_LIST_FILTER* list_filter,
                             _out_ MSP_VIEW_HANDLE *view_handle, _in_out_ List list);

static MSP_STATUS CreateSessionViewHandle (_in_ SESSION_LIST_FILTER* list_filter,
    _out_ MSP_VIEW_HANDLE *view_handle,_out_ BOOL* reording_allowed);

static MSP_STATUS SetSessionPosition(_in_ MEDIA_SESSION_HANDLE media_session_handle,
    _in_ ULONG new_position,_in_ ULONG user_data);

static XSTATUS BookTranscodeEvent(_in_ LOCATOR *src_event_loc,
    _in_ XULONG profile_id,_out_ LOCATOR *transcode_event_loc);

static STATUS DestroyTranscodeSession(_in_ MEDIA_SESSION_HANDLE session_handle);

static XBOOL IsRemoteTransformAllowed (_in_ LOCATOR *xtv_event_loc);

/*************************End of Static API declarations***********************/

STATUS LPS_API_REMOTETRANSFORMACTION_ProcessTransferStartRequest(
    _in_ PL_REQUEST_START_CONTENT_TRANSFER *payload)
{
    STATUS status = ERROR;
    MSP_STATUS msp_status = MSP_STATUS_ERR;
    BOOLEAN is_authorized = FALSE;
    MEDIA_SESSION_HANDLE session_handle = INVALID_HANDLE_VALUE;
    SESSION_INIT_INFO   session_init_info = {0};
    REMOTE_ACTION_IDENTIFIER remote_action_identifier = {0};

    is_authorized = IsFeatureSyncAndGoAuthorized();

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_REMOTETRANSFORMACTION_ProcessTransferStartRequest ",
        "is_authorized = %d", is_authorized));
    if (is_authorized == TRUE)
    {
        if ( (payload->content_id != NULL) && (payload->context_id != CONTEXT_ID_INVALID) )
        {
            session_init_info.session_type = E_TRANSFER_MEDIA_SESSION;

            memcpy((UBYTE *)session_init_info.type.transfer.src_content_identifier,
                (UBYTE *)payload->content_id, EPGE_MAX_LOCATOR_URI_LENGTH);
            session_init_info.type.transfer.context_id = payload->context_id;
            session_init_info.type.transfer.offset = payload->offset;

            msp_status = MSP_CreateSession(&session_init_info, 0, &session_handle);

            if ((MSP_STATUS_OK == msp_status) || (MSP_STATUS_ASYNC == msp_status))
            {
                status = OK;
            }
        }
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_REMOTETRANSFORMACTION_ProcessTransferStartRequest",
            ": Setting the error code with the core"));
        remote_action_identifier.context_id = payload->context_id;
        APIRemoteActionUpdateError(FEATURE_ID_SYNC_AND_GO, &remote_action_identifier,
                                   REMOTE_ACTION_ERROR_FEATURE_DISABLED);
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_REMOTETRANSFORMACTION_ProcessTransferStartRequest",
        ": returns status = %d", status));
    return status;
}

/*******************************************************************************
*       External Function Definitions - CDS TRANSFORM ACTIONS                  *
*******************************************************************************/
UBYTE LPS_API_REMOTETRANSFORMACTION_ProcessTrancodeObject(_in_ void *payload,
    _in_ USHORT desc_length,_out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc)
{
    UBYTE ret_val = ACTION_FAILED;
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG transcode_profile_id = ILLEGAL_PROFILE_ID;
    XULONG source_prog_id = XPROGRAM_ID_ILLEGAL;
    LOCATOR xtv_src_event_loc = {0};
    LOCATOR xtv_transcode_event_loc = {0};

    UBYTE *desc_buff = (UBYTE*)payload;

    if (NULL == desc_buff)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "LPS_API_REMOTETRANSFORMACTION_ProcessTrancodeObject: ",
                 " NULL payload descriptor "));
        return ACTION_FAILED;
    }

    /* Transform actions are not processed,If feature is not enabled*/
    if (FALSE == IsFeatureSyncAndGoAuthorized())
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 " LPS_API_REMOTETRANSFORMACTION_ProcessTrancodeObject: ",
                 " Feature not supported "));
        ret_val = INVALID_REQUEST;
    }
    else if (!LPSCONFIG_IsTimeAvailable(GMT_TIME | LOCAL_TIME))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "LPS_API_REMOTETRANSFORMACTION_ProcessTrancodeObject: ",
                        " System time is not available"));
        ret_val = TIME_NOT_AVAILABLE;
    }
    else
    {
        /*** CDS Action Book an item for transcode descriptor*************/
        /**  Descriptor field name                                  Length
          * ---------------------------------------------------------------
          *  Program id/Object id                                   4 Bytes
          *  Profile ID(Transcoding profile id)                     4 Bytes
          *  Reserved for future                                    1 Byte
          */
        GET_ULONG_FROM_BE_PAYLOAD(source_prog_id, desc_buff);
        GET_ULONG_FROM_BE_PAYLOAD(transcode_profile_id, desc_buff);
        desc_length -= (DESC_PROGRAM_ID_FIELD_SIZE + DESC_PROFILE_ID_FIELD_SIZE);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " BookTrancodeObject", ": source_prog_id[%ld],"
                  " transcode_profile_id[%ld],action_desc->desc_length[%d]",
                    source_prog_id, transcode_profile_id, desc_length));

        xtv_src_event_loc.loc.xtv_prog_id = source_prog_id;
        xtv_src_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;

        xstatus = BookTranscodeEvent(&xtv_src_event_loc,
            transcode_profile_id, &xtv_transcode_event_loc);

        /*If session creation is successful/already session is created,
          update the action descriptor to notify the transcode program id
          to upnp plugin*/
        if (XSTATUS_OK == xstatus)
        {
            action_desc->program_id = xtv_transcode_event_loc.loc.xtv_prog_id;
        }
        else
        {
            /*If session creation is not successful, corresponding transcode
            booking entry will be deleted from xcatalog */
            if (XPROGRAM_ID_ILLEGAL != xtv_transcode_event_loc.loc.xtv_prog_id)
            {
                DeleteTrascodeEventFromCatalog(xtv_transcode_event_loc.loc.xtv_prog_id);
            }
        }
        /* Maps the xtv status/error to corresponding upnp status */
        ret_val = MapErrorStatusToUpnpStatus(xstatus);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             " LPS_API_REMOTETRANSFORMACTION_ProcessTrancodeObject:",
             " ret_val[%d]", ret_val));

    LPS_FUNC_EXIT((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                   " LPS_API_REMOTETRANSFORMACTION_ProcessTrancodeObject:",
                   " Exit"));
    return ret_val;
}

UBYTE LPS_API_REMOTETRANSFORMACTION_ProcessCancelTrancodeObject(_in_ void *payload,
    _in_ USHORT desc_length)
{
    UBYTE ret_val = ACTION_FAILED;
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    LOCATOR xtv_event_locator = {0};
    XULONG source_prog_id = XPROGRAM_ID_ILLEGAL;
    MEDIA_SESSION_HANDLE session_handle = INVALID_HANDLE_VALUE;
    LPS_TRANSCODE_STATE transcode_state = LPS_TRANSCODE_STATE_NONE;
    UBYTE *desc_buff = (UBYTE*)payload;
    ULONG session_type = E_UNDEFINED_MEDIA_SESSION;

    if (NULL == desc_buff)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_ProcessCancelTrancodeObject: ",
                        " NULL payload descriptor "));
        return ACTION_FAILED;
    }

    if (FALSE == IsFeatureSyncAndGoAuthorized())
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_ProcessCancelTrancodeObject:",
                        " Feature not supported "));
        ret_val = INVALID_REQUEST;
    }

    if (INVALID_REQUEST != ret_val)
    {
        GET_ULONG_FROM_BE_PAYLOAD(source_prog_id, desc_buff);
        desc_length -= DESC_PROGRAM_ID_FIELD_SIZE;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_ProcessCancelTrancodeObject:",
                  " xtv_prog_id[%ld],desc_length[%d]", source_prog_id, desc_length));

        status = GetSessionIdFromProgramId(source_prog_id, &session_handle);

        if ((status == OK) && (INVALID_HANDLE_VALUE != session_handle))
        {
            status = MSP_GetMediaSessionProperty(session_handle, E_SESSION_PROP_TYPE, &session_type);

            switch (session_type)
            {
            case E_TRANSCODE_MEDIA_SESSION:
                status = DestroyTranscodeSession(session_handle);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DestroyTranscodeSession", " status [%ld]", status));
            break;

            case E_TRANSFER_MEDIA_SESSION:  /* No break*/
            case E_UNDEFINED_MEDIA_SESSION: /* No break*/

            default:
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MSP_DestroySession",
                    " not supported session_type [%ld]", session_type));
                status = ERROR;
                    break;
            }
        }
        else
        {
            /* Even if the session is unavailable,The already booked transcode
               entry from xcatalog has to be removed,if the content is faild.
               else not*/
            xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_event_locator.loc.xtv_prog_id = source_prog_id;

            xstatus = LPS_API_GetSideloadState(&xtv_event_locator,
                                TRANSCODE_STATE, (USHORT *)&transcode_state);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "LPS_API_GetSideloadState ",
                     " xstatus = [%ld] transcode_status_info = [%ld]", xstatus, transcode_state));

            if ((XSTATUS_OK == xstatus) && (transcode_state == LPS_TRANSCODE_STATE_FAILED))
            {
                status = (STATUS)DeleteTrascodeEventFromCatalog(xtv_event_locator.loc.xtv_prog_id);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                         "DeleteTrascodeEventFromCatalog", " status[%d]", status));
            }
            else
            {
                status = ERROR;
            }
        }
        /* Maps the  status/error to corresponding upnp status*/
        ret_val = MapErrorStatusToUpnpStatus(status);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             " LPS_API_REMOTETRANSFORMACTION_ProcessCancelTrancodeObject: ",
             " ret_val[%d]", ret_val));

    return ret_val;
}

UBYTE LPS_API_REMOTETRANSFORMACTION_ProcessDeleteResource(_in_ void *payload,
    _in_ USHORT desc_length)
{
    UBYTE ret_val = ACTION_FAILED;
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG xtv_prog_id = XPROGRAM_ID_ILLEGAL;
    UBYTE transform_id_type = XPROGRAM_ID_ILLEGAL;
    UBYTE *desc_buff = (UBYTE*)payload;

    if (NULL == desc_buff)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_ProcessDeleteResource: ",       \
                        " NULL payload descriptor "));
        return ACTION_FAILED;
    }

    if (FALSE == IsFeatureSyncAndGoAuthorized())
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_ProcessDeleteResource: ",
                        " Feature not supported "));
        ret_val = INVALID_REQUEST;
    }

    if (INVALID_REQUEST != ret_val)
    {
        /** Gets the tranform id type
            Program ID Type 00 - Transcoded item
            Program ID Type 01 - Recorded item (Not Supported)**/
        GET_UBYTE_FROM_PAYLOAD(transform_id_type, desc_buff);
        GET_ULONG_FROM_BE_PAYLOAD(xtv_prog_id, desc_buff);
        desc_length -= (DESC_PROGRAM_ID_FIELD_SIZE + DESC_PROGRAM_ID_TYPE_FIELD_SIZE);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_ProcessDeleteResource: ",
                  " xtv_prog_id[%ld],transform_id_type[%d]", xtv_prog_id,
                    transform_id_type));

        xstatus = DeleteTrascodeEventFromCatalog(xtv_prog_id);

        /* Maps the  status/error to corresponding upnp status*/
        ret_val = MapErrorStatusToUpnpStatus(xstatus);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_REMOTETRANSFORMACTION_ProcessDeleteResource",
        " ret_val[%d]", ret_val));

    return ret_val;
}

UBYTE LPS_API_REMOTETRANSFORMACTION_ProcessGetTranscodeQueuePosition(_in_ void *payload,
    _in_ USHORT desc_length,_out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc)
{
    STATUS status = ERROR;
    ULONG queue_position = 0;
    UBYTE ret_val = ACTION_FAILED;
    List transcode_session_list ={0};
    SESSION_LIST_FILTER list_filter = {0};
    XULONG source_prog_id = XPROGRAM_ID_ILLEGAL;
    MEDIA_SESSION_HANDLE session_handle = INVALID_HANDLE_VALUE;
    MSP_VIEW_HANDLE view_handle = 0;
    UBYTE *desc_buff = (UBYTE*)payload;

    if (NULL == desc_buff)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_ProcessGetTranscodeQueuePosition: ",
                        " NULL payload descriptor "));
        return ACTION_FAILED;
    }

    if (FALSE == IsFeatureSyncAndGoAuthorized())
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_ProcessGetTranscodeQueuePosition: ",
                        " Feature not supported "));
        ret_val = INVALID_REQUEST;
    }

    if (INVALID_REQUEST != ret_val)
    {
        /*** Descriptor of Get transcode position *************************/
        /**  Descriptor field name                                  Length
          * ---------------------------------------------------------------
          *  Program id/Object id                                   4 Bytes
          */

        GET_ULONG_FROM_BE_PAYLOAD(source_prog_id, desc_buff);
        desc_length -= DESC_PROGRAM_ID_FIELD_SIZE;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_REMOTETRANSFORMACTION_ProcessGetTranscodeQueuePosition:",
                  " xtv_prog_id[%ld],desc_length[%d]", source_prog_id, desc_length));

        status = GetSessionIdFromProgramId(source_prog_id, &session_handle);

        if ((status == OK) && (INVALID_HANDLE_VALUE != session_handle))
        {
            /* Gets the session position from transcode Queue */
            if (MSP_STATUS_OK == MSP_GetMediaSessionProperty(session_handle,
                E_SESSION_PROP_LIST_POSN, &queue_position))
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MSP_GetMediaSessionProperty",
                    " : status[%d],queue_position[%d]", status, queue_position));

                /* Gets the no of Items from transcode session Queue */
                list_filter.filter_type = E_FILTER_CLIENT_ALL_SESSIONS;
                list_filter.sort_order = E_SORT_LIST_POSN;
                list_filter.session_type = E_TRANSCODE_MEDIA_SESSION;
                transcode_session_list = List_New();
                status = GetSessionList(&list_filter, &view_handle, transcode_session_list);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetSessionList", ": status[%d]",status));

                if (status == MSP_STATUS_OK)
                {
                    action_desc->queue_position = queue_position;
                    action_desc->queue_size = List_GetNumberOfItems(transcode_session_list);
                    MSP_DestroySessionViewHandle(view_handle);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Queue Position", "[%d],QueueSize[%d]",                  \
                        action_desc->queue_position, action_desc->queue_size));
                }
                List_Delete(transcode_session_list);
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    " LPS_API_REMOTETRANSFORMACTION_ProcessGetTranscodeQueuePosition:",
                    "Failed to get media sesion property for E_SESSION_PROP_LIST_POSN"));
                status = ERROR;
            }
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_ProcessGetTranscodeQueuePosition:",
                "status[%d],session_handle[%d]",status, session_handle));
            status = MSP_STATUS_INVALID_HANDLE;
        }

        /* Maps the  status/error to corresponding upnp status*/
        ret_val = MapErrorStatusToUpnpStatus(status);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_REMOTETRANSFORMACTION_ProcessGetTranscodeQueuePosition",
        " ret_val[%d]", ret_val));
    return ret_val;
}

UBYTE LPS_API_REMOTETRANSFORMACTION_ProcessSetTranscodeQueuePosition(_in_ void *payload,
    _in_ USHORT desc_length,_out_ CDS_ACTION_DESCRIPTOR_DATA* action_desc)
{
    STATUS status = ERROR;
    UBYTE ret_val = ACTION_FAILED;
    ULONG new_position = 0;
    ULONG msp_status = ERROR;
    XULONG source_prog_id = XPROGRAM_ID_ILLEGAL;
    MEDIA_SESSION_HANDLE session_handle = INVALID_HANDLE_VALUE;
    UBYTE *desc_buff = (UBYTE*)payload;

    if (NULL == desc_buff)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_ProcessSetTranscodeQueuePosition: ",
                        " NULL payload descriptor "));
        return ACTION_FAILED;
    }

    if (FALSE == IsFeatureSyncAndGoAuthorized())
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_ProcessSetTranscodeQueuePosition: ",
                        " Feature not supported "));
        ret_val = INVALID_REQUEST;
    }

    if (INVALID_REQUEST != ret_val)
    {
        /*** Descriptor of Set transcode position *************************/
        /**  Descriptor field name                                  Length
          * ---------------------------------------------------------------
          *  Program ID(Booking id of transcode item)               4 Bytes
          *  Queue_position                                         4 Bytes
          */

        GET_ULONG_FROM_BE_PAYLOAD(source_prog_id, desc_buff);
        desc_length -= DESC_PROGRAM_ID_FIELD_SIZE;

        GET_ULONG_FROM_BE_PAYLOAD(new_position, desc_buff);
        desc_length -= DESC_QUEUE_POSITION_FIELD_SIZE;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 " LPS_API_REMOTETRANSFORMACTION_ProcessSetTranscodeQueuePosition:",
                 " xtv_prog_id[%ld], desc_length[%d]",
                    source_prog_id, desc_length));

        status = GetSessionIdFromProgramId(source_prog_id, &session_handle);

        if ((status == OK) && (INVALID_HANDLE_VALUE != session_handle))
        {
            msp_status = SetSessionPosition(session_handle,
                new_position, action_desc->private_data);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     " LPS_API_REMOTETRANSFORMACTION_ProcessSetTranscodeQueuePosition:",
                     " status[%d], session_handle[%d]",status, session_handle));
        }

        /* Maps the  status/error to corresponding upnp status*/
        ret_val = MapErrorStatusToUpnpStatus(msp_status);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "MapErrorStatusToUpnpStatus", " ret_val[%d]", ret_val));
    return ret_val;
}

STATUS LPS_API_REMOTETRANSFORMACTION_NotifyTransformActionStatus(
    _in_ CDS_ACTION_DESCRIPTOR_DATA* action_desc)
{
    STATUS status = ERROR;
#if !defined(FEATURE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)
    if (NULL == action_desc)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 " LPS_API_REMOTETRANSFORMACTION_NotifyTransformActionStatus: ",
                 " NULL descriptor "));
        return status;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             " LPS_API_REMOTETRANSFORMACTION_NotifyTransformActionStatus",   \
             " action_id[%ld], private_data[%ld], action_status[%ld]", action_desc->action_id,              \
             action_desc->private_data, action_desc->action_status));

    switch(action_desc->action_id)
    {
        case CDS_ACTION_TFM_SET_TRANSCODE_POSITION:
        {
            MapSessionReorderStatusToUpnpStatus(&action_desc->action_status);
            status = OK;
        }
        break;

        case CDS_ACTION_TFM_GET_TRANSCODE_POSITION: /* No break: Fall through*/
        default:
            break;
    }
    /* Notify Action status to CD-Application */
    status = LPS_API_REMOTECDSACTION_ConstructAndNotifyActionReply(action_desc);
#endif

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_REMOTETRANSFORMACTION_NotifyTransformActionStatus",
        " status[%d]", status));

    return status;
}

XSTATUS LPS_API_REMOTETRANSFORMACTION_CreateTranscodeSession(
    _in_ LOCATOR *src_event_loc, _in_ XULONG profile_id,_out_ LOCATOR *transcode_event_loc)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    MEDIA_SESSION_HANDLE session_handle = INVALID_HANDLE_VALUE;
    CLIENT_SESSION_SETTINGS client_session_settings = {0};
    SESSION_INIT_INFO session_init_info = {0};
    MSP_STATUS msp_status = MSP_STATUS_ERR;
    STATUS status = OK;

    if (NULL == src_event_loc || NULL == transcode_event_loc)
    {
       LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_CreateTranscodeSession: ",
                        " Invalid param"));
        return xstatus;
    }

    CLIENT_GetDefaultSessionSettings (&client_session_settings);

    session_init_info.session_type  = E_TRANSCODE_MEDIA_SESSION;
    status |=
        LPS_API_UTIL_GetContentIdentifierFromProgramId(src_event_loc->loc.xtv_prog_id,
                                                       session_init_info.type.transcode.src_content_identifier);

    status |=
        LPS_API_UTIL_GetContentIdentifierFromProgramId(transcode_event_loc->loc.xtv_prog_id,
                                                       session_init_info.type.transcode.dest_content_identifier);

    session_init_info.type.transcode.profile_id = profile_id;
    session_init_info.type.transcode.start_type = client_session_settings.start_type;
    session_init_info.type.transcode.queue_option = client_session_settings.queue_option;

    /* Second argument is Session context handle and is currently not supported, pass 0 */
    msp_status = MSP_CreateSession(&session_init_info, 0, &session_handle);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " MSP_CreateSession ", "status[%d],session_handle[%ld]",
                msp_status, session_handle));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_CreateTranscodeSession",
        " xstatus[%d]", xstatus));
    return ((msp_status == MSP_STATUS_OK )||(msp_status == MSP_STATUS_ASYNC)) ? XSTATUS_OK : XSTATUS_ERROR;
}

XSTATUS LPS_API_REMOTETRANSFORMACTION_DestroyAllSessions(
        _in_ MEDIA_SESSION_TYPE session_type, _in_ MEDIA_SESSION_DESTROY_OPTION destroy_option)
{
    SESSION_LIST_FILTER session_list_filter = {0};
    MEDIA_SESSION_HANDLE session_handle = INVALID_HANDLE_VALUE;
    List session_list = 0;
    ULONG session_list_size = 0;
    ULONG session_index = 0;
    MSP_VIEW_HANDLE view_handle = 0;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTETRANSFORMACTION_DestroyAllSessions: ",
                        " session_type = %d, destroy_option = %d", session_type, destroy_option));

    session_list_filter.filter_type = E_FILTER_CLIENT_ALL_SESSIONS;
    session_list_filter.session_type = session_type;

    if (OK == GetSessionList(&session_list_filter, &view_handle, session_list))
    {
        session_list_size = List_GetNumberOfItems(session_list);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPS_API_REMOTETRANSFORMACTION_DestroyAllSessions",
                        ":  session_list_size = %d", session_list_size));
        if (session_list_size > 0)
        {
            for (session_index = 0; session_index < session_list_size; session_index++)
            {
                session_handle = (MEDIA_SESSION_HANDLE)List_GetDataAtIndex(session_list,
                    session_index);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_REMOTETRANSFORMACTION_DestroyAllSessions ",
                    ": session_handle = %ld", session_handle));
                if (session_handle != INVALID_HANDLE_VALUE)
                {
                    MSP_DestroySession(session_handle, destroy_option);
                }
            }
        }
        MSP_DestroySessionViewHandle(view_handle);
        List_Delete(session_list);
        xstatus = XSTATUS_OK;
    }

    return xstatus;
}

XSTATUS LPS_API_REMOTETRANSFORMACTION_HandleXTVTranscodeSeriesNotification(
    XPROGRAM_ID prog_id)
    {
        XBOOL is_transcode = FALSE;
        XSTATUS xstatus = XSTATUS_ERROR;
        LOCATOR xtv_src_locator = {0};
        LOCATOR transcode_event_loc = {0};
        LPS_TRANSCODE_EVENT_PROPERTY transcode_property = {0};
        XSIGNUP_HANDLE collection_signup_handle = {0};
        XTV_COLLECTION_TYPE collection_type = XTV_COLLECTION_TYPE_SERIES;

        transcode_event_loc.loc.xtv_prog_id = prog_id;
        transcode_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_REMOTETRANSFORMACTION_HandleXTVTranscodeSeriesNotification",
            " prog_id[%ld]",prog_id));

        if ((xstatus = (LPS_API_GetTranscodeEventProperty(&transcode_event_loc,
                    &transcode_property))) != XSTATUS_OK)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_GetTranscodeEventProperty: ",
                "xstatus[%d],profile_id[%ld],source_prog_id[%ld]",xstatus, transcode_property.profile_id,
                transcode_property.source_id));
        }

        else
        {
            xtv_src_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_src_locator.loc.xtv_prog_id = transcode_property.source_id;

            if ((xstatus =(LPS_API_XSignupGetSignupHandleFromXtvLocator(&xtv_src_locator,
                 &collection_type, &collection_signup_handle)) != XSTATUS_OK) ||
                 (collection_signup_handle.id == ILLEGAL_XSIGNUP_ID))
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "XTVSIGNUP_GetSignupHandleFromXtvLocator: ",
                    " xstatus[%d],collection_type[%d],signupid[%ld]",xstatus, collection_type,
                    collection_signup_handle.id));
            }
            else if ((xstatus =(LPS_API_XSignupGetBooleanProperty(collection_signup_handle.id,
                       XTV_COLLECTION_TYPE_SERIES, XTV_PROP_IS_TRANSCODE,
                       &is_transcode)) != XSTATUS_OK) || (is_transcode != XTRUE))
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XSignupGetBooleanProperty:,",
                    "xstatus[%d],is_transcode[%d]", xstatus, is_transcode));
            }

            else
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_REMOTETRANSFORMACTION_HandleXTVTranscodeSeriesNotification: ",
                    "profile_id[%ld],source_prog_id[%ld], transcode_prog_id[%ld]",
                    transcode_property.profile_id,                                \
                    transcode_property.source_id,                            \
                    transcode_event_loc.loc.xtv_prog_id));


                xstatus = LPS_API_REMOTETRANSFORMACTION_CreateTranscodeSession(
                    &xtv_src_locator, transcode_property.profile_id, &transcode_event_loc);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_REMOTETRANSFORMACTION_HandleXTVTranscodeSeriesNotification ",
                    " xstatus[%d]", xstatus));

            }
        }
        return xstatus;
    }


/*************************END OF CDS TRANSFORM ACTIONS*************************/

/*******************************************************************************
*       External Function Definitions - SRS TRANSFORM ACTIONS                  *
*******************************************************************************/

STATUS LPS_REMOTETRANSFORMACTION_ProcessScheduleBookAndTranscodeRequest(
    _in_ UBYTE *payload,_in_ USHORT desc_length, _in_ ULONG private_data)
{
    UBYTE action_status = SRS_ERR_CODE_ACTION_FAILED;
#if !defined(FEATURE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR src_locator ={0};
    LOCATOR src_xtv_event_loc = {0};
    LOCATOR transcode_event_locator ={0};
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    ULONG srs_error_code = SRS_ERR_CODE_ACTION_FAILED;
    ULONG xtv_prog_id = XPROGRAM_ID_ILLEGAL;
    ULONG profile_id = ILLEGAL_PROFILE_ID;
    REMOTE_DELETION_FAILURE_REASON reason_code = REMOTE_DELETION_FAILURE_REASON_NONE;

    if (payload == NULL)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_REMOTETRANSFORMACTION_ProcessScheduleBookAndTranscodeRequest: ",
                        " NULL payload descriptor "));
        action_status = SRS_ERR_CODE_ACTION_FAILED;
    }
    else if ((IsFeatureSyncAndGoAuthorized() == FALSE) ||
        (!(CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_RECORD)))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_REMOTETRANSFORMACTION_ProcessScheduleBookAndTranscodeRequest: ",
                        " Feature not supported "));
        action_status = SRS_ERR_CODE_INVALID_REQUEST;
    }
    else if (!LPSCONFIG_IsTimeAvailable(GMT_TIME | LOCAL_TIME))
     {
         LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                         "REMOTETRANSFORMACTION_ProcessScheduleBookAndTranscodeRequest: ",
                         " time is not available"));
         action_status = SRS_ERR_TIME_NOT_AVAILABLE;
     }
    else
    {
         /* Processs the given payload and gets the transcode booking info */
         if ((ParseScheduleBookAndTranscodeDesc( payload, desc_length,
                                                &src_locator, &booking_type,
                                                &profile_id)) != OK)
         {
            action_status = SRS_ERR_CODE_INVALID_REQUEST;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseScheduleBookAndTranscodeDesc",
                " booking_type[%d]", booking_type));
         }
         /* Book a event and gets the source event locator info */
         else if (LPSREMOTESRSACTION_BookScheduleEvent(&src_locator, booking_type,
                                                        &srs_error_code, &xtv_prog_id)
                                                        != XSTATUS_OK)
         {
            action_status = srs_error_code;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPSREMOTESRSACTION_BookScheduleEvent",
                "srs error code %d",srs_error_code));
         }
         /* Book a source event for transcode */
         else
         {
            src_xtv_event_loc.loc.xtv_prog_id = xtv_prog_id;
            src_xtv_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;

            xstatus = BookTranscodeEvent(&src_xtv_event_loc,
                profile_id, &transcode_event_locator);

            if (XSTATUS_OK == xstatus)
            {
                reply_data.data.xtv_prog_id = src_xtv_event_loc.loc.xtv_prog_id;
            }
            else
            {
                /** If session creation is not done , Added entries in xcatalog
                    need to be reverted back **/

                if (XPROGRAM_ID_ILLEGAL != transcode_event_locator.loc.xtv_prog_id)
                {
                    DeleteTrascodeEventFromCatalog(transcode_event_locator.loc.xtv_prog_id);
                }
                if (XPROGRAM_ID_ILLEGAL != src_xtv_event_loc.loc.xtv_prog_id)
                {
                    REMOTEBOOKHELPER_CancelBooking (&src_xtv_event_loc,
                            XTV_EVENT_CANCEL_OPTION_DELETE, &reason_code);
                }
            }
            /* Maps the xtv status/error to corresponding srs upnp status */
            action_status = MapTranscodeBookingStatusToSrsStatus(xstatus);
        }
    }

    /* construct reply data */
    reply_data.requested_action_id = SRS_ACTION_BOOK_RECORD_TRANSCODE_BY_SCHED;
    reply_data.action_status = action_status;
    reply_data.private_data = private_data;
    reply_data.is_signup_reply = FALSE;

    /* Notify action status to SRS plugin */
    action_status |= LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);
#endif
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_REMOTETRANSFORMACTION_ProcessScheduleBookAndTranscodeRequest",
        " action_status[%d]", action_status));
    return action_status;
}

STATUS LPS_REMOTETRANSFORMACTION_ProcessBookSeriesForRecordAndTranscode(
    _in_ UBYTE *payload,_in_ USHORT desc_length, _in_ ULONG private_data)
{
    XSTATUS xstatus = XSTATUS_ERROR;
#if !defined(FEATURE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)
    UBYTE action_status = SRS_ERR_CODE_ACTION_FAILED;
    PROFILE_ID_LIST profile_id_list = {0};
    XSIGNUP_ID xsignup_id = ILLEGAL_XSIGNUP_ID;
    E_XSIGNUP_ADD_ACTION action = E_XSIGNUP_ADD_ACTION_TO_BE_REC_N_EXT_SERIES_REC;
    XTV_COLLECTION_TYPE collection_type = XTV_COLLECTION_TYPE_SERIES;
    REMOTE_BOOKING_STATUS remote_booking_status = REMOTE_BOOKING_STATUS_INVALID_REQUEST;
    SRS_SERIES_BOOKING_PAYLOAD srs_booking_info = {0};
    SRS_ACTION_REPLY_DATA reply_data = {{0}};

    if (payload == NULL)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " REMOTETRANSFORMACTION_ProcessBookSeriesForRecordAndTranscode: ",
                        " NULL payload descriptor "));
        action_status = SRS_ERR_CODE_ACTION_FAILED;
    }
    else if ((IsFeatureSyncAndGoAuthorized() == FALSE) ||
        (!(CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_SERIES)))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " REMOTETRANSFORMACTION_ProcessBookSeriesForRecordAndTranscode: ",
                        " Feature not supported "));
        action_status = SRS_ERR_CODE_INVALID_REQUEST;
    }
    else if (!LPSCONFIG_IsTimeAvailable(GMT_TIME | LOCAL_TIME))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "LPS_REMOTETRANSFORMACTION_ProcessBookSeriesForRecordAndTranscode: ",
                        " BookSeriesforTranscode is not supported if System time is not available"));
        action_status = SRS_ERR_TIME_NOT_AVAILABLE;
    }
    else
    {
        if (ParseSeriesTranscodeBookDesc( payload,
                                           desc_length,
                                           &srs_booking_info,
                                           &profile_id_list) != OK)
        {
            action_status = SRS_ERR_CODE_INVALID_REQUEST;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseSeriesTranscodeBookDesc", "Invalid request"));

        }
        else if (LPSREMOTESRSACTION_BookSeries( &srs_booking_info, &remote_booking_status,
                                              &xsignup_id) != REMOTE_BOOKING_STATUS_OK)
        {
            action_status = remote_booking_status;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPSREMOTESRSACTION_BookSeries","Status Not OK"));
        }
        else
        {
            xstatus = LPS_API_XSignupAddTranscode(xsignup_id,
                        profile_id_list.transcode_profile_ids,
                        profile_id_list.num_of_profiles, collection_type, action);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XSignupAddTranscode",
                " xstatus[%d],action[%d]", xstatus,action));

            action_status = MapSeriesTranscodeErrorStatusToUpnpStatus(xstatus);
        }

    }
    /* construct reply data */
    reply_data.requested_action_id = SRS_ACTION_BOOK_RECORD_TRANSCODE_SERIES;
    reply_data.action_status = action_status;
    reply_data.private_data = private_data;
    reply_data.is_signup_reply = TRUE;
    reply_data.data.xtv_signup_id = xsignup_id;

    /* Notify action status to SRS plugin */
    action_status |= LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "REMOTETRANSFORMACTION_ProcessBookSeriesForRecordAndTranscode",
        " action_status[%d]", action_status));
#endif
    return xstatus;
}

STATUS LPS_REMOTETRANSFORMACTION_ProcessUpdateScheduleRequest(
    _in_ UBYTE *payload,_in_ USHORT desc_length, _in_ ULONG private_data)
{
    UBYTE srs_status = SRS_ERR_CODE_BOOKING_FAILED;
#if !defined(FEATURE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)
    XSTATUS xstatus = XSTATUS_ERROR;
    XUSHORT no_of_profiles = 0;
    XTV_COLLECTION_TYPE collection_type = XTV_COLLECTION_TYPE_SERIES;
    E_XSIGNUP_ADD_ACTION action = E_XSIGNUP_ADD_ACTION_TO_BE_REC_N_EXT_SERIES_REC;
    SRS_UPDATE_INFO srs_update_info = {0};
    ULONG series_id = INVALID_SERIES_ID;
    XULONG transcode_profileIDs[MAX_TRANSCODE_PROFILES] = {0};
    SRS_ACTION_REPLY_DATA reply_data = {{0}};
    ULONG error_code = 0;
    REMOTE_DELETION_FAILURE_REASON reason_code = REMOTE_DELETION_FAILURE_REASON_NONE;

    if (payload == NULL)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_REMOTETRANSFORMACTION_ProcessUpdateScheduleRequest: ",
                        " NULL payload descriptor "));
        srs_status = SRS_ERR_CODE_ACTION_FAILED;
    }
    else if ((IsFeatureSyncAndGoAuthorized() == FALSE) ||
        (!(CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_SERIES)))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_REMOTETRANSFORMACTION_ProcessUpdateScheduleRequest: ",
                        " Feature not supported "));
        srs_status = SRS_ERR_CODE_INVALID_REQUEST;
    }
    else if ((srs_status = ParseUpdateScheduleDesc(payload, desc_length,
                            &srs_update_info, &series_id)) != SRS_STATUS_OK)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_REMOTETRANSFORMACTION_ProcessUpdateScheduleRequest:",       \
            "ParseUpdateScheduleDesc srs_status[%d]", srs_status));
    }
    else if ((srs_update_info.action == TRANSFORM_UPDATE_ACTION_ADD_SIGNUP) &&
                (!LPSCONFIG_IsTimeAvailable(GMT_TIME | LOCAL_TIME)))
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "LPS_REMOTETRANSFORMACTION_ProcessUpdateScheduleRequest: ",
                        " System time is not available"));
        srs_status = SRS_ERR_TIME_NOT_AVAILABLE;
    }
    else if (srs_update_info.action != TRANSFORM_UPDATE_ACTION_NONE)
    {
        switch (srs_update_info.action)
        {
            case TRANSFORM_UPDATE_ACTION_ADD_SIGNUP:
            {
                xstatus = LPS_API_XSignupAddTranscode (series_id,
                    &srs_update_info.transcode_profile_id, SUPPORTED_PROP_LIST_SIZE,
                    collection_type, action);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_XSignupAddTranscode",
                    " xstatus[%d],action[%d]", xstatus,action));
                break;
            }
            case TRANSFORM_UPDATE_ACTION_DEL_SIGNUP:
            {
                /* Delete only requested from xsignupDB */
                if (srs_update_info.transcode_profile_id != ILLEGAL_PROFILE_ID)
                {
                    xstatus = LPS_API_XSignupDeleteTranscode(series_id,
                        &srs_update_info.transcode_profile_id,
                        SUPPORTED_PROP_LIST_SIZE,collection_type, srs_update_info.booking_save_option);
                }
                else
                {
                   /* Delete all profiles for given signup from xsignupDB */
                   if ( LPS_API_XSignupGetTranscodeProfiles( series_id,
                            XTV_COLLECTION_TYPE_SERIES, transcode_profileIDs,
                            &no_of_profiles) != XSTATUS_OK )
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_XSignupGetTranscodeProfiles",
                            " no_of_profiles[%d]", no_of_profiles));
                        xstatus = XSTATUS_CANT_DEL;
                    }
                    else
                    {
                        xstatus = LPS_API_XSignupDeleteTranscode(series_id,
                                    transcode_profileIDs, no_of_profiles, collection_type,
                                    srs_update_info.booking_save_option);
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_XSignupDeleteTranscode",
                            " xstatus[%d]", xstatus));
                    }
                }
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_XSignupDeleteTranscode",
                    " xstatus[%d]", xstatus));
                break;
            }

            case TRANSFORM_UPDATE_ACTION_NONE:
            default:
                xstatus = XSTATUS_INVALID_PARAMS;
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " Invalid Action", " TRANSFORM_UPDATE_ACTION_NONE"));
                break;
        }
        LPSREMOTESRSACTION_MapXstatusToSRSErrorCodes(xstatus, reason_code, &error_code);
        srs_status = (UBYTE)error_code;
    }
    else
    {
        srs_status = SRS_ERR_BAD_METADATA;
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " LPS_REMOTETRANSFORMACTION_ProcessUpdateScheduleRequest: ",
                        " Invalid param/Bad metadata"));
    }

    /* construct reply data */
    reply_data.requested_action_id = SRS_ACTION_UPDATE_SCHEDULE;
    reply_data.action_status = srs_status;
    reply_data.private_data = private_data;
    reply_data.is_signup_reply = TRUE;
    reply_data.data.xtv_signup_id = series_id;

    /* Notify action status to SRS plugin */
    srs_status |= LPS_API_REMOTESRSACTION_UpdateSRSActionReply(&reply_data);
#endif
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_REMOTETRANSFORMACTION_ProcessUpdateScheduleRequest",
        " status[%d]", srs_status));
    return srs_status;
}
/*************************END OF SRS TRANSFORM ACTIONS*************************/

/*******************************************************************************
*                          Local Function Definitions                          *
*******************************************************************************/

/* Book for transcode */
static XSTATUS BookTranscodeEvent(_in_ LOCATOR *src_event_loc,
    _in_ XULONG profile_id,_out_ LOCATOR *transcode_event_loc)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if (NULL == src_event_loc || NULL == transcode_event_loc )
    {
       LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " BookTranscodeEvent", ": Invalid param"));
        return xstatus;
    }

    if (XTRUE == IsRemoteTransformAllowed(src_event_loc))
    {
        xstatus = LPS_API_BookTranscodeEvent(src_event_loc, profile_id, transcode_event_loc);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_BookTranscodeEvent",  \
                      " xstatus[%ld],profile id[%d],src prog id[%ld],Transcode prog id[%d]",xstatus, profile_id,    \
                      src_event_loc->loc.xtv_prog_id,                                  \
                      transcode_event_loc->loc.xtv_prog_id));
    }
    /* If transcode is not started already , create a new transcode session with MSP
       Otherwise not */
    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPS_API_REMOTETRANSFORMACTION_CreateTranscodeSession(src_event_loc, profile_id,
            transcode_event_loc);
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPS_API_REMOTETRANSFORMACTION_CreateTranscodeSession",
            " xstatus[%d]", xstatus));
    }
    /* If transcode session is started already , return success */
    else if (XCATALOG_WARN_PROGRAM_ALREADY_EXIST == xstatus)
    {
        xstatus = XSTATUS_OK;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " REMOTETRANSFORMACTION_BookTrancodeObject",
        " xstatus[%d]", xstatus));

    return xstatus;
}

/* Maps the status error/status to corresponding TFM status*/
static UBYTE MapErrorStatusToUpnpStatus(_in_ STATUS status)
{
    UBYTE retval = ACTION_FAILED;

    switch (status)
    {
        case OK:    /* No break-Fall Through*/
        case XCATALOG_WARN_PROGRAM_ALREADY_EXIST:
            retval = ACTION_SUCCESS;
            break;

        case XSTATUS_INVALID_PARAMS:        /* No break-Fall Through*/
        case XSTATUS_NO_SUCH_PROG:          /* No break-Fall Through*/
        case MSP_STATUS_INVALID_PARAM:      /* No break-Fall Through*/
        case XCATALOG_ERR_INVALID_PARAMS:   /* No break-Fall Through*/
        case XCATALOG_WARN_DIDNT_FIND_BY_ID:
            retval = INVALID_PARAM;
            break;

        case MSP_STATUS_NOT_SUPPORTED:      /* NoBreak - FallThrough*/
        case MSP_STATUS_INVALID_HANDLE:     /* NoBreak - FallThrough*/
        case MSP_STATUS_INVALID_REQUEST:
            retval = INVALID_REQUEST;
            break;

        case MSP_STATUS_BUSY:
            retval = BUSY_ERROR;
            break;

        case MSP_STATUS_ASYNC:
            retval = REQUEST_IN_PROGRESS;
            break;

        case XCATALOG_ERR_DB_FULL:
            retval = MAX_BOOKING_LIMIT_REACHED;
            break;

        case ERROR:     /* No break - Fall Through*/
        case NOT_OK:    /* No break - Fall Through*/
        default:
            retval = ACTION_FAILED;
            break;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " MapErrorStatusToUpnpStatus",
        ": status[%d],retval[%d]",status, retval));
    return retval;
}

/* Maps the QueueReorder status to corresponding TFM status*/
static UBYTE MapSessionReorderStatusToUpnpStatus(_in_ UBYTE* status)
{
    UBYTE retval = ACTION_FAILED;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " MapSessionReorderStatusToUpnpStatus",
        ": status[%d]",*status));

    switch (*status)
    {
        /* Transcode Queue reordering completed */
        case E_REORDER_NOTIFY_REASON_INVALID:
            retval = ACTION_SUCCESS;
            break;

        /* Transcode Queue position's value is out of range*/
        case E_REORDER_NOTIFY_REASON_POSN_OUT_OF_RANGE:
            retval = INVALID_PARAM;
            break;

        /* Transcode Queue reordering action cann't be permitted */
        case E_REORDER_NOTIFY_REASON_INVALID_OPERATION:
            retval = INVALID_REQUEST;
            break;

        case E_REORDER_NOTIFY_REASON_SOURCE_NOT_READY:
            retval = AWAITING_SOURCE_COMPLETION;
            break;

        default:
            retval = ACTION_FAILED;
            break;
    }

    *status = retval;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " MapSessionReorderStatusToUpnpStatus",
        ": retval[%d]",retval));
    return retval;
}

/* Maps the status error/status to corresponding SRS TFM status*/
static UBYTE MapTranscodeBookingStatusToSrsStatus(_in_ STATUS status)
{
    UBYTE srs_retval = SRS_ERR_CODE_ACTION_FAILED;

    switch (status)
    {
        case OK:    /* No break-Fall Through*/
        case XCATALOG_WARN_PROGRAM_ALREADY_EXIST:
            srs_retval = SRS_STATUS_OK;
            break;

        case XSTATUS_NO_SUCH_PROG:          /* No break-Fall Through*/
        case XCATALOG_WARN_DIDNT_FIND_BY_ID:/* No break-Fall Through*/
        case MSP_STATUS_INVALID_HANDLE:     /* No break-Fall Through*/
            srs_retval = SRS_ERR_CODE_NO_SUCH_BOOKING;
            break;

        case MSP_STATUS_INVALID_PARAM:      /* No break-Fall Through*/
        case XCATALOG_ERR_INVALID_PARAMS:   /* No break-Fall Through*/
        case XSTATUS_INVALID_PARAMS:        /* No break-Fall Through*/
        case MSP_STATUS_NOT_SUPPORTED:      /* No break-Fall Through*/
        case MSP_STATUS_INVALID_REQUEST:    /* No break-Fall Through*/
            srs_retval = SRS_ERR_CODE_INVALID_REQUEST;
            break;

        case MSP_STATUS_BUSY:   /* No break - Fall Through*/
        case ERROR:             /* No break - Fall Through*/
        case NOT_OK:            /* No break - Fall Through*/
        default:
            srs_retval = SRS_ERR_CODE_BOOKING_FAILED;
            break;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " MapTranscodeBookingStatusToSrsStatus",
        ": status[%d],retval[%d]",status, srs_retval));
    return srs_retval;
}

/* Maps the series transcode error/status to corresponding TFM status*/
static UBYTE MapSeriesTranscodeErrorStatusToUpnpStatus(_in_ XSTATUS xstatus)
{
    UBYTE retval = ACTION_FAILED;

    switch (xstatus)
    {
        case XSTATUS_OK:
            retval = ACTION_SUCCESS;
            break;

        case E_XSIGNUP_INVALID_LIST:
            retval = INVALID_PARAM;
            break;

        case W_XSIGNUP_ALREADY_DELETED:
             retval = INVALID_REQUEST;
            break;

        case E_XSIGNUP_ILLEGAL_PROFILE:
            retval = INVALID_REQUEST;
            break;

        case W_XSIGNUP_OVER_SIZE:
            retval = INVALID_REQUEST;
            break;

        case W_XSIGNUP_SIGNUP_EXIST:
            retval = INVALID_REQUEST;
            break;

        case W_XSIGNUP_NO_ITEM:
            retval = INVALID_REQUEST;
            break;

        default:
            retval = ACTION_FAILED;
            break;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " MapSeriesTranscodeErrorStatusToUpnpStatus: ",                   \
        "xstatus[%d],retval[%d]",xstatus, retval));
    return retval;
}

static XSTATUS DeleteTrascodeEventFromCatalog(_in_ ULONG xtv_prog_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR xtv_event_loc = {0};

    xtv_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xtv_event_loc.loc.xtv_prog_id = xtv_prog_id;

    xstatus = LPS_API_DeleteTranscodeEvent(&xtv_event_loc,
        XTV_TRANSCODE_EVENT_DELETE_OPTION_HISTORY, DBP_INVALID_TRANS_ID);

    if (xstatus  == XSTATUS_ASYNCHRONOUS)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " DeleteTrascodeEventFromCatalog",
            ": status[%d]",xstatus));
        xstatus = XSTATUS_OK;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DeleteTrascodeEventFromCatalog",
        ": status[%d]",xstatus));
    return xstatus;
}

static STATUS GetSessionIdFromProgramId(_in_ XULONG source_prog_id,
    _out_ MEDIA_SESSION_HANDLE* session_handle)
{
    MEDIA_SESSION_QUERY_INFO query = {0};
    MEDIA_SESSION_HANDLE handle = INVALID_HANDLE_VALUE;
    STATUS status = ERROR;

    query.query_type = E_QUERY_BY_TRANSCODE_XPROGRAM_ID;
    query.type.prog_id = source_prog_id;

    MSP_FindSession(query, &handle);

    if(handle != INVALID_HANDLE_VALUE)
    {
        *session_handle = handle;
        status = OK;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetSessionIdFromProgramId",
        ": status[%d],session_handle[%d]", status, session_handle));
    return status;
}

static STATUS ParseScheduleBookAndTranscodeDesc(
    _in_ UBYTE* srs_desc,_in_ USHORT desc_length,_out_ LOCATOR* evt_locator,
    _out_ XTV_BOOKING_TYPE *booking_type,_out_ ULONG* profile_id)
{
    STATUS status = ERROR;
    UBYTE booking_data = 0;
    BOOKING_TYPE srs_book_type = BOOK_FOR_RECORD;

    if (DESC_SRS_BOOKBY_SCHDULE_TRANSCODE_LENGTH > desc_length)
    {
        return status;
    }
    /**************************************************************************
    ***************************************************************************
    **** SRS Action - Book record and transcode by schedule_desc format *******
    *  Desc is in uimsbf (unsigned int,most significant bit first format)     *
    *                                                                         *
    *   Desc field name             Length                                    *
    *   ---------------------       ------                                    *
    *   Event_id                    2 Bytes                                   *
    *   Service_id                  2 Bytes                                   *
    *   Transport_id                2 Bytes                                   *
    *   Original_network_id         2 Bytes                                   *
    *   Transcode_profile_id        4 Bytes                                   *
    *   Booking_type                2 Bits                                    *
    *   Reserved                    6 Bits                                    *
    *                                                                         *
    ***************************************************************************/
    /* Gets the event locator info from payload*/
    evt_locator->loc_type = LOCATOR_TYPE_DVB_EVENT;
    GET_USHORT_FROM_BE_PAYLOAD(evt_locator->loc.evt_ref.event_id, srs_desc);
    GET_USHORT_FROM_BE_PAYLOAD(evt_locator->loc.evt_ref.service_id, srs_desc);
    GET_USHORT_FROM_BE_PAYLOAD(evt_locator->loc.evt_ref.transport_stream_id, srs_desc);
    GET_USHORT_FROM_BE_PAYLOAD(evt_locator->loc.evt_ref.original_network_id, srs_desc);
    desc_length -= DESC_SRS_EVENT_LOC_DESC_LENGTH;

    /* Gets the profile id from payload*/
    GET_ULONG_FROM_BE_PAYLOAD(*profile_id, srs_desc);
    desc_length -= DESC_PROFILE_ID_FIELD_SIZE;

    /* Gets the booking type from payload*/
    GET_UBYTE_FROM_PAYLOAD(booking_data, srs_desc);
    desc_length -= DESC_BOOKING_TYPE_FIELD_SIZE;
    srs_book_type = ((booking_data & DESC_SRS_BOOKING_TYPE_MASK) >>
                    (BITS_PER_UBYTE - BOOKING_TYPE_DESC_SIZE));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ParseScheduleBookAndTranscodeDesc",
        ": srs_book_type[%ld],booking_data[%ld]", srs_book_type,booking_data));

    if (srs_book_type == BOOK_FOR_RECORD)
    {
        *booking_type = XTV_BOOKING_TYPE_SCHEDULE_RECORD;
        status = OK;
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseScheduleBookAndTranscodeDesc: ",
            " BOOK_FOR_REMINDER is not supported for transcode "));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ParseScheduleBookAndTranscodeDesc: event_loc ",                  \
        "[eventid:servid:tsid:nwid][%d:%d:%d:%d]",                             \
        evt_locator->loc.evt_ref.event_id,                                     \
        evt_locator->loc.evt_ref.service_id,                                   \
        evt_locator->loc.evt_ref.transport_stream_id,                          \
        evt_locator->loc.evt_ref.original_network_id));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ParseScheduleBookAndTranscodeDesc: ",            \
       "profile id[%ld],booking type[%d], descriptor length[%d]", *profile_id,                 \
       *booking_type, desc_length));

    return status;
}

static STATUS ParseSeriesTranscodeBookDesc(_in_ UBYTE *srs_desc,
    _in_ USHORT desc_length,_out_ SRS_SERIES_BOOKING_PAYLOAD *srs_booking_info,
    _out_ PROFILE_ID_LIST* profile_id_list)
{
    STATUS status = OK;
    ULONG profile_id = ILLEGAL_PROFILE_ID;
    USHORT profile_index = 0;
    USHORT no_profiles = 0;

    if (SRS_BOOKBY_SERIESID_TRANSCODE_DESC_LENGTH > desc_length)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseSeriesTranscodeBookDesc", ": Invalid Payload "));
        return ERROR;
    }
    /**************************************************************************
    ***************************************************************************
    ** SRS Action - Book series record and transcode desc                    **
    *  Desc is in uimsbf (unsigned int,most significant bit first format)     *
    *                                                                         *
    *   Desc field name                         Length                        *
    *   ---------------------                   ------                        *
    *   Action                                  2 Bytes                       *
    *   Length                                  2 Bytes                       *
    *   Private_data                            4 Bytes                       *
    *   Series_id                               4 bytes                       *
    *   Booking_id                              4 bytes                       *
    *   Max num recordings                      4 Bytes                       *
    *   Active period start time (POSIX Format) 4 Bytes                       *
    *   Active period end time (POSIX Format)   4 Bytes                       *
    *   Transcode_profile_id                    4 Bytes                       *
    *                                                                         *
    ***************************************************************************/
    GET_ULONG_FROM_BE_PAYLOAD(srs_booking_info->series_id, srs_desc);
    GET_ULONG_FROM_BE_PAYLOAD(srs_booking_info->xtv_prog_id, srs_desc);
    GET_ULONG_FROM_BE_PAYLOAD(srs_booking_info->max_num_of_recs, srs_desc);
    GET_ULONG_FROM_BE_PAYLOAD(srs_booking_info->active_period_start_time, srs_desc);
    GET_ULONG_FROM_BE_PAYLOAD(srs_booking_info->active_period_end_time, srs_desc);
    GET_ULONG_FROM_BE_PAYLOAD(profile_id, srs_desc);
    desc_length -= SRS_SERIES_TRANSCODE_ACTUAL_PAYLOAD_LENGTH;

    /** Note::Currently it is supported only one profile ,changes required here,
    if morethan one profiles are added in the transcode descriptor **/
    profile_id_list->transcode_profile_ids[profile_index] = profile_id;
    profile_id_list->num_of_profiles = ++ no_profiles;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ParseSeriesTranscodeBookDesc: series_booking_info ",             \
        "[SeriesId:ProgId:MaxNoRec:StartTime:EndTime]"                         \
        "[%ld:%ld:%ld:%ld:%ld:%ld],desc_length = %d",                          \
        srs_booking_info->series_id,                                           \
        srs_booking_info->xtv_prog_id,                                         \
        srs_booking_info->max_num_of_recs,                                     \
        srs_booking_info->active_period_start_time,                            \
        srs_booking_info->active_period_end_time,                              \
        desc_length));

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ParseSeriesTranscodeBookDesc:series booking transcode info ",    \
        "[profile id :no of profiles][%ld:%ld:]",                              \
        profile_id_list->transcode_profile_ids[profile_index],                 \
        profile_id_list->num_of_profiles));                                    \

    return status;
}

static UBYTE ParseUpdateScheduleDesc(_in_ UBYTE *srs_desc,
    _in_ USHORT desc_length,_out_ SRS_UPDATE_INFO *srs_update_info,
    _out_ ULONG* series_id)
{

    UBYTE srs_status = SRS_ERR_BAD_METADATA;
    UBYTE is_signup = FALSE;
    UBYTE new_list_size = 0;
    UBYTE current_list_size = 0;
    SRS_PROPERTY_DESCRIPTOR_DATA srs_current_list = {0};
    SRS_PROPERTY_DESCRIPTOR_DATA srs_new_list[MAX_NO_PROPERTY_DESCRIPTOR] = {{0}};

    if (SRS_UPDATE_SCHEDULE_DESC_LENGTH > desc_length)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ParseUpdateScheduleDesc",
            ": Invalid Payload desc_length[%d]", desc_length));
        return SRS_ERR_CODE_INVALID_REQUEST;
    }
    /**************************************************************************
    ***************************************************************************
    ** SRS Action - Book series record and transcode desc                    **
    *  Desc is in uimsbf (unsigned int,most significant bit first format)     *
    *                                                                         *
    *   Desc field name                         Length                        *
    *   ---------------------                   ------                        *
    *   Action                                  2 Bytes                       *
    *   Length                                  2 Bytes                       *
    *   Private_data                            4 Bytes                       *
    *   Schedule_id                             4 bytes                       *
    *   Is_Signup                               1 bytes                       *
    *   Current_Value_List_size                 1 Bytes                       *
    *   Property Descriptors                    N Bytes                       *
    *   New_Value_List_size                     1 Bytes                       *
    *   Property Descriptors                    N Bytes                       *
    *   Reserved                                4 Bytes                       *
    *   [Note: N value is specified in the list size]                         *
    *                                                                         *
    ***************************************************************************/
    GET_ULONG_FROM_BE_PAYLOAD(*series_id, srs_desc);
    GET_UBYTE_FROM_PAYLOAD(is_signup, srs_desc);

    if (is_signup == FALSE)
    {
        srs_status = SRS_ERR_BAD_METADATA;
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ParseUpdateScheduleDesc",
            " Invalid signup info [%d]",is_signup));
    }
    else
    {
        /* Get the current property descriptor info from payload*/
        ParsePropertyDescriptorInfo(&srs_desc, &srs_current_list, &current_list_size);

        /* Get the New property descriptor info from payload*/
        ParsePropertyDescriptorInfo(&srs_desc, srs_new_list, &new_list_size);

        /* Validate the given current descriptor with xcatalog descriptor list*/
        if ( (srs_status = ValidateSrsPropertyList(
              &srs_current_list.data.profile_list,*series_id))
              != SRS_STATUS_OK)
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ValidateSrsPropertyList",
                " srs_status [%d]",srs_status));
        }
        else if (new_list_size != INVALID_LIST_SIZE)
        {
            /* Process the current & new desriptor and gets the action required
               for update Schedule TFM request */
            srs_status = ProcessPropertyDescriptorInfo(&srs_current_list,srs_new_list,
                new_list_size, srs_update_info);
        }
        else

        {
            srs_status = SRS_ERR_BAD_METADATA;
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ParseUpdateScheduleDesc", " SRS_ERR_BAD_METADATA"));
        }
    }
    return srs_status;
}

void ParsePropertyDescriptorInfo(_in_ UBYTE **payload_desc,
    _out_ SRS_PROPERTY_DESCRIPTOR_DATA* srs_descriptor_list,
    _out_ UBYTE* descriptor_list_size)
{
    UBYTE property_index = 0;
    SRS_PROPERTY_DESCRIPTOR_DATA* srs_desc_info = {0};
    UBYTE *srs_desc = *payload_desc;
    UBYTE profile_index = 0;

    GET_UBYTE_FROM_PAYLOAD(*descriptor_list_size, srs_desc);
    for (property_index = 0; property_index < *descriptor_list_size; property_index++)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "property_index", "[%d]",property_index));
        srs_desc_info = &srs_descriptor_list[property_index];
        GET_USHORT_FROM_BE_PAYLOAD(srs_desc_info->descriptor_id, srs_desc);
        GET_USHORT_FROM_BE_PAYLOAD(srs_desc_info->length, srs_desc);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "descriptor_id", "[%d],descriptorlength[%d]",
            srs_desc_info->descriptor_id, srs_desc_info->length));

        switch (srs_desc_info->descriptor_id)
        {
            case  SRS_PROP_TRANSCODE_PROFILE_ID_LIST:
                GET_UBYTE_FROM_PAYLOAD(srs_desc_info->data.profile_list.num_of_profiles, srs_desc);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "num_of_profiles", "[%d],descriptorlength[%d]",
                    srs_desc_info->data.profile_list.num_of_profiles));
                for (profile_index = 0; profile_index < srs_desc_info->data.profile_list.num_of_profiles; profile_index++)
                {
                    GET_ULONG_FROM_BE_PAYLOAD(srs_desc_info->data.profile_list.transcode_profile_ids[profile_index], srs_desc);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "profile_index", "[%d],profileIDValue[%d]",
                        profile_index, srs_desc_info->data.profile_list.transcode_profile_ids[profile_index]));
                }
                break;

            case  SRS_PROP_BOOKING_SAVE_OPTION:
               GET_UBYTE_FROM_PAYLOAD(srs_desc_info->data.booking_save_option, srs_desc);
               LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ParsePropertyDescriptorInfo ",
                    "booking_save_option [%d]",srs_desc_info->data.booking_save_option));
               break;

            default:
               break;
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ParsePropertyDescriptorInfo",
        ":descriptor_list_size[%d]",*descriptor_list_size));
    *payload_desc = srs_desc;
}

static PROFILE_LIST_STATUS CompareProfileIdList(_in_ PROFILE_ID_LIST* src_profile_list,
    _in_ PROFILE_ID_LIST* desc_profile_list, _out_ ULONG* profile_id)
{
    UBYTE status = PROFILE_LIST_STATUS_EQUAL;
    UBYTE src_list_index = 0;
    UBYTE desc_list_index = 0;
    BOOLEAN is_updated = FALSE;

    for (src_list_index = 0; src_list_index < src_profile_list->num_of_profiles;
         src_list_index++)
    {

        for (desc_list_index = 0; desc_list_index < desc_profile_list->num_of_profiles;
             desc_list_index++)
        {

            if ((src_profile_list->transcode_profile_ids[src_list_index]) ==
                (desc_profile_list->transcode_profile_ids[desc_list_index]))
            {
               /* profile id is present in both current and new list,
                  update is not requried for that profile*/
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " CompareProfileIdList", "::[src:desc] [%d:%d]",
                src_profile_list->transcode_profile_ids[src_list_index],
                desc_profile_list->transcode_profile_ids[desc_list_index]));
                break; /* break the inner loop*/

            }
        }
        /* Check index reached max*/
        if (desc_list_index == desc_profile_list->num_of_profiles)
        {
            if (is_updated == FALSE)
            {
                is_updated = TRUE;
                *profile_id = src_profile_list->transcode_profile_ids[src_list_index];
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CompareProfileIdList",
                    ": updated profile_id[%d]",*profile_id));
                status |= PROFILE_LIST_STATUS_UPDATED;
            }
            else
            {
                /** Add/Delete can be done for one profile,If not it is an error**/
                status |= PROFILE_LIST_STATUS_INVALID;
                break;
            }
        }
    }
    LPS_MSG ((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CompareProfileIdList", ":status [%d]",status));
    return (PROFILE_LIST_STATUS)status;
}
UBYTE ValidateSrsPropertyList(PROFILE_ID_LIST* srs_profile_list,ULONG signup_id)
{
    UBYTE srs_error_code = SRS_STATUS_OK;
#if !defined(FEATURE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)
    USHORT srs_list_index = 0;
    USHORT xtv_list_index = 0;
    XBOOL is_transcode = XFALSE;
    XUSHORT no_of_profiles = 0;
    XSTATUS xstatus = XSTATUS_ERROR;

    XULONG exist_transcode_profiles[MAX_TRANSCODE_PROFILES] = {0};
    ULONG error_code = SRS_STATUS_OK;
    REMOTE_DELETION_FAILURE_REASON reason_code = REMOTE_DELETION_FAILURE_REASON_NONE;

    if ((xstatus = LPS_API_XSignupGetTranscodeProfiles( signup_id,
                       XTV_COLLECTION_TYPE_SERIES, exist_transcode_profiles,
                                &no_of_profiles)) != XSTATUS_OK)
    {
        LPSREMOTESRSACTION_MapXstatusToSRSErrorCodes(xstatus, reason_code, &error_code);

        srs_error_code = (UBYTE)error_code;
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ValidateSrsPropertyList::LPS_API_XSignupGetTranscode", \
                        "Profiles:xstatus[%d]", xstatus));
    }
    else if (((xstatus = LPS_API_XSignupGetBooleanProperty(signup_id,
               XTV_COLLECTION_TYPE_SERIES, XTV_PROP_IS_TRANSCODE,
               &is_transcode)) != XSTATUS_OK) || (is_transcode != XTRUE))
    {
        LPSREMOTESRSACTION_MapXstatusToSRSErrorCodes(xstatus, reason_code, &error_code);
        srs_error_code = (UBYTE)error_code;
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ValidateSrsPropertyList:",       \
                        "xstatus[%d],is_transcode[%d]", xstatus, is_transcode));
    }
    else if (srs_profile_list->num_of_profiles == no_of_profiles)
    {
        for (srs_list_index =0; srs_list_index < srs_profile_list->num_of_profiles;
             srs_list_index++)
        {
            for (xtv_list_index = 0 ; xtv_list_index < no_of_profiles;
                 xtv_list_index++)
            {
                if (srs_profile_list->transcode_profile_ids[srs_list_index] ==
                    exist_transcode_profiles[xtv_list_index])
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ValidateSrsPropertyList:",
                        " index[%d]:srs profile id[%ld],xtv profile id[%ld]",
                        srs_list_index, srs_profile_list->transcode_profile_ids[srs_list_index],
                        exist_transcode_profiles[xtv_list_index]));
                    xstatus |= XSTATUS_OK;
                    break;
                }
            }
            if (xtv_list_index == no_of_profiles)
            {
                xstatus |= XSTATUS_ERROR;
                LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Error:ValidateSrsPropertyList",
                    ":xstatus[%d]",xstatus));
            }
        }
        if (XSTATUS_OK != xstatus)
        {
         srs_error_code = SRS_ERR_INVALID_CUR_VALUE;
        }
    }
    else
    {
       srs_error_code = SRS_ERR_INVALID_CUR_VALUE;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ValidateSrsPropertyList", ": status[%d]", xstatus));
#endif

    return srs_error_code;
}

UBYTE ProcessPropertyDescriptorInfo(_in_ SRS_PROPERTY_DESCRIPTOR_DATA* srs_current_list,
    _in_ SRS_PROPERTY_DESCRIPTOR_DATA* srs_new_list,
    _in_ UBYTE new_list_size,
    _out_ SRS_UPDATE_INFO* update_info)
{
    UBYTE srs_status = SRS_STATUS_OK;
    USHORT new_list_index = 0;
    ULONG profile_id =0;
    PROFILE_LIST_STATUS list_status = PROFILE_LIST_STATUS_INVALID;
    PROFILE_ID_LIST curr_profile_id_list = {0};

    curr_profile_id_list = srs_current_list->data.profile_list;
    for (new_list_index = 0; new_list_index < new_list_size; new_list_index++)
    {
        if (srs_new_list[new_list_index].descriptor_id == SRS_PROP_TRANSCODE_PROFILE_ID_LIST)
        {
            /* compare the current profile list as source and new list as destination
            gets the delete action info if any profile is missed */
            if ((list_status = CompareProfileIdList(&curr_profile_id_list,
                 &srs_new_list[new_list_index].data.profile_list, &profile_id)) ==
                  PROFILE_LIST_STATUS_UPDATED)
            {
                srs_status |= SRS_STATUS_OK;
                update_info->action = TRANSFORM_UPDATE_ACTION_DEL_SIGNUP;
                update_info->transcode_profile_id = profile_id;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessPropertyDescriptorInfo: Update Action: ", \
                    "TRANSFORM_UPDATE_ACTION_DEL_SIGNUP: profileId:[%d]\n",\
                    profile_id));

            }
            /* compare the new profile list as source and current profile list as destination
            gets the Add sign action info if any profile is added */
            else if ((list_status == PROFILE_LIST_STATUS_EQUAL) &&
                     (list_status = CompareProfileIdList(&srs_new_list[new_list_index].data.profile_list,
                      &curr_profile_id_list, &profile_id)) == PROFILE_LIST_STATUS_UPDATED)

            {
                srs_status |= SRS_STATUS_OK;
                update_info->action = TRANSFORM_UPDATE_ACTION_ADD_SIGNUP;
                update_info->transcode_profile_id = profile_id;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessPropertyDescriptorInfo Update Action: ",  \
                         "TRANSFORM_UPDATE_ACTION_ADD_SIGNUP,"             \
                         "profile_id[%d]\n",profile_id));
                break;
            }
            else if (list_status == PROFILE_LIST_STATUS_INVALID)
            {
                srs_status |= SRS_ERR_BAD_METADATA;
            }
        }
        else if (srs_new_list[new_list_index].descriptor_id == SRS_PROP_BOOKING_SAVE_OPTION)
        {
            update_info->action = TRANSFORM_UPDATE_ACTION_DEL_SIGNUP;
            if (srs_new_list[new_list_index].data.booking_save_option == TRUE)
            {
                update_info->booking_save_option =
                    XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessPropertyDescriptorInfo:booking_save_option",
                "-XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE\n"));
            }
            else
            {
                update_info->booking_save_option =
                    XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessPropertyDescriptorInfo: booking_save_option",  \
                "-XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED\n"));
            }
            srs_status |= SRS_STATUS_OK;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessPropertyDescriptorInfo:",
        "Requested action[%ld],profileId[%d],saveoption[%d],status[%d]", update_info->action,
        update_info->transcode_profile_id, update_info->booking_save_option,
        srs_status));

    return srs_status;
}

static STATUS DestroyTranscodeSession(_in_ MEDIA_SESSION_HANDLE session_handle)
{
    MSP_STATUS msp_status = MSP_STATUS_ERR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR xtv_event_locator = {0};
    XTRANSCODE_BOOKING_STATUS transcode_state = E_XTRANSCODE_BOOKING_STATUS_ILLEGAL;
    XCONTENT_STATUS content_status = E_XCONTENT_STATUS_ILLEGAL;
    MEDIA_SESSION_DESTROY_OPTION destroy_option = E_SESSION_DESTROY_NORMAL;

    msp_status = MSP_GetMediaSessionProperty(session_handle,
        E_SESSION_PROP_PROG_ID, &xtv_event_locator.loc.xtv_prog_id);

    if (msp_status == MSP_STATUS_OK)
    {
        xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;

        xstatus = LPS_API_GetXTVEventTranscodeBookingStatus(&xtv_event_locator, &transcode_state);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventTranscodeBookingStatus ",
            "xstatus = [%ld],transcode_status_info = [%ld]", xstatus, transcode_state));

        xstatus |= LPS_API_GetXTVEventContentStatus(&xtv_event_locator, &content_status);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVEventContentStatus ",
            "xstatus = [%ld],transcode_status_info = [%ld]", xstatus, content_status));
        if (XSTATUS_OK == xstatus)
        {
            /* If transcoding is not yet started or if the item is suspended and there
            is no content then the entry should be removed from the catalog */
            if ( (transcode_state == E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE) ||
                ( (transcode_state == E_XTRANSCODE_BOOKING_STATUS_SUSPENDED) &&
                ( (content_status == E_XCONTENT_STATUS_NO_CONTENT) ||
                  (content_status == E_XCONTENT_STATUS_ILLEGAL) ) ) )
            {
                destroy_option = E_SESSION_DESTROY_REMOVE_HISTORY;
            }
        }

        msp_status = MSP_DestroySession(session_handle, destroy_option);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MSP_DestroySession", " destroy_option[%d],msp_status = %d",
            destroy_option, msp_status));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DestroyTranscodeSession", " msp_status = %d", msp_status));

    return ((msp_status == MSP_STATUS_OK )||(msp_status == MSP_STATUS_ASYNC)) ? OK : ERROR;
}

static BOOLEAN IsFeatureSyncAndGoAuthorized( void )
{
    FEATURE_AUTHORIZATION_INFO auth_info = {FEATURE_ID_NONE, 0, {{0}}};
    SUBSCRIPTION_STATUS subscription_status = CA_INVALID_SUBSCRIPTION;
    STATUS status = ERROR;
    BOOLEAN is_authorized = FALSE;

    auth_info.feature_id = FEATURE_ID_SYNC_AND_GO;

    if (OK == CLIENT_GetFeatureAuthorizationInfo(&auth_info))
    {
        /* if Authorization type configured in client is
           FEATURE_AUTHORIZATION_TYPE_NONE, then no need to validate */
        if (auth_info.authorization_type == FEATURE_AUTHORIZATION_TYPE_NONE)
        {
            is_authorized = TRUE;
        }
        /* if Authorization type configured in client is
           FEATURE_AUTHORIZATION_TYPE_CA_PERSONAL_BITS, then validate personal bit in card*/
        else if (auth_info.authorization_type == FEATURE_AUTHORIZATION_TYPE_CA_PERSONAL_BITS)
        {
            is_authorized = REMOTEBOOKHELPER_IsCAPersonalBitSet(auth_info.data.ca_per_bit_info.region_id,
                                        auth_info.data.ca_per_bit_info.bit_position);
            /* set the is_authorized flag to FALSE, if toggle bit flag value
               configured in client is FALSE and bit is set in card */
            if (is_authorized == auth_info.data.ca_per_bit_info.authorization_flag)
            {
                is_authorized = TRUE;
            }
            else
            {
                is_authorized = FALSE;
            }
        }
        /* if Authorization type configured in client is
           FEATURE_AUTHORIZATION_TYPE_CA_SERVICE_ID, then validate subscription status in card*/
        else if (auth_info.authorization_type == FEATURE_AUTHORIZATION_TYPE_CA_SERVICE_ID)
        {
            status = APICaGetCaServiceSubscriptionStatus(auth_info.data.ca_service_info.ca_service_id,
                &subscription_status);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsFeatureSyncAndGoAuthorized ",
                ":APICaGetCaServiceSubscriptionStatus status[%d] subscripton_status[%d]",
                status, subscription_status));

            if ((status == OK) && (subscription_status == CA_VALID_SUBSCRIPTION))
            {
                is_authorized = TRUE;
            }
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsFeatureSyncAndGoAuthorized",
            " Auth Type[0x%x] is Authorized[%d]", auth_info.authorization_type, is_authorized));
    }

    return is_authorized;
}

static XBOOL IsRemoteTransformAllowed (_in_ LOCATOR *xtv_event_loc)
{
    XBOOL xstatus = XSTATUS_ERROR;
    XBOOL is_allowed = XFALSE;
    XTV_BOOKING_TYPE xtv_booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    XBOOL look_up_table[MAX_XTV_BOOKING_TYPE] = {
        XTRUE, XTRUE, XTRUE, XFALSE, XFALSE,XFALSE, XTRUE, XTRUE, XTRUE, XTRUE,
        XTRUE, XTRUE, XFALSE, XTRUE,XFALSE};

    xstatus = LPS_API_GetXTVEventBookingType(xtv_event_loc, &xtv_booking_type);

    if ((XSTATUS_OK == xstatus) && (xtv_booking_type < MAX_XTV_BOOKING_TYPE))
    {
        is_allowed = look_up_table[xtv_booking_type];
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsRemoteTransformAllowed ",
        ": xtv_booking_type[%ld],is_allowed[%d]", xtv_booking_type, is_allowed));

    return is_allowed;
}

static STATUS GetSessionList(_in_ SESSION_LIST_FILTER* list_filter,
                             _out_ MSP_VIEW_HANDLE *view_handle, _out_ List list)
{
    STATUS status  = ERROR;
    BOOL reording_allowed = FALSE;
    MSP_STATUS  msp_status  = MSP_STATUS_ERR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetSessionList: Input: List Filter ",        \
        "- Address = 0x%x,OutParam: List - Address = 0x%x", list_filter, list));

    if (NULL != list)
    {
        msp_status = CreateSessionViewHandle(list_filter, view_handle, &reording_allowed);

        if (msp_status == MSP_STATUS_OK)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    " Calling MSP_GetSessionList", " with Param: Handle = %ld", view_handle));

            msp_status = MSP_GetSessionList(*view_handle, list);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "MSP_GetSessionList returned.",          \
                " Status = %d. Output: Session List - Address = 0x%x",  msp_status, list));

            if (msp_status == MSP_STATUS_OK)
            {
                status = OK;
            }
            else
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetSessionList",
                    ": ERROR: in MSP_GetSessionList"));
            }
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetSessionList",
                ": ERROR: in MSP_CreateSessionViewHandle"));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "GetSessionList", " ERROR: Null Params Passed"));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetSessionList", ", return status = %d", status));
    return status;
}

static MSP_STATUS CreateSessionViewHandle (_in_ SESSION_LIST_FILTER* list_filter,
    _out_ MSP_VIEW_HANDLE *view_handle,_out_ BOOL* reording_allowed)
{
    MSP_VIEW_CREATE_PARAMS view_params = {0};
    MSP_STATUS msp_status  = MSP_STATUS_ERR;

    if (list_filter != NULL || view_handle != NULL)
    {
        /* ULive01918757 [LIVE] Asset booked for downloading is not seen in Download manager tab after roll forward
        Pass the client Id MSP_CLIENT_ID_ALL so that MSP gives all the sessions which belongs to LPS
        client ID [with LPS build] and AppEngine client ID [without LPS build] */
        view_params.client_id   = MSP_CLIENT_ID_ALL;

        view_params.sess_filter = list_filter->filter_type;
        view_params.sess_sort_order = list_filter->sort_order;
        view_params.session_type = list_filter->session_type;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Calling MSP_CreateSessionViewHandle with params: View Params -", \
            "Client ID = %ld, Session Filter = %ld, Session Sort Order = %ld,"     \
            "Session Type = %ld",view_params.client_id, view_params.sess_filter,   \
            view_params.sess_sort_order,view_params.session_type));

        msp_status = MSP_CreateSessionViewHandle(view_params, view_handle,
            reording_allowed);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MSP_CreateSessionViewHandle returned.",     \
            " Status = %d.Output: View Handle = %ld, Reording_allowed  = %d", msp_status, view_handle,\
            *reording_allowed));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CreateSessionViewHandle", " ERROR: Null Params Passed"));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CreateSessionViewHandle", " msp_status[%d]",msp_status));
    return msp_status;
}

static MSP_STATUS SetSessionPosition(_in_ MEDIA_SESSION_HANDLE media_session_handle,
    _in_ ULONG new_position,_in_ ULONG user_data)
{
    STATUS status = OK;
    MSP_STATUS msp_status = MSP_STATUS_ERR;
    SESSION_LIST_FILTER  list_filter = {0};
    BOOL reording_allowed = FALSE;

    if (INVALID_VIEW_HANDLE == f_set_position_view_handle)
    {
        list_filter.filter_type = E_FILTER_CLIENT_ALL_SESSIONS;
        list_filter.session_type = E_TRANSCODE_MEDIA_SESSION;
        list_filter.sort_order = E_SORT_LIST_POSN;

        status = CreateSessionViewHandle(&list_filter, &f_set_position_view_handle, &reording_allowed);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SetSessionPosition",
            ": status[%d],view_handle[%d], reording_allowed[%d]", status, f_set_position_view_handle, reording_allowed));
    }

    if ((OK == status) && (INVALID_VIEW_HANDLE != f_set_position_view_handle))
    {
        msp_status = MSP_SetSessionPosition(f_set_position_view_handle, media_session_handle,
            new_position, user_data);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 " MSP_SetSessionPosition", ": new_position[%ld],msp_status[%d]",
                 new_position, msp_status));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SetSessionPosition", ": view_handle[%ld],reording_allowed[%d]",
            f_set_position_view_handle, reording_allowed));
    }
    return msp_status;
}

#endif /* FEATURE_SYNC_AND_GO */


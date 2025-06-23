/*******************************************************************************
*            Copyright (c) Synamedia Limited 2019                              *
*                                                                              *
*            P R O P R I E T A R Y & C O N F I D E N T I A L                   *
********************************************************************************
* The copyright of this code and related documentation together with           *
* any other associated intellectual property rights are vested in              *
* Synamedia Limited and may not be used except in accordance with the terms    *
* of the licence that you have entered into with Synamedia Limited.            *
* Use of this material without an express license from Synamedia Limited       *
* shall be an infringement of copyright and any other intellectual             *
* property rights that may be incorporated with this material.                 *
*******************************************************************************/

/*! \file lps_remotecdsaction.c
 *  \brief CDS Remote action Handling.
 *
 *  Handles remote CDS commands from companion device
 *  Refer doc. NDS_MW_CORE_PVR_PLUGIN_API_Reference_Manual
 *
 *  \see lpsapi_remotecdsaction.h
 *  \see lpsapi_common.h
 *
 *  $$Author: $ Franklin Jesudhas
 */

#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xsignup.h"
#include "xpush_types.h"

#include "apitype.h"
#include "apievent.h"
#include "api_upnp.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apidbm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "coredbg.h"
#include "locator.h"
#include "apixdbg.h"
#include "apicontext.h"

/* MSP Headers */
#include "mspif.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "service_common.h"

#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_util.h"
#include "remotebookhelper.h"
#include "lpsapi_remotecdsaction.h"
#include "lpsapi_remotetransformaction.h"
#include "lps_init.h"
#include "lps_debug.h"

/*******************************************************************************
*                                     Defines                                  *
*******************************************************************************/

/* Length of the reply buffer */
#define ACTION_REPLY_BUF_LEN 82
/* Minimum keep status property buffer length */
#define MIN_KEEP_PROP_LEN 1
/* Minimum last playback property buffer length */
#define MIN_LAST_PB_POS_PROP_LEN 4
/* Minimum destroy object buffer length */
#define MIN_DESTROY_OBJ_LEN 5
/* Minimum destroy with security key object buffer length */
#define MIN_DESTROY_SK_OBJ_LEN 12
/* Action Id field size */
#define ACTION_ID_FIELD_SIZE 2
/* Action desc length size */
#define ACTION_DESC_LENGTH_FIELD_SIZE 2
/* Action Id field size */
#define ACTION_REPLY_FIELD_SIZE 2
/* Minimum viewed / fully viewed status property buffer length */
#define MIN_VIEWED_PROP_LEN 1
/* Error desc length field offset */
#define DESC_LENGTH_FIELD_OFFSET 2
/* Length of the reply buffer */
#define SECURITY_KEY_LENGTH 4

/*******************************************************************************
*                          Local Function Declarations                         *
*******************************************************************************/

static STATUS ProcessCDSRequest (_in_ UBYTE *payload);
static UBYTE ProcessDestroyCatalogObject (_in_ UBYTE *payload, _in_ USHORT length);
static UBYTE ProcessDestroyCatalogObjectUsingSecurityKey(_in_ UBYTE *payload, _in_ USHORT length);
static UBYTE ProcessUpdateCatalogObject (_in_ UBYTE *payload, _in_ USHORT length,_in_ BOOLEAN is_pin_available,
    _out_ STATUS *status);
static XSTATUS UpdateEventNameProperty (_in_ UBYTE *payload, _in_ LOCATOR *xtv_event_loc,
    _in_ XTV_BOOKING_TYPE xtv_booking_type, _in_ USHORT property_length);
static XSTATUS UpdateLastPlaybackPosProperty (_in_ UBYTE *payload, _in_ LOCATOR *xtv_event_loc,
    _in_ XTV_BOOKING_TYPE xtv_booking_type, _in_ USHORT property_length);
static XSTATUS UpdateFullyViewedStatusProperty(_in_ UBYTE *payload,
    _in_ LOCATOR *xtv_event_loc, _in_ XTV_BOOKING_TYPE xtv_booking_type,
    _in_ USHORT property_length);
static XSTATUS UpdateViewedStatusProperty(_in_ UBYTE *payload,
    _in_ LOCATOR *xtv_event_loc, _in_ XTV_BOOKING_TYPE xtv_booking_type,
    _in_ USHORT property_length);
static UBYTE ValidateSecurityKeyFromPayload(_in_ UBYTE **payload, _out_ USHORT* length);
static UBYTE VerifyPassword(_in_ UBYTE *password_data, _in_ UBYTE password_length);
static XSTATUS SetXTVEventDiskStorageType(_in_ XTV_BOOKING_TYPE xtv_booking_type,
    _in_ XTV_EVENT_DISK_INFO *disk_info,_in_ LOCATOR *xtv_event_loc);
static XSTATUS UpdateBookingKeepStatusProperty (_in_ UBYTE *payload,
    _in_ LOCATOR *xtv_event_loc,_in_ XTV_BOOKING_TYPE xtv_booking_type,_in_ USHORT property_length);
static XSTATUS UpdateSignupBookingSaveProperty(_in_ UBYTE *payload, _in_ LOCATOR *xtv_event_loc,
    _in_ USHORT property_length);

/* Below functions used for Debugging purpose only */
#ifdef PRINT_ACTION_DESC_DBG
static void PrintActionDescriptor(_in_ UBYTE *byte_array, _in_ USHORT desc_len);
#endif /*PRINT_ACTION_DESC_DBG*/

/*******************************************************************************
*                          Public Function Definitions                         *
*******************************************************************************/
STATUS LPS_API_REMOTECDSACTION_Handler (_in_ void *payload)
{
    STATUS status = ERROR;
    PL_CDS_ACTION_REQUEST *cds_payload = (PL_CDS_ACTION_REQUEST *)payload;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTECDSACTION_Handler", "Entry"));

    if (NULL == cds_payload)
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "LPS_API_REMOTECDSACTION_Handler : ", "Null payload"));
        return status;
    }

    status = ProcessCDSRequest (cds_payload->desc_buffer);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "LPS_API_REMOTECDSACTION_Handler : ", "status [%d]", status));

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_API_REMOTECDSACTION_Handler", "Exit"));

    return status;
}

UBYTE LPS_API_REMOTECDSACTION_ProcessDestroyObject(
    _in_ USHORT action_id, _in_ UBYTE *payload, _in_ USHORT desc_length)
{
    UBYTE ret_val = ACTION_FAILED;

    if ((NULL == payload) || (0 == desc_length))
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "LPS_API_REMOTECDSACTION_ProcessDestroyObject : ", "Null payload"));
        return ret_val;
    }

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTECDSACTION_ProcessDestroyObject", "Entry"));

    switch (action_id)
    {
    case CDS_ACTION_DESTROY_CATALOG_OBJECT:
        /* Action ID for Destroy Object*/
        ret_val = ProcessDestroyCatalogObject (payload, desc_length);
        break;

    case CDS_ACTION_SK_DESTROY_CATALOG_OBJECT:
        /* Action ID associated with security key(PIN)for Destroy Object*/
        ret_val = ProcessDestroyCatalogObjectUsingSecurityKey(payload, desc_length);
        break;

    default:
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "LPS_API_REMOTECDSACTION_ProcessDestroyObject : ", "called wrongly"));
        break;
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_API_REMOTECDSACTION_ProcessDestroyObject", "Exit"));
    LPS_MUTEX_UNLOCK;
    return ret_val;
}

UBYTE LPS_API_REMOTECDSACTION_ProcessTranscodeActions(
    _in_ UBYTE *payload, _in_ USHORT desc_length, _in_out_ CDS_ACTION_DESCRIPTOR_DATA *action_desc)
{
    UBYTE ret_val = ACTION_FAILED;

#ifdef FEATURE_SYNC_AND_GO
    if ((NULL == payload) || (0 == desc_length) || (NULL == action_desc))
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "LPS_API_REMOTECDSACTION_ProcessTranscodeActions : ", "Null payload"));
        return ret_val;
    }

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTECDSACTION_ProcessTranscodeActions", "Entry"));

    switch (action_desc->action_id)
    {
        case CDS_ACTION_TFM_TRANSCODE_OBJECT:
            ret_val = LPS_API_REMOTETRANSFORMACTION_ProcessTrancodeObject(payload,
                desc_length, action_desc);
            break;

        case CDS_ACTION_TFM_CANCEL_TRANSCODE_OBJECT:
            ret_val = LPS_API_REMOTETRANSFORMACTION_ProcessCancelTrancodeObject(payload,
                desc_length);
            break;

        case CDS_ACTION_DELETE_RESOURCE:
            ret_val = LPS_API_REMOTETRANSFORMACTION_ProcessDeleteResource(payload,
                desc_length);
            break;

        case CDS_ACTION_TFM_GET_TRANSCODE_POSITION:
            ret_val = LPS_API_REMOTETRANSFORMACTION_ProcessGetTranscodeQueuePosition(payload,
                desc_length, action_desc);
            break;

        case CDS_ACTION_TFM_SET_TRANSCODE_POSITION:
            ret_val = LPS_API_REMOTETRANSFORMACTION_ProcessSetTranscodeQueuePosition(payload,
                desc_length, action_desc);
            break;
        default:
            LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "LPS_API_REMOTECDSACTION_ProcessTranscodeActions : ", "called wrongly"));
            break;
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_API_REMOTECDSACTION_ProcessTranscodeActions", "Exit"));
    LPS_MUTEX_UNLOCK;
#endif
    return ret_val;
}

XSTATUS LPS_API_REMOTECDSACTION_UpdateProperties(_in_ UBYTE *payload,
    _in_ LOCATOR *xtv_event_loc, _in_ XTV_BOOKING_TYPE xtv_booking_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT property_id = 0;
    USHORT property_length = 0;

    if ((NULL == payload) || (NULL == xtv_event_loc))
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "LPS_API_REMOTECDSACTION_UpdateProperties : ", "Null payload"));
        return xstatus;
    }

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTECDSACTION_UpdateProperties", "Entry"));

    /*  Property Id - 2 bytes
        Property Length - 2 bytes */
    GET_USHORT_FROM_BE_PAYLOAD (property_id, payload);
    GET_USHORT_FROM_BE_PAYLOAD (property_length, payload);

    switch (property_id)
    {
    case CDS_UPDATE_PROP_EVENT_NAME:
        xstatus = UpdateEventNameProperty (payload, xtv_event_loc,
            xtv_booking_type, property_length);
        break;

    case CDS_UPDATE_PROP_BOOKING_TYPE:
        /* Not supported */
        xstatus = XSTATUS_ERROR;
        break;

    case CDS_UPDATE_PROP_LAST_PLAYBACK_POSITION:
        xstatus = UpdateLastPlaybackPosProperty (payload, xtv_event_loc,
            xtv_booking_type, property_length);
        break;

    case CDS_UPDATE_PROP_PLAYBACK_STATUS:
        /* Not supported */
        xstatus = XSTATUS_ERROR;
        break;

    case CDS_UPDATE_PROP_BOOKING_KEEP_STATUS:
       xstatus = UpdateBookingKeepStatusProperty (payload, xtv_event_loc,
            xtv_booking_type, property_length);

        break;

    case CDS_UPDATE_PROP_FULLY_VIEWED_STATUS:
        xstatus = UpdateFullyViewedStatusProperty (payload, xtv_event_loc,
            xtv_booking_type, property_length);
        break;

    case CDS_UPDATE_PROP_VIEWED_STATUS:
        xstatus = UpdateViewedStatusProperty (payload, xtv_event_loc,
            xtv_booking_type, property_length);
        break;

    case CDS_UPDATE_PROP_SIGNUP_BOOKING_SAVE :
        xstatus = UpdateSignupBookingSaveProperty(payload, xtv_event_loc,
            property_length);
        break;
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_API_REMOTECDSACTION_UpdateProperties", "Exit"));
    LPS_MUTEX_UNLOCK;
    return xstatus;
}

UBYTE LPS_API_REMOTECDSACTION_ValidateSecurityKeyFromPayload(
    _in_ UBYTE** payload,_out_ USHORT *length)
{
    UBYTE cds_error_code = ACTION_SUCCESS;

    if ((NULL == payload) || (NULL == length))
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "LPS_API_REMOTECDSACTION_ValidateSecurityKeyFromPayload : ", "Null payload"));
        return ACTION_FAILED;
    }

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTECDSACTION_ValidateSecurityKeyFromPayload", "Entry"));
    cds_error_code = ValidateSecurityKeyFromPayload(payload, length);

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_API_REMOTECDSACTION_ValidateSecurityKeyFromPayload", "Exit"));
    LPS_MUTEX_UNLOCK;
    return cds_error_code;
}

STATUS LPS_API_REMOTECDSACTION_ConstructAndNotifyActionReply(
    _in_ CDS_ACTION_DESCRIPTOR_DATA *reply_desc_data)
{
    STATUS status = ERROR;
    UBYTE *buff_data = NULL;
    UBYTE *desc_length_offset = NULL;
    USHORT desc_length = 0;
    UBYTE action_reply[ACTION_REPLY_BUF_LEN] = {0};
    UBYTE price_str_len = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPS_API_REMOTECDSACTION_ConstructAndNotifyActionReply", "Entry"));

    if (NULL == reply_desc_data)
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "LPS_API_REMOTECDSACTION_ConstructAndNotifyActionReply : ", "Null reply Data"));
        return status;
    }

    /*********The Action reply descriptor is generic for all CDS reply ********/
    /** -----------------------------------------------------------------------
      *  Descriptor field name                  Length
      *  ---------------------                  --------
      *  Action ID                              2 Bytes
      *  Length                                 2 Bytes
      *  Private_data                           4 Bytes
      *  Requested_action                       2 Bytes
      *  Status/error_code                      1 Byte
      *
      *  if(Requested_action == CDS_ACTION_TFM_TRANSCODE_OBJECT)
      *  Program  ID                            4 Bytes
      *
      *  if(Requested_action == CDS_ACTION_TFM_GET_TRANSCODE_POSITION)
      *  Queue_position                         4 Bytes
      *  Queue_size                             4 Bytes
      *
      *  if(Requested_action == CDS_ACTION_GET_OFFER_DETAILS)
      *  Entitlement_type                       1 Byte
      *  Entitlement_status                     1 Byte
      *  Currency_code                          3 Bytes
      *  Price_string_length                    1 Byte
      *  Price_string                           (Price_string_length * 1 Byte)
      *  Problem_array_length                   1 Byte
      *  Problem_array                          (Problem_array_length(16 Bytes) * 1 Byte)
      *  pin_required                           1 Byte
      *  user_problem                           4 Byte
      *
      *  if(Requested_action == CDS_ACTION_GET_DEVICE_INFORMATION)
      *  Device_info_value                      4 Bytes
      * ---------------------------------------------------------------------**/

    buff_data = action_reply;

    /* Append the action id with payload */
    APPEND_USHORT_TO_BE_PAYLOAD(buff_data, CDS_ACTION_REPLY);

    /* Appeding of length will be done at last, once the whole reply descriptor
       is defined*/
    desc_length_offset = buff_data;
    buff_data += sizeof(USHORT);

    /* Append the private data with payload */
    APPEND_ULONG_TO_BE_PAYLOAD(buff_data, reply_desc_data->private_data);
    desc_length += sizeof(ULONG);

    /* Append the requested cds action id with payload */
    APPEND_USHORT_TO_BE_PAYLOAD(buff_data, reply_desc_data->action_id);
    desc_length += sizeof(USHORT);

    /* Append the requested cds action status with payload */
    APPEND_UBYTE_TO_PAYLOAD(buff_data, reply_desc_data->action_status);
    desc_length += sizeof(UBYTE);

    if (reply_desc_data->action_status == ACTION_SUCCESS)
    {
        if ((reply_desc_data->action_id == CDS_ACTION_TFM_TRANSCODE_OBJECT) &&
            (reply_desc_data->program_id != XPROGRAM_ID_ILLEGAL))
        {
            /* Append the requested cds Program id with payload */
            APPEND_ULONG_TO_BE_PAYLOAD(buff_data, reply_desc_data->program_id);
            desc_length += sizeof(ULONG);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "LPS_API_REMOTECDSACTION_ConstructAndNotifyActionReply : ",
                    "program_id [%ld]", reply_desc_data->program_id));
        }
        else if (reply_desc_data->action_id == CDS_ACTION_TFM_GET_TRANSCODE_POSITION)
        {
            /* Append the queue_position with payload */
            APPEND_ULONG_TO_BE_PAYLOAD(buff_data, reply_desc_data->queue_position);
            desc_length += sizeof(ULONG);

            /* Append the queue_size with payload */
            APPEND_ULONG_TO_BE_PAYLOAD(buff_data, reply_desc_data->queue_size);
            desc_length += sizeof(ULONG);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_REMOTECDSACTION_ConstructAndNotifyActionReply : ",
                "queue_position [%ld],queue_size[%d]",
                reply_desc_data->queue_position, reply_desc_data->queue_size));
        }
        else if (reply_desc_data->action_id == CDS_ACTION_GET_OFFER_DETAILS)
        {
            /* Append the entitlement_type with payload */
            APPEND_UBYTE_TO_PAYLOAD(buff_data, reply_desc_data->entitlement_type);
            desc_length += sizeof(UBYTE);

            /* Append the entitlement_status with payload */
            APPEND_UBYTE_TO_PAYLOAD(buff_data, reply_desc_data->entitlement_status);
            desc_length += sizeof(UBYTE);

            /* Append the currecy code with payload */
            memcpy_s((void *)buff_data,
                    CURRENCY_CODE_STR_LEN,
                    (const void *)reply_desc_data->currency_code,
                    CURRENCY_CODE_STR_LEN);
            buff_data += CURRENCY_CODE_STR_LEN;
            desc_length += CURRENCY_CODE_STR_LEN;

            price_str_len = strnlen_s((const char *)reply_desc_data->price_array,
                EPGE_MAX_PRICE_STRING_LENGTH);

            /* Append the price_string length with payload */
            APPEND_UBYTE_TO_PAYLOAD(buff_data, price_str_len);
            desc_length += sizeof(UBYTE);

            /* Append the price_string with payload */
            memcpy_s((void *)buff_data,
                    price_str_len,
                    (const void *)reply_desc_data->price_array,
                    price_str_len);
            buff_data += price_str_len;
            desc_length += price_str_len;

            /* Append the problem length with payload */
            APPEND_UBYTE_TO_PAYLOAD(buff_data, CA_MAX_NUM_PROBLEM_BYTES);
            desc_length += sizeof(UBYTE);

            /* Append the problem array with payload */
            memcpy_s((void *)buff_data,
                CA_MAX_NUM_PROBLEM_BYTES,
                (const void *)reply_desc_data->problem,
                CA_MAX_NUM_PROBLEM_BYTES);
            buff_data += CA_MAX_NUM_PROBLEM_BYTES;
            desc_length += CA_MAX_NUM_PROBLEM_BYTES;

            /* Append the pin_required with payload */
            APPEND_UBYTE_TO_PAYLOAD(buff_data, reply_desc_data->pin_required);
            desc_length += sizeof(UBYTE);

            /* Append the user_problem with payload */
            APPEND_ULONG_TO_BE_PAYLOAD(buff_data, reply_desc_data->user_problem);
            desc_length += sizeof(ULONG);
        }
        else if (reply_desc_data->action_id == CDS_ACTION_GET_DEVICE_INFORMATION)
        {
            /* Append the Device_info_value with payload */
            APPEND_ULONG_TO_BE_PAYLOAD(buff_data, reply_desc_data->extra_info);
            desc_length += sizeof(ULONG);
        }
    }
    /* Append the descriptor length with payload */
    APPEND_USHORT_TO_BE_PAYLOAD(desc_length_offset, desc_length);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "LPS_API_REMOTECDSACTION_ConstructAndNotifyActionReply : ", "desc_length [%ld]",
             desc_length));

#ifdef PRINT_ACTION_DESC_DBG
    PrintActionDescriptor(action_reply,(ACTION_REPLY_BUF_LEN));
#endif /*PRINT_ACTION_DESC_DBG*/

    status = APIUmsCdsSendActionReply (action_reply);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "APIUmsCdsSendActionReply : ", "status [0x%X]", status));

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPS_API_REMOTECDSACTION_ConstructAndNotifyActionReply", "Exit"));
    return status;
}

/* Maps the corresponding error for action reply descriptor*/
UBYTE LPS_API_REMOTECDSACTION_MapXstatusErrorCodes (_in_ XSTATUS xstatus)
{
    UBYTE retval = ACTION_FAILED;

    switch (xstatus)
    {
        case XSTATUS_OK:
            retval = ACTION_SUCCESS;
            break;

        case XSTATUS_ERROR:
            retval = ACTION_FAILED;
            break;

        case XSTATUS_NO_SUCH_PROG:
            retval = NO_SUCH_RESOURCE;
            break;

        case XSTATUS_IP_ERR_ACCESS_FORBIDDEN:
            retval = RESOURCE_ACCESS_DENIED;
            break;

        case XSTATUS_CANT_DEL:                 /* No break - Fall Through*/
        case XSTATUS_CANT_SET_PROP:
            retval = RESTRICTED_OBJECT;
            break;
        default:
            retval = ACTION_FAILED;
            break;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "LPS_API_REMOTECDSACTION_MapXstatusErrorCodes : ", "xstatus[%d], retval[%d]", xstatus, retval));

    return retval;
}

/*******************************************************************************
*                          Local Function Definitions                          *
*******************************************************************************/
static STATUS ProcessCDSRequest (_in_ UBYTE *payload_ptr)
{
    STATUS status = ERROR;
    CDS_ACTION_DESCRIPTOR_DATA action_desc = {0};
    UBYTE ret_val = ACTION_FAILED;
    UBYTE *payload = payload_ptr;
    USHORT desc_length = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "ProcessCDSRequest", "Entry"));

    if (NULL == payload)
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "ProcessCDSRequest: ", "status = %d ", status));
        return status;
    }

    /** The below specified fields are generic for all CDS action **/
    /**  Descriptor field name                                  Length
      * ------------------------------------------------------------------
      *  Action_id(CDS_ACTION_ID)                               2 Bytes
      *  Length                                                 2 Bytes
      *  Private_data(To be returned in Action Reply)           4 Bytes
      */

    /* Gets the transform action id from UMS-CDS-Plugin */
    GET_USHORT_FROM_BE_PAYLOAD(action_desc.action_id, payload);

    /* Gets the transform action descriptor length */
    GET_USHORT_FROM_BE_PAYLOAD(desc_length, payload);

#ifdef PRINT_ACTION_DESC_DBG
    PrintActionDescriptor(payload-(sizeof(ULONG)),(desc_length + sizeof(ULONG)));
#endif /*PRINT_ACTION_DESC_DBG*/

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "ProcessCDSRequest: ", "Action id 0x%X Length %d",
             action_desc.action_id, desc_length));

    if (desc_length < MIN_CDS_LEN)
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "ProcessCDSRequest: ", "Corruped Payload"));
    }
    else
    {
        /* The Request has unique private data handle which will be returned
        when replying the action status*/
        GET_ULONG_FROM_BE_PAYLOAD(action_desc.private_data, payload);
        desc_length -= PRIV_DATA_FIELD_SIZE;

        switch (action_desc.action_id)
        {
            case CDS_ACTION_SK_DESTROY_CATALOG_OBJECT:
            case CDS_ACTION_DESTROY_CATALOG_OBJECT:
                /* Action ID for Destroy Object*/
                ret_val = LPS_API_REMOTECDSACTION_ProcessDestroyObject(action_desc.action_id,
                    payload, desc_length);
                break;

            case CDS_ACTION_SK_UPDATE_CATALOG_OBJECT:
                /* Action ID associated with security key(PIN)for update Object*/
                ret_val = ProcessUpdateCatalogObject (payload, desc_length, TRUE, &status);
                break;

            case CDS_ACTION_UPDATE_CATALOG_OBJECT:
                /* Action ID for update Object*/
                ret_val = ProcessUpdateCatalogObject (payload, desc_length, FALSE, &status);
                break;

#ifdef FEATURE_SYNC_AND_GO
            case CDS_ACTION_DELETE_RESOURCE:
            case CDS_ACTION_TFM_CANCEL_TRANSCODE_OBJECT:
            case CDS_ACTION_TFM_TRANSCODE_OBJECT:
            case CDS_ACTION_TFM_GET_TRANSCODE_POSITION:
            case CDS_ACTION_TFM_SET_TRANSCODE_POSITION:
                ret_val = LPS_API_REMOTECDSACTION_ProcessTranscodeActions(payload,
                    desc_length, &action_desc);
                break;
#endif /*FEATURE_SYNC_AND_GO*/

            default:
                ret_val = ACTION_FAILED;
                status = STATUS_NOT_HANDLED;
                break;

        }/* End switch*/
    }

    if (STATUS_NOT_HANDLED != status)
    {
        status = APIUpnpFreePayloadBuffer(payload_ptr);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "APIUpnpFreePayloadBuffer ", "status 0x%X, ret_val = [%d]",
                 status, ret_val));

        /* Action status will not be notified,as the request is in progress,
        it will be notified once the request is processed completely*/
        if (REQUEST_IN_PROGRESS != ret_val)
        {
            action_desc.action_status = ret_val;
            status |= LPS_API_REMOTECDSACTION_ConstructAndNotifyActionReply(&action_desc);
        }
    }

    status = (ret_val == ACTION_SUCCESS) ? OK : ERROR;

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "ProcessCDSRequest ", "Exit status = [%d]", status));

    return status;
}

static UBYTE ProcessDestroyCatalogObject(_in_ UBYTE *payload, _in_ USHORT length)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG prog_id = 0;
    LOCATOR xtv_event_loc = { 0 };
    REMOTE_DELETION_FAILURE_REASON reason_code = REMOTE_DELETION_FAILURE_REASON_NONE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "ProcessDestroyCatalogObject Entry"," length = [%d]", length));

    if (length == MIN_DESTROY_OBJ_LEN)
    {
        /*  Program Id - 4 bytes
            Reserved - 1 byte
            */
        GET_ULONG_FROM_BE_PAYLOAD(prog_id, payload);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "ProcessDestroyCatalogObject: ", "Program Id 0x%lX", prog_id));

        xtv_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_event_loc.loc.xtv_prog_id = prog_id;

        xstatus =
            REMOTEBOOKHELPER_CancelBooking(&xtv_event_loc,
                                           XTV_EVENT_CANCEL_OPTION_DELETE, &reason_code);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "ProcessDestroyCatalogObject: ", "Corrupted Length [%d]", length));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "ProcessDestroyCatalogObject ", "Exit, xstatus = [%d] reason_code = [%d]", xstatus, reason_code));

    return LPS_API_REMOTECDSACTION_MapXstatusErrorCodes (xstatus);
}

static UBYTE ProcessDestroyCatalogObjectUsingSecurityKey(
    _in_ UBYTE *payload, _in_ USHORT length)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG program_id = XPROGRAM_ID_ILLEGAL;
    LOCATOR xtv_event_loc = { 0 };
    UBYTE cds_error_code = ACTION_SUCCESS;
    REMOTE_DELETION_FAILURE_REASON reason_code = REMOTE_DELETION_FAILURE_REASON_NONE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "ProcessDestroyCatalogObjectUsingSecurityKey ", "Entry, length = [%d]",
                    length));

    if (length >= MIN_DESTROY_SK_OBJ_LEN)
    {
        /*Retriving 4 bytes of program id from payload */
        GET_ULONG_FROM_BE_PAYLOAD(program_id,payload);
        length = length - 4;

        if (program_id != XPROGRAM_ID_ILLEGAL)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "ProcessDestroyCatalogObjectUsingSecurityKey: ", "program_id %ld",
                     program_id));

            xtv_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_event_loc.loc.xtv_prog_id = program_id;

            cds_error_code = ValidateSecurityKeyFromPayload(&payload, &length);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "ProcessDestroyCatalogObjectUsingSecurityKey : ", "cds_error_code = [%d], length = [%d]",
                     cds_error_code, length));

            if (cds_error_code == ACTION_SUCCESS)
            {
                /* Here Lock check is not required as it is already done to
                   process the SecurityKey */
                xstatus =
                    REMOTEBOOKHELPER_CheckRemoteDeletionAllowed(&xtv_event_loc,
                                                                FALSE, &reason_code);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "REMOTEBOOKHELPER_CheckRemoteDeletionAllowed : ", "xstatus = [%d], reason_code = [%d]",
                    xstatus, reason_code));

                if (XSTATUS_OK == xstatus)
                {
                    xstatus =
                        LPS_API_CancelXTVEvent(&xtv_event_loc,
                                               XTV_EVENT_CANCEL_OPTION_DELETE);

                    /* TODO : AMS LOGGING */

                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                             "LPS_API_CancelXTVEvent : ", "xstatus = [%d]", xstatus));
                }
            }
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "ProcessDestroyCatalogObjectUsingSecurityKey : ", "invalid program id"));
            xstatus = XSTATUS_ERROR;
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                   "ProcessDestroyCatalogObjectUsingSecurityKey :", " xstatus = [%d]",
                   xstatus));

    if (ACTION_SUCCESS == cds_error_code)
    {
        cds_error_code = LPS_API_REMOTECDSACTION_MapXstatusErrorCodes (xstatus);
    }
    return cds_error_code;
}

/*Same API is duplicated in remotecdsaction.c to handle FEATURE_HEP_BILL_ON_VIEW,
  any code change here needs to be updated in remotecdsaction.c as well */
/** Process the update action based on SecurityKey available or not, if SecurityKey
present in the given payload,the pin validation will be done otherwise not **/
static UBYTE ProcessUpdateCatalogObject (_in_ UBYTE *payload,
    _in_ USHORT length,_in_ BOOLEAN is_pin_available, _out_ STATUS *status)
{
    ULONG prog_id = 0;
    UBYTE num_properties = 0;
    UBYTE property_count = 0;
    USHORT property_id = 0;
    USHORT property_length = 0;
    UBYTE ret_val = ACTION_FAILED;
    LOCATOR xtv_event_loc = {0x00};
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_BOOKING_TYPE xtv_booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "ProcessUpdateCatalogObject Entry" ," length = [%d]",
                    length));

    if ( ((is_pin_available == FALSE) && (length >= MIN_UPDATE_OBJ_LEN)) ||
         ((is_pin_available == TRUE) && (length >= MIN_UPDATE_SK_OBJ_LEN)) )
    {
        ret_val = ACTION_SUCCESS;

        /*  Program Id - 4 bytes */
        GET_ULONG_FROM_BE_PAYLOAD (prog_id, payload);
        length -= PROG_ID_FIELD_SIZE;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "ProcessUpdateCatalogObject: ", "Program Id 0x%lX", prog_id));

        xtv_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_event_loc.loc.xtv_prog_id = prog_id;

        xstatus =
            LPS_API_GetXTVEventBookingType(&xtv_event_loc, &xtv_booking_type);

        xstatus = xtv_booking_type < MAX_XTV_BOOKING_TYPE ? xstatus : XSTATUS_ERROR;

        /* Check the SecurityKey is available in the payload
        then validate the user pin value otherwise not */
        if (TRUE == is_pin_available)
        {
            ret_val = ValidateSecurityKeyFromPayload(&payload, &length);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "ProcessUpdateCatalogObject : ",
                    "ValidateSecurityKeyFromPayload return ret_val [%d], length [%d]",
                    ret_val, length));
        }

        if (ret_val == ACTION_SUCCESS)
        {
            GET_UBYTE_FROM_PAYLOAD(num_properties, payload);
            length--;

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "ProcessUpdateCatalogObject : ", "Num of Properties [%d], Length [%d]",
                     num_properties, length));

            /* Terminate the loop while setting up a property fails. */
            for (property_count = 0; (property_count < num_properties) && (xstatus == XSTATUS_OK);
                 property_count++)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                         "ProcessUpdateCatalogObject : ", "Remaining Length [%d]",
                         length));

                if (length < UPDATE_OBJ_HDR_LEN)
                {
                    xstatus = XSTATUS_ERROR;
                    break;
                }

                /*  Property Id - 2 bytes
                    Property Length - 2 bytes */
                GET_USHORT_FROM_BE_PAYLOAD (property_id, payload);
                GET_USHORT_FROM_BE_PAYLOAD (property_length, payload);
                length -= UPDATE_OBJ_HDR_LEN;

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                         "ProcessUpdateCatalogObject : ",
                         "Payload Length %d Property id [0x%X] Property Length [%d]",
                         length, property_id, property_length));

                if (length < property_length)
                {
                    LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "ProcessUpdateCatalogObject : ", "Corrupted Payload"));
                    xstatus = XSTATUS_ERROR;
                    break;
                }

                switch (property_id)
                {
                    case CDS_UPDATE_PROP_EVENT_NAME:
                    case CDS_UPDATE_PROP_BOOKING_TYPE:
                    case CDS_UPDATE_PROP_LAST_PLAYBACK_POSITION:
                    case CDS_UPDATE_PROP_PLAYBACK_STATUS:
                    case CDS_UPDATE_PROP_BOOKING_KEEP_STATUS:
                    case CDS_UPDATE_PROP_FULLY_VIEWED_STATUS:
                    case CDS_UPDATE_PROP_VIEWED_STATUS:
                    case CDS_UPDATE_PROP_SIGNUP_BOOKING_SAVE:
                    /* Property id and property length is extracted once again in the below API,
                       hence moving the pointer in the payload backward (payload - (2 * sizeof(USHORT)) */
                    xstatus = LPS_API_REMOTECDSACTION_UpdateProperties((payload - (2 * sizeof(USHORT))),
                        &xtv_event_loc, xtv_booking_type);
                        break;

                case CDS_UPDATE_PROP_VIEWED_REPORTED:
                /* Update reported view property for the feature
                   FEATURE_HEP_BILL_ON_VIEW is handled in Appengine */
                    *status = STATUS_NOT_HANDLED;
                    break;

                    default:
                        xstatus = XSTATUS_ERROR;
                        *status = STATUS_NOT_HANDLED;
                        break;
                } /* End of switch(property_id)*/

                length -= property_length;
                payload += property_length;
            } /* End of for loop*/
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "ProcessUpdateCatalogObject : ", "Corrupted Length [%d]", length));
    }

    if (ACTION_SUCCESS == ret_val)
    {
        ret_val = LPS_API_REMOTECDSACTION_MapXstatusErrorCodes (xstatus);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                   "ProcessUpdateCatalogObject : ", "ret_val [%d]",
                   ret_val));
    return ret_val;
}

static XSTATUS UpdateViewedStatusProperty(_in_ UBYTE *payload,
    _in_ LOCATOR *xtv_event_loc, _in_ XTV_BOOKING_TYPE xtv_booking_type,
    _in_ USHORT property_length)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL is_viewed = XFALSE;
    /* Look up table for the setting up the viewed status for
        various type of bookings.  Series events not supported. */
    XBOOL look_up_table[MAX_XTV_BOOKING_TYPE] = {
        XFALSE, XTRUE, XTRUE, XFALSE, XFALSE, XFALSE, XTRUE, XTRUE, XTRUE, XFALSE,
        XTRUE, XFALSE, XFALSE, XTRUE, XFALSE, XTRUE, XFALSE};

    /* Instance - 1 byte
    viewed Status - 1 byte */
    payload++;
    property_length--;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "UpdateViewedStatusProperty : ", "xtv_booking_type [%d] Property Length [%d]",
             xtv_booking_type, property_length));

    if (property_length >= MIN_VIEWED_PROP_LEN)
    {
            is_viewed = (payload[0] == 1) ? XTRUE : XFALSE;

            xstatus = (XFALSE == look_up_table[xtv_booking_type]) ?
                XSTATUS_CANT_SET_PROP : LPS_API_SetXTVEventViewedStatus(xtv_event_loc, is_viewed);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "UpdateViewedStatusProperty : ", "viewed_status [%d], prog_id [%ld], xstatus [%d]",
             xtv_booking_type, property_length));

    return xstatus;
}

static XSTATUS UpdateFullyViewedStatusProperty(_in_ UBYTE *payload,
    _in_ LOCATOR *xtv_event_loc, _in_ XTV_BOOKING_TYPE xtv_booking_type,
    _in_ USHORT property_length)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL is_fully_viewed = XFALSE;

    /* Look up table for the setting up the fully viewed status for
        various type of bookings.  Series events not supported. */
    XBOOL look_up_table[MAX_XTV_BOOKING_TYPE] = {
        XFALSE, XTRUE, XTRUE, XFALSE, XFALSE, XFALSE, XTRUE, XTRUE, XTRUE, XFALSE,
        XTRUE, XFALSE, XFALSE, XTRUE, XFALSE, XFALSE, XFALSE};

    /* Instance - 1 byte
    fully viewed Status - 1 byte */
    payload++;
    property_length--;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "UpdateFullyViewedStatusProperty : ", "xtv_booking_type [%d] Property Length [%d]",
             xtv_booking_type, property_length));

    if (property_length >= MIN_VIEWED_PROP_LEN)
    {
            is_fully_viewed = (payload[0] == 1) ? XTRUE : XFALSE;

            xstatus = (XFALSE == look_up_table[xtv_booking_type]) ?
                XSTATUS_CANT_SET_PROP :
                LPS_API_SetXTVEventFullyViewedStatus(xtv_event_loc,is_fully_viewed);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "UpdateViewedStatusProperty : ", "fully_viewed_status [%d], xstatus [%d]",
             is_fully_viewed, xstatus));

    return xstatus;
}

static XSTATUS UpdateEventNameProperty (_in_ UBYTE *payload, _in_ LOCATOR *xtv_event_loc,
    _in_ XTV_BOOKING_TYPE xtv_booking_type, _in_ USHORT property_length)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT event_name_length = 0;
    UBYTE event_name[MW_MAX_EVENT_NAME] = {0};
    /* Look up table for the event name update operation for various type of bookings
       Series events not supported. */
    XBOOL look_up_table[MAX_XTV_BOOKING_TYPE] = {
        XFALSE, XFALSE, XTRUE, XFALSE, XFALSE, XFALSE, XFALSE, XFALSE, XFALSE, XFALSE,
        XFALSE, XFALSE, XFALSE, XFALSE, XFALSE, XFALSE, XFALSE};

    /*  This property is not supported now.  If required at a later stage the following
        return statement has to be removed to get it back on the rails */
    return XSTATUS_ERROR;

    /*  Instance - 1 byte
        Event name Length - 2 bytes
        Event name - Length bytes */
    payload++;
    property_length--;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "UpdateEventNameProperty : ", "Property Length [%d]", property_length));

    if (property_length > 2)
    {
        GET_USHORT_FROM_BE_PAYLOAD (event_name_length, payload);
        property_length -= 2;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "UpdateEventNameProperty : ", "Event Length %d", event_name_length));

        if (property_length == event_name_length)
        {
            /* Maximum of MW_MAX_EVENT_NAME characters are stored in the event
               name. For event names less than MW_MAX_EVENT_NAME characters are
               null terminated.
             */
            event_name_length = (event_name_length > MW_MAX_EVENT_NAME) ?
                                MW_MAX_EVENT_NAME : event_name_length;

            memcpy (event_name, payload, event_name_length);

            xstatus = (XFALSE == look_up_table[xtv_booking_type]) ?
                XSTATUS_CANT_SET_PROP :
                LPS_API_SetEventName(xtv_event_loc, event_name);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "UpdateEventNameProperty : ", " Wrong Payload"));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "UpdateEventNameProperty : ", "Corrupted Property Length [%d]",
                 property_length));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "UpdateEventNameProperty : ", "xstatus [%d]", xstatus));

    return xstatus;
}

static XSTATUS UpdateLastPlaybackPosProperty (_in_ UBYTE *payload, _in_ LOCATOR *xtv_event_loc,
    _in_ XTV_BOOKING_TYPE xtv_booking_type, _in_ USHORT property_length)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG playback_position = 0;
    /* Look up table for the setting up the last play back position operation for
        various type of bookings.  Series events not supported. */
    XBOOL look_up_table[MAX_XTV_BOOKING_TYPE] = {
        XFALSE, XTRUE, XTRUE, XFALSE, XFALSE, XFALSE, XTRUE, XTRUE, XTRUE, XFALSE,
        XTRUE, XFALSE, XFALSE, XTRUE, XFALSE, XTRUE, XFALSE};

    /*  Instance - 1 byte
        Playback position - 4 bytes */
    payload++;
    property_length--;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "UpdateLastPlaybackPosProperty : ", "Property Length [%d]",
             property_length));

    if (property_length == MIN_LAST_PB_POS_PROP_LEN)
    {
        GET_ULONG_FROM_BE_PAYLOAD (playback_position, payload);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "UpdateLastPlaybackPosProperty : ", "Playback position in ms [0x%lX]",
                 playback_position));

        xstatus = (XFALSE == look_up_table[xtv_booking_type]) ?
            XSTATUS_CANT_SET_PROP :
            LPS_API_SetXTVLastPlaybackPosition(xtv_event_loc, (XULONG) playback_position);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "UpdateLastPlaybackPosProperty :", " Wrong Payload"));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "UpdateLastPlaybackPosProperty : ", "xstatus [%d]", xstatus));

    return xstatus;
}

static XSTATUS UpdateBookingKeepStatusProperty (_in_ UBYTE *payload, _in_ LOCATOR *xtv_event_loc,
    _in_ XTV_BOOKING_TYPE xtv_booking_type, _in_ USHORT property_length)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_EVENT_DISK_INFO disk_info = {0x00};

    /*  Instance - 1 byte
        Keep Status - 1 byte */
    payload++;
    property_length--;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "UpdateBookingKeepStatusProperty : ", "Property Length [%d]",
             property_length));

    if (property_length == MIN_KEEP_PROP_LEN)
    {
        disk_info.xtv_event_disk_store_type = (XULONG)(*payload);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "UpdateBookingKeepStatusProperty : ", "Booking Keep Property [%lu]",
                 disk_info.xtv_event_disk_store_type));

        xstatus =
            SetXTVEventDiskStorageType(xtv_booking_type, &disk_info, xtv_event_loc);
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "UpdateBookingKeepStatusProperty : ", "Wrong Payload"));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "UpdateBookingKeepStatusProperty :", " xstatus [%d]", xstatus));

    return xstatus;
}

static XSTATUS SetXTVEventDiskStorageType(_in_ XTV_BOOKING_TYPE xtv_booking_type,
    _in_ XTV_EVENT_DISK_INFO *disk_info,_in_ LOCATOR *xtv_event_loc)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    /* Look up table for the lock status update operation for various type of bookings
       Series events not supported.*/
    XBOOL look_up_table[MAX_XTV_BOOKING_TYPE] = {
        XFALSE, XTRUE, XTRUE, XFALSE, XFALSE, XFALSE, XTRUE, XFALSE, XTRUE, XFALSE,
        XTRUE, XFALSE, XFALSE, XTRUE, XFALSE, XFALSE, XFALSE};

    if (XFALSE == look_up_table[xtv_booking_type])
    {
        xstatus = XSTATUS_CANT_SET_PROP;
    }
    else
    {
        xstatus =
            LPS_API_SetXTVEventDiskInfo(xtv_event_loc, disk_info,
                                        XTV_DISK_RECORD_INFO_SET_STORE_TYPE);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "SetXTVEventDiskStorageType : ", "xstatus [%d]", xstatus));

    return xstatus;
}

static XSTATUS UpdateSignupBookingSaveProperty(_in_ UBYTE *payload, _in_ LOCATOR *xtv_event_loc,
    _in_ USHORT property_length)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XSIGNUP_HANDLE collection_signup_handle = {0};
    ULONG disk_store_type = XTV_EVENT_DISK_STORING_TYPE_NONE;
    XTV_COLLECTION_TYPE collection_type = XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE;
    ULONG current_disk_store_type = XTV_EVENT_DISK_STORING_TYPE_NONE;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "UpdateSignupBookingSaveProperty : ", "xtv_prog_id [%d], property_length [%d]",
             xtv_event_loc->loc.xtv_prog_id, property_length));

    /* If this function returs valid sign up handle then it must present in Sign up DB */
    xstatus =
        LPS_API_XSignupGetSignupHandleFromXtvLocator(xtv_event_loc, &collection_type,
                                                     &collection_signup_handle);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "LPS_API_XSignupGetSignupHandleFromXtvLocator : ", "xstatus [%d], "
             "collection_type [%d], signupid[%ld]", xstatus, collection_type,
                collection_signup_handle.id));

    if (collection_type == XTV_COLLECTION_TYPE_SERIES ||
        collection_type == XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE)
    {
        /* Instance - 1 byte */
        payload++;

        /** Retrive the booking save vale from payload
          0 - BOOKING_SAVE_TILL_DISK_FULL (Unlock Signup)
          1 - BOOKING_SAVE_TILL_USER_DELETE (Lock Signup)
        **/
        GET_UBYTE_FROM_PAYLOAD(disk_store_type, payload);
        property_length--;

        xstatus =
            LPS_API_XSignupGetPropNumber(collection_signup_handle.id,
                XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE,
                XTV_PROP_PIN_PROTECTED_MASK, &current_disk_store_type);

        /* Apply the change only if it is different that current value */
        if (disk_store_type != current_disk_store_type)
        {
            xstatus =
                LPS_API_XSignupSetPropNumber(collection_signup_handle.id,
                    collection_type, XTV_PROP_PIN_PROTECTED_MASK, (!disk_store_type));

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "LPS_API_XSignupSetPropNumber : ", "xstatus[%d], disk_store_type[%ld]",
                     xstatus, disk_store_type));
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "UpdateSignupBookingSaveProperty : ", "No Action required"));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
         "UpdateSignupBookingSaveProperty : ", "Collection type not supported for this property"));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "UpdateSignupBookingSaveProperty : ", "xstatus[%d]", xstatus));

    return xstatus;
}

/* Process the payload buffer and validate the userpin */
static UBYTE ValidateSecurityKeyFromPayload(_in_ UBYTE **payload, _out_ USHORT* length)
{
    UBYTE *buff_data = NULL;
    ULONG pin_length = 0;
    UBYTE pin_value[SECURITY_KEY_LENGTH] = {0};
    UBYTE pin_index = 0;
    UBYTE cds_error_code = ACTION_SUCCESS;

    buff_data = *payload;
    /*Retriving n bytes of Security Key length from Payload buffer*/
    GET_ULONG_FROM_BE_PAYLOAD(pin_length, buff_data);
    *length -= SECURITY_KEY_LENGTH;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "ValidateSecurityKeyFromPayload : ", " pin_length[%ld]", pin_length));

    if ((pin_length > 0) && (pin_length <= SECURITY_KEY_LENGTH))
    {
        for (pin_index = 0; pin_index < pin_length;pin_index++)
        {
            /*Retriving bytes of Security Key value from payload buffer*/
            GET_UBYTE_FROM_PAYLOAD(pin_value[pin_index], buff_data);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ValidateSecurityKeyFromPayload :",
                     "pin index[%d]  = [%d]", pin_index, pin_value[pin_index]));
        }
        *length -= pin_length;
        cds_error_code = VerifyPassword(pin_value, pin_length);
         LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                  "ValidateSecurityKeyFromPayload :", "VerifyPassword cds_error_code[%d]", cds_error_code));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "ValidateSecurityKeyFromPayload : ", "invalid pin length"));
    }

    *payload = buff_data;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "ValidateSecurityKeyFromPayload : ", "cds_error_code[%d]", cds_error_code));

    return cds_error_code;
}

/* Verifies given password matches to saved password or not */
static UBYTE VerifyPassword(_in_ UBYTE *password_data, _in_ UBYTE password_length)
{
    GCA_STATUS          gca_status          = GCA_ACTION_FAILED ;
    PINCODEOVERLAY      pincode             = {0}               ;
    UBYTE cds_error_code = ACTION_SUCCESS;

   LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VerifyPassword :",
                "INPUT: Password Data = 0X%X, Password Length = %d", \
                password_data, password_length));

    pincode.pincode_as_ulong = (ULONG)atol((const char *)password_data);
    pincode.pincode_as_ulong = (ULONG)GET_32BIGEND((UBYTE *)pincode.pincode_as_byte_array);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "APICaUserVerifyPassword ", "with params: Password = %d, Length = %d", \
                pincode.pincode_as_byte_array, password_length));
    gca_status = APICaUserVerifyPassword(CA_SUPER_USER_ID,
        pincode.pincode_as_byte_array, password_length);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VerifyPassword :",
        "CA_SUPER_USER_ID: APICaUserVerifyPassword() Return Status = %u", gca_status));

    switch(gca_status)
    {
        case GCA_OK:
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VerifyPassword :", "Case: OK"));
            break;
        case GCA_INVALID_PASSWORD:
            cds_error_code = PIN_VALIDATION_FAILED;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VerifyPassword :","Case: GCA_INVALID_PASSWORD"));
            break;
        default:
            cds_error_code = ACTION_FAILED;
            LPS_ERR((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VerifyPassword",
                " CA_SUPER_USER_ID iNVALID GCA STATUS"));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VerifyPassword :",
        "CA_SUPER_USER_ID: return cds_error_code = %d", cds_error_code));

    return cds_error_code;
}

/*****************************************************************************/
/*                      DEBUG FUNCTIONS                                      */
/*****************************************************************************/
#ifdef PRINT_ACTION_DESC_DBG
static void PrintActionDescriptor(_in_ UBYTE *byte_array, _in_ USHORT desc_len)
{
    USHORT buffer_count = 0;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "Print Action Descriptor info", ""));

    if (NULL != byte_array)
    {
        for (;buffer_count < desc_len; buffer_count++)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "",
                     " 0x%x ", byte_array[buffer_count]));
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                 "", "\n"));
    }
}
#endif /*PRINT_ACTION_DESC_DBG*/


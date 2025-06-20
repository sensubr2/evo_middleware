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
*  Task/Module Name    :  CDS Remote action Handling                          *
*  File Name           :  remotecdsaction.c                                   *
*  Author              :  Franklin Jesudhas                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Handles remote CDS commands from companion device   *
*  Refer doc. NDS_MW_CORE_PVR_PLUGIN_API_Reference_Manual                     *
*******************************************************************************/

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "ca_core.h"
#include "apievent.h"
#include "api_upnp.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_srs.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"
#include "service_common.h"

/* MSP Headers */
#include "mspif.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#endif

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_common.h"
#include "lpsapi_util.h"
#include "lpsapi_remotecdsaction.h"
#include "lpsapi_remotetransformaction.h"
#include "lpsapi_book.h"
#include"remotebookhelper.h"

/* AppEngine */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvsignup.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "applog.h"
#include "remoteaction.h"
#include "remotecdsaction.h"
#include "storage.h"
#include "pinman.h"

#ifdef FEATURE_HEP_BILL_ON_VIEW
#include "billonview.h"
#endif

/*******************************************************************************
*                                     Defines                                  *
*******************************************************************************/


/* Generalizing the debug macro for this file specific debug macro*/
#if (defined _DEBUG  || defined WIN32)
 #define EPGE_DBG(params)  EPGE_REM_CDS_ACT_DBG(params)
#else
 #define EPGE_DBG(params)
#endif

/*******************************************************************************
*                 local structure and enumaration declaration                  *
*******************************************************************************/

#define HEXA_BASE                   (16)
#define MAX_OFFER_ID_LENGTH         (64)
#define MAX_FECM_STRING_LENGTH      (1536)

#define IS_PRICE_VAL(DECIMAL_CHAR, VALUE) \
            ((VALUE >= '0' && VALUE <= '9') || (VALUE == DECIMAL_CHAR))

#define CATALOG_ID_STR_LEN          (9)
#define CATALOG_ID_STR              "CatalogID"

#define INVALID_HANDLE              (0)

typedef struct _PURCHASE_STATUS_SLOT
{
    BOOLEAN             in_use;
    ULONG               handle;
    REMOTE_ACTION_TYPE  action_type;
    LOCATOR             locator;
    BYTE                *fecm_buffer;
} PURCHASE_STATUS_SLOT;

/*******************************************************************************
*                          Local Function Declarations                         *
*******************************************************************************/

static STATUS ProcessCdsRequest (_in_ UBYTE *payload);
static UBYTE ProcessUpdateCatalogObject (_in_ UBYTE *payload, _in_ USHORT length,_in_ BOOLEAN is_pin_available, _out_ STATUS *status);
static UBYTE ProcessUpdateFriendlyName (_in_ UBYTE *payload, _in_ USHORT desc_length);
static UBYTE ProcessValidatePlaybackPin(_in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data);
static UBYTE ProcessGetOfferDetails(_in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data);
static UBYTE ProcessGetDeviceInformation(_in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data, _out_ ULONG *catalog_id);

#ifdef FEATURE_HEP_BILL_ON_VIEW
static STATUS UpdateReportedViewedProperty(_in_ UBYTE *payload, _in_ LOCATOR *xtv_event_loc,
    _in_ XTV_BOOKING_TYPE xtv_booking_type, _in_ USHORT property_length);
#endif

/* Below functions used for Debugging purpose only */
#ifdef PRINT_ACTION_DESC_DBG
static void PrintActionDescriptor(_in_ UBYTE *byte_array, _in_ USHORT desc_len);
#endif /*PRINT_ACTION_DESC_DBG*/
static void ProcessNextRemoteActionSlot(void);

/* The active remote action payload */
static PURCHASE_STATUS_SLOT f_purchase_status_slot[EPGE_MAX_REMOTE_ACTION_PURCHASE_STATUS_SLOT] = {{0}};

/*******************************************************************************
*                          Public Function Definitions                         *
*******************************************************************************/

STATUS REMOTECDSACTION_Handler (_in_ ULONG event, _in_ void *payload)
{
    STATUS status = ERROR;
    PL_CDS_ACTION_REQUEST *cds_payload = (PL_CDS_ACTION_REQUEST *)payload;

    EPGE_ENTRY_DBG(("REMOTECDSACTION_Handler Entry"));

    if (NULL == cds_payload)
    {
        EPGE_ERROR_DBG (("REMOTECDSACTION_Handler: Null payload"));
        return status;
    }


    EPGE_DBG(("REMOTECDSACTION_Handler: Received Event 0x%lX", event));

    switch (event)
    {
        case EV_UMS_CDS_ACTION_REQUEST:
            status = ProcessCdsRequest (cds_payload->desc_buffer);
            break;

        default:
            status = ERROR;
            EPGE_ERROR_DBG(("REMOTECDSACTION_Handler: Unhandled event 0x%lX", event));
            break;
    }

    EPGE_DBG(("REMOTECDSACTION_Handler status 0x%X", status));
    EPGE_EXIT_DBG(("REMOTECDSACTION_Handler Exit"));

    return status;
}

STATUS REMOTECDSACTION_NotifyPVRModeStatus(_in_ UMS_PVR_MODE *ums_pvr_mode)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("REMOTECDSACTION_NotifyPVRModeStatus Entry"));
    EPGE_DBG(("REMOTECDSACTION_NotifyPVRModeStatus: Received ums_pvr_mode %ld", *ums_pvr_mode));

    status = APIUmsCdsUpdatePVRMode(ums_pvr_mode);

    EPGE_DBG(("REMOTECDSACTION_NotifyPVRModeStatus status 0x%X", status));
    EPGE_EXIT_DBG(("REMOTECDSACTION_NotifyPVRModeStatus Exit"));

    return status;
}

STATUS REMOTECDSACTION_UpdateCommandStatus(
                    _in_ REMOTE_ACTION_RESPONSE_EVENT *response_event)
{
    STATUS status = ERROR;
    USHORT price_idx = 0;
    USHORT loop_idx = 0;
    CDS_ACTION_DESCRIPTOR_DATA reply_desc_data = {0};
    CA_PRICE_DISPLAY price_format = {{0}};
    ULONG srs_error_code = 0;

    if (NULL == response_event)
    {
        EPGE_ERROR_DBG(("REMOTECDSACTION_UpdateCommandStatus: Null input"));
        return status;
    }

    EPGE_ENTRY_DBG(("REMOTECDSACTION_UpdateCommandStatus"));
    EPGE_DBG(("REMOTECDSACTION_UpdateCommandStatus: action_type[%d] status[%d] "
        "reason[%d]", response_event->request_event.action_type,
        response_event->status, response_event->reason));

    switch (response_event->request_event.action_type)
    {
        case REMOTE_ACTION_GET_OFFER_DETAILS:
        {
            reply_desc_data.action_id = CDS_ACTION_GET_OFFER_DETAILS;
            reply_desc_data.private_data = response_event->request_event.handle;

            REMOTESRSACTION_MapEPGFailuesToSRSErrors(response_event->reason, &srs_error_code);
            reply_desc_data.action_status = srs_error_code;

            reply_desc_data.entitlement_type = response_event->response_data.purchase_option.entitlement_type;
            reply_desc_data.entitlement_status = response_event->response_data.purchase_option.entitlement_status;

            /**
             * Append ISO4217 currency code. Currently we have taken
             * global currency code.
             * TODO: Project needs to take currency code from currency symbol
             * if required.
             */
            PURCHASE_GetCurrencyCode(reply_desc_data.currency_code);

            APICaUserGetPriceDisplayFormat(&price_format);

            /* Append price value without curreny symbol */
            for (loop_idx = 0; loop_idx < EPGE_MAX_PRICE_STRING_LENGTH; loop_idx ++)
            {
                if (IS_PRICE_VAL(price_format.decimal_char,
                        response_event->response_data.purchase_option.price_array[loop_idx]))
                {
                    reply_desc_data.price_array[price_idx] =
                        response_event->response_data.purchase_option.price_array[loop_idx];
                    price_idx ++;
                }
            }

            memcpy_s((void *)reply_desc_data.problem,
                    CA_MAX_NUM_PROBLEM_BYTES,
                    (const void *)response_event->response_data.purchase_option.problem,
                    CA_MAX_NUM_PROBLEM_BYTES);

            reply_desc_data.user_problem = USER_PROBLEM_MASK_NONE;

            /* Set the user_problem when VOD pin setting is enabled */
            if (TRUE == PINMAN_GetVODPinEnabledStatus())
            {
                reply_desc_data.user_problem = USER_PROBLEM_MASK_VOD_PIN_ENABLED;
            }

            /*
             * Set the pin_required when VOD pin setting is enabled or any of
             * the purchase problem present which requires PIN.
             */
            if ((TRUE == PINMAN_GetVODPinEnabledStatus()) ||
                (reply_desc_data.problem[0] & CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK) ||
                (reply_desc_data.problem[0] & CA_PROBLEM_CUM_SPEND_LIMIT_EXCEED_MASK) ||
                (reply_desc_data.problem[0] & CA_PROBLEM_IND_SPEND_LIMIT_EXCEED_MASK))
            {
                reply_desc_data.pin_required = TRUE;
            }

            EPGE_DBG(("REMOTECDSACTION_UpdateCommandStatus: action_id[%d] "
                "private_data[%d] action_status[%d] entitlement_status[%d] "
                "price_array[%s] problem[%d] pin_required[%d] user_problem[%d]",
                reply_desc_data.action_id, reply_desc_data.private_data,
                reply_desc_data.action_status, reply_desc_data.entitlement_status,
                reply_desc_data.price_array, reply_desc_data.problem[0],
                reply_desc_data.pin_required, reply_desc_data.user_problem));

            status = OK;
        }
            break;

        case REMOTE_ACTION_GET_DEVICE_INFORMATION:
        {
            reply_desc_data.action_id = CDS_ACTION_GET_DEVICE_INFORMATION;
            reply_desc_data.private_data = response_event->request_event.handle;

            REMOTESRSACTION_MapEPGFailuesToSRSErrors(response_event->reason, &srs_error_code);
            reply_desc_data.action_status = srs_error_code;

            reply_desc_data.extra_info = response_event->response_data.device_info.dev_info_value;

            status = OK;
        }
            break;

        default:
        {
            EPGE_DBG(("REMOTECDSACTION_UpdateCommandStatus: Not handled action[%d]",
                response_event->request_event.action_type));
        }
            break;
    }

    if (OK == status)
    {
        status = LPS_API_REMOTECDSACTION_ConstructAndNotifyActionReply(&reply_desc_data);
        EPGE_DBG(("REMOTECDSACTION_UpdateCommandStatus: status 0x%X", status));
    }

    EPGE_EXIT_DBG(("REMOTECDSACTION_UpdateCommandStatus"));
    return status;
}

/*******************************************************************************
*                          Local Function Definitions                          *
*******************************************************************************/

static STATUS ProcessCdsRequest (_in_ UBYTE *payload_ptr)
{
    STATUS status = ERROR;
    CDS_ACTION_DESCRIPTOR_DATA action_desc = {0};
    UBYTE ret_val = ACTION_FAILED;
    UBYTE *payload = payload_ptr;
    USHORT desc_length = 0;

    if (NULL == payload)
    {
        EPGE_ERROR_DBG (("ProcessCdsRequest: NULL payload descriptor"));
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

    EPGE_DBG(("ProcessCdsRequest: Action id 0x%X Length %d", action_desc.action_id, desc_length));

    if (desc_length < MIN_CDS_LEN)
    {
        EPGE_ERROR_DBG (("ProcessCdsRequest: Corruped Payload"));
    }
    else
    {
        /* The Request has unique private data handle which will be returned
        when replying the action status*/
        GET_ULONG_FROM_BE_PAYLOAD(action_desc.private_data, payload);
        desc_length -= PRIV_DATA_FIELD_SIZE;

        switch (action_desc.action_id)
        {
#ifndef FEATURE_UNIFIED_PLANNER_SUPPORT
            case CDS_ACTION_DESTROY_CATALOG_OBJECT:
            case CDS_ACTION_SK_DESTROY_CATALOG_OBJECT:
            ret_val = LPS_API_REMOTECDSACTION_ProcessDestroyObject(action_desc.action_id,
                payload, desc_length);
                break;
#endif
            case CDS_ACTION_SK_UPDATE_CATALOG_OBJECT:
                /* Action ID associated with security key(PIN)for update Object*/
                ret_val = ProcessUpdateCatalogObject (payload, desc_length, TRUE, &status);
                break;

            case CDS_ACTION_UPDATE_CATALOG_OBJECT:
                /* Action ID for update Object*/
                ret_val = ProcessUpdateCatalogObject (payload, desc_length, FALSE, &status);
                break;

/* If PPM is enabled, transfer is handled through PPM */
#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
            case CDS_ACTION_TFM_TRANSCODE_OBJECT:
            case CDS_ACTION_TFM_CANCEL_TRANSCODE_OBJECT:
            case CDS_ACTION_DELETE_RESOURCE:
            case CDS_ACTION_TFM_GET_TRANSCODE_POSITION:
            case CDS_ACTION_TFM_SET_TRANSCODE_POSITION:
                ret_val = LPS_API_REMOTECDSACTION_ProcessTranscodeActions(payload, desc_length, &action_desc);
                break;
#endif

            case CDS_ACTION_UPDATE_FRIENDLY_NAME:
                ret_val = ProcessUpdateFriendlyName(payload, desc_length);
                break;

           case CDS_ACTION_SET_PLAYBACK_PIN:
                ret_val = ProcessValidatePlaybackPin(payload, desc_length,action_desc.private_data);
                break;

            case CDS_ACTION_GET_OFFER_DETAILS:
                ret_val = ProcessGetOfferDetails(payload, desc_length, action_desc.private_data);
                break;

            case CDS_ACTION_GET_DEVICE_INFORMATION:
                ret_val = ProcessGetDeviceInformation(payload, desc_length, action_desc.private_data, &(action_desc.extra_info));
                break;

            default:
                ret_val = ACTION_FAILED;
/* As some of CDS actions handled in PPM, the freeing up of payload buffer need not be
 * done from AppEngine, so that the status assigned as NOT HANDLED */
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
                status = STATUS_NOT_HANDLED;
#endif
                break;

        }/* End switch*/
    }

/* As some of CDS actions handled in PPM, the freeing up of payload buffer need not be
 * done from AppEngine, so that the status assigned as NOT HANDLED */
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
    if (STATUS_NOT_HANDLED != status)
#endif
    {
        status = APIUpnpFreePayloadBuffer (payload_ptr);
        EPGE_DBG(("APIUpnpFreePayloadBuffer status 0x%X", status));

        /* Action status will not be notified,as the request is in progress,
        it will be notified once the request is processed completely*/
        if (REQUEST_IN_PROGRESS != ret_val)
        {
            action_desc.action_status = ret_val;
            status |= LPS_API_REMOTECDSACTION_ConstructAndNotifyActionReply(&action_desc);
        }
    }

    status = (ret_val == ACTION_SUCCESS) ? OK : ERROR;
    EPGE_DBG(("ProcessCdsRequest status 0x%X", status));

    return status;
}

/*Same API is duplicated in lps_remotecdsaction.c,any code change here needs
  to be updated in lps_remotecdsaction.c as well. This is not moved to LPS,
  because FEATURE_HEP_BILL_ON_VIEW is handled in appengine */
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

    EPGE_DBG(("ProcessUpdateCatalogObject: Length %d", length));

    if ( ((is_pin_available == FALSE) && (length >= MIN_UPDATE_OBJ_LEN)) ||
         ((is_pin_available == TRUE) && (length >= MIN_UPDATE_SK_OBJ_LEN)) )
    {
        ret_val = ACTION_SUCCESS;

        /*  Program Id - 4 bytes */
        GET_ULONG_FROM_BE_PAYLOAD (prog_id, payload);
        length -= PROG_ID_FIELD_SIZE;

        EPGE_DBG(("ProcessUpdateCatalogObject: Program Id 0x%lX", prog_id));

        xtv_event_loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_event_loc.loc.xtv_prog_id = prog_id;

        xstatus = ENGAPIXtvEimGetXTVEventBookingType (&xtv_event_loc, &xtv_booking_type);
        xstatus = xtv_booking_type < MAX_XTV_BOOKING_TYPE ? xstatus : XSTATUS_ERROR;

        /* Check the SecurityKey is available in the payload
        then validate the user pin value otherwise not */
        if (TRUE == is_pin_available)
        {
            ret_val = LPS_API_REMOTECDSACTION_ValidateSecurityKeyFromPayload(
                &payload, &length);
            EPGE_DBG(("ProcessUpdateCatalogObject: ValidateSecurityKeyFromPayload return status [%d],[%d]",
                xstatus,length));
        }

        if (ACTION_SUCCESS == ret_val)
        {
            GET_UBYTE_FROM_PAYLOAD(num_properties, payload);
            length--;

            EPGE_DBG(("ProcessUpdateCatalogObject: Num of Properties  [%d], Length %d",
                num_properties, length));

            /* Terminate the loop while setting up a property fails. */
            for (property_count = 0; (property_count < num_properties) && (xstatus == XSTATUS_OK);
                property_count++)
            {
                EPGE_DBG(("ProcessUpdateCatalogObject: Remaining Length %d", length));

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

                EPGE_DBG(("ProcessUpdateCatalogObject: Payload Length %d Property id"
                    " 0x%X Property Length %d", length, property_id, property_length));

                if (length < property_length)
                {
                    EPGE_DBG(("ProcessUpdateCatalogObject: Corrupted Payload"));
                    xstatus = XSTATUS_ERROR;
                    break;
                }

                switch (property_id)
                {
#ifndef FEATURE_UNIFIED_PLANNER_SUPPORT
                    case CDS_UPDATE_PROP_EVENT_NAME:
                    case CDS_UPDATE_PROP_BOOKING_TYPE:
                    case CDS_UPDATE_PROP_LAST_PLAYBACK_POSITION:
                    case CDS_UPDATE_PROP_PLAYBACK_STATUS:
                    case CDS_UPDATE_PROP_BOOKING_KEEP_STATUS:
                    case CDS_UPDATE_PROP_FULLY_VIEWED_STATUS:
                    case CDS_UPDATE_PROP_VIEWED_STATUS:
                    case CDS_UPDATE_PROP_SIGNUP_BOOKING_SAVE:
                    /* (payload - (2 * sizeof(USHORT)) is done because we have extracted
                property id and property length earlier, same is required in LPS */
                    xstatus = LPS_API_REMOTECDSACTION_UpdateProperties((payload - (2 * sizeof(USHORT))),
                        &xtv_event_loc, xtv_booking_type);
                        break;
#endif
#ifdef FEATURE_HEP_BILL_ON_VIEW
                case CDS_UPDATE_PROP_VIEWED_REPORTED:
                    xstatus =  UpdateReportedViewedProperty(payload, &xtv_event_loc,
                        xtv_booking_type, property_length);
                    break;
#endif
                    default:
                        xstatus = XSTATUS_ERROR;
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
                        *status = STATUS_NOT_HANDLED;
#endif
                        break;
                }/* End of switch*/

                length -= property_length;
                payload += property_length;
            }/* End of for loop*/
        }

        if (ACTION_SUCCESS == ret_val)
        {
            ret_val = LPS_API_REMOTECDSACTION_MapXstatusErrorCodes (xstatus);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessUpdateCatalogObject: Corrupted Length %d ", length));
    }

    EPGE_DBG(("ProcessUpdateCatalogObject ret_val %d", ret_val));

    return ret_val;
}

static UBYTE ProcessUpdateFriendlyName (_in_ UBYTE *payload, _in_ USHORT desc_length)
{
    UBYTE                           ret_val = ACTION_FAILED;
    STORAGE_UPNP_DEVICE_SETTINGS    upnp_settings = {0};
    USHORT                          friendly_name_len = 0;
    USHORT                          friendly_name_index = 0;

    if ((NULL == payload) || (0 == desc_length))
    {
        EPGE_ERROR_DBG(("ProcessUpdateFriendlyName: Null payload"));
        return ret_val;
    }

    /*Retriving n bytes of devicetype length from Payload buffer*/
    GET_USHORT_FROM_BE_PAYLOAD(friendly_name_len, payload);
    if (friendly_name_len == 0)
    {
        EPGE_ERROR_DBG(("ProcessUpdateFriendlyName: friendly name length is zero"));
        return ret_val;
    }

    if (ENGAPIStorageGetUpnpDeviceSettings(&upnp_settings) == OK)
    {
        upnp_settings.commit_mask = (COMMIT_FRIENDLY_NAME | COMMIT_ENABLED_SERVICES);

        if (friendly_name_len >= EPGE_NV_MAX_FRIENDLY_NAME_SIZE)
        {
            friendly_name_len = (EPGE_NV_MAX_FRIENDLY_NAME_SIZE - 1);
        }

        for (friendly_name_index = 0;
             friendly_name_index < friendly_name_len;
             friendly_name_index++)
        {
            /* Retriving bytes of dev type from payload buffer */
            GET_UBYTE_FROM_PAYLOAD(upnp_settings.friendly_name[friendly_name_index], payload);
        }
        upnp_settings.friendly_name[friendly_name_index] = '\0';

        EPGE_DBG(("ProcessUpdateFriendlyName: friendly_name in DVB: %s",
                    upnp_settings.friendly_name));

        if (OK == ENGAPIStorageSetUpnpDeviceSettings(&upnp_settings))
        {
            ret_val = ACTION_SUCCESS;
        }
    }

    EPGE_DBG(("ProcessUpdateFriendlyName: ret_val[%d]", ret_val));
    return ret_val;
}

static UBYTE ProcessValidatePlaybackPin(_in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data)
{
    UBYTE ret_val = ACTION_FAILED;
    USHORT playback_pin_index = 0;
    UBYTE playback_pin_lenth = 0;
    UBYTE playback_pin[REMOTE_ACTION_PIN_MAX_LENGTH] = {0};
    REMOTE_ACTION_PAYLOAD action_payload = {0};
    STATUS status = ERROR;

    if ((NULL == payload) || (0 == desc_length))
    {
        EPGE_ERROR_DBG(("ProcessValidatePlaybackPin: Null payload"));
        return ret_val;
    }

    GET_UBYTE_FROM_PAYLOAD(playback_pin_lenth, payload);
    if (playback_pin_lenth != 0 && playback_pin_lenth == REMOTE_ACTION_PIN_MAX_LENGTH)
    {
        for (playback_pin_index = 0;
             playback_pin_index < playback_pin_lenth;
             playback_pin_index++)
        {
            /* Retriving bytes of playback pin from payload buffer */
            GET_UBYTE_FROM_PAYLOAD(playback_pin[playback_pin_index], payload);
        }
        EPGE_DBG(("ProcessValidatePlaybackPin: received pin:[%02x %02x %02x %02x]",
                  playback_pin[0], playback_pin[1], playback_pin[2], playback_pin[3]));

        status = REMOTEACTION_DecryptPIN(playback_pin, action_payload.data.pin);

        if (status == OK)
        {
            EPGE_DBG(("ProcessValidatePlaybackPin: decoded pin:[%02x %02x %02x %02x]",
                    action_payload.data.pin[0], action_payload.data.pin[1],
                    action_payload.data.pin[2], action_payload.data.pin[3]));

            action_payload.action_type = REMOTE_ACTION_SET_PLAYBACK_PIN;
            action_payload.handle = private_data;
            action_payload.source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;

            status = REMOTEACTION_NotifyRemoteAction(&action_payload);
            if (OK == status)
            {
                ret_val = ACTION_SUCCESS;
            }
        }
    }

    EPGE_DBG(("ProcessValidatePlaybackPin: ret_val[%d]", ret_val));
    return ret_val;
}

static STATUS GetFreePurchaseStatusSlot(_in_ ULONG  handle, _out_ UBYTE *slot_index)
{
    STATUS status = ERROR;
    UBYTE loop_index = 0;

    for (; loop_index < EPGE_MAX_REMOTE_ACTION_PURCHASE_STATUS_SLOT; loop_index ++)
    {
        if (INVALID_HANDLE == f_purchase_status_slot[loop_index].handle)
        {
            *slot_index = loop_index;
            status = OK;
            break;
        }
    }
    return status;
}

static STATUS UpdatePurchaseStatusSlot(_in_ UBYTE               slot_index,
                                       _in_ ULONG               handle,
                                       _in_ REMOTE_ACTION_TYPE  action_type,
                                       _in_ LOCATOR             *locator,
                                       _in_ BYTE                *fecm_buffer)
{
    STATUS status = ERROR;

    if (slot_index < EPGE_MAX_REMOTE_ACTION_PURCHASE_STATUS_SLOT)
    {
        f_purchase_status_slot[slot_index].handle = handle;
        f_purchase_status_slot[slot_index].action_type = action_type;
        f_purchase_status_slot[slot_index].locator = *locator;
        f_purchase_status_slot[slot_index].fecm_buffer = fecm_buffer;

        EPGE_DBG(("UpdatePurchaseStatusSlot: slot_index[%d] handle[%d] fecm_buffer[%x]",
            slot_index, handle, f_purchase_status_slot[slot_index].fecm_buffer));
        status = OK;
    }
    return status;
}

static STATUS GetNextPurchaseStatusSlot(_out_ ULONG               *handle,
                                        _out_ REMOTE_ACTION_TYPE  *action_type,
                                        _out_ LOCATOR             *locator,
                                        _out_ BYTE                **fecm_buffer)
{
    STATUS status = ERROR;
    UBYTE slot_index = 0;

    for (; slot_index < EPGE_MAX_REMOTE_ACTION_PURCHASE_STATUS_SLOT; slot_index ++)
    {
        if (f_purchase_status_slot[slot_index].handle != INVALID_HANDLE)
        {
            EPGE_DBG(("GetNextPurchaseStatusSlot: slot_index[%d]", slot_index));

            *handle = f_purchase_status_slot[slot_index].handle;
            *action_type = f_purchase_status_slot[slot_index].action_type;
            *locator = f_purchase_status_slot[slot_index].locator;
            *fecm_buffer = f_purchase_status_slot[slot_index].fecm_buffer;
            status = OK;
            break;
        }
    }
    return status;
}

static BOOLEAN IsPurchaseStatusSlotInUse(void)
{
    BOOLEAN in_use = FALSE;
    UBYTE slot_index = 0;

    for (; slot_index < EPGE_MAX_REMOTE_ACTION_PURCHASE_STATUS_SLOT; slot_index ++)
    {
        if (TRUE == f_purchase_status_slot[slot_index].in_use)
        {
            in_use = TRUE;
            break;
        }
    }
    return in_use;
}

static STATUS SetPurchaseStatusSlotInUse(_in_ ULONG handle)
{
    STATUS status = ERROR;
    UBYTE slot_index = 0;

    for (; slot_index < EPGE_MAX_REMOTE_ACTION_PURCHASE_STATUS_SLOT; slot_index ++)
    {
        if (f_purchase_status_slot[slot_index].handle == handle)
        {
            f_purchase_status_slot[slot_index].in_use = TRUE;
            status = OK;
            break;
        }
    }
    return status;
}

static STATUS IsPurchaseStatusSlotValid(_in_ ULONG handle)
{
    STATUS status = ERROR;
    UBYTE slot_index = 0;

    for (; slot_index < EPGE_MAX_REMOTE_ACTION_PURCHASE_STATUS_SLOT; slot_index ++)
    {
        if (f_purchase_status_slot[slot_index].handle == handle)
        {
            status = OK;
            break;
        }
    }
    return status;
}

static void ResetPurchaseStatusSlot(_in_ ULONG handle)
{
    UBYTE slot_index = 0;
    UBYTE num_slots = 0;

    if (f_purchase_status_slot[0].handle == handle)
    {
        /* Find the number of slots to push up */
        for (slot_index = 1; slot_index < EPGE_MAX_REMOTE_ACTION_PURCHASE_STATUS_SLOT; slot_index ++)
        {
            if (f_purchase_status_slot[slot_index].handle != INVALID_HANDLE)
            {
                num_slots ++;
            }
        }

        if (num_slots > 0)
        {
            memmove_s(&f_purchase_status_slot[0],
                    (sizeof(PURCHASE_STATUS_SLOT) * num_slots),
                    &f_purchase_status_slot[1],
                    (sizeof(PURCHASE_STATUS_SLOT) * num_slots));
        }
        memzero_s(&f_purchase_status_slot[num_slots],
                sizeof(PURCHASE_STATUS_SLOT));
    }
}

static void SendRemoteActionResponse(_in_ ULONG    tag,
                                     _in_ LOCATOR  *locator,
                                     _in_ USHORT   purchase_status)
{
    STATUS                          status      = ERROR;
    PURCHASE_OPTION_FILTER          filter      = {0};
    PURCHASE_OPTION_LIST            option_list = {0};
    PURCHASE_OPTION                 purchase_option = {0};
    REMOTE_ACTION_RESPONSE_EVENT    *response_event = NULL;

    response_event = (REMOTE_ACTION_RESPONSE_EVENT *)APIMalloc(sizeof(REMOTE_ACTION_RESPONSE_EVENT));
    if (NULL != response_event)
    {
        memzero_s(response_event, sizeof(REMOTE_ACTION_RESPONSE_EVENT));

        response_event->status = REMOTE_ACTION_STATUS_FAILURE;
        response_event->reason = (purchase_status == PURCHASE_STATUS_NONE) ?
                                    INVALID_INPUT_VALUE : FAILURE_NONE;
        response_event->request_event.handle = tag;
        response_event->request_event.action_type = REMOTE_ACTION_GET_OFFER_DETAILS;
        response_event->locator = *locator;

        if (PURCHASE_STATUS_PURCHASABLE == purchase_status)
        {
            filter.type = OPTION_TYPE_ALL;
            filter.best_option = TRUE;
            status = ENGAPIPurchaseGetPurchaseOptionList(locator, &filter, &option_list);
            EPGE_DBG(("SendRemoteActionResponse: ENGAPIPurchaseGetPurchaseOptionList. Status = %d, NumOfOptions = %d", \
                status, option_list.size));
            if (OK == status)
            {
                purchase_option.event_locator = *locator;
                purchase_option.index  = option_list.index_list[0];
                status = ENGAPIPurchaseGetPurchaseOption(&purchase_option);
                EPGE_DBG(("SendRemoteActionResponse: ENGAPIPurchaseGetPurchaseOption. Status = %d, OptionIndex = %d", \
                    status, purchase_option.index));
            }

            if (OK == status)
            {
                response_event->status = REMOTE_ACTION_STATUS_SUCCESS;

                response_event->response_data.purchase_option.entitlement_type =
                                    purchase_option.entitlement_type;
                response_event->response_data.purchase_option.entitlement_status =
                                    purchase_option.entitlement_status;

                APIStrnCpy(
                        response_event->response_data.purchase_option.price_array,
                        purchase_option.price_array,
                        EPGE_MAX_PRICE_STRING_LENGTH);

#ifdef SAFEC_LIB_SUPPORT
                memcpy_s((void *)response_event->response_data.purchase_option.problem,
                    CA_MAX_NUM_PROBLEM_BYTES,
                    (const void *)purchase_option.extra_info.problem,
                    CA_MAX_NUM_PROBLEM_BYTES);
#else /* ! SAFEC_LIB_SUPPORT */
                memcpy((void *)response_event->response_data.purchase_option.problem,
                       (const void *)purchase_option.extra_info.problem,
                        CA_MAX_NUM_PROBLEM_BYTES);
#endif /* SAFEC_LIB_SUPPORT */

                EPGE_DBG(("SendRemoteActionResponse: entitlement_type[%d] entitlement_status[%d] price_array[%s]",
                    purchase_option.entitlement_type, purchase_option.entitlement_status,
                    purchase_option.price_array));
            }
        }

        status = REMOTECDSACTION_UpdateCommandStatus(response_event);
        EPGE_DBG(("SendRemoteActionResponse: REMOTECDSACTION_UpdateCommandStatus: status[%d]", status));

        APIFree(response_event);
    }
    /* Reset the slot used */
    ResetPurchaseStatusSlot(tag);
}

static void PurchaseStatusChangeCb(_in_ ULONG    tag,
                                   _in_ LOCATOR  *locator,
                                   _in_ USHORT   purchase_status)
{
    EPGE_DBG(("PurchaseStatusChangeCb: tag[%d] purchase_status[%d]",
            tag, purchase_status));

    if (OK != IsPurchaseStatusSlotValid(tag))
    {
        EPGE_DBG(("PurchaseStatusChangeCb: Ignoring"));
        return;
    }

    SendRemoteActionResponse(tag, locator, purchase_status);

    (void)ENGAPIVideoguardCancelFutureEventEnquiryFECM(locator);

    ProcessNextRemoteActionSlot();
}

static void ProcessNextRemoteActionSlot(void)
{
    STATUS status = ERROR;
    PURCHASE_STATUS_CB_INFO cb_info = {0};
    REMOTE_ACTION_TYPE action_type = 0;
    LOCATOR locator = {0};
    BYTE *fecm_buffer = NULL;
    ULONG handle = INVALID_HANDLE;

    if (FALSE == IsPurchaseStatusSlotInUse())
    {
        if (OK == GetNextPurchaseStatusSlot(&handle, &action_type, &locator, &fecm_buffer))
        {
            EPGE_DBG(("ProcessNextRemoteActionSlot: "
                "GetNextPurchaseStatusSlot: handle[%d] fecm_buffer[%x]", handle, fecm_buffer));

            cb_info.tag = handle;
            cb_info.callback = PurchaseStatusChangeCb;

            SetPurchaseStatusSlotInUse(handle);

            status = VIDEOGUARD_FutureEventEnquiryWithCb(
                            &locator,
                            fecm_buffer,
                            &cb_info);
            EPGE_DBG(("ProcessNextRemoteActionSlot: "
                "VIDEOGUARD_FutureEventEnquiryWithCb: status[%d]", status));

            APIFree(fecm_buffer);

            if (OK != status)
            {
                EPGE_ERROR_DBG(("ProcessNextRemoteActionSlot: Failed to do FECM query"));
                SendRemoteActionResponse(handle, &locator, PURCHASE_STATUS_NONE);

                ProcessNextRemoteActionSlot();
            }
        }
        else
        {
            EPGE_DBG(("ProcessNextRemoteActionSlot: No Slot present in queue"));
        }
    }
    else
    {
        EPGE_DBG(("ProcessNextRemoteActionSlot: Slot already in use: so added in queue"));
    }
}

static UBYTE ProcessGetOfferDetails(_in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data)
{
    UBYTE ret_val = ACTION_FAILED;
    STATUS status = ERROR;
    LOCATOR locator = {0};
    ULONG offer_id = 0;
    USHORT content_id_length = 0;
    USHORT offer_id_length = 0;
    USHORT offer_id_index = 0;
    UBYTE offer_id_str[MAX_OFFER_ID_LENGTH + 1] = {0};
    UBYTE *content_id = NULL;
    USHORT fecm_length = 0;
    USHORT fecm_buffer_length = 0;
    UBYTE *fecm_string = NULL;
    BYTE *fecm_buffer = NULL;
    UBYTE slot_index = 0;

    EPGE_DBG(("ProcessGetOfferDetails: desc_length[%d]", desc_length));

    /* "GetOfferDetails desc. - Syntax"
     * Action ID              - [2 Bytes ]
     * desc_length          - [2 Bytes]
     * private_data         - [4 Bytes]
     * offer_id_length      - [2 Bytes]
     * offer_id             - [1 Byte * offer_id_length]
     * content_id_length    - [2 Bytes]
     * content_id           - [1 Byte * content_id_length]
     * fecm_length          - [2 Bytes]
     * fecm                 - [1 Byte * fecm_length]
     */

    if ((NULL == payload) || (0 == desc_length))
    {
        EPGE_ERROR_DBG(("ProcessGetOfferDetails: Null payload"));
        return ret_val;
    }

    if (OK != GetFreePurchaseStatusSlot(private_data, &slot_index))
    {
        EPGE_ERROR_DBG(("ProcessGetOfferDetails: SRS_ERR_CODE_SYSTEM_BUSY"));
        return SRS_ERR_CODE_SYSTEM_BUSY;
    }

    /* Retriving offer_id_length from Payload buffer*/
    GET_USHORT_FROM_BE_PAYLOAD(offer_id_length, payload);
    if ((0 == offer_id_length) || (offer_id_length > MAX_OFFER_ID_LENGTH))
    {
        EPGE_ERROR_DBG(("ProcessGetOfferDetails: offer_id_length length is zero"));
        return ret_val;
    }

    for (offer_id_index = 0; offer_id_index < offer_id_length; offer_id_index++)
    {
        /* Retriving bytes of dev type from payload buffer */
        GET_UBYTE_FROM_PAYLOAD(offer_id_str[offer_id_index], payload);
    }

    ENGAPIAppbaseAtoi(offer_id_str, &offer_id);

    /* Retriving content_id_length from Payload buffer*/
    GET_USHORT_FROM_BE_PAYLOAD(content_id_length, payload);
    if ((0 == content_id_length) || (content_id_length > MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
    {
        EPGE_ERROR_DBG(("ProcessGetOfferDetails: content_id_length length is zero"));
        return ret_val;
    }

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
    /* get content_identifier */
    content_id = (UBYTE*)APIMalloc(sizeof(UBYTE) * (content_id_length + 1));
    if (NULL != content_id)
    {
        memcpy_s((void *)content_id,
            content_id_length, (const void *)payload, content_id_length);
        content_id[content_id_length] = '\0';

        APPBASE_GetLocatorFromCU(content_id, &locator);

        EPGE_DBG(("ProcessGetOfferDetails: content_identifier[%s]",
            locator.content_identifier));

        APIFree(content_id);

        payload += content_id_length;
    }
#else
    EPGE_ERROR_DBG(("ProcessGetOfferDetails: FEATURE_UNIFIED_CONTENT_IDENTIFIER not defined"));
    return ret_val;
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */

    /* Retriving fecm_length from Payload buffer*/
    GET_USHORT_FROM_BE_PAYLOAD(fecm_length, payload);
    EPGE_DBG(("ProcessGetOfferDetails: fecm_length[%d]", fecm_length));
    if ((0 != fecm_length) && (fecm_length <= MAX_FECM_STRING_LENGTH))
    {
        fecm_string = (UBYTE *)APIMalloc(sizeof(UBYTE) * fecm_length);
        if (NULL != fecm_string)
        {
            memzero_s(fecm_string, (sizeof(UBYTE) * fecm_length));
            for (offer_id_index = 0; offer_id_index < fecm_length; offer_id_index++)
            {
                GET_UBYTE_FROM_PAYLOAD(fecm_string[offer_id_index], payload);
            }

            fecm_buffer = (BYTE *)APIMalloc(sizeof(BYTE) * CASM_MAX_PURCHASE_BUNDLE_SIZE);
            if (NULL != fecm_buffer)
            {
                memzero_s(fecm_buffer, (sizeof(BYTE) * CASM_MAX_PURCHASE_BUNDLE_SIZE));

                APPBASE_Base64Decode(fecm_string,
                            fecm_length, fecm_buffer, &fecm_buffer_length);
                EPGE_DBG(("ProcessGetOfferDetails: fecm_buffer_length[%d]", fecm_buffer_length));

                /* Append private data in the content identifier to differentiate from EPG locator */
                snprintf(&locator.content_identifier[content_id_length],
                        (EPGE_MAX_LOCATOR_URI_LENGTH - content_id_length),
                        "/%u",
                        private_data);

                status = UpdatePurchaseStatusSlot(slot_index, private_data,
                            REMOTE_ACTION_GET_OFFER_DETAILS, &locator, fecm_buffer);
                EPGE_DBG(("ProcessGetOfferDetails: UpdatePurchaseStatusSlot: "
                            "status[%d] slot_index[%d] cid[%s]", status, slot_index,
                            locator.content_identifier));

                ProcessNextRemoteActionSlot();
            }
            APIFree(fecm_string);
        }
    }

    if (OK == status)
    {
        ret_val = REQUEST_IN_PROGRESS; /* Response will be sent in PurchaseStatusChangeCb */
    }
    EPGE_DBG(("ProcessGetOfferDetails: ret_val[%d]", ret_val));
    return ret_val;
}

static UBYTE ProcessGetDeviceInformation(_in_ UBYTE *payload, _in_ USHORT desc_length, _in_ ULONG private_data, _out_ ULONG *catalog_id)
{
    UBYTE ret_val = ACTION_FAILED;
    STATUS status = ERROR;
    UBYTE *dev_type = NULL;
    ULONG difference = 0;
    USHORT dev_type_length = 0;

    /* "GetDeviceInformation desc. - Syntax"
     * Action ID              - [2 Bytes ]
     * desc_length          - [2 Bytes]
     * private_data         - [4 Bytes]
     * dev_type_length      - [2 Bytes]
     * dev_type             - [1 Byte * dev_type_length]
     */

    if ((NULL == payload) || (0 == desc_length))
    {
        EPGE_ERROR_DBG(("ProcessGetDeviceInformation: Null payload"));
        return ret_val;
    }

    /* Retriving dev_type_length from Payload buffer*/
    GET_USHORT_FROM_BE_PAYLOAD(dev_type_length, payload);
    if (0 == dev_type_length)
    {
        EPGE_ERROR_DBG(("ProcessGetDeviceInformation: dev_type length is zero"));
        return ret_val;
    }

    /* get device type */
    /* need to free memory allocated here */
    dev_type = (UBYTE *)APIMalloc(sizeof(UBYTE) * (dev_type_length + 1));
    if (dev_type != NULL)
    {
        memzero_s(dev_type, (sizeof(UBYTE) * (dev_type_length + 1)));
        APIStrnCpy(dev_type, payload, dev_type_length + 1);

        if((EOK == strncmp_s(CATALOG_ID_STR, CATALOG_ID_STR_LEN, (char *)dev_type,
                dev_type_length, (int *)&difference)) && (difference == 0))
        {
            status = VIDEOGUARD_GetCatalogId(catalog_id);
            if((status == OK) && (0 != (*catalog_id)))
            {
                ret_val = ACTION_SUCCESS;
            }
            else
            {
                ret_val = SRS_ERR_CODE_CA_ERROR;
            }
        }
        else
        {
            EPGE_DBG(("ProcessGetDeviceInformation: Unknown device_info_type[%s] received", dev_type));
        }
        APIFree(dev_type);
    }
    EPGE_DBG(("ProcessGetDeviceInformation: ret_val[%d] catalog_id[%x]", ret_val, *catalog_id));
    return ret_val;
}

#ifdef FEATURE_HEP_BILL_ON_VIEW
/* Updating the viewed reported property is an asynchronous process which involves sending the
    view report to the head end & then updating the catalog.
    For this reason, once the view report request is sent, we will return ACTION_SUCCESS to the
    client. The catalog will be updated asynchronously, through a CASM event for view report.
*/
static XSTATUS UpdateReportedViewedProperty(_in_ UBYTE *payload, _in_ LOCATOR *xtv_event_loc,
    _in_ XTV_BOOKING_TYPE xtv_booking_type, _in_ USHORT property_length)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_EVENT_REPORTED_VIEWED_INFO view_report = {0};
    USHORT view_report_length = 0;
    /* Look up table for the lock status update operation for various type of bookings
       Series events not supported.*/
    XBOOL look_up_table[MAX_XTV_BOOKING_TYPE] = {
        XFALSE, XTRUE, XTRUE, XFALSE, XFALSE, XFALSE, XFALSE, XFALSE, XTRUE, XFALSE,
        XTRUE, XFALSE, XFALSE, XTRUE, XFALSE};

    /*  Instance - 1 byte */
    payload++;
    property_length--;
    EPGE_DBG(("UpdateReportedViewedProperty: Property Length = %d", property_length));

    if (property_length > 2)
    {
        /* First 2 bytes for the length of the property.*/
        GET_USHORT_FROM_BE_PAYLOAD (view_report_length, payload);
        property_length -= 2;
        EPGE_DBG(("UpdateReportedViewedProperty: view_report_length %d", view_report_length));

        if ((REPORTED_VIEWED_PROP_LEN == view_report_length) &&
             (REPORTED_VIEWED_PROP_LEN == property_length))
        {
            memcpy(&view_report, payload , REPORTED_VIEWED_PROP_LEN);
            EPGE_DBG(("UpdateReportedViewedProperty: Reported = %d, ProgID = %d, OfferID = %d",
                view_report.report_status, view_report.prog_id, view_report.offer_id));

            if (view_report.prog_id == xtv_event_loc->loc.xtv_prog_id)
            {
                EPGE_DBG(("UpdateReportedViewedProperty: Update property for prog_id = %lu", xtv_event_loc->loc.xtv_prog_id));
                xstatus = (XFALSE == look_up_table[xtv_booking_type]) ? XSTATUS_CANT_SET_PROP : BILLONVIEW_SendViewReport(xtv_event_loc);
            }
            else
            {
                EPGE_ERROR_DBG(("UpdateReportedViewedProperty: Locator progID = %d != Reported progID = %d",
                   xtv_event_loc->loc.xtv_prog_id,  view_report.prog_id));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("UpdateReportedViewedProperty: Wrong Payload"));
        }
    }
    EPGE_DBG(("UpdateReportedViewedProperty xstatus %d", xstatus));

    return xstatus;
}
#endif /* FEATURE_HEP_BILL_ON_VIEW */

/*****************************************************************************/
/*                      DEBUG FUNCTIONS                                      */
/*****************************************************************************/

#ifdef PRINT_ACTION_DESC_DBG
static void PrintActionDescriptor(_in_ UBYTE *byte_array, _in_ USHORT desc_len)
{
    USHORT buffer_count = 0;

    EPGE_DBG((" Print Action Descriptor info \n"));

    if (NULL != byte_array)
    {
        for (;buffer_count < desc_len; buffer_count++)
        {
            EPGE_DBG((" 0x%x ", byte_array[buffer_count]));
        }
        EPGE_DBG(("\n"));
    }

}
#endif /*PRINT_ACTION_DESC_DBG*/


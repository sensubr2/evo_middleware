/*
 * ---------------------------------------------------------------------------
 *             Copyright (c) 1997, Thomson Sun Interactive, LLC.
 * ---------------------------------------------------------------------------
 *
 *                 Palo Alto.  (Hugo)    January 20, 1998.
 * Taken over by Leonid Sandler @ NDS.
 *
 * ----------------------------------------------------------------------------
 * Date: 98/04/08
 * Time: 19:51:07
 * Revision: 1.3
 * File: ca_ext.c
 * ---------------------------------------------------------------------------
 */

/* ***** N2T009.H - Conditional Access API ***** */
/* All functions and data types in this file are intended to support
 N2-T009 interface between CA2.0 verifier and applications */

#ifndef H_N2T009
#define H_N2T009

#ifndef H_NDSTYPES
#define H_NDSTYPES
typedef unsigned char               NDS_BYTE;
typedef unsigned short                  NDS_STATUS;
typedef unsigned short                  NDS_USHORT;
typedef unsigned long               NDS_ULONG;
typedef unsigned char               NDS_BOOLEAN;
#endif

#if !defined (H_N2T008) && !defined (H_N3T008)
typedef struct _APP_ID{
  unsigned long application_id;
  unsigned long provider_id;
} APP_ID;

typedef struct _SERVICE_REF {
  NDS_USHORT  service_id;
  NDS_USHORT  xponder_id;
  NDS_USHORT  network_id;
} SERVICE_REF;

typedef struct _FECM_KEY {
  NDS_USHORT  fecm_id;
  SERVICE_REF service;
} FECM_KEY;
#endif

#define CA20_IDLE_EXCEPTION			0
#define CA20_IDLE_PARAM					0

#define CA20_SHOW_INFO_OSD      1
#define CA20_SHOW_JENERAL_OSD   2

/* card_status - Possible values: */
#define CARD_REMOVED            0
#define CARD_READY              1
#define CARD_FAILURE            2
#define CARD_INVALID            3
#define CARD_CLOSED             4
#define CARD_TRANSITION         5    /* New smart card in preparation stage */

#define PREPARE_CA_DATA                   0
#define QUERY_PURCHASE_OPTION             1
#define PURCHASE_VIEWING_ONLY             2
#define PURCHASE_TAPING_ONLY              3
#define PURCHASE_VIEWING_AND_TAPING				4
#define REQUEST_INDIVIDUAL_FREE_PREVIEW		5

#define CA20_BASE_CA_EVENT                0x00008000
#define CA_EV_CARD_STATUS                 (CA20_BASE_CA_EVENT)
#define CA_EV_STATIC_CARD_CONFIG          (CA20_BASE_CA_EVENT + 1)
#define CA_EV_DYNAMIC_CARD_CONFIG         (CA20_BASE_CA_EVENT + 2)
#define CA_EV_USER_PARAMETER_UPDATE       (CA20_BASE_CA_EVENT + 3)
#define CA_EV_DISPLAY_MSG                 (CA20_BASE_CA_EVENT + 4)
#define CA_EV_CHANGE_IN_EMAIL_STATUS      (CA20_BASE_CA_EVENT + 5)
#define CA_EV_CA_EVENT_STATUS             (CA20_BASE_CA_EVENT + 6)
#define CA_EV_OFFER_IPPV                  (CA20_BASE_CA_EVENT + 7)
#define CA_EV_RESPONSE_TO_PURCHASE_ACTION (CA20_BASE_CA_EVENT + 8)
#define CA_EV_STORE_IPPV_RECORD           (CA20_BASE_CA_EVENT + 9)
#define CA_EV_READ_IPPV_RECORD            (CA20_BASE_CA_EVENT + 10)
#define CA_EV_CALLBACK_STATUS             (CA20_BASE_CA_EVENT + 11)
#define CA_EV_CHAINING_STATUS             (CA20_BASE_CA_EVENT + 12)

#define CA_EV_DUMMY								(CA20_BASE_CA_EVENT + 200)


/* CA_EV_CARD_STATUS Payload */
typedef struct {
  NDS_BYTE exception_code;
  NDS_BYTE exception_param;
  NDS_BYTE card_status;
  NDS_BYTE reserved[2];
}CARD_STATUS;

/* CA_EV_STATIC_CARD_CONFIG Payload */
typedef struct {
  NDS_BYTE exception_code;
  NDS_BYTE exception_param;
  NDS_BYTE card_id[4];
  NDS_BYTE ca_info;
  NDS_BYTE num_ippv_records;
  NDS_BYTE ippv_record_len;
  NDS_BYTE num_history_records;
  NDS_BYTE history_record_len;
  NDS_BYTE num_series_slots;
  NDS_BYTE features_bitmap;
  NDS_BYTE region_byte_blocks;
  NDS_BYTE reserved[2];
}STATIC_CARD_CONFIG;

/* CA_EV_DYNAMIC_CARD_CONFIG Payload */
typedef struct {
  NDS_BYTE exception_code;
  NDS_BYTE exception_param;
  NDS_BYTE subscriber_id[4];
  NDS_USHORT ca_system_id;
  NDS_BYTE currency[2];
  NDS_BYTE country_code[3];
  NDS_BYTE region_code;
  NDS_BYTE si_filtering[2];
  NDS_BYTE paired;
  NDS_BYTE reserved[3];
}DYNAMIC_CARD_CONFIG;

/* Gets range of numeric values for CA events. */
NDS_STATUS  CaApi_GetCaEventsRange (NDS_ULONG *first_event, NDS_ULONG *last_event);
/* Requests the CA_EV_CARD_STATUS payload. */
NDS_STATUS  CaApi_GetCardStatus (CARD_STATUS *card_status);
/* Requests the CA_EV_STATIC_CARD_CONFIG payload. */
NDS_STATUS  CaApi_GetStaticCardConfig (STATIC_CARD_CONFIG *static_config);
/* Requests the region byte data from the card. */
NDS_STATUS  CaApi_ReadRegionBytes (NDS_BYTE region_block, NDS_BYTE *region_data);
/* Requests the CA_EV_DYNAMIC_CARD_CONFIG payload. */
NDS_STATUS  CaApi_GetDynamicCardConfig (DYNAMIC_CARD_CONFIG *dynamic_config);
/* Sets the subscriber-preferred language for OSDs and for Email reception. */
NDS_STATUS  CaApi_SetCurrentLanguage (NDS_BYTE ca_ird_language);
/* Gets the current language for OSDs and for Email reception. */
NDS_STATUS  CaApi_GetCurrentLanguage (NDS_BYTE *ca_ird_language);
/* returns CA Api version */
NDS_STATUS  CaApi_GetCaApiVersion (NDS_USHORT *ca_api_version);
/* Sets the subscriber-preferred customer ID for default settings. */
NDS_STATUS  CaApi_SetCustomerId (int customer_id);


/* ===========================   User Parameters chapter ====================*/

/* ===========================   User Parameters chapter ====================*/

#define PERMANENT_UNLOCK_ALLOWED				0x01
#define TEMPORARY_UNLOCK_ALLOWED				0x02
#define PIN_ALWAYS_REQUIRED					0x04

typedef struct {
    NDS_USHORT limit_id;
    NDS_USHORT limit_type;
    NDS_USHORT value_len;
    NDS_USHORT description_len;
} LIMIT_CONFIG;   /* Added Raquel (22.3.99) */

/* Definition of Limits Types */  /* Added Raquel (22.3.99) */
#define RANGE_T    1
#define BITMAP_T   2

#define RATING_LIMIT_ID                 1
#define SPENDING_LIMIT_ID               2
#define CUMULATIVE_SPENDING_LIMIT_ID    3

/* to set or change the PIN number for particular user. */
NDS_STATUS  CaApi_SetUserPin (NDS_BYTE user_id, NDS_USHORT old_pin, NDS_USHORT master_pin, NDS_USHORT new_pin);
/* to notify the Verifier of a change in the active user or to exit particular user mode. */
NDS_STATUS  CaApi_SetCurrentUser (NDS_BYTE user_id,  NDS_USHORT user_pin);
/* to retrieve current number of user limits. */  /* Added Raquel (22.3.99) */
NDS_STATUS  CaApi_GetNumUserLimits (NDS_USHORT *num_limits);
/* to retrieve the configuration of a user limit from the CA module. */  /* Added Raquel (22.3.99) */
NDS_STATUS  CaApi_GetUserLimitConfig (NDS_USHORT limit_block, NDS_USHORT requested_limit_id, LIMIT_CONFIG *config);
/* to retrieve subscriber parameters from the CA module. */ /* Changed Raquel (22.3.99) */
NDS_STATUS  CaApi_GetUserLimit (NDS_BYTE user_id, NDS_USHORT user_pin, NDS_USHORT master_pin, NDS_USHORT limit_id, NDS_USHORT value_len, void *limit_value);
/* to retrieve the description of a user limit parameter from the CA module. */ /* Added Raquel (22.3.99) */
NDS_STATUS  CaApi_GetLimitDescription (NDS_USHORT limit_id, NDS_USHORT description_len, void *description);
/* Called by Application to set subscriber parameters for the CA module. */  /* Changed Raquel (22.3.99) */
NDS_STATUS  CaApi_SetUserLimit (NDS_BYTE user_id, NDS_USHORT master_pin, NDS_USHORT limit_id, NDS_USHORT value_len, void *limit_value);
/* Called by the Application to recieve current lock and PIN code status */
NDS_STATUS  CaApi_GetLockStatus (NDS_BOOLEAN *lock_mode, NDS_BOOLEAN *pin_status);
/* Called by the Application to modify current Locking mode. */
NDS_STATUS  CaApi_SetLockMode (NDS_USHORT master_pin, NDS_BOOLEAN lock_mode);
/* to activate or deactivate temporary override of the limits-locked state. */
NDS_STATUS  CaApi_SetTemporaryUnlock (NDS_USHORT master_pin, NDS_BOOLEAN temp_unlock);
/* to set a safety preferences to the CA module. */
NDS_STATUS  CaApi_SetSafetyPreferences(NDS_USHORT flags, NDS_BYTE num_pins, NDS_USHORT freeze_time);
/* to get the number of PIN entry code attempts remaining */
NDS_STATUS  CaApi_GetNumPinTriesLeft(NDS_BYTE *num_pin);

/* CA_EV_USER_PARAMETER_UPDATE Payload*/
typedef struct {
  NDS_BYTE exception_code;
  NDS_BYTE exception_param;
  NDS_BYTE user_id;
  NDS_BYTE reserved[2];
}USER_PARAMETER_UPDATE;


/*================================ OSD Messages chapter =====================*/

/* CA_EV_DISPLAY_MSG Payload */
typedef struct {
  NDS_BYTE exception_code;
  NDS_BYTE exception_param;
  NDS_BYTE msg_source;
  NDS_USHORT message_handle;
  NDS_BYTE reserved[2];
}OSD_MSG_DESCRIPTOR;

#define MAX_OSD_MSG_LENGTH			80

/* Requests the CA_EV_DISPLAY_MSG payload. */
NDS_STATUS  CaApi_GetDisplayMessageStatus (OSD_MSG_DESCRIPTOR *message_status);
/* to obtain the text for particular OSD message. */
NDS_STATUS  CaApi_GetOsdMessageText (NDS_USHORT message_handle, NDS_BYTE *message);
/* to notify the CA module whether the message was displayed or not. */
NDS_STATUS  CaApi_CancelMessage (NDS_USHORT message_handle);

/****************=================== PPV ==========**************************/

/* CA_EV_CA_EVENT_STATUS Payload */
typedef struct {
    NDS_BYTE  exception_code;
    NDS_BYTE  exception_param;
    SERVICE_REF service;
    NDS_BYTE  stream_num;
    NDS_BYTE  stream_type;
    NDS_BYTE  ca_module_status;
    NDS_BYTE  si_sync_token[2];
    NDS_USHORT  request_token;
} CA_EVENT_STATUS_PL;

/* by CaApi_GetCaEventPayload request for CA_EV_CA_EVENT_STATUS */
typedef struct {
  NDS_BYTE ca_status;
  NDS_BYTE cw_status;
  NDS_BYTE program_status_1;
  NDS_BYTE program_status_2;
  NDS_BYTE promo_id[2];
  NDS_USHORT limits[4];
  NDS_BYTE reserved[2];
} CA_EVENT_STATUS;

/* additional payload for CA_EV_OFFER_IPPV on CaApi_GetCaEventPayload request */
/* additional payload for CA_EV_OFFER_IPPV on CaApi_GetCaEventPayload request */
typedef	struct {
  NDS_USHORT year;     /* starts from zero */
  NDS_USHORT month;    /* from 0 to 11 */
  NDS_USHORT day;      /* from 0 to 30 */
  NDS_USHORT hours;    /* from 0 to 23 */
  NDS_USHORT minutes;  /* from 0 to 59 */
  NDS_USHORT seconds;  /* from 0 to 59 */
} DATETIME;

typedef struct {
  DATETIME  end_time;   /* end Individual Free  Preview */
  NDS_USHORT  cost;     /* cost to view */
  NDS_USHORT  tapecost; /* cost to tape */
  NDS_BYTE  currency[2]; /* by country or system-wide explained below*/
  NDS_BYTE  ca_status;
  NDS_BYTE  program_status_1;
  NDS_BYTE  program_status_2;
  NDS_USHORT  limits[4];
  NDS_BYTE  reserved[2];
} IPPV;

/* CA_EV_RESPONSE_TO_PURCHASE_ACTION Payload */
typedef struct {
    NDS_BYTE        exception_code;
    NDS_BYTE        exception_param;
	SERVICE_REF	service;
    NDS_BYTE        stream_num;
  NDS_BYTE    stream_type;
  NDS_BYTE    ca_module_status;
  NDS_USHORT  request_token;
} CA_RESPONSE_TO_PURCHASE_ACTION_PL;

typedef struct {
    NDS_BYTE    ippv_status;
  DATETIME  expiration;
    NDS_BYTE        reserved[2];
}IPPV_DATA;

typedef struct {
   NDS_BYTE    record_handle[3];
   IPPV_DATA	ippv_data;
   NDS_BYTE      reserved[2];
}IPPV_SLOT_DATA;

/* CA_EV_STORE_IPPV_RECORD Payload */
typedef struct {
   NDS_BYTE    exception_code;
   NDS_BYTE    exception_param;
   SERVICE_REF service;
   NDS_BYTE    stream_num;
   NDS_BYTE    stream_type;
   IPPV_SLOT_DATA ippv_slot_data;
}IPPV_RECORD;


/* CA_EV_IPPV_VIEWED_WARNING Payload */
typedef struct {
    NDS_BYTE        exception_code;
    NDS_BYTE        exception_param;
	SERVICE_REF	service;
    NDS_BYTE        stream_num;
  NDS_BYTE    stream_type;
} VIEWED_WARNING;

/* CA_EV_READ_IPPV_RECORD Payload */
typedef struct {
    NDS_BYTE        exception_code;
    NDS_BYTE        exception_param;
  NDS_BYTE    slot_number;
  NDS_BYTE    reserved[2];
} READ_IPPV_RECORD;


/* returns additional payload data for events having request_token*/
NDS_STATUS  CaApi_GetCaEventPayload(NDS_ULONG event_id, NDS_USHORT request_token,  void * data_buffer);
/* Requests the CA_EV_CA_STATUS payload. */
NDS_STATUS  CaApi_GetFirstCaStatus (CA_EVENT_STATUS_PL *ca_ev_status);
/* Requests the CA_EV_CA_STATUS payload. */
NDS_STATUS  CaApi_GetNextCaStatus (CA_EVENT_STATUS_PL *ca_ev_status);
/* Requests the CA_OFFER_DATA payload. */
NDS_STATUS  CaApi_GetPurchaseOfferData (SERVICE_REF *service, NDS_BYTE stream_num,
                                 NDS_BYTE stream_type, IPPV *offer_ippv);
/* to request the CA module to hold all necessary data to proceed with last Purchase offer. */
NDS_STATUS  CaApi_FreezePurchaseOffer (SERVICE_REF *service, NDS_BYTE stream_num,
                                   NDS_BYTE stream_type, NDS_BOOLEAN hold_info);
/* Make purchase action */
NDS_STATUS  CaApi_PurchaseAction (APP_ID *app, SERVICE_REF *service,
                                            NDS_BYTE stream_num, NDS_BYTE stream_type,
                                            FECM_KEY *fecm_id, NDS_BYTE *fecm,
                                            void *auxilary_data, NDS_BYTE action);

/* Used to cancel a IPPV purchase. */
NDS_STATUS  CaApi_CancelPurchase (NDS_BYTE *card_id, NDS_BYTE *record_handle);
/* to store a history data to a specific history slot. */
NDS_STATUS  CaApi_StoreHistoryRecord (NDS_BYTE history_slot_number, NDS_BYTE *data);
/* to retrieve a history data from a specific history slot. */
NDS_STATUS  CaApi_GetHistoryRecord (NDS_BYTE history_slot_number, NDS_BYTE *data);
/* Called by Application to read and store all IPPV records. */
NDS_STATUS  CaApi_ReadIppvRecord (int slot_number, IPPV_SLOT_DATA *slot);
/* to specify if warning is to be given or not prior to purchase consummation.*/
NDS_STATUS  CaApi_SetIppvViewedWarning(SERVICE_REF *service, NDS_BYTE action);


/******************* Production and Maintenance ****************************/

/* Retrieves CA data for the diagnostic screen. */
NDS_STATUS  CaApi_GetCaDiagData( NDS_BYTE *diag_data, NDS_USHORT *card_cw_version);


/*******************============ email ========****************************/

/* CA_EV_CHANGE_IN_EMAIL_STATUS Payload */
typedef struct {
  NDS_BYTE   exception_code;
  NDS_BYTE   exception_parameter;
  NDS_USHORT num_unread_email;
  NDS_USHORT total_num_email;
} EMAIL_STATUS;

typedef struct EmailRec {
  NDS_USHORT    email_id;
  DATETIME 	deletion_date;   /* Message deletion date. */
  DATETIME 	transmission_date;
  NDS_ULONG     total_text_length;
  NDS_USHORT    parameters;
  NDS_USHORT    customer_params;
  NDS_BYTE      compression_dictionary;
  NDS_BYTE      language;
  NDS_BYTE      reserved[2];
} EMAILPKT;


/* Checks number of available Email messages. */
NDS_STATUS CaApi_GetNumEmailMsg (NDS_USHORT request_type, NDS_USHORT *num_unread_email,
                              NDS_USHORT *total_num_emails, NDS_USHORT request_handle);
/* To retrieve an Email message (only control information)*/
NDS_STATUS  CaApi_GetEmail (NDS_USHORT request_handle, NDS_USHORT message_index, EMAILPKT *email);
/* To retrieve an Email message (only text) */
NDS_STATUS CaApi_GetEmailText(NDS_USHORT request_handle, NDS_USHORT master_pin,
                          NDS_USHORT email_id, NDS_ULONG text_offset,
                          NDS_ULONG text_length, void *email_text);
/* To delete an Email message. */
NDS_STATUS  CaApi_DeleteEmail (NDS_USHORT email_id);
/* Called by Application when opening Email message menu */
NDS_STATUS  CaApi_LockEmailDB (NDS_USHORT action, NDS_ULONG lock_parameter, NDS_USHORT *request_handle);
/* Called by Application when Email interaction with subscriber is complete. */
NDS_STATUS  CaApi_UnlockEmailDB (NDS_USHORT request_handle);
/* Requests that a specific email message be marked as having been read */
NDS_STATUS  CaApi_MarkEmailAsRead (NDS_USHORT email_id);



/***********************===== CALLBACK =====*********************************/


/* Triggers a callback of the specified type. */
NDS_STATUS  CaApi_DoCallback (NDS_USHORT request_tag, NDS_BYTE callback_type, NDS_BYTE data_length, NDS_BYTE *data);
/* Triggers a callback of the specified type. */
NDS_STATUS  CaApi_GetCallbackRequestStatus(NDS_USHORT request_tag, NDS_BOOLEAN *cb_status);
/* Terminates a previously-triggered callback */
NDS_STATUS  CaApi_TerminateCallbackRequest(NDS_USHORT request_tag);
/* determins whether the CA module is capable of perfoming callback */
NDS_STATUS  CaApi_GetCallbackAbilityStatus(NDS_BOOLEAN *cb_status);

/* CA_EV_CALLBACK_STATUS Payload */
typedef struct
{
    NDS_BYTE        exception_code;
    NDS_BYTE        exception_param;
  NDS_USHORT  request_tag;
  NDS_BYTE    status; /* = 0 Callback succeeded = 1 Callback failed */
} CALLBACK_STATUS;


/* Direct Smart Card Access*/
NDS_STATUS CaApi_IssueSmartCardCommand(NDS_BYTE *data_to_card, int data_to_card_length,
                                   NDS_BYTE *data_from_card, int* data_from_card_length,
                                   NDS_BOOLEAN data_direction, NDS_USHORT timeout);


/***********************===== RETURN CODES =====*********************************/
enum {
  NDS_OK,
  CARD_ERROR,
  ACTION_FAILED,
  INVALID_PARAMETER,
  INVALID_PIN,
  INVALID_USER_ID,
  NO_OSD_MESSAGES,
  UNKNOWN_HANDLE,
  CALLBACK_NOT_ENABLED,
  CALLBACK_MODULE_BUSY,
  IPPV_MODULE_BUSY,
  INFO_NOT_AVAILABLE,   /* Added Raquel (ca20) */
  WRONG_CARD_NEED_NEW,  /* Added Raquel (ca20) */
  WRONG_CARD_NEED_OLD,  /* Added Raquel (ca20) */
  CARD_NOT_CHAINABLE,   /* Added Raquel (ca20) */
  CARD_IN_TRANSITION,   /* Added Raquel (ca20) */
  INSUFFICIENT_MEMORY_AVAILABLE, /* Added Raquel (ca20) */
  UNDELETABLE_EMAIL,    /* Added Raquel - 24/8/99 */
  INVALID_LIMIT_ID      /* Added Raquel (14.4.99) */
};



/* -----------------8/5/98 9:58PM--------------------
 * Following portion is temporary added to this file untill we
 * create proper structure for those Glue files.
 * --------------------------------------------------*/

int o_sky_check_stream_status(SERVICE_REF *svc, NDS_BYTE type, NDS_BYTE track);




#endif


/****************************************************************************/
/* N2T009.h                                                                 */
/* --------                                                                 */
/* Conditional Access API                                                   */
/* All functions and data types in this file are intended to support        */
/* N2-T009 interface between CA2.0 verifier and applications.               */
/*                                                                          */
/****************************************************************************/


#ifndef H_N2T009
#define H_N2T009

#include "ndstypes.h"

#ifndef H_N2T008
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


/********************************************************************************/
/*                            DEFINITION OF EVENTS                              */
/********************************************************************************/
#define CA_EV_CARD_STATUS							0
#define CA_EV_STATIC_CARD_CONFIG					1
#define CA_EV_DYNAMIC_CARD_CONFIG				2
#define CA_EV_USER_PARAMETER_UPDATE				3
#define CA_EV_DISPLAY_MSG							4
#define CA_EV_CHANGE_IN_EMAIL_STATUS			5
#define CA_EV_CA_EVENT_STATUS						6
#define CA_EV_OFFER_IPPV							7
#define CA_EV_RESPONSE_TO_PURCHASE_ACTION		8
#define CA_EV_STORE_IPPV_RECORD					9
#define CA_EV_READ_IPPV_RECORD					10
#define CA_EV_CALLBACK_STATUS						11
#define CA_EV_CHAINING_STATUS						12
/* EVENTS 13,14,15: RESERVED (FINGERPRINTING) */
/* #define CA_EV_DUMMY								200 */

/********************************************************************************/
/*                      VERIFIER API VERSION ACCESS INTERFACE                   */
/********************************************************************************/
/* returns CA Api version */
NDS_STATUS  CaApi_GetCaApiVersion( NDS_USHORT *ca_api_version);


/********************************************************************************/
/*                      Verifier Configuration and status                       */
/********************************************************************************/

/* card_status - Possible values: */
#define CARD_REMOVED        0    /* Card removed */
#define CARD_READY          1    /* Card ready: the smart card is inserted and ready for operation */
#define CARD_FAILURE        2    /* Card failure: the card does not answer at all */
#define CARD_INVALID        3    /* Card invalid: the inserted card is not a viewing card */
#define CARD_CLOSED         4    /* Card failed on the authentication */
#define CARD_TRANSITION     5    /* New smart card in preparation stage */
#define CARD_INSERTED       6    /* Card inserted and in preparation (not yet ready) */
                                 /* NOTE: CARD_INSERTED Added for secure channel. */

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
#define STATIC_CARD_CONFIG_LEN	16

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
  NDS_BYTE reserved[2];
}DYNAMIC_CARD_CONFIG;
#define DYNAMIC_CARD_CONFIG_LEN	19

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
/* Sets the subscriber-preferred customer ID for default settings. */
NDS_STATUS  CaApi_SetCustomerId (int customer_id);


/********************************************************************************/
/*                            User Parameters                                   */
/********************************************************************************/

#define PERMANENT_UNLOCK_ALLOWED				0x01
#define TEMPORARY_UNLOCK_ALLOWED				0x02
#define PIN_ALWAYS_REQUIRED					0x04

typedef struct {
    NDS_USHORT limit_id;
    NDS_USHORT limit_type;
    NDS_USHORT value_len;
    NDS_USHORT description_len;
} LIMIT_CONFIG;

/* Definition of Limits Types */
#define RANGE_T    1
#define BITMAP_T   2

#define NO_LIMIT_ID							    0
#define RATING_LIMIT_ID							1
#define SPENDING_LIMIT_ID						2
#define CUMULATIVE_SPENDING_LIMIT_ID		    3

/* to set or change the PIN number for particular user. */
NDS_STATUS  CaApi_SetUserPin (NDS_BYTE user_id, NDS_USHORT old_pin, NDS_USHORT master_pin, NDS_USHORT new_pin);
/* to notify the Verifier of a change in the active user or to exit particular user mode. */
NDS_STATUS  CaApi_SetCurrentUser (NDS_BYTE user_id,  NDS_USHORT user_pin);
/* to retrieve current number of user limits. */
NDS_STATUS  CaApi_GetNumUserLimits (NDS_USHORT *num_limits);
/* to retrieve the configuration of a user limit from the CA module. */
NDS_STATUS  CaApi_GetUserLimitConfig (NDS_USHORT limit_block, NDS_USHORT requested_limit_id, LIMIT_CONFIG *config);
/* to retrieve subscriber parameters from the CA module. */
NDS_STATUS  CaApi_GetUserLimit (NDS_BYTE user_id, NDS_USHORT user_pin, NDS_USHORT master_pin, NDS_USHORT limit_id, NDS_USHORT value_len, void *limit_value);
/* to retrieve the description of a user limit parameter from the CA module. */
NDS_STATUS  CaApi_GetLimitDescription (NDS_USHORT limit_id, NDS_USHORT description_len, void *description);
/* Called by Application to set subscriber parameters for the CA module. */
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
 NDS_BYTE   exception_param;
 NDS_BYTE   user_id;
 NDS_BYTE   reserved[2];
}USER_PARAMETER_UPDATE;


/********************************************************************************/
/*                            Exception and OSD Message                         */
/********************************************************************************/
#define CA20_IDLE_EXCEPTION			    0
#define CA20_IDLE_PARAM					0

#define CA20_SHOW_INFO_OSD				1
#define CA20_SHOW_GENERAL_OSD			2

#define CA_OSD_TEXT_PRESENT         0xFD

#define DV_INVALID_TOKEN    0xFFFF


/* CA_EV_DISPLAY_MSG Payload */
typedef struct {
  NDS_BYTE exception_code;
  NDS_BYTE exception_param;
  NDS_BYTE msg_source;
  NDS_USHORT message_handle;
  NDS_BYTE reserved[2];
}OSD_MSG_DESCRIPTOR;


/* Requests the CA_EV_DISPLAY_MSG payload. */
NDS_STATUS CaApi_GetDisplayMessageStatus (OSD_MSG_DESCRIPTOR *message_status);
/* to obtain the text for particular OSD message. */
NDS_STATUS CaApi_GetOsdMessageText (NDS_USHORT message_handle, NDS_BYTE *message);
/* to notify the CA module that the message was already displayed */
NDS_STATUS CaApi_CancelMessage (NDS_USHORT message_handle);


/********************************************************************************/
/*                            PPV                                               */
/********************************************************************************/

#define PREPARE_CA_DATA                   0
#define QUERY_PURCHASE_OPTION             1
#define PURCHASE_VIEWING_ONLY             2
#define PURCHASE_TAPING_ONLY              3
#define PURCHASE_VIEWING_AND_TAPING       4
#define REQUEST_INDIVIDUAL_FREE_PREVIEW   5

/*CA Module Status Definition*/
#define CA_MODULE_STATUS_READY                   0x00

#define CA_MODULE_STATUS_CARD_PROBLEM_FLAG       0x01
#define CA_MODULE_STATUS_HW_PROBLEM_FLAG         0x02
#define CA_MODULE_STATUS_MW_SPECIFIC_PROBLEM_FLAG        0x04
#define CA_MODULE_STATUS_CONFIG_PROBLEM_FLAG     0x08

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
  NDS_BYTE copy_control_info;
  NDS_BYTE reserved[1];
} CA_EVENT_STATUS;


/* The OFFER payload given by CaApi_GetPurchaseOfferData request */
typedef	struct {
  NDS_USHORT year;     /* starts from zero */
  NDS_USHORT month;    /* from 0 to 11 */
  NDS_USHORT day;      /* from 0 to 30 */
  NDS_USHORT hours;    /* from 0 to 23 */
  NDS_USHORT minutes;  /* from 0 to 59 */
  NDS_USHORT seconds;  /* from 0 to 59 */
} DATETIME;

typedef struct {
  DATETIME    end_time;    /* end Individual Free Preview */
  NDS_USHORT  cost;        /* cost to view */
  NDS_USHORT  tapecost;    /* cost to tape */
  NDS_BYTE    currency[2]; /* by country or system-wide explained below */
  NDS_BYTE    ca_status;
  NDS_BYTE    program_status_1;
  NDS_BYTE    program_status_2;
  NDS_USHORT  limits[4];
  NDS_BYTE    parental_rating;
  NDS_BYTE    reserved[1];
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
    NDS_BYTE        ippv_status;
	DATETIME	expiration;
    NDS_BYTE        reserved[2];
}	IPPV_DATA;

/* IPPV SLOT DATA */
typedef struct {
    NDS_BYTE          record_handle[3];
	IPPV_DATA         ippv_data;
    NDS_BYTE          reserved[2];
}	IPPV_SLOT_DATA;

/* CA_EV_STORE_IPPV_RECORD Payload */
typedef struct {
   NDS_BYTE    exception_code;
   NDS_BYTE    exception_param;
   SERVICE_REF service;
   NDS_BYTE    stream_num;
   NDS_BYTE    stream_type;
   IPPV_SLOT_DATA ippv_slot_data;
}IPPV_RECORD;

/* CA_EV_READ_IPPV_RECORD Payload */
typedef struct {
    NDS_BYTE        exception_code;
    NDS_BYTE        exception_param;
    NDS_BYTE        slot_number;
    NDS_BYTE        reserved[2];
} READ_IPPV_RECORD;

#define HOLD_PURCHASE_INFO     1
#define RELEASE_PURCHASE_INFO  0

/* returns additional payload data for events having request_token*/
NDS_STATUS  CaApi_GetCaEventPayload(NDS_ULONG event_id, NDS_USHORT request_token,  void *data_buffer);
/* Requests the CA_EV_CA_STATUS payload. */
NDS_STATUS  CaApi_GetFirstCaStatus (CA_EVENT_STATUS_PL *ca_ev_status);
/* Requests the CA_EV_CA_STATUS payload. */
NDS_STATUS  CaApi_GetNextCaStatus (CA_EVENT_STATUS_PL *ca_ev_status);
/* Requests the CA_OFFER_PPV_PL payload. */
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


/********************************************************************************/
/*                    Production and Maintenance                                */
/********************************************************************************/

/* Retrieves CA data for the diagnostic screen. */
NDS_STATUS  CaApi_GetCaDiagData( NDS_BYTE *diag_data, NDS_USHORT *card_sw_version);



/********************************************************************************/
/*                               Email                                          */
/********************************************************************************/

/* CA_EV_CHANGE_IN_EMAIL_STATUS Payload */
typedef struct {
  NDS_BYTE   exception_code;
  NDS_BYTE   exception_parameter;
  NDS_USHORT num_unread_email;
  NDS_USHORT total_num_email;
} EMAIL_STATUS;

typedef struct EmailRecord {
  NDS_USHORT    email_id;
  DATETIME 	    deletion_date;       /* Message deletion date. */
  DATETIME 	    transmission_date;
  NDS_ULONG     total_text_length;
  NDS_USHORT    parameters;
  NDS_USHORT    customer_params;
  NDS_BYTE      compression_dictionary;
  NDS_BYTE      language;
  NDS_BYTE      reserved[2];
} EMAILPKT;

#define LOCK_ALL	1
#define LOCK_ONE	2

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


/********************************************************************************/
/*                               Callback                                       */
/********************************************************************************/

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
    NDS_USHORT      request_tag;
    NDS_BYTE        status; /* = 0 Callback succeeded = 1 Callback failed */
} CALLBACK_STATUS;


/********************************************************************************/
/*                     Direct Smart Card Access                                 */
/********************************************************************************/
NDS_STATUS CaApi_IssueSmartCardCommand(NDS_BYTE *data_to_card, int data_to_card_length,
                                   NDS_BYTE *data_from_card, int* data_from_card_length,
                                   NDS_BOOLEAN data_direction, NDS_USHORT timeout);


/********************************************************************************/
/*                            Chaining                                          */
/********************************************************************************/
typedef struct {
   NDS_BYTE chaining_stage;
} CA_EV_CHAINING_STATUS_PL;

NDS_STATUS CaApi_CardChaining  (void);
NDS_STATUS CaApi_AbortChaining (void);
NDS_STATUS CaApi_GetChainingStatus  (CA_EV_CHAINING_STATUS_PL *chaining_status_pl);

#ifdef NDS_OK
    #undef NDS_OK
#endif


/********************************************************************************/
/*                            RETURN CODES                                      */
/********************************************************************************/
#ifdef NDS_OK
	#undef NDS_OK
#endif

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
  INFO_NOT_AVAILABLE,
  WRONG_CARD_NEED_NEW,
  WRONG_CARD_NEED_OLD,
  CARD_NOT_CHAINABLE,
  CARD_IN_TRANSITION,
  INSUFFICIENT_MEMORY_AVAILABLE,
  INVALID_MAIL_MESSAGE_NUMBER,
  UNDELETABLE_EMAIL,
  INVALID_LIMIT_ID,
  WRONG_LANGUAGE,
  WRONG_CUSTOMER_ID,
  WRONG_CARD_ID,
  INSUFFICIENT_BUFFER
};

#endif    /* #ifndef H_N2T009 */

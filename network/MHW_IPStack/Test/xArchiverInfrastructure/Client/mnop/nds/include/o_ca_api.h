/*
 * ---------------------------------------------------------------------------
 *             Copyright (c) 2000, NDS-TI ltd.
 * ---------------------------------------------------------------------------
 *
 *     Created by Leonid Sandler, Jerusalem, April, 2000.
 *
 * ----------------------------------------------------------------------------
 * Date: 09/04/2000
 * Revision: 1.0
 * File: o_ca_api.h
 * ---------------------------------------------------------------------------
 */

#ifndef H_O_CA_API
#define H_O_CA_API

typedef unsigned short              NDS_STATUS;

/********************************************************************************/
/*                            DEFINITION OF EVENTS                              */
/********************************************************************************/

#define CA20_BASE_CA_EVENT							    0x00008000
#define CA_EV_CARD_STATUS                        (CA20_BASE_CA_EVENT)
#define CA_EV_CA_MODULE_CONFIG                   (CA20_BASE_CA_EVENT + 1)
#define CA_EV_USER_PARAMETER_UPDATE              (CA20_BASE_CA_EVENT + 2)
#define CA_EV_DISPLAY_MSG                        (CA20_BASE_CA_EVENT + 3)
#define CA_EV_CHANGE_IN_EMAIL_STATUS             (CA20_BASE_CA_EVENT + 4)
#define CA_EV_CA_EVENT_STATUS                    (CA20_BASE_CA_EVENT + 5)
#define CA_EV_PPV_CONFIGURATION                  (CA20_BASE_CA_EVENT + 6)
#define CA_EV_NUMBER_OF_PURCHASE_OPTIONS         (CA20_BASE_CA_EVENT + 7)
#define CA_EV_PURCHASE_OPTION_DATA               (CA20_BASE_CA_EVENT + 8)
#define CA_EV_PURCHASE_ACTION_FAILURE            (CA20_BASE_CA_EVENT + 9)
#define CA_EV_STORE_IPPV_RECORD                  (CA20_BASE_CA_EVENT + 10)
#define CA_EV_CARD_SLOT_UPDATE                   (CA20_BASE_CA_EVENT + 11)
#define CA_EV_CALLBACK_STATUS                    (CA20_BASE_CA_EVENT + 12)
#define CA_EV_CHAINING_STATUS                    (CA20_BASE_CA_EVENT + 13)
#define CA_EV_USER_PARAMETER_CERTIFICATE         (CA20_BASE_CA_EVENT + 14)
#define CA_EV_RAW_DATA_TO_EPG                    (CA20_BASE_CA_EVENT + 15)

/* EVENTS 13,14,15: RESERVED (FINGERPRINTING) */
/* #define CA_EV_DUMMY								200 */


/********************************************************************************/
/*						VERIFIER API VERSION ACCESS INTERFACE                   */
/********************************************************************************/
extern NDS_STATUS O_CaApi_GetCaApiVersion( unsigned short *ca_api_version);

/********************************************************************************/
/*						EVENT INFORMATION ACCESS INTERFACE                      */
/********************************************************************************/

/* Requests the CA Event Payload Data Length. */
extern NDS_STATUS O_CaApi_GetCaEventPayloadLength (unsigned long event_id, unsigned long payload_handle,
										   int *data_length);
/* Requests the CA Event Payload Data. */
extern NDS_STATUS O_CaApi_GetCaEventPayload (unsigned long event_id, unsigned long payload_handle,
                  int buf_size, int *data_length, unsigned char *data_buffer);

/********************************************************************************/
/*                      Verifier Configuration and status                       */
/********************************************************************************/

/* card_type - Possible values: */
#define UNKNOWN_CARD        0
#define VIEWING_CARD        1
#define OLD_VIEWING_CARD    2
#define INTERACTIVE_CARD    3
#define AUXILIARY_CARD      4

/* card_status - Possible values: */
#define CARD_REMOVED        0    /* Card removed */
#define CARD_READY          1    /* Card ready: the smart card is ready for operation */
#define CARD_FAILURE        2    /* Card failure: the card does not answer at all */
#define CARD_INVALID        3    /* Card invalid: the inserted card is not a viewing card */
#define CARD_CLOSED         4    /* Card failed on the authentication */
#define CARD_TRANSITION     5    /* New smart card in preparation stage */
#define CARD_INSERTED       6    /* The viewing card in inserted and it gets prepared to work */

/* Card Status Descriptor */
/*
typedef struct {
    unsigned char   descriptor_tag;
    unsigned char   descriptor_length;
	 unsigned char   card_type;
    unsigned char   card_status ;
} CARD_STATUS_DESCRIPTOR;
*/
/* Viewing Card Config Descriptor */
/*
typedef struct {
    unsigned char   descriptor_tag;
    unsigned char   descriptor_length;
    unsigned char 	card_id[4];
	unsigned char 	subscriber_id[4];
	unsigned char 	paired;
} VEIWING_CARD_CONFIG_DESCRIPTOR;
*/
/* System Config Descriptor */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char 	ca_system_id[2];
   unsigned char 	si_filtering[2];
} SYSTEM_CONFIG_DESCRIPTOR;
*/
/* Verifier Config Descriptor */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    ca_api_version[2];
} VERIFIER_CONFIG_DESCRIPTOR;
*/
/* Subscriber Config Descriptor */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    region_code;
   unsigned char    country_code[3];
   unsigned char    currency[2];
} SUBSCRIBER_CONFIG_DESCRIPTOR;
*/
/* Requests region bytes data from the card. */
extern NDS_STATUS O_CaApi_ReadRegionBytes (unsigned char action, int region_block, int *number_of_region_blocks,
                  int *region_block_length, unsigned char *region_data);
/* Sets the subscriber-preferred language for OSDs and for Email reception. */
extern NDS_STATUS O_CaApi_SetCurrentLanguage (unsigned char ca_ird_language);
/* Gets the current language for OSDs and for Email reception. */
extern NDS_STATUS O_CaApi_GetCurrentLanguage (unsigned char *ca_ird_language);
/* Sets the subscriber-preferred customer ID for default settings. */
extern NDS_STATUS O_CaApi_SetCustomerId (int customer_id);

#define GET_NUMBER_AND_LENGTH_OF_REGION_BLOCKS  1
#define GET_REGION_BLOCK_DATA                   2


/********************************************************************************/
/*                            User Parameters                                   */
/********************************************************************************/

#define USER_PARAMETERS_READY             0
#define USER_PARAMETERS_UPDATE            1

#define PERMANENT_UNLOCK_ALLOWED				0x01
#define TEMPORARY_UNLOCK_ALLOWED				0x02
#define PIN_ALWAYS_REQUIRED					    0x04

/*
typedef struct
{
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
	unsigned char    limit_id;
	unsigned char    limit_type;
	unsigned char    value_len;
	unsigned char    description_len;
}LIMIT_PROPERTIES_DESCRIPTOR;
*/
/*
typedef struct
{
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    user_pin[4];
}USER_PIN_DESCRIPTOR;
*/
/* Definition of Limits Types */
#define RANGE_T		1
#define BITMAP_T		2
#define VALUE_T		3

#define RATING_LIMIT_ID							1
#define SPENDING_LIMIT_ID						2
#define CUMULATIVE_SPENDING_LIMIT_ID		3
#define CUMULATIVE_BALANCE_LIMIT_ID			4
#define WATERSHED_LIMIT_ID						5

/* To set or change the PIN number for particular user. */
extern NDS_STATUS O_CaApi_SetUserPin (unsigned char user_id, unsigned char *old_pin, unsigned char *master_pin,
                              unsigned char *new_pin);
/* To notify the Verifier of a change in the active user or to exit particular user mode. */
extern NDS_STATUS O_CaApi_SetCurrentUser (unsigned char user_id,  unsigned char *user_pin);
/* To retrieve current number of user limits. */
extern NDS_STATUS O_CaApi_GetUserLimitConfig (int *num_users, int *num_limits, int *limit_properties_desc_len);
/* To retrieve the configuration of a user limit from the CA module. */
extern NDS_STATUS O_CaApi_GetLimitProperties (int limit_block, unsigned char requested_limit_id, unsigned char *limit);
/* To retrieve subscriber parameters from the CA module. */
extern NDS_STATUS O_CaApi_GetLimitValue (unsigned char user_id, unsigned char *user_pin, unsigned char *master_pin, unsigned char limit_id, unsigned char value_len, void *limit_value);
/* To retrieve the description of a user limit parameter from the CA module. */
extern NDS_STATUS O_CaApi_GetLimitDescription (unsigned char limit_id, unsigned char description_len, void *description);
/* Called by Application to set subscriber parameters for the CA module. */
extern NDS_STATUS O_CaApi_SetLimitValue (unsigned char user_id, unsigned char *master_pin, unsigned char limit_id, unsigned char value_len, void *limit_value);
/* Called by the Application to recieve current lock and PIN code status */
extern NDS_STATUS O_CaApi_GetLockStatus (unsigned char *lock_mode, unsigned char *pin_status);
/* Called by the Application to modify current Locking mode. */
extern NDS_STATUS O_CaApi_SetLockMode (unsigned char *master_pin, unsigned char lock_mode);
/* To activate or deactivate temporary override of the limits-locked state. */
extern NDS_STATUS O_CaApi_SetTemporaryUnlock (unsigned char *master_pin, unsigned char temp_unlock);
/* To set a safety preferences to the CA module. */
extern NDS_STATUS O_CaApi_SetSafetyPreferences(unsigned short flags, unsigned char num_pins, unsigned short freeze_time);
/* To get the number of PIN entry code attempts remaining */
extern NDS_STATUS O_CaApi_GetNumPinTriesLeft(unsigned char *num_pin);
/* To create PIN certificate descriptor */
extern NDS_STATUS O_CaApi_CreateUserParameterCertificate (unsigned char *master_pin, unsigned char *request_certificate_desc, unsigned char *certificate_desc);

/* USER PARAMETER UPDATE Descriptor */
/*
typedef struct {
    unsigned char    descriptor_tag;
    unsigned char    descriptor_length;
    unsigned char 	user_id;
	unsigned char    user_parameter_status;
} USER_PARAMETER_UPDATE_DESCRIPTOR;
*/
/* PIN CODE CERTIFICATE Descriptor */
/*
typedef struct {
    unsigned char    descriptor_tag;
    unsigned char    descriptor_length;
    unsigned char 	 start_date[12];
    unsigned char 	 expiration_date[12];
    unsigned char 	 flags[1];
    unsigned char 	 signature[8];
} PIN_CODE_CERTIFICATE_DESCRIPTOR;
*/
/* PIN CODE CERTIFICATE REQUEST Descriptor */
/*
typedef struct {
    unsigned char    descriptor_tag;
    unsigned char    descriptor_length;
    unsigned char 	 start_date[12];
    unsigned char 	 expiration_date[12];
    unsigned char 	 flags[1];
} PIN_CODE_CERTIFICATE_REQUEST_DESCRIPTOR;
*/


/********************************************************************************/
/*                            Exception and OSD Message                         */
/********************************************************************************/

#define CA_IDLE_EXCEPTION			    0
#define CA_IDLE_PARAM					0

#define CA_SHOW_INFO_OSD				1
#define CA_SHOW_GENERAL_OSD			2

#define CA_OSD_TEXT_PRESENT			0xFD
/*
typedef struct  {
    unsigned char   descriptor_tag;
    unsigned char   descriptor_length;
    unsigned char   exception_code;
    unsigned char   exception_msg_number;
	unsigned char    exception_msg_language;
    unsigned char   exception_text_length;
    unsigned char   exception_text;
} EXCEPTION_DESCRIPTOR;
*/
/* OSD Msg Descriptor */
/*
typedef struct {
  unsigned char   descriptor_tag;
  unsigned char   descriptor_length;
  unsigned char   msg_number;
  unsigned char   msg_language;
  unsigned char   message_handle[4];
  unsigned char   msg_text_length;
  unsigned char   message_text;
} OSD_MSG_DESCRIPTOR;
*/
/* To notify the CA module that the message was already displayed */
extern NDS_STATUS O_CaApi_CancelMessage (unsigned long message_handle);


/********************************************************************************/
/*                            PPV                                               */
/********************************************************************************/

/* Purchase Actions Constants Definition */
#define PREPARE_CA_DATA                   0
#define GET_NUMBER_OF_PURCHASE_OPTIONS    1
#define GET_PURCHASE_OPTION_DATA          2
#define PURCHASE_VIEWING_ONLY             3
#define PURCHASE_VIEWING_AND_TAPING       4

/* Hold_Info used in CaApi_FreezePurchaseOffer - constant definition */
#define HOLD_PURCHASE_INFO     1
#define RELEASE_PURCHASE_INFO  0

/* Entitlement Type Constants Definition */
#define SUBSCRIPTION						1
#define PPV									2
#define PPE									3
#define PPT									4
#define PPCW								5
#define XTV_RENT							6
#define FREE_PREVIEW						7
#define INDIVIDUAL_FREE_PREVIEW		8
#define ENTITLEMENT_TYPE_NOT_AVAILBLE		0xFF

/* Slot Type Constants Definition */
#define SLOT_SUBSCRIPTION				1
#define SLOT_IPPV							2
#define SLOT_IFP							3
#define SLOT_ACCOUNT						4
#define SLOT_TYPE_NOT_AVAILBLE		0xFF

/* Cost Type Constants Definition */
#define VIEW_ONLY						    0x01
#define VIEW_AND_TAPE  				        0x02

/* APP_ID DESCRIPTOR */
/*
typedef struct _APP_ID_DESCRIPTOR {
     unsigned char   descriptor_tag;
     unsigned char   descriptor_length;
     unsigned char	 application_id[4];
     unsigned char   provider_id[4];
} APP_ID_DESCRIPTOR;
*/
/* FECM_KEY Descriptor */
/*
typedef struct _FECM_KEY_DESCRIPTOR {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   fecm_id[4];
} FECM_KEY_DESCRIPTOR;
*/
/* PPV CONFIG DESCRIPTOR */
/*
typedef struct {
    unsigned char descriptor_tag;
    unsigned char descriptor_length;
    unsigned char number_of_ippv_records[2];
    unsigned char ippv_record_length[2];
	unsigned char number_of_history_records[2];
	unsigned char history_record_length[2];
	unsigned char number_of_subscription_records[2];
	unsigned char subscription_record_length[2];
	unsigned char number_of_ifp_records[2];
	unsigned char ifp_record_length[2];
	unsigned char number_of_account_slots[2];
	unsigned char account_slot_length[2];
	unsigned char features_supported;
} PPV_CONFIG_DESCRIPTOR;
*/
/* DATA_SOURCE DESCRIPTOR */
/*
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   x_connection[4];
} DATA_SOURCE_DESCRIPTOR;
*/
/* SERVICE DESCRIPTOR */
/*
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   service_identifier[16];
} SERVICE_IDENTIFIER_DESCRIPTOR;
*/
/* STREAM_REFERENCE DESCRIPTOR */
/*
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   stream_num[4];
   unsigned char   stream_type[4];
} STREAM_REFERENCE_DESCRIPTOR;
*/
/* CA EVENT STATUS DESCRIPTOR */
/*
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   ca_condition_identifier[4];
   unsigned char   cw_status ;
   unsigned char   extra_authorizations;
   unsigned char   purchase_info_byte;
	unsigned char   ca_service_id[4];
} CA_EVENT_STATUS_DESCRIPTOR;
*/
/* REASON FOR CW DESCRIPTOR */
/*
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   entitlement_type;
   unsigned char   slot_type;
   unsigned char   slot_number[2];
} REASON_FOR_CW_DESCRIPTOR;
*/
/* VIEWING PROBLEMS DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    ca_module_status ;
   unsigned char    number_of_viewing_problem_bytes;
   unsigned char    data[20];
} VIEWING_PROBLEMS_DESCRIPTOR;
*/
/* SI INFO DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    si_sync_token[4];
   unsigned char    promo_id[2];
} SI_INFO_DESCRIPTOR;
*/
/* NUMBER_OF_PURCHASE_OPTIONS DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    ca_module_status;
	unsigned char    purchase_problem_byte_0;
   unsigned char    number_of_options;
} NUMBER_OF_PURCHASE_OPTIONS_DESCRIPTOR;
*/
/* PURCHASE OPTION NUMBER DESCRIPTOR */
/*
typedef struct
{
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    purchase_option_number;
}PURCHASE_OPTION_NUMBER_DESCRIPTOR;
*/
/* PURCHASE_OPTION_DATA DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    entitlement_type;
   unsigned char    available_payment_methods[2];
   unsigned char    expiration_date[12];
	unsigned char    ca_service_id[4];
	unsigned char    account_slot_id[2];
} PURCHASE_OPTION_DATA_DESCRIPTOR;
*/
/* PURCHASE PROBLEMS DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    ca_module_status;
   unsigned char    ca_status;
   unsigned char    number_of_purchase_problem_bytes;
   unsigned char    data[20];
} PURCHASE_PROBLEMS_DESCRIPTOR;
*/
/* COST DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    cost_type;
   unsigned char    cost[4];
   unsigned char    currency[2];
   unsigned char    cost_problem;
   unsigned char    number_of_limit_ids;
   unsigned char    data[20];
} COST_DESCRIPTOR;
*/

/* NOTIFICATION DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    threshold_exceeded;
   unsigned char    ippv_slot_table_almost_full;
} NOTIFICATION_DESCRIPTOR;
*/
/* BONUS POINTS DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    cost[4];
   unsigned char    reward[4];
   unsigned char    cost_problem;
} BONUS_POINTS_DESCRIPTOR;
*/
/* IPPV RECORD HANDLE DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    slot_number[2];
   unsigned char    ca_service_id[4];
} IPPV_RECORD_HANDLE_DESCRIPTOR;
*/
/* METADATA DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    metadata_data;        Length of metadata data
                                   is from 0 till descriptor_length
} METADATA_DESCRIPTOR;
*/
/* Format of DATETIME */
/*
typedef struct {
   unsigned char   year[2];    starts from zero
   unsigned char   month[2];   from 0 to 11
   unsigned char   day[2];     from 0 to 30
   unsigned char   hours[2];   from 0 to 23
   unsigned char   minutes[2]; from 0 to 59
   unsigned char   seconds[2]; from 0 to 59
} DATETIME;
*/
/* COST LIMIT PROBLEM DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    cost_problem;
   unsigned char    number_of_limit_ids;
   unsigned char    data[20];
} COST_LIMIT_PROBLEM_DESCRIPTOR;
*/
/* IPPV_SLOT_DESCRIPTOR */
/*
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
	unsigned char   ca_service_id[4];
   unsigned char   cost[4];
	unsigned char   entitlement_type;
   unsigned char   payment_method;
	unsigned char   account_slot_id[2];
   unsigned char   expiration_date[12];
   unsigned char   purchase_date[12];
   unsigned char   cancellation_date[12];
   unsigned char   viewed;
   unsigned char   cancelled;
	unsigned char   reported;
	unsigned char   analog_taping;
	unsigned char   digital_taping;
} IPPV_SLOT_DESCRIPTOR;
*/
/* SUBSCRIPTION_SLOT_DESCRIPTOR */
/*
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
	unsigned char   ca_service_id[4];
   unsigned char   expiration_date[12];
	unsigned char   oppv_flag;   // =1 - OPPV, =0 - Subscription
	unsigned char   analog_taping;
	unsigned char   digital_taping;
} SUBSCRIPTION_SLOT_DESCRIPTOR;
*/


/* ACCOUNT_SLOT_DESCRIPTOR */
/*
typedef struct {
	unsigned char   descriptor_tag;
	unsigned char   descriptor_length;
	unsigned char   account_slot_id[2];
	unsigned char   currency_id[2];
	unsigned char   decimal_point_place[2]; // 0xFFFF -ignore field
	unsigned char   account_limit[4];
	unsigned char   account_balance[4];
	unsigned char   bonus_points_balance[4]; // 0xFFFFFFFF - not in use
}ACCOUNT_SLOT_DESCRIPTOR;
*/
/* CARD SLOT UPDATE DESCRIPTOR */
/*
typedef struct {
	unsigned char    descriptor_tag;
	unsigned char    descriptor_length;
	unsigned char    slot_type;
	unsigned char    slot_number[2];
}CARD_SLOT_UPDATE_DESCRIPTOR;
*/
#define PURCHASE_VIA_SMS_SLOT				0
#define PURCHASE_VIA_CREDIT_CARD			1
#define PURCHASE_VIA_BONUS_POINTS		2

/* PURCHASE_INFO DESCRIPTOR */
/*
typedef struct {
     unsigned char   descriptor_tag;
     unsigned char   descriptor_length;
     unsigned char   action;
     unsigned char   purchase_option_number;
     unsigned char   payment_method;
	  unsigned char   purchase_action_info;
} PURCHASE_INFO_DESCRIPTOR;
*/

/* Requests the CA_EV_CA_STATUS enumeration and re-send. */
extern NDS_STATUS O_CaApi_EnumerateCaEventStatus (unsigned char *app_id, int *num_events);
/* To request the CA module to hold all necessary data to proceed with last Purchase offer. */
extern NDS_STATUS O_CaApi_FreezePurchaseOffer (unsigned char *data_source, unsigned char *service,
                  unsigned char *stream_reference, unsigned char hold_info);
/* Make purchase action */
extern NDS_STATUS O_CaApi_PurchaseAction (unsigned char *app_id, unsigned char *data_source, unsigned char *service,
                  unsigned char *stream_reference, unsigned char *purchase_info,
						unsigned char *fecm_key, unsigned char *fecm, unsigned char *auxiliary_data);
/* Used to cancel a IPPV purchase. */
extern NDS_STATUS O_CaApi_CancelPurchase (unsigned char *card_id, unsigned char *ippv_record_handle_descriptor);
/* Called by Application to read and store all IPPV records. */
extern NDS_STATUS O_CaApi_ReadCardSlot (int slot_number, unsigned char slot_type, unsigned char *slot);
/* To specify if warning is to be given or not prior to purchase consummation.*/
extern NDS_STATUS O_CaApi_SetIppvViewedWarning(unsigned char *data_source, unsigned char *service, unsigned char action);
/* To store a history data to a specific history slot. */
extern NDS_STATUS O_CaApi_StoreHistoryRecord (int history_slot_number, void *data);
/* To retrieve a history data from a specific history slot. */
extern NDS_STATUS O_CaApi_GetHistoryRecord (int history_slot_number, void *data);


/********************************************************************************/
/*                    Production and Maintenance                                */
/********************************************************************************/

/* Retrieves CA data for the diagnostic screen. */
extern NDS_STATUS O_CaApi_GetCaDiagData( unsigned char *diag_data, unsigned short *card_sw_version);


/********************************************************************************/
/*                               Email                                          */
/********************************************************************************/

/* EMAIL_STATUS DESCRIPTOR */
/*
typedef struct {
   unsigned char descriptor_tag;
   unsigned char descriptor_length;
   unsigned char num_unread_email[2];
   unsigned char total_num_email[2];
} EMAIL_STATUS_DESCRIPTOR;
*/
/* EMAIL RECORD DESCRIPTOR */
/*
typedef struct {
  unsigned char  descriptor_tag;
  unsigned char  descriptor_length;
  unsigned char  email_id[2];
  unsigned char  deletion_date[12];
  unsigned char  transmission_date[12];
  unsigned char  total_text_length[4];
  unsigned char  parameters[2];
  unsigned char  customer_params[2];
  unsigned char  compression_dictionary;
  unsigned char  language;
} EMAIL_RECORD_DESCRIPTOR;
*/

#define LOCK_ALL	1
#define LOCK_ONE	2

/* Called by Application when opening Email message menu */
NDS_STATUS  O_CaApi_LockEmailDB (int action, unsigned long lock_parameter, unsigned long *request_handle);
/* Called by Application when Email interaction with subscriber is complete. */
NDS_STATUS  O_CaApi_UnlockEmailDB (unsigned long request_handle);
/* Checks number of available Email messages. */
NDS_STATUS O_CaApi_GetNumEmailMsg (int request_type, unsigned char *num_unread_email,
                                 unsigned char *total_num_emails, unsigned long request_handle);
/* To retrieve an Email message (only control information)*/
NDS_STATUS O_CaApi_GetEmailProperties (unsigned long request_handle, int message_index,
							         char *email_record_size, char *email_record);
/* To retrieve an Email message (only text) */
NDS_STATUS O_CaApi_GetEmailText(unsigned long request_handle, unsigned long master_pin,
                              unsigned short email_id, unsigned long text_offset,
                              unsigned long text_length, void *email_text);
/* To delete an Email message. */
NDS_STATUS  O_CaApi_DeleteEmail (unsigned short email_id);
/* Requests that a specific email message be marked as having been read */
NDS_STATUS  O_CaApi_MarkEmailAsRead (unsigned short email_id);


/********************************************************************************/
/*                               Callback                                       */
/********************************************************************************/

/* Triggers a callback of the specified type. */
extern NDS_STATUS O_CaApi_DoCallback (unsigned long request_tag, unsigned char callback_type, int data_length, void *data);
/* Requests the status of a previously-triggered callback. */
extern NDS_STATUS O_CaApi_GetCallbackRequestStatus (unsigned long request_tag, unsigned char *cb_status);
/* Terminates a previously-triggered callback */
extern NDS_STATUS O_CaApi_TerminateCallbackRequest (unsigned long request_tag);
/* Determines whether the CA module is capable of perfoming callback */
extern NDS_STATUS O_CaApi_GetCallbackAbilityStatus (unsigned char *cb_status);

/* CALLBACK_STATUS DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    request_tag[2];
   unsigned char    status;         // = 0 Callback Succeeded,  = 1 Callback failed
} CALLBACK_STATUS_DESCRIPTOR;
*/


/********************************************************************************/
/*                     Direct Smart Card Access                                 */
/********************************************************************************/

extern NDS_STATUS O_CaApi_IssueSmartCardCommand(void *data_to_card, int data_to_card_length,
                                   void *data_from_card, int* data_from_card_length,
                                   unsigned char data_direction, int timeout);


/********************************************************************************/
/*                            Chaining                                          */
/********************************************************************************/

/* CHAINING_STATUS DESCRIPTOR */
/*
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    chaining_type;
   unsigned char    chaining_stage;
} CHAINING_STATUS_DESCRIPTOR;
*/
extern NDS_STATUS O_CaApi_CardChaining  (void);
extern NDS_STATUS O_CaApi_AbortChaining (void);


/********************************************************************************/
/*                      DESCRIPTOR TAGS DEFINITION                              */
/********************************************************************************/
#define CARD_STATUS_DESCRIPTOR_TAG                  0x01
#define EXCEPTION_DESCRIPTOR_TAG                    0x02
#define VIEWING_CARD_CONFIG_DESCRIPTOR_TAG          0x03
#define SYSTEM_CONFIG_DESCRIPTOR_TAG                0x04
#define VERIFIER_CONFIG_DESCRIPTOR_TAG   			0x05
#define SUBSCRIBER_CONFIG_DESCRIPTOR_TAG			0x06
#define USER_PARAMETER_UPDATE_DESCRIPTOR_TAG    	0x07
#define OSD_MSG_DESCRIPTOR_TAG						0x08
#define APP_ID_DESCRIPTOR_TAG  				        0x09
#define FECM_KEY_DESCRIPTOR_TAG  				    0x0A
#define DATA_SOURCE_DESCRIPTOR_TAG  				0x0B
#define SERVICE_IDENTIFIER_DESCRIPTOR_TAG			0x0C
#define STREAM_REFERENCE_DESCRIPTOR_TAG				0x0D
#define PPV_CONFIG_DESCRIPTOR_TAG  			        0x0E
#define CA_EVENT_STATUS_DESCRIPTOR_TAG  			0x0F
#define SI_INFO_DESCRIPTOR_TAG  			        0x10
#define REASON_FOR_CW_DESCRIPTOR_TAG				0x11
#define VIEWING_PROBLEMS_DESCRIPTOR_TAG				0x12
#define NUM_PURCHASE_OPTIONS_DESCRIPTOR_TAG     	0x13
#define PURCHASE_OPTION_DATA_DESCRIPTOR_TAG			0x14
#define PURCHASE_PROBLEMS_DESCRIPTOR_TAG			0x15
#define COST_DESCRIPTOR_TAG     				    0x16
#define COST_LIMIT_PROBLEM_DESCRIPTOR_TAG			0x17
#define METADATA_DESCRIPTOR_TAG     				0x18
#define PURCHASE_INFO_DESCRIPTOR_TAG                0x19
#define IPPV_SLOT_DESCRIPTOR_TAG					0x1A
#define CARD_SLOT_UPDATE_DESCRIPTOR_TAG     		0x1B
#define EMAIL_STATUS_DESCRIPTOR_TAG      			0x1C
#define CALLBACK_STATUS_DESCRIPTOR_TAG      		0x1D
#define CHAINING_STATUS_DESCRIPTOR_TAG      		0x1E
#define ACCOUNT_SLOT_DESCRIPTOR_TAG 				0x1F
#define BONUS_POINTS_DESCRIPTOR_TAG					0x20
#define IPPV_RECORD_HANDLE_DESCRIPTOR_TAG			0x21
#define SUBSCRIPTION_SLOT_DESCRIPTOR_TAG			0x22
#define PURCHASE_OPTION_NUMBER_DESCRIPTOR_TAG   0x23
#define LIMIT_PROPERTIES_DESCRIPTOR_TAG         0x24
#define USER_PIN_DESCRIPTOR_TAG                 0x25
#define EMAIL_RECORD_DESCRIPTOR_TAG                 	0x26
#define STREAM_OPERATION_DESCRIPTOR_TAG             	0x27
#define RECORDING_STATUS_DESCRIPTOR_TAG             	0x28
#define RENT_OPTION_DATA_DESCRIPTOR_TAG             	0x29
#define TIME_BLACKOUT_DESCRIPTOR_TAG                	0x2A
#define NOTIFICATION_DESCRIPTOR_TAG                 	0x2B
#define PIN_CODE_CERTIFICATE_DESCRIPTOR_TAG    		 	0x2C
#define PIN_CODE_CERTIFICATE_REQUEST_DESCRIPTOR_TAG	0x2D
#define DATA_TO_EPG_DESCRIPTOR_TAG							0x2E
#define CCI_DESCRIPTOR_TAG                            0x2F
#define RATING_LEVEL_DESCRIPTOR_TAG                   0x30
#define PURCHASE_ACTION_REQUEST_ID_DESCRIPTOR_TAG     0x31

/********************************************************************************/
/*                            RETURN CODES                                      */
/********************************************************************************/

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
  INSUFFICIENT_BUFFER,
  WRONG_CARD_ID,
  WRONG_CUSTOMER_ID,
  WRONG_LANGUAGE
};

#endif /* H_O_CA_API */



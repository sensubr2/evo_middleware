/****************************************************************************/
/* N3T309.L                                                                 */
/* --------                                                                 */
/* iVerifier Interactive Application API                                    */
/*                                                                          */
/* All functions and data types in this file are intended to support        */
/* N3-T309 Release L interface between the Verifier and interactive         */
/* applications.                                                            */
/*                                                                          */
/****************************************************************************/

#ifndef H_N3T309
#define H_N3T309

#ifdef __cplusplus
extern "C" {
#endif

/********************************************************************************/
/*                          iVideoguard Configuration                           */
/********************************************************************************/

/* Define list of functionality.. */
enum
{
	IVG_CA_FOR_ITV_SUPPORT = 1,
	IVG_INDIVIDUALIZATION_SUPPORT,
	IVG_STORE_AND_FORWARD_SUPPORT,
    IVG_BMAIL_SUPPORT,
    IVG_BNS_SUPPORT
};

/* Define property values.. */
#define IVG_SUPPORTED     0x01
#define IVG_NOT_SUPPORTED 0x00

/* Called to query set of iVideoguard functionality supported.. */
int iVG_GetIvgCapabilities (int            property_id,
                            int           *property_value_length,
                            unsigned char *property_value);

/********************************************************************************/
/*                            CA for ITV API                                    */
/********************************************************************************/

/* List of events */
#define IVG_EV_CA_STATUS              0x200
#define IVG_EV_CHANGE_IN_EMAIL_STATUS 0x201


/* List of properties for iVG_GetCaProperties and iVG_GetPurchaseInfo routines */
enum
{
  IVG_CA_STATUS,
  IVG_SERVICE_REFERENCE,
  IVG_STREAM_REFERENCE,
  IVG_IS_SERVICE_AUTHORIZED,
  IVG_IS_CARD_PROBLEM,
  IVG_IS_RATING_LIMIT_EXCEEDED,
  IVG_IS_PURCHASE_INFO_AVAILABLE,
  IVG_NUM_PURCHASE_OPTIONS,
  IVG_ENTITLEMENT_TYPE,
  IVG_PURCHASE_STATUS,
  IVG_IS_CREDIT_LIMIT_EXCEEDED,
  IVG_IS_SPENDING_LIMIT_EXCEEDED,
  IVG_PRICE,
  IVG_SVOD_PRE_VALIDATION_STATUS,
  IVG_SVOD_POST_VALIDATION_STATUS,
  IVG_CA_OSD_NUMBER,
  IVG_STREAM_OPERATION,
  IVG_X_CONNECTION,
  IVG_RENTAL_INFO,
  IVG_EXPIRATION_DATE
};

/* IVG_CA_STATUS values */
enum
{
  IVG_CA_ACCESS_ALLOWED,
  IVG_CA_ACCESS_NOT_ALLOWED,
  IVG_CA_NEGOTIABLE_ACCESS
};

/* IVG_IS_SERVICE_AUTHORIZED values */
enum
{
  IVG_AUTHORIZED_SERVICE,
  IVG_NOT_AUTHORIZED_SERVICE
};

/* IVG_IS_CARD_PROBLEM values */
enum
{
  IVG_CARD_OK,
  IVG_CARD_REMOVED,
  IVG_CARD_INITIALIZING,
  IVG_WRONG_CARD,
  IVG_CARD_FAILED
};

/* IVG_IS_RATING_LIMIT_EXCEEDED values */
enum
{
  IVG_NO_LIMIT_PROBLEM,
  IVG_RATING_LIMIT_EXCEEDED,
  IVG_CREDIT_LIMIT_EXCEEDED,
  IVG_SPENDING_LIMIT_EXCEEDED,
  IVG_CUMMULATIVE_SPENDING_LIMIT_EXCEEDED
};

/* IVG_IS_PURCHASE_INFO_AVAILABLE values */
enum
{
  IVG_NO_PURCHASE_INFO,
  IVG_PURCHASE_INFO_AVAILABLE
};

/* IVG_SVOD_PRE_VALIDATION_STATUS and IVG_SVOD_POST_VALIDATION_STATUS values */
enum
{
  IVG_SVOD_ACCESS_ALLOWED,
  IVG_ACCESS_BLOCKED_FOR_BASIC_SVOD,
  IVG_NOT_AUTHORIZED_FOR_THIS_SVOD,
  IVG_SVOD_AUTHORIZATION_MISMATCH,
  IVG_SVOD_CARD_ID_MISMATCH,
  IVG_SVOD_GENERAL_PROBLEM
};


/* STREAM OPERATION values */
enum
{
   IVG_CA_OP_PLAY_LIVE,
   IVG_CA_OP_RECORD,
   IVG_CA_OP_PLAY_BACK,
   IVG_CA_OP_PREPARE_PLAY_LIVE,
   IVG_CA_OP_PLAY_PREENCRYPTED_VOD
};
/* For the iVG_SetApplicationCapabilities */
enum
{
   IVG_CA_STATUS_OF_CURRENT_EVENT,
   IVG_BMAIL_STATUS_CHANGE_EVENT,
   IVG_USER_PROFILE_CHANGE_EVENT
};
enum
{
   IVG_NOT_ENABLED,
   IVG_ENABLED
};
int iVG_SetApplicationCapabilities (char          *app_id_desc,
                                    int            property_id,
                                    int            property_value_length,
                                    unsigned char *prperty_value );

int iVG_GetCaProperties (unsigned long  request_handle,
                         int            property_id,
                         int           *property_value_length,
                         unsigned char *property_value);

int iVG_GetAllCaStatuses (int *num_ca_events);

int iVG_QueryCaCondition (unsigned char *ca_data,
                          unsigned char *ca_data_id,
                          unsigned char *service_ref,
                          unsigned char *stream_reference,
                          unsigned long *request_handle,
                          unsigned char *auxiliary_data);

int iVG_QueryCACondition (char          *app_id_desc,
                          unsigned char *ca_data,
                          unsigned char *ca_data_id,
                          unsigned long *request_handle,
                          unsigned char *auxiliary_data);

int iVG_SetConfigObject  (char *app_id_desc,
                          unsigned char *config_object);


/********************************************************************************/
/*                            Limits API                                        */
/********************************************************************************/

#define IVG_OVERRIDE      1
#define IVG_NOT_OVERRIDE  0

int iVG_OverrideLimits (unsigned char   *pin_code,
                        unsigned char    override);

int iVG_CheckPIN       (unsigned char    user_id,
                        unsigned char   *pin_code,
                        unsigned long    flags);

int iVG_SetUserPIN ( unsigned char user_id,
		             unsigned char *current_pin_code,
                     unsigned char *new_pin_code,
					 unsigned long flags );

/********************************************************************************/
/*                            Purchase API                                      */
/********************************************************************************/
enum
{
  IVG_PAY_PER_VIEW

};
/* Entitlement type values */
enum
{
  IVG_PPV_REGULAR,
  IVG_PPV_XTV,
  IVG_ISU_PURCHASE
};

/* Extended Entitlement type values */
enum
{
  IVG_NOT_RENTAL,
  IVG_RENTAL
};


/* purchase_response values */
enum
{
  IVG_PURCHASE_SUCCESS,
  IVG_PURCHASE_FAIL
};

/* purchase_status allowed values */
enum
{
  IVG_PURCHASE_ALLOWED,
  IVG_PURCHASE_NOT_ALLOWED,
  IVG_PURCHASE_NEGOTIABLE
};

int iVG_GetPurchaseInfo (unsigned long  request_handle,
                         int            option_num,
                         int            property_id,
                         int           *property_value_length,
                         unsigned char *property_value);

int iVG_PurchaseRequest (unsigned long  request_handle,
                         int            option_num,
                         unsigned char *purchase_info,
                         unsigned char *purchase_response,
                         unsigned char *purchase_slot);


/********************************************************************************/
/*                            Individualization API                             */
/********************************************************************************/

/* Define pre-defined properties.. */
enum
{
	IVG_PROPERTY_CARD_ID = 1,
	IVG_PROPERTY_SUBSCRIBER_ID,
	IVG_PROPERTY_ZIPCODE,
	IVG_PROPERTY_COUNTRY_CODE,
	IVG_PROPERTY_REGION_BITS,
	IVG_PROPERTY_RATING_LEVEL,
    IVG_PROPERTY_CARD_ID_CHECK_DIGIT,
    IVG_PROPERTY_SPENDING_LIMIT,
    IVG_PROPERTY_STB_ID,
    IVG_PROPERTY_LOCK_STATUS,
    IVG_PROPERTY_CAS_ID,
    IVG_PROPERTY_CURRENCY,
    IVG_PROPERTY_CARD_STATUS,
	IVG_PROPERTY_VERIFIER_VERSION_STRING,
	IVG_PROPERTY_SI_FILTER,
    IVG_PROPERTY_XTV_SUBSCRIBER
};

/* Define pre-defined lock status.. */
enum
{
  IVG_SYSTEM_LOCKED ,
  IVG_SYSTEM_UNLOCKED
};

/* Define predefined xtv subscription values.. */
enum
{
  IVG_XTV_SUBSCRIBER ,
  IVG_NOT_XTV_SUBSCRIBER
};

/* To query the application profile in the STB.. */
#ifndef PHASE4_API_SUPPORT
int iVG_GetUserProfile (char          *app_id_desc,
                        unsigned char *application_permission,
                        int            property_id,
                        int           *property_value_length,
                        unsigned char *property_value);
#else
   int iVG_GetUserProfile ( unsigned char *application_permission,
                            int           property_id,
                            int           *property_value_length,
                            unsigned char *property_value );
#endif

int iVG_GetUserProfileURI ( char            *app_id_desc,
                            unsigned char *application_permission,
                            unsigned char *uri,
                            int             *property_value_length,
                            unsigned char   *property_value);
                            
/********************************************************************************/
/*                                 Bmail API                                    */
/********************************************************************************/
#ifndef PHASE4_API_SUPPORT
 int iVG_Bmail_GetNumEmailMsg (char          *app_id_desc,
                               unsigned char *application_permission,
                               int           *num_unread_email,
                               int           *total_num_of_email,
                               unsigned long *email_status_handle);
#else
 int iVG_Bmail_GetNumEmailMsg ( unsigned char *application_permission,
                                int           *num_unread_email,
                                int           *total_num_of_email,
                                unsigned long *email_status_handle );
#endif

#ifndef PHASE4_API_SUPPORT
 int iVG_Bmail_GetEmailProperties (char          *app_id_desc,
                                   unsigned char *application_permission,
                                   unsigned long *email_status_handle,
                                   int            message_index,
                                   int           *email_record_size,
                                   char          *email_record);
#else
 int iVG_Bmail_GetEmailProperties ( unsigned char *application_permission,
                                    unsigned long *email_status_handle,
                                    int            message_index,
                                    int           *email_record_size,
                                    char          *email_record );
#endif

#ifndef PHASE4_API_SUPPORT
 int iVG_Bmail_GetEmailText (char          *app_id_desc,
                             unsigned char *application_permission,
                             unsigned long *email_status_handle,
                             int            email_id,
                             unsigned long  text_offset,
                             unsigned long  text_length,
                             void          *email_text);
#else
int iVG_Bmail_GetEmailText ( unsigned char *application_permission,
                             unsigned long *email_status_handle,
                             int            email_id,
                             unsigned long  text_offset,
                             unsigned long  text_length,
                             void          *email_text );
#endif

#ifndef PHASE4_API_SUPPORT
 int iVG_Bmail_DeleteEmail (char          *app_id_desc,
                            unsigned char *application_permission,
                            int            email_id);
#else
 int iVG_Bmail_DeleteEmail ( unsigned char *application_permission,
                             int            email_id );
#endif

#ifndef PHASE4_API_SUPPORT
 int iVG_Bmail_MarkEmailAsRead (char          *app_id_desc,
                                unsigned char *application_permission,
                                int            email_id);
#else
int iVG_Bmail_MarkEmailAsRead ( unsigned char *application_permission,
                                int            email_id );
#endif

/********************************************************************************/
/*                         Return Status Codes                                  */
/********************************************************************************/

enum
{
	IVG_STATUS_OK = 0,
	IVG_STATUS_ACTION_FAILED,
	IVG_STATUS_INVALID_PARAMETERS,
	IVG_STATUS_INSUFFICIENT_BUFFER_SIZE,
	IVG_STATUS_INFO_NOT_AVAILABLE,
	IVG_STATUS_ACCESS_DENIED,
	IVG_STATUS_INVALID_PIN,
	IVG_INVALID_MAIL_MESSAGE_NUMBER,
	IVG_INSUFFICIENT_BUFFER,
	IVG_INVALID_EMAIL_STATUS_HANDLE,
	IVG_UNDELETABLE_EMAIL,
    IVG_BMAIL_DATABASE_LOCKED,
    IVG_STATUS_INVALID_USER_ID,
    IVG_STATUS_INVALID_FLAGS,
    IVG_STATUS_CARD_ERROR,
    IVG_STATUS_DATA_NOT_FOUND,
    IVG_STATUS_NO_CONFIG_OBJECT,
    IVG_STATUS_AMBIGUOUS_URI,
    IVG_STATUS_PIN_TRIES_EXCEEDED
};


typedef struct ivg_event_payload_data
{
 unsigned long request_handle;
} IVG_EVENT_PAYLOAD_DATA;

#ifdef __cplusplus
}
#endif

#endif    /* #ifndef H_N3T309 */


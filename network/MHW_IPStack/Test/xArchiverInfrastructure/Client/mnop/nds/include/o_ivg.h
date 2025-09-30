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
 * File: o_ivg.h
 * All functions and data types in this file are intended to support
 * N3-T309 Release G interface between the Verifier and interactive
 * applications.
 * ---------------------------------------------------------------------------
 */

#ifndef H_O_IVG
#define H_O_IVG

enum
{
    IVG_CA_FOR_ITV_SUPPORT = 1,
    IVG_INDIVIDUALIZATION_SUPPORT,
    IVG_STORE_AND_FORWARD_SUPPORT,
    IVG_BMAIL_SUPPORT,
    BROADCAST_NOTIFICATIONS_SUPPORT
};

/* Events area */
#define CA20_BASE_CA_EVENT                0x00008000
#define CA_IVG_EV_CA_STATUS              (CA20_BASE_CA_EVENT + 0x200)
#define IVG_EV_CHANGE_IN_EMAIL_STATUS    (CA20_BASE_CA_EVENT + 0x201)


/* N3-T309 area */
/* Define property values.. */
#define IVG_SUPPORTED     0x01
#define IVG_NOT_SUPPORTED 0x00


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
  IVG_NUMBER_OF_PPU_UNITS,
  IVG_SVOD_PRE_VALIDATION_STATUS,
  IVG_SVOD_POST_VALIDATION_STATUS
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


#define IVG_OVERRIDE      1
#define IVG_NOT_OVERRIDE  0

/* purchase_info action values */
enum
{
  IVG_PAY_PER_VIEW,
  IVG_PAY_PER_USE
};

/* purchase_response values */
enum
{
  IVG_PURCHASE_SUCCESS,
  IVG_PURCHASE_FAIL
};

/* purchase allowed values */
enum
{
  IVG_PURCHASE_ALLOWED,
  IVG_PURCHASE_NOT_ALLOWED,
  IVG_PURCHASE_NEGOTIABLE
};


/* Define pre-defined properties.. */
enum
{
	IVG_PROPERTY_CARD_ID = 1,
	IVG_PROPERTY_SUBSCRIBER_ID,
	IVG_PROPERTY_ZIPCODE,
	IVG_PROPERTY_COUNTRY_CODE,
	IVG_PROPERTY_REGION_BITS,
	IVG_PROPERTY_RATING_LEVEL
};

/********************************************************************************/
/*                                 Bmail area                                    */
/********************************************************************************/
extern int O_iVG_Bmail_GetNumEmailMsg     ( unsigned char *application_permission,int *num_unread_email,int *total_num_of_email,
                                            unsigned long *email_status_handle);
extern int O_iVG_Bmail_GetEmailProperties ( unsigned char *application_permission,unsigned long *email_status_handle,
                                            int message_index,int *email_record_size,char *email_record);
extern int O_iVG_Bmail_GetEmailText       ( unsigned char *application_permission,unsigned long *email_status_handle,int email_id,
                                            unsigned long text_offset,unsigned long  text_length,void  *email_text);
extern int O_iVG_Bmail_DeleteEmail        ( unsigned char *application_permission,int  email_id);
extern int O_iVG_Bmail_MarkEmailAsRead    ( unsigned char *application_permission,int email_id);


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
	IVG_BMAIL_DATABASE_LOCKED
};


 extern int O_iVG_GetIvgCapabilities   ( int property_id,int *property_value_length,unsigned char *property_value);
 extern int O_iVG_GetCaProperties      ( unsigned long  request_handle, int property_id, int *property_value_length,
                                         unsigned char *property_value) ;
 extern int O_iVG_GetAllCaStatuses     ( int *num_ca_events );
 extern int O_iVG_OverrideLimits       ( unsigned char *pin_code, unsigned char override);
 extern int O_iVG_GetUserProfile       ( unsigned char *application_permission, int property_id, int *property_value_length,
                                         unsigned char *property_value) ;
 extern int O_iVG_GetPurchaseInfo      ( unsigned long  request_handle, int option_num , int property_id,
                                         int *property_value_length, unsigned char *property_value );
 extern int O_iVG_PurchaseRequest      ( unsigned long  request_handle, int option_num , unsigned char *purchase_info,
                                         unsigned char *purchase_response, unsigned char *purchase_slot );
 extern int O_iVG_QueryCaCondition     ( unsigned char *ca_data, unsigned char *ca_data_id, unsigned char *service_ref,
                                         unsigned char *stream_reference , unsigned long *request_handle, unsigned char *auxiliary_data);



/* SSF API area */

/* MEDIA TYPES */
enum {
	SSF_DEFAULT_MEDIA_TYPE,
	SSF_RAM	,
	SSF_NVRAM,
	SSF_FLASH,
	SSF_vSMART_CARD,
	SSF_iSMART_CARD,
	SSF_HDISK
};

/* FILE OPEN MODES */
enum{
	SSF_OPEN_EXISTING,
	SSF_OPEN_ALWAYS,
	SSF_CREATE_NEW,
	SSF_CREATE_ALWAYS
};


/* FILE CLOSE MODES */
enum{
	SSF_CLOSE,
	SSF_CLOSE_AND_DELETE
};
/* FILE SEEK CONSTANTS */
enum {
	SSF_SEEK_SET,
	SSF_SEEK_CUR,
	SSF_SEEK_END
};


/* FILE FORWARD MODES */
enum{
	SSF_MODE_UNCHANGED,
	SSF_DO_FORWARD,
	SSF_DO_NOT_FORWARD
};

/* FILE FORWARD FLAGS */
enum{
	SSF_FLAGS_UNCHANGED,
	SSF_DELETE_DATA_AFTER_FORWARD,
	SSF_DELETE_FILE_AFTER_FORWARD
};

/* FILE FORWARD STATUS */
enum{
	SSF_FORWARD_DONE,
	SSF_FORWARD_FAILED,
	SSF_FORWARD_PENDING,
	SSF_FORWARD_NOT_REQUIRED
};

/* connection window override descriptor */
#define SSF_TIME_UNCHANGED	0xFFFFFFFF


extern int O_SsfApi_Open				(char *file_name, int mode, int media_type, int *file_handle);
extern int O_SsfApi_SetCertificate		(int file_handle, void *certificate);
extern int O_SsfApi_SetEncryptionKey	(int file_handle, char *encryption_key, int encryption_key_length);
extern int O_SsfApi_Seek				(int file_handle, int offset, int origin);
extern int O_SsfApi_Tell				(int file_handle, int *offset);
extern int O_SsfApi_Write				(int file_handle, char *data, int data_length);
extern int O_SsfApi_Read				(int file_handle, char *data, int *data_length);
extern int O_SsfApi_Cut					(int file_handle, int data_length);
extern int O_SsfApi_Flush				(int file_handle);
extern int O_SsfApi_Close				(int file_handle, int mode);
extern int O_SsfApi_GetFileSize			(int file_handle, int *size);
extern int O_SsfApi_Delete				(char *name, int media_type, void *certificate);

/* Secure media API extensions */
extern int O_SsfApi_OverrideStoreParams	(int file_handle, char *descriptor);
extern int O_SsfApi_GetFreeSpace			(int file_handle, int *size);

/*	Secure forward API extensions */
extern int O_SsfApi_OverrideForwardParams(int file_handle, char *descriptor);
extern int O_SsfApi_SetForwardMode			(int file_handle, int mode, int flags);
extern int O_SsfApi_GetForwardStatus		(char *name, int media_type, void *certificate, int *status);
extern int O_SsfApi_RequestImmediateForward (char *name, int media_type, void *certificate, int rand_depth);


/* SSFAPI Return Values */
enum
{
	SSFAPI_OK,
	SSFAPI_MEDIA_IS_NOT_SUPPORTED,
	SSFAPI_OUT_OF_RESOURCES,
 	SSFAPI_BAD_CERTIFICATE,
	SSFAPI_INVALID_ENCRYPTION_KEY,
	SSFAPI_INSUFFICIENT_RIGHTS,
	SSFAPI_FILE_ALREADY_EXISTS,
	SSFAPI_FILE_IS_ALREADY_OPENED,
	SSFAPI_FILE_NOT_FOUND,
	SSFAPI_BAD_ARGUMENT,
	SSFAPI_ERROR
};

/* Third party security (N2-T034) area */

#define MAX_RANDOM_LENGTH			256
#define MAX_MODULUS_LENGTH			128
#define MIN_MODULUS_LENGTH			64

/* Generate random number. Maximum length is 256 bytes */
extern unsigned short O_ApSec_GetRandom (unsigned char *random_buf, unsigned short random_len);

/* Perform Modular Exponentiation. Maximum len is 128 bytes */
extern unsigned short O_ApSec_ExpMod (unsigned char *modulus, unsigned short modulus_len, unsigned char *base, unsigned char *exponent, unsigned char *result);

#define MD5HASHLENGTH		16

/* Produce MD5 hash value. Minimum key length is 8 bytes, The result is 16 bytes. */
extern unsigned short O_ApSec_Md5Hash (unsigned char *key, unsigned long key_len, unsigned char *data, unsigned long data_len, unsigned char *result);

#define DES_KEY_SIZE				8
#define TRIPLE_DES_KEY_SIZE			16

typedef enum {
	ENCRYPT,
	DECRYPT
}ENCDEC;

/* Encrypt/Decrypt using DES and Triple-DES. The key length is 8 bytes for DES, and 16 bytes for Triple-DES */
extern unsigned short O_ApSec_EncDecDES (unsigned char *key, unsigned short key_len, unsigned char *data, unsigned long data_len, ENCDEC ed);

/* Encrypt/Decrypt using AES (Rijndael) with 16, 24 and 32 bytes keys and CBC with initial vector zero. */
/*extern unsigned short O_ApSec_EncDecAES (unsigned char *key, unsigned short key_len, unsigned char *data, unsigned long data_len, ENCDEC ed);*/

enum {
	THP_OK,
	THP_REQUEST_TOO_LONG,
	THP_INVALID_MODULUS,
	THP_MODULUS_TOO_SMALL,
	THP_BAD_KEY_LEN
};

/* Broadcast Notifications area */


#define BROADCAST_NOTIFICATION_ARRIVED			(CA20_BASE_CA_EVENT + 0x0300 + 0)
#define BROADCAST_NOTIFICATION_UPDATE           (CA20_BASE_CA_EVENT + 0x0300 + 1)
#define BROADCAST_NOTIFICATION_DELETED          (CA20_BASE_CA_EVENT + 0x0300 + 2)

int O_NL_GetBroadcastNotificationPayloadLength ( unsigned long handle, int *payload_length );
int O_NL_GetBroadcastNotificationPayload ( unsigned long handle, int buf_size, int *data_length, char *data_buffer );
int O_NL_GetNumBroadcastNotifications ( int *num_notifications );
int O_NL_GetBroadcastNotificationHandles ( int *num_items, unsigned long *handles );
int O_NL_MarkBroadcastNotification ( unsigned long handle, int mark_type, unsigned long mark_value );
int O_NL_SetConfigurationParameter ( char *config_desc );

/* Return code values */
#define NL_OK							0
#define NL_INVALID_HANDLE				1
#define NL_BUFFER_TOO_SMALL				2
#define NL_INVALID_MARK_TYPE			3
#define NL_UNKNOWN_MARK_VALUE			4
#define NL_UNKNOWN_DESCRIPTOR			5
#define NL_LIBRARY_DISABLED				32
#define NL_ACCESS_DECLINED				(-1)

/* Mark type definition */
#define SYSTEM_MARK		0
#define CUSTOM_MARK		1

/* System mark bit flags */
#define NL_SYSMARK_NEW_NOTIFICATION				0x00000002
#define NL_SYSMARK_UPDATED_NOTIFICATION			0x00000004
#define NL_SYSMARK_DELETED_NOTIFICATION			0x00000008
#define NL_SYSMARK_UNDER_IPA_NOTIFICATION		0x00000010
#define NL_SYSMARK_SHOWN_TO_USER_NOTIFICATION	0x00000020

/* Notification mark actions */
#define NOTIFICATION_PROCESSED		0
#define DELETE_NOTIFICATION			1
#define REMOVE_NOTIFICATION			2
#define UNDER_IPA_CONTROL			3
#define SHOWN_TO_SUBSCRIBER			4

/* Configuration Descriptor tags */
#define NL_LED_CONFIG_DESCRIPTOR			0x20
#define NL_LIBRARY_CONTROL_DESCRIPTOR		0x21

/* Event Payload Descriptor tags */
#define NL_CONTENT_PROVIDER_DESCRIPTOR		0x10
#define NL_USER_NAME_DESCRIPTOR				0x11
#define NL_USER_DATA_DESCRIPTOR				0x12
#define NL_MARK_DESCRIPTOR					0x13
#define NL_TIME_STAMP_DESCRIPTOR			0x14



#endif /* H_O_IVG */





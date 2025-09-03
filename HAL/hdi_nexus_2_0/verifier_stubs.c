
#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "apisienq.h"
#include "hditype.h"
#include "n3t044.h"
#include "n3t008.h"

/* Verifier Stubs */
void CDI_Init(void)
{
    return;
}

NDS_STATUS X_SetStandbyStatus(NDS_BYTE standby_status)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

/* aychella/17Dec2018 - For testing */
#if 0
NDS_STATUS X_InitVerifier (NDS_USHORT ird_software_version, NDS_ULONG *ver_version)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS X_RunVerifier (void)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS X_ServiceComponentInfo (NDS_ULONG x_connection, NDS_ULONG data_destination_handle,
                                   X_APP_ID app, X_SERVICE_REF service,
                                   NDS_ULONG stream_number, NDS_ULONG stream_type,
                                   STREAM_OPERATION operation,
                                   STREAM_ACTION action,
                                   X_ES_DESCRIPTOR *es_description)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS X_CATInvalid (NDS_ULONG x_connection)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS X_NewCATDescriptor(NDS_ULONG x_connection, X_CA_DESCRIPTOR *ca_descriptor)
{
    return (FEATURE_NOT_IMPLEMENTED);
}
#endif /* #if 0 */

NDS_STATUS ReturnPath_Notify(NDS_ULONG connection, NDS_BYTE event, NDS_ULONG descriptor)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_EnumerateCaEventStatus (unsigned char *app_id, int *num_events)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS CaApi_CancelMessage (unsigned long message_handle)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_SetCustomerId (int customer_id)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_GetCaDiagData( unsigned char *diag_data, unsigned short *card_sw_version)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_GetCurrentLanguage (unsigned char *ca_ird_language)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_SetCurrentLanguage (unsigned char ca_ird_language)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

/* aychella/17Dec2018 - For testing */
#if 0
NDS_STATUS  CaApi_ReadRegionBytes (unsigned char action, int region_block, int *number_of_region_blocks,
                                   int *region_block_length, unsigned char *region_data)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_GetCaEventPayloadLength (unsigned long event_id, unsigned long payload_handle,
                                           int *data_length)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_GetCaEventPayload (unsigned long event_id, unsigned long payload_handle,
                                     int buf_size, int *data_length, unsigned char *data_buffer)
{
    return (FEATURE_NOT_IMPLEMENTED);
}
#endif /* #if 0 */

NDS_STATUS  CaApi_ReadCardSlot (int slot_number, unsigned char slot_type, unsigned char *slot)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_CancelPurchase (unsigned char *card_id, unsigned char *ippv_record_handle_descriptor)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_PurchaseAction (unsigned char *app_id, unsigned char *data_source, unsigned char *service,
                                  unsigned char *stream_reference, unsigned char *purchase_info,
                                  unsigned char *fecm_key, unsigned char *fecm, unsigned char *auxiliary_data)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_GetNumPinTriesLeft(unsigned char *num_pin)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_SetSafetyPreferences(unsigned short flags, unsigned char num_pins, unsigned short freeze_time)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_GetLimitProperties (int limit_block, unsigned char requested_limit_id, unsigned char *limit)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_GetLimitValue (unsigned char user_id, unsigned char *user_pin, unsigned char *master_pin, unsigned char limit_id, unsigned char value_len, void *limit_value)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_SetLimitValue (unsigned char user_id, unsigned char *master_pin, unsigned char limit_id, unsigned char value_len, void *limit_value)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_GetLockStatus (unsigned char *lock_mode, unsigned char *pin_status)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_SetTemporaryUnlock (unsigned char *master_pin, unsigned char temp_unlock)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_SetUserPin (unsigned char user_id, unsigned char *old_pin, unsigned char *master_pin,
                              unsigned char *new_pin)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_SetLockMode (unsigned char *master_pin, unsigned char lock_mode)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_GetUserLimitConfig (int *num_users, int *num_limits, int *limit_properties_desc_len)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_SetCurrentUser (unsigned char user_id,  unsigned char *user_pin)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS FingerprintCanceled (REASON reason)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS GetFingerprintDelay (NDS_BYTE algorithm_id, NDS_USHORT *delay)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS CaApi_CardChaining  (void)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_MarkEmailAsRead (unsigned short email_id)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_DeleteEmail (unsigned short email_id)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS CaApi_GetEmailText(unsigned long request_handle, unsigned long master_pin,
                              unsigned short email_id, unsigned long text_offset,
                              unsigned long text_length, void *email_text)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS CaApi_GetEmailProperties (unsigned long request_handle, int message_index,
                                     char *email_record_size, char *email_record)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS CaApi_GetNumEmailMsg (int request_type, unsigned char *num_unread_email,
                                 unsigned char *total_num_emails, unsigned long request_handle)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_UnlockEmailDB (unsigned long request_handle)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_LockEmailDB (int action, unsigned long lock_parameter, unsigned long *request_handle)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVGN_DetachResource     (int type, char *app_id_desc)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVGN_AttachResource     (int type, char *app_id_desc, char *resource)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_GetIvgCapabilities (int            property_id,
                            int           *property_value_length,
                            unsigned char *property_value)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_GetUserProfileURI ( char            *app_id_desc,
                            unsigned char *application_permission,
                            unsigned char *uri,
                            int             *property_value_length,
                            unsigned char   *property_value)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_QueryCACondition (char          *app_id_desc,
                          unsigned char *ca_data,
                          unsigned char *ca_data_id,
                          unsigned long *request_handle,
                          unsigned char *auxiliary_data)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_GetAllCaStatuses (int *num_ca_events)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_GetPurchaseInfo (unsigned long  request_handle,
                         int            option_num,
                         int            property_id,
                         int           *property_value_length,
                         unsigned char *property_value)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_OverrideLimits (unsigned char   *pin_code,
                        unsigned char    override)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_PurchaseRequest (unsigned long  request_handle,
                         int            option_num,
                         unsigned char *purchase_info,
                         unsigned char *purchase_response,
                         unsigned char *purchase_slot)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_CheckPIN       (unsigned char    user_id,
                        unsigned char   *pin_code,
                        unsigned long    flags)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_GetCaProperties (unsigned long  request_handle,
                         int            property_id,
                         int           *property_value_length,
                         unsigned char *property_value)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS  CaApi_DoCallback (unsigned long request_tag, unsigned char callback_type, int data_length, void *data)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

NDS_STATUS CaApi_GetCaApiVersion( unsigned short *ca_api_version)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

#ifndef PHASE4_API_SUPPORT
int iVG_GetUserProfile (char          *app_id_desc,
                        unsigned char *application_permission,
                        int            property_id,
                        int           *property_value_length,
                        unsigned char *property_value)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_Bmail_MarkEmailAsRead (char          *app_id_desc,
                                unsigned char *application_permission,
                                int            email_id)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_Bmail_DeleteEmail (char          *app_id_desc,
                            unsigned char *application_permission,
                            int            email_id)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_Bmail_GetEmailText (char          *app_id_desc,
                             unsigned char *application_permission,
                             unsigned long *email_status_handle,
                             int            email_id,
                             unsigned long  text_offset,
                             unsigned long  text_length,
                             void          *email_text)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_Bmail_GetEmailProperties (char          *app_id_desc,
                                   unsigned char *application_permission,
                                   unsigned long *email_status_handle,
                                   int            message_index,
                                   int           *email_record_size,
                                   char          *email_record)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_Bmail_GetNumEmailMsg (char          *app_id_desc,
                               unsigned char *application_permission,
                               int           *num_unread_email,
                               int           *total_num_of_email,
                               unsigned long *email_status_handle)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

#else
int iVG_GetUserProfile ( unsigned char *application_permission,
                            int           property_id,
                            int           *property_value_length,
                            unsigned char *property_value )
{
    return (FEATURE_NOT_IMPLEMENTED);
}
int iVG_Bmail_MarkEmailAsRead ( unsigned char *application_permission,
                                int            email_id )
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_Bmail_DeleteEmail ( unsigned char *application_permission,
                             int            email_id )
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_Bmail_GetEmailText ( unsigned char *application_permission,
                             unsigned long *email_status_handle,
                             int            email_id,
                             unsigned long  text_offset,
                             unsigned long  text_length,
                             void          *email_text )
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_Bmail_GetEmailProperties ( unsigned char *application_permission,
                                    unsigned long *email_status_handle,
                                    int            message_index,
                                    int           *email_record_size,
                                    char          *email_record )
{
    return (FEATURE_NOT_IMPLEMENTED);
}

int iVG_Bmail_GetNumEmailMsg ( unsigned char *application_permission,
                                int           *num_unread_email,
                                int           *total_num_of_email,
                                unsigned long *email_status_handle )
{
    return (FEATURE_NOT_IMPLEMENTED);
}
#endif
/* Verifier Stubs */



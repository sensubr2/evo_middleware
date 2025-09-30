/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaPpv.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  PPV header for NDS Jupiter N3T009 based CA Module
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.17  $$Author:   aravindan  $$Date:   Jul 05 2006 20:34:26  $
*
******************************************************************************/

#ifndef CAPPV_H
#define CAPPV_H

/**************
 *  defines   *
 **************/

#define MAX_COST_DESCS_SUPPORTED      (2)
#define MAX_VIEWING_PROBLEM_BYTES     (6)
#define MAX_VIEWING_LIMIT_BYTES       (4)
#define SERVICE_IDENTIFIER_LENGTH     (16)
#define DATETIME_LENGTH               (12)
/*FED: Final Expiry Date
 * FED_DATA_LENGTH = FED_DATE_LENGTH + FED_ADDITIONAL_LENGTH;
 */
#define FED_DATA_LENGTH               (15)
#define FED_DATE_LENGTH               (12)
#define FED_ADDITIONAL_LENGTH         (3)
#define FED_NUM_ADDITIONAL_INFO       (2)
#define FED_UNLIMITED_VALIDITY        (2)

#define INVALID_NETWORK_ID  0xFFFF
#define INVALID_FECM_REQUEST_ID (0)

/**************
 *  typedefs  *
 **************/

/**************
 *  structs   *
 **************/

/*The following structures shall be used for storing the Jupiter descriptor params
  (in native byte sex)*/

typedef struct jupiter_ppv_config
{
  USHORT number_of_ippv_records;
  USHORT ippv_record_length;
  USHORT number_of_sub_records;
  USHORT sub_record_length;
  USHORT number_of_account_slots;
  USHORT account_slot_length;
}JUPITER_PPV_CONFIG;

typedef struct jupiter_option_number
{
  UBYTE ca_module_status;
  UBYTE purchase_problem;
  UBYTE number_of_options;
}JUPITER_OPTION_NUMBER;

typedef struct jupiter_stream_id
{
  ULONG stream_number;
  ULONG stream_type;
}JUPITER_STREAM_ID;

typedef struct jupiter_event_status
{
  ULONG ca_condition_identifier;
  ULONG ca_service_id;
  UBYTE control_word_status;
  UBYTE extra_authorisation;
  UBYTE purchase_info;
  UBYTE master_slave_status;
}JUPITER_EVENT_STATUS;

typedef struct jupiter_reason_cw
{
  UBYTE entitlement_type;
  UBYTE slot_type;
  USHORT slot_number;
}JUPITER_REASON_CW;

typedef struct jupiter_event_problem
{
  UBYTE viewing_problems[MAX_VIEWING_PROBLEM_BYTES];
  UBYTE viewing_limits[MAX_VIEWING_LIMIT_BYTES];
  UBYTE ca_module_status;
  UBYTE num_problems;
  UBYTE num_limits;
}JUPITER_EVENT_PROBLEM;

typedef struct jupiter_option_data
{
  UBYTE entitlement_type;
  ULONG purchase_method;
  UBYTE expiration_date[DATETIME_LENGTH];
  ULONG ca_service_id;
  USHORT account_slot_id;
}JUPITER_OPTION_DATA;

typedef struct jupiter_option_problem
{
  UBYTE ca_module_status;
  UBYTE ca_status;
  UBYTE num_problems;
  UBYTE problems[MAX_VIEWING_PROBLEM_BYTES];
  UBYTE num_limits;
  UBYTE limits[MAX_VIEWING_LIMIT_BYTES];
}JUPITER_OPTION_PROBLEM;

typedef struct jupiter_cost
{
  UBYTE cost_type;
  ULONG cost;
  USHORT currency;
  UBYTE cost_problem;
  UBYTE cost_num_limits;
  UBYTE cost_limits[MAX_VIEWING_LIMIT_BYTES];
}JUPITER_COST;

typedef struct jupiter_cost_limit
{
  UBYTE cost_problem;
  UBYTE cost_num_limits;
  UBYTE cost_limits[MAX_VIEWING_LIMIT_BYTES];
}JUPITER_COST_LIMIT;

typedef struct jupiter_record_handle
{
  USHORT slot_number;
  ULONG ca_service_id;
}JUPITER_RECORD_HANDLE;


typedef struct jupiter_card_slot_update
{
  UBYTE slot_type;
  USHORT slot_number;
}JUPITER_CARD_SLOT_UPDATE;

typedef struct ca_verifier_status_event
{
  UBYTE service_id_buffer[16];
  JUPITER_STREAM_ID stream_id_desc;
  void *x_connection;
  JUPITER_EVENT_STATUS event_status_desc;
  JUPITER_REASON_CW reason_cw_desc;
  JUPITER_EVENT_PROBLEM problem_desc;
  BOOLEAN isEventQueued; /* Status to understand if Verifier status event is already processed and sent to appplication,
                                                true if needs to be queued for further processing else false */
}CA_VERIFIER_STATUS_EVENT;

/*   CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA is a superset of
   a) CA_EXTRA_PURCHASE_OPTION_DETAIL
   b) CA_EXTRA_PURCHASE_OPTION_DETAIL_EX
   c) CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV
   d) CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV
   e) CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA
   Structures.
   Treating this as general, thus defined as CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL */

typedef CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA         CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL;

/* CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID is a superset of
   a) CA_EXTRA_ACCOUNT_SLOT_DATA
   b) CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID
   Structures.
   Treating this as general, thus defined as CA_EXTRA_ACCOUNT_SLOT_DATA_GENERAL */

typedef CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID 	CA_EXTRA_ACCOUNT_SLOT_DATA_GENERAL;
typedef enum req_type
{
     ECM_BASED,
     FECM_BASED,
     PUR_BUNDLE_BASED
}REQ_TYPE;


typedef struct fed_info
{
    BOOLEAN fed_expiry_status;
    UBYTE final_expiry_date[FED_DATE_LENGTH];
    UBYTE additional_info[FED_ADDITIONAL_LENGTH];/*[0] = num_additional_info_bytes
                                                   [1] = Final expiry date control byte, as delivered by the broadcast system. Currently not in use.
                                                   [2] = Final expiry date status byte. (Bit 0 = 1 FED expired) (Bit 1 = 1 FED unlimited).
                                                 */
}FED_INFO;

/**************
 * prototypes *
 **************/

/*Interface Functions to Ca PPV API Handler  (CaPpvApi.c)*/
void CaInitPpv(void);
GCA_STATUS CaPpvEventGetFirstPurchaseOption(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, void *extra_info);
GCA_STATUS CaPpvEventGetNextPurchaseOption(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, void *extra_info);
GCA_STATUS CaPpvEventPurchase(const DVB_EVENT_REF *event_ref, TAG option_tag, TAG *account_tag, ULONG *problem, void *extra_info);
GCA_STATUS CaPpvEventCancelPurchase(TAG account_tag);
GCA_STATUS CaPpvEventReadFirstAccountSlot(UBYTE account_slot_type, TAG *account_tag, void *account_slot_data, void *extra_info);
GCA_STATUS CaPpvEventReadNextAccountSlot(UBYTE account_slot_type, TAG *account_tag, void *account_slot_data, void *extra_info);
GCA_STATUS CaPpvEventReadAccountSlotByTag(UBYTE account_slot_type, TAG account_tag, void *account_slot_data, void *extra_info);
GCA_STATUS CaPpvContentEnquiry(CA_PL_CONTENT_ENQUIRY *payload);
GCA_STATUS ResetECMSet(void);

/*Interface Functions to Ca PPV Jupiter OS Event Handler  (CaPpvEvH.c)*/
#ifndef VG_SESSION_SUPPORT
void CaPpvHandleEventStatus(ULONG payload_length, UBYTE *payload_ptr);
#endif /*VG_SESSION_SUPPORT*/
void CaPpvHandleConfigDescriptor(ULONG payload_length, UBYTE *payload_ptr);
void CaPpvHandlePurchaseFailed(ULONG payload_length, UBYTE *payload_ptr);
void CaPpvStorePurchaseOptionData(ULONG payload_length, UBYTE *payload_ptr, void *payload_tag);
GCA_STATUS CaPpvHandlePurchaseOptionData(ULONG payload_length, UBYTE *payload_ptr);
void CaPpvHandlePurchaseOptionsNumber(ULONG payload_length, UBYTE *payload_ptr);
void CaPpvHandleStoreIppvRecord(ULONG payload_length, UBYTE *payload_ptr);
void CaPpvHandleCardSlotUpdate(ULONG payload_length, UBYTE *payload_ptr);

/*Interface Fucntions to Table Handler*/
/*GCA_STATUS CaPpvExtractCurrencyId(USHORT *currency_id);*/



/*Internal Interface Functions to Ca PPV Jupiter OS Event Decoder  (CaPpvEvD.c)*/

/*void PpvDecodeEventRefChange(const DVB_EVENT_REF *event_ref);*/

void PpvDecodeServiceIdBuffer(UBYTE *service_id_buffer, DVB_EVENT_REF *event_ref);

void PpvDecodeReset(void* payload);

void PpvStartOptionsUpdateTimer(void);

void PpvCancelOptionsUpdateTimer(void);

void PpvDecodeConfigParams(JUPITER_PPV_CONFIG *config_desc);

GCA_STATUS PpvDecodeEventStatus(UBYTE *service_id_buffer,
                          JUPITER_STREAM_ID *stream_id_desc,
                          void *x_connection,
                          JUPITER_EVENT_STATUS *event_status_desc,
                          JUPITER_REASON_CW *reason_cw_desc,
                          JUPITER_EVENT_PROBLEM *problem_desc);

void PpvDecodeNumberOfPurchaseOptions(UBYTE *service_id_buffer,
                                      JUPITER_STREAM_ID *stream_id_desc,
                                      void *x_connection,
                                      JUPITER_OPTION_NUMBER *option_number_desc);

void PpvDecodePurchaseOptionData( UBYTE *service_id_buffer,
                                  JUPITER_STREAM_ID *stream_id_desc,
                                  void *x_connection,
                                  UBYTE option_number,
                                  ULONG rent_duration,
                                  UBYTE *end_of_blackout,
                                  JUPITER_OPTION_DATA *option_data_desc,
                                  JUPITER_OPTION_PROBLEM *problem_desc,
                                  UBYTE cost_descs_found,
                                  JUPITER_COST *cost_desc,
                                  NOTIFICATION_DESCRIPTOR *notification_desc,
                                  ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR *entitlement_specfic_desc,
                                  FED_INFO *final_expiry_date_info,
                                  UBYTE rating);
void PpvDecodePurchaseFailed(  UBYTE *service_id_buffer,
                               JUPITER_STREAM_ID *stream_id_desc,
                               void *x_connection,
                               UBYTE option_number,
                               JUPITER_OPTION_PROBLEM *problem_desc,
                               JUPITER_COST_LIMIT *cost_limit_desc);

void PpvDecodeStoreRecord(  UBYTE *service_id_buffer,
                            JUPITER_STREAM_ID *stream_id_desc,
                            void *x_connection,
                            UBYTE option_number,                                      /*Option number decsriptor*/
                            JUPITER_RECORD_HANDLE *record_handle_desc);

void PpvDecodeCardSlotUpdate(JUPITER_CARD_SLOT_UPDATE *card_slot_update);

void PpvDecodePFUpdate(void  *handle);


/*Internal Interface Functions to Ca PPV Purchase Options Builder (CaPpvOpt.c)*/

void PpvOptionsInit(void);

void PpvOptionsReset(void);

void PpvOptionsUpdate(void);

GCA_STATUS PpvOptionsNewOptionSet(  const DVB_EVENT_REF *event_ref,
                                JUPITER_STREAM_ID *stream_id_desc,
                                void *x_connection,
                                ULONG ca_condition_id,
                                REQ_TYPE req_type);
GCA_STATUS PpvOptionsNewEmptySet(  const DVB_EVENT_REF *event_ref,
                                JUPITER_STREAM_ID *stream_id_desc,
                                void *x_connection);
GCA_STATUS PpvOptionsHandleSetNumber(const DVB_EVENT_REF *event_ref,
                                 JUPITER_STREAM_ID *stream_id_desc,
                                 UBYTE number_of_options,
                                 void *x_connection,
                                 ULONG problem);

GCA_STATUS PpvOptionsHandleOptionData( const DVB_EVENT_REF *event_ref,
                                   UBYTE ent_type,
                                   UBYTE ent_status,
                                   CA_DATA *price_view,
                                   CA_DATA *price_view_and_record,
                                   CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL *extra_info);

GCA_STATUS PpvOptionsHandlePurchaseStatus( const DVB_EVENT_REF *event_ref,
                                       UBYTE option_number,
                                       ULONG problem,
                                       USHORT slot_number,
                                       ULONG ca_service_id);

GCA_STATUS PpvOptionsGetOptionData(const DVB_EVENT_REF *event_ref,
                              TAG *option_tag,
                              UBYTE *ent_type,
                              UBYTE *ent_status,
                              CA_DATA *price,
                              ULONG *problem,
                              CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL *extra_info,
                              BOOLEAN get_first_option);

GCA_STATUS PpvOptionsPurchaseOption(const DVB_EVENT_REF *event_ref,
                                TAG option_tag,
                                TAG *account_tag,
                                ULONG *problem,
                                CA_EXTRA_PURCHASE_INFO *extra_info);

GCA_STATUS PpvOptionsPurchaseOptionEx(const DVB_EVENT_REF *enq_event_ref, 
                                TAG option_tag, 
                                CA_PURCHASE_INFO *ca_purchase_data);

void PpvOptionsFecmAcquired(USHORT fecm_id);

void PpvOptionsFecmTimedOut(void *dummy);

GCA_STATUS PpvStorePayload(const DVB_EVENT_REF *data_event_ref,
                           JUPITER_STREAM_ID *stream_id,
                           void *payload_tag,
                           ULONG payload_length,
                           UBYTE option_number);

void PpvRequestNextOption(const DVB_EVENT_REF *data_event_ref, JUPITER_STREAM_ID *stream_id);

/*Internal Interface Functions to Ca PPV Account Manager (CaPpvAcc.c)*/

void PpvAccountsHandleConfigParams(JUPITER_PPV_CONFIG *config);

void PpvAccountsHandleCardSlotUpdate(JUPITER_CARD_SLOT_UPDATE *card_slot_update);

GCA_STATUS PpvAccountsCancelPurchase(TAG account_tag);

GCA_STATUS PpvAccountsReadAccountSlotByTag(UBYTE account_slot_type,
                                       TAG account_tag,
                                       void *account_slot_data,
                                       CA_EXTRA_ACCOUNT_SLOT_DATA_GENERAL *extra_info);

GCA_STATUS GetNewEventStatusQueuePtr(CA_VERIFIER_STATUS_EVENT **p_p_status_event);
void ProcessEventStatusQueue(void);
GCA_STATUS PpvOptionsCancelPurchaseBundleOptionSet(const DVB_EVENT_REF *event_ref);

GCA_STATUS GetPurchaseHistoryforHep(PURCHASE_HISTORY_REQUEST *history_request, ULONG *history_handle);
GCA_STATUS GetPurchaseHistoryDataforHep(ULONG history_handle, UBYTE *buffer, ULONG *purchase_history_buffer_size);

void DecodeViewingproblem(JUPITER_EVENT_PROBLEM *problem_desc,
                          ULONG *viewing_problem);

GCA_STATUS PpvSetHEPHostHeader(UBYTE * host_hdr);
void ClearECMSet(void);
#endif



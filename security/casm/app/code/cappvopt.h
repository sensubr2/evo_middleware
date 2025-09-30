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
*  File Name           :  CaPpvOpt.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Jupiter PPV Options Manager private header
*                       :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  08.01.96 - v1.0    Initial version.
*
*  $Revision:   1.14  $$Author:   aravindan  $$Date:   Jun 13 2007 13:38:26  $
*
******************************************************************************/
#ifndef CA_PPV_OPT_H
#define CA_PPV_OPT_H

/**************
 *  defines   *
 **************/

#define AWAITING_INIT               (0)
#define AWAITING_TRANSFER           (1)

/*  
 *  CA_MAX_SUB_SET_OPTS set to 40 because xtv requires 2 options per entitlement 
 *  and we can have up to 20 entitlements for the same subset! 
 */
#if CORE >= 40
#define CA_MAX_SUB_SET_OPTS         (40) 
#else
#define CA_MAX_SUB_SET_OPTS         (10) 
#endif

#define CA_MAX_SUB_SETS             (4)
#define CA_MAX_SETS                 (5) /*One for ECM and one for FECM and 3 for Purchase Bundles*/
#define ECM_OPTION_SET              (0) /* options set 0 of f_option_sets is for ECM */
#define FECM_OPTION_SET             (1) /* options set 1 of f_option_sets is for FECM */
#define FIRST_PB_SET                (2)     /*Slots 2, 3 and 4 are for purchase_bundle*/
/* 
 * Purchase option data payload status 
 * Used in subset payload length while waiting for options 
 */
#define PAYLOAD_UNUSED              (0)
#define PAYLOAD_REQUIRED            (1)
#define PAYLOAD_WAITING             (2)

#define SUBSET_SLOT_USED            (1)
#define SLOT_UNUSED                 (0)
#define SET_SLOT_USED_ECM           (1)
#define SET_SLOT_USED_FECM          (2)
#define SET_SLOT_USED_PUR_BUNDLE    (3)

#define WAIT_JUPITER_PPV_EVENT      (600)/*600 ticks :6 seconds*/

#define FECM_STATUS_UNUSED          (0)
#define FECM_STATUS_ACQUIRING       (1)
#define FECM_STATUS_ACQUIRED        (2)


/**************
 *  typedefs  *
 **************/

/**************
 *  structs   *
 **************/

/*One of these per ECM stream*/
typedef struct ca_option_sub_set
{
  /*Fields from status event*/
  JUPITER_STREAM_ID stream_id_desc;                     /*Identifies an elementary stream*/
  ULONG ca_condition_id;                                /*Associates elem streams scrambled with same ECM stream*/
  UBYTE ent_type;                                       /*The entitlement type for this sub set (e.g. ppv or subscription)*/

  ULONG stream_types;                                   /*Bitmap of elem streams that this pertains to*/
  UBYTE no_of_sub_set_components;                       /*Number of associated elem streams*/
  UBYTE no_of_sub_set_options;                          /*Number of purchase options available to these*/
  UBYTE status;                                         /*Indicates whether this subset used or not*/
  void *option_payload[CA_MAX_SUB_SET_OPTS];            /*Array of memory tags of stored purchase option payloads*/
  ULONG pl_len_status[CA_MAX_SUB_SET_OPTS];             /*Payload lengths also used to indicate payload status */
}CA_OPTION_SUB_SET;

/*One of these per enquired event*/
typedef struct ca_option_set
{
  DVB_EVENT_REF event_ref;                              /*Identifies event reference*/
  void *x_connection;                                   /*XTV x connection*/

  CA_OPTION_SUB_SET sub_set[CA_MAX_SUB_SETS];           /*Describes elem stream sets with purchase info on offer*/
  UBYTE no_of_fn_calls_needed;                          /*Number of calls to the function PpvOptionsNewOptionSet() needed*/
  UBYTE no_of_subsets;                                  /*Number of elem stream sets with purchase info on offer*/
  UBYTE no_of_options;                                  /*Total number of options available from all sub sets*/
  UBYTE our_sub_set;                                    /*The subset to be enquired on by next call to APICaPpvGetNextPurchaseOption()*/
  UBYTE our_option;                                     /*The option within the sub set to be enquired on by next call to APICaPpvGetNextPurchaseOption()*/
  UBYTE status;                                         /*Indicates whether this set used or not*/
}CA_OPTION_SET;

typedef struct ca_option_data_exchange
{
  UBYTE *p_ent_type;
  UBYTE *p_ent_status;
  CA_DATA *p_price;
  ULONG *p_problem;
  CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL *p_extra_info;
  UBYTE required_price_type_index;
  UBYTE status;
}CA_OPTION_DATA_EXCHANGE;

typedef struct ca_purchase_success_exchange
{
  UBYTE *p_option_number;
  ULONG *p_problem; 
  USHORT *p_slot_number;
  ULONG *p_ca_service_id;
  UBYTE status;
}CA_PURCHASE_STATUS_EXCHANGE;

typedef struct ca_fecm_acq_details
{
  DVB_EVENT_REF event_ref;
  JUPITER_STREAM_ID stream_id;  
  void *x_connection;
  USHORT request_id;
  UBYTE status;
  UBYTE purchase_bundle[CASM_MAX_PURCHASE_BUNDLE_SIZE];
}CA_FECM_ACQ_DETAILS;

/**************
 * Prototypes *
 **************/
void SendAppStatusPurchaseEvent(const DVB_EVENT_REF *event_ref,
                                       void *x_connection,
                                       UBYTE purchasable);
GCA_STATUS SetSelectedFECMForQuery(TAG connection, const DVB_EVENT_REF *event_ref, UBYTE* purchase_bundle, JUPITER_STREAM_ID *stream_id);
GCA_STATUS FindSlotWithRequestID(USHORT request_id, USHORT *indx);
GCA_STATUS PrepareVerifierToSave(TAG connection, const DVB_EVENT_REF* event_ref, UBYTE* purchase_bundle);
GCA_STATUS GetEventRefWithIndex(USHORT indx, DVB_EVENT_REF *event_ref);

/* ULive01729179-[CASM]-QR Code support for OPPV purchase module. */
GCA_STATUS DecodeOptionDataTag(TAG option_tag, int *sub_set_index, UBYTE *option_number, UBYTE *price_type);

#endif /*CA_PPV_OPT_H*/



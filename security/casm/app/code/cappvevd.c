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
*  File Name           :  CaPpvEvD.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Jupiter PPV event decoder
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*   08.01.96 - v1.0     Initial version.
*
*  $Revision:   1.34  $$Author:   aravindan  $$Date:   Jul 06 2006 01:38:32  $
*
******************************************************************************/

/* Ansi Includes */
#include <string.h>

/* General Includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule Includes */
#include "_n3t008.h"
#include "n3t009.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

/* Intramodule Includes */
#include "ca_core.h"
#ifdef VG_SESSION_SUPPORT
#include "vg_cadrm_api.h"
#include "vg_session.h"
#include "vg_common.h"
#endif /*VG_SESSION_SUPPORT*/
#include "casm_ev.h"
#include "can3app.h"
#include "caerr.h"
#include "caoshndl.h"
#include "caprice.h"
#include "cautil.h"
#include "cappv.h"
#include "cappvevd.h"
#include "catable.h"
#include "cappvopt.h"
#include "pmtclass.h"
#include "sub_mon.h"


#define TIMER_TICKS_PER_SEC (50) /* 20ms/tick*/
#define PPV_UPDATE_TIMEOUT  (TIMER_TICKS_PER_SEC * 300) /* 5 minutes */
#define INVALID_INDEX (0xFF)

/*Should be able to remove this define once CQ8702 has been fixed*/
#define TEMP_FIX_FOR_CQ8702

static CA_VERIFIER_STATUS_EVENT f_ver_event_status_queue[CA_MAX_EVENT_STATUS];
static HANDLE f_ppv_options_timer = (HANDLE)INVALID_ALARM_HANDLE;

static void PpvOptionsUpdateTimedOut(void *dummy);

static void PpvCleanEventStatusQueue(void *xconnection);

extern HANDLE GetEitPfHandle(TAG connection);
extern void VGDRM_Support_SendDRMViewingStatusToApp(ULONG drm_viewing_status, ULONG ca_viewing_status,
                                                    ULONG xconnection, DVB_EVENT_REF event_ref);
/******************************************************************************
 *
 *  Function Name : PpvDecodePFUpdate
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvDecodePFUpdate(void *handle)
{

  /*We have been waiting for the PF before we process the CA status events*/

  /* PF arrived for the currently running event but we might have got the
   * CA status for the next event which is to follow, defer
   * processing the queue till we get the PF for the next event
   */
#ifndef VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF
  if (CheckNewPfAcquired((HANDLE)handle) == GCA_OK)
#endif /* !VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF */
  {
    ProcessEventStatusQueue();
  }
}

/******************************************************************************
 *
 *  Function Name : PpvDecodeEventStatus
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS PpvDecodeEventStatus(UBYTE *service_id_buffer,
                          JUPITER_STREAM_ID *stream_id_desc,
                          void *x_connection,
                          JUPITER_EVENT_STATUS *event_status_desc,
                          JUPITER_REASON_CW *reason_cw_desc,
                          JUPITER_EVENT_PROBLEM *problem_desc)
{
    ULONG problem = 0;
    UBYTE entitlement_type = CA_ENTITLEMENT_TYPE_NOT_AVAILABLE;
    UBYTE entitlement_status = 0;
    DVB_EVENT_REF status_event_ref;
    DVB_EVENT_REF present_event_ref = {0,0,0,0};
    CA_STREAM_OPERATION x_operation;
    GCA_STATUS status = GCA_OK;
    SERVICE_REF * service_ref = NULL;
    HANDLE eitpf_hdl = NULL;

    /* Determine the event ref that this OS event pertains to */
    DecodeJupiterServiceIdBuffer(service_id_buffer, &status_event_ref,x_connection);

    x_operation = GetXconnOperation(x_connection);

    /* The verifier is posting event staus for recording xconnection also(RB). Since recording happens */
    /* in background(RB) ignore any options sent for it (Fix for CQ77360) */
    /* Also, for record xconnection no need to check for pf, in which case it may be unnecessarily stored  in */
    /* event Queue, which causes it to overflow. So, avoid storing the events which are supposed to be ignored */

    if(STREAM_OP_RECORD != x_operation )
    {
        /* Get event ref from PF if not playback connection*/
        if (x_operation != STREAM_OP_PLAY_BACK)
        {

            if(x_operation == STREAM_OP_PLAY_PREENCRYPTED_VOD)
            {
                service_ref=GetXconnServiceReference(x_connection);
                if(service_ref)
                {
                    present_event_ref.event_id=0;
                    present_event_ref.service_id=service_ref->service_id;
                    present_event_ref.transport_stream_id=service_ref->xponder_id;
                    present_event_ref.original_network_id=service_ref->network_id;
                    status = GCA_OK;
                }
                else
                {
                    status = GCA_UNSPECIFIED;
                }

            }
            else
            {
                status = CaTableGetDvbEventRef(&present_event_ref,x_connection);

                /* if event is invalid, post it to application with out checking for pf acquired */
                if (status == GCA_OK && present_event_ref.event_id != 0xFFFF)
                {
#ifdef CA_DEBUG
                    CaInfo( "CheckNewPfAcquired");
#endif
                    eitpf_hdl = GetEitPfHandle(x_connection);
                    if(eitpf_hdl != NULL)
                    {
                        status = CheckNewPfAcquired(eitpf_hdl);
                    }

#ifdef VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF
                    if (status != GCA_OK)
                    {
                        status  = GCA_NOT_AVAILABLE;
                    }
#endif /* VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF */

                }
            }
        }

#ifdef VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF
        if (status == GCA_NOT_AVAILABLE)
        {
            status = GCA_OK;
            service_ref    = GetXconnServiceReference(x_connection);
            if (service_ref != NULL)
            {
                status_event_ref.service_id = present_event_ref.service_id = service_ref->service_id;
                status_event_ref.transport_stream_id    = present_event_ref.transport_stream_id = service_ref->xponder_id;
                status_event_ref.original_network_id    = present_event_ref.original_network_id = service_ref->network_id;
            }
            else
            {
                status_event_ref.service_id = present_event_ref.service_id = 0;
                status_event_ref.transport_stream_id    = present_event_ref.transport_stream_id = 0;
                status_event_ref.original_network_id    = present_event_ref.original_network_id = 0;
            }

            status_event_ref.event_id   = present_event_ref.event_id = 0xFFFF;
        }
#endif /* VIEWING_AND_PURCHASE_STATUS_WITHOUT_EITPF */

        if(status == GCA_OK)
        {
                /*If this OS event pertains to the current service or xconnection is playback*/
			/*ULive00994953-CLONE of 994914: Parental PIN is not requested on tuning to parental rated ABR service - No AV is also seen*/
			/*adding condition for STREAM_OP_OTT_PLAY_LIVE and STREAM_OP_OTT_RECORD*/
            if((status_event_ref.service_id == present_event_ref.service_id) || (x_operation == STREAM_OP_PLAY_BACK) || (x_operation == STREAM_OP_PLAY_PREENCRYPTED_VOD)||
				(x_operation == STREAM_OP_OTT_PLAY_LIVE)||(x_operation == STREAM_OP_OTT_RECORD))
             /*&&(status_event_ref.transport_stream_id == present_event_ref.transport_stream_id)&&
              (status_event_ref.original_network_id == present_event_ref.original_network_id)*/
            {
                /*Bit 1 =0  Current Event*/
                if((event_status_desc->purchase_info&0x02) == 0)
                {
                    /*Send the application an EV_CA_EVENT_VIEWING_STATUS for this elementary stream*/

                    /*We have a CA Module problem - This will be conveyed in a different event based on below table*/
                    /******************************************************************************
                                    *                     Table    CA Module Status
                                    *                     Bit Meaning Comments
                                    *                     Bit 0   =1  card problem    See the event CA_EV_CARD_STATUS for details
                                    *                     Bit 1   =1  hardware problem    See event CA_EV_CA_MODULE_CONFIG  for details
                                    *                     Bit 2   =1  mw specific problem During "warning period" this bit will be set only if cw_status signaled in CA Event Status Descriptor (0x0F) is set to "valid".
                                    *                     During "blocking period" this bit will be set in addition to cw_status in CA Event Status Descriptor (0x0F) being set to "invalid". In addition, other "viewing problem" bits may be set.
                                    *                     Bits 3-7    For future use
                                    ******************************************************************************/
                    /*Bit 0   =1  This will be conveyed in a card status event*/
                    if((problem_desc->ca_module_status&0x01) != 0)
                    {
#ifdef ENABLE_MEDIA_GATEWAY
                        /* Inform card problem in viewing status, previously CA_PROBLEM_UNSPECIFIED_MASK
                           was sent to EPG for card problem, now added a new CA_PROBLEM_CARD_PROBLEM
                           bit mask for card problem and sending this information to EPG, Also sending
                           this information to IP Client for media gateway project.
                           Currently this is enabled only for media gateway project
                           later can be enabled for all */
                        problem |= CA_PROBLEM_CARD_PROBLEM;
#else
                        problem |= CA_PROBLEM_UNSPECIFIED_MASK;
#endif
                    }
                    /*Bit 2   =1  mw specific problem, will be used for notifying GPRS anti-roaming warning period and expired warning period*/
                    if((problem_desc->ca_module_status&0x04) != 0)
                    {
                        problem |= CA_PROBLEM_MW_SPECIFIC_MASK;
                    }

                    DecodeJupiterViewProblems(problem_desc->num_problems, &problem_desc->viewing_problems[0], &problem);
                    DecodeJupiterLimits(problem_desc->num_limits, &problem_desc->viewing_limits[0], &problem);
                    DecodeJupiterEntitlementType(reason_cw_desc->entitlement_type, &entitlement_type);

                    /*Bit 0 = 1 Control word is valid (scrambled and authorised)*/
                    if((event_status_desc->control_word_status&0x01) != 0)
                    {
                        entitlement_status = CA_EVENT_STATUS_AUTHORISED_MASK;
                    }

                    SendCAViewingStatusToApp(&present_event_ref,
                                              x_connection,
                                              stream_id_desc->stream_type, /*No conversion required*/
                                              problem,
                                              event_status_desc->ca_service_id,
                                              entitlement_type,
                                              entitlement_status,
                                              event_status_desc->extra_authorisation,
                                              event_status_desc->master_slave_status);

#ifdef TEMP_FIX_FOR_CQ8702
                    /*Bit 0 =1  Purchase info available*/
#ifdef XPUSH_USED /* Temporary fix */
                    if((event_status_desc->purchase_info&0x01) != 0 && x_operation != STREAM_OP_PLAY_BACK)
#else
                    if((event_status_desc->purchase_info&0x01) != 0)
#endif /* XPUSH_USED */
                    {
                        /*This current event has purchase info available*/

#endif /*TEMP_FIX_FOR_CQ8702*/

                        /*Notify Option Builder of the new purchase info*/

                        /*The option builder builds a set of options that are available*/
                        /*We cannot send the App an event yet until we know that there are defiantley purchase options*/
                        PpvOptionsNewOptionSet( &present_event_ref,
                                      stream_id_desc,
                                      x_connection,
                                      event_status_desc->ca_condition_identifier, /*No converion required*/
                                      ECM_BASED);

#ifdef TEMP_FIX_FOR_CQ8702
                    }
#ifdef XPUSH_USED /* Temporary fix */
                    else if(x_operation != STREAM_OP_PLAY_BACK)
#else
                    else
#endif /* XPUSH_USED */
                    {

                        /*This isnt ideal because possible for APP to recieve a number of these events when it should
                        strictly only receive one.

                        We should call PpvOptionsNewOptionSet() whatever the state of 'event_status_desc->purchase_info'
                        but this doesnt work because when event_status_desc->purchase_info == 0 and we call into N3 to ask
                        the number of purchase options it should doesnt return 0 as it should.
                        */

                        /*Not purchasable*/
#ifdef CA_PPV_STORE_DEBUG
                        CaInfo("Not purchasable");
#endif
                        PpvOptionsNewEmptySet( &present_event_ref,
                                      stream_id_desc,
                                      x_connection);
                    }
#endif /*TEMP_FIX_FOR_CQ8702*/

                }/*else this pertains to a future event i.e. Future Promo TBD*/
            }
        }
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : PpvDecodeConfigParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvDecodeConfigParams(JUPITER_PPV_CONFIG *config_desc)
{
  /*Pass this onto the Account Manager*/
  PpvAccountsHandleConfigParams(config_desc);
}

/******************************************************************************
 *
 *  Function Name : PpvDecodeNumberOfPurchaseOptions
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvDecodeNumberOfPurchaseOptions(UBYTE *service_id_buffer,
                                      JUPITER_STREAM_ID *stream_id_desc,
                                      void *x_connection,
                                      JUPITER_OPTION_NUMBER *option_number_desc)
{
  ULONG problems = 0;
  DVB_EVENT_REF event_ref;

  /*If we have a CA Module problem - This will be conveyed in a card status event*/
  if((option_number_desc->ca_module_status&0x01) != 0)
  {
    problems |= CA_PROBLEM_UNSPECIFIED_MASK;
  }

  DecodeJupiterPurchaseProblems(0x01, &option_number_desc->purchase_problem, &problems); /*Only one problem byte*/
  DecodeJupiterServiceIdBuffer(service_id_buffer, &event_ref,x_connection);

#ifdef CA_PPV_STORE_DEBUG
  CaInfo("No. Opts Evt: %u Opts: %u Sn: %u St: %u", event_ref.event_id, option_number_desc->number_of_options, stream_id_desc->stream_number, stream_id_desc->stream_type);
#endif

  PpvOptionsHandleSetNumber(&event_ref,
                            stream_id_desc,
                            option_number_desc->number_of_options,
                            x_connection,
                            problems);

 }


/******************************************************************************
 *
 *  Function Name : PpvDecodePurchaseOptionData
 *  Description   : To extract the purchase option data.
 *
 *  Parameters    : UBYTE *service_id_buffer,
                   JUPITER_STREAM_ID *stream_id_desc
                   void *x_connection,
                   UBYTE option_number,
                   ULONG rent_duration,
                   UBYTE *end_of_blackout_desc,
                   JUPITER_OPTION_DATA *option_data_desc,
                   JUPITER_OPTION_PROBLEM *problem_desc,
                   UBYTE cost_descs_found,
                   JUPITER_COST *cost_desc,
                   NOTIFICATION_DESCRIPTOR *notification_desc,
                   ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR *entitlement_specfic_desc,
                   FED_INFO *final_expiry_date_info
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void PpvDecodePurchaseOptionData( UBYTE *service_id_buffer,
                                  JUPITER_STREAM_ID *stream_id_desc,
                                  void *x_connection,
                                  UBYTE option_number,
                                  ULONG rent_duration,
                                  UBYTE *end_of_blackout_desc,
                                  JUPITER_OPTION_DATA *option_data_desc,
                                  JUPITER_OPTION_PROBLEM *problem_desc,
                                  UBYTE cost_descs_found,
                                  JUPITER_COST *cost_desc,
                                  NOTIFICATION_DESCRIPTOR *notification_desc,
                                  ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR *entitlement_specfic_desc,
                                  FED_INFO *final_expiry_date_info,
                                  UBYTE rating)
{
  DVB_EVENT_REF event_ref;
  CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL option_data_extra = {0};
  UBYTE ent_type = CA_ENTITLEMENT_TYPE_NOT_AVAILABLE;
  UBYTE ent_status;
  CA_DATA price_view, price_view_and_record, *price;
  UBYTE price_buffer_a[PRICE_BUFFER_LENGTH];
  UBYTE price_buffer_b[PRICE_BUFFER_LENGTH];
  UBYTE price_type;

  /*To remove PCLint warning 715 */
  stream_id_desc = stream_id_desc;
  x_connection = x_connection;
  option_number = option_number;
  /*Set up the price structure*/
  price_view.buffer = &price_buffer_a[0];
  price_view.buffer_length = PRICE_BUFFER_LENGTH;
  price_view.data_length = 0;
  price_view_and_record.buffer = &price_buffer_b[0];
  price_view_and_record.buffer_length = PRICE_BUFFER_LENGTH;
  price_view_and_record.data_length = 0;

  DecodeJupiterServiceIdBuffer(service_id_buffer, &event_ref,x_connection);

  /*Determine any problems with this option*/
  DecodeJupiterLimits(problem_desc->num_limits, problem_desc->limits, option_data_extra.problem);
  DecodeJupiterPurchaseProblems(problem_desc->num_problems, problem_desc->problems, option_data_extra.problem);

  /*Check to see if we have exceeded the cost limit*/
  if((cost_desc[0].cost_problem&0x01) != 0) /*Bit 0*/
  {
    option_data_extra.problem[0] |= CA_PROBLEM_CREDIT_LIMIT_EXCEEDED_MASK;
  }

  /*If Cost descriptor indicates another limit exceeded*/
  if((cost_desc[0].cost_problem&0x02) != 0)  /*Bit 1*/
  {
    DecodeJupiterLimits(cost_desc[0].cost_num_limits,
                        cost_desc[0].cost_limits,
                        option_data_extra.problem);
  }

  /*If we have a CA Module problem - This will be conveyed in a card status event*/
  if((problem_desc->ca_module_status&0x01) != 0)
  {
    option_data_extra.problem[0] |= CA_PROBLEM_UNSPECIFIED_MASK;
  }

  /*Determine the extra option data*/
  option_data_extra.expiration_date = ConvertJupiterDateTimeToSecondsSince1970(option_data_desc->expiration_date);
  option_data_extra.rent_duration = rent_duration; /*No conversion required*/
  option_data_extra.end_of_blackout = ConvertJupiterDateTimeToSecondsSince1970(end_of_blackout_desc);
  option_data_extra.purchase_method = option_data_desc->purchase_method; /*length 2. No conversion required*/
  option_data_extra.ca_service_id = option_data_desc->ca_service_id;
  option_data_extra.series_slot_id = option_data_desc->account_slot_id;

  option_data_extra.threshold_exceeded = notification_desc->threshold_exceeded;
  option_data_extra.ppv_slot_table_almost_full = notification_desc->ippv_slot_table_almost_full;
  option_data_extra.rating = rating;

  if(TRUE == final_expiry_date_info->fed_expiry_status)
  {
      option_data_extra.final_expiry_date = ConvertJupiterDateTimeToSecondsSince1970(final_expiry_date_info->final_expiry_date);
  }
  else
  {
      option_data_extra.final_expiry_date = CA_INVALID_FINAL_EXPIRY_DATE;
  }
  /*Determine entitlement type and status*/
  DecodeJupiterEntitlementType(option_data_desc->entitlement_type, &ent_type);
  ent_status = problem_desc->ca_status; /*No conversion required*/

  /* If we have Entitlement specific info place them accordingly */
  if(entitlement_specfic_desc->entitlement_location != UNDEFINED_LOCATION)
  {
    option_data_extra.entitlement_slot_number = GET_USHORT(&entitlement_specfic_desc->entitlement_slot_number[0]);
    option_data_extra.oppv_expiration_date = ConvertJupiterDateTimeToSecondsSince1970(entitlement_specfic_desc->entitlement_expiry_date);
  }

  /* Decode the Entitlement specific Information Location type */
  switch (entitlement_specfic_desc->entitlement_location)
  {
    case OPPV_LOCATION:
      option_data_extra.entitlement_location = CA_ENTITLEMENT_OPPV;
    break;
    case IPPV_LOCATION:
      option_data_extra.entitlement_location = CA_ENTITLEMENT_PPV;
    break;
    default:
      option_data_extra.entitlement_location = CA_ENTITLEMENT_TYPE_NOT_AVAILABLE;
    break;
  }

  while(cost_descs_found-- != 0)
  {
    DecodeJupiterCostType(cost_desc[cost_descs_found].cost_type, &price_type);

    price = price_type == CA_VIEW_ONLY ? &price_view : &price_view_and_record;

    if (CurrencyUnitsToPriceString((USHORT)cost_desc[cost_descs_found].cost, price) == GCA_ACTION_FAILED)
    {
        /* no currency table */
        option_data_extra.problem[0] |= CA_PROBLEM_CURRENCY_INFO_UNAVAILABLE;
        break; /* no point in continuing if no currency info */
    }
  }

  /*Exchange data with Option builder*/
  (void)PpvOptionsHandleOptionData(&event_ref, ent_type, ent_status, &price_view, &price_view_and_record, &option_data_extra);
}

/******************************************************************************
 *
 *  Function Name : PpvDecodePurchaseFailed
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvDecodePurchaseFailed(  UBYTE *service_id_buffer,
                               JUPITER_STREAM_ID *stream_id_desc,
                               void *x_connection,
                               UBYTE option_number,
                               JUPITER_OPTION_PROBLEM *problem_desc,
                               JUPITER_COST_LIMIT *cost_limit_desc)
{
  DVB_EVENT_REF event_ref;
  ULONG problem = 0;

  /*To remove PCLint warning 715 */
  stream_id_desc = stream_id_desc;
  x_connection = x_connection;

  DecodeJupiterServiceIdBuffer(service_id_buffer, &event_ref,x_connection);

  /*Determine any problems with this option conveyed by the option problem desc*/
  DecodeJupiterLimits(problem_desc->num_limits, problem_desc->limits, &problem);
  DecodeJupiterPurchaseProblems(problem_desc->num_problems, problem_desc->problems, &problem);
  if((problem_desc->ca_module_status&0x01) != 0)
  {
    problem |= CA_PROBLEM_UNSPECIFIED_MASK;
  }

  /*Determine any problems with this option conveyed by cost limit desc*/
  DecodeJupiterLimits(cost_limit_desc->cost_num_limits, cost_limit_desc->cost_limits, &problem);
  if((cost_limit_desc->cost_problem&0x01) != 0)
  {
    problem |= CA_PROBLEM_CREDIT_LIMIT_EXCEEDED_MASK;
  }

  /*Exchange data with option builder*/
  PpvOptionsHandlePurchaseStatus(&event_ref, option_number, problem, 0x0000, 0x00000000); /*0 slot_num and ca_service_id*/
}

/******************************************************************************
 *
 *  Function Name : PpvDecodeStoreRecord
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvDecodeStoreRecord(  UBYTE *service_id_buffer,
                            JUPITER_STREAM_ID *stream_id_desc,
                            void *x_connection,
                            UBYTE option_number,
                            JUPITER_RECORD_HANDLE *record_handle_desc)
{
  DVB_EVENT_REF event_ref;

  stream_id_desc = stream_id_desc;
  x_connection = x_connection;
  DecodeJupiterServiceIdBuffer(service_id_buffer, &event_ref,x_connection);

  /*Exchange data with option builder*/
  PpvOptionsHandlePurchaseStatus(&event_ref, option_number, 0x0000000, record_handle_desc->slot_number, record_handle_desc->ca_service_id);/*0 problem*/
}

/******************************************************************************
 *
 *  Function Name : PpvDecodeCardSlotUpdate
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvDecodeCardSlotUpdate(JUPITER_CARD_SLOT_UPDATE *card_slot_update)
{
  /*Notify the Account Manager that an account slot has updated*/
  PpvAccountsHandleCardSlotUpdate(card_slot_update);
}

/******************************************************************************
 *
 *  Function Name : PpvDecodeReset
 *  Description   : Called on service change
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvDecodeReset(void* payload)
{
    CA_PL_SERVICE_DISABLED *pl_service_disabled = payload;
    PpvCleanEventStatusQueue(pl_service_disabled->connection);
}

/******************************************************************************
 *
 *  Function Name : PpvStartOptionsUpdateTimer
 *  Description   : Start a 5 minute timer to refresh ppv options
 *                  Because we can't rely on verifier to always send us new
 *                  options
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvStartOptionsUpdateTimer(void)
{
  /*Set a timer for refeshing the PPV options */
  f_ppv_options_timer = CORE_SetAlarm(PPV_UPDATE_TIMEOUT, PpvOptionsUpdateTimedOut);
}

/******************************************************************************
 *
 *  Function Name : PpvCancelOptionsUpdateTimer
 *  Description   : Cancel the ppv options timer if we have one
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvCancelOptionsUpdateTimer(void)
{
  if(f_ppv_options_timer != (HANDLE)INVALID_ALARM_HANDLE)
  {
    CORE_CancelAlarm(f_ppv_options_timer);
    f_ppv_options_timer = (HANDLE)INVALID_ALARM_HANDLE;
  }
}

/******************************************************************************
 *
 *  Function Name : PpvOptionsUpdateTimedOut
 *  Description   : Ppv options timer expired - post event to refresh CASM's
 *                  cache
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void PpvOptionsUpdateTimedOut(void *dummy)
{
    dummy = dummy;
    CaOsEventSendToCasm(CA_EV_PPV_OPTIONS_TIMED_OUT, NULL, 0);
}

/******************************************************************************
 *
 *  Function Name : Handle_PpvOptionsTimedOut
 *  Description   : Update ppv options as result of timer expired
 *                  Only if timer handle is still valid -
 *                  i.e. we have purchasable options
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void Handle_PpvOptionsTimedOut()
{
    if(f_ppv_options_timer != (HANDLE)INVALID_ALARM_HANDLE)
    {
        PpvOptionsUpdate();
    }
}

/******************************************************************************
 *
 *  Function Name : PpvDecodeServiceIdBuffer
 *  Description   : Provides external access to DecodeJupiterServiceIdBuffer()
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvDecodeServiceIdBuffer(UBYTE *service_id_buffer, DVB_EVENT_REF *event_ref)
{
	TAG connection;

	connection = (TAG)CORE_GetDefaultDecXconn();

	DecodeJupiterServiceIdBuffer(service_id_buffer, event_ref,connection);
}

/******************************************************************************
 *
 *  Function Name : SendCAViewingStatusToApp
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void SendCAViewingStatusToApp (const DVB_EVENT_REF *event_ref,
                                                 void *x_connection,
                                                 ULONG stream_types,
                                                 ULONG viewing_problem,
                                                 ULONG ca_service_id,
                                                 UBYTE entitlement_type,
                                                 UBYTE entitlement_status,
                                                 UBYTE extra_authorisation,
                                                 UBYTE master_slave_status)
{

    PL_CADRM_VIEWING_STATUS pl_cadrm_viewing_status;

    memset(&pl_cadrm_viewing_status, 0x00, sizeof(PL_CADRM_VIEWING_STATUS));

    pl_cadrm_viewing_status.generic_event_ref.type = CADRM_EVENT_REF_TYPE_DVB_EVENT;
    pl_cadrm_viewing_status.xconnection = (void*)x_connection;
    pl_cadrm_viewing_status.entitlement_status = entitlement_status;
    pl_cadrm_viewing_status.entitlement_type = entitlement_type;
    pl_cadrm_viewing_status.extra_authorisation= extra_authorisation;
    pl_cadrm_viewing_status.master_slave_status = master_slave_status;
    pl_cadrm_viewing_status.stream_types = stream_types;
    pl_cadrm_viewing_status.ca_service_id = ca_service_id;

    pl_cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref.event_id = event_ref->event_id;
    pl_cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref.transport_stream_id = event_ref->transport_stream_id;
    pl_cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref.original_network_id = event_ref->original_network_id;
    pl_cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref.service_id = event_ref->service_id;

    /*To differentiate between CA and DRM viewing status*/
    pl_cadrm_viewing_status.encryption_type = CADRM_ENCRYPTION_TYPE_CA;

    /*TBD: Currently only one word is used. If multiple word support is required then below code must be changed accordingly*/
    pl_cadrm_viewing_status.viewing_problem_ca[0] = viewing_problem;
    pl_cadrm_viewing_status.viewing_problem_drm[0] = 0x00;

#ifdef CA_DEBUG
  CaInfo("EV_CADRM_VIEWING_STATUS event = 0x%X,service=0x%x problem = 0x%X, type = 0x%X, status = 0x%X, stream = 0x%X master_slave_status = 0x%X ca_service_id = 0x%X xconn:%d",
                                                event_ref->event_id,event_ref->service_id,viewing_problem, entitlement_type, entitlement_status, stream_types,
                                                master_slave_status,ca_service_id,x_connection);
#endif
    /* Notify CA Viewing status to APP */
    CaOsEventSendToApp(EV_CADRM_VIEWING_STATUS, &pl_cadrm_viewing_status, sizeof(PL_CADRM_VIEWING_STATUS));

}

/******************************************************************************
 *
 *  Function Name : DecodeJupiterViewProblems
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void DecodeJupiterViewProblems(UBYTE num_problems, UBYTE *jupiter_problem, ULONG *problem)
{
  /** Viewing problems Byte 0 **/
  if(num_problems > 0)
  {
    /*Bit 0 : Invalid CA Packet*/
    if((jupiter_problem[0]&0x01) != 0)
      *problem |= CA_PROBLEM_INVALID_VIEWING_CA_PACKET_MASK;  /* CQ10078 - changed from CA_PROBLEM_UNSPECIFIED_MASK so that the app can display the correct OSD */

    /*Bit 1 : Card Not authorised*/
    if((jupiter_problem[0]&0x02) != 0)
      *problem |= CA_PROBLEM_CARD_NOT_AUTHORISED_MASK;

    /*Bit 2 : Card Already Chained*/
    if((jupiter_problem[0]&0x04) != 0)
      *problem |= CA_PROBLEM_CARD_ALREADY_CHAINED_MASK;

    /*Bits 3-7 spare*/

    /** Viewing problems Byte 1 **/
    if(num_problems > 1)
    {
      /*Bit 0 : Blackout active*/
      if((jupiter_problem[1]&0x01) != 0)
        *problem |= CA_PROBLEM_BLACKOUT_ACTIVE_MASK;

      /*Bit 1 : XTV subscription bit not set */
      if((jupiter_problem[1]&0x02) != 0)
        *problem |= CA_PROBLEM_XTV_RECORD_NOT_ALLOWED; /* CQ699835 */

      /*Bit 2 spare*/

      /*Bit 3 : Time Blackout*/
      if((jupiter_problem[1]&0x08) != 0)
        *problem |= CA_PROBLEM_UNSPECIFIED_MASK;

      /*Bit 4 : Card not paired to this STB*/
      if((jupiter_problem[1]&0x10) != 0)
        *problem |= CA_PROBLEM_CARD_NOT_PAIRED_MASK;

      /*Bit 5 spare*/

      /*Bit 6 : Limit Exceeded*/
      if((jupiter_problem[1]&0x40) != 0){} /*Ignore this field*/

      /*Bit 7 : No IPPV Purchase allowed*/
      if((jupiter_problem[1]&0x80) != 0)
        *problem |= CA_PROBLEM_NO_IPPV_PURCHASE_ALLOWED_MASK;

      /** Viewing problems Byte 2 **/
      if(num_problems > 2)
      {
        /*Bit 0 : Below Minimum IPPV price */
        if((jupiter_problem[2]&0x01) != 0)
          *problem |= CA_PROBLEM_BELOW_MINIMUM_PRICE_MASK;

        /*Bit 1 : Consummation warning*/
        if((jupiter_problem[2]&0x02) != 0)
          *problem |= CA_PROBLEM_CONSUMMATION_WARNING_MASK;

        /*Bit 2 : Not viewable, waiting for approval*/
        if((jupiter_problem[2]&0x04) != 0)
          *problem |= CA_PROBLEM_NOT_VIEWABLE_WAIT_APPROVAL_MASK;

        /*Bit 3 Purchase window closed*/
        if((jupiter_problem[2]&0x08) != 0)
          *problem |= CA_PROBLEM_PURCHASE_WINDOW_CLOSED;

         /*Bit 4 : IFP slots Full*/
        if((jupiter_problem[2]&0x10) != 0)
          *problem |= CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK;

        /*Bit 5 : Service not authorised*/
        if((jupiter_problem[2]&0x20) != 0)
          *problem |= CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK;

        /*Bit 6 : Deep Freeze*/
        if((jupiter_problem[2]&0x40) != 0)
          *problem |= CA_PROBLEM_DEEP_FREEZE_MASK;

        /*Bit 7 :Bad Pricing Table Index*/
        if((jupiter_problem[2]&0x80) != 0)
          *problem |= CA_PROBLEM_BAD_PRICING_TABLE_INDEX_MASK;

        /** Viewing problems Byte 3 **/
        if(num_problems > 3)
        {
          /*Bit 0 : Power up call back*/
          if((jupiter_problem[3]&0x01) != 0)
            *problem |= CA_PROBLEM_POWER_UP_CALLBACK_MASK;

          /*Bit 1 : Not addressed for VOD service*/
          if((jupiter_problem[3]&0x02) != 0)
            *problem |= CA_PROBLEM_UNSPECIFIED_MASK;

          /*Bit 2 : No authorisation from master STB*/
          if((jupiter_problem[3]&0x04) != 0)
            *problem |= CA_PROBLEM_NO_AUTH_FROM_MASTER_STB_MASK;  /*Added for CQ 10130  IB */

          /*Bit 3 : Master STB not defined*/
          if((jupiter_problem[3]&0x08) != 0)
            *problem |= CA_PROBLEM_MASTER_STB_NOT_DEFINED_MASK;  /*Added for CQ 10130  IB */

          /** Viewing problems Byte 4 **/
          if(num_problems > 4)
          {
            /* Bit 6 : Final Expiration Date Passed Error */
            if((jupiter_problem[4]&0x40) != 0)
                *problem |= CA_PROBLEM_FINAL_EXPIRATION_PASSED_MASK;
            /* Bit 7 : PPV Token Error */
            if((jupiter_problem[4]&0x80) != 0)
              *problem |= CA_PROBLEM_TPPV_NOT_AUTHORISED_MASK;
            /*Viewing problem Byte 5 - for VGS viewing problems*/
            if (num_problems > 5)
            {
                /*Bit 0 : No VECM*/
                if ((jupiter_problem[5]&0x01) != 0)
                    *problem |= CA_PROBLEM_VGS_NO_VECM;
                /*Bit 1 : No VEMM*/
                if ((jupiter_problem[5]&0x02) != 0)
                    *problem |= CA_PROBLEM_VGS_NO_VEMM;
                /*Bit 2 : No heartbeat*/
                if ((jupiter_problem[5]&0x04) != 0)
                    *problem |= CA_PROBLEM_VGS_NO_HEARTBEAT;
                /*Bit 3 : Service provide blackout*/
                if ((jupiter_problem[5]&0x08) != 0)
                    *problem |= CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK;
                /*Bit 4 : No VGS data*/
                if ((jupiter_problem[5]&0x10) != 0)
                    *problem |= CA_PROBLEM_VGS_NO_DATA;
               /*Bits 5-7 : Spare*/
            }
          }
        }
      }
    }
  }
}

/******************************************************************************
 *
 *  Function Name : DecodeJupiterPurchaseProblems
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void DecodeJupiterPurchaseProblems(UBYTE num_problems, UBYTE *jupiter_problem, ULONG *problem)
{
  /** Byte 0 **/
  if(num_problems > 0)
  {
    /*Bit 0 : Invalid CA Packet*/
    if((jupiter_problem[0]&0x01) != 0)
      *problem |= CA_PROBLEM_INVALID_CA_PACKET_MASK;

    /*Bit 1 : Card Not authorised*/
    if((jupiter_problem[0]&0x02) != 0)
      *problem |= CA_PROBLEM_CARD_NOT_AUTHORISED_MASK;

    /*Bit 2 : Card Already Chained*/
    if((jupiter_problem[0]&0x04) != 0)
      *problem |= CA_PROBLEM_CARD_ALREADY_CHAINED_MASK;

    /*Bits 3-7 spare*/

    /** Byte 1 **/
    if(num_problems > 1)
    {
      /*Bit 0 : Blackout active*/
      if((jupiter_problem[1]&0x01) != 0)
        *problem |= CA_PROBLEM_BLACKOUT_ACTIVE_MASK;

      /*Bits 1-3 spare*/

      /*Bit 4 : Card not paired to this STB*/
      if((jupiter_problem[1]&0x10) != 0)
        *problem |= CA_PROBLEM_CARD_NOT_PAIRED_MASK;

      /*Bit 5 : End of purchase window*/
      if((jupiter_problem[1]&0x20) != 0)
        *problem |= CA_PROBLEM_PURCHASE_WINDOW_CLOSED;

      /*Bit 6 : Limit Exceeded*/
      if((jupiter_problem[1]&0x40) != 0){} /*Ignore this field*/

      /*Bit 7 : No IPPV Purchase allowed*/
      if((jupiter_problem[1]&0x80) != 0)
        *problem |= CA_PROBLEM_NO_IPPV_PURCHASE_ALLOWED_MASK;

      /** Byte 2 **/
      if(num_problems > 2)
      {
        /*Bit 0 : All slots full*/
        if((jupiter_problem[2]&0x01) != 0)
          *problem |= CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK;

        /*Bit 1 : Call back ability required*/
        if((jupiter_problem[2]&0x02) != 0)
          *problem |= CA_PROBLEM_NO_CALL_BACK_ABILITY_MASK;

        /*Bit 2 : No IPPV subscriber*/
        if((jupiter_problem[2]&0x04) != 0)
          *problem |= CA_PROBLEM_NON_IPPV_SUBSCRIBER_MASK;

        /*Bit 3 : No connection with CSS*/
        if((jupiter_problem[2]&0x08) != 0)
          *problem |= CA_PROBLEM_NO_CSS_CONNECTION_MASK;

        /*Bit 4 : Pass max trasaction ID*/
        if((jupiter_problem[2]&0x10) != 0)
          *problem |= CA_PROBLEM_PASS_MAX_TRANSACTION_ID_MASK;

        /*Bit 5 : Not relevant purchase option*/
        if((jupiter_problem[2]&0x20) != 0)
          *problem |= CA_PROBLEM_NOT_RELEVANT_OPTION_MASK;

        /* Bit 6 : PPV Token Error */
        if((jupiter_problem[2]&0x40) != 0)
          *problem |= CA_PROBLEM_TPPV_NOT_AUTHORISED_MASK;

        /*Bit 7 :Bad Pricing Table Index*/
        if((jupiter_problem[2]&0x80) != 0)
          *problem |= CA_PROBLEM_BAD_PRICING_TABLE_INDEX_MASK;

        /** Byte 3 **/
        if(num_problems > 3)
        {
            /* Bit 6 : FED expired Error */
            if((jupiter_problem[3]&0x40) != 0)
            {
              problem[1] |= CA_UL_INDEX1_PROBLEM_FINAL_EXPIRY_DATE_MASK;
            }
            /* Bit 7 : PPV Token Error */
            if((jupiter_problem[3]&0x80) != 0)
                *problem |= CA_PROBLEM_TPPV_NOT_AUTHORISED_MASK;
        }
      }
    }
  }
}


/******************************************************************************
 *
 *  Function Name : DecodeJupiterLimits
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void DecodeJupiterLimits(UBYTE num_limits, UBYTE *jupiter_limits, ULONG *problem)
{
  int indx;

  /*Go through Jupiters limits array and set our problem bits accordingly*/
  for(indx = 0; indx < num_limits; indx++)
  {
    switch(jupiter_limits[indx])
    {
      case RATING_LIMIT_ID:
        *problem |= CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK;
        break;

      case SPENDING_LIMIT_ID:
        *problem |= CA_PROBLEM_IND_SPEND_LIMIT_EXCEED_MASK;
        break;

      case CUMULATIVE_SPENDING_LIMIT_ID:
        *problem |= CA_PROBLEM_CUM_SPEND_LIMIT_EXCEED_MASK;
        break;

      case CUMULATIVE_BALANCE_LIMIT_ID:
        *problem |= CA_PROBLEM_UNSPECIFIED_LIMIT_MASK;
        break;

      case WATERSHED_LIMIT_ID:
        *problem |= CA_PROBLEM_UNSPECIFIED_LIMIT_MASK;
        break;

      default:
        CaAssert(CA_PPV_UNKNOWN_LIMIT_ERROR);
        *problem |= CA_PROBLEM_UNSPECIFIED_LIMIT_MASK;
        break;
    }
  }
}


/******************************************************************************
 *
 *  Function Name : DecodeJupiterEntitlementType
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void DecodeJupiterEntitlementType(USHORT jentitlement_type, UBYTE *entitlement_type)
{
  switch (jentitlement_type)
  {
    case SUBSCRIPTION:
      *entitlement_type = CA_ENTITLEMENT_SUBSCRIPTION;
      break;
    case PPV:
      *entitlement_type = CA_ENTITLEMENT_PPV;
      break;
    case XTV_RENT:
      *entitlement_type = CA_ENTITLEMENT_XTV_RENT;
      break;
    case FREE_PREVIEW:
      *entitlement_type = CA_ENTITLEMENT_FREE_PREVIEW;
      break;
    case OPPV:
        *entitlement_type = CA_ENTITLEMENT_OPPV;
      break;
    case INDIVIDUAL_FREE_PREVIEW:
      *entitlement_type = CA_ENTITLEMENT_INDIVIDUAL_FREE_PREVIEW;
      break;
    case ENTITLEMENT_TYPE_NOT_AVAILABLE:
      *entitlement_type = CA_ENTITLEMENT_TYPE_NOT_AVAILABLE;
      break;
    case PPE:
    case PPT:
    case PPCW:
    default:
      CaAssert(CA_PPV_UNHANDLED_ENT_TYPE_ERROR);
      break;
  }
}


/******************************************************************************
 *
 *  Function Name : DecodeJupiterServiceIdBuffer
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void DecodeJupiterServiceIdBuffer(UBYTE *service_id_buffer, DVB_EVENT_REF *event_ref,TAG connection)
{
    USHORT fecm_id = 0;
    USHORT network_id=0;
    USHORT indx=0;
    GCA_STATUS status=GCA_NOT_SUPPORTED;
    /* CQ:1270863*/
    USHORT event_id=0xFFFF;
    USHORT service_id=0xFFFF;
    USHORT original_network_id=0xFFFF;

    network_id = GET_USHORT(service_id_buffer + sizeof(FECM_ID) + sizeof(event_ref->transport_stream_id));
    if (network_id == INVALID_NETWORK_ID) /* must be a response from an FECM enquiry */
    {
        fecm_id = GetUShortFromBigEndienDesc(service_id_buffer);
        indx=FindIndexWithRequestID(fecm_id);
        if(INVALID_INDEX==indx)
        {     /*Should be request from purchase from disk*/
            status=FindSlotWithRequestID(fecm_id,&indx);
            if(status==GCA_OK)
            {
                GetEventRefWithIndex(indx,event_ref);
            }
        }
        else
        {
            event_id = CaTableFECMGetEventId(fecm_id);
            service_id = CaTableFECMGetServiceId(fecm_id);
            original_network_id = CaTableFECMGetNetworkId(fecm_id);
            if ( (event_id !=0xFFFF) && (service_id !=0xFFFF) && (original_network_id !=0xFFFF))
            {
                event_ref->event_id = event_id;
                event_ref->service_id = service_id;
                event_ref->original_network_id = original_network_id;
            }
            /* retrieve transport_stream_id from service_identifier */
            event_ref->transport_stream_id = GetUShortFromBigEndienDesc(service_id_buffer + sizeof(FECM_ID));
        }
    }
    else /* must be a response from an ECM enquiry */
    {
        /* enquire for current event in EIT P/F */
        CaTableGetDvbEventRef(event_ref,connection);
    }
}

/******************************************************************************
 *
 *  Function Name : DecodeJupiterCostType
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void DecodeJupiterCostType(UBYTE jcost_type, UBYTE *cost_type)
{
  switch(jcost_type)
  {
    case VIEW_ONLY:
      *cost_type = CA_VIEW_ONLY;
      break;
    case VIEW_AND_TAPE:
      *cost_type = CA_VIEW_AND_TAPE;
      break;
    default:
      CaAssert(CA_PPV_UNKNOWN_COST_TYPE_ERROR);
      *cost_type = CA_VIEW_ONLY;
      break;
  }
}

/******************************************************************************
 *
 *  Function Name : ProcessEventStatusQueue
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ProcessEventStatusQueue(void)
{

    GCA_STATUS status = GCA_OK;
    USHORT loop_count = 0;

    for(loop_count = 0; loop_count < CA_MAX_EVENT_STATUS; loop_count++)
    {
        /*  Notify all events to Application. Hold events which couldn't be notifed, 
		    as EIT_PF is not yet acquired for that service yet. 
			All the notified events would be deleted from queue
			*/
            
		if (f_ver_event_status_queue[loop_count].isEventQueued == TRUE)
		{
			status=PpvDecodeEventStatus(&f_ver_event_status_queue[loop_count].service_id_buffer[0],
					 &f_ver_event_status_queue[loop_count].stream_id_desc,
					 f_ver_event_status_queue[loop_count].x_connection,
					 &f_ver_event_status_queue[loop_count].event_status_desc,
					 &f_ver_event_status_queue[loop_count].reason_cw_desc,
					 &f_ver_event_status_queue[loop_count].problem_desc);

			if(status==GCA_OK)
			{
				  /* Delete the event from queue and set the Event Queue status flag */
				 memset(&f_ver_event_status_queue[loop_count], 0, sizeof(CA_VERIFIER_STATUS_EVENT));
				 f_ver_event_status_queue[loop_count].isEventQueued=FALSE;

			}
		}
    }

}

/******************************************************************************
 *
 *  Function Name : GetNewEventStatusQueuePtr
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS GetNewEventStatusQueuePtr(CA_VERIFIER_STATUS_EVENT **p_p_status_event)
{
  GCA_STATUS status = GCA_UNSPECIFIED;
  USHORT loopIndex = 0;
  
  for (loopIndex; loopIndex < CA_MAX_EVENT_STATUS; loopIndex++)
  {
      if (f_ver_event_status_queue[loopIndex].isEventQueued == FALSE)
      {
          *p_p_status_event = &f_ver_event_status_queue[loopIndex];
          status = GCA_OK;
          break;
      }  	
  }
  return (status);
}


/******************************************************************************
 *
 *  Function Name : DecodeViewingproblem
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void DecodeViewingproblem(JUPITER_EVENT_PROBLEM *problem_desc,
                          ULONG *viewing_problem)
{
    *viewing_problem = 0;

    if((problem_desc->ca_module_status&0x01) != 0)
    {
#ifdef ENABLE_MEDIA_GATEWAY
        /* Inform card problem in viewing status, previously CA_PROBLEM_UNSPECIFIED_MASK
           was sent to EPG for card problem, now added a new CA_PROBLEM_CARD_PROBLEM
           bit mask for card problem and sending this information to EPG, Also sending
           this information to IP Client for media gateway project.
           Currently this is enabled only for media gateway project
           later can be enabled for all */
        *viewing_problem |= CA_PROBLEM_CARD_PROBLEM;
#else
        *viewing_problem |= CA_PROBLEM_UNSPECIFIED_MASK;
#endif
    }
    /*Bit 2   =1  mw specific viewing_problem, will be used for notifying GPRS anti-roaming warning period and expired warning period*/
    if((problem_desc->ca_module_status&0x04) != 0)
    {
        *viewing_problem |= CA_PROBLEM_MW_SPECIFIC_MASK;
    }

    DecodeJupiterViewProblems(problem_desc->num_problems, &problem_desc->viewing_problems[0], viewing_problem);
    DecodeJupiterLimits(problem_desc->num_limits, &problem_desc->viewing_limits[0], viewing_problem);
}

static void PpvCleanEventStatusQueue(void *xconnection)
{
    int event_index = 0;

    /*  Remove all the events w.r.t the given xconnection.*/
    for(event_index = 0; event_index < CA_MAX_EVENT_STATUS ; event_index++)
    { 
        if (xconnection == f_ver_event_status_queue[event_index].x_connection)
        {
		memset(&f_ver_event_status_queue[event_index], 0, sizeof (CA_VERIFIER_STATUS_EVENT));
		f_ver_event_status_queue[event_index].isEventQueued = FALSE;
        }	
    }
}
#ifdef ENABLE_PVR_WITH_DRM
/******************************************************************************
 *
 *  Function Name : SendCAErrorInDRMViewingStatus
 *  Description   : In DRM playback case , CAL (Ca licence) can raise CA error if there is problem ,
 *                  casm need to propogate the ca error along DRM veiwng status to Appliaction
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
 void SendCAErrorInDRMViewingStatus(ULONG xconnection, ULONG drm_viewing_problem, ULONG ca_viewing_problem)
{
    DVB_EVENT_REF present_event_ref = {0,0,0,0};

    if (drm_viewing_problem == CADRM_LICENSE_STATUS_FLAGS_CA_ERROR)
    {
        VGDRM_Support_SendDRMViewingStatusToApp(drm_viewing_problem,
                                                ca_viewing_problem,
                                                xconnection,
                                                present_event_ref);
    }
}
#endif /*ENABLE_PVR_WITH_DRM*/


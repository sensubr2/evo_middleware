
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
*  File Name           :  CaPpvOpt.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Jupiter PPV Options Manager
*                       :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  08.01.96 - v1.0        Initial version.
*
*  $Revision:   1.34  $$Author:   aravindan  $$Date:   Jun 13 2007 13:38:26  $
*
******************************************************************************/
/*lint -e10*/

/* General includes */
#include <string.h>
#include "type.h"

/*API includes*/
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "ucos.h"
#include "coredbg.h"

/* Intramodule includes */
#include "_n3t008.h"
#include "n3t009.h"

#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#ifdef ENABLE_HEP_SUPPORT
#include "capurchase.h"
#endif /*ENABLE_HEP_SUPPORT*/
#include "ca_core.h"
#include "can3app.h"
#include "caerr.h"
#include "cautil.h"
#include "casm_ev.h"
#include "cappv.h"
#include "cappvopt.h"
#include "catable.h"
#include "caoshndl.h"
#include "causer.h"

#ifdef CI_SUPPORT
#include "caoshndl.h"
#endif /*CI_SUPPORT*/

/*lint +e10*/

#define INVALID_INDEX (0xFF)
#define HEP_PURCHASE_REQUEST_STRING             "/hep/purchaseTransaction"
#define HEP_PURCHASE_HISTORY_REQUEST_STRING     "/hep/purchaseHistory"
#define HEP_PURCHASE_VIEWED_EVENT_REQUEST_STRING     "/hep/setViewedEvent"  /* CQ: 1493869 */
#define DESCRIPTOR_HEADER_LENGTH    2
#define SERVICE_IDENTIFIER_DESCRIPTOR_LENGTH  16
#define HEP_HOST_HEADER 								"/HEP"

#define HEP_MAX_HOST_HEADER_LEN 32
UBYTE f_hep_host_hdr [HEP_MAX_HOST_HEADER_LEN];

#ifdef ENABLE_QR_CODE_SUPPORT
GCA_STATUS GetOptionSetIndex(const DVB_EVENT_REF * event_ref, int * set_index);
void GetOptionSetPayloadTagAndLength(int set_index, UBYTE subset_index, UBYTE option_number,
                                     TAG *payload_tag, ULONG *payload_length);
#endif /* ENABLE_QR_CODE_SUPPORT */
#ifdef HEP_BILL_ON_VIEW_USED
#define HEP_VIEWED_REQUEST_TAG                  "HEP"
#endif
static void SetHEPHostHeader ( UBYTE* host_hdr, const char *append_str);
static CA_OPTION_SET f_option_sets[CA_MAX_SETS];
static APP_ID_DESCRIPTOR f_app_id_desc;
static CA_OPTION_DATA_EXCHANGE f_option_data_exchange;
static CA_PURCHASE_STATUS_EXCHANGE f_purchase_status_exchange;
static CA_FECM_ACQ_DETAILS f_fecm_selected[(CA_MAX_SETS -1)];    /*Not required for ECM option Set*/
static BOOLEAN f_extra_price_type_available;/*Flag for distinguishing between two prices within a verifier option*/

static DVB_EVENT_REF f_purchase_event_ref = {0};

/*Local Functions*/
static GCA_STATUS FindSlotWithEventRef(const DVB_EVENT_REF *event_ref, USHORT *indx);
static GCA_STATUS FindFreeFECMAcqDetailsSlot(USHORT *indx, REQUEST_TYPE req_type, const DVB_EVENT_REF* event_ref);
static void ClearFECMSet(const DVB_EVENT_REF *event_ref,void *x_connection);
static void CreateDataSourceDesc(void *x_connection, DATA_SOURCE_DESCRIPTOR *data_source_desc);
static void CreateFECMServiceIdDesc(USHORT fecm_id, const DVB_EVENT_REF *event_ref, SERVICE_IDENTIFIER_DESCRIPTOR *service_id_desc);
static void CreatePurchaseInfoDesc(UBYTE action, UBYTE option_number, UBYTE method, UBYTE action_info,
                                        PURCHASE_INFO_DESCRIPTOR *purchase_info_desc, char *Req_tag);
static void CreateServiceIdDesc(const DVB_EVENT_REF *event_ref, SERVICE_IDENTIFIER_DESCRIPTOR *service_id_desc);
static void CreateStreamReferenceDesc(ULONG stream_number, ULONG stream_type, STREAM_REFERENCE_DESCRIPTOR *stream_ref_desc);
static void DeleteSet(int set_index);
static void DeleteSubSet(int set_index, int sub_set_index);
static void EncodeOptionDataTag(int sub_set_index, UBYTE option_number, UBYTE price_type, TAG *option_tag);
static GCA_STATUS FindUnusedSet(REQ_TYPE req_type, int *set_index);
static GCA_STATUS FindUnusedSubSet(int set_index, int *subset_index);
static GCA_STATUS GetNextOption(int set_index, int sub_set_index, int *option_number);
static GCA_STATUS LocateNextOption(int set_index, int *sub_set_index, UBYTE *option_number, UBYTE *price_type_index, BOOLEAN get_first_option);
static GCA_STATUS LocateSetByEventRef(const DVB_EVENT_REF *event_ref, int *set_index);
static BOOLEAN WaitingForPurchData(int set_index, int sub_set_index);
static BOOLEAN IsEventMatched(const DVB_EVENT_REF *ex_event_ref, const DVB_EVENT_REF *event_ref);
#ifdef HEP_BILL_ON_VIEW_USED
GCA_STATUS HEPSendViewStatusReport(ULONG offer_id, UBYTE no_of_params,
                                HEP_METADATA_TAG_VALUE *pHep_metadata_info);
static void HEPBuildMetaDataDesc(UBYTE *pMetaData_desc, UBYTE no_of_params,
                                HEP_METADATA_TAG_VALUE *pHep_metadata_info, ULONG *bytes_added);
static void HEPCreateGroupDescForViewReport(UBYTE *group_desc_purchase_request, ULONG offer_id,
                        UBYTE *server_path,UBYTE no_of_params,HEP_METADATA_TAG_VALUE *pHep_metadata_info);
#endif
static GCA_STATUS LocateSubSetByCaConditionId(ULONG ca_condition_id,
                                          int set_index,
                                          int *sub_set_index);

static GCA_STATUS LocateSubSetByStreamId( JUPITER_STREAM_ID *stream_id,
                                      int set_index,
                                      int *sub_set_index);

static GCA_STATUS OptionDataExchangeInitiate(UBYTE price_type_index,
                                         DVB_EVENT_REF *event_ref,
                                         UBYTE *ent_type,
                                         UBYTE *ent_status,
                                         CA_DATA *price,
                                         ULONG *problem,
                                         CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL *extra_info);

static GCA_STATUS OptionDataExchangeTransfer(const DVB_EVENT_REF *event_ref,
                                         UBYTE ent_type,
                                         UBYTE ent_status,
                                         CA_DATA *price_view,
                                         CA_DATA *price_view_and_record,
                                         CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL *extra_info);

static GCA_STATUS PurchaseStatusExchangeInitiate(const DVB_EVENT_REF *event_ref,
                                              UBYTE *option_number,
                                              ULONG *problem,
                                              USHORT *slot_number,
                                              ULONG *ca_service_id);

static GCA_STATUS PurchaseStatusExchangeTransfer(const DVB_EVENT_REF *event_ref,
                                              UBYTE option_number,
                                              ULONG problem,
                                              USHORT slot_number,
                                              ULONG ca_service_id);

static GCA_STATUS RequestFecmPurchaseOptions( const DVB_EVENT_REF *event_ref,
                                              void *x_connection,
                                              JUPITER_STREAM_ID *stream_id);

static GCA_STATUS RequestNumberOfPurchaseOptions( const DVB_EVENT_REF *event_ref,
                                            void *x_connection,
                                            JUPITER_STREAM_ID *stream_id,
                                            REQ_TYPE req_type);

static GCA_STATUS RequestOptionPurchase(  const DVB_EVENT_REF *event_ref,
                                      void *x_connection,
                                      JUPITER_STREAM_ID *stream_id,
                                      UBYTE option_number,
                                      UBYTE action,
                                      UBYTE method,
                                      REQ_TYPE req_type,
                                      CA_PURCHASE_INFO *ca_purchase_data);/* CQ989672-HEP Implementation */

static GCA_STATUS RequestPurchaseOptionData( const DVB_EVENT_REF *event_ref,
                                         void *x_connection,
                                         JUPITER_STREAM_ID *stream_id,
                                         UBYTE option_number,
                                         REQ_TYPE req_type);

static GCA_STATUS RetrievePurchaseOptionData(const DVB_EVENT_REF *event_ref,
                                             JUPITER_STREAM_ID *stream_id,
                                             UBYTE option_number);

/* CQ989672-HEP Implementation */
static void CreateOfferDataDesc(HEADEND_PURCHASE_INFO *headend_purchase_data,
                                UBYTE *offer_data_desc,
                                ULONG *bytes_added);

void CreateSGWUrlDesc(UBYTE *sgw_url_desc,
                        UBYTE *server_path,
                        ULONG *bytes_added);

void CreateGenericUriDesc(UBYTE *uri_desc, UBYTE *server_path,
                            ULONG *bytes_added);

void CreateFilterDesc(PURCHASE_HISTORY_REQUEST *history_request, UBYTE *filter_desc, ULONG *bytes_added);

static void CreateGroupDescForHeadEndPurchase(UBYTE *group_desc_purchase,
                                                CA_PURCHASE_INFO *ca_purchase_data,
                                                UBYTE *server_path);

static void CreateGroupDescForPurchaseHistoryRequest(UBYTE *group_desc_purchase_history_request,
                                                PURCHASE_HISTORY_REQUEST *history_request,
                                                UBYTE *server_path,
                                                ULONG *bytes_added);

void ActionPPVOptionsFecmTimedOut(void *msg_pl);
GCA_STATUS ActionRequestPurchaseData(void *payload_data);


#ifdef OCT_USED
extern void CORE_GetSecureGatewayAddr(BOOLEAN *info_available, UBYTE *SGWAddr);
#endif

#ifdef VG_SESSION_SUPPORT
extern UBYTE  GetNumCAConditionIdentifiers(TAG xconn);
#endif

static HANDLE CreateGroupDescForSmartCardPurchase(UBYTE **group_desc, CA_PURCHASE_INFO *ca_purchase_data, UBYTE * purchase_info_desc );
void InitialiseGroupDesc(UBYTE * group_desc);
void AppendDescriptorToGroupDescriptor(UBYTE *desc_info, ULONG desc_length, UBYTE *group_descriptor, ULONG group_desc_length );
void ConvertCoreActionToJupiterAction(UBYTE action, UBYTE *jaction);
void ConvertCorePurchaseMethodToJupiterPurchaseMethod(UBYTE method, UBYTE *jmethod);
void GetRequestTypeFromSlotStatus(UBYTE slot_status, REQ_TYPE * req_type);

extern OS_EVENT  *ca_sem;

/*******************************************************************************
 *
 *  Function Name : PpvOptionsInit
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvOptionsInit(void)
{
  PpvOptionsReset();

  memset(&f_app_id_desc, 0x00, sizeof(f_app_id_desc));
  f_app_id_desc.descriptor_tag = APP_ID_DESCRIPTOR_TAG; /*Tag*/
  f_app_id_desc.descriptor_length = 8;                  /*Length*/
}

/*******************************************************************************
 *
 *  Function Name : PpvOptionsReset
 *  Description   : Called on service change
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvOptionsReset(void)
{
  int indx;

  /* make sure we release stored option data payloads */
  for (indx = 0; indx < 2; indx++) /*Clear only ECM and FECM sets*/
  {
    DeleteSet(indx);
  }

  memset(&f_option_sets[0], 0x00, 2 * sizeof(CA_OPTION_SET)); /*Clear only ECM and FECM sets*/

  f_fecm_selected[EVENT_ENQUIRY_SLOT].status = FECM_STATUS_UNUSED;

  f_option_data_exchange.status = AWAITING_INIT;
  f_purchase_status_exchange.status = AWAITING_INIT;
}

/*******************************************************************************
 *
 *  Function Name : PpvOptionsUpdate
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvOptionsUpdate(void)
{
    int set_index;
    int sub_set_index;
    USHORT fecm_sel_index;
    HANDLE memory_tag;
    UBYTE* mem_purchase_bundle;

    CA_PL_CONTENT_ENQUIRY cont_enq_payload;

    for (set_index = 0; set_index < CA_MAX_SETS; set_index++)
    {
        for (sub_set_index = 0; sub_set_index < f_option_sets[set_index].no_of_subsets; sub_set_index++)
        {
            if (WaitingForPurchData(set_index, sub_set_index) == FALSE)
            {
                if ((f_option_sets[set_index].no_of_options != 0) &&
                    (f_option_sets[set_index].sub_set[sub_set_index].no_of_sub_set_options != 0))
                {
#ifdef CA_DEBUG
                    CaInfo("Update Current PPV opt S:%i SS:%i", set_index, sub_set_index);
#endif
                    f_option_sets[set_index].no_of_options -= f_option_sets[set_index].sub_set[sub_set_index].no_of_sub_set_options;
                    f_option_sets[set_index].sub_set[sub_set_index].no_of_sub_set_options = 0;

                    if (f_option_sets[set_index].status == SET_SLOT_USED_FECM) /* FECM sub set */
                    {
                        CaOsEventSendToCasm(CA_EV_EVENT_ENQUIRY, &f_option_sets[set_index].event_ref, sizeof(f_option_sets[set_index].event_ref));
                    }
                    else if(f_option_sets[set_index].status == SET_SLOT_USED_ECM)
                    {
                        /*Initiate request to determine how many options this ECM sub set has*/
                        RequestNumberOfPurchaseOptions(&f_option_sets[set_index].event_ref,
                        f_option_sets[set_index].x_connection,
                        &f_option_sets[set_index].sub_set->stream_id_desc,
                        ECM_BASED);
                    }
                    else /*Purchase Bundle based*/
                    {
                        cont_enq_payload.connection = f_option_sets[set_index].x_connection;
                        memcpy(&cont_enq_payload.event_ref, &f_option_sets[set_index].event_ref, sizeof(DVB_EVENT_REF));
                        if(FindSlotWithEventRef(&f_option_sets[set_index].event_ref, &fecm_sel_index) == OK)
                        {
                            memory_tag = CORE_MAlloc(CASM_MAX_PURCHASE_BUNDLE_SIZE);
                            if(memory_tag != NULL)
                            {
                                mem_purchase_bundle = CORE_MLock((const HANDLE)memory_tag);
                                if(mem_purchase_bundle != NULL)
                                {
                                    memcpy(mem_purchase_bundle, &f_fecm_selected[fecm_sel_index].purchase_bundle[0], CASM_MAX_PURCHASE_BUNDLE_SIZE);
                                    CORE_MUnlock((const HANDLE)memory_tag);
                                    cont_enq_payload.purchase_bundle_tag = memory_tag;
                                    CaOsEventSendToCasm(CA_EV_CONTENT_ENQUIRY,&cont_enq_payload, sizeof(cont_enq_payload));
                                }
                                else
                                {
                                    CORE_MFree((const HANDLE)memory_tag);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

/******************************************************************************
 *
 *  Function Name : ClearFECMSet
 *  Description   : This function will clear FECM set. The clearing of the FECM set would happen
 *                only when we have ECM option set for the same event.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ClearFECMSet(const DVB_EVENT_REF *event_ref,void *x_connection)
{
    GCA_STATUS status = NOT_OK;
    x_connection = x_connection;

    if(f_option_sets[FECM_OPTION_SET].status != SLOT_UNUSED)
    {
        if((event_ref->event_id == f_option_sets[FECM_OPTION_SET].event_ref.event_id)&&
           (event_ref->service_id == f_option_sets[FECM_OPTION_SET].event_ref.service_id))
        {
            status = GCA_OK;
        }
    }

    if( GCA_OK == status)
    {
        /* we are here means we have ECM opton set same as FECM options */
        /* Hence delete the FECM option set */
        DeleteSet(FECM_OPTION_SET);
    }
}

/******************************************************************************
 *
 *  Function Name : ClearECMSet
 *  Description   : This function will clear ECM set. The clearing of the ECM set would happen
 *                only when doing channel change.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ClearECMSet(void)
{
    GCA_STATUS status = NOT_OK;

#ifdef CA_DEBUG
    CaInfo("Clear ECM Set Evt: %u Ser: %u Stat: %u", f_option_sets[ECM_OPTION_SET].event_ref.event_id, f_option_sets[ECM_OPTION_SET].event_ref.service_id, f_option_sets[ECM_OPTION_SET].status );
#endif

    if(f_option_sets[ECM_OPTION_SET].status != SLOT_UNUSED)
    {
        status = GCA_OK;
    }

    if( GCA_OK == status)
    {
        /* we are here means we have ECM option set hence delete ECM option set */
        DeleteSet(ECM_OPTION_SET);
    }
}

/******************************************************************************
 *
 *  Function Name : PpvOptionsCancelPurchaseBundleOptionSet
 *  Description   : This function is responsible for cancelling the content
                    enquiry
 *
 *  Parameters    : event_ref: the pointer to the reference structure which needs
                    to be cancelled.
 *
 *  Changes       :
 *  Returns       : status: Status of the cancellation
 *
 ******************************************************************************/
GCA_STATUS PpvOptionsCancelPurchaseBundleOptionSet(const DVB_EVENT_REF *event_ref)
{
    int set_index = 0;
    GCA_STATUS status = GCA_UNSPECIFIED;

    status = LocateSetByEventRef(event_ref, &set_index);
     /*If we have a set for this Service Id / event_id already*/
    if(status == GCA_OK)
    {
         if(f_option_sets[set_index].status == SET_SLOT_USED_PUR_BUNDLE)
         {
            DeleteSet(set_index);
         }
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name : PpvOptionsNewOptionSet
 *  Description   :
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS PpvOptionsNewOptionSet(const DVB_EVENT_REF *event_ref,
                                  JUPITER_STREAM_ID *stream_id_desc,
                                  void *x_connection,
                                  ULONG ca_condition_id,
                                  REQ_TYPE req_type)
{
  int set_index;
  int sub_set_index;
  GCA_STATUS status = GCA_UNSPECIFIED;

  if(ECM_BASED == req_type)
  {
    /* We are here means  we got ECM option set */
    /* When we have ECM option set we need not have to hold the FECM option for the same event */
    /* There is an exception for this that in case of MEPPV(FECM exists for current event as well) */
    /* we need to have FECM option set as well. This case is not a problem as application would */
    /* call FECM only after looking at the ECM info (only when event is authorized). In this scenario */
    /* still we would be retaning the FECM option set as ideally FECM is called after ECM */

      ClearFECMSet(event_ref,x_connection);
  }

  /*If we have a set for this Service Id / event_id already*/
  if(LocateSetByEventRef(event_ref, &set_index) == GCA_OK)
  {
    /*If we have a sub set entry for this Stream Ref already*/
    if(LocateSubSetByStreamId(stream_id_desc, set_index, &sub_set_index) == GCA_OK)
    {
      /*Looks like this has been updated therfor refresh this sub set*/
#ifdef CA_PPV_STORE_DEBUG
      CaInfo("Update - Free current sub set Payloads");
#endif
      /*Delete this sub set*/
      DeleteSubSet(set_index, sub_set_index);

      /*Update the set details*/

      /*Create a new sub set entry within this set (re-use old sub set)*/
      f_option_sets[set_index].sub_set[sub_set_index].status = SUBSET_SLOT_USED;

      /*Remember these stream types*/
      /* shouldn't |= just be =  ?*/
      f_option_sets[set_index].sub_set[sub_set_index].stream_types |= stream_id_desc->stream_type;

      /*Fill in sub set details*/
      f_option_sets[set_index].sub_set[sub_set_index].ca_condition_id = ca_condition_id;

      /*Initiate request to determine how many otions this sub set has*/
      status = RequestNumberOfPurchaseOptions(event_ref,
                                              x_connection,
                                              stream_id_desc,
                                              req_type);
    }
    else
    {
      /*If we have an entry for this Ca Condition Id flag*/
      if(LocateSubSetByCaConditionId(ca_condition_id, set_index, &sub_set_index) == GCA_OK)
      {
        /*The stream that this event pertains to is scrambled on the same ECM as other streams
          we already know about*/

        /*Fill in sub set details*/

        /*Remember these stream types*/
        f_option_sets[set_index].sub_set[sub_set_index].stream_types |= stream_id_desc->stream_type;

        /*Decrement the number of calls to this function needed*/
        if(f_option_sets[set_index].no_of_fn_calls_needed != 0)
        {
          f_option_sets[set_index].no_of_fn_calls_needed --;
        }
        status = GCA_OK;
      }
      else
      {
        /*The stream that this event pertains to is scrambled on a diff ECM as other streams
          we already know about*/

        /*Create a new sub set entry within this set for the new Ca Condition ID flag*/
        if(FindUnusedSubSet(set_index, &sub_set_index) == GCA_OK)
        {
          /*Inc the number of subsets in this set*/
          f_option_sets[set_index].no_of_subsets++;

          /*Indicate that this subset is now used*/
          f_option_sets[set_index].sub_set[sub_set_index].status = SUBSET_SLOT_USED;

          /*Fill in sub set details*/
          memcpy( &f_option_sets[set_index].sub_set[sub_set_index].stream_id_desc,
                  stream_id_desc,
                  sizeof(JUPITER_STREAM_ID));

          f_option_sets[set_index].sub_set[sub_set_index].ca_condition_id = ca_condition_id;

          /*Remember these stream types*/
          f_option_sets[set_index].sub_set[sub_set_index].stream_types = stream_id_desc->stream_type;

          /*Initiate request to determine how many otions this sub set has*/
          /*When we know how many options are available, we shall notify the APP*/
          status = RequestNumberOfPurchaseOptions(event_ref,
                                                  x_connection,
                                                  stream_id_desc,
                                                  req_type);

          /*Decrement the number of calls to this function needed*/
          if(f_option_sets[set_index].no_of_fn_calls_needed != 0)
          {
            f_option_sets[set_index].no_of_fn_calls_needed --;
          }
        }
        else
        {
          CaAssert(CA_PPV_SUB_SET_ERROR);
        }
      }
    }
  }
  else
  {
    /*This is for a service ref that we have no set for as yet*/

    /*Create new set*/
    if(FindUnusedSet(req_type, &set_index) == GCA_OK)
    {
      /*Create new sub set within this set*/
      if(FindUnusedSubSet(set_index, &sub_set_index) == GCA_OK)
      {
        /*Indicate that this set is now used*/
        if(req_type== FECM_BASED)
        {
          f_option_sets[set_index].status = SET_SLOT_USED_FECM;

          /*We need to know the number of calls to this function expected*/
          /*This is only one because this is an FECM enquiry TBD TBD*/
          f_option_sets[set_index].no_of_fn_calls_needed = 1;
        }
        else if(req_type == ECM_BASED)
        {
            f_option_sets[set_index].status = SET_SLOT_USED_ECM;

            /*We need to know the number of calls to this function expected*/
            /*This happens to be the number of selected elementary streams that are associated
            to ECMs within this service*/
            /*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
#ifdef VG_SESSION_SUPPORT
        f_option_sets[set_index].no_of_fn_calls_needed = GetNumCAConditionIdentifiers(x_connection);

#else
		/*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
            f_option_sets[set_index].no_of_fn_calls_needed = GetNumScrambledElemStreams(x_connection);
#endif

        }
        else
        {
          f_option_sets[set_index].status = SET_SLOT_USED_PUR_BUNDLE;
          f_option_sets[set_index].no_of_fn_calls_needed = 1;
        }

        /*Number of subsets in this set is now 1*/
        f_option_sets[set_index].no_of_subsets = 1;
        /*Fill in the set details*/
        memcpy(&f_option_sets[set_index].event_ref, event_ref, sizeof(DVB_EVENT_REF));

        /*Indicate that this subset is now used*/
        f_option_sets[set_index].sub_set[sub_set_index].status = SUBSET_SLOT_USED;

        /*Fill in sub set details*/
        memcpy( &f_option_sets[set_index].sub_set[sub_set_index].stream_id_desc,
                stream_id_desc,
                sizeof(JUPITER_STREAM_ID));

        f_option_sets[set_index].sub_set[sub_set_index].ca_condition_id = ca_condition_id;

        /*Remember these stream types*/
        f_option_sets[set_index].sub_set[sub_set_index].stream_types = stream_id_desc->stream_type;

        /*Initiate request to determine how many otions this sub set has*/
        status = RequestNumberOfPurchaseOptions( event_ref,
                                                 x_connection,
                                                 stream_id_desc,
                                                 req_type);

        /*Decrement the number of verifier status events we need*/
        if(f_option_sets[set_index].no_of_fn_calls_needed != 0)
        {
          f_option_sets[set_index].no_of_fn_calls_needed --;
        }
      }
      else
      {
        CaAssert(CA_PPV_SUB_SET_ERROR);
      }
    }
    else
    {
      CaAssert(CA_PPV_SET_ERROR);
    }
  }

  return (status);
}


/******************************************************************************
 *
 *  Function Name : PpvOptionsNewEmptySet
 *  Description   : Creates empty option set (i.e. no sub-sets)
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS PpvOptionsNewEmptySet(const DVB_EVENT_REF *event_ref,
                                  JUPITER_STREAM_ID *stream_id_desc,
                                  void *x_connection)
{
  int set_index;
  int sub_set_index;

  /*If we have a set for this Service Id / event_id already*/
  if(LocateSetByEventRef(event_ref, &set_index) == GCA_OK)
  {
    /*If we have a sub set entry for this Stream Ref already*/
    if(LocateSubSetByStreamId(stream_id_desc, set_index, &sub_set_index) == GCA_OK)
    {
#ifdef CA_PPV_STORE_DEBUG
      CaInfo("Deleting used sub set for new empty one");
#endif
      /*Delete this sub set*/
      DeleteSubSet(set_index, sub_set_index);
    }

    if(f_option_sets[set_index].no_of_fn_calls_needed != 0)
    {
      f_option_sets[set_index].no_of_fn_calls_needed --;
    }
  }
  else
  {
    /*This is for a service ref that we have no set for as yet*/

    /*Create new set*/
    if(FindUnusedSet(ECM_BASED, &set_index) == GCA_OK)
    {
        /*Create new sub set within this set*/
#ifdef VG_SESSION_SUPPORT
        f_option_sets[set_index].no_of_fn_calls_needed = GetNumCAConditionIdentifiers(x_connection);

#else
		/*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
        f_option_sets[set_index].no_of_fn_calls_needed = (UBYTE)GetNumScrambledElemStreams(x_connection);
#endif

        if(f_option_sets[set_index].no_of_fn_calls_needed != 0)
        {
          f_option_sets[set_index].no_of_fn_calls_needed --;
        }

        /*Number of subsets in this set is now 1*/
        f_option_sets[set_index].status = SET_SLOT_USED_ECM;
        f_option_sets[set_index].no_of_subsets = 0;
        /*Fill in the set details*/
        memcpy(&f_option_sets[set_index].event_ref, event_ref, sizeof(DVB_EVENT_REF));
    }
  }

  if (f_option_sets[set_index].no_of_fn_calls_needed == 0)
  {
    SendAppStatusPurchaseEvent(event_ref, x_connection, 0);
  }

  return OK;
}

/******************************************************************************
 *
 *  Function Name : PpvOptionsHandleSetNumber
 *  Description   :
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS PpvOptionsHandleSetNumber( const DVB_EVENT_REF *event_ref,
                                      JUPITER_STREAM_ID *stream_id_desc,
                                      UBYTE number_of_options,
                                      void *x_connection,
                                      ULONG problem)
{
  int set_index;
  int sub_set_index;
  GCA_STATUS status = GCA_UNSPECIFIED;
  UBYTE opt_index;

  problem = problem;
  if (LocateSetByEventRef(event_ref, &set_index) == GCA_OK)
  {
    if(LocateSubSetByStreamId(stream_id_desc, set_index, &sub_set_index) == GCA_OK)
    {
      if (number_of_options == 0)
      {
        /*
         * Zero options are not likely, but possible
         * Send no purchase options event to App
         */
#ifdef CA_PPV_STORE_DEBUG
        CaInfo("Zero Purchase Options!");
#endif
        if (set_index == 1) /* FECM set - CQ22781 */
        {
            number_of_options = 1;
        }
        else
        {
            SendAppStatusPurchaseEvent(event_ref, x_connection, 0);
        }
      }
      if (number_of_options > 0)
      {
        /* As a precaution - limit no of options to CA_MAX_SUB_SET_OPTS */
        if (number_of_options > CA_MAX_SUB_SET_OPTS)
        {
          number_of_options = CA_MAX_SUB_SET_OPTS;
        }

        /*Update set*/
        f_option_sets[set_index].no_of_options += number_of_options;
        f_option_sets[set_index].x_connection = x_connection;

        /*Update sub set*/
        f_option_sets[set_index].sub_set[sub_set_index].no_of_sub_set_options = number_of_options;

        /* run through options and set payload state to required if needed */
        for (opt_index = 0; opt_index < number_of_options; opt_index++)
        {
            f_option_sets[set_index].sub_set[sub_set_index].pl_len_status[opt_index] = PAYLOAD_REQUIRED;
        }

  #ifdef CA_PPV_STORE_DEBUG
        CaInfo("Total Set Opts %u", f_option_sets[set_index].no_of_options);
  #endif
        /*If we have had all the calls to PpvOptionsNewOptionSet() that we expected*/
        if(f_option_sets[set_index].no_of_fn_calls_needed == 0)
        {
          /* Request first option for CASM to store */
          PpvRequestNextOption(event_ref, stream_id_desc);
        }

        status = GCA_OK;
      }
    }
    else
    {
      CaAssert(CA_PPV_SUB_SET_ERROR);
    }
  }
  else
  {
    CaAssert(CA_PPV_SET_ERROR);
  }

  return (status);
}


/******************************************************************************
 *
 *  Function Name : PpvOptionsGetOptionData
 *  Description   :
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS PpvOptionsGetOptionData(const DVB_EVENT_REF *enq_event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, ULONG *problem, CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL *extra_info, BOOLEAN get_first_option)
{
  GCA_STATUS status;
  GCA_STATUS more_options;
  int set_index;
  int sub_set_index = 0;
  UBYTE option_number = 0;
  UBYTE price_type_index = 1;
  DVB_EVENT_REF data_event_ref;
  CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL local_extra_info;

  /*Locate option set*/
  if(LocateSetByEventRef(enq_event_ref, &set_index) == GCA_OK)
  {
    /*Locate the first/next option for this set*/
    more_options = LocateNextOption(set_index, &sub_set_index, &option_number, &price_type_index, get_first_option);

    if((more_options == GCA_OK_NO_MORE_OPTIONS_AVAILABLE)||(more_options == GCA_OK_MORE_OPTIONS_AVAILABLE))
    {
      /*Makesure that this subset does exist*/
      if(f_option_sets[set_index].sub_set[sub_set_index].status != SLOT_UNUSED)
      {
        /*Give ptrs of params to data exchanger*/
        if((status = OptionDataExchangeInitiate(price_type_index, &data_event_ref, ent_type, ent_status, price, problem, &local_extra_info)) == GCA_OK)
        {
          /*Enquire from Jupiter the option data*/
          if((status = RetrievePurchaseOptionData(enq_event_ref,
                                                  &f_option_sets[set_index].sub_set[sub_set_index].stream_id_desc,
                                                  option_number)) == GCA_OK)
          {
            /*
             * PpvOptionsHandleOptionData() will copy the data to the ptrs supplied to the data exchange
             *
             * Store the entitlement type for this - we will need it if an account tag is to be created for this
             * if purchased
             */
            f_option_sets[set_index].sub_set[sub_set_index].ent_type = *ent_type;

            /*Encode an option tag for this purchase option*/
            EncodeOptionDataTag(sub_set_index,
                                option_number,
                                local_extra_info.price_type,
                                option_tag);

            /*The data exchanger will have filled the local copy of CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL
              structure except component information, do this now*/
            if(extra_info != NULL)
            {
              /* In case of APICaEventGetFirstPurchaseOptionByTypeEx and APICaEventGetNextPurchaseOptionByTypeEx
               * problem bytes are part of extra info. Here all 16 problem bytes are copied. */
              memcpy(extra_info, &local_extra_info, sizeof(CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL));
              extra_info->stream_types = f_option_sets[set_index].sub_set[sub_set_index].stream_types;
              extra_info->no_of_components = f_option_sets[set_index].sub_set[sub_set_index].no_of_sub_set_components;
            }

            /*
             * if problem flags indicate CA_PROBLEM_CURRENCY_INFO_UNAVAILABLE,
             * don't return ACTION_FAILED to application as for pushed events,the app will take care of this.
             */

            if ( *problem &
                  (CA_PROBLEM_CURRENCY_INFO_UNAVAILABLE |
                  CA_PROBLEM_INVALID_CA_PACKET_MASK |
                  CA_PROBLEM_CARD_NOT_AUTHORISED_MASK |
                  CA_PROBLEM_CARD_ALREADY_CHAINED_MASK)
               )
            {
              /*
               *  any of these errors means purchase option enquiry has
               *  not returned valid information
               */
                 status = GCA_ACTION_FAILED;
            }
            else
            {
              /*
               * if flag indicating another price type exists in this
               * option then return GCA_OK_MORE_OPTIONS_AVAILABLE
               * to application
               */
              if (f_extra_price_type_available)
              {
                status = GCA_OK_MORE_OPTIONS_AVAILABLE;
              }
              else
              {
                status = more_options;
              }
            }
          }
          else
          {
            f_option_data_exchange.status = AWAITING_INIT;
            status = GCA_UNSPECIFIED;
          }
        }
      }
      else
      {
        status = GCA_UNSPECIFIED;
        CaAssert(CA_PPV_SET_SLOT_UNUSED_ERROR);
      }
    }
    else if(more_options == GCA_NOT_AVAILABLE)
    {
         status = GCA_OK_NO_MORE_OPTIONS_AVAILABLE;
    }
    else
    {
      status = GCA_UNSPECIFIED;
      CaAssert(CA_PPV_LOCATE_NEXT_OPTION_ERROR);
    }
  }
  else
  {
    status = GCA_UNKNOWN_HANDLE;
    CaAssert(CA_PPV_SET_ERROR);
  }

  return (status);
}


/******************************************************************************
 *
 *  Function Name : PpvOptionsPurchaseOption
 *  Description   :
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS PpvOptionsPurchaseOption(const DVB_EVENT_REF *enq_event_ref, TAG option_tag, TAG *account_tag, ULONG *problem, CA_EXTRA_PURCHASE_INFO *extra_info)
{
    int set_index;
    int sub_set_index;
    UBYTE option_number;
    UBYTE purchase_method;
    UBYTE action;
    USHORT slot_number = 0;
    ULONG ca_service_id;
    DVB_EVENT_REF return_event_ref;
    UBYTE return_option_number = 0;
    UBYTE price_type_index;
    /* CQ: 863468 */
    REQ_TYPE req_type = (REQ_TYPE)0;
    GCA_STATUS status = GCA_OK;

    /*Locate option set*/
    if(LocateSetByEventRef(enq_event_ref, &set_index) == GCA_OK)
    {
        /*Decode the tag into sub set indx and option number*/
        if(DecodeOptionDataTag(option_tag, &sub_set_index, &option_number, &price_type_index) == GCA_OK)
        {
            /*Makesure that this subset does exist*/
            if(f_option_sets[set_index].sub_set[sub_set_index].status != SLOT_UNUSED)
            {

                /*Use default purchase info if non supplied*/
                if(extra_info == NULL)
                {
                    purchase_method = CA_PURCHASE_VIA_ACCOUNT_SLOT;
                }
                else /*Determine extra purchase info supplied*/
                {
                    purchase_method = extra_info->purchase_method;
                }

                /*Determine the action from price_type embedded in TAG*/
                if(price_type_index == 0)
                {
                    action = CA_VIEW_ONLY;
                }
                else
                {
                    action = CA_VIEW_AND_TAPE;
                }

                /*Determine if this an FECM based purchase*/
                switch(f_option_sets[set_index].status)
                {
                    case SET_SLOT_USED_ECM:
                    req_type = ECM_BASED;
                    break;

                    case SET_SLOT_USED_FECM:
                    req_type = FECM_BASED;
                    break;

                    case SET_SLOT_USED_PUR_BUNDLE:
                    req_type = PUR_BUNDLE_BASED;
                    break;

                    default:
                    break;
                }

                status = PurchaseStatusExchangeInitiate(&return_event_ref, &return_option_number, problem, &slot_number, &ca_service_id);

                if(status == GCA_OK)
                {
                    /*Request from Jupiter the purchase of an option*/
                    status = RequestOptionPurchase( enq_event_ref,
                                                    f_option_sets[set_index].x_connection,
                                                    &f_option_sets[set_index].sub_set[sub_set_index].stream_id_desc,
                                                    option_number,
                                                    action,
                                                    purchase_method,
                                                    req_type,
                                                    NULL);

                    if(status == GCA_OK)
                    {
                        /*Pend on semaphore until we have the event back from Jupiter indicating the success of this purchase request*/

                        /*PpvOptionsPurchaseOption() will copy the data to the ptrs supplied to the data exchange
                        and  post the semaphore back allowing us to run on*/
                        if(PendOnSemaphore(WAIT_JUPITER_PPV_EVENT) == GCA_OK)
                        {
                            /*Makesure that we are looking at a return for the correct option number*/
                            if(return_option_number == option_number)
                            {
                                /*If the purchase was successful*/
                                if(*problem == 0)
                                {
                                    /*Return the account_tag as slot number*/
                                    *account_tag = (TAG)((ULONG)slot_number);
                                }
                                else
                                {
                                    status = GCA_ACTION_FAILED;
                                }
                            }
                            else
                            {
                                status = GCA_UNSPECIFIED;
                                CaAssert(CA_PPV_UNMATCHED_EVENT_REF_ERROR);
                            }
                        }
                        else
                        {
                            f_purchase_status_exchange.status = AWAITING_INIT;
                            status = GCA_UNSPECIFIED;
                            CaAssert(CA_PPV_SEM_PEND_ERROR);
                        }
                    }
                    else  /* ULive00870918 */
                    {
                        f_purchase_status_exchange.status = AWAITING_INIT;
                        status = GCA_UNSPECIFIED;
                    }
                }
            }
            else
            {
                status = GCA_UNSPECIFIED;
                CaAssert(CA_PPV_SUB_SET_ERROR);
            }
        }
        else /*Invalid tag*/
        {
            status = GCA_INVALID_PARAMETERS;
            CaAssert(CA_PPV_INVALID_OPTION_TAG_ERROR);
        }
    }
    else
    {
        status = GCA_UNSPECIFIED;
        CaAssert(CA_PPV_SET_ERROR);
    }

    return (status);
}

/* ULive01144254-Head End Purchase history implementation needs to be done  */
/******************************************************************************
 *
 *  Function Name : GetPurchaseHistoryforHep
 *  Description   :Purchase history request done for Head end purchase
 *
 *
 *  Parameters    : history_request         filter info passed for history request
 *                  history_handle          handle for the history request
 *  Changes       :none
 *  Returns       :status
 *
 ******************************************************************************/

GCA_STATUS GetPurchaseHistoryforHep(PURCHASE_HISTORY_REQUEST *history_request, ULONG *history_handle)
{
    GCA_STATUS status = GCA_OK;
    BOOLEAN info_available = FALSE;
    ULONG bytes_added = 0;
    UBYTE SGWAddr[MAX_SERVER_PATH_LENGTH] = {0};
    UBYTE group_desc_purchase_history_request[MAX_PURCHASE_REQUEST_DESC_LENGTH] = {0};

#ifdef OCT_USED
    CORE_GetSecureGatewayAddr(&info_available, SGWAddr);
#else
/*ToDo  get the SGW address from hardcoded values if OCT is not supported */
#endif
    HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetPurchaseHistoryforHep","SGWAddr:%s info_available:%d", SGWAddr, info_available));
    if(info_available)
    {
        SetHEPHostHeader(SGWAddr, (const char *)HEP_PURCHASE_HISTORY_REQUEST_STRING);
        HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetPurchaseHistoryforHep","Updated SGWAddr:%s ", SGWAddr));
        CreateGroupDescForPurchaseHistoryRequest(group_desc_purchase_history_request, history_request, SGWAddr, &bytes_added);

        if((status = CaApi_GetPurchaseHistory((unsigned char*)&f_app_id_desc, (unsigned char *)group_desc_purchase_history_request, bytes_added, history_handle)) != GCA_OK)
        {
            status = ConvertStatusJupiterToCore(status);
        }
    }
    else
    {
        status = GCA_ACTION_FAILED;
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name : GetPurchaseHistoryDataforHep
 *  Description   :get the history data acquired and stored in verifier memory
 *
 *
 *  Parameters    :history_handle                       handle of the request made
 *                  buffer                              buffer to store the history data
 *                  purchase_history_buffer_size        size of the buffer
 *  Changes       :purchase_history_buffer_size
 *  Returns       :status
 *
 ******************************************************************************/

GCA_STATUS GetPurchaseHistoryDataforHep(ULONG history_handle, UBYTE *buffer, ULONG *purchase_history_buffer_size)
{
    GCA_STATUS status = GCA_OK;

    if((status = CaApi_GetPurchaseHistoryData((unsigned char*)&f_app_id_desc, history_handle, buffer, purchase_history_buffer_size)) != GCA_OK)
    {
        status = ConvertStatusJupiterToCore(status);
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : PpvSetHEPHostHeader
 *  Description   : Set Host header for HEP purchase request
 *
 *
 *  Parameters    : [in] host_hdr: Host header string to set.
 *
 *  Changes     :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS PpvSetHEPHostHeader(UBYTE * host_hdr)
{
    GCA_STATUS status = GCA_OK;

    HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PpvSetHEPHostHeader","host_hdr: %s", (host_hdr == NULL)? "NULL" : host_hdr));
    if (host_hdr == NULL){
        f_hep_host_hdr[0]= '\0';
    }
    else{
        strncpy(f_hep_host_hdr, host_hdr, HEP_MAX_HOST_HEADER_LEN);
        f_hep_host_hdr[HEP_MAX_HOST_HEADER_LEN-1] = '\0';
    }

    HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PpvSetHEPHostHeader","f_hep_host_hdr: %s", f_hep_host_hdr));
    return status;
}


/******************************************************************************
 *
 *  Function Name : SetHEPHostHeader
 *  Description   :Append HOST header for the HEP purchase request. HOST header is set to default
 *                      value is user has not modified otherwise user set value.
 *
 *  Parameters    :[_IN_OUT_] host_hdr: Host header for HEP request
 *
 *  Changes       :none
 *  Returns       : NONE
 *
 ******************************************************************************/
static void SetHEPHostHeader(UBYTE* reqStr, const char *append_str)
{
    if(f_hep_host_hdr[0] != '\0')
    {
         strcat((char *)reqStr, f_hep_host_hdr);
    }
    else
    {
         strcat((char *)reqStr, HEP_HOST_HEADER);
    }

    strcat((char *)reqStr, append_str);

    return;
}

/******************************************************************************
 *
 *  Function Name : PpvOptionsHandleOptionData
 *  Description   :
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS PpvOptionsHandleOptionData(const DVB_EVENT_REF *event_ref, UBYTE ent_type, UBYTE ent_status, CA_DATA *price_view, CA_DATA *price_view_and_record, CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL *extra_info)
{
  GCA_STATUS status;

  /*Transfer the data from Jupiter to the APP*/
  status = OptionDataExchangeTransfer(event_ref, ent_type, ent_status, price_view, price_view_and_record, extra_info);

  return (status);
}

/******************************************************************************
 *
 *  Function Name : IsEventMatched
 *  Description   :It check for the events passed to the function are same or not
 *
 *
 *  Parameters    :ex_event_ref     event refrence to be compared with
 *                  event_ref       event received from verifier
 *
 *  Changes       :none
 *  Returns       :TRUE or FALSE
 *
 ******************************************************************************/
static BOOLEAN IsEventMatched(const DVB_EVENT_REF *ex_event_ref, const DVB_EVENT_REF *event_ref)
{
    BOOLEAN status = FALSE;

    if(ex_event_ref != NULL
            && event_ref != NULL
            && ex_event_ref->event_id == event_ref->event_id
            && ex_event_ref->service_id == event_ref->service_id
            && ex_event_ref->transport_stream_id == event_ref->transport_stream_id
            && ex_event_ref->original_network_id == event_ref->original_network_id)
    {
        status = TRUE;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : PpvOptionsHandlePurchaseStatus
 *  Description   :
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS PpvOptionsHandlePurchaseStatus( const DVB_EVENT_REF *event_ref, UBYTE option_number, ULONG problem, USHORT slot_number, ULONG ca_service_id)
{
    GCA_STATUS status = GCA_UNSPECIFIED;
    BOOLEAN event_matched = FALSE;
    UBYTE err = 0;
#ifdef ENABLE_HEP_SUPPORT
    CASM_PURCHASE_RESPONSE response;
    CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER pur_cb;
#else
    PL_CA_PURCHASE_COMPLETED purchase_complete_desc;
#endif /* ENABLE_HEP_SUPPORT */

    /*
     * CQ 17127: a quick fix to unlock the PDT FECM and so allow subsequent locking
     * (in the APP task) of the currency table. Future enhancement to Core will
     * allow simultaneous access iof PDT sub-tables on a sub-table by sub-table basis.
     */

    CaTableDisableFecm(EVENT_ENQUIRY_SLOT);

    /*This change is done for avoiding PurchaseStatusExchangeInitiate and
    PurchaseStatusExchangeTransfer in case extended API for event purchase
    Will update the event reference while purchase and recheck the response
    sis for the same event*/
    OSSemPend(ca_sem, 0, &err);
    event_matched = IsEventMatched(&f_purchase_event_ref, event_ref);
    OSSemPost(ca_sem);
    /* CQ1464625 : Until the old interface i.e,APICaEventPurchase() is deprecated, the
     * f_purchase_status_exchange.status value is used to differentiate between new and old interface */
    if(event_matched && (f_purchase_status_exchange.status != AWAITING_TRANSFER))
    {
/* ULive01756409:Casm changes to support OTT DRM VOD HE purchase */
#ifdef ENABLE_HEP_SUPPORT
        memset(&response, 0x00, sizeof(CASM_PURCHASE_RESPONSE));
        response.param_type = CASM_PURCHASE_RESPONSE_PARAM_TYPE_CARD;
        response.data.sc.event_ref.event_id = event_ref->event_id;
        response.data.sc.event_ref.service_id = event_ref->service_id;
        response.data.sc.event_ref.transport_stream_id = event_ref->transport_stream_id;
        response.data.sc.event_ref.original_network_id = event_ref->original_network_id;
        response.data.sc.problem = problem;
        response.data.sc.slot_number = slot_number;
        pur_cb = GetPurchasecallback();
        pur_cb(CASM_INVALID_REQUEST_TAG, NULL, &response);
#else
        purchase_complete_desc.tag = SMARTCARD_PURCHASE_TAG;
        purchase_complete_desc.purchase_status_descriptor.sc_purchase_status_descriptor.event_ref.event_id = event_ref->event_id;
        purchase_complete_desc.purchase_status_descriptor.sc_purchase_status_descriptor.event_ref.service_id = event_ref->service_id;
        purchase_complete_desc.purchase_status_descriptor.sc_purchase_status_descriptor.event_ref.transport_stream_id = event_ref->transport_stream_id;
        purchase_complete_desc.purchase_status_descriptor.sc_purchase_status_descriptor.event_ref.original_network_id = event_ref->original_network_id;
        purchase_complete_desc.purchase_status_descriptor.sc_purchase_status_descriptor.problem = problem;
        purchase_complete_desc.purchase_status_descriptor.sc_purchase_status_descriptor.slot_number = slot_number;
        CaOsEventSendToApp(EV_CA_PURCHASE_COMPLETED, &purchase_complete_desc, sizeof(PL_CA_PURCHASE_COMPLETED));
#endif /* ENABLE_HEP_SUPPORT */
    }
    else
    {
        /*Transfer the data from Jupiter to the APP*/
        status = PurchaseStatusExchangeTransfer(event_ref, option_number, problem, slot_number, ca_service_id);

        if(status == GCA_OK)
        {
            /*Post the semaphore back to the OS only if we are pending on the semaphore*/
            /*This will allow PpvOptionsPurchaseOption() to run on and return the data to the APP*/
            PostSemaphore();
        }
    }

    return (status);
}



/**********************************************************************************************/
/**********************************************************************************************/
/**********************************************************************************************/


/******************************************************************************
 *
 *  Function Name : RequestNumberOfPurchaseOptions
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS RequestNumberOfPurchaseOptions( const DVB_EVENT_REF *event_ref,
                                                  void *x_connection,
                                                  JUPITER_STREAM_ID *stream_id,
                                                  REQ_TYPE req_type)
{
  GCA_STATUS status = GCA_UNSPECIFIED;
  DATA_SOURCE_DESCRIPTOR data_source_desc;
  SERVICE_IDENTIFIER_DESCRIPTOR service_id_desc;
  STREAM_REFERENCE_DESCRIPTOR stream_ref_desc;
  PURCHASE_INFO_DESCRIPTOR purchase_info_desc;
  USHORT fecm_sel_index;

  if(req_type== FECM_BASED)
  {
    /*Acquire the FECM and once the FECM has come in, call CaApi_PurchaseAction*/
    status = RequestFecmPurchaseOptions(event_ref, x_connection, stream_id);
  }
  else if(req_type == ECM_BASED)
  {
    /*ECM based enquiry*/
    CreateDataSourceDesc(x_connection, &data_source_desc);
    CreateServiceIdDesc(event_ref, &service_id_desc);

    CreateStreamReferenceDesc(stream_id->stream_number, stream_id->stream_type, &stream_ref_desc);
    CreatePurchaseInfoDesc(GET_NUMBER_OF_PURCHASE_OPTIONS, 0x00, 0x00, 0x00, &purchase_info_desc, NULL);

#ifdef CA_PPV_STORE_DEBUG
    CaInfo("Get NUM purch options Evt: %u Sn: %u St: %u", event_ref->event_id, stream_id->stream_number, stream_id->stream_type);
#endif

    if((status = CaApi_PurchaseAction( (unsigned char*)&f_app_id_desc,
                                       (unsigned char*)&data_source_desc,
                                       (unsigned char*)&service_id_desc,
                                       (unsigned char*)&stream_ref_desc,
                                       (unsigned char*)&purchase_info_desc,
                                       NULL,
                                       NULL,
                                       NULL)) != GCA_OK)
    {
      CaAssert(CA_PPV_JUPITER_GET_NUMBER_OPTIONS_ERROR);
      status = ConvertStatusJupiterToCore(status);
    }
  }
  else    /*Purchase_bundle based*/
  {
    if(FindSlotWithEventRef(event_ref, &fecm_sel_index) == OK)
    {
        CreateDataSourceDesc(f_fecm_selected[fecm_sel_index].x_connection, &data_source_desc);
        CreateFECMServiceIdDesc(f_fecm_selected[fecm_sel_index].request_id, &f_fecm_selected[fecm_sel_index].event_ref, &service_id_desc);
        CreateStreamReferenceDesc(f_fecm_selected[fecm_sel_index].stream_id.stream_number, \
                                  f_fecm_selected[fecm_sel_index].stream_id.stream_type, &stream_ref_desc);
        CreatePurchaseInfoDesc(GET_NUMBER_OF_PURCHASE_OPTIONS, 0x00, 0x00, 0x00, &purchase_info_desc, NULL);

#ifdef CA_PPV_STORE_DEBUG
        CaInfo("Get NUM purch options: Purchase Bundle");
#endif

        if ((status = CaApi_PurchaseAction( (unsigned char*)&f_app_id_desc,
                                 (unsigned char*)&data_source_desc,
                                 (unsigned char*)&service_id_desc,
                                 (unsigned char*)&stream_ref_desc,
                                 (unsigned char*)&purchase_info_desc,
                                 NULL,
                                 f_fecm_selected[fecm_sel_index].purchase_bundle,
                                 NULL)) != GCA_OK)
        {
            CaAssert(CA_PPV_JUPITER_GET_OPTIONS_DATA_ERROR);
            status = ConvertStatusJupiterToCore(status);
        }
    }
  }

  return (status);
}


/******************************************************************************
 *
 *  Function Name : RequestPurchaseOptionData
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS RequestPurchaseOptionData(const DVB_EVENT_REF *event_ref,
                                         void *x_connection,
                                         JUPITER_STREAM_ID *stream_id,
                                         UBYTE option_number,
                                         REQ_TYPE req_type)
{
    GCA_STATUS status = GCA_OK;
    DATA_SOURCE_DESCRIPTOR data_source_desc;
    SERVICE_IDENTIFIER_DESCRIPTOR service_id_desc;
    STREAM_REFERENCE_DESCRIPTOR stream_ref_desc;
    PURCHASE_INFO_DESCRIPTOR purchase_info_desc;
    unsigned char *fecm_ptr = NULL;
    USHORT fecm_sel_index;

    CreateDataSourceDesc(x_connection, &data_source_desc);
    CreateStreamReferenceDesc(stream_id->stream_number, stream_id->stream_type, &stream_ref_desc);
    CreatePurchaseInfoDesc(GET_PURCHASE_OPTION_DATA, option_number, 0x00, 0x00, &purchase_info_desc, NULL);

    if (req_type == ECM_BASED)
    {   /* ECM case */
        CreateServiceIdDesc(event_ref, &service_id_desc);
    }
    else if(req_type == FECM_BASED)
    {
        if(f_fecm_selected[EVENT_ENQUIRY_SLOT].status == FECM_STATUS_ACQUIRED)
        {
            fecm_ptr = CaTableGetFECM(f_fecm_selected[EVENT_ENQUIRY_SLOT].request_id);
            CreateFECMServiceIdDesc(f_fecm_selected[EVENT_ENQUIRY_SLOT].request_id, event_ref, &service_id_desc);
        }
    }
    else /*Purchase Bundle based*/
    {   /* ECM case */
         if(FindSlotWithEventRef(event_ref, &fecm_sel_index) == OK)
          {
               fecm_ptr = f_fecm_selected[fecm_sel_index].purchase_bundle;
               CreateFECMServiceIdDesc(f_fecm_selected[fecm_sel_index].request_id, event_ref, &service_id_desc);
         }
    }

    if(status == GCA_OK)
    {
#ifdef CA_PPV_STORE_DEBUG
        CaInfo("CaApi_PurchaseAction() Evt: %u Sn: %u St: %u Opt: %u", event_ref->event_id,
                                                                 stream_id->stream_number,
                                                                 stream_id->stream_type,
                                                                 option_number);
#endif
        if((status = CaApi_PurchaseAction( (unsigned char*)&f_app_id_desc,
                                       (unsigned char*)&data_source_desc,
                                       (unsigned char*)&service_id_desc,
                                       (unsigned char*)&stream_ref_desc,
                                       (unsigned char*)&purchase_info_desc,
                                       NULL,
                                       fecm_ptr,
                                       NULL)) != GCA_OK)
        {
            CaAssert(CA_PPV_JUPITER_GET_NUMBER_OPTIONS_ERROR);
            status = ConvertStatusJupiterToCore(status);
        }
    }

    return (status);
}


/******************************************************************************
 *
 *  Function Name : RetrievePurchaseOptionData
 *  Description   : Extracts option data from stored payload
 *
 *  Parameters    :const DVB_EVENT_REF *event_ref - to locate the option set
                   JUPITER_STREAM_ID *stream_id - to locate the subset
                   UBYTE option_number - option num within subset
 *
 *  Changes       :
 *  Returns       :GCA_OK / GCA_UNSPECIFIED
 *
 ******************************************************************************/
static GCA_STATUS RetrievePurchaseOptionData(const DVB_EVENT_REF *event_ref,
                                             JUPITER_STREAM_ID *stream_id,
                                             UBYTE option_number)
{
  GCA_STATUS status = GCA_UNSPECIFIED;
  int set_index;
  int sub_set_index;
  UBYTE *payload_ptr;
  ULONG *payload_length;

  if (option_number < CA_MAX_SUB_SET_OPTS)
  {
    if (LocateSetByEventRef(event_ref, &set_index) == GCA_OK)
    {
      if (LocateSubSetByStreamId(stream_id, set_index, &sub_set_index) == GCA_OK)
      {
        if (f_option_sets[set_index].sub_set[sub_set_index].option_payload[option_number] != NULL)
        {
          payload_ptr = (UBYTE*)CORE_MLock(f_option_sets[set_index].sub_set[sub_set_index].option_payload[option_number]);
          payload_length = &f_option_sets[set_index].sub_set[sub_set_index].pl_len_status[option_number];

          if (payload_ptr != NULL)
          {
#ifdef CA_PPV_STORE_DEBUG
            CaInfo("RetrievePurchaseOptionData() Evt: %u Sn: %u St: %u Opt: %u", event_ref->event_id,
                                                                                 stream_id->stream_number,
                                                                                 stream_id->stream_type,
                                                                                 option_number);
#endif
            /* CQ760217 - If purchase option data is not available, then return
               error to EPG. */
            /* extract option data - uses globals to exchange data */
            status = CaPpvHandlePurchaseOptionData(*payload_length, payload_ptr);

            /* Finished with payload so unlock it */
            CORE_MUnlock(f_option_sets[set_index].sub_set[sub_set_index].option_payload[option_number]);
          }
        }
        else
        {
          CaAssert(CA_PPV_GET_STORED_PAYLOAD_ERROR);
        }
      }
    }
  }
  return (status);
}
#ifdef PULL_EMM
/******************************************************************************
 *
 *  Function Name : HEPCreateGroupDescForAuthorizeData
 *  Description   :Builds the Group descriptor For View Report
 *
 *  Parameters    :group_desc_purchase_request    pointer to group desc
 *                 offer_id   offer Id
 *                 server_path     server path information
 *                 no_of_params      number of parameters  *
 *                 bytes_added     number of bytes added to the group descriptor
 *  Returns       :none
 ******************************************************************************/
static void HEPCreateGroupDescForAuthorizeData(UBYTE *group_desc_purchase_request, ULONG offer_id,
                UBYTE *server_path,UBYTE no_of_params,HANDLE  price_tag)
{
    ULONG bytes_added = 0;

    CA_PURCHASE_INFO purchase_info ;
    HEADEND_PURCHASE_INFO *pPurchase_desc = NULL;
    memset(&purchase_info, 0x00, sizeof(CA_PURCHASE_INFO));

    purchase_info.tag = HEP_PURCHASE_TAG;
    pPurchase_desc= &purchase_info.info.hep_info;
    pPurchase_desc->offer_id = offer_id;
    if(NULL != price_tag)
    {
        purchase_info.info.hep_info.price = (UBYTE *) CORE_MLock(price_tag);
        purchase_info.info.hep_info.price_length = strlen(purchase_info.info.hep_info.price);
    }
    group_desc_purchase_request[0] = GROUP_DESCRIPTOR_TAG;  /*Tag*/

    CreateSGWUrlDesc(&(group_desc_purchase_request[2]), server_path, &bytes_added);
    CreateOfferDataDesc(pPurchase_desc, &(group_desc_purchase_request[bytes_added + 2]), &bytes_added);

    group_desc_purchase_request[1] = bytes_added ;

    if(bytes_added > MAX_PURCHASE_REQUEST_DESC_LENGTH)
    {
        HEP_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"HEPCreateGroupDescForAuthorizeData",
                                  "CRITICAL FAILURE bytes added has excedded the maximum limit"));
    }
}

/******************************************************************************
 *
 *  Function Name : ActionRequestPurchaseData
 *  Description   : Sending Pull EMM request/Update price request to Verifier via 
                HEP_GET_AUTHORIZATION_DATA/UPDATE_CUMULATIVE_BALANCE_ACTION action
 *
 *  Parameters    :[IN] payload_data - Which carries offer id and price details
 *
 *  Changes       :
 *  Returns       :STATUS GCA_OK - success
 *                         GCA_ACTION_FAILED - Failure
 *
 ******************************************************************************/
GCA_STATUS ActionRequestPurchaseData(void *payload)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    SERVICE_IDENTIFIER_DESCRIPTOR service_id_desc;
    PURCHASE_INFO_DESCRIPTOR purchase_info_desc;
    HEP_METADATA_TAG_VALUE hep_metadata = {NULL, NULL};
    BOOLEAN info_available = FALSE;
    UBYTE SGWAddr[MAX_SERVER_PATH_LENGTH] = {0};
    UBYTE group_desc_purchase_request[MAX_PURCHASE_REQUEST_DESC_LENGTH] = {0};
    CA_PURCHASE_DATA_REQ_PL *payload_data = (CA_PURCHASE_DATA_REQ_PL*)payload;

    HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ActionRequestPurchaseData","Entry"));

    /* creating a dummy service_id_desc*/
    service_id_desc.descriptor_tag = SERVICE_IDENTIFIER_DESCRIPTOR_TAG;
    service_id_desc.descriptor_length = SERVICE_IDENTIFIER_DESCRIPTOR_LENGTH;

    if(payload_data->req_type == CA_PURCHASE_REQ_TYPE_HEP_AUTHORIZATION_DATA)
    {
        CreatePurchaseInfoDesc(HEP_GET_AUTHORIZATION_DATA, 0x00, 0x00, 0x00, &purchase_info_desc, NULL);
    }
    else
    {
        CreatePurchaseInfoDesc(UPDATE_CUMULATIVE_BALANCE_ACTION, 0x00, 0x00, 0x0A, &purchase_info_desc, NULL);
    }

#ifdef OCT_USED
        CORE_GetSecureGatewayAddr(&info_available, SGWAddr);
#endif
    if(info_available)
    {
        SetHEPHostHeader(SGWAddr, (const char *)HEP_PURCHASE_REQUEST_STRING);
        HEPCreateGroupDescForAuthorizeData(group_desc_purchase_request, 
                                          payload_data->offer_id,
                                          SGWAddr,
                                          1,
                                          payload_data->price_tag);
    }
    status = CaApi_PurchaseAction((unsigned char*)&f_app_id_desc,
              NULL,
              (unsigned char*)&service_id_desc,
              NULL,
              (unsigned char*)&purchase_info_desc,
              NULL,
              NULL,
              (unsigned char*)&group_desc_purchase_request);
    if(NULL != payload_data->price_tag)
    {
        CORE_MUnlock((const HANDLE)payload_data->price_tag);
        CORE_MFree(payload_data->price_tag);
    }
    HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ActionRequestPurchaseData","status: %u ",status));
    return status;
}
#endif
/******************************************************************************
 *
 *  Function Name : HEPSendViewStatusReport
 *  Description   : Extracts the purchase receipt adn creates purchase info desc and group
 *                  desc purchase request
 *
 *  Parameters    :offer_id
 *                 no_of_params      number of parameters
 *                 pHep_metadata_info  pointer to the metadata info
 *
 *  Changes       :None
 *  Returns       :NDS_STATUS
 *
 ******************************************************************************/

#ifdef HEP_BILL_ON_VIEW_USED
GCA_STATUS HEPSendViewStatusReport(ULONG offer_id, UBYTE no_of_params,
                                HEP_METADATA_TAG_VALUE *pHep_metadata_info)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_INFO_DESCRIPTOR purchase_info_desc = {0};
    SERVICE_IDENTIFIER_DESCRIPTOR service_id_desc = {0};
    BOOLEAN info_available = FALSE;
    UBYTE SGWAddr[MAX_SERVER_PATH_LENGTH] = {0};
    UBYTE group_desc_purchase_request[MAX_PURCHASE_REQUEST_DESC_LENGTH] = {0};
    /* creating a dummy service_id_desc*/
    service_id_desc.descriptor_tag = SERVICE_IDENTIFIER_DESCRIPTOR_TAG;
    service_id_desc.descriptor_length = SERVICE_IDENTIFIER_DESCRIPTOR_LENGTH;

#ifdef OCT_USED
    CORE_GetSecureGatewayAddr(&info_available, SGWAddr);
#endif

    if(info_available)
    {
        SetHEPHostHeader(SGWAddr, (const char *)HEP_PURCHASE_VIEWED_EVENT_REQUEST_STRING);
        HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HEPSendViewStatusReport","Updated SGWAddr:%s ", SGWAddr));
        HEPCreateGroupDescForViewReport(group_desc_purchase_request, offer_id,
                                        SGWAddr, no_of_params, pHep_metadata_info);
        CreatePurchaseInfoDesc(HEP_VIEWING_REPORT, 0x00, 0x00, 0x00,
                            &purchase_info_desc, HEP_VIEWED_REQUEST_TAG );
        status = CaApi_PurchaseAction((unsigned char*)&f_app_id_desc,
                      NULL,
                      (unsigned char*)&service_id_desc,
                      NULL,
                      (unsigned char*)&purchase_info_desc,
                      NULL,
                      NULL,
                      (unsigned char*)&group_desc_purchase_request);
    }
     HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HEPSendViewStatusReport","status: %u \n",status));
     return (status);
 }
/******************************************************************************
 *
 *  Function Name : HEPCreateGroupDescForViewReport
 *  Description   :Builds the Group descriptor For View Report
 *
 *  Parameters    :group_desc_purchase_request    pointer to group desc
 *                 offer_id   offer Id
 *                 server_path     server path information
 *                 no_of_params      number of parameters
 *                 pHep_metadata_info  pointer to the metadata info
 *                 bytes_added     number of bytes added to the group descriptor
 *  Returns       :none
 ******************************************************************************/
static void HEPCreateGroupDescForViewReport(UBYTE *group_desc_purchase_request, ULONG offer_id,
                UBYTE *server_path,UBYTE no_of_params, HEP_METADATA_TAG_VALUE *pHep_metadata_info)
{
    ULONG bytes_added = 0;

    CA_PURCHASE_INFO purchase_info ;
    HEADEND_PURCHASE_INFO *pPurchase_desc = NULL;
    memset(&purchase_info, 0x00, sizeof(CA_PURCHASE_INFO));

    purchase_info.tag = HEADEND_PURCHASE_TAG;
    pPurchase_desc= &purchase_info.info.hep_info;
    pPurchase_desc->offer_id = offer_id;

    group_desc_purchase_request[0] = GROUP_DESCRIPTOR_TAG;  /*Tag*/

    CreateSGWUrlDesc(&(group_desc_purchase_request[2]), server_path, &bytes_added);
    CreateOfferDataDesc(pPurchase_desc, &(group_desc_purchase_request[bytes_added + 2]), &bytes_added);
    HEPBuildMetaDataDesc(&(group_desc_purchase_request[bytes_added + 2]), no_of_params,
                                                    pHep_metadata_info, &bytes_added);
    group_desc_purchase_request[1] = bytes_added ;

    if(bytes_added > MAX_PURCHASE_REQUEST_DESC_LENGTH)
        {
        HEP_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"HEPCreateGroupDescForViewReport",
                                  "CRITICAL FAILURE bytes added has excedded the maximum limit"));
        }
}
/******************************************************************************
 *
 *  Function Name : HEPBuildMetaDataDesc
 *  Description   :Builds the Group descriptor For View Report
 *
 *  Parameters    :pMetaData_desc    pointer to group desc
 *                 no_of_params      number of parameters
 *                 pHep_metadata_info  pointer to the metadata info
 *                 bytes_added     number of bytes added to the group descriptor
 *  Returns       :none
 ******************************************************************************/
static void HEPBuildMetaDataDesc(UBYTE *pMetaData_desc, UBYTE no_of_params,
                HEP_METADATA_TAG_VALUE *pHep_metadata_info, ULONG *bytes_added)
{
    USHORT indx =0;
    HEP_METADATA_TAG_VALUE *pTemp_Hep_metadata_info = NULL;
    UBYTE count = 0;
    USHORT tag_len = 0;
    USHORT value_len = 0;
    USHORT total_len = 0;
    pTemp_Hep_metadata_info = pHep_metadata_info;

    pMetaData_desc[0] = HEP_METADATA_PARAMS_TAG;
    indx = 2;/*two bytes for tag and total length */

    for( count = 0; count < no_of_params; count++)
    { /* as per the current implementation only one metadata info is used */
        tag_len = strlen((const char*)pTemp_Hep_metadata_info->tag);
        value_len  = strlen((const char*)pTemp_Hep_metadata_info->value);

        pMetaData_desc[indx++] = tag_len;/*total length of 1st desc*/

        memcpy((void *)&pMetaData_desc[indx],(const void *)pTemp_Hep_metadata_info->tag,(size_t)tag_len);

        indx += tag_len;

        pMetaData_desc[indx++] = (value_len);/*total length of 2nd desc*/

        memcpy((void *)&pMetaData_desc[indx],(const void *)pTemp_Hep_metadata_info->value,(size_t)value_len);

        indx += (value_len);

        total_len += (tag_len + value_len + 2);

        pTemp_Hep_metadata_info++;
    }

    pMetaData_desc[1] = total_len;/*total length of metadata payload*/
    *bytes_added += (total_len + 2);
}
#endif

/******************************************************************************
 *
 *  Function Name : PpvOptionsPurchaseOptionEx
 *  Description   : As the API is getting extended PpvOptionsPurchaseOption also
 *                  extended so that while deprecating old API, even
 *                  PpvOptionsPurchaseOption can be made deprecated
 *
 *
 *  Parameters    :[IN]slot_status
 *
 *  Changes       :[OUT]req_type
 *  Returns       :None
 *
 ******************************************************************************/
GCA_STATUS PpvOptionsPurchaseOptionEx(const DVB_EVENT_REF *enq_event_ref, TAG option_tag, CA_PURCHASE_INFO *ca_purchase_data)
{
    int set_index;
    int sub_set_index;
    UBYTE option_number;
    UBYTE purchase_method;
    UBYTE action;
    UBYTE price_type_index;
    /* CQ: 863468 */
    REQ_TYPE req_type = (REQ_TYPE)0;
    GCA_STATUS status = GCA_OK;

    do
    {
        /*Locate option set*/
        if(LocateSetByEventRef(enq_event_ref, &set_index) != GCA_OK)
        {
            status = GCA_UNSPECIFIED;
            CaAssert(CA_PPV_SET_ERROR);
            break;
        }
        /*Decode the tag into sub set indx and option number*/
        if(DecodeOptionDataTag(option_tag, &sub_set_index, &option_number, &price_type_index) != GCA_OK)
        {
            status = GCA_INVALID_PARAMETERS;
            CaAssert(CA_PPV_INVALID_OPTION_TAG_ERROR);
            break;
        }
        /*Makesure that this subset does exist*/
        if(f_option_sets[set_index].sub_set[sub_set_index].status == SLOT_UNUSED)
        {
            status = GCA_UNSPECIFIED;
            CaAssert(CA_PPV_SUB_SET_ERROR);
            break;
        }
        if(ca_purchase_data == NULL)/* CQ989672-HEP Implementation */
        {
            status = GCA_INVALID_PARAMETERS;
            CaAssert(CA_PPV_INVALID_OPTION_TAG_ERROR);
            break;
        }
        if(ca_purchase_data->tag == HEADEND_PURCHASE_TAG)
        {
            purchase_method = ca_purchase_data->info.hep_info.purchase_method;
            action = CA_HEADEND_PURCHASE;
        }
        else
        {
            purchase_method = ca_purchase_data->info.sc_purchase_info.purchase_method;

            if(price_type_index == 0)
            {
                action = CA_VIEW_ONLY;
            }
            else
            {
                action = CA_VIEW_AND_TAPE;
            }
        }

        GetRequestTypeFromSlotStatus(f_option_sets[set_index].status, &req_type);

        /*Request from Jupiter the purchase of an option*/
        status = RequestOptionPurchase( enq_event_ref,
                                            f_option_sets[set_index].x_connection,
                                            &f_option_sets[set_index].sub_set[sub_set_index].stream_id_desc,
                                            option_number,
                                            action,
                                            purchase_method,
                                            req_type,
                                            ca_purchase_data);

    }while(FALSE);

    return (status);
}
/******************************************************************************
 *
 *  Function Name : RequestOptionPurchaseWithCAPurchaseInfo
 *  Description   : Process the purchase request based on CA Purchase Info
 *
 *  Parameters    : data_source_desc,service_id_desc,stream_ref_desc,purchase_info_desc
 *                  & ca_purchase_data
 *
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS RequestOptionPurchaseWithCAPurchaseInfo(  const DVB_EVENT_REF *event_ref,
                                                            UBYTE * data_source_desc,
                                                            UBYTE * service_id_desc,
                                                            UBYTE * stream_ref_desc,
                                                            UBYTE * purchase_info_desc,
                                                            UBYTE * fecm_ptr,
                                                            CA_PURCHASE_INFO *ca_purchase_data)
{
    GCA_STATUS status = GCA_OK;
    HANDLE memory_tag_group_desc = NULL;
    UBYTE * group_desc = NULL;
    BOOLEAN info_available = FALSE;
    UBYTE SGWAddr[MAX_SERVER_PATH_LENGTH] = {0};
    UBYTE group_desc_purchase_request[MAX_PURCHASE_REQUEST_DESC_LENGTH] = {0};
    UBYTE err = 0;

    OSSemPend(ca_sem, 0, &err);
    f_purchase_event_ref.event_id = event_ref->event_id;
    f_purchase_event_ref.service_id = event_ref->service_id;
    f_purchase_event_ref.transport_stream_id = event_ref->transport_stream_id;
    f_purchase_event_ref.original_network_id = event_ref->original_network_id;
    OSSemPost(ca_sem);

    if(HEADEND_PURCHASE_TAG == ca_purchase_data->tag)
    {
#ifdef OCT_USED
        CORE_GetSecureGatewayAddr(&info_available, SGWAddr);
#endif
        HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"RequestOptionPurchaseWithCAPurchaseInfo","SGWAddr:%s info_available:%d", SGWAddr, info_available));
        if(info_available)
        {
            SetHEPHostHeader(SGWAddr, (const char *)HEP_PURCHASE_REQUEST_STRING);
            HEP_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"RequestOptionPurchaseWithCAPurchaseInfo","Updated SGWAddr:%s ", SGWAddr));
            CreateGroupDescForHeadEndPurchase(group_desc_purchase_request, ca_purchase_data, SGWAddr);
        }
        else
        {
            status = GCA_ACTION_FAILED;
        }
    }
    else if(SMARTCARD_PURCHASE_TAG  == ca_purchase_data->tag)
    {
        memory_tag_group_desc = CreateGroupDescForSmartCardPurchase(&group_desc, ca_purchase_data, purchase_info_desc);
        if(NULL == memory_tag_group_desc)
        {
            status = GCA_ACTION_FAILED;
        }
    }

    if(GCA_OK == status)
    {
        if(NULL == group_desc)
        {
             group_desc = purchase_info_desc;
        }
        status = CaApi_PurchaseAction( (unsigned char*)&f_app_id_desc,
                                           (unsigned char*)data_source_desc,
                                           (unsigned char*)service_id_desc,
                                           (unsigned char*)stream_ref_desc,
                                           (unsigned char*)group_desc,
                                           NULL,
                                           fecm_ptr,
                                           (unsigned char*)group_desc_purchase_request);
    }
    if( NULL != memory_tag_group_desc )
    {
        CORE_MUnlock((const HANDLE)memory_tag_group_desc);
        CORE_MFree((const HANDLE)memory_tag_group_desc);
        memory_tag_group_desc = NULL;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : RequestOptionPurchase
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS RequestOptionPurchase(  const DVB_EVENT_REF *event_ref,
                                          void *x_connection,
                                          JUPITER_STREAM_ID *stream_id,
                                          UBYTE option_number,
                                          UBYTE action,
                                          UBYTE method,
                                          REQ_TYPE req_type,
                                          CA_PURCHASE_INFO *ca_purchase_data)
{
    GCA_STATUS status = GCA_OK;
    DATA_SOURCE_DESCRIPTOR data_source_desc;
    SERVICE_IDENTIFIER_DESCRIPTOR service_id_desc;
    STREAM_REFERENCE_DESCRIPTOR stream_ref_desc;
    PURCHASE_INFO_DESCRIPTOR purchase_info_desc;
    unsigned char *fecm_ptr = NULL;
    unsigned char jaction = 0;
    unsigned char jmethod = 0;
    USHORT fecm_sel_index;

    do
    {

        /*Convert NDS action to Jupiter action*/
        ConvertCoreActionToJupiterAction(action, &jaction);

        /*Convert NDS purchase method to Jupiter purchase method*/
        ConvertCorePurchaseMethodToJupiterPurchaseMethod(method, &jmethod);

        CreateDataSourceDesc(x_connection, &data_source_desc);
        CreateStreamReferenceDesc(stream_id->stream_number, stream_id->stream_type, &stream_ref_desc);
        CreatePurchaseInfoDesc(jaction, option_number, jmethod, 0x00, &purchase_info_desc, NULL);


        if(req_type == ECM_BASED)
        {
            CreateServiceIdDesc(event_ref, &service_id_desc);
        }
        else if(req_type == FECM_BASED)
        {
            if(f_fecm_selected[EVENT_ENQUIRY_SLOT].status == FECM_STATUS_ACQUIRED)
            {
                fecm_ptr = CaTableGetFECM(f_fecm_selected[EVENT_ENQUIRY_SLOT].request_id);
                CreateFECMServiceIdDesc(f_fecm_selected[EVENT_ENQUIRY_SLOT].request_id, event_ref, &service_id_desc);
            }
        }
        else /*Purchase Bundle based*/
        {
            if(FindSlotWithEventRef(event_ref, &fecm_sel_index) == OK)
              {
                   fecm_ptr = f_fecm_selected[fecm_sel_index].purchase_bundle;
                   CreateFECMServiceIdDesc(f_fecm_selected[fecm_sel_index].request_id, event_ref, &service_id_desc);
             }
        }

        if(ca_purchase_data != NULL)
        {
            status = RequestOptionPurchaseWithCAPurchaseInfo(event_ref,
                                                    (unsigned char*)&data_source_desc,
                                                    (unsigned char*)&service_id_desc,
                                                    (unsigned char*)&stream_ref_desc,
                                                    (unsigned char*)&purchase_info_desc,
                                                    fecm_ptr,
                                                    ca_purchase_data);

        }
        else
        {
            status = CaApi_PurchaseAction(  (unsigned char*)&f_app_id_desc,
                                   (unsigned char*)&data_source_desc,
                                   (unsigned char*)&service_id_desc,
                                   (unsigned char*)&stream_ref_desc,
                                   (unsigned char*)&purchase_info_desc,
                                   NULL,
                                   fecm_ptr,
                                   NULL);
        }
        if(status != GCA_OK)
        {
            CaAssert(CA_PPV_JUPITER_GET_NUMBER_OPTIONS_ERROR);
            status = ConvertStatusJupiterToCore(status);
        }

    }while(FALSE);
    return (status);
}

/******************************************************************************
 *
 *  Function Name : FindUnusedSet
 *  Description   : Only supports CA_MAX_SETS of 2
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS FindUnusedSet(REQ_TYPE req_type, int *set_index)
{
    static int pb_set_index = FIRST_PB_SET;
    if(req_type == ECM_BASED)
    {
        *set_index = ECM_OPTION_SET;
    }
    else if(req_type == FECM_BASED)
    {
        *set_index = FECM_OPTION_SET;
    }
    else      /*Purchase Bundle based*/
    {
        if(pb_set_index >= CA_MAX_SETS)
        {
            pb_set_index = FIRST_PB_SET;
        }
        *set_index = pb_set_index++;
    }

    /*If set exists there already then delete*/
    if(f_option_sets[*set_index].status != SLOT_UNUSED)
    {
#ifdef CA_PPV_STORE_DEBUG
        CaInfo("Deleting used set indx: %i", *set_index);
#endif
        DeleteSet(*set_index);
    }

    return (GCA_OK);
}

/******************************************************************************
 *
 *  Function Name : FindUnusedSubSet
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS FindUnusedSubSet(int set_index, int *sub_set_index)
{
  int indx;
  GCA_STATUS status = NOT_OK;

  for(indx = 0 ; indx < CA_MAX_SUB_SETS ; indx++)
  {
    if(f_option_sets[set_index].sub_set[indx].status == SLOT_UNUSED)
    {
      *sub_set_index = indx;
      status = GCA_OK;
      break;
    }
  }

  return (status);
}


/******************************************************************************
 *
 *  Function Name : DeleteSet
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void DeleteSet(int set_index)
{
  int sub_set_index;

  for(sub_set_index = 0 ; sub_set_index < CA_MAX_SUB_SETS ; sub_set_index++)
  {
    DeleteSubSet(set_index, sub_set_index);
  }

  f_option_sets[set_index].no_of_subsets = 0;
  f_option_sets[set_index].no_of_options = 0;
  f_option_sets[set_index].status = SLOT_UNUSED;
}

/******************************************************************************
 *
 *  Function Name : DeleteSubSet
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void DeleteSubSet(int set_index, int sub_set_index)
{
  int opt_index;
  void **option_payload = &f_option_sets[set_index].sub_set[sub_set_index].option_payload[0];
  ULONG *payload_length = &f_option_sets[set_index].sub_set[sub_set_index].pl_len_status[0];

  f_option_sets[set_index].no_of_options -= f_option_sets[set_index].sub_set[sub_set_index].no_of_sub_set_options;

  for (opt_index = 0; opt_index < CA_MAX_SUB_SET_OPTS; opt_index++)
  {
    if (option_payload[opt_index] != NULL)
    {
#ifdef CA_PPV_STORE_DEBUG
      CaInfo("DeleteSubSet() - Free Payload");
#endif
      CORE_MFree(option_payload[opt_index]);
      option_payload[opt_index] = NULL;
    }
    payload_length[opt_index] = PAYLOAD_UNUSED;
  }

  f_option_sets[set_index].sub_set[sub_set_index].no_of_sub_set_components = 0;
  f_option_sets[set_index].sub_set[sub_set_index].no_of_sub_set_options = 0;
  f_option_sets[set_index].sub_set[sub_set_index].status = SLOT_UNUSED;
}

/******************************************************************************
 *
 *  Function Name : LocateSetByEventRef
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS LocateSetByEventRef(const DVB_EVENT_REF *event_ref, int *set_index)
{
    GCA_STATUS status = NOT_OK;
    SHORT i;

    /* In normal scenario, ECM options are obtained for current event, FECM options are
       obtained for future events.
       Whereas for MULTI PPV (MPPV) scenario ECM options
       are obtained as usual and additionally FECM options are processed for current event on
       EPG request through APICaEventEnquiry

        In order to force the check for FECM before ECM, the search for a matching set is
       done from the end    */

    for(i = CA_MAX_SETS-1; i>=0; i--)
    {
          if(f_option_sets[i].status != SLOT_UNUSED)
          {
               if((event_ref->event_id == f_option_sets[i].event_ref.event_id)&&
                    (event_ref->service_id == f_option_sets[i].event_ref.service_id))
               {
                    *set_index = i;
                    status = GCA_OK;
                    break;
               }
          }
    }

    return (status);
}

/******************************************************************************
 *
 *  Function Name : LocateSubSetByStreamId
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS LocateSubSetByStreamId( JUPITER_STREAM_ID *stream_id,
                                      int set_index,
                                      int *sub_set_index)
{
  int indx;
  GCA_STATUS status = NOT_OK;

  for(indx = 0 ; indx < CA_MAX_SUB_SETS ; indx++)
  {
    if(f_option_sets[set_index].sub_set[indx].status != SLOT_UNUSED)
    {
      if((stream_id->stream_number == f_option_sets[set_index].sub_set[indx].stream_id_desc.stream_number)&&
         (stream_id->stream_type == f_option_sets[set_index].sub_set[indx].stream_id_desc.stream_type) )
      {
        *sub_set_index = indx;
        status = GCA_OK;
        break;
      }
    }
  }

  return (status);
}


/******************************************************************************
 *
 *  Function Name : LocateSubSetByCaConditionId
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS LocateSubSetByCaConditionId( ULONG ca_condition_id,
                                           int set_index,
                                           int *sub_set_index)
{
  int indx;
  GCA_STATUS status = NOT_OK;

  for(indx = 0;indx < CA_MAX_SUB_SETS;indx++)
  {
    if(f_option_sets[set_index].sub_set[indx].status != SLOT_UNUSED)
    {
      if(ca_condition_id == f_option_sets[set_index].sub_set[indx].ca_condition_id)
      {
        *sub_set_index = indx;
        status = GCA_OK;
        break;
      }
    }
  }

  return (status);
}

/******************************************************************************
 *
 *  Function Name : SendAppStatusPurchaseEvent
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void SendAppStatusPurchaseEvent(const DVB_EVENT_REF *event_ref,
                                       void *x_connection,
                                       UBYTE purchasable)
{
  PL_CA_EVENT_PURCHASE_STATUS event_status_payload;
  DVB_EVENT_REF current_event;

  memcpy(&event_status_payload.event_ref, event_ref, sizeof(DVB_EVENT_REF));
  event_status_payload.extra_info = x_connection;
  event_status_payload.purchasable = purchasable;

   /* if event is invalid then always post no purchasable info */
  if ((event_ref->event_id == 0xFFFF ) && (purchasable == CA_EVENT_STATUS_PURCHASE_AVAILABLE_MASK ))
  {
    event_status_payload.purchasable = CA_EVENT_STATUS_NO_PURCHASE_INFO;
  }

  CaOsEventSendToApp(EV_CA_EVENT_PURCHASE_STATUS, &event_status_payload, sizeof(PL_CA_EVENT_PURCHASE_STATUS));

  if (CaTableGetDvbEventRef(&current_event,x_connection) == GCA_OK)
  {
      if ((current_event.service_id == event_ref->service_id) &&
          (current_event.event_id == event_ref->event_id)&&
          (current_event.event_id != 0xFFFF))
      {
          PpvCancelOptionsUpdateTimer();

          if (purchasable == CA_EVENT_STATUS_PURCHASE_AVAILABLE_MASK)
          {
            /* start ppv refresh timer if we have any purchasable options */
            PpvStartOptionsUpdateTimer();
          }
      }
  }

#ifdef CA_DEBUG
  CaInfo("GCA: Info: EV_CA_EVENT_PURCHASE_STATUS purch = 0x%X, event = 0x%X", purchasable, event_ref->event_id);
#endif
}

/* CQ989672-HEP Implementation */
/******************************************************************************
 *
 *  Function Name : CreateOfferDataDesc
 *  Description   : builds the offer data descriptor
 *
 *  Parameters    :headend_purchase_data    purchase data containing offer id, purchase type etc.
 *                 offer_data_desc          descriptor holds the offer information
 *                 bytes_added              number of bytes added into the offer data descriptor
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
static void CreateOfferDataDesc(HEADEND_PURCHASE_INFO *headend_purchase_data, UBYTE *offer_data_desc, ULONG *bytes_added)
{
    ULONG bytes_added_offer = 0;

    offer_data_desc[0] = OFFER_DATA_DESCRIPTOR_TAG;              /*Tag*/
    PutValueIntoBigEndien(&offer_data_desc[2], sizeof(ULONG), headend_purchase_data->offer_id);
    bytes_added_offer += 4;
    offer_data_desc[6] = headend_purchase_data->purchase_type;
    offer_data_desc[7] = headend_purchase_data->purchasable_entity;
    offer_data_desc[8] = headend_purchase_data->price_length;
    bytes_added_offer += 3;
    memcpy((void *)&offer_data_desc[9], (const void *)headend_purchase_data->price, (size_t)headend_purchase_data->price_length);
    bytes_added_offer += headend_purchase_data->price_length;
    offer_data_desc[1] = bytes_added_offer;                                    /*Length*/
    /*Two bytes added for the descriptor tag and descriptor length*/
    *bytes_added += bytes_added_offer + 2;
}

/******************************************************************************
 *
 *  Function Name : CreateSGWUrlDesc
 *  Description   :Builds the secure gateway address descriptor
 *
 *  Parameters    :sgw_url_desc    pointer to secure gateway URL built
 *                 server_path     server path information
 *                 bytes_added     number of bytes added to the secure gateway descriptor
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
void CreateSGWUrlDesc(UBYTE *sgw_url_desc, UBYTE *server_path, ULONG *bytes_added)
{
    sgw_url_desc[0] = PURCHASE_EVENT_URI_DESCRIPTOR_TAG;              /*Tag*/
    sgw_url_desc[1] = strlen((char *)server_path);                                    /*Length*/
    memcpy(&sgw_url_desc[2], (const void *)server_path, strlen((char *)server_path));
    /*Two bytes added for the descriptor tag and descriptor length*/
    *bytes_added += strlen((char *)server_path) + 2;
}

/******************************************************************************
 *
 *  Function Name : CreateGenericUriDesc
 *  Description   :Builds the generic URI descriptor
 *
 *  Parameters    :uri_desc    pointer to generic URI built
 *                 server_path     server path information
 *                 bytes_added     number of bytes added to the generic URI descriptor
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
void CreateGenericUriDesc(UBYTE *uri_desc, UBYTE *server_path, ULONG *bytes_added)
{
    uri_desc[0] = GENERIC_URI_DESCRIPTOR_TAG;              /*Tag*/
    uri_desc[1] = strlen((char *)server_path);                                    /*Length*/
    memcpy(&uri_desc[2], (const void *)server_path, strlen((char *)server_path));
    /*Two bytes added for the descriptor tag and descriptor length*/
    *bytes_added += strlen((char *)server_path) + 2;
}

/******************************************************************************
 *
 *  Function Name : CreateFilterDesc
 *  Description   :Builds the filter descriptor
 *
 *  Parameters    :history_request   filter string info to get history data
 *                 filter_desc       pointer to filter descriptor built
 *                 bytes_added       number of bytes added to filter descriptor
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
void CreateFilterDesc(PURCHASE_HISTORY_REQUEST *history_request, UBYTE *filter_desc, ULONG *bytes_added)
{
    ULONG bytes_added_filter = 0;

    filter_desc[0] = HEP_HISTORY_REQUEST_DESCRIPTOR_TAG;              /*Tag*/
    filter_desc[2] = history_request->purchaseType;
    bytes_added_filter++;
    filter_desc[3] = (UBYTE)history_request->filter_length;
    bytes_added_filter++;
    memcpy((void *)&filter_desc[4], (const void *)history_request->filter, (size_t)history_request->filter_length);
    bytes_added_filter += history_request->filter_length;
    filter_desc[1] = (UBYTE)bytes_added_filter;                                    /*Length*/
    /*Two bytes added for the descriptor tag and descriptor length*/
    *bytes_added += bytes_added_filter + 2;
}

/******************************************************************************
 *
 *  Function Name : CreateGroupDescForHeadEndPurchase
 *  Description   :Builds the group descriptor for Purchase requeet
 *
 *  Parameters    :group_desc_purchase_request     pointer to the group descriptor built
 *                 ca_purchase_data                purchase information available to form group descriptor
 *                 server_path                     server information available to form group descriptor
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
static void CreateGroupDescForHeadEndPurchase(UBYTE *group_desc_purchase_request, CA_PURCHASE_INFO *ca_purchase_data, UBYTE *server_path)
{
    ULONG bytes_added = 0;
    if(group_desc_purchase_request != NULL && ca_purchase_data != NULL && server_path != NULL)
    {
        group_desc_purchase_request[0] = GROUP_DESCRIPTOR_TAG;              /*Tag*/

        CreateOfferDataDesc(&(ca_purchase_data->info.hep_info), &(group_desc_purchase_request[2]), &bytes_added);

        CreateSGWUrlDesc(&(group_desc_purchase_request[bytes_added + 2]), server_path, &bytes_added);

        group_desc_purchase_request[1] = bytes_added;                                    /*Length*/
    }
}



/******************************************************************************
 *
 *  Function Name : CreateGroupDescForPurchaseHistoryRequest
 *  Description   :Builds the group descriptor for Purchase history requeet
 *
 *  Parameters    :group_desc_purchase_history_request     pointer to the group descriptor built
 *                 history_request                         filter information available to form group descriptor
 *                 server_path                             server information available to form group descriptor
 *                 bytes_added                             number of bytes added in group descriptor
 *  Changes       :none
 *  Returns       :none
 *
 ******************************************************************************/
void CreateGroupDescForPurchaseHistoryRequest(UBYTE *group_desc_purchase_history_request, PURCHASE_HISTORY_REQUEST *history_request, UBYTE *server_path, ULONG *bytes_added)
{
    CreateFilterDesc(history_request, group_desc_purchase_history_request, bytes_added);

    CreateSGWUrlDesc(&(group_desc_purchase_history_request[*bytes_added]), server_path, bytes_added);
}

/******************************************************************************
 *
 *  Function Name : CreateDataSourceDesc
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void CreateDataSourceDesc(void *x_connection, DATA_SOURCE_DESCRIPTOR *data_source_desc)
{
  data_source_desc->descriptor_tag = DATA_SOURCE_DESCRIPTOR_TAG;              /*Tag*/
  data_source_desc->descriptor_length = 4;                                    /*Length*/
  PutValueIntoBigEndien(&data_source_desc->x_connection[0], sizeof(ULONG), (ULONG)x_connection);
}

/******************************************************************************
 *
 *  Function Name : CreateServiceIdDesc
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void CreateServiceIdDesc(const DVB_EVENT_REF *event_ref, SERVICE_IDENTIFIER_DESCRIPTOR *service_id_desc)
{
    UBYTE *write_to_desc_ptr = service_id_desc->service_identifier;

    service_id_desc->descriptor_tag = SERVICE_IDENTIFIER_DESCRIPTOR_TAG;
    service_id_desc->descriptor_length = 16;

    /* reset service_identifier contents */
    memset(write_to_desc_ptr, 0x00, sizeof(service_id_desc->service_identifier));

    PutValueIntoBigEndien(write_to_desc_ptr,
        sizeof(event_ref->service_id), event_ref->service_id);

    write_to_desc_ptr += sizeof(event_ref->service_id);
    PutValueIntoBigEndien(write_to_desc_ptr,
        sizeof(event_ref->transport_stream_id), event_ref->transport_stream_id);

    write_to_desc_ptr += sizeof(event_ref->transport_stream_id);
    PutValueIntoBigEndien(write_to_desc_ptr,
        sizeof(event_ref->original_network_id), event_ref->original_network_id);
}

static void CreateFECMServiceIdDesc(USHORT fecm_id, const DVB_EVENT_REF *event_ref, SERVICE_IDENTIFIER_DESCRIPTOR *service_id_desc)
{
    UBYTE *write_to_desc_ptr = service_id_desc->service_identifier;

    /* descriptor tag and length */
    service_id_desc->descriptor_tag = SERVICE_IDENTIFIER_DESCRIPTOR_TAG;
    service_id_desc->descriptor_length = 16;

    /* reset service_identifier contents */
    memset(write_to_desc_ptr, 0x00, sizeof(service_id_desc->service_identifier));

    /* FECM identified by unique request id */
    PutValueIntoBigEndien(write_to_desc_ptr, sizeof(fecm_id),
        (ULONG)fecm_id);

    write_to_desc_ptr += sizeof(fecm_id);

    /* transport id is only field that is NOT obtainable from FECM section */
    /* so this is the only field that is preserved from DVB_EVENT_REF */
    PutValueIntoBigEndien(write_to_desc_ptr, sizeof(event_ref->transport_stream_id),
        (ULONG)event_ref->transport_stream_id);

    write_to_desc_ptr += sizeof(event_ref->transport_stream_id);

    /* service id desc is to contain an FECM identifier */
    /* this is made explicit by assigning an invalid net id to bytes 4 - 5 */
    /* which for ECM case would contain a valid original network id */
    PutValueIntoBigEndien(write_to_desc_ptr, sizeof(USHORT), INVALID_NETWORK_ID);
}


/******************************************************************************
 *
 *  Function Name : CreateStreamReferenceDesc
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void CreateStreamReferenceDesc(ULONG stream_number, ULONG stream_type, STREAM_REFERENCE_DESCRIPTOR *stream_ref_desc)
{
  stream_ref_desc->descriptor_tag = STREAM_REFERENCE_DESCRIPTOR_TAG;                    /*Tag*/
  stream_ref_desc->descriptor_length = 8;                                               /*Length*/
  PutValueIntoBigEndien(&stream_ref_desc->stream_num[0], sizeof(ULONG), stream_number);
  PutValueIntoBigEndien(&stream_ref_desc->stream_type[0], sizeof(ULONG), stream_type);
}

/******************************************************************************
 *
 *  Function Name : CreatePurchaseInfoDesc
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void CreatePurchaseInfoDesc(UBYTE action, UBYTE option_number, UBYTE method, UBYTE action_info,
                                PURCHASE_INFO_DESCRIPTOR *purchase_info_desc, char *Req_tag)
{
    purchase_info_desc->descriptor_tag = PURCHASE_INFO_DESCRIPTOR_TAG;  /*Tag*/
    purchase_info_desc->descriptor_length = 4;                          /*Length*/
    purchase_info_desc->action = action;                                /*Action*/
    purchase_info_desc->purchase_option_number = option_number;         /*Option Number*/
    purchase_info_desc->payment_method = method;                        /*Method*/
    purchase_info_desc->purchase_action_info = action_info;             /*Action Info*/
    /*adding string HEP in request tag */
    if(Req_tag)
    {
      memcpy(purchase_info_desc->purchase_info_request_tag, Req_tag, strlen(Req_tag));
      purchase_info_desc->purchase_info_request_tag[strlen(Req_tag)] = '\0';/*null terminating the string */
      purchase_info_desc->descriptor_length = (4 + strlen(Req_tag)+1) ;
    }
}

/******************************************************************************
 *
 *  Function Name : DecodeOptionDataTag
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS DecodeOptionDataTag(TAG option_tag, int *sub_set_index, UBYTE *option_number, UBYTE *price_type)
{
  GCA_STATUS status = NOT_OK;
  UBYTE *tag_ptr = (UBYTE*)&option_tag;

  if(tag_ptr[0] == 0xCA)
  {
    *sub_set_index = (int)tag_ptr[1];
    *option_number = tag_ptr[2];
    *price_type = tag_ptr[3];
    status = GCA_OK;
  }

  return (status);
}

/******************************************************************************
 *
 *  Function Name : EncodeOptionDataTag
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void EncodeOptionDataTag(int sub_set_index, UBYTE option_number, UBYTE price_type, TAG *option_tag)
{
  UBYTE *tag_ptr = (UBYTE*)option_tag;

  tag_ptr[0] = 0xCA;
  tag_ptr[1] = (UBYTE)sub_set_index;
  tag_ptr[2] = option_number;
  tag_ptr[3] = price_type;
}


/******************************************************************************
 *
 *  Function Name : LocateNextOption
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS LocateNextOption(int set_index, int *sub_set_index, UBYTE *option_number, UBYTE *price_type_index, BOOLEAN get_first_option)
{
    GCA_STATUS status = GCA_UNSPECIFIED;
    int our_sub_set;
    int our_option;
    int no_sub_set_options;
    int no_sub_sets;
    int sub_index;

    if(get_first_option == TRUE)
    {
        our_sub_set = 0;
        our_option = 0;
        no_sub_sets = f_option_sets[set_index].no_of_subsets;
        no_sub_set_options = f_option_sets[set_index].sub_set[our_sub_set].no_of_sub_set_options;

        for(sub_index = 0; sub_index < no_sub_sets; sub_index++)
        {
            if(WaitingForPurchData(set_index , sub_index) == TRUE)
            {
                status = GCA_NOT_AVAILABLE;
                break;
            }
        }

        if(status != GCA_NOT_AVAILABLE)
        {
            f_extra_price_type_available = FALSE;

            /*Look at the first price type available within this option*/
            *price_type_index = 0;

            status = GCA_OK;
        }
    }
    else /*Get next option*/
    {
        our_sub_set = f_option_sets[set_index].our_sub_set;
        our_option = f_option_sets[set_index].our_option;
        no_sub_sets = f_option_sets[set_index].no_of_subsets;
        no_sub_set_options = f_option_sets[set_index].sub_set[our_sub_set].no_of_sub_set_options;

        /*If the last verifier option we looked at did not have another price available*/
        if(f_extra_price_type_available == FALSE)
        {
            /*Look at the first price type available within this option*/
            *price_type_index = 0;

            /*If the last option we used was not the last in this sub set*/
            if(no_sub_set_options > (our_option + 1))
            {
                our_option++;
                status = GCA_OK;
            }
            else /*Try next sub sets*/
            {
                /*While we are not looking at the last sub set already*/
                while((no_sub_sets > (our_sub_set + 1)) && (our_sub_set < CA_MAX_SUB_SETS))
                {
                    our_sub_set++;
                    no_sub_set_options = f_option_sets[set_index].sub_set[our_sub_set].no_of_sub_set_options;

                    /*Check that this sub set has options*/
                    if(no_sub_set_options > 0)
                    {
                        /*Select the first option from within this subset*/
                        our_option = 0;
                        status = GCA_OK;
                        break;
                    }
                }/**/
            }
        }
        else /*There is another price type in the last verifier option we presented. */
        {    /* We need to present this to the APP as a completely different option though*/
            status = GCA_OK;

            /*Look at the second price type available within this option*/
            *price_type_index = 1;
        }
    }


    if(status == GCA_OK)
    {
        /*Determine if this is the last option available*/
        if ((our_sub_set + 1 < no_sub_sets) || (our_option + 1  < no_sub_set_options))
        {
            status = GCA_OK_MORE_OPTIONS_AVAILABLE;
        }
        else
        {
            status = GCA_OK_NO_MORE_OPTIONS_AVAILABLE;
        }

        /*Update our globals*/
        f_option_sets[set_index].our_sub_set = (UBYTE)our_sub_set;
        f_option_sets[set_index].our_option = (UBYTE)our_option;

        *sub_set_index = our_sub_set;
        *option_number = (UBYTE)our_option;
    }

    return (status);
}



/******************************************************************************
 *
 *  Function Name : OptionDataExchangeInitiate
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS OptionDataExchangeInitiate(UBYTE price_type_index, DVB_EVENT_REF *event_ref, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, ULONG *problem, CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL *extra_info)
{
  GCA_STATUS status = GCA_OK;

  /*To remove PCLint warning 715 */
  event_ref = event_ref;
  if(f_option_data_exchange.status == AWAITING_INIT)
  {
    f_option_data_exchange.p_ent_type = ent_type;
    f_option_data_exchange.p_ent_status = ent_status;
    f_option_data_exchange.p_price = price;
    f_option_data_exchange.p_problem = problem;
    f_option_data_exchange.p_extra_info = extra_info;
    f_option_data_exchange.required_price_type_index = price_type_index;

    f_option_data_exchange.status = AWAITING_TRANSFER;
  }
  else
  {
    CaAssert(CA_PPV_DATA_EXCHANGE_ERROR);
    status = GCA_UNSPECIFIED;
  }

  return (status);
}

/******************************************************************************
 *
 *  Function Name : OptionDataExchangeTransfer
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS OptionDataExchangeTransfer(const DVB_EVENT_REF *event_ref, UBYTE ent_type, UBYTE ent_status, CA_DATA *price_view, CA_DATA *price_view_and_record, CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL *extra_info)
{
  GCA_STATUS status = GCA_OK;
  CA_DATA *price = NULL;

  event_ref = event_ref;
  if(f_option_data_exchange.status == AWAITING_TRANSFER)
  {
    /*Because each verifier option can convey 2 different prices (VIEW_ONLY and VIEW_AND_RECORD)
      we need to determine here which the option builder is asking for. This is becasue to the APP
      we shall present these as two completely different purchase options*/

    /*Initially assume this to be TRUE;*/
    f_extra_price_type_available = TRUE;

    if(f_option_data_exchange.required_price_type_index == 0)
    {
      if(price_view->data_length != 0)
      {
        price = price_view;
        extra_info->price_type = CA_VIEW_ONLY;
        if(price_view_and_record->data_length == 0)
        {
          /*This is the last*/
          f_extra_price_type_available = FALSE;
        }
      }
      else
      {
        /*This is the last*/
        price = price_view_and_record;
        extra_info->price_type = CA_VIEW_AND_TAPE;
        f_extra_price_type_available = FALSE;
      }
    }
    else /*We want the second price type from this verifier option*/
    {
      if(price_view_and_record->data_length != 0)
      {
        /*This is the last*/
        price = price_view_and_record;
        extra_info->price_type = CA_VIEW_AND_TAPE;
        f_extra_price_type_available = FALSE;
      }
      else
      {
        CaAssert(CA_PPV_PRICE_TYPE_ACCESS_ERROR);
      }
    }

    if(price != NULL)
    {
      /*If APP has supplied enough buffer to transfer the price*/
      if(f_option_data_exchange.p_price->buffer_length >= price->data_length)
      {
        memcpy( f_option_data_exchange.p_price->buffer,
                price->buffer,
                (size_t)price->data_length);

        f_option_data_exchange.p_price->data_length = price->data_length;
      }
      else /*Application has not suplied enough buffer*/
      {
        CaAssert(CA_PPV_BUFFER_ERROR);
        f_option_data_exchange.p_price->data_length = 0;
      }

      /*If the APP requires extra purchase info then this will not be NULL*/
      if(f_option_data_exchange.p_extra_info != NULL)
      {
        memcpy(f_option_data_exchange.p_extra_info, extra_info, sizeof(CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL));
      }

      *f_option_data_exchange.p_ent_type = ent_type;
      *f_option_data_exchange.p_ent_status = ent_status;

      /* In case of those purchase option APIs where problem bytes are not part of extended info,
       * the 4 problem bytes need to be copied to memory pointed by p_problem. In case of
       * APICaEventGetFirstPurchaseOptionByTypeEx and APICaEventGetNextPurchaseOptionByTypeEx,
       * though this copying is not required as problem bytes are already copied with extra info,
       * copy has to be done to be compatible with the other APIs */
      *f_option_data_exchange.p_problem = extra_info->problem[0];

      f_option_data_exchange.status = AWAITING_INIT;
    }
  }
  else
  {
    CaAssert(CA_PPV_DATA_EXCHANGE_ERROR);
    status = GCA_UNSPECIFIED;
  }

  return (status);
}


/******************************************************************************
 *
 *  Function Name : PurchaseStatusExchangeInitiate
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS PurchaseStatusExchangeInitiate( const DVB_EVENT_REF *event_ref, UBYTE *option_number, ULONG *problem, USHORT *slot_number, ULONG *ca_service_id)
{
    GCA_STATUS status = GCA_OK;

    event_ref = event_ref;
    if(f_purchase_status_exchange.status == AWAITING_INIT)
    {
        f_purchase_status_exchange.p_option_number = option_number;
        f_purchase_status_exchange.p_problem = problem;
        f_purchase_status_exchange.p_slot_number = slot_number;
        f_purchase_status_exchange.p_ca_service_id = ca_service_id;

        f_purchase_status_exchange.status = AWAITING_TRANSFER;
    }
    else
    {
        CaAssert(CA_PPV_DATA_EXCHANGE_ERROR);
        status = GCA_UNSPECIFIED;
    }

    return (status);
}


/******************************************************************************
 *
 *  Function Name : PurchaseStatusExchangeInitiate
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS PurchaseStatusExchangeTransfer(const DVB_EVENT_REF *event_ref, UBYTE option_number, ULONG problem, USHORT slot_number, ULONG ca_service_id)
{
  GCA_STATUS status = GCA_OK;

  event_ref = event_ref;
  if(f_purchase_status_exchange.status == AWAITING_TRANSFER)
  {
    *f_purchase_status_exchange.p_option_number = option_number;
    *f_purchase_status_exchange.p_problem = problem;
    *f_purchase_status_exchange.p_slot_number = slot_number;
    *f_purchase_status_exchange.p_ca_service_id = ca_service_id;

    f_purchase_status_exchange.status = AWAITING_INIT;
  }
  else
  {
    CaAssert(CA_PPV_DATA_EXCHANGE_ERROR);
    status = GCA_UNSPECIFIED;
  }

  return (status);
}

/******************************************************************************
 *
 *  Function Name : RequestFecmPurchaseOptions
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS RequestFecmPurchaseOptions( const DVB_EVENT_REF *event_ref,
                                              void *x_connection,
                                              JUPITER_STREAM_ID *stream_id)
{
    GCA_STATUS status = GCA_OK;

    /*Make copy FECM details*/
    memcpy(&f_fecm_selected[EVENT_ENQUIRY_SLOT].event_ref, event_ref, sizeof(DVB_EVENT_REF));
    memcpy(&f_fecm_selected[EVENT_ENQUIRY_SLOT].stream_id, stream_id, sizeof(JUPITER_STREAM_ID));
    f_fecm_selected[EVENT_ENQUIRY_SLOT].x_connection = x_connection;

    /* Acquire the FECM and store request id */
    f_fecm_selected[EVENT_ENQUIRY_SLOT].request_id = CaTableEnableFecm(x_connection, event_ref, EVENT_ENQUIRY);

    if (f_fecm_selected[EVENT_ENQUIRY_SLOT].request_id)
    {
        f_fecm_selected[EVENT_ENQUIRY_SLOT].status = FECM_STATUS_ACQUIRING;
    }
    else
    {
        status = GCA_UNSPECIFIED;
        f_fecm_selected[EVENT_ENQUIRY_SLOT].status = FECM_STATUS_UNUSED;
        CaAssert(CA_TABLE_ACQUIRE_FECM_ERROR);

        /*Notify the APP that we have no purchase options for the enquired event*/
        SendAppStatusPurchaseEvent(&f_fecm_selected[EVENT_ENQUIRY_SLOT].event_ref,
                                    f_fecm_selected[EVENT_ENQUIRY_SLOT].x_connection,
                                    CA_EVENT_STATUS_NO_PURCHASE_INFO);
    }

    return (status);
}

/******************************************************************************
 *
 *  Function Name : RequestFecmPurchaseOptions
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvOptionsFecmAcquired(USHORT fecm_id)
{
    DATA_SOURCE_DESCRIPTOR data_source_desc;
    SERVICE_IDENTIFIER_DESCRIPTOR service_id_desc;
    STREAM_REFERENCE_DESCRIPTOR stream_ref_desc;
    PURCHASE_INFO_DESCRIPTOR purchase_info_desc;

    if(f_fecm_selected[EVENT_ENQUIRY_SLOT].status == FECM_STATUS_ACQUIRING)
    {
        f_fecm_selected[EVENT_ENQUIRY_SLOT].status = FECM_STATUS_ACQUIRED;

        CreateDataSourceDesc(f_fecm_selected[EVENT_ENQUIRY_SLOT].x_connection, &data_source_desc);
        CreateFECMServiceIdDesc(fecm_id, &f_fecm_selected[EVENT_ENQUIRY_SLOT].event_ref, &service_id_desc);
        CreateStreamReferenceDesc(f_fecm_selected[EVENT_ENQUIRY_SLOT].stream_id.stream_number, \
                                        f_fecm_selected[EVENT_ENQUIRY_SLOT].stream_id.stream_type, &stream_ref_desc);
        CreatePurchaseInfoDesc(GET_NUMBER_OF_PURCHASE_OPTIONS, 0x00, 0x00, 0x00, &purchase_info_desc, NULL);

        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "PpvOptionsFecmAcquired",
            "TS_id [%d] fecm_id [%d] x_connection [%d]\n",
            f_fecm_selected[EVENT_ENQUIRY_SLOT].event_ref.transport_stream_id,
            fecm_id,
            f_fecm_selected[EVENT_ENQUIRY_SLOT].x_connection));

#ifdef CA_PPV_STORE_DEBUG
        CaInfo("Get NUM purch options FECM");
#endif

        if (CaApi_PurchaseAction( (unsigned char*)&f_app_id_desc,
                                  (unsigned char*)&data_source_desc,
                                  (unsigned char*)&service_id_desc,
                                  (unsigned char*)&stream_ref_desc,
                                  (unsigned char*)&purchase_info_desc,
                                  NULL,
                                  CaTableGetFECM(fecm_id),
                                  NULL) != GCA_OK)
        {
            CaAssert(CA_PPV_JUPITER_GET_OPTIONS_DATA_ERROR);
        }
    }
    else
    {
        CaAssert(CA_PPV_FECM_INCORRECT_STATE);
    }
}


/******************************************************************************
 *
 *  Function Name : PpvOptionsFecmTimedOut
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvOptionsFecmTimedOut(void *handle)
{
    CASM_PL_EV_FECM_TIMEOUT payload = {0};

    payload.handle = (HANDLE)handle;

    CaOsEventSendToCasm(CASM_EV_SV_FECM_TIMEOUT, &payload, sizeof(payload));
}

/******************************************************************************
 *
 *  Function Name : ActionPPVOptionsFecmTimedOut
 *  Description   : Handler for CASM_EV_SV_FECM_TIMEOUT event
 *
 *  Parameters    : void *msg_pl
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ActionPPVOptionsFecmTimedOut(void *msg_pl)
{
    UBYTE fecm_index;
    CASM_PL_EV_FECM_TIMEOUT *payload;

#if defined(PUSH_DEBUG) || defined(CA_PPV_STORE_DEBUG)
    CaInfo("ActionPPVOptionsFecmTimedOut");
#endif

    payload = (CASM_PL_EV_FECM_TIMEOUT *)msg_pl;

    fecm_index = FindIndexWithAlarmHandle(payload->handle);
    if(INVALID_INDEX != fecm_index)
    {
        if(fecm_index == EVENT_ENQUIRY_SLOT)
        {
            if(f_fecm_selected[EVENT_ENQUIRY_SLOT].status == FECM_STATUS_ACQUIRING)
            {
              CaTableDisableFecm(EVENT_ENQUIRY_SLOT);

              /*Notify the APP that we have no purchase options for the enquired event*/
              SendAppStatusPurchaseEvent(&f_fecm_selected[EVENT_ENQUIRY_SLOT].event_ref,
                                      f_fecm_selected[EVENT_ENQUIRY_SLOT].x_connection, CA_EVENT_STATUS_NO_PURCHASE_INFO);

              f_fecm_selected[EVENT_ENQUIRY_SLOT].status = FECM_STATUS_UNUSED;

              CaAssert(CA_TABLE_ACQUIRE_FECM_TIMEOUT_ERROR);
            }
        }
        else
        {
#if defined(PUSH_DEBUG) || defined(CA_PPV_STORE_DEBUG)
            CaInfo("ActionPPVOptionsFecmTimedOut for Purchase Data");
#endif
            SendEmptyPurchaseDataBundleToCore(fecm_index);
            CaTableDisableFecm(fecm_index);
            /* CQ996669: f_fecm_selected is not used for purchase bundle. So it is removed from here. */
            CaAssert(CA_TABLE_ACQUIRE_FECM_TIMEOUT_ERROR);
        }
    }
    else
    {
#ifdef CA_PPV_STORE_DEBUG
        CaInfo("ActionPPVOptionsFecmTimedOut(): ERROR!!!: Invalid fecm_index : %d\n", fecm_index);
#endif
        CaAssert(CA_TABLE_ACQUIRE_FECM_TIMEOUT_ERROR);
    }
}

/******************************************************************************
 *
 *  Function Name : PpvStorePayload
 *  Description   : Stores a purchase option payload in corresponding subset
 *
 *  Parameters    :const DVB_EVENT_REF *data_event_ref - to locate option set
 *                 JUPITER_STREAM_ID *stream_id - to locate subset
 *                 void *payload_tag - memory tag of payload to store
 *                 ULONG payload_length - er, length of payload
 *                 UBYTE option_number - option number within subset
 *
 *  Changes       :f_option_sets
 *  Returns       :GCA_OK or GCA_UNSPECIFIED
 *
 ******************************************************************************/

GCA_STATUS PpvStorePayload(const DVB_EVENT_REF *data_event_ref,
                           JUPITER_STREAM_ID *stream_id,
                           void *payload_tag,
                           ULONG payload_length,
                           UBYTE option_number)
{
  int set_index;
  int sub_set_index;
  GCA_STATUS status = GCA_UNSPECIFIED;

#ifdef CA_PPV_STORE_DEBUG
  CaInfo("Store payload Evt: %u Sn %u St %u Opt: %u", data_event_ref->event_id,
                                                      stream_id->stream_number,
                                                      stream_id->stream_type,
                                                      option_number);
#endif

  if (option_number < CA_MAX_SUB_SET_OPTS)
  {
    if (LocateSetByEventRef(data_event_ref, &set_index) == GCA_OK)
    {
      if (LocateSubSetByStreamId(stream_id, set_index, &sub_set_index) == GCA_OK)
      {
         /*
         * Free old data if it still hasn't been used by the app.
         * Although should have been freed already in PpvOptionsNewOptionSet()
         */
        if (f_option_sets[set_index].sub_set[sub_set_index].option_payload[option_number] != NULL)
        {
#ifdef CA_PPV_STORE_DEBUG
          CaInfo("update - free current data");
#endif
          CORE_MFree(f_option_sets[set_index].sub_set[sub_set_index].option_payload[option_number]);
        }

        f_option_sets[set_index].sub_set[sub_set_index].option_payload[option_number] = payload_tag;
        /* setting the payload length effectively marks the payload as acquired */
        f_option_sets[set_index].sub_set[sub_set_index].pl_len_status[option_number] = payload_length;

        CORE_MUnlock(payload_tag);
        status = GCA_OK;
      }
    }
  }

  if (status != GCA_OK)
  {
    /* free payload if we failed to find a place to store it */
    if (payload_tag != NULL)
    {
#ifdef CA_PPV_STORE_DEBUG
        CaInfo("PPV Store Failed: Free payload");
#endif
        CORE_MFree(payload_tag);
    }
  }

  return (status);
}

/******************************************************************************
 *
 *  Function Name : GetNextOption
 *  Description   : Runs through subsets for the main set and returns next
 *                  option that still needs data from the verifier
 *
 *  Parameters    : in  - int set_index - indx we are interested in
 *                  out - int *sub_set_index - ptr to subset
 *                  out - int *option_number - ptr to option number
 *
 *  Changes       : sub_set_index, option_number
 *  Returns       : GCA_OK or GCA_UNSPECIFIED
 *
 ******************************************************************************/
static GCA_STATUS GetNextOption(int set_index, int sub_set_index, int *option_number)
{
    int opt_index;
    GCA_STATUS status = GCA_UNSPECIFIED;

    for (opt_index = 0; opt_index < CA_MAX_SUB_SET_OPTS; opt_index++)
    {
        if (f_option_sets[set_index].sub_set[sub_set_index].pl_len_status[opt_index] == PAYLOAD_REQUIRED)
        {
            /* found a waiting request*/
            *option_number = opt_index;
#ifdef CA_PPV_STORE_DEBUG
            CaInfo("GetNextOption() S: %i SS: %i opt: %i", set_index, sub_set_index, *option_number);
#endif
            status = GCA_OK;
            break;
        }
    }

    return (status);
}

/******************************************************************************
 *
 *  Function Name : WaitingForPurchData
 *  Description   : Check if we have marked any subset options that require
 *                  data or if an option is still waiting for the actual data
 *                  from the verifier
 *
 *  Parameters    : int set_index
 *
 *  Changes       :
 *  Returns       : TRUE if we are still waiting else FALSE
 *
 ******************************************************************************/
static BOOLEAN WaitingForPurchData(int set_index, int sub_set_index)
{
    int opt_index;

    if (f_option_sets[set_index].sub_set[sub_set_index].status == SUBSET_SLOT_USED)
    {
        for (opt_index = 0; opt_index < CA_MAX_SUB_SET_OPTS; opt_index++)
        {
            if ((f_option_sets[set_index].sub_set[sub_set_index].pl_len_status[opt_index] == PAYLOAD_WAITING) ||
                (f_option_sets[set_index].sub_set[sub_set_index].pl_len_status[opt_index] == PAYLOAD_REQUIRED))
            {
                /* still waiting for purchase data */
#ifdef CA_PPV_STORE_DEBUG
                CaInfo("WaitingForPurchData() TRUE - %u", f_option_sets[set_index].sub_set[sub_set_index].pl_len_status[opt_index]);
#endif
                return (TRUE);
            }
        }
    }

    return (FALSE);
}

/******************************************************************************
 *
 *  Function Name : PpvRequestNextOption
 *  Description   : Requests next option data from verifier. If there are no
 *                  more options then posts purchasable event to App
 *
 *  Parameters    :const DVB_EVENT_REF *data_event_ref - to locate option set
 *                 BOOLEAN first_option - TRUE if this is the first option
 *
 *  Changes       :f_option_sets
 *  Returns       :
 *
 ******************************************************************************/
void PpvRequestNextOption(const DVB_EVENT_REF *data_event_ref, JUPITER_STREAM_ID *stream_id)
{
  int set_index;
  int sub_set_index;
  int option_number;
/* CQ:863468 */
  REQ_TYPE req_type = (REQ_TYPE)0;

#ifdef CA_PPV_STORE_DEBUG
  CaInfo("PpvRequestNextOption()");
#endif

  if(LocateSetByEventRef(data_event_ref, &set_index) == GCA_OK)
  {
    if (LocateSubSetByStreamId(stream_id, set_index, &sub_set_index) == GCA_OK)
    {
      if (WaitingForPurchData(set_index, sub_set_index) == TRUE)
      {
        if (GetNextOption(set_index, sub_set_index, &option_number) == GCA_OK)
        {
          switch(f_option_sets[set_index].status)
          {
               case SET_SLOT_USED_ECM:
                    req_type = ECM_BASED;
                    break;
               case SET_SLOT_USED_FECM:
                    req_type = FECM_BASED;
                    break;
               case SET_SLOT_USED_PUR_BUNDLE:
                    req_type = PUR_BUNDLE_BASED;
                    break;
               default:
                    break;
          }
          /* Get the option data from the verifier */
          if (RequestPurchaseOptionData(data_event_ref,
                                    f_option_sets[set_index].x_connection,
                                    &f_option_sets[set_index].sub_set[sub_set_index].stream_id_desc,
                                    option_number,
                                    req_type) == GCA_OK)
          {
            /* Mark option as waiting for data from the verifier */
            f_option_sets[set_index].sub_set[sub_set_index].pl_len_status[option_number] = PAYLOAD_WAITING;
          }
        }
      }
      else /* must have got all purchase requests for this subset */
      {
        SendAppStatusPurchaseEvent(data_event_ref,
                                   f_option_sets[set_index].x_connection,
                                   CA_EVENT_STATUS_PURCHASE_AVAILABLE_MASK);
      }
    }
  }
}

/******************************************************************************
 *
 *  Function Name : PrepareVerifierToSave
 *  Description   : Prepares verifier for a Xpush recording (Although this is not required)
 *
 *  Parameters    :   connection - xconnection involved
 *                                 const DVB_EVENT_REF *data_event_ref
 *                                 purchase_bundle - pointer to purchase bundle
 *
 *  Changes       :none
 *  Returns       : OK
 *
 ******************************************************************************/
GCA_STATUS PrepareVerifierToSave(TAG connection, const DVB_EVENT_REF* event_ref, UBYTE* purchase_bundle)
{
     DATA_SOURCE_DESCRIPTOR data_source_desc;
     PURCHASE_INFO_DESCRIPTOR purchase_info_desc;
     SERVICE_IDENTIFIER_DESCRIPTOR service_id_desc;
     CreateDataSourceDesc(connection,&data_source_desc);
     CreateServiceIdDesc(event_ref, &service_id_desc);
     CreatePurchaseInfoDesc(PREPARE_TO_SAVE, 0x00, 0x00, 0x00, &purchase_info_desc, NULL);
     /*Verifier will always return ACTION_NOT_SUPPORTED for this action. Still it is required to be called.*/
     CaApi_PurchaseAction((unsigned char *)&f_app_id_desc, (unsigned char *)&data_source_desc,
          (unsigned char *)&service_id_desc, NULL,(unsigned char *)&purchase_info_desc, NULL, purchase_bundle, NULL);
     return OK;
}

/***************************************************************************************************************
 *
 *  Function Name : FindFreeFECMAcqDetailsSlot
 *  Description   :  Finds a free slot in f_fecm_selected array.
 *
 *  Parameters    :   indx - pointer where the slot indx has to be stored
 *                                 req_type - says whether it is for an fecm request or purchase bundle request
 *
 *  Changes       :indx
 *  Returns       : OK   NOT_OK
 *
 ***************************************************************************************************************/
static GCA_STATUS FindFreeFECMAcqDetailsSlot(USHORT *indx, REQUEST_TYPE req_type, const DVB_EVENT_REF* event_ref)
{
     GCA_STATUS status = NOT_OK;
     static USHORT fecm_selected_index = FIRST_PB_SLOT;
     UBYTE ctr;
     BOOLEAN event_exists = FALSE;
     if(indx != NULL)
     {
          if(req_type ==(REQUEST_TYPE)EVENT_ENQUIRY)
          {
               *indx = EVENT_ENQUIRY_SLOT;
               status = OK;
          }
          else if(req_type == (REQUEST_TYPE)PURCHASE_BUNDLE)
          {
               for(ctr = FIRST_PB_SLOT; ctr < (CA_MAX_SETS - 1); ctr++) /* declaration - f_fecm_selected[CA_MAX_SETS-1] */
               {
                    if(event_ref->event_id == f_fecm_selected[ctr].event_ref.event_id &&
                         event_ref->service_id == f_fecm_selected[ctr].event_ref.service_id)
                    {
                         event_exists = TRUE;
                         break;
                    }
               }
               if(event_exists == TRUE)
               {
                    *indx = ctr;
                    status = OK;
               }
               else
               {
                    if(fecm_selected_index >= (CA_MAX_SETS - 1))
                    {
                         fecm_selected_index = FIRST_PB_SLOT;
                    }
                    *indx = fecm_selected_index++;
               }
               status = OK;
          }
     }
     return status;
}

/***************************************************************************************************************
*
 *  Function Name : FindSlotWithEventRef
 *  Description   :  Finds the indx of the slot which is holding the event_ref
 *
 *  Parameters    :   indx - pointer where the slot indx has to be stored
 *                                 event_ref -event_ref to search in the array
 *
 *  Changes       :none
 *  Returns       : OK   NOT_OK
 *
***************************************************************************************************************/
static GCA_STATUS FindSlotWithEventRef(const DVB_EVENT_REF *event_ref, USHORT *indx)
{
     GCA_STATUS status = NOT_OK;
     UBYTE i;

     if(NULL != indx)
     {
          for(i = 0; i< (CA_MAX_SETS -1); i++)
          {
               if((f_fecm_selected[i].status != FECM_STATUS_UNUSED) &&
                  (event_ref->event_id == f_fecm_selected[i].event_ref.event_id &&
                   event_ref->service_id == f_fecm_selected[i].event_ref.service_id))
               {
                    *indx = i;
                    status = OK;
                    break;
               }
          }
     }
     return status;
}

/***************************************************************************************************************
*
 *  Function Name : SetSelectedFECMForQuery
 *  Description   :  Sets up a slot in f_fecm_selected array for Purchase Bundle based query
 *
 *  Parameters    :   connection - Xconnection which has raised the request
 *                                 event_ref - event for which the options have to be queried
 *                                 purchase_bundle - purchase bundle containing the fecm for event
 *  Changes       : f_fecm_selected
 *  Returns       : OK   NOT_OK
 *
***************************************************************************************************************/

GCA_STATUS SetSelectedFECMForQuery(TAG connection, const DVB_EVENT_REF *event_ref, UBYTE* purchase_bundle, JUPITER_STREAM_ID *stream_id)
{
     GCA_STATUS status = NOT_OK;
     USHORT fecm_sel_index;
     status = FindFreeFECMAcqDetailsSlot(&fecm_sel_index, PURCHASE_BUNDLE, event_ref);
     if(status == OK)
     {
          f_fecm_selected[fecm_sel_index].x_connection = connection;
          memcpy(&f_fecm_selected[fecm_sel_index].event_ref, event_ref, sizeof(DVB_EVENT_REF));
          memcpy(&f_fecm_selected[fecm_sel_index].purchase_bundle, purchase_bundle, CASM_MAX_PURCHASE_BUNDLE_SIZE);
          f_fecm_selected[fecm_sel_index].status = FECM_STATUS_ACQUIRED;
          f_fecm_selected[fecm_sel_index].request_id= CreateFecmID(fecm_sel_index);
          f_fecm_selected[fecm_sel_index].stream_id.stream_number = stream_id->stream_number;
          f_fecm_selected[fecm_sel_index].stream_id.stream_type = stream_id->stream_type;
          status = OK;
     }
     return status;
}

GCA_STATUS FindSlotWithRequestID(USHORT request_id, USHORT *indx)
{
     GCA_STATUS status = NOT_OK;
     UBYTE i;

     if(NULL != indx)
     {
          for(i = 0; i< (CA_MAX_SETS -1); i++)
          {
               if(request_id == f_fecm_selected[i].request_id)
               {
                    *indx = i;
                    status = OK;
                    break;
               }
          }
     }
     return status;
}


GCA_STATUS GetEventRefWithIndex(USHORT indx, DVB_EVENT_REF *event_ref)
{
     GCA_STATUS status = NOT_OK;

     event_ref->event_id =f_fecm_selected[indx].event_ref.event_id;
     event_ref->service_id=f_fecm_selected[indx].event_ref.service_id;
     event_ref->transport_stream_id=f_fecm_selected[indx].event_ref.transport_stream_id;
     event_ref->original_network_id=f_fecm_selected[indx].event_ref.original_network_id;

     return status;
}

/******************************************************************************
 *
 *  Function Name : GetRequestTypeFromSlotStatus
 *  Description   : Based on Slot status detrmine the request type
 *
 *
 *  Parameters    :[IN]slot_status
 *
 *  Changes       :[OUT]req_type
 *  Returns       :None
 *
 ******************************************************************************/
void GetRequestTypeFromSlotStatus(UBYTE slot_status, REQ_TYPE * req_type)
{
    if(NULL != req_type)
    {
        switch(slot_status)
        {
            case SET_SLOT_USED_ECM:
            *req_type = ECM_BASED;
            break;

            case SET_SLOT_USED_FECM:
            *req_type = FECM_BASED;
            break;

            case SET_SLOT_USED_PUR_BUNDLE:
            *req_type = PUR_BUNDLE_BASED;
            break;

            default:
            break;
        }
    }
}

/******************************************************************************
 *
 *  Function Name : ConvertCoreActionToJupiterAction
 *  Description   : Convert the core action to corresponding verifier action
 *
 *  Parameters    :[IN]action
 *
 *
 *  Changes       :[OUT]jaction
 *  Returns       :None
 *
 ******************************************************************************/
void ConvertCoreActionToJupiterAction(UBYTE action, UBYTE *jaction)
{

    switch(action)
    {
#ifdef OCT_USED
        case CA_HEADEND_PURCHASE:/* CQ989672-HEP Implementation */
        {
           *jaction = HEP_PURCHASE;

        }
        break;
#endif
        case CA_VIEW_AND_TAPE:
            *jaction = PURCHASE_VIEWING_AND_TAPING;
        break;

        default:
            *jaction = PURCHASE_VIEWING_ONLY;
        break;
    }
}

/******************************************************************************
 *
 *  Function Name : ConvertCorePurchaseMethodToJupiterPurchaseMethod
 *  Description   : Convert the core purchase method to corresponding verifier
 *                  purchase method
 *
 *  Parameters    :[IN]action
 *
 *
 *  Changes       :[OUT]jaction
 *  Returns       :None
 *
 ******************************************************************************/
void ConvertCorePurchaseMethodToJupiterPurchaseMethod(UBYTE method, UBYTE *jmethod)
{
    switch(method)
    {
        case CA_PURCHASE_VIA_CREDIT_CARD:
            *jmethod = PURCHASE_VIA_CREDIT_CARD;
          break;

        case CA_PURCHASE_VIA_BONUS_POINTS:
            *jmethod = PURCHASE_VIA_BONUS_POINTS;
          break;

        case CA_PURCHASE_VIA_ACCOUNT_SLOT:
        default:
            *jmethod = PURCHASE_VIA_SMS_SLOT;
          break;
    }
}

/******************************************************************************
 *
 *  Function Name : CreateGroupDescForSmartCardPurchase
 *  Description   :Builds the group descriptor for  Smartcard Purchase
 *
 *  Parameters    :group_desc           pointer to the group descriptor built
 *                 ca_purchase_data     purchase information available to form
 *                                      group descriptor
 *                 purchase_info_desc   Purchase Info Descriptor
 *
 *  Changes       :group_desc - creates it with its member descriptors,
                   purchase_info_desc & magic_pin_user_desc(optional).

 *
 *  Returns       :memory_tag_group_desc Handle for dynamically allocated
 *                 group_desc
 *
 ******************************************************************************/
static HANDLE CreateGroupDescForSmartCardPurchase(UBYTE **group_desc, CA_PURCHASE_INFO *ca_purchase_data, UBYTE * purchase_info_desc )
{
    USER_PIN_DESCRIPTOR magic_pin_user_desc;
    HANDLE memory_tag_group_desc = NULL;
    ULONG group_desc_length = 0;
    ULONG purchase_info_desc_size = sizeof(PURCHASE_INFO_DESCRIPTOR) - 4; /* Ignore purchase_info_request_tag of 4 bytes as it is not required */

    if( NULL != ca_purchase_data->info.sc_purchase_info.pin )
    {
        group_desc_length = DESCRIPTOR_HEADER_LENGTH + purchase_info_desc_size + sizeof(USER_PIN_DESCRIPTOR);
    }
    else
    {
        group_desc_length = DESCRIPTOR_HEADER_LENGTH + purchase_info_desc_size ;
    }
    memory_tag_group_desc = CORE_MAlloc(group_desc_length);
    if(memory_tag_group_desc != NULL)
    {
        *group_desc = (UBYTE *)CORE_MLock((const HANDLE)memory_tag_group_desc);
        if(*group_desc != NULL)
        {
            InitialiseGroupDesc(*group_desc);
            AppendDescriptorToGroupDescriptor(purchase_info_desc ,purchase_info_desc_size, *group_desc, group_desc_length);
            if( NULL != ca_purchase_data->info.sc_purchase_info.pin )
            {
                CreateUserPinDesc(ca_purchase_data->info.sc_purchase_info.pin, &magic_pin_user_desc);
                AppendDescriptorToGroupDescriptor((UBYTE * )&magic_pin_user_desc, sizeof(USER_PIN_DESCRIPTOR), *group_desc, group_desc_length);
            }
        }
    }

    return memory_tag_group_desc;
}

/***************************************************************************************************************
*
 *  Function Name : InitialiseGroupDesc
 *  Description   : Initialises a group descriptor with the header info
 *
 *  Parameters    : group_desc -  ptr to the group descriptor
 *
 *  Changes       : group_desc
 *  Returns       : None
 *
***************************************************************************************************************/
void InitialiseGroupDesc(UBYTE * group_desc)
{
    if(NULL != group_desc)
    {
        group_desc[0] = GROUP_DESCRIPTOR_TAG;
        group_desc[1] = 0;
    }
}

/***************************************************************************************************************
*
 *  Function Name : AppendDescriptorToGroupDescriptor
 *  Description   : Add a descriptor to the group descriptor
 *
 *  Parameters    :   desc_info - Ptr to the descriptor to be added.
 *                    group_descriptor - Ptr to the group descriptor where the descriptor is getting to be added.
 *                    group_desc_length - Group descriptor size
 *  Changes       : group_descriptor
 *  Returns       : None
 *
 ******************************************************************************/
void AppendDescriptorToGroupDescriptor(UBYTE *desc_info, ULONG desc_length, UBYTE *group_descriptor, ULONG group_desc_length )
{
    ULONG bytes_added = DESCRIPTOR_HEADER_LENGTH + group_descriptor[1];

    if(desc_info != NULL && group_descriptor != NULL )
    {
        if((desc_length + group_descriptor[1]) <= group_desc_length)
        {
            memcpy(&group_descriptor[bytes_added], desc_info, desc_length);
            group_descriptor[1] += desc_length;
        }
    }
}

#ifdef ENABLE_QR_CODE_SUPPORT
/* ULive01729179-[CASM]-QR Code support for OPPV purchase module. */
/*******************************************************************************
 *
 *  Function Name : GetOptionSetIndex
 *  Description   : This is used to get the option set informations.
 *
 *  Parameters    : event_ref  - dvb event reference
 *                  *set_index - index to the purchase option set
 *
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
*******************************************************************************/
GCA_STATUS GetOptionSetIndex(const DVB_EVENT_REF * event_ref, int *set_index)
{
    GCA_STATUS ret_status = NOT_OK;

    ret_status = LocateSetByEventRef(event_ref, set_index);

    return (ret_status);
}

/*******************************************************************************
 *
 *  Function Name : GetOptionSetPayloadTagAndLength
 *  Description   : This is used to get the option set informations.
 *
 *  Parameters    : [in] set_index - index to the purchase option set
 *                  [in] subset_index - index to the purchase option sub set
 *                  [in] option_number - purchase option number
 *                  [out] *payload_tag - memory tag holding the address of
 *                        purchase option data payload
 *                  [out] payload_length - length of the payload data
 *
 *  Changes       :
 *  Returns       : None
 *
*******************************************************************************/
void GetOptionSetPayloadTagAndLength(int set_index, UBYTE subset_index, UBYTE option_number,
                                     TAG *payload_tag, ULONG *payload_length)
{
    *payload_tag    = f_option_sets[set_index].sub_set[subset_index].option_payload[option_number];
    *payload_length = f_option_sets[set_index].sub_set[subset_index].pl_len_status[option_number];
}
#endif /* ENABLE_QR_CODE_SUPPORT */


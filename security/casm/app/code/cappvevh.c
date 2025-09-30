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
*  File Name           :  CaPpvEvH.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Jupiter PPV event handler
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.9  $$Author:   aravindan  $$Date:   Jul 05 2006 20:34:54  $
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "_n3t008.h"
#include "n3t009.h"

#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

#include "coredbg.h"
#include "ca_core.h"
#include "caerr.h"
#include "cautil.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#ifdef VG_SESSION_SUPPORT
#include "vg_cadrm_api.h"
#include "vg_session.h"
#endif /*VG_SESSION_SUPPORT*/
#include "casm_ev.h"
#include "cappv.h"
#include "cappvevd.h"
#include "cappvevh.h"
#include "sub_mon.h"


#ifdef VG_SESSION_SUPPORT
 void CaPpvHandleEventStatus(ULONG payload_length, UBYTE *payload_ptr,
                               ULONG ca_condition_identifier,  STREAM_INFO *streams,
                               UBYTE num_streams, VG_SESSION* vg_session);
#endif /*VG_SESSION_SUPPORT*/

static void ExtractRatingParams(UBYTE *payload_ptr,
                                unsigned int bytes_processed,
                                unsigned char *rating);

/******************************************************************************
 *
 *  Function Name : CaPpvHandleEventIdChange
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
/*void CaPpvHandleEventIdChange(USHORT event_id)
{
    PpvDecodeEventIdChange(event_id);
}*/


/******************************************************************************
 *
 *  Function Name : CaPpvHandleConfigDescriptor
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaPpvHandleConfigDescriptor(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;
  JUPITER_PPV_CONFIG config_desc;

  BOOLEAN config_desc_found = FALSE;

  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    switch(desc_tag)
    {
      case PPV_CONFIG_DESCRIPTOR_TAG:
        ExtractPpvConfigParams(payload_ptr,
                               bytes_processed,
                               &config_desc);

        config_desc_found = TRUE;
        break;

      default:
        CaAssert(CA_PPV_UNKNOWN_DESC_ERROR);
        break;
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;

  }while(bytes_processed < payload_length);

  if(config_desc_found == TRUE)
  {
    PpvDecodeConfigParams(&config_desc);
  }
  else
  {
    CaAssert(CA_PPV_CONFIG_DESC_NOT_FOUND_ERROR);
  }
}


/******************************************************************************
 *
 *  Function Name : CaPpvHandlePurchaseOptionsNumber
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaPpvHandlePurchaseOptionsNumber(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;
  JUPITER_OPTION_NUMBER option_number_desc;                     /*Option number problems decsriptor*/
  UBYTE service_id_buffer[SERVICE_IDENTIFIER_LENGTH] = {0};     /*Service idntifier descriptor params*/
  JUPITER_STREAM_ID stream_id_desc;                             /*Steam reference descriptor params*/
  void *x_connection = (void*)CA_XCONNECTION_INVALID;              /*Data Source Descriptor params*/

#ifdef CA_PPV_STORE_DEBUG
  CaInfo("Got NUM purch options");
#endif

  memset(&stream_id_desc, 0x00, sizeof(JUPITER_STREAM_ID));
  memset(&option_number_desc, 0x00, sizeof(JUPITER_OPTION_NUMBER));

  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    switch(desc_tag)
    {
      case NUM_PURCHASE_OPTIONS_DESCRIPTOR_TAG: /*Number of purchase options in here*/
        ExtractNumberOfPurchaseOptionsParam(payload_ptr,
                                            bytes_processed,
                                            &option_number_desc);

        break;

      case DATA_SOURCE_DESCRIPTOR_TAG:        /*XConnection in here*/
        ExtractDataSourceParams(payload_ptr,
                                bytes_processed,
                                &x_connection);
        break;


      case SERVICE_IDENTIFIER_DESCRIPTOR_TAG: /*Service unique tag in here*/
        ExtractServiceIdentifierParams( payload_ptr,
                                        bytes_processed,
                                        &service_id_buffer[0]);
        break;

      case STREAM_REFERENCE_DESCRIPTOR_TAG:   /*Elem stream(s) unique tag in here*/
        ExtractStreamReferenceParams( payload_ptr,
                                      bytes_processed,
                                      &stream_id_desc);
        break;

      case EXCEPTION_DESCRIPTOR_TAG:          /*Textual decription of problem in here*/
        break;

      default:
        CaAssert(CA_PPV_UNKNOWN_DESC_ERROR);
        break;
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;

  }while(bytes_processed < payload_length);

  PpvDecodeNumberOfPurchaseOptions(&service_id_buffer[0],
                                   &stream_id_desc,
                                   x_connection,
                                   &option_number_desc);
}

#ifdef VG_SESSION_SUPPORT
/******************************************************************************
 *
 *  Function Name : CaPpvHandleEventStatus
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaPpvHandleEventStatus(ULONG payload_length, UBYTE *payload_ptr,
                             ULONG ca_condition_identifier, STREAM_INFO *streams,
                             UBYTE num_streams, VG_SESSION* vg_session)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;
  BOOLEAN status_desc_found = FALSE;
  BOOLEAN reason_desc_found = FALSE;
  void *x_connection = (void*)CA_XCONNECTION_INVALID;          /*Data Source Descriptor params*/
  UBYTE service_id_buffer[SERVICE_IDENTIFIER_LENGTH] ={0};  /*Service idntifier descriptor params*/
  JUPITER_EVENT_STATUS event_status_desc;                   /*CA Event Status Descriptor params*/
  JUPITER_REASON_CW reason_cw_desc;                         /*Reason for CW Descriptor params*/
  JUPITER_EVENT_PROBLEM problem_desc;                       /*Viewing Problem descriptor params*/
  JUPITER_STREAM_ID stream_id_desc;                         /*Steam reference descriptor params*/
  CA_VERIFIER_STATUS_EVENT *p_status_event;
  GCA_STATUS status = GCA_OK;
  USHORT indx = 0;
  ULONG viewing_problem = 0;
  CA_STREAM_OPERATION x_operation;
#if defined(ENABLE_MEDIA_GATEWAY) || defined(ENABLE_PVR_WITH_DRM)
  BOOLEAN is_ca_error_in_drm_viewing_status;
#endif

  memset(&stream_id_desc, 0x00, sizeof(JUPITER_STREAM_ID));
  memset(&problem_desc, 0x00, sizeof(JUPITER_EVENT_PROBLEM));

#ifdef CA_PPV_STORE_DEBUG
  CaInfo("GCA: Info:   CaPpvHandleEventStatus  ENTRY \n");
#endif

  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CaPpvHandleEventStatus",
                                                     "desc_tag 0x%x desc_len=%d bytes_processed=%d",
                                                     desc_tag, desc_len, bytes_processed));
    VGSS_PrintDescriptorData(&payload_ptr[bytes_processed], desc_len);

    switch(desc_tag)
    {
      case DATA_SOURCE_DESCRIPTOR_TAG:        /*XConnection in here*/
        ExtractDataSourceParams(payload_ptr,
                                bytes_processed,
                                &x_connection);
        break;

      /*We need one of these!*/
      case CA_EVENT_STATUS_DESCRIPTOR_TAG:    /*CA Status params in here*/
        ExtractSystemConfigParams(payload_ptr,
                                  bytes_processed,
                                  &event_status_desc);
        status_desc_found = TRUE;
        break;

      /*We need one of these!*/
      case REASON_FOR_CW_DESCRIPTOR_TAG:      /*Entitlement (e.g. PPV, Sub. ) type in here*/
        ExtractReasonForCWParams(payload_ptr,
                                 bytes_processed,
                                 &reason_cw_desc);
        reason_desc_found = TRUE;
        break;

      case VIEWING_PROBLEMS_DESCRIPTOR_TAG:   /*Viewing and Limit conditions in here*/
        ExtractViewingProblemParams(payload_ptr,
                                    bytes_processed,
                                    &problem_desc);

        break;

      case SERVICE_IDENTIFIER_DESCRIPTOR_TAG: /*Service unique tag in here*/
        ExtractServiceIdentifierParams( payload_ptr,
                                        bytes_processed,
                                        &service_id_buffer[0]);
        break;

      case STREAM_REFERENCE_DESCRIPTOR_TAG:   /*Elem stream(s) unique tag in here*/
        ExtractStreamReferenceParams( payload_ptr,
                                      bytes_processed,
                                      &stream_id_desc);
        break;

      case EXCEPTION_DESCRIPTOR_TAG:          /*Textual decription of problem in here*/
      case RECORDING_STATUS_DESCRIPTOR_TAG:   /*Conveys whether we can record*/
      case SI_INFO_DESCRIPTOR_TAG:            /*Contains sync_token and promo_id*/
      case TIME_BLACKOUT_DESCRIPTOR_TAG:      /*Contains end of blackout*/
      case STREAM_OPERATION_DESCRIPTOR_TAG:   /*XTV operation of box in here*/
      case STREAM_PID_LIST_DESCRIPTOR_TAG: /* Stream PID List desc */
        break;

      case MASTER_SLAVE_STATUS_DESCRIPTOR_TAG:   /* Master slave status for multi room*/
           ExtractMasterSlaveStatus(payload_ptr,
                                    bytes_processed,
                                    &event_status_desc);
           break;

      default:
        CaAssert(CA_PPV_UNKNOWN_DESC_ERROR);
        break;
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;

  }while(bytes_processed < payload_length);

  /*If we have everything we now need to decode this event*/
  if((status_desc_found == TRUE) && (reason_desc_found == TRUE))
  {
      event_status_desc.ca_condition_identifier = ca_condition_identifier;

     /* Decode the viewing problem and store it in a session */
     DecodeViewingproblem(&problem_desc, &viewing_problem);

#ifdef ENABLE_PVR_WITH_DRM
/*Note : 
    1. In CAL (Ca licence) case , for DRM Playback we never send the PMT to VGV so we don't get the Xconn info in the VGV response.
    so we take it from VGSession .Secondly Whenever DRM has raised CADRM_LICENSE_STATUS_FLAGS_CA_ERROR
    that there is problem from CA then to find the exact reson below approch is taken 
    2. For shared session VGV is not adding new streams to Verifier at all, so from Verifier perspective there is only xconnection of original session. 
    When we share VG Session we are getting the xconnection value of original session. So we are using the vg_session->xconnection instead of 
    getting xconnection from the  PMT response*/

    x_connection = (void*)vg_session->xconnection;
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CaPpvHandleEventStatus", "passed x_connection %d xconn=%d "
                                                 "viewing_problem=%d num_streams %d fag %d\n", x_connection,
                                                 vg_session->xconnection, viewing_problem, num_streams,
                                                 is_ca_error_in_drm_viewing_status));

    SendCAErrorInDRMViewingStatus((ULONG)x_connection,vg_session->drm_authstatus, viewing_problem);
#endif /*ENABLE_PVR_WITH_DRM*/
    VGSS_UpdateCAViewingProblemInSession((ULONG)x_connection, viewing_problem);

    x_operation = GetXconnOperation(x_connection);

    if ( x_operation != STREAM_OP_LIVE_STREAMING_TO_VERTICAL_DEVICE )
    {
        while (indx < num_streams)
        {
             stream_id_desc.stream_number = streams[indx].es_pid;
             stream_id_desc.stream_type = streams[indx].streamtype;

             status = PpvDecodeEventStatus(&service_id_buffer[0],
                                           &stream_id_desc,
                                           x_connection,
                                           &event_status_desc,
                                           &reason_cw_desc,
                                           &problem_desc);

           /* Add Event status to the Queue, will be processed on PF update */
           if (status != GCA_OK)
           {
               if(GetNewEventStatusQueuePtr(&p_status_event) == GCA_OK)
               {
                 /*Queue these details*/
                 memcpy(&p_status_event->service_id_buffer[0], service_id_buffer, sizeof(service_id_buffer));
                 p_status_event->stream_id_desc = stream_id_desc;
                 p_status_event->x_connection = x_connection;
                 p_status_event->event_status_desc = event_status_desc;
                 p_status_event->reason_cw_desc = reason_cw_desc;
                 p_status_event->problem_desc = problem_desc;
   	       p_status_event->isEventQueued = TRUE;
               }
           }
           indx++;
        }
    }
  }
  else
  {
    CaAssert(CA_PPV_EVENT_STATUS_DESCS_NOT_FOUND_ERROR);
  }
}

#else

/******************************************************************************
 *
 *  Function Name : CaPpvHandleEventStatus
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaPpvHandleEventStatus(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;
  BOOLEAN status_desc_found = FALSE;
  BOOLEAN reason_desc_found = FALSE;
  void *x_connection = (void*)CA_XCONNECTION_INVALID;          /*Data Source Descriptor params*/
  UBYTE service_id_buffer[SERVICE_IDENTIFIER_LENGTH] ={0};  /*Service idntifier descriptor params*/
  JUPITER_EVENT_STATUS event_status_desc;                   /*CA Event Status Descriptor params*/
  JUPITER_REASON_CW reason_cw_desc;                         /*Reason for CW Descriptor params*/
  JUPITER_EVENT_PROBLEM problem_desc;                       /*Viewing Problem descriptor params*/
  JUPITER_STREAM_ID stream_id_desc;                         /*Steam reference descriptor params*/
  CA_VERIFIER_STATUS_EVENT *p_status_event;
  GCA_STATUS status = GCA_OK;

  memset(&stream_id_desc, 0x00, sizeof(JUPITER_STREAM_ID));
  memset(&problem_desc, 0x00, sizeof(JUPITER_EVENT_PROBLEM));

  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    switch(desc_tag)
    {

      case DATA_SOURCE_DESCRIPTOR_TAG:        /*XConnection in here*/
        ExtractDataSourceParams(payload_ptr,
                                bytes_processed,
                                &x_connection);
        break;

      /*We need one of these!*/
      case CA_EVENT_STATUS_DESCRIPTOR_TAG:    /*CA Status params in here*/
        ExtractSystemConfigParams(payload_ptr,
                                  bytes_processed,
                                  &event_status_desc);
        status_desc_found = TRUE;
        break;

      /*We need one of these!*/
      case REASON_FOR_CW_DESCRIPTOR_TAG:      /*Entitlement (e.g. PPV, Sub. ) type in here*/
        ExtractReasonForCWParams(payload_ptr,
                                 bytes_processed,
                                 &reason_cw_desc);
        reason_desc_found = TRUE;
        break;

      case VIEWING_PROBLEMS_DESCRIPTOR_TAG:   /*Viewing and Limit conditions in here*/
        ExtractViewingProblemParams(payload_ptr,
                                    bytes_processed,
                                    &problem_desc);

        break;

      case SERVICE_IDENTIFIER_DESCRIPTOR_TAG: /*Service unique tag in here*/
        ExtractServiceIdentifierParams( payload_ptr,
                                        bytes_processed,
                                        &service_id_buffer[0]);
        break;

      case STREAM_REFERENCE_DESCRIPTOR_TAG:   /*Elem stream(s) unique tag in here*/
        ExtractStreamReferenceParams( payload_ptr,
                                      bytes_processed,
                                      &stream_id_desc);
        break;

      case EXCEPTION_DESCRIPTOR_TAG:          /*Textual decription of problem in here*/
      case RECORDING_STATUS_DESCRIPTOR_TAG:   /*Conveys whether we can record*/
      case SI_INFO_DESCRIPTOR_TAG:            /*Contains sync_token and promo_id*/
      case TIME_BLACKOUT_DESCRIPTOR_TAG:      /*Contains end of blackout*/
      case STREAM_OPERATION_DESCRIPTOR_TAG:   /*XTV operation of box in here*/
        break;

      case MASTER_SLAVE_STATUS_DESCRIPTOR_TAG:   /* Master slave status for multi room*/
           ExtractMasterSlaveStatus(payload_ptr,
                                    bytes_processed,
                                    &event_status_desc);
           break;

      default:
        CaAssert(CA_PPV_UNKNOWN_DESC_ERROR);
        break;
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;

  }while(bytes_processed < payload_length);

  /*If we have everything we now need to decode this event*/
  if((status_desc_found == TRUE)&&(reason_desc_found == TRUE))
  {
      status = PpvDecodeEventStatus(&service_id_buffer[0],
                         &stream_id_desc,
                         x_connection,
                         &event_status_desc,
                         &reason_cw_desc,
                         &problem_desc);

    /* Add Event status to the Queue, will be processed on PF update */
    if (status != GCA_OK)
    {
        if(GetNewEventStatusQueuePtr(&p_status_event) == GCA_OK)
        {
          /*Queue these details*/
          memcpy(&p_status_event->service_id_buffer[0], service_id_buffer, sizeof(service_id_buffer));
          p_status_event->stream_id_desc = stream_id_desc;
          p_status_event->x_connection = x_connection;
          p_status_event->event_status_desc = event_status_desc;
          p_status_event->reason_cw_desc = reason_cw_desc;
          p_status_event->problem_desc = problem_desc;
	   p_status_event->isEventQueued= TRUE;	  
        }
    }
  }
  else
  {
    CaAssert(CA_PPV_EVENT_STATUS_DESCS_NOT_FOUND_ERROR);
  }
}

#endif /*VG_SESSION_SUPPORT*/
/******************************************************************************
 *
 *  Function Name : CaPpvStorePurchaseOptionData
 *  Description   : Decodes relevant descriptors that are used to store the
 *                  purchase data payload in the correct option subset
 *
 *  Parameters    :ULONG payload_length - length of payload
 *                 UBYTE *payload_ptr - pointer to payload
 *                 void *payload_tag - memory tag of payload
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaPpvStorePurchaseOptionData(ULONG payload_length, UBYTE *payload_ptr, void *payload_tag)
{
  JUPITER_STREAM_ID stream_id_desc;
  DVB_EVENT_REF data_event_ref;
  unsigned int bytes_processed = 0;
  ULONG desc_end;
  GCA_STATUS service_status = GCA_UNSPECIFIED;
  GCA_STATUS stream_status = GCA_UNSPECIFIED;
  GCA_STATUS option_status = GCA_UNSPECIFIED;
  UBYTE service_id_buffer[SERVICE_IDENTIFIER_LENGTH] = {0};
  UBYTE option_number = 0;
  UBYTE desc_tag;
  UBYTE desc_len;

  memset(&stream_id_desc, 0x00, sizeof(JUPITER_STREAM_ID));

#ifdef CA_PPV_STORE_DEBUG
  CaInfo("Got purch DATA");
#endif

  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    desc_end = bytes_processed + desc_len;

    switch(desc_tag)
    {
      case SERVICE_IDENTIFIER_DESCRIPTOR_TAG:     /*Service unique tag in here*/
        ExtractServiceIdentifierParams( payload_ptr,
                                        bytes_processed,
                                        &service_id_buffer[0]);
        PpvDecodeServiceIdBuffer(service_id_buffer, &data_event_ref);
        service_status = GCA_OK;
        break;

      case STREAM_REFERENCE_DESCRIPTOR_TAG:       /*Elem stream(s) unique tag in here*/
        ExtractStreamReferenceParams( payload_ptr,
                                      bytes_processed,
                                      &stream_id_desc);
        stream_status = GCA_OK;
        break;

      case PURCHASE_OPTION_NUMBER_DESCRIPTOR_TAG: /*Option number in here*/
        ExtractPurchaseOptionNumberParam(payload_ptr,
                                         bytes_processed,
                                         &option_number);
        option_status = GCA_OK;
        break;
     default:
        /* status already = GCA_UNSPECIFIED */
        break;
    }
    bytes_processed = desc_end;
  }while(bytes_processed < payload_length);

  /*
   * If we have all required details then store this payload for later use
   * against the relevant option sub set
   */
  if ((service_status == GCA_OK) && (stream_status == GCA_OK) && (option_status == GCA_OK))
  {
    if (PpvStorePayload(&data_event_ref, &stream_id_desc, payload_tag, payload_length, option_number) == GCA_OK)
    {
      PpvRequestNextOption(&data_event_ref, &stream_id_desc);
    }
    else
    {
      CaAssert(CA_PPV_STORE_PAYLOAD_ERROR);
    }
  }
  else
  {
    CaAssert(CA_PPV_PURCHASE_OPTION_DESC_NOT_FOUND_ERROR);
  }
}


/******************************************************************************
 *
 *  Function Name : CaPpvHandlePurchaseOptionData
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaPpvHandlePurchaseOptionData(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;
  BOOLEAN option_data_desc_found = FALSE;
  BOOLEAN option_num_desc_found = FALSE;
  UBYTE cost_descs_found = 0;
  void *x_connection = (void*)CA_XCONNECTION_INVALID;          /*Data Source Descriptor params*/
  UBYTE service_id_buffer[SERVICE_IDENTIFIER_LENGTH] = {0}; /*Service idntifier descriptor params*/
  ULONG rent_duration = 0xFFFFFFFF;                         /*Rent Option descriptor params*/
  UBYTE end_of_blackout[DATETIME_LENGTH];                   /*Blackout descriptor*/
  UBYTE option_number = 0xFF;                               /*Option Number Descriptor*/
  JUPITER_STREAM_ID stream_id_desc = {0};                         /*Steam reference descriptor params*/
  JUPITER_OPTION_DATA option_data_desc = {0};                     /*Purchase option data descriptor params*/
  JUPITER_OPTION_PROBLEM problem_desc = {0};                      /*Purchase problem descriptor params*/
  /* CQ:863468 */
  JUPITER_COST cost_desc[MAX_COST_DESCS_SUPPORTED] = {{0}};         /*Cost descriptors params*/
  NOTIFICATION_DESCRIPTOR notification_desc = {0};
  ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR entitlement_specfic_desc={0}; /* Data from Entitlement specific info descriptor */
  unsigned char rating = 1;                                         /* 0 is treated as invalid parental rating*/
  FED_INFO fed_int_info= {FALSE,{0}}; /* If FED is not available then we will give the default date and the application is not supposed to use it .*/
  GCA_STATUS status = GCA_OK;

  memset(&end_of_blackout[0], 0xFF, DATETIME_LENGTH);

  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    switch(desc_tag)
    {

      case DATA_SOURCE_DESCRIPTOR_TAG:            /*XConnection in here*/
        ExtractDataSourceParams(payload_ptr,
                                bytes_processed,
                                &x_connection);
        break;


      case SERVICE_IDENTIFIER_DESCRIPTOR_TAG:     /*Service unique tag in here*/
        ExtractServiceIdentifierParams( payload_ptr,
                                        bytes_processed,
                                        &service_id_buffer[0]);
        break;

      case STREAM_REFERENCE_DESCRIPTOR_TAG:       /*Elem stream(s) unique tag in here*/
        ExtractStreamReferenceParams( payload_ptr,
                                      bytes_processed,
                                      &stream_id_desc);
        break;


      /*We need one of these*/
      case PURCHASE_OPTION_NUMBER_DESCRIPTOR_TAG: /*Option number in here*/
        ExtractPurchaseOptionNumberParam(payload_ptr,
                                         bytes_processed,
                                         &option_number);
        option_num_desc_found = TRUE;
        break;

      /*We need one of these*/
      case PURCHASE_OPTION_DATA_DESCRIPTOR_TAG:   /*Option data params in here*/
        ExtractPurchaseOptionDataParams(payload_ptr,
                                        bytes_processed,
                                        &option_data_desc);
        option_data_desc_found = TRUE;
        break;

      case PURCHASE_PROBLEMS_DESCRIPTOR_TAG:      /*Purchase Problem bytes in here*/
        ExtractPurchaseProblemsParams(payload_ptr,
                                      bytes_processed,
                                      &problem_desc);
        break;

      /*We need at least one of these*/
      case COST_DESCRIPTOR_TAG:
        if(cost_descs_found < MAX_COST_DESCS_SUPPORTED)
        {
          ExtractCostParams(payload_ptr,   /*Cost of this option in here*/
                            bytes_processed,
                            &cost_desc[cost_descs_found]);
          cost_descs_found ++;
        }
        else
        {
          CaAssert(CA_PPV_COST_DESC_NUMBER_ERROR);
        }
        break;

      case RENT_OPTION_DATA_DESCRIPTOR_TAG:         /*Duration for which this can be rented in here*/
        ExtractRentOptionDataParams(payload_ptr,
                                    bytes_processed,
                                    &rent_duration);


        break;

      case TIME_BLACKOUT_DESCRIPTOR_TAG:
        ExtractTimeBlackoutParams(payload_ptr,      /*Time any blackout expires in here*/
                                  bytes_processed,
                                  &end_of_blackout[0]);
        break;

      case NOTIFICATION_DESCRIPTOR_TAG:             /*Notification that limits may expire soon in here*/
        ExtractNotificationParams(payload_ptr,
                                  bytes_processed,
                                  &notification_desc);
        break;
      case ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR_TAG: /* The expiration date of OPPV */
        ExtractEntitlementSpecificParams(payload_ptr,
                                  bytes_processed,
                                  &entitlement_specfic_desc);

     break;

      case FINAL_EXPIRY_DATE_DESCRIPTOR_TAG: /* The final expiration date of OPPV */
            fed_int_info.fed_expiry_status = TRUE;
           ExtractFEDOptionDataParams(payload_ptr,
                                   desc_len,
                                   bytes_processed,
                                  (&fed_int_info));
       break;

     case RATING_LEVEL_DESCRIPTOR_TAG:
            ExtractRatingParams(payload_ptr,
                            bytes_processed,
                            &rating);
     break;

     case EXCEPTION_DESCRIPTOR_TAG:                /*Textual decription of problem in here*/
     case METADATA_DESCRIPTOR_TAG:                 /*Metadata in here*/
     case BONUS_POINTS_DESCRIPTOR_TAG:             /*Bonus point deatails for this option in here*/
       break;

      default:
        CaAssert(CA_PPV_UNKNOWN_DESC_ERROR);
        break;
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;

  }while(bytes_processed < payload_length);

  /*If we have everything that we need*/
  if((option_data_desc_found == TRUE)&&(option_num_desc_found == TRUE))/*&&(cost_descs_found > 0))*/
  {
    PpvDecodePurchaseOptionData(  &service_id_buffer[0],
                                  &stream_id_desc,
                                  x_connection,
                                  option_number,
                                  rent_duration,
                                  &end_of_blackout[0],
                                  &option_data_desc,
                                  &problem_desc,
                                  cost_descs_found,
                                  cost_desc,
                                  &notification_desc,
                                  &entitlement_specfic_desc,
                                  &fed_int_info,
                                  rating);
  }
  else
  {
    /* CQ760217 - If purchase option data is not available, then return
                  error to EPG. */
    status = GCA_UNSPECIFIED;
    CaAssert(CA_PPV_PURCHASE_OPTION_DESC_NOT_FOUND_ERROR);
  }

  return status;
}

/******************************************************************************
 *
 *  Function Name : CaPpvHandlePurchaseFailed
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaPpvHandlePurchaseFailed(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;
  BOOLEAN option_num_desc_found = FALSE;
  void *x_connection = (void*)CA_XCONNECTION_INVALID;          /*Data Source Descriptor params*/
  UBYTE service_id_buffer[SERVICE_IDENTIFIER_LENGTH] = {0}; /*Service idntifier descriptor params*/
  UBYTE option_number = 0xFF;                               /*Option number decsriptor*/
  JUPITER_STREAM_ID stream_id_desc;                         /*Steam reference descriptor params*/
  JUPITER_OPTION_PROBLEM problem_desc;                      /*Purchase problem descriptor params*/
  JUPITER_COST_LIMIT cost_limit_desc;                       /*Cost limit desriptor params*/

  memset(&cost_limit_desc, 0x00, sizeof(JUPITER_COST_LIMIT));
  memset(&problem_desc, 0x00, sizeof(JUPITER_OPTION_PROBLEM));
  memset(&stream_id_desc, 0x00, sizeof(JUPITER_STREAM_ID));

  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    switch(desc_tag)
    {

      case DATA_SOURCE_DESCRIPTOR_TAG:            /*XConnection in here*/
        ExtractDataSourceParams(payload_ptr,
                                bytes_processed,
                                &x_connection);
        break;


      case SERVICE_IDENTIFIER_DESCRIPTOR_TAG:     /*Service unique tag in here*/
        ExtractServiceIdentifierParams( payload_ptr,
                                        bytes_processed,
                                        &service_id_buffer[0]);
        break;

      case STREAM_REFERENCE_DESCRIPTOR_TAG:       /*Elem stream(s) unique tag in here*/
        ExtractStreamReferenceParams( payload_ptr,
                                      bytes_processed,
                                      &stream_id_desc);
        break;


      /*We need one of these*/
      case PURCHASE_OPTION_NUMBER_DESCRIPTOR_TAG: /*Option number in here*/
        ExtractPurchaseOptionNumberParam(payload_ptr,
                                         bytes_processed,
                                         &option_number);
        option_num_desc_found = TRUE;
        break;

      case PURCHASE_PROBLEMS_DESCRIPTOR_TAG:      /*Purchase Problem bytes in here*/
        ExtractPurchaseProblemsParams(payload_ptr,
                                      bytes_processed,
                                      &problem_desc);
        break;

      case COST_LIMIT_PROBLEM_DESCRIPTOR_TAG:     /*Cost limits described in here*/
        ExtractCostLimitParams(payload_ptr,
                               bytes_processed,
                               &cost_limit_desc);
        break;

      case EXCEPTION_DESCRIPTOR_TAG:              /*Textual decription of problem in here*/
        break;

      default:
        CaAssert(CA_PPV_UNKNOWN_DESC_ERROR);
        break;
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;

  }while(bytes_processed < payload_length);

  if(option_num_desc_found == TRUE)
  {
    PpvDecodePurchaseFailed(&service_id_buffer[0],
                            &stream_id_desc,
                            x_connection,
                            option_number,
                            &problem_desc,
                            &cost_limit_desc);


  }
  else
  {
    CaAssert(CA_PPV_PURCHASE_FAILED_DESC_NOT_FOUND_ERROR);
  }
}

/******************************************************************************
 *
 *  Function Name : CaPpvHandleStoreIppvRecord
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaPpvHandleStoreIppvRecord(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;
  BOOLEAN option_num_desc_found = FALSE;
  BOOLEAN record_handle_desc_found = FALSE;
  void *x_connection = (void*)CA_XCONNECTION_INVALID;          /*Data Source Descriptor params*/
  UBYTE service_id_buffer[SERVICE_IDENTIFIER_LENGTH] = {0}; /*Service idntifier descriptor params*/
  UBYTE option_number = 0xFF;                               /*Option number decsriptor*/
  JUPITER_STREAM_ID stream_id_desc;                         /*Steam reference descriptor params*/
  JUPITER_RECORD_HANDLE record_handle_desc;

  memset(&stream_id_desc, 0x00, sizeof(JUPITER_STREAM_ID));

  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    switch(desc_tag)
    {

      case DATA_SOURCE_DESCRIPTOR_TAG:            /*XConnection in here*/
        ExtractDataSourceParams(payload_ptr,
                                bytes_processed,
                                &x_connection);
        break;


      case SERVICE_IDENTIFIER_DESCRIPTOR_TAG:     /*Service unique tag in here*/
        ExtractServiceIdentifierParams( payload_ptr,
                                        bytes_processed,
                                        &service_id_buffer[0]);
        break;

      case STREAM_REFERENCE_DESCRIPTOR_TAG:       /*Elem stream(s) unique tag in here*/
        ExtractStreamReferenceParams( payload_ptr,
                                      bytes_processed,
                                      &stream_id_desc);
        break;


      /*We need one of these*/
      case PURCHASE_OPTION_NUMBER_DESCRIPTOR_TAG: /*Option number in here*/
        ExtractPurchaseOptionNumberParam(payload_ptr,
                                         bytes_processed,
                                         &option_number);
        option_num_desc_found = TRUE;
        break;

      /*We need on of these*/
      case IPPV_RECORD_HANDLE_DESCRIPTOR_TAG:
        ExtractRecordHandleParams(payload_ptr,
                                  bytes_processed,
                                  &record_handle_desc);
        record_handle_desc_found = TRUE;
        break;


      case EXCEPTION_DESCRIPTOR_TAG:              /*Textual decription of problem in here*/
        break;

      default:
        CaAssert(CA_PPV_UNKNOWN_DESC_ERROR);
        break;
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;

  }while(bytes_processed < payload_length);

  if((option_num_desc_found == TRUE)&&(record_handle_desc_found == TRUE))
  {
    PpvDecodeStoreRecord( &service_id_buffer[0],
                          &stream_id_desc,
                          x_connection,
                          option_number,
                          &record_handle_desc);
  }
  else
  {
    CaAssert(CA_PPV_DECODE_STORE_RECORD_DESC_NOT_FOUND_ERROR);
  }
}

/******************************************************************************
 *
 *  Function Name : CaPpvHandleStoreIppvRecord
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaPpvHandleCardSlotUpdate(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;
  BOOLEAN card_slot_update_found = FALSE;
  JUPITER_CARD_SLOT_UPDATE card_slot_update;

  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    switch(desc_tag)
    {
      case CARD_SLOT_UPDATE_DESCRIPTOR_TAG:            /*Card Slot details in here*/
        ExtractCardSlotUpdateParams(payload_ptr,
                                    bytes_processed,
                                    &card_slot_update);

        card_slot_update_found = TRUE;
        break;

      default:
        CaAssert(CA_PPV_UNKNOWN_DESC_ERROR);
        break;
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;

  }while(bytes_processed < payload_length);

  if(card_slot_update_found == TRUE)
  {
    PpvDecodeCardSlotUpdate(&card_slot_update);
  }
  else
  {
    CaAssert(CA_PPV_CARD_SLOT_UPDATE_DESC_NOT_FOUND_ERROR);
  }
}


/******************************************************************************
 *
 *  Function Name : ExtractSystemConfigParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractSystemConfigParams(   UBYTE *payload_ptr,
                                         unsigned int bytes_processed,
                                         JUPITER_EVENT_STATUS *ppv_config)
{
  /*Get the ca condition identifier (4 bytes long)*/
  ppv_config->ca_condition_identifier = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 4;

  /*Get the control word status (1 byte long)*/
  ppv_config->control_word_status = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get the extra authorisation (1 byte long)*/
  ppv_config->extra_authorisation = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get the purchase info (1 byte long)*/
  ppv_config->purchase_info = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get the ca service ID (4 bytes long)*/
  ppv_config->ca_service_id = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 4;
}


/******************************************************************************
 *
 *  Function Name : ExtractMasterSlaveStatus
 *  Description   : Decodes the Master Slave statusus
 *
 *  Parameters    :UBYTE *payload_ptr - pointer to payload
 *                 JUPITER_EVENT_STATUS *ppv_config - Jupiter config parameter
 *  Changes       :payload_ptr
 *  Returns       :none
 *
 ******************************************************************************/

static void ExtractMasterSlaveStatus(UBYTE *payload_ptr,
                                         unsigned int bytes_processed,
                                         JUPITER_EVENT_STATUS *event_status_desc)
{

    /**********************************************************************
     * MASTER_SLAVE_STATUS_DESCRIPTOR format
     * Syntax                                       Length    Treat as
     *                                              in bytes
     * master_slave_status_descriptor(){
     * descriptor_tag                               1        unsigned char
     * descriptor_length                            1        unsigned char
     * Master/Slave Status                          1        unsigned char
    *********************************************************************/


   /* Get Master Slave Status ( 1 byte long)*/
   event_status_desc->master_slave_status = payload_ptr[bytes_processed];
   bytes_processed ++;
}

/******************************************************************************
 *
 *  Function Name : ExtractDataSourceParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractDataSourceParams( UBYTE *payload_ptr,
                                     unsigned int bytes_processed,
                                     void **x_connection)
{
  /*Get the X Connection (4 bytes long)*/
  *x_connection = (void*)GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 4;
}


/******************************************************************************
 *
 *  Function Name : ExtractReasonForCWParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractReasonForCWParams( UBYTE *payload_ptr,
                                      unsigned int bytes_processed,
                                      JUPITER_REASON_CW *reason_cw_desc)
{
  /*Get Entitlement Type (1 byte long)*/
  reason_cw_desc->entitlement_type = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get Slot Type (1 byte long)*/
  reason_cw_desc->slot_type = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get Slot Number (2 bytes long)*/
  reason_cw_desc->slot_number = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed +=2;
}


/******************************************************************************
 *
 *  Function Name : ExtractViewingProblemParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractViewingProblemParams( UBYTE *payload_ptr,
                                         unsigned int bytes_processed,
                                         JUPITER_EVENT_PROBLEM *problem_desc)
{
  UBYTE num_bytes;

  /*Get Ca Module Status (1 byte long)*/
  problem_desc->ca_module_status = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get Number of Viewing Problems (1 byte long)*/
  num_bytes = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Should never be the case but check that we wont overflow*/
  if(num_bytes > MAX_VIEWING_PROBLEM_BYTES)
  {
    problem_desc->num_problems = MAX_VIEWING_PROBLEM_BYTES;
  }
  else
  {
    problem_desc->num_problems = num_bytes;
  }

  /*Copy viewing problems (local_number_problems bytes long)*/
  memcpy(problem_desc->viewing_problems, &payload_ptr[bytes_processed], problem_desc->num_problems);
  bytes_processed += num_bytes;

  /*Get Number of Viewing Limits (1 byte long)*/
  num_bytes = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Should never be the case but check that we wont overflow*/
  if(num_bytes > MAX_VIEWING_LIMIT_BYTES)
  {
    problem_desc->num_limits = MAX_VIEWING_LIMIT_BYTES;
  }
  else
  {
    problem_desc->num_limits = num_bytes;
  }

  /*Copy viewing problems (local_number_problems bytes long)*/
  memcpy(problem_desc->viewing_limits, &payload_ptr[bytes_processed], problem_desc->num_limits);
  bytes_processed += num_bytes;
}


/******************************************************************************
 *
 *  Function Name : ExtractPpvConfigParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractPpvConfigParams(UBYTE *payload_ptr,
                                   unsigned int bytes_processed,
                                   JUPITER_PPV_CONFIG *config_desc)
{


    USHORT number_of_service_bitmap_blocks;
    USHORT service_bitmap_block_record_length;

  /*Get Number of IPPV records (2 bytes long)*/
  config_desc->number_of_ippv_records = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;

   /*Get length of IPPV record (2 bytes long)*/
  config_desc->ippv_record_length = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;

  /*Skip Number of history records (2 bytes long)*/
  bytes_processed += 2;

  /*Skip lenghth of history records (2 bytes long)*/
  bytes_processed += 2;

  /*Get Number of Subscription records (2 bytes long)*/
  config_desc->number_of_sub_records = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;

  /*Get length of subscription record (2 bytes long)*/
  config_desc->sub_record_length = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;

  /* Skip IFP records (2bytes) IFP record length (2 bytes) */
  bytes_processed += 4;

  /*Get Number of account slots (2 bytes long)*/
  config_desc->number_of_account_slots = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;

  /*Get length of account slot (2 bytes long)*/
  config_desc->account_slot_length = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;

  /*dont care about the remaning bytes..! */

 /*
        features_supported          1
        features_supported_2        1
        ippv_slot_extension_length  2
        oppv_slot_extension_length  2

    */
    bytes_processed += 6;

    number_of_service_bitmap_blocks = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
    bytes_processed += 2;

    service_bitmap_block_record_length = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
    bytes_processed += 2;

    SetServiceBitmapRecords(number_of_service_bitmap_blocks,
                            service_bitmap_block_record_length);
}


/******************************************************************************
 *
 *  Function Name : ExtractServiceIdentifierParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractServiceIdentifierParams( UBYTE *payload_ptr,
                                            unsigned int bytes_processed,
                                            UBYTE *service_id_buffer)
{
  memcpy(service_id_buffer, &payload_ptr[bytes_processed], SERVICE_IDENTIFIER_LENGTH);
}


/******************************************************************************
 *
 *  Function Name : ExtractStreamReferenceParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractStreamReferenceParams( UBYTE *payload_ptr,
                                          unsigned int bytes_processed,
                                          JUPITER_STREAM_ID *stream_id_desc)
{
  /*Get the stream number (4 bytes long)*/
  stream_id_desc->stream_number = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 4;

  /*Get the stream type (4 bytes long)*/
  stream_id_desc->stream_type = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 4;
}



/******************************************************************************
 *
 *  Function Name : ExtractNumberOfPurchaseOptionsParam
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractNumberOfPurchaseOptionsParam( UBYTE *payload_ptr,
                                            unsigned int bytes_processed,
                                            JUPITER_OPTION_NUMBER *option_number_desc)
{
  /*Get Ca Module Status (1 byte long)*/
  option_number_desc->ca_module_status = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get Purchase Problem (1 byte long)*/
  option_number_desc->purchase_problem = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get Purchase Problem (1 byte long)*/
  option_number_desc->number_of_options = payload_ptr[bytes_processed];
  bytes_processed ++;
}



/******************************************************************************
 *
 *  Function Name : ExtractPurchaseOptionNumberParam
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractPurchaseOptionNumberParam( UBYTE *payload_ptr,
                                              unsigned int bytes_processed,
                                              UBYTE *option_number)
{
  /*Get Option Number (1 byte long)*/
  *option_number = payload_ptr[bytes_processed];
  bytes_processed ++;
}


/******************************************************************************
 *
 *  Function Name : ExtractPurchaseOptionDataParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractPurchaseOptionDataParams( UBYTE *payload_ptr,
                                             unsigned int bytes_processed,
                                             JUPITER_OPTION_DATA *option_data_desc)
{
  /*Get Entitlement Type (1 byte long)*/
  option_data_desc->entitlement_type = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get the purchase method BMP (2 bytes long)*/
  option_data_desc->purchase_method = payload_ptr[bytes_processed]; /*Only interested in first byte*/
  bytes_processed += 2;

  /*Get the purchase method expiration day (12 bytes long)*/
  memcpy(&option_data_desc->expiration_date[0], &payload_ptr[bytes_processed], DATETIME_LENGTH);
  bytes_processed += DATETIME_LENGTH;

  /*Get the CA Service ID (4 bytes long)*/
  option_data_desc->ca_service_id = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 4;

  /*Get the CA account slot ID (2 bytes long)*/
  option_data_desc->account_slot_id = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;
}


/******************************************************************************
 *
 *  Function Name : ExtractPurchaseProblemsParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractPurchaseProblemsParams(UBYTE *payload_ptr,
                                          unsigned int bytes_processed,
                                          JUPITER_OPTION_PROBLEM *problem_desc)

{
  UBYTE num_bytes;

  /*Get Ca Module Status (1 byte long)*/
  problem_desc->ca_module_status = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get Ca Status (1 byte long)*/
  problem_desc->ca_status = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get Number of Viewing Problems (1 byte long)*/
  num_bytes = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Should never be the case but check that we wont overflow*/
  if(num_bytes > MAX_VIEWING_PROBLEM_BYTES)
  {
    problem_desc->num_problems = MAX_VIEWING_PROBLEM_BYTES;
  }
  else
  {
    problem_desc->num_problems = num_bytes;
  }

  /*Copy viewing problems (local_number_problems bytes long)*/
  memcpy(&problem_desc->problems[0], &payload_ptr[bytes_processed], problem_desc->num_problems);
  bytes_processed += num_bytes;

  /*Get Number of Viewing Limits (1 byte long)*/
  num_bytes = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Should never be the case but check that we wont overflow*/
  if(num_bytes > MAX_VIEWING_LIMIT_BYTES)
  {
    problem_desc->num_limits = MAX_VIEWING_LIMIT_BYTES;
  }
  else
  {
    problem_desc->num_limits = num_bytes;
  }

  /*Copy viewing problems (local_number_problems bytes long)*/
  memcpy(&problem_desc->limits[0], &payload_ptr[bytes_processed], problem_desc->num_limits);
  bytes_processed += num_bytes;
}


/******************************************************************************
 *
 *  Function Name : ExtractCostParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractCostParams(UBYTE *payload_ptr,
                              unsigned int bytes_processed,
                              JUPITER_COST *cost_desc)
{
  UBYTE num_bytes;

  /*Get cost type (1 byte long)*/
  cost_desc->cost_type = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get Cost (4 bytes long)*/
  cost_desc->cost = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 4;

  /*Get the Currency (2 bytes long)*/
  cost_desc->currency = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;

  /*Get the Cost Problem*/
  cost_desc->cost_problem = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get Number of Viewing Limits (1 byte long)*/
  num_bytes = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Should never be the case but check that we wont overflow*/
  if(num_bytes > MAX_VIEWING_LIMIT_BYTES)
  {
    cost_desc->cost_num_limits = MAX_VIEWING_LIMIT_BYTES;
  }
  else
  {
    cost_desc->cost_num_limits = num_bytes;
  }

  /*Copy viewing problems (local_number_problems bytes long)*/
  memcpy(&cost_desc->cost_limits[0], &payload_ptr[bytes_processed], cost_desc->cost_num_limits);
  bytes_processed += num_bytes;
}


/******************************************************************************
 *
 *  Function Name : ExtractRentOptionDataParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractRentOptionDataParams(UBYTE *payload_ptr,
                                        unsigned int bytes_processed,
                                        ULONG *rent_duration)
{
  /*Get rent duration (4 bytes long)*/
  *rent_duration = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 4;
}


/******************************************************************************
 *
 *  Function Name : ExtractTimeBlackoutParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractTimeBlackoutParams(UBYTE *payload_ptr,
                                      unsigned int bytes_processed,
                                      UBYTE *end_of_blackout)
{
  /*Get the Time balockout (12 bytes long)*/
  memcpy(&end_of_blackout[0], &payload_ptr[bytes_processed], DATETIME_LENGTH);
  bytes_processed += DATETIME_LENGTH;
}


/******************************************************************************
 *
 *  Function Name : ExtractTimeBlackoutParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractCostLimitParams( UBYTE *payload_ptr,
                                    unsigned int bytes_processed,
                                    JUPITER_COST_LIMIT *cost_limit_desc)
{
  UBYTE num_bytes;

  /*Get Cost Problem (1 byte long)*/
  cost_limit_desc->cost_problem = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get Number of Viewing Limits (1 byte long)*/
  num_bytes = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Should never be the case but check that we wont overflow*/
  if(num_bytes > MAX_VIEWING_LIMIT_BYTES)
  {
    cost_limit_desc->cost_num_limits = MAX_VIEWING_LIMIT_BYTES;
  }
  else
  {
    cost_limit_desc->cost_num_limits = num_bytes;
  }

  /*Copy viewing problems (local_number_problems bytes long)*/
  memcpy(&cost_limit_desc->cost_limits[0], &payload_ptr[bytes_processed], cost_limit_desc->cost_num_limits);
  bytes_processed += num_bytes;
}


/******************************************************************************
 *
 *  Function Name : ExtractRecordHandleParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractRecordHandleParams( UBYTE *payload_ptr,
                                       unsigned int bytes_processed,
                                       JUPITER_RECORD_HANDLE *record_handle_desc)
{
  /*Get the Slot Number (2 bytes long)*/
  record_handle_desc->slot_number = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;

 /*Get Ca Service ID (4 bytes long)*/
  record_handle_desc->ca_service_id = GetULongFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 4;
}


/******************************************************************************
 *
 *  Function Name : ExtractCardSlotUpdateParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractCardSlotUpdateParams(UBYTE *payload_ptr,
                                        unsigned int bytes_processed,
                                        JUPITER_CARD_SLOT_UPDATE *card_slot_update)
{
  /*Get the slot type (1 byte long)*/
  card_slot_update->slot_type = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get the slot number (2 bytes long)*/
  card_slot_update->slot_number = GetUShortFromBigEndienDesc(&payload_ptr[bytes_processed]);
  bytes_processed += 2;
}

/******************************************************************************
 *
 *  Function Name : ExtractNotificationParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void ExtractNotificationParams(UBYTE *payload_ptr,
			                          unsigned int bytes_processed,
									  NOTIFICATION_DESCRIPTOR *notification_desc)
{
  /*Get the threshold exceeded (1 byte long)*/
  notification_desc->threshold_exceeded = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Get the ippv slot table almost full (1 byte long)*/
  notification_desc->ippv_slot_table_almost_full = payload_ptr[bytes_processed];
  bytes_processed ++;
}


/******************************************************************************
 *
 *  Function Name : ExtractEntitlementSpecificParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void ExtractEntitlementSpecificParams(UBYTE *payload_ptr,
                                             unsigned int bytes_processed,
                                             ENTITLEMENT_SPECIFIC_INFO_DESCRIPTOR *entitlement_specfic_info)
{
  /* Get the entitlement location (1 byte long) */
  entitlement_specfic_info->entitlement_location = payload_ptr[bytes_processed];
  bytes_processed ++;

  /* Get the entitlement slot number (2 bytes long) */
  memcpy(&entitlement_specfic_info->entitlement_slot_number[0], &payload_ptr[bytes_processed], 2);
  bytes_processed += 2;

  /* Get the entitlement expiry date (12 bytes long) */
  memcpy(&entitlement_specfic_info->entitlement_expiry_date[0], &payload_ptr[bytes_processed], DATETIME_LENGTH);
  bytes_processed += DATETIME_LENGTH;
}

/******************************************************************************
 *
 *  Function Name : ExtractFEDOptionDataParams
 *  Description   : Function used to get the final expiry date
 *                  (12 bytes long  YY MM DD hh mm ss)
 *                       and additional FED info bytes (3 bytes long).
 *                       When additional info byte 2 has its bit '1'
 *                       set to '1', expiry status is re-set to FALSE.
 *
 *  Parameters    : const UBYTE *payload_ptr,
 *                  UBYTE payload_len,
 *                  unsigned int bytes_processed,
 *                  FED_INFO *fed_info
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ExtractFEDOptionDataParams( const UBYTE *payload_ptr,
                                        UBYTE payload_len,
                                        unsigned int bytes_processed,
                                        FED_INFO *fed_info)
{
  /*Get the final expiry date (12 bytes long	YY MM DD hh mm ss)*/
  (void)memcpy(&fed_info->final_expiry_date[0], &payload_ptr[bytes_processed], FED_DATE_LENGTH);
  bytes_processed += FED_DATE_LENGTH;

  if(payload_len >= FED_DATA_LENGTH)
  {
    /*num_of_additional_infos, info_byte_1, info_byte_2*/
    (void)memcpy(&fed_info->additional_info[0], &payload_ptr[bytes_processed], FED_ADDITIONAL_LENGTH);
    bytes_processed += FED_ADDITIONAL_LENGTH;
    if((fed_info->additional_info[0] >= FED_NUM_ADDITIONAL_INFO)
       && (fed_info->additional_info[2] & FED_UNLIMITED_VALIDITY))
    {
      fed_info->fed_expiry_status = FALSE;
    }
  }
}

static void ExtractRatingParams(UBYTE *payload_ptr,
                                unsigned int bytes_processed,
                                unsigned char *rating)
{
    /*Get the parental rating (1 byte long)*/
    *rating = payload_ptr[bytes_processed];
    bytes_processed ++;

}



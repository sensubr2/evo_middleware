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
*  File Name           :  CaOsHndl.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Handle Jupiter N3T009 events
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.18  $$Author:   prakashk  $$Date:   Dec 13 2006 16:46:06  $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "appqueue.h"
#include "_n3t008.h"
#include "n3t009.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "ca_core.h"
#include "casm_ev.h"
#include "can3app.h"
#include "caoshndl.h"
#include "caconfig.h"
#include "cachain.h"
#include "caprice.h"
#include "caemail.h"
#include "causer.h"
#include "caerr.h"
#include "camsg.h"
#include "cappv.h"
#include "cautil.h"
#include "catable.h"
#ifdef    CI_SUPPORT
#include "cafpapi.h"
#endif    /*CI_SUPPORT*/
#include "coredbg.h"
#include "sub_mon.h"
#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
#include "vg_cadrm_api.h"
#include "vg_session.h"
#endif

static void CaOsEventProcess(unsigned long event_id, int copied_payload_length, unsigned char *payload_ptr);

#ifdef    CI_SUPPORT
#ifdef CORE_FUTURE_USE
static int CaOsdCancelEvent( ULONG event, void * pl);
#endif /* CORE_FUTURE_USE */
BOOLEAN CA_FingerPrintActive(void);
#endif    /*CI_SUPPORT*/

extern OS_EVENT *CASM_EV_QUEUE;

/******************************************************************************
 *
 *  Function Name : CaN3AppInitGlue
 *  Description   : Initialise the App glue
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaN3AppInitGlue(void)
{
  CaInitPpv();
  /*CaInitUser();*/  /*Cannot initialise user functionality until card is ready*/
  /*CaInitEmail();*/ /*Cannot initialise email functionality until card is ready*/
  CaInitMessage();
  CaInitUtil();
}

/******************************************************************************
 *
 *  Function Name : CaN3AppEnteredStandby
 *  Description   : Notify GCA that standby state has been entered
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaN3AppEnteredStandby(void)
{
  CaUserHandleStandbyStateEntered();
}

/******************************************************************************
 *
 *  Function Name : CaN3AppCallbackFecmAcquired
 *  Description   : Callback function from SVM
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaN3AppCallbackFecmAcquired(TAG table_tag)
{
  CaOsEventSendToCasm(CASM_EV_SV_FECM_ACQUIRED, &table_tag, sizeof(table_tag));
}


/******************************************************************************
 *
 *  Function Name : CaN3AppCallbackPFAcquired
 *  Description   : Callback function from SVM
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaN3AppCallbackPFAcquired(TAG table_tag)
{
    CaOsEventSendToCasm(CASM_EV_SV_PF_TABLE_ACQUIRED, &table_tag, sizeof(table_tag));
}

/******************************************************************************
 *
 *  Function Name : CaN3AppCallbackMultiPricingTableAcquired
 *  Description   : Callback function from SVM task
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaN3AppCallbackMultiPricingTableAcquired(TAG table_tag)
{
  CaOsEventSendToCasm(CASM_EV_SV_MULTI_PRICING_TABLE_ACQUIRED, &table_tag, sizeof(table_tag));
}

/******************************************************************************
 *
 *  Function Name : CaN3AppHandleSvmFecmAcquired
 *  Description   : Event Handler
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaN3AppHandleSvmFecmAcquired(HANDLE fecm_handle)
{
    USHORT fecm_request_id;
    REQUEST_TYPE req_type;
    GCA_STATUS status;
    UBYTE fecm_index;

    CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "CaN3AppHandleSvmFecmAcquired", "ENTER. Input fecm_handle [0x%x]",fecm_handle));
#ifdef ENABLE_LP64_SUPPORT
    if ((uintptr_t)fecm_handle & SUB_TABLE_AVAILABLE)
#else
   if ((int)fecm_handle & SUB_TABLE_AVAILABLE)
#endif
    {
        fecm_request_id = CaTableLockFecmPtr(fecm_handle);
        status = GetRequestTypeFromRequestId(fecm_request_id, &req_type);

        CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "CaN3AppHandleSvmFecmAcquired",
            "fecm_request_id [%d], status [%d], req_type [%d]",fecm_request_id,status,req_type));

        if(status == OK)
        {
            if(req_type == EVENT_ENQUIRY)
            {
                CaTableKillFecmTimer(EVENT_ENQUIRY_SLOT);
                PpvOptionsFecmAcquired(fecm_request_id);
            }
            else if(req_type == PURCHASE_BUNDLE)
            {
                fecm_index = FindIndexWithRequestID(fecm_request_id);
                CaTableKillFecmTimer(fecm_index);
                FormatPurchaseDataBundle(fecm_request_id);
            }
            else
            {
#ifdef CA_DEBUG
                CaInfo("CaN3AppHandleSvmFecmAcquired(): ERROR!!!: Received invalid req_type: %d\n", req_type);
#endif
            }
        }
    }
}

/******************************************************************************
 *
 *  Function Name : CaN3AppHandleSvmEnableEITPFActual
 *  Description   : Service Enabled
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaN3AppHandleSvmEnableEITPFActual(void *pl)
{
  CaTableEnableEITPFActual(pl);
}

/******************************************************************************
 *
 *  Function Name : CaN3AppHandleSvmDisableEITPFActual
 *  Description   : Service disabled
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaN3AppHandleSvmDisableEITPFActual(void *pl)
{
    CA_PL_SERVICE_DISABLED *pl_service_disabled = pl;
    CA_STREAM_OPERATION x_operation = STREAM_OP_INVALID;

    x_operation = GetXconnOperation(pl_service_disabled->connection);

#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
    VGSS_ClearRecordExpiryDateFromStoredList(pl_service_disabled->connection);
#endif /* ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED */

#ifdef CA_PPV_STORE_DEBUG
    CaInfo("Disable PF");
#endif

  /*ULive01119775 - cancelling of FECM timers and ppv option reset is avoided
    in this flow as timeout and purchase option arrival was not handled in
    case of signal unlock and lock*/

    if((x_operation != STREAM_OP_RECORD) && (x_operation != STREAM_OP_LIVE_STREAMING_TO_VERTICAL_DEVICE))
    {
        PpvDecodeReset(pl);
        PpvCancelOptionsUpdateTimer();
    }
    CaTableDisableEITPFActual(pl);

}

/******************************************************************************
 *
 *  Function Name : CaN3AppHandleSvmPFAcquired
 *  Description   : Event handler
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaN3AppHandleSvmPFAcquired(void *pl)
{
    TAG connection;
    CA_STREAM_OPERATION x_operation = STREAM_OP_INVALID;

    connection = GetEitPfConnection(*(HANDLE *)pl);
    x_operation = GetXconnOperation(connection);

#ifdef CA_DEBUG
#ifdef ENABLE_LP64_SUPPORT
 CaInfo("GCA: Info: PF change 0x%X", (uintptr_t)(*(HANDLE *)pl));
#else
 CaInfo("GCA: Info: PF change 0x%X", (int)(*(HANDLE *)pl));
#endif
#endif

    if(CaTablePFTableAcquired(*(HANDLE *)pl) == GCA_OK)
    {
        if(x_operation != STREAM_OP_RECORD)
        {
            PpvDecodePFUpdate(*(HANDLE *)pl);
        }

#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
        if((x_operation == STREAM_OP_RECORD) && (x_operation != STREAM_OP_LIVE_STREAMING_TO_VERTICAL_DEVICE))
        {
            VGSS_SetEventExpiryDateFromUCCSDataOnEitPfUpdate(connection);
        }
#endif

    }
}

/******************************************************************************
 *
 *  Function Name : CaN3AppHandleSvmMultiPricingTableAcquired
 *  Description   : Event handler
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void CaN3AppHandleSvmMultiPricingTableAcquired(void *pl)
{
  CaTableMultiPricingTableAcquired(*(HANDLE *)pl);
}

/******************************************************************************
 *
 *  Function Name : CaN3AppHandleVerifierEvent
 *  Description   : Retrieve the associate event payload and process
 *
 *
 *  Parameters    : event_id
 *                  payload_handle
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaN3AppHandleVerifierEvent(unsigned long event_id, unsigned long payload_handle)
{
  GCA_STATUS status;
  int payload_length;
  int copied_payload_length = 0;
  void *payload_tag = NULL;
  unsigned char* payload_ptr = NULL;

  /**************Retrieve payload *********************/

  /*Get payload length*/
  if((status = CaApi_GetCaEventPayloadLength(event_id, payload_handle, &payload_length)) == GCA_OK)
  {
    if(payload_length != 0)
    {
      /*Allocate memory for payload*/
      if((payload_tag = CORE_MAlloc(payload_length)) != NULL)
      {
        if((payload_ptr = CORE_MLock(payload_tag)) != NULL)
        {
          /*Retrieve the payload*/
          if((status = CaApi_GetCaEventPayload(event_id, payload_handle, payload_length, &copied_payload_length, payload_ptr)) != GCA_OK)
          {
            CaAssert(CA_OS_JUPITER_GET_EVENT_ERROR);
          }
        }
        else
        {
          status = GCA_UNSPECIFIED;
          CaAssert(CA_OS_MEMORY_ERROR);
        }
      }
      else
      {
        status = GCA_UNSPECIFIED;
        CaAssert(CA_OS_MEMORY_ERROR);
      }
    }
    else/* no payload*/
    {
      status = GCA_UNSPECIFIED;
      CaAssert(CA_OS_NULL_PAYLOAD_ERROR);
    }

  /**************Process the event and payload **********/

    if(status == GCA_OK)
    {
      /*
       * CA_EV_PURCHASE_OPTION_DATA is a special case.
       * CASM stores purchase data before sending App purchasable event
       */
      if (event_id == CA_EV_PURCHASE_OPTION_DATA)
      {
        CaPpvStorePurchaseOptionData((ULONG)payload_length, (UBYTE*)payload_ptr, payload_tag);
        /* set tag to NULL so we don't free the payload below */
        payload_tag = NULL;
      }
      else
      {
        CaOsEventProcess(event_id, copied_payload_length, payload_ptr);
      }
    }

    /*Free the payload memory if it was required*/
    if(payload_tag != NULL)
    {
      CORE_MFree(payload_tag);
    }
  }
  else
  {
    CaAssert(CA_OS_JUPITER_GET_PAYLOAD_ERROR);
  }
}


/******************************************************************************
 *
 *  Function Name : CaOsEventProcess
 *  Description   : Process the event and payload
 *
 *
 *  Parameters    :	event_id
 *                  payload_length
 *                  payload_ptr
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void CaOsEventProcess(unsigned long event_id, int payload_length, unsigned char *payload_ptr)
{
  switch(event_id)
  {
   case CA_EV_HEP_COMPLETED:/* CQ989672-HEP Implementation */
        CaHandleHEPCompletedStatus((ULONG)payload_length, (UBYTE*)payload_ptr);
        break;

    case CA_EV_GET_PURCHASE_HISTORY_COMPLETED:/* CQ989672-HEP Implementation */
        CaHandleGetPurchaseHistoryCompletedStatus((ULONG)payload_length, (UBYTE*)payload_ptr);
        break;

    case CA_EV_CARD_STATUS:
      CaConfigHandleCardStatus((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;

    case CA_EV_CA_MODULE_CONFIG:
      CaConfigHandleModuleConfig((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;

    case CA_EV_USER_PARAMETER_UPDATE:
      CaUserHandleParameterUpdate((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;

    case CA_EV_DISPLAY_MSG:
      CaMsgHandleDisplayMsg((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;

    case CA_EV_CHANGE_IN_EMAIL_STATUS:
      CaEmailHandleChangeInStatus((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;

#ifndef VG_SESSION_SUPPORT
    case CA_EV_CA_EVENT_STATUS:
      CaPpvHandleEventStatus((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;
#endif /*VG_SESSION_SUPPORT*/

    case CA_EV_PPV_CONFIGURATION:
      CaPpvHandleConfigDescriptor((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;

    case CA_EV_NUMBER_OF_PURCHASE_OPTIONS:
      CaPpvHandlePurchaseOptionsNumber((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;
    /* This event is no longer handled here...
    case CA_EV_PURCHASE_OPTION_DATA:
      CaPpvHandlePurchaseOptionData((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;
    */
    case CA_EV_PURCHASE_ACTION_FAILURE:
      CaPpvHandlePurchaseFailed((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;

    case CA_EV_STORE_IPPV_RECORD:
      CaPpvHandleStoreIppvRecord((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;

    case CA_EV_CARD_SLOT_UPDATE:
      CaPpvHandleCardSlotUpdate((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;

    case CA_EV_CHAINING_STATUS:
      CaChainHandleChangeInStatus((ULONG)payload_length, (UBYTE*)payload_ptr);
      break;

    case CA_EV_CALLBACK_STATUS:
      break;

    case CA_EV_USER_PARAMETER_CERTIFICATE:
      break;

    case CA_EV_RAW_DATA_TO_EPG:
      /* Unless max payload size is reduced to 64 again, we should not have any issues */
      if (payload_length > OS_MAX_PAYLOAD_SIZE)
      {
#ifdef CA_DEBUG
          CaInfo("Warning!!! Payload length exceeds uCos's capabilities!!!");
#endif
          break;
      }
      CORE_PostApplicationEvent(EV_CA_RAW_DATA_TO_EPG, payload_ptr, (int)payload_length);
      break;

    default:
      CaAssert(CA_OS_UNKNOWN_EVENT_ERROR);
      break;
   }
}


/******************************************************************************
 *  Function Name : CaOsEventSendToApp
 *  Description   :
 *
 *  Parameters    : event            event to send
 *                  payload          payload to send
 *                  payload_size     payload size
 *
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS CaOsEventSendToApp(ULONG event, void *payload, unsigned int payload_size)
{
  GCA_STATUS status;

  status = CORE_PostApplicationEvent(event, payload, (int)payload_size);

  if(status != GCA_OK)
  {
    status = GCA_ACTION_FAILED;
    CaAssert(CA_OS_POST_ERROR);
  }
  CaNotifyClients(event,payload, payload_size);

  return (status);
}

GCA_STATUS CaOsEventSendToAppEx(ULONG event, void *payload, unsigned int payload_size, UBYTE queue_priority)
{
    GCA_STATUS status;

    status = CORE_PostApplicationEventEx(event, payload, (int)payload_size, queue_priority);

    if(status != GCA_OK)
    {
        status = GCA_ACTION_FAILED;
        CaAssert(CA_OS_POST_ERROR);
    }

    return (status);
}

#if defined (CORE_FUTURE_USE) &&defined (CI_SUPPORT)
/******************************************************************************
 *  Function Name : CaOsdCancelEvent
 *  Description   : test to see if a osd cancel/remove is being sent.
 *
 *  Parameters    : event            event to test
 *                  payload          payload to test
 *
 *  Changes       :
 *  Returns       : non zero if cancel event
 *
 ******************************************************************************/
int CaOsdCancelEvent( ULONG event, void * pl)
{
     int rc = 0;

     if (EV_CA_MSG_DISPLAY==event)
     {
         rc = (((PL_CA_OSD_MSG *)pl)->msg_number==0);
     }

    return rc;
}
#endif    /*CI_SUPPORT && CORE_FUTURE_USE*/

/******************************************************************************
 *  Function Name : CaOsEventSendToCasm
 *  Description   :
 *
 *  Parameters    : event            event to send
 *                  payload          payload to send
 *                  payload_size     payload size
 *
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS CaOsEventSendToCasm(ULONG event, void *payload, unsigned int payload_size)
{
  GCA_STATUS status;

  status = OSQEasyPost(payload,
                       payload_size,
                       CASM_EV_QUEUE,
                       CORE_TASK_UNKNOWN,
                       CASM_TASK,
                       event);

  if(status != GCA_OK)
  {
    status = GCA_ACTION_FAILED;
    CaAssert(CA_OS_POST_ERROR);
  }

  return (status);
}






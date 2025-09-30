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
*  File Name           :  CaPpvApi.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Jupiter PPV API Handler
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*   08.01.96 - v1.0     Initial version.
*
*  $Revision:   1.10  $$Author:   ramaraom  $$Date:   Jun 21 2006 11:40:14  $
*
******************************************************************************/
/*lint -e10*/

#include "type.h"
#include "ucos.h"
#include "_n3t008.h"
#include "n3t009.h"

#include "apicagen.h"
#include "apicaprv.h"
#include "ca_core.h"

#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "casm_ev.h"
#include "cappv.h"
#include "can3app.h"
#include "catable.h"
#include "cappvopt.h"

/*lint +e10*/

GCA_STATUS CaPpvCancelContentEnquiry(CA_PL_CANCEL_CONTENT_ENQUIRY *payload);


/******************************************************************************
 *
 *  Function Name : CaInitPpv
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaInitPpv(void)
{
  PpvOptionsInit();
}

/******************************************************************************
 *
 *  Function Name : CaPpvEventEnquiry
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaPpvEventEnquiry(const DVB_EVENT_REF *event_ref)
{
  void *x_connection = CA_XCONNECTION_INVALID;
  JUPITER_STREAM_ID stream_id_desc;

  /* ULive01506575:[IPPV] Unable to purchase any future IPPV events when
   * playback is happening.
   * Here X_connection should be invalid only, it should not be current decoder's
   * x_connection. So removing the call CORE_GetDefaultDecXconn()
   */

  /*Use wild cards (-1) to get options for all stream types*/
  stream_id_desc.stream_number = (ULONG)-1;
  stream_id_desc.stream_type = 0;

  /*CQ 7932 : The PPV Options Builder will not work if an FECM enquiry is made for the present
    event TBD*/

  /*Temp Fix If we have PF and this request is not for the present event then the Option Builder
    can handle OK*/

  /* Multi PPV logic requires FECM query for current event as well */
  /*if(CaTableGetDvbEventRef(&present_event_ref) == GCA_OK)
  {
    if(present_event_ref.event_id == event_ref->event_id)
    {
        return GCA_UNSPECIFIED;
    }
  }*/

  return(PpvOptionsNewOptionSet( event_ref,
                                 &stream_id_desc, /*stream_id_desc : shouldnt be needed for FECM enq*/
                                 x_connection,
                                 0x00000000,      /*ca_condition_id : dont care*/
                                 FECM_BASED)            /*TRUE, this is fecm based*/);

}


/******************************************************************************
 *
 *  Function Name : CaPpvEventGetFirstPurchaseOption
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaPpvEventGetFirstPurchaseOption(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, ULONG *problem, void *extra_info)
{
  GCA_STATUS status;

  status = PpvOptionsGetOptionData(event_ref, option_tag, ent_type, ent_status, price, problem, (CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL*)extra_info, TRUE); /*TRUE so as to get first option*/

  return (status);
}

/******************************************************************************
 *
 *  Function Name : CaPpvEventGetNextPurchaseOption
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaPpvEventGetNextPurchaseOption(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, ULONG *problem, void *extra_info)
{
  GCA_STATUS status;

  status = PpvOptionsGetOptionData(event_ref, option_tag, ent_type, ent_status, price, problem, (CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL*)extra_info, FALSE); /*FALSE so as to get next option*/

  return (status);
}

/******************************************************************************
 *
 *  Function Name : CaPpvEventPurchase
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaPpvEventPurchase(const DVB_EVENT_REF *event_ref, TAG option_tag, TAG *account_tag, ULONG *problem, void *extra_info)
{
  GCA_STATUS status;

  /*This function will hold up this thread*/
    status = PpvOptionsPurchaseOption(event_ref, option_tag, account_tag, problem, extra_info);

  return (status);
}

/******************************************************************************
 *
 *  Function Name : CaPpvEventCancelPurchase
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaPpvEventCancelPurchase(TAG account_tag)
{
  GCA_STATUS status;

  status = PpvAccountsCancelPurchase(account_tag);

  return (status);
}

/******************************************************************************
 *
 *  Function Name : CaPpvEventReadAccountSlotByTag
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaPpvEventReadAccountSlotByTag(UBYTE account_slot_type, TAG account_tag, void *account_slot_data, void *extra_info)
{
  GCA_STATUS status;

  status = PpvAccountsReadAccountSlotByTag(account_slot_type, account_tag, account_slot_data, extra_info);

  return (status);
}

/******************************************************************************
 *  Function Name : CaPpvCancelContentEnquiry
 *  Description   : This API is called from CASM task to handle the cancellation
                    of content enquiry process
 *
 *  Parameters    : payload: Pointer pointing to the reference structure of the
                    event for which the content enquiry needs to be cancelled.
 *
 *  Returns       : status: Status of the cancellation.
 *
 ******************************************************************************/
GCA_STATUS CaPpvCancelContentEnquiry(CA_PL_CANCEL_CONTENT_ENQUIRY *payload)
{
     GCA_STATUS status = GCA_OK;

     status = PpvOptionsCancelPurchaseBundleOptionSet((const DVB_EVENT_REF*)&payload->event_ref);
     
     return status;
}
/******************************************************************************
 *
 *  Function Name : CaPpvContentEnquiry
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

GCA_STATUS CaPpvContentEnquiry(CA_PL_CONTENT_ENQUIRY *payload)
{
     GCA_STATUS status = NOT_OK;
      JUPITER_STREAM_ID stream_id_desc;
    UBYTE *purchase_bundle;

    /*TBD Get X connection*/

    /*Use wild cards (-1) to get options for all stream types*/
    stream_id_desc.stream_number = (ULONG)-1;
    stream_id_desc.stream_type = 0;
    purchase_bundle = (UBYTE *)CORE_MLock((const HANDLE)payload->purchase_bundle_tag);
    status = SetSelectedFECMForQuery(payload->connection,&payload->event_ref, purchase_bundle, &stream_id_desc);

    if(OK == status)
    {
        status = PpvOptionsNewOptionSet((const DVB_EVENT_REF*)&payload->event_ref,
                                        &stream_id_desc, /*stream_id_desc : shouldnt be needed for FECM enq*/
                                        payload->connection,
                                        0x00000000,      /*ca_condition_id : dont care*/
                                        PUR_BUNDLE_BASED);
    }
    CORE_MUnlock((const HANDLE)payload->purchase_bundle_tag);
    CORE_MFree((const HANDLE)payload->purchase_bundle_tag);
    return status;

}


/******************************************************************************
 *
 *  Function Name : ResetECMSet
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS ResetECMSet(void)
{
    GCA_STATUS status = GCA_OK;

    ClearECMSet();

    return status;
}




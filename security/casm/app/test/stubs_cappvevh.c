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
*  Project Name        :  CASM
*  Task/Module Name    :  unit test.
*  File Name           :  stubs_cappvevh.c
*  Author              :  Anil Chatty
*  Originated          :  23 Feb 2015
*
*  Description         :  cunit stub for cappvevh.c
*			           :
*
******************************************************************************
*/

#include "CUnit.h"
#include "Automated.h"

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
#include "cappvevh.h"

typedef USHORT OS_STATUS;
typedef USHORT OS_EVENT;/*temp*/

UBYTE fed_test_caseValue;

void PpvDecodeCardSlotUpdate(JUPITER_CARD_SLOT_UPDATE *card_slot_update){}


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
                                  FED_INFO *final_expiry_date_info){

  /*verify FED_INFO*/
  CU_ASSERT_PTR_NOT_NULL(final_expiry_date_info);
  if(final_expiry_date_info)
  {
    printf("checking case : %d\n",fed_test_caseValue);
    switch(fed_test_caseValue)
    {
      case 1:/*unlimited validity*/
		  CU_ASSERT_FALSE(IsValidDateandTime(final_expiry_date_info->final_expiry_date));
		  CU_ASSERT_EQUAL(final_expiry_date_info->fed_expiry_status,FALSE);
	  	break;
	  case 2:/*Limited validity*/
		  CU_ASSERT_TRUE(IsValidDateandTime(final_expiry_date_info->final_expiry_date));
		  CU_ASSERT_EQUAL(final_expiry_date_info->fed_expiry_status,TRUE);
	  	break;
	  case 3:/*failure : invalid data for unlimited validity*/
		  CU_ASSERT_FALSE(IsValidDateandTime(final_expiry_date_info->final_expiry_date));
		  CU_ASSERT_EQUAL(final_expiry_date_info->fed_expiry_status,TRUE);
	  	break;
	  case 4:/*limited validity date with info byte 2 set*/
		  CU_ASSERT_TRUE(IsValidDateandTime(final_expiry_date_info->final_expiry_date));
		  CU_ASSERT_EQUAL(final_expiry_date_info->fed_expiry_status,FALSE);
	  	break;
		case 5:/*unlimited validity with 12 bytes FED desc length*/
			CU_ASSERT_FALSE(IsValidDateandTime(final_expiry_date_info->final_expiry_date));
			CU_ASSERT_EQUAL(final_expiry_date_info->fed_expiry_status,TRUE);
		  break;
    }
	
  }
}
GCA_STATUS PpvDecodeEventStatus(UBYTE *service_id_buffer,
                          JUPITER_STREAM_ID *stream_id_desc,
                          void *x_connection,
                          JUPITER_EVENT_STATUS *event_status_desc,
                          JUPITER_REASON_CW *reason_cw_desc,
                          JUPITER_EVENT_PROBLEM *problem_desc){

  return 0;
}

GCA_STATUS GetNewEventStatusQueuePtr(CA_VERIFIER_STATUS_EVENT **p_p_status_event){
  return 0;
}

void PpvDecodeNumberOfPurchaseOptions(UBYTE *service_id_buffer,
                                      JUPITER_STREAM_ID *stream_id_desc,
                                      void *x_connection,
                                      JUPITER_OPTION_NUMBER *option_number_desc){}

void SetServiceBitmapRecords(USHORT number_of_service_bitmap_blocks,
                             USHORT service_bitmap_block_record_length){}

void PpvDecodeConfigParams(JUPITER_PPV_CONFIG *config_desc){}

void PpvDecodeServiceIdBuffer(UBYTE *service_id_buffer, DVB_EVENT_REF *event_ref){}

GCA_STATUS PpvStorePayload(const DVB_EVENT_REF *data_event_ref,
                           JUPITER_STREAM_ID *stream_id,
                           void *payload_tag,
                           ULONG payload_length,
                           UBYTE option_number)
{
  return 0;
}

void PpvRequestNextOption(const DVB_EVENT_REF *data_event_ref, JUPITER_STREAM_ID *stream_id){}

void PpvDecodeStoreRecord(  UBYTE *service_id_buffer,
                            JUPITER_STREAM_ID *stream_id_desc,
                            void *x_connection,
                            UBYTE option_number,
                            JUPITER_RECORD_HANDLE *record_handle_desc){}

void PpvDecodePurchaseFailed(  UBYTE *service_id_buffer,
                               JUPITER_STREAM_ID *stream_id_desc,
                               void *x_connection,
                               UBYTE option_number,
                               JUPITER_OPTION_PROBLEM *problem_desc,
                               JUPITER_COST_LIMIT *cost_limit_desc){}

OS_STATUS OSSemPost(OS_EVENT *pevent)
{
 return 0;
}


void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err){}


OS_EVENT *OSSemCreate(USHORT cnt){
  return NULL;
}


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
*  File Name           :  CaPpvAcc.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Jupiter PPV Account Manager
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.15  $$Author:   ramaraom  $$Date:   Jun 21 2006 11:51:58  $
*
******************************************************************************/
/*lint -e10*/

#include <string.h>
#include "type.h"
#include "_n3t008.h"
#include "n3t009.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "caerr.h"
#include "caoshndl.h"
#include "ca_core.h"
#include "catable.h"
#include "casm_ev.h"
#include "cappv.h"
#include "sub_mon.h"
#include "cappvacc.h"
#include "caprice.h"
#include "cautil.h"
#include "coredbg.h"

#define MAX_SERVICE_BITMAP_LENGTH                                    (32)       /* VERN3-T-009 : 10.5.5.6 - Service Bitmap Slot Descriptor(0x67) */

static GCA_STATUS ExcludeAndVerifySlotSubscriptionStatus(
                                                        ULONG                   base_service_id,
                                                        UBYTE                   *service_bitmap_data,
                                                        SUBSCRIPTION_STATUS     *subscription_status );

/*lint +e10*/

/******************************************************************************
 *
 *  Function Name : PpvAccountsHandleConfigParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvAccountsHandleConfigParams(JUPITER_PPV_CONFIG *config)
{
  /*Tell application about the card configuration parameters*/
  SendAppAccountConfigEvent(config->number_of_ippv_records,
                            config->number_of_sub_records,
                            config->number_of_account_slots);
}

/******************************************************************************
 *
 *  Function Name : PpvAccountsHandleCardSlotUpdate
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PpvAccountsHandleCardSlotUpdate(JUPITER_CARD_SLOT_UPDATE *card_slot_update)
{
  UBYTE slot_type;

  /*Convert supplied Jupiter slot type into NDS slot type*/
  DecodeJupiterSlotType(&slot_type, card_slot_update->slot_type);

  if(card_slot_update->slot_number != 0xFFFF)
  {
    /*Tell application about the card slot update*/
    SendAppAccountSlotUpdateEvent((TAG)((ULONG)card_slot_update->slot_number), slot_type);
  }
  else
  {
    /*Tell application about the card slot update*/
    SendAppAccountSlotUpdateEvent((TAG)0xFFFFFFFF, slot_type);
  }
}


/******************************************************************************
 *
 *  Function Name : PpvAccountsCancelPurchase
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS PpvAccountsCancelPurchase(TAG account_tag)
{
  GCA_STATUS status;
  UBYTE uni_buffer[256];
  IPPV_SLOT_DESCRIPTOR *ippv_slot;
  IPPV_RECORD_HANDLE_DESCRIPTOR ippv_record_desc;
  ULONG ca_service_id;

  ippv_slot = (IPPV_SLOT_DESCRIPTOR *)&uni_buffer[0];
  /*We need to know the ca_service_id to cancel a purchase so get this from the IPPV record*/
  if((status = CaApi_ReadCardSlot((int)account_tag, SLOT_IPPV, (unsigned char*)&uni_buffer[0])) == GCA_OK)
  {
    /*For all record types, the ca_service_id is in the same place ( bytes 2 - 5)*/
    ca_service_id = GetULongFromBigEndienDesc(&ippv_slot->ca_service_id[0]);
    CreateRecordHandleDescriptor((int)account_tag, ca_service_id, &ippv_record_desc);
    /*Call to Jupiter to cancel a purchase account*/
    status = CaApi_CancelPurchase (NULL, (unsigned char*)&ippv_record_desc);
    status = ConvertStatusJupiterToCore(status);

    /* refresh purchase options */
    if (status == GCA_OK)
    {
        PpvOptionsUpdate();
    }
  }
  else
  {
    status = GCA_UNSPECIFIED;
    CaAssert(CA_PPV_JUPITER_READ_ACCOUNT_SLOT_ERROR);
  }

  return (status);
}

/******************************************************************************
 *
 *  Function Name : PpvAccountsReadAccountSlotByTag
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS PpvAccountsReadAccountSlotByTag(UBYTE slot_type, TAG account_tag, void *account_slot_data, CA_EXTRA_ACCOUNT_SLOT_DATA_GENERAL *extra_info)
{
  GCA_STATUS status;
  UBYTE uni_buffer[256];

  switch(slot_type)
  {
    case CA_ACCOUNT_SLOT_SUBSCRIPTION:

      /*Call to Jupiter to read Card slot*/
      if((status = CaApi_ReadCardSlot((int)account_tag, SLOT_SUBSCRIPTION, &uni_buffer[0])) == GCA_OK)
      {
        /*Extract and decode the Subscription slot desc*/
        status = ExtractAndDecodeJupiterSubSlotDescParams((SUBSCRIPTION_SLOT_DESCRIPTOR*)&uni_buffer[0], account_slot_data, extra_info);
      }
      else
      {
        status = ConvertStatusJupiterToCore(status);
        CaAssert(CA_PPV_JUPITER_READ_ACCOUNT_SLOT_ERROR);
      }
      break;

    case CA_ACCOUNT_SLOT_PPV:

	  /*Call to Jupiter to read Card slot*/
      if((status = CaApi_ReadCardSlot((int)account_tag, SLOT_IPPV, &uni_buffer[0])) == GCA_OK)
      {
        /*Extract and decode the PPV slot desc*/
        status = ExtractAndDecodeJupiterPpvSlotDescParams((IPPV_SLOT_DESCRIPTOR*)&uni_buffer[0], account_slot_data, extra_info);
      }
      else
      {
        status = ConvertStatusJupiterToCore(status);
      }
      break;

    case CA_ACCOUNT_SLOT_SERIES_ACCOUNT:

      /*Call to Jupiter to read Card slot*/
      if((status = CaApi_ReadCardSlot((int)account_tag, SLOT_ACCOUNT, &uni_buffer[0])) == GCA_OK)
      {
        /*Extract and decode the Account slot (Credit Line) desc*/
        status = ExtractAndDecodeJupiterAccountSlotDescParams((ACCOUNT_SLOT_DESCRIPTOR*)&uni_buffer[0], account_slot_data, extra_info);
      }
      else
      {
        status = ConvertStatusJupiterToCore(status);
      }
      break;


    default:
      CaAssert(CA_PPV_SLOT_TYPE_ERROR);
      status = GCA_UNSPECIFIED;
      break;
  }

  return (status);
}

/******************************************************************************
 *
 *  Function Name : GetSubscriptionStatusFromSlot
 *  Description   : Reads the slot id specified as input from smart card using
 *                  verifier interface and finds the expiry date of subscription
 *                  and compares the same with current date and time
 *
 *  Parameters    : slot_id - Card slot id to be read
 *                  service_bitmap_slot_data input buffer or place holder for
 *                  bitmap slot data
 *                  Subscription_status - Out variable. After comparing
 *                    subscription expiry date and current date and time
 *                    this variable is updated to TRUE or FALSE.
 *
 *  Changes       :
 *  Returns       : GCA_STATUS
 *                  GCA_NOT_AVAILABLE if we don't get the current time itself
 *                  GCA_OK if we are able to read card successfully
 *                  Other GCA errors as per return value of ca_readCardSlot
 *
 ******************************************************************************/
GCA_STATUS GetSubscriptionStatusFromSlot(USHORT slot_id, void *service_bitmap_slot_data,
                                         SUBSCRIPTION_STATUS* subscription_status, ULONG ca_service_id)
{
    GCA_STATUS status = GCA_NOT_AVAILABLE;

    UBYTE *jupiter_date_desc = NULL;
    USHORT byte_offset_in_bitmap = 0;
    USHORT bit_offset_in_bitmap = 0;
#ifdef ENABLE_LP64_SUPPORT	
    uint32_t base_service_id = 0;
#else
    ULONG base_service_id = 0;
#endif
    UBYTE byte_retrived = 0;

    ULONG current_time_since_1970;

    if((NULL != subscription_status) && (NULL != service_bitmap_slot_data))
    {
        *subscription_status = CA_INVALID_SUBSCRIPTION;

        CASM_DBG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "GetSubscriptionStatusFromSlot()",
                  "slot_id = %d ",slot_id));

        if (CORE_GetCurrentTimeSince1970(&current_time_since_1970) != OK)
        {
            /*Error we couldnt get current time itself. Better skip here itself*/
            CASM_DBG((CORE_SEVERITY_FATAL,
                      INS_FILE_LINE,
                     "GetSubscriptionStatusFromSlot()",
                     "Error!! Unable to get time \n"));
        }
        else if((status = CaApi_ReadCardSlot((int)slot_id, SLOT_SERVICE_BITMAP_BLOCK,(unsigned char *)service_bitmap_slot_data)) == GCA_OK)
        {
            jupiter_date_desc = (UBYTE *)service_bitmap_slot_data;

            base_service_id = ((jupiter_date_desc[2] << 24)|(jupiter_date_desc[3] << 16)
                                |(jupiter_date_desc[4] << 8)|(jupiter_date_desc[5]));

            /*
                descriptor_tag 1
                descriptor_length 1
                base_service_id 4

                Skip this 6 bytes to get the expiration date and time
            */

            jupiter_date_desc+=6;

            if(ConvertJupiterDateTimeToSecondsSince1970(jupiter_date_desc) > current_time_since_1970)
            {
                *subscription_status = CA_VALID_SUBSCRIPTION;

#ifdef MONITOR_SUBSCRIPTION_STATUS
                /* check to confirm, validation is made for overall slot */
                if(INVALID_CA_SERVICE_ID == ca_service_id)
                {
                    status = ExcludeAndVerifySlotSubscriptionStatus(base_service_id, &((UBYTE *)service_bitmap_slot_data)[BITMAP_START_OFFSET], subscription_status);
                }
#endif /* MONITOR_SUBSCRIPTION_STATUS */

                /* CQ978520 */
                if((ca_service_id != INVALID_CA_SERVICE_ID) && (ca_service_id >= base_service_id))
                {
                    *subscription_status = CA_INVALID_SUBSCRIPTION;
                    byte_offset_in_bitmap = (ca_service_id - base_service_id)/ NUM_CA_SERVICE_PER_BYTE;
                    bit_offset_in_bitmap = (ca_service_id - base_service_id) % NUM_CA_SERVICE_PER_BYTE;
                    byte_retrived = ((UBYTE *)service_bitmap_slot_data)[BITMAP_START_OFFSET + byte_offset_in_bitmap];

                    if(byte_retrived & (1 << bit_offset_in_bitmap))
                    {
                       *subscription_status = CA_VALID_SUBSCRIPTION;
                    }
                 }
            }
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_FATAL,
                      INS_FILE_LINE,
                      "GetSubscriptionStatusFromSlot()",
                      "Unable to read card status = %d ",status));
            status = ConvertStatusJupiterToCore(status);
        }
    }
    else
    {
        status = GCA_INVALID_PARAMETERS;
    }

    return (status);
}

/******************************************************************************
 *
 *  Function Name : SendAppAccountSlotUpdateEvent
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void SendAppAccountSlotUpdateEvent(TAG account_tag, UBYTE account_slot_type)
{
  PL_CA_EVENT_ACCOUNT_SLOT_UPDATE app_payload;

  app_payload.account_tag = account_tag;
  app_payload.account_slot_type = account_slot_type;

  CaOsEventSendToApp(EV_CA_EVENT_ACCOUNT_SLOT_UPDATE, &app_payload, sizeof(PL_CA_EVENT_ACCOUNT_SLOT_UPDATE));

#ifdef CA_DEBUG
  CaInfo("GCA: Info: EV_CA_EVENT_ACCOUNT_SLOT_UPDATE tag = 0x%X type = 0x%X",
          account_tag,
          account_slot_type);
#endif
}

/******************************************************************************
 *
 *  Function Name : SendAppAccountConfigEvent
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void SendAppAccountConfigEvent(USHORT number_of_ippv_records, USHORT number_of_sub_records, USHORT number_of_account_slots)

{
  PL_CA_EVENT_ACCOUNT_CONFIG app_payload;

  app_payload.number_of_ippv_records = number_of_ippv_records;
  app_payload.number_of_sub_records = number_of_sub_records;
  app_payload.number_of_account_slots = number_of_account_slots;

  CaOsEventSendToApp(EV_CA_EVENT_ACCOUNT_CONFIG, &app_payload, sizeof(PL_CA_EVENT_ACCOUNT_CONFIG));

#ifdef CA_DEBUG
  CaInfo("GCA: Info: EV_CA_EVENT_ACCOUNT_CONFIG ippv = %u sub = %u acc = %u",
          number_of_ippv_records,
          number_of_sub_records,
          number_of_account_slots);
#endif

}

/******************************************************************************
 *
 *  Function Name : DecodeJupiterSlotType
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void DecodeJupiterSlotType(UBYTE *slot_type, UBYTE jup_slot_type)
{
  switch(jup_slot_type)
  {
    case SLOT_SUBSCRIPTION:
      *slot_type = CA_ACCOUNT_SLOT_SUBSCRIPTION;
      break;

    case SLOT_IPPV:
      *slot_type = CA_ACCOUNT_SLOT_PPV;
      break;

    default:
      *slot_type = CA_ACCOUNT_SLOT_PPV;
      CaAssert(CA_PPV_SLOT_TYPE_ERROR);
      break;
  }
}

/******************************************************************************
 *
 *  Function Name : CreateRecordHandleDescriptor
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void CreateRecordHandleDescriptor(USHORT slot_number, ULONG ca_service_id, IPPV_RECORD_HANDLE_DESCRIPTOR *record_handle_desc)
{
  record_handle_desc->descriptor_tag = IPPV_RECORD_HANDLE_DESCRIPTOR_TAG;
  record_handle_desc->descriptor_length = sizeof(IPPV_RECORD_HANDLE_DESCRIPTOR) -2; /*-2 for Tag and Length*/
  PutValueIntoBigEndien(&record_handle_desc->slot_number[0], sizeof(USHORT), slot_number);
  PutValueIntoBigEndien(&record_handle_desc->ca_service_id[0], sizeof(ULONG), ca_service_id);
}

/******************************************************************************
 *
 *  Function Name : ExtractAndDecodeJupiterSubSlotDescParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS ExtractAndDecodeJupiterSubSlotDescParams( SUBSCRIPTION_SLOT_DESCRIPTOR *payload_ptr,
                                                        CA_SUBSCRIPTION_ACCOUNT_SLOT_DATA *sub_slot_data,
                                                        CA_EXTRA_ACCOUNT_SLOT_DATA_GENERAL *extra_info)
{
  GCA_STATUS status = GCA_OK;

  if(payload_ptr->descriptor_tag == SUBSCRIPTION_SLOT_DESCRIPTOR_TAG)
  {
    sub_slot_data->oppv_flag = payload_ptr->oppv_flag;

    if(sub_slot_data->oppv_flag != CA_OPPV_PURCHASED)
    {
      sub_slot_data->oppv_flag = CA_SUBSCRIPTION_PURCHASED;
    }

    sub_slot_data->extra_authorisation = 0;

    if((payload_ptr->analog_taping) != 0)
    {
      sub_slot_data->extra_authorisation |= CA_EXTRA_AUTH_ANALOG_TAPING_MASK;
    }

    if((payload_ptr->digital_taping) != 0)
    {
      sub_slot_data->extra_authorisation |= CA_EXTRA_AUTH_DIGITAL_TAPING_MASK;
    }

    sub_slot_data->expiration_date = ConvertJupiterDateTimeToSecondsSince1970(&payload_ptr->expiration_date[0]);

    if(extra_info != NULL)
    {
      extra_info->ca_service_id = GetULongFromBigEndienDesc(&payload_ptr->ca_service_id[0]);
    }
  }
  else
  {
    CaAssert(CA_PPV_INVALID_DESCRIPTOR_TAG);
    status = GCA_UNSPECIFIED;
  }

  return (status);
}

/******************************************************************************
 *
 *  Function Name : ExtractAndDecodeJupiterPpvSlotDescParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS ExtractAndDecodeJupiterPpvSlotDescParams( IPPV_SLOT_DESCRIPTOR *payload_ptr,
                                                            CA_IPPV_ACCOUNT_SLOT_DATA *ppv_slot_data,
                                                            CA_EXTRA_ACCOUNT_SLOT_DATA_GENERAL *extra_info)
{
  GCA_STATUS status = GCA_OK;

  if(payload_ptr->descriptor_tag == IPPV_SLOT_DESCRIPTOR_TAG)
  {
    ppv_slot_data->viewed = payload_ptr->viewed;

    ppv_slot_data->cancelled = payload_ptr->cancelled;

    ppv_slot_data->reported = payload_ptr->reported;

    ppv_slot_data->extra_authorisation = 0;

    if((payload_ptr->analog_taping) != 0)
    {
      ppv_slot_data->extra_authorisation |= CA_EXTRA_AUTH_ANALOG_TAPING_MASK;
    }

    if((payload_ptr->digital_taping) != 0)
    {
      ppv_slot_data->extra_authorisation |= CA_EXTRA_AUTH_DIGITAL_TAPING_MASK;
    }

    ppv_slot_data->expiration_date = ConvertJupiterDateTimeToSecondsSince1970(&payload_ptr->expiration_date[0]);

    /*If extra info required*/
    if(extra_info != NULL)
    {
      extra_info->purchase_method = payload_ptr->payment_method;
      extra_info->purchase_date = ConvertJupiterDateTimeToSecondsSince1970(&payload_ptr->purchase_date[0]);
      extra_info->cancellation_date = ConvertJupiterDateTimeToSecondsSince1970(&payload_ptr->cancellation_date[0]);
      extra_info->ca_service_id = GetULongFromBigEndienDesc(&payload_ptr->ca_service_id[0]);
      extra_info->series_slot_id = GetUShortFromBigEndienDesc(&payload_ptr->account_slot_id[0]);
    }
  }
  else
  {
    CaAssert(CA_PPV_INVALID_DESCRIPTOR_TAG);
    status = GCA_UNSPECIFIED;
  }

  return (status);
}

/******************************************************************************
 *
 *  Function Name : ExtractAndDecodeJupiterAccountSlotDescParams
 *  Description   :
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static GCA_STATUS ExtractAndDecodeJupiterAccountSlotDescParams( ACCOUNT_SLOT_DESCRIPTOR *payload_ptr,
																CA_SERIES_ACCOUNT_SLOT_DATA *acc_slot_data,
																CA_EXTRA_ACCOUNT_SLOT_DATA_GENERAL *extra_info)
{
  GCA_STATUS status = GCA_OK;

  if(payload_ptr->descriptor_tag == ACCOUNT_SLOT_DESCRIPTOR_TAG)
  {
    acc_slot_data->account_limit = GetULongFromBigEndienDesc(&payload_ptr->account_limit[0]);

    acc_slot_data->account_balance = GetULongFromBigEndienDesc(&payload_ptr->account_balance[0]);

    acc_slot_data->bonus_points_balance = GetULongFromBigEndienDesc(&payload_ptr->bonus_points_balance[0]);

    acc_slot_data->currency_id = GetUShortFromBigEndienDesc(&payload_ptr->currency_id[0]);

    acc_slot_data->decimal_point_place = GetUShortFromBigEndienDesc(&payload_ptr->decimal_point_place[0]);
  }
  else
  {
    CaAssert(CA_PPV_INVALID_DESCRIPTOR_TAG);
    status = GCA_UNSPECIFIED;
  }

  return (status);
}

#ifdef MONITOR_SUBSCRIPTION_STATUS
static GCA_STATUS ExcludeAndVerifySlotSubscriptionStatus(
                                                        ULONG                   base_service_id,
                                                        UBYTE                   *service_bitmap_data,
                                                        SUBSCRIPTION_STATUS     *subscription_status )
{
    GCA_STATUS  status                      = GCA_OK;
    USHORT      *service_ids                = NULL;
    UBYTE       no_of_service_ids           = 0;
    BOOLEAN     is_exclude_service_present  = FALSE;
    UBYTE       bitmap_data[MAX_SERVICE_BITMAP_LENGTH+1]; //Added +1 for array boundary safe access
    USHORT      byte_index;
    USHORT      byte_offset_in_bitmap;
    USHORT      bit_offset_in_bitmap;

    if((NULL != service_bitmap_data) && (NULL != subscription_status))
    {
        /* 1. Get the list of exclude CA services from the client.h */
        if (OK == CLIENT_GetSubscriptionMonitoringExcludeCaServiceIdList (&service_ids, &no_of_service_ids))
        {
            if(no_of_service_ids > 0)
            {
                /* Copy the bitmap data to the local buffer since dont want to disturb the read card data*/
                memcpy(bitmap_data, service_bitmap_data, MAX_SERVICE_BITMAP_LENGTH);

                for(byte_index=0; byte_index < no_of_service_ids; ++byte_index)
                {
                    /* 2. Check whether the service is within this slot */
                    if((service_ids[byte_index] >= base_service_id) &&
                        (service_ids[byte_index] < (base_service_id + (MAX_SERVICE_BITMAP_LENGTH * NUM_CA_SERVICE_PER_BYTE))))
                    {
                        /* 3. Find the byte and bit offset of the excluding the ca_service_id */
                        byte_offset_in_bitmap = (service_ids[byte_index] - base_service_id)/ NUM_CA_SERVICE_PER_BYTE;
                        bit_offset_in_bitmap = (service_ids[byte_index] - base_service_id) % NUM_CA_SERVICE_PER_BYTE;

                        /* 4. Reset the bit in the local buffer, so that excluding check could be made easy */
                        bitmap_data[byte_offset_in_bitmap] &= (~(1 << bit_offset_in_bitmap));
                        is_exclude_service_present = TRUE;
                    }
                }
            }

            if(TRUE == is_exclude_service_present)
            {
                *subscription_status = CA_INVALID_SUBSCRIPTION;

                /* 5. Check althrough the buffer for any bit set, to confirm subscription is there */
                for(byte_index = 0; byte_index < MAX_SERVICE_BITMAP_LENGTH; ++byte_index)
                {
                    if( 0 != bitmap_data[byte_index])
                    {
                        *subscription_status = CA_VALID_SUBSCRIPTION;
                        break;
                    }
                }
            }
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_FATAL,
                      INS_FILE_LINE,
                      "ExcludeAndVerifySlotSubscriptionStatus()",
                      "Unable to Get Subscription Monitoring Exclude CA Service ID List status = %d ",status));
        }
    }
    else
    {
        status = GCA_INVALID_PARAMETERS;
        CASM_DBG((CORE_SEVERITY_FATAL,
                  INS_FILE_LINE,
                  "ExcludeAndVerifySlotSubscriptionStatus()",
                  "Invalid parameters status = %d ",status));
    }

    return (status);
}
#endif /* MONITOR_SUBSCRIPTION_STATUS */


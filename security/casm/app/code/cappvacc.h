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
*  Description         :  Jupiter PPV Account Manager header
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.5  $$Author:   ramaraom  $$Date:   Jun 21 2006 11:46:24  $
*
******************************************************************************/

#ifndef CA_PPV_ACC_H
#define CA_PPV_ACC_H

/**************
 *   defines  *
 **************/

#define SUB_SLOT_DESCRIPTOR_LENGTH        (21)
#define IPPV_SLOT_DESCRIPTOR_LENGTH       (65)
#define ACCOUNT_SLOT_DESCRIPTOR_LENGTH    (20)

/* added few defines for service bitmap block CA_SERVICE authorization */
#define BITMAP_START_OFFSET               (20)
#define NUM_CA_SERVICE_PER_BYTE           ((ULONG)8)


/**************
 * prototypes *
 **************/

static void CreateRecordHandleDescriptor(USHORT slot_number, ULONG ca_service_id, IPPV_RECORD_HANDLE_DESCRIPTOR *record_handle_desc);
static void SendAppAccountSlotUpdateEvent(TAG account_tag, UBYTE account_slot_type);
static void SendAppAccountConfigEvent(USHORT number_of_ippv_records, USHORT number_of_sub_records, USHORT number_of_account_slots);
static void DecodeJupiterSlotType(UBYTE *slot_type, UBYTE jup_slot_type);


static GCA_STATUS ExtractAndDecodeJupiterSubSlotDescParams( SUBSCRIPTION_SLOT_DESCRIPTOR *payload_ptr,
                                                        CA_SUBSCRIPTION_ACCOUNT_SLOT_DATA *sub_slot_data,
                                                        CA_EXTRA_ACCOUNT_SLOT_DATA_GENERAL *extra_info);

static GCA_STATUS ExtractAndDecodeJupiterPpvSlotDescParams( IPPV_SLOT_DESCRIPTOR *payload_ptr,
                                                        CA_IPPV_ACCOUNT_SLOT_DATA *ppv_slot_data,
                                                        CA_EXTRA_ACCOUNT_SLOT_DATA_GENERAL *extra_info);

static GCA_STATUS ExtractAndDecodeJupiterAccountSlotDescParams( ACCOUNT_SLOT_DESCRIPTOR *payload_ptr,
                                    						CA_SERIES_ACCOUNT_SLOT_DATA *acc_slot_data,
                                    						CA_EXTRA_ACCOUNT_SLOT_DATA_GENERAL *extra_info);

/* CQ978520 */
extern GCA_STATUS GetSubscriptionStatusFromSlot(USHORT slot_id, void *service_bitmap_slot_data,
                                                SUBSCRIPTION_STATUS* subscription_status, ULONG ca_service_id);

#endif /*CA_PPV_ACC_H*/


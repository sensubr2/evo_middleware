/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without	whose
*  prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE X
*  Task/Module Name    :  CA Interface
*  File Name           :  CA_api_stbs.c
*  Author              :  K.Markarian
*  Originated          :  31 July, 2001
*
*  Description         :  CA - API functions stubs
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:01:58  $
*
******************************************************************************/


#include "type.h"
#include "apitype.h"

#include "apicagen.h"
#include "apicaprv.h"

/*******************************************************************************
 *
 *  Function Name : APICaEventEnquiry
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEventEnquiry(DVB_EVENT_REF *event_ref)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEventGetFirstPurchaseOption
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEventGetFirstPurchaseOption(DVB_EVENT_REF *event_ref, TAG *option_tag, CA_DATA *price, ULONG *problem, void *extra_info)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEventGetNextPurchaseOption
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEventGetNextPurchaseOption(DVB_EVENT_REF *event_ref, TAG *option_tag, CA_DATA *price, ULONG *problem, void *extra_info)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEventPurchase
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEventPurchase(DVB_EVENT_REF *event_ref, TAG option_tag, ULONG *problem, void *extra_info)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEventCancelPurchase
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEventCancelPurchase(DVB_EVENT_REF *event_ref)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEventReadFirstAccountSlot
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEventReadFirstAccountSlot(UBYTE account_slot_type, TAG *account_tag, void *account_slot_data, void *extra_info)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEventReadNextAccountSlot
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEventReadNextAccountSlot(UBYTE account_slot_type, TAG *account_tag, void *account_slot_data, void *extra_info)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEventReadAccountSlotByTag
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEventReadAccountSlotByTag(UBYTE account_slot_type, TAG account_tag, void *account_slot_data, void *extra_info)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserGetNumberSupported
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserGetNumberSupported(UBYTE *number_users)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserLogOn
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserLogOn(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserLogOff
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserLogOff(void)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserSetPassword
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserSetPassword(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserVerifyPassword
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserVerifyPassword(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserEnableRestrictions
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserEnableRestrictions(void)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserDisableRestrictions
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserDisableRestrictions(void)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserRequestRestrictionsStatus
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserRequestRestrictionsStatus(UBYTE *restriction_status)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserSetParentalRating
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserSetParentalRating(UBYTE user_id, UBYTE param_value)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserGetParentalRating
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserGetParentalRating(UBYTE user_id, UBYTE *param_value)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserGetPriceDisplayFormat
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserGetPriceDisplayFormat(CA_PRICE_DISPLAY *price_display)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserSetCumulativeSpendingLimit
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserSetCumulativeSpendingLimit(UBYTE user_id, CA_PRICE *cumulative)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserGetCumulativeSpendingLimit
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserGetCumulativeSpendingLimit(UBYTE user_id, CA_DATA *cumulative)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaMessageGetText
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaMessageGetText(ULONG msg_handle, CA_DATA *msg_data)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaMessageCancel
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaMessageCancel(ULONG msg_handle)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaCardDataRead
 *  Description   : 
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaCardDataRead(UBYTE card_type, UBYTE data_type, USHORT data_index, UBYTE *buffer, USHORT buffer_size, USHORT timeout)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaCardDataWrite
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaCardDataWrite(UBYTE card_type, UBYTE data_type, USHORT data_index, UBYTE *data_ptr, USHORT data_size)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaRegionGetProperties
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaRegionGetProperties(UBYTE *num_of_region_blocks, UBYTE *individual_block_lengths)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaRegionBlockRead
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaRegionBlockRead(UBYTE region_block, UBYTE *region_data)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaLanguaugeSetCurrent
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaLanguaugeSetCurrent(ISO639 *ca_ird_language)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaLanguaugeGetCurrent
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaLanguaugeGetCurrent(ISO639 *ca_ird_language)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaCustomerIdSet
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaCustomerIdSet(USHORT customer_id)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserSetIndividualSpendingLimit
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserSetIndividualSpendingLimit(UBYTE user_id, CA_PRICE *individual)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaUserGetIndividualSpendingLimit
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaUserGetIndividualSpendingLimit(UBYTE user_id, CA_DATA *individual)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaDiagnosticGetData
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaDiagnosticGetData(UBYTE *diag_data, USHORT *card_sw_version)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEmailLockDB
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEmailLockDB(void)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEmailUnlockDB
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEmailUnlockDB(void)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEmailGetNumMsgs
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEmailGetNumMsgs(UBYTE *num_unread_email, UBYTE *total_num_email)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEmailGetProperties
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEmailGetProperties(USHORT message_index, CA_EMAIL_RECORD *email_record)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEmailGetText
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEmailGetText(USHORT email_id, ULONG text_offset, ULONG text_length, UBYTE *email_text)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEmailDelete
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEmailDelete(USHORT email_id)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaEmailMarkAsRead
 *  Description   : 
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaEmailMarkAsRead(USHORT email_id)
{
	return OK;
}
/*******************************************************************************
 *
 *  Function Name : APICaChainCard
 *  Description   : 
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS APICaChainCard(void)
{
	return OK;
}

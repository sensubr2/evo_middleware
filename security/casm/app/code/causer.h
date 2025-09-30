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
*  File Name           :  CaUser.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  User H for NDS Jupiter N3T009 based CA Module
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.4  $$Author:   HOWROYDN  $$Date:   Mar 13 2002 12:39:08  $
*
******************************************************************************/

#ifndef CAUSER_H
#define CAUSER_H

/**************
*   Defines   *  
**************/

#define MAX_4_DIGIT_PIN                     (4)

/**************
* Prototypes  *  
**************/

void CaInitUser(void* dummy);
void CaUserHandleStandbyStateEntered(void);
void CaUserNewCardStatus(UBYTE card_status);
void CaUserHandleParameterUpdate(ULONG payload_length, UBYTE *payload_ptr);
GCA_STATUS CaUserGetNumberSupported(UBYTE *number_users);
GCA_STATUS CaUserLogOn(UBYTE user_id, UBYTE *password, UBYTE password_length);
GCA_STATUS CaUserLogOff(void);
GCA_STATUS CaUserSetPassword(UBYTE user_id, UBYTE *password, UBYTE password_length);
GCA_STATUS CaUserSetPasswordWithMasterPin( UBYTE user_id, UBYTE *new_password, UBYTE new_password_length,
                                                        UBYTE *magic_pin, UBYTE magic_pin_len);
GCA_STATUS CaUserVerifyPassword(UBYTE user_id, UBYTE *password, UBYTE password_length);
GCA_STATUS CaUserEnableRestrictions(void);
GCA_STATUS CaUserDisableRestrictions(void);
GCA_STATUS CaUserRequestRestrictionsStatus(UBYTE *restriction_status);
GCA_STATUS CaUserSetParentalRating(UBYTE user_id, UBYTE param_value);
GCA_STATUS CaUserGetParentalRating(UBYTE user_id, UBYTE *param_value);
GCA_STATUS CaUserGetPriceDisplayFormat(CA_PRICE_DISPLAY *price_display);
GCA_STATUS CaUserSetCumulativeSpendingLimit(UBYTE user_id, CA_PRICE *cumulative,
                                                          UBYTE *user_pin, UBYTE  pin_len);
GCA_STATUS CaUserGetCumulativeSpendingLimit(UBYTE user_id, CA_DATA *cumulative,
                                                          UBYTE *user_pin, UBYTE pin_len);
GCA_STATUS CaUserSetIndividualSpendingLimit(UBYTE user_id, CA_PRICE *individual);
GCA_STATUS CaUserGetIndividualSpendingLimit(UBYTE user_id, CA_DATA *individual);
GCA_STATUS CaSetSafetyPreferences( USHORT flag, UBYTE num_pins, USHORT freeze_time);
GCA_STATUS CaGetNumPinTriesLeft(UBYTE *num_wrong_attempts_left);
GCA_STATUS CaCalculateHash(UBYTE *data, ULONG data_len, UBYTE *result, HASH_ALGORITHM_TYPE algorithm_type);
void CreateUserPinDesc(UBYTE *user_pin, USER_PIN_DESCRIPTOR *user_desc);

#endif /*CAUSER_H*/







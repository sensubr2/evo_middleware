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
*  File Name           :  CaUser.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  User functionality for NDS Jupiter N3T009 based CA Module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*    08.01.96 - v1.0        Initial version.
*
*  $Revision:   1.18  $$Author:   EDWARDSL  $$Date:   Nov 07 2003 17:00:12  $
*
******************************************************************************/

/*Note 1
In the single user case, a call to APICaUserVerfifyPassword() must have been
called before the following functions can be called:

-APICaUserSetPassword();
-APICaUserDisableRestrictions();
-APICaUserSetParentalRating();
-APICaUserSetCumulativeSpendingLimit();
-APICaUserSetIndividualSpendingLimit();
*/

/*Note 2
Throughout this file the following terms can be considered interchangeable in
the conversion from N3T009 to ICRSNH02.

N3T009        |    ICRSNH02
--------------------------------
PIN           |    password
master user   |    super user
default user  |    no logged user
*/

/* General include */
#include <string.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "_n3t008.h"
#include "n3t009.h"
#include "dverkcm.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

/* Intramodule includes */
#include "ca_core.h"
#include "can3app.h"
#include "causer.h"
#include "caerr.h"
#include "caoshndl.h"
#include "caprice.h"
#include "cautil.h"
#include "caemail.h"
#include "caprvtab.h"
#include "catable.h"
#include "casm_ev.h"
#include "cappv.h"


#define CA_MAX_SPENDING_LIMIT            (0xFFFFFFFF)
#define CA_SPENDING_LIMIT_THRESHOLD      (0xFFFF)

static UBYTE f_number_of_users_supported = 0;
static UBYTE f_present_user_id = CA_NO_LOGGED_USER_ID;
static USER_PIN_DESCRIPTOR f_super_user_pin_desc;
static BOOLEAN f_init_user = FALSE;

static void ExtractParameterUpdateParams(UBYTE *payload_ptr, unsigned int bytes_processed);

/*******************************************************************************
 *
 *  Function Name : CaInitUser
 *  Description   : Initialise the CA User Functionality
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
/*void CaInitUser(void)*/ /*TEMP TEMP TBD*/
void CaInitUser(void *dummy)
{
  int num_users;
  int num_limits;
  int limit_props_size;
  USER_PIN_DESCRIPTOR dummy_user_desc;
  UBYTE dummy_user_pin[MAX_4_DIGIT_PIN] = {0,0,0,0};

  dummy = dummy; /*to avoid Lint warning 715*/
  f_number_of_users_supported = 0;

  CreateUserPinDesc(&dummy_user_pin[0], &dummy_user_desc);

  /*Lock this card*/
  /*Note: We shall only ever temporarily unlock the card!*/
  if(CaApi_SetLockMode((unsigned char*)&dummy_user_desc, 1) != OK) /*1 to lock*/
  {
    CaAssert(CA_USER_JUPITER_LOCK_CARD_ERROR);
  }

  /*Determine the number of users supported by the Jupitur verifier*/
  if(CaApi_GetUserLimitConfig(&num_users, &num_limits, &limit_props_size) == OK)
  {
    f_number_of_users_supported = (UBYTE)num_users;

    /*If only one user supported by Jupiter*/
    if(num_users == 1)
    {
      /*Jupiter's master_user does not permit the enabling of restrictions but the
        Generic CA Interface does support the enabling of restrictions for the super_user.
        According to N3-T009, to resolve we have to place Jupiter into default mode but
        use the master user PIN whenever the PIN is required.*/

      if(CaApi_SetCurrentUser(CA_NO_LOGGED_USER_ID, (unsigned char*)&dummy_user_desc) == GCA_OK)
      {
        f_present_user_id = CA_NO_LOGGED_USER_ID;
      }
      else
      {
        CaAssert(CA_USER_JUPITER_SET_CURRENT_USER_ERROR);
      }
    }
  }
  else /*Problem - Cannot ascertain user support*/
  {
    CaAssert(CA_USER_JUPITER_GET_LIMIT_VALUE_ERROR);
  }
}


/*******************************************************************************
 *
 *  Function Name : CaUserNewCardStatus
 *  Description   : New card status entered
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaUserNewCardStatus(UBYTE card_status)
{
  /*If the card has been removed, we should prepare to initialse any new card inserted*/
  if(card_status == CA_CARD_REMOVED)
  {
    f_init_user = FALSE;
  }
}


/*******************************************************************************
 *
 *  Function Name : CaUserHandleStandbyStateEntered
 *  Description   : If the STB enters the standby state then the verifier's
 *                  temp unlock is lifted
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaUserHandleStandbyStateEntered(void)
{
}


/*******************************************************************************
 *
 *  Function Name : CaUserGetNumberSupported
 *  Description   : Returns the number of users supported by the CA Module
 *
 *  Parameters    : *number_users
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS CaUserGetNumberSupported(UBYTE *number_users)
{
  GCA_STATUS status;

  if(f_number_of_users_supported != 0)
  {
    *number_users = f_number_of_users_supported;
    status = GCA_OK;
  }
  else
  {
    status = GCA_ACTION_FAILED;
    CaAssert(CA_USER_SUPPORTED_NON_ERROR);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaUserLogOn
 *  Description   : Logs a user on in a multi user supporting CA Module
 *
 *  Parameters    : user_id
 *                  password
 *                  password_length
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS CaUserLogOn(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
  GCA_STATUS status;
  USER_PIN_DESCRIPTOR pin_desc;

  /*May only log on if more than one user supported by CA Module*/
  if(f_number_of_users_supported > 1)
  {
    /*********************** Multi User ****************************************/

    /*Jupiter only supports length of 4*/
    if(password_length == MAX_4_DIGIT_PIN)
    {
      CreateUserPinDesc(password, &pin_desc);

      /*Set the current user with Jupiter*/
      status = CaApi_SetCurrentUser(user_id, (unsigned char*)&pin_desc);

      if(status == GCA_OK)
      {
        /*Keep a copy of the presently logged on ID*/
        f_present_user_id = user_id;

        /*Keep a copy of super user PIN for future use if this is super user*/
        if(user_id == CA_SUPER_USER_ID)
        {
          CreateUserPinDesc(password, &f_super_user_pin_desc);
        }
      }
      else
      {
        CaAssert(CA_USER_JUPITER_SET_CURRENT_USER_ERROR);
        status = ConvertStatusJupiterToCore(status);
      }
    }
    else
    {
      status = GCA_INVALID_PASSWORD;
      CaAssert(CA_USER_INVALID_PASSWORD_LENGTH_ERROR);
    }
  }
  else
  {
    if(user_id == CA_SUPER_USER_ID)
    {
      /*Super User is already logged on but verify password anyway*/
      status = CaUserVerifyPassword(user_id, password, password_length);
    }
    else
    {
      status = GCA_NOT_SUPPORTED;
      CaAssert(CA_USER_LOG_ON_INVALID_ERROR);
    }
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaUserLogOff
 *  Description   : Logs a user off in a multi user supporting CA Module
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS CaUserLogOff(void)
{
  GCA_STATUS status;
  USER_PIN_DESCRIPTOR dummy_user_desc;
  UBYTE dummy_user_pin[MAX_4_DIGIT_PIN] = {0,0,0,0};

  if(f_number_of_users_supported > 1)
  {
    /*********************** Multi User ****************************************/

    /*Enter Jupiters default mode*/
    /*Note; If user_id = 0xff (CA_NO_LOGGED_USER_ID) then PIN not checked*/
    CreateUserPinDesc(&dummy_user_pin[0], &dummy_user_desc);

    status = CaApi_SetCurrentUser(CA_NO_LOGGED_USER_ID, (unsigned char*)&dummy_user_desc);

    if(status == GCA_OK)
    {
      /*Make note that no user now logged on*/
      f_present_user_id = CA_NO_LOGGED_USER_ID;
    }
    else
    {
      CaAssert(CA_USER_JUPITER_SET_CURRENT_USER_ERROR);
      status = ConvertStatusJupiterToCore(status);
    }
  }
  else
  {
    status = GCA_NOT_SUPPORTED;
    CaAssert(CA_USER_LOG_OFF_INVALID_ERROR);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaUserSetPassword
 *  Description   : Set a users new password
 *                  NOTE: May only be called by the "Super User"
 *
 *  Parameters    : user_id
 *                  password
 *                  password_length
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS CaUserSetPassword( UBYTE user_id, UBYTE *new_password, UBYTE new_password_length)
{
  GCA_STATUS status;
  USER_PIN_DESCRIPTOR new_pin_desc;
  /*CQ:863468*/
  USER_PIN_DESCRIPTOR null_pin_desc = {0xFF, 0xFF, {0xFF, 0xFF, 0xFF, 0xFF}};

  /*Jupiter only supports length of 4*/
  if(new_password_length == MAX_4_DIGIT_PIN)
  {
    /*Set up desc for new PIN*/
    CreateUserPinDesc(new_password, &new_pin_desc);

    if(f_number_of_users_supported == 1)
    {
      /*********************** One User *****************************************/

      /*Set a new PIN with Jupiter*/
      /*Note; Must make old_pin parameter 0xFFFFFFFF if overriding using super_user PIN*/
      if((status = CaApi_SetUserPin(user_id,
                                    (unsigned char *)&null_pin_desc,
                                    (unsigned char*)&f_super_user_pin_desc,
                                    (unsigned char*)&new_pin_desc)) ==GCA_OK)
      {
        /*Update our Super User PIN record*/
        CreateUserPinDesc(new_password, &f_super_user_pin_desc);
      }
      status = ConvertStatusJupiterToCore(status);
    }
    else
    {
      /*********************** Multi User ****************************************/

      /*Only Super User permitted to change passwords*/
      if(f_present_user_id == CA_SUPER_USER_ID)
      {
        /*Set a new PIN with Jupiter*/
        /*Note; Must make old_pin parameter 0xFFFFFFFF if overriding using super_user PIN*/
        if((status = CaApi_SetUserPin(user_id,
                                      (unsigned char *)&null_pin_desc,
                                      (unsigned char*)&f_super_user_pin_desc,
                                      (unsigned char*)&new_pin_desc)) ==GCA_OK)
        {
          /*If we successfully set the PIN for the Super User (presently logged)*/
          if(user_id == CA_SUPER_USER_ID)
          {
            /*Update our present user PIN record*/
            CreateUserPinDesc(new_password, &f_super_user_pin_desc);
          }
        }
        else
        {
          CaAssert(CA_USER_JUPITER_SET_PIN_ERROR);
          status = ConvertStatusJupiterToCore(status);
        }
      }
      else
      {
        status = GCA_INVALID_USER;
        CaAssert(CA_USER_INVALID_USER_ERROR);
      }
    }
  }
  else
  {
    CaAssert(CA_USER_INVALID_PASSWORD_LENGTH_ERROR);
    status = GCA_INVALID_PASSWORD;
  }

  return (status);
}
/*******************************************************************************
 *
 *  Function Name : CaUserSetPasswordWithMasterPin
 *  Description   : Set a users new password
 *                  NOTE: May only be called only when old password need not be validated
 *                  This only handles code for one user environment,unlike CaUserSetPassword which supports multi-user!!
 *
 *  Parameters    : user_id
 *                  password
 *                  password_length
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS CaUserSetPasswordWithMasterPin( UBYTE user_id, UBYTE *new_password, UBYTE new_password_length,
                                                        UBYTE *magic_pin, UBYTE magic_pin_len)
{
  GCA_STATUS status;
  USER_PIN_DESCRIPTOR new_pin_desc;
  USER_PIN_DESCRIPTOR magic_pin_desc;
  /*CQ:863468*/
  USER_PIN_DESCRIPTOR null_pin_desc = {0xFF, 0xFF, {0xFF, 0xFF, 0xFF, 0xFF}};

  if(new_password_length == MAX_4_DIGIT_PIN)  /*Jupiter only supports length of 4*/
  {
    /*Set up desc for new PIN*/
    CreateUserPinDesc(new_password, &new_pin_desc);
    CreateUserPinDesc(magic_pin, &magic_pin_desc);

    if(f_number_of_users_supported == 1)
    {
      /*********************** One User *****************************************/
      /*Set a new PIN with Jupiter*/
      /*Note; Must make old_pin parameter 0xFFFFFFFF if overriding using master pin*/
      if((status = CaApi_SetUserPin(user_id,
                                    (unsigned char *)&null_pin_desc,
                                    (unsigned char*)&magic_pin_desc,
                                    (unsigned char*)&new_pin_desc)) ==GCA_OK)
      {
        /*Validate with new pin to reset max retries as it might have decreased
        by 1 due to validation done before calling this updation*/
        if((status = CaApi_SetUserPin(user_id,
                                    (unsigned char *)&new_pin_desc,
                                    (unsigned char*)&null_pin_desc,
                                    (unsigned char*)&new_pin_desc)) !=GCA_OK)
        {
            status = ConvertStatusJupiterToCore(status);
        }
      }
      else
      {
        status = ConvertStatusJupiterToCore(status);
      }
    }
  }
  else
  {
    CaAssert(CA_USER_INVALID_PASSWORD_LENGTH_ERROR);
    status = GCA_INVALID_PASSWORD;
  }
  return (status);
}


/*******************************************************************************
 *
 *  Function Name : CaUserVerifyPassword
 *  Description   : Verifies a users password
 *
 *  Parameters    : user_id
 *                  password
 *                  password_length
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS CaUserVerifyPassword(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
  GCA_STATUS status;
  USER_PIN_DESCRIPTOR pin_desc;
  USER_PIN_DESCRIPTOR dummy_master_pin_desc;
  UBYTE dummy_master_pin[MAX_4_DIGIT_PIN] = {0xFF,0xFF,0xFF,0xFF};

  /*Jupiter only supports length of 4*/
  if(password_length == MAX_4_DIGIT_PIN)
  {
    /*Set up desc for PIN to check*/
    CreateUserPinDesc(password, &pin_desc);

    /*Set up dummy desc for master PIN*/
    CreateUserPinDesc(dummy_master_pin, &dummy_master_pin_desc);

    /*No call available in Jupiter to verfify password so we shall try to set users
      password to that passed in, if successful we can assume that password was correct*/

    /*Jupiter call to set new user pin*/
    status = CaApi_SetUserPin(user_id,
                              (unsigned char*)&pin_desc,
                              (unsigned char*)&dummy_master_pin_desc,
                              (unsigned char*)&pin_desc);

    if(status == GCA_OK)
    {
      /*If we successfully set the PIN for the Super User*/
      if(f_number_of_users_supported == 1)
      {
        /*********************** One User *****************************************/

        /*Update our super user PIN record*/
        CreateUserPinDesc(password, &f_super_user_pin_desc);
      }
      else
      {
        /*********************** Multi User ****************************************/

        if(user_id == CA_SUPER_USER_ID)
        {
          /*Update our super user PIN record*/
          CreateUserPinDesc(password, &f_super_user_pin_desc);
        }
      }
    }
    else
    {
      CaAssert(CA_USER_JUPITER_SET_PIN_ERROR);
      status = ConvertStatusJupiterToCore(status);
    }
  }
  else
  {
    CaAssert(CA_USER_INVALID_PASSWORD_LENGTH_ERROR);
    status = GCA_INVALID_PASSWORD;
  }
  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaUserEnableRestrictions
 *  Description   : Enable restrictions for the super user
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaUserEnableRestrictions(void)
{
  GCA_STATUS status = GCA_INVALID_USER;
  USER_PIN_DESCRIPTOR dummy_user_desc;
  UBYTE dummy_user_pin[MAX_4_DIGIT_PIN] = {0,0,0,0};

  /*Set up dummy desc for master PIN*/
  CreateUserPinDesc(dummy_user_pin, &dummy_user_desc);

  if(f_number_of_users_supported == 1)
  {
    /*********************** One User *****************************************/

    /*Enable restrictions for the super user with Jupiter*/
    /*0x00 is to Lock*/
    status = CaApi_SetTemporaryUnlock((unsigned char*)&dummy_user_desc, 0x00);
  }
  else
  {
    /*********************** Multi User ****************************************/

    if(f_present_user_id == CA_SUPER_USER_ID)
    {
      /*Enable restrictions for the super user with Jupiter*/
      /*0x00 is to Lock*/
      status = CaApi_SetTemporaryUnlock((unsigned char*)&dummy_user_desc, 0x00);
    }
  }

  if(status != GCA_OK)
  {
    status = ConvertStatusJupiterToCore(status);
    CaAssert(CA_USER_JUPITER_ENABLE_RESTRICTION_ERROR);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaUserDisableRestrictions
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaUserDisableRestrictions(void)
{
  GCA_STATUS status = GCA_UNSPECIFIED;

  if(f_number_of_users_supported == 1)
  {
    /*********************** One User *****************************************/

    /*Disable restrictions for the super user with Jupiter*/
    /*0x01 is to UnLock*/
    status = CaApi_SetTemporaryUnlock((unsigned char*)&f_super_user_pin_desc, 0x01);
  }
  else
  {
    /*********************** Multi User ****************************************/

    if(f_present_user_id == CA_SUPER_USER_ID)
    {
      /*Disable restrictions for the super user with Jupiter*/
      /*0x01 is to UnLock*/
      status = CaApi_SetTemporaryUnlock((unsigned char*)&f_super_user_pin_desc, 0x01);
    }
  }

  if(status != GCA_OK)
  {
    CaAssert(CA_USER_JUPITER_DISABLE_RESTRICTION_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaUserDisableRestrictionWithMasterPin
 *  Description   :sends MaterPIN to verifier to unlock
 *                 ParentalLock while purchasing future event
 *
 *  Parameters    :N/A
 *  Changes       :
 *  Returns       :status
 *
 ******************************************************************************/
GCA_STATUS CaUserDisableRestrictionWithMasterPin(void)
{
  USER_PIN_DESCRIPTOR f_dummy_user_pin_desc ;
  static UBYTE password[MAX_4_DIGIT_PIN] = {0xFE,0xFE,0xFE,0xFE};
  GCA_STATUS status = GCA_UNSPECIFIED;

  CreateUserPinDesc(password, &f_dummy_user_pin_desc);

  if(f_number_of_users_supported == 1)
  {
    /*********************** One User *****************************************/

    /*Disable restrictions for the super user with Jupiter*/
    /*0x01 is to UnLock*/
    status = CaApi_SetTemporaryUnlock((unsigned char*)&f_dummy_user_pin_desc, 0x01);
  }
  else
  {
    /*********************** Multi User ****************************************/

    if(f_present_user_id == CA_SUPER_USER_ID)
    {
      /*Disable restrictions for the super user with Jupiter*/
      /*0x01 is to UnLock*/
      status = CaApi_SetTemporaryUnlock((unsigned char*)&f_dummy_user_pin_desc, 0x01);
    }
  }

  if(status != GCA_OK)
  {
    CaAssert(CA_USER_JUPITER_DISABLE_RESTRICTION_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaUserRequestRestrictionsStatus
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaUserRequestRestrictionsStatus(UBYTE *restriction_status)
{
    GCA_STATUS status = GCA_UNSPECIFIED;
    UBYTE lock_mode, pin_status;

    if ((status = CaApi_GetLockStatus(&lock_mode, &pin_status)) == GCA_OK)
    {
        *restriction_status = lock_mode & 0x02 ? CA_USER_RESTRICTIONS_ENABLED :
            CA_USER_RESTRICTIONS_DISABLED;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CaUserGetParentalRating
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaUserGetParentalRating(UBYTE user_id, UBYTE *parental_rating)
{
  /*
   Define buffer more than large enough to cope with
   longest bitmap likely to be stored on smart card
   */
  UBYTE rating_bitmap[8];
  LIMIT_PROPERTIES_DESCRIPTOR limit_desc;
  unsigned char *null_pin_desc = NULL;
  GCA_STATUS status;

  /*Determine the rating limit properties from Jupiter*/
  if ((status = CaApi_GetLimitProperties( -1, /*-1 :We are providing the limit ID*/
                                          RATING_LIMIT_ID,
                                          (unsigned char*)&limit_desc)) == GCA_OK)
  {
    /*If only one user supported then set user ID to default so
      that no PIN check is performed*/
    /*TEMP fix until N3 allows the read of limits without PIN supplied!! TBD TBD*/
    if((f_number_of_users_supported == 1)&&(user_id == CA_SUPER_USER_ID))
    {
      user_id = CA_NO_LOGGED_USER_ID; /*Default user*/
    }

    /*Get the limit value from Jupiter*/
    if ((status = CaApi_GetLimitValue(user_id,
                                      null_pin_desc,
                                      (unsigned char*)&f_super_user_pin_desc,
                                      RATING_LIMIT_ID,
                                      limit_desc.value_len,
                                      rating_bitmap)) == GCA_OK)
    {
      switch(limit_desc.limit_type)/*limit type*/
      {
        case BITMAP_T:
            /*Get a value from the bitmap format chosen by Jupiter*/
            *parental_rating = (UBYTE)BitmapToValue(rating_bitmap, (int)limit_desc.value_len);
          break;

          case RANGE_T:
            /*The 1st third of the field is the actual value - This is the one we want*/
            /*The 2nd third of the field is the min value*/
            /*The 3rd third of the field is the max value*/
          *parental_rating = (UBYTE)GetValueFromBigEndienDesc(&rating_bitmap[0], (int)limit_desc.value_len/3);
          break;

          case VALUE_T:
        /* did not expect a value format to be specified */
        default:
          status = GCA_ACTION_FAILED;
          CaAssert(CA_USER_UNKNOWN_LIMIT_TYPE_ERROR);
          break;
      }
    }
    else
    {
      CaAssert(CA_USER_JUPITER_GET_LIMIT_VALUE_ERROR);
      status = ConvertStatusJupiterToCore(status);
    }
  }
  else
  {
    CaAssert(CA_USER_JUPITER_GET_LIMIT_PROPERTIES_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaUserSetParentalRating
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
 /*CQ 858091 > this function is modified in order to support parental rating
   more than 15. now the condition check (parental rating < 16) in case of BITMAP_T
   is modified to be based on value_len returned by card.*/
GCA_STATUS CaUserSetParentalRating(UBYTE user_id, UBYTE parental_rating)
{

    unsigned char value_length = 0;

    /*PRE-CONDITION:: parental_rating between range 0 and 15 */

    /*define buffer more than large enough to cope with
    longest bitmap likely to be stored on smart card
    */

    UBYTE rating_bitmap[8] = {0, 0, 0, 0, 0, 0, 0, 0}; /* 24 zeroed bits */
    LIMIT_PROPERTIES_DESCRIPTOR limit_desc;
    GCA_STATUS status = GCA_INVALID_PARAMETERS;

    /*value_len can not be more than 64, and that is maxmimum value we
    can handle with the array we have declared(rating_bitmap)
    This condition check is required to avoid array boundry voilation*/
    if(parental_rating < 64)
    {

        status = CaApi_GetLimitProperties(-1, /*-1 :We are providing the limit ID*/
                                           RATING_LIMIT_ID,
                                           (unsigned char*)&limit_desc);

        /*Determine the rating limit properties from Jupiter*/
        if (status == GCA_OK)
        {
            status = GCA_INVALID_PARAMETERS;

            switch(limit_desc.limit_type) /*Limit type*/
            {
                case BITMAP_T:
                 /*CQ 858091 > now the parental rating will be checked based on
                 value_len supported by the card*/
                if(parental_rating < (limit_desc.value_len * 8))
                {
                    /* Verifier expects little endian form bitmap
                    bit.eg. bit 0 is bit 0 of byte 0, last bit is
                    bit 7 of last byte
                    ST20 family is little endian, however the
                    following statement
                    maintains little endian bitmap on any processor
                    */

                    /*Convert the value to the bitmap format required by Jupiter*/
                    ValueToBitmap(rating_bitmap, (int)limit_desc.value_len, (int)parental_rating);

                    /*Set the parental limit value with Jupiter*/
                    status = CaApi_SetLimitValue(user_id, (unsigned char*)&f_super_user_pin_desc, RATING_LIMIT_ID, limit_desc.value_len, rating_bitmap);

                    if(status != GCA_OK)
                    {
                        CaAssert(CA_USER_JUPITER_SET_LIMIT_VALUE_ERROR);
                        status = ConvertStatusJupiterToCore(status);
                    }
                }

                break;

                case RANGE_T:
                if(parental_rating < 16)
                {
                    /*The 1st third of the field is the actual value - This is the one we want*/
                    /*The 2nd third of the field is the min value*/
                    /*The 3rd third of the field is the max value*/
                    PutValueIntoBigEndien(&rating_bitmap[0], (int)limit_desc.value_len/3, (ULONG)parental_rating);
                    /*
                     * CQ870357-Length field was not processed properly inside verifier code.
                     * now they fixed it.
                     * So for all new verifier version (from march 2010) limit value length
                     * should be divied by 3 & passed while call to SetLimit.
                     */
#ifdef ENABLE_CA_SET_LIMIT_FIX
                    value_length = limit_desc.value_len / 3;
#else
                    value_length = limit_desc.value_len;
#endif /* ENABLE_CA_SET_LIMIT_FIX */

                    /*Set the parental limit value with Jupiter*/
                    status = CaApi_SetLimitValue( user_id,
                                                  (unsigned char*)&f_super_user_pin_desc,
                                                  RATING_LIMIT_ID,
                                                  value_length,
                                                  rating_bitmap);

                    if(status != GCA_OK)
                    {
                        CaAssert(CA_USER_JUPITER_SET_LIMIT_VALUE_ERROR);
                        status = ConvertStatusJupiterToCore(status);
                    }
                }
                break;

                case VALUE_T:
                /* did not expect a range or value format to be specified */
                default:
                    status = GCA_ACTION_FAILED;
                    CaAssert(CA_USER_UNKNOWN_LIMIT_TYPE_ERROR);
                break;
            }
        }
        else
        {
            CaAssert(CA_USER_JUPITER_GET_LIMIT_PROPERTIES_ERROR);
            status = ConvertStatusJupiterToCore(status);
        }

        if(GCA_INVALID_PARAMETERS == status)
        {
              CaAssert(CA_USER_INVALID_PARENTAL_RATING_ERROR);
            #ifdef CA_DEBUG
            CaInfo("GCA: Info: CaUserSetParentalRating STATUS = GCA_INVALID_PARAMETERS");
            #endif
        }

        /* Refresh ppv options */
        if (status == GCA_OK)
        {
            PpvOptionsUpdate();
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaUserSetCumulativeSpendingLimit
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaUserSetCumulativeSpendingLimit(UBYTE user_id, CA_PRICE *cumulative,
                                                          UBYTE *user_pin, UBYTE  pin_len)
{
    ULONG spending_limit = 0;
    USHORT local_spending_limit = 0;
    UBYTE spending_limit_buffer[3 * sizeof(ULONG)] = {0};
    UBYTE get_spending_limit_buffer[3 * sizeof(ULONG)]= {0};
    LIMIT_PROPERTIES_DESCRIPTOR limit_desc;
    GCA_STATUS status = GCA_OK;
    ULONG min_value = 0;
    ULONG max_value = 0;
    ULONG division_component = 1;
    BYTE exponent_loop;
    unsigned char value_length = 0;
    USER_PIN_DESCRIPTOR user_desc={0};

    if(NULL != user_pin)
    {
      CreateUserPinDesc(user_pin, &user_desc);
    }
    else
    {
      memcpy(&user_desc,&f_super_user_pin_desc,sizeof(USER_PIN_DESCRIPTOR));
    }


    /* When application passes mantissa and exponent, application would have already
     * multiplied the actual value of price with 10^exponent. Reverse calculation should
     * be done. This is required because, the mantissa value passed by application often
     * exceeds CA_SPENDING_LIMIT_THRESHOLD. Eg: If user sets value of 999, applicaton passes
     * mantissa = 99900 ( greater than 0xFFFF)and exponent = 2. */
    for (exponent_loop = 0; exponent_loop < cumulative->exponent; exponent_loop++)
    {
        division_component = division_component * 10;
    }

    /* If spending limit(after division) is more than CA_SPENDING_LIMIT_THRESHOLD, then
     * spending limit is set to CA_MAX_SPENDING_LIMIT */
    if ((cumulative->mantissa/division_component) > CA_SPENDING_LIMIT_THRESHOLD)
    {
        /* Bypassing the token processing */
        spending_limit = CA_MAX_SPENDING_LIMIT;
    }
    else
    {
        /* The USHORT variable - local_spending_limit is used to prevent USHORT getting
         * stored in ULONGs MSB in big-endian machines if (USHORT*)&spending_limit is used */
        status = CapriceToCurrencyUnits(cumulative, &local_spending_limit);
        spending_limit = local_spending_limit;
    }

    /*Retrieve the spending limit from the CA_PRICE structure*/
    /* CA lets the restriction for user limit till 999/-. So the functionality remains open without any check. */
    if( status == GCA_OK)
    {
      /*Determine the cumulative spending limit properties from Jupiter*/
      if ((status = CaApi_GetLimitProperties(-1, /*-1 :We are providing the limit ID*/
                                             CUMULATIVE_SPENDING_LIMIT_ID,
                                             (unsigned char*)&limit_desc)) == GCA_OK)
      {
        switch(limit_desc.limit_type) /*limit type*/
        {

          case RANGE_T:
            if (limit_desc.value_len > sizeof(spending_limit_buffer))
            {
              status = GCA_ACTION_FAILED;
              break;
            }
            /* Get the maximum and the minimum value allowed by the verifier for a particular limit id and user id */
            if ((status = CaApi_GetLimitValue(user_id,
                                              (unsigned char*)&user_desc,
                                              (unsigned char*)&user_desc,
                                              CUMULATIVE_SPENDING_LIMIT_ID,
                                              limit_desc.value_len,
                                              get_spending_limit_buffer)) == GCA_OK)
            {
                {
                    min_value = GetValueFromBigEndienDesc(&get_spending_limit_buffer[(limit_desc.value_len / 3)], (limit_desc.value_len / 3));
                    max_value = GetValueFromBigEndienDesc(&get_spending_limit_buffer[(limit_desc.value_len / 3)*2], (limit_desc.value_len / 3));
                }

                /* We are setting the user amount only if it lies in the range between the maximum and minimum value returned by the Verifier. */
                if((spending_limit >= min_value) && (spending_limit <= max_value))
                {
                    /*Copy big endian representaion of integer value into supplied buffer*/
                    if(PutValueIntoBigEndien(spending_limit_buffer, (limit_desc.value_len / 3), spending_limit) == GCA_OK)
                    {

#ifdef ENABLE_CA_SET_LIMIT_FIX
                      value_length = limit_desc.value_len / 3;
#else
                      value_length = limit_desc.value_len;
#endif /* ENABLE_CA_SET_LIMIT_FIX */

                      /*Set the cumulative spending limit value with Jupiter*/
                      status = CaApi_SetLimitValue( user_id,
                                                    (unsigned char*)&user_desc,
                                                    CUMULATIVE_SPENDING_LIMIT_ID,
                                                    value_length,
                                                    spending_limit_buffer);

                      if(status != GCA_OK)
                      {
                        CaAssert(CA_USER_JUPITER_SET_LIMIT_VALUE_ERROR);
                        status = ConvertStatusJupiterToCore(status);
                      }
                      break;
                    }
                  }
                  else
                  {
                      CaAssert(CA_USER_UNKNOWN_LIMIT_TYPE_ERROR);
                      status = GCA_INVALID_PARAMETERS;
                      break;
                  }
              }

            /* NO BREAK:: drop through into error/default case */

          case VALUE_T:
          case BITMAP_T:
           /* did not expect a bitmap format to be specified */
          default:
            CaAssert(CA_USER_UNKNOWN_LIMIT_TYPE_ERROR);
              status = GCA_ACTION_FAILED;
            break;
        }
      }
      else
      {
        CaAssert(CA_USER_JUPITER_GET_LIMIT_PROPERTIES_ERROR);
        status = ConvertStatusJupiterToCore(status);
      }
    }
  /* Refresh ppv options */
  if (status == GCA_OK)
  {
    PpvOptionsUpdate();
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaUserGetCumulativeSpendingLimit
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaUserGetCumulativeSpendingLimit(UBYTE user_id, CA_DATA *cumulative,
                                                          UBYTE *user_pin, UBYTE pin_len)
{
  GCA_STATUS status;
  LIMIT_PROPERTIES_DESCRIPTOR limit_desc;
  UBYTE spending_limit_buffer[3 * sizeof(ULONG)]; /* define buffer large enough to accomodate 3 x 16 bit word */
  ULONG spending_limit;
  PRICE price;
  USER_PIN_DESCRIPTOR user_desc;

  if(NULL != user_pin)
  {
    CreateUserPinDesc(user_pin, &user_desc);
  }
  else
  {
    memcpy(&user_desc,&f_super_user_pin_desc,sizeof(USER_PIN_DESCRIPTOR));
  }
  if ((status = CaApi_GetLimitProperties(-1, /*-1 :We are providing the limit ID*/
                                         CUMULATIVE_SPENDING_LIMIT_ID,
                                         (unsigned char*)&limit_desc)) == GCA_OK)
  {
    if (limit_desc.value_len <= sizeof(spending_limit_buffer))
    {

      /*If only one user supported then set user ID to default so
        that no PIN check is performed*/
      /*TEMP fix until N3 allows the read of limits without PIN supplied!! TBD TBD*/
      if((f_number_of_users_supported == 1)&&(user_id == CA_SUPER_USER_ID))
      {
        user_id = CA_NO_LOGGED_USER_ID; /*Default user*/
      }

      if ((status = CaApi_GetLimitValue(user_id,
                                        (unsigned char*)&user_desc,
                                        (unsigned char*)&user_desc,
                                        CUMULATIVE_SPENDING_LIMIT_ID,
                                        limit_desc.value_len,
                                        spending_limit_buffer)) == GCA_OK)
      {
        switch(limit_desc.limit_type)
        {
          case RANGE_T:
            /* only interested in first (actual) value in RANGE */

            spending_limit = GetValueFromBigEndienDesc(spending_limit_buffer, (limit_desc.value_len / 3));

            if (spending_limit == CA_MAX_SPENDING_LIMIT)
            {
                /*Given null token value, retrieve price format from currency table*/
                if((status = CaTableGetPrice(INVALID_TOKEN, &price)) ==GCA_OK)
                {
                    status = GetPriceStr(spending_limit, cumulative, (CA_PRICE_DISPLAY*)&price.format);
                }
            }
            else
            {
                /*Convert this spending limit to a price string*/
                status = CurrencyUnitsToPriceString(spending_limit, cumulative);
            }
            break;

          case BITMAP_T:
          case VALUE_T:
            /* did not expect a bitmap format to be specified */
          default:
            status = GCA_ACTION_FAILED;
            break;
        }
      }
      else
      {
        CaAssert(CA_USER_JUPITER_GET_LIMIT_VALUE_ERROR);
        status = ConvertStatusJupiterToCore(status);
      }
    }
    else
    {
      status = GCA_ACTION_FAILED;
      CaAssert(CA_USER_JUPITER_LIMIT_LENGTH_ERROR);
    }
  }
  else
  {
    CaAssert(CA_USER_JUPITER_GET_LIMIT_PROPERTIES_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : CaUserGetPriceDisplayFormat
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaUserGetPriceDisplayFormat(CA_PRICE_DISPLAY *price_display)
{
  GCA_STATUS status;
  PRICE price;

  /*Given null token value, retrieve price format from currency table*/

  if((status = CaTableGetPrice(INVALID_TOKEN, &price)) ==GCA_OK)
  {
    memcpy(price_display, &(price.format), sizeof(CA_PRICE_DISPLAY));
    status = GCA_OK;
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : CaUserSetIndividualSpendingLimit
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaUserSetIndividualSpendingLimit(UBYTE user_id, CA_PRICE *individual)
{
  USHORT spending_limit;
  UBYTE spending_limit_buffer[3 * sizeof(ULONG)];  /* CQ9824 changed to sizeof ULONG to support netsat P2 cards */
  LIMIT_PROPERTIES_DESCRIPTOR limit_desc;
  GCA_STATUS status = GCA_INVALID_PARAMETERS;
  unsigned char value_length = 0;

  /*Retrieve the spending limit from the CA_PRICE structure*/
  if((status = CapriceToCurrencyUnits(individual, &spending_limit)) == GCA_OK)
  {
    memset(spending_limit_buffer, 0x00, sizeof(spending_limit_buffer));

    /*Determine the inidividual spending limit properties from Jupiter*/
    if ((status = CaApi_GetLimitProperties(-1, /*-1 :We are providing the limit ID*/
                                           SPENDING_LIMIT_ID,
                                           (unsigned char*)&limit_desc)) == GCA_OK)
    {
      switch(limit_desc.limit_type)
      {
        case RANGE_T:
          if (limit_desc.value_len > sizeof(spending_limit_buffer))
          {
            status = GCA_ACTION_FAILED;
            break;
          }

          /*Copy big endian representaion of integer value into supplied buffer*/
          if(PutValueIntoBigEndien(spending_limit_buffer, (limit_desc.value_len / 3), spending_limit) == GCA_OK)
          {

#ifdef ENABLE_CA_SET_LIMIT_FIX
            value_length = limit_desc.value_len / 3;
#else
            value_length = limit_desc.value_len;
#endif /* ENABLE_CA_SET_LIMIT_FIX */

            /*Set the individual spending limit value with Jupiter*/
            status = CaApi_SetLimitValue( user_id,
                                          (unsigned char*)&f_super_user_pin_desc,
                                          SPENDING_LIMIT_ID,
                                          value_length,
                                          spending_limit_buffer);

            if(status != GCA_OK)
            {
              CaAssert(CA_USER_JUPITER_SET_LIMIT_VALUE_ERROR);
              status = ConvertStatusJupiterToCore(status);
            }

            break;
          }
          /* NO BREAK:: drop through into error/default case */

        case VALUE_T:
        case BITMAP_T:
         /* did not expect a bitmap format to be specified */
        default:
          CaAssert(CA_USER_UNKNOWN_LIMIT_TYPE_ERROR);
          status = GCA_ACTION_FAILED;
          break;
      }
    }
    else
    {
      CaAssert(CA_USER_JUPITER_GET_LIMIT_PROPERTIES_ERROR);
      status = ConvertStatusJupiterToCore(status);
    }
  }

  /* Refresh ppv options */
  if (status == GCA_OK)
  {
    PpvOptionsUpdate();
  }

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : CaUserGetIndividualSpendingLimit
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS CaUserGetIndividualSpendingLimit(UBYTE user_id, CA_DATA *individual)
{
  GCA_STATUS status;
  LIMIT_PROPERTIES_DESCRIPTOR limit_desc;
  UBYTE spending_limit_buffer[3 * sizeof(ULONG)];  /* define buffer large enough to accomodate 3 x 32 bit word */ /* CQ9824 changed to sizeof ULONG to support netsat P2 cards */
  USHORT spending_limit;

  if ((status = CaApi_GetLimitProperties(-1, /*-1 :We are providing the limit ID*/
                                         SPENDING_LIMIT_ID,
                                         (unsigned char*)&limit_desc)) == GCA_OK)
  {
    if (limit_desc.value_len <= sizeof(spending_limit_buffer))
    {

      /*If only one user supported then set user ID to default so
        that no PIN check is performed*/
      /*TEMP fix until N3 allows the read of limits without PIN supplied!! TBD TBD*/
      if((f_number_of_users_supported == 1)&&(user_id == CA_SUPER_USER_ID))
      {
        user_id = CA_NO_LOGGED_USER_ID; /*Default user*/
      }

      if ((status = CaApi_GetLimitValue(user_id,
                                        (unsigned char*)&f_super_user_pin_desc,
                                        (unsigned char*)&f_super_user_pin_desc,
                                        SPENDING_LIMIT_ID,
                                        limit_desc.value_len,
                                        spending_limit_buffer)) == GCA_OK)
      {
        switch(limit_desc.limit_type)
        {
          case RANGE_T:
            /* only interested in first (actual) value in RANGE */

            spending_limit = (USHORT)GetValueFromBigEndienDesc(spending_limit_buffer, limit_desc.value_len / 3);

            /*Convert this spending limit to a price string*/
            status = CurrencyUnitsToPriceString(spending_limit, individual);
            break;

          case BITMAP_T:
          case VALUE_T:
            /* did not expect a bitmap format to be specified */
          default:
            status = GCA_ACTION_FAILED;
            break;
        }
      }
      else
      {
        CaAssert(CA_USER_JUPITER_GET_LIMIT_VALUE_ERROR);
        status = ConvertStatusJupiterToCore(status);
      }
    }
    else
    {
      status = GCA_ACTION_FAILED;
      CaAssert(CA_USER_JUPITER_LIMIT_LENGTH_ERROR);
    }
  }
  else
  {
    CaAssert(CA_USER_JUPITER_GET_LIMIT_PROPERTIES_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : CreateUserPinDesc
 *  Description   : Create a user pin desc
 *
 *  Parameters    :user_pin[IN]
 *  Changes       :user_desc
 *  Returns       :None
 *
 ******************************************************************************/
void CreateUserPinDesc(UBYTE *user_pin, USER_PIN_DESCRIPTOR *user_desc)
{
  user_desc->descriptor_tag = USER_PIN_DESCRIPTOR_TAG;
  user_desc->descriptor_length = MAX_4_DIGIT_PIN;
  memcpy(&user_desc->user_pin[0], user_pin, MAX_4_DIGIT_PIN);
}


/******************************************************************************/
/*                     Event Handling                                         */
/******************************************************************************/


/*******************************************************************************
 *
 *  Function Name : CaUserHandleParameterUpdate
 *  Description   : Handle event from Jupiter indicating Uers parameter update
 *
 *  Parameters    : payload_length
 *                  payload_ptr
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaUserHandleParameterUpdate(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;

  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);

    if(desc_tag == USER_PARAMETER_UPDATE_DESCRIPTOR_TAG)
    {
      /*Extract user id and send to APP*/
      ExtractParameterUpdateParams(payload_ptr, bytes_processed);
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;
  }
  while(bytes_processed < payload_length);
}


/*******************************************************************************
 *
 *  Function Name : ExtractParameterUpdateParams
 *  Description   : Handle event from Jupiter indicating Uers parameter update
 *
 *  Parameters    :  payload_ptr
 *                   bytes_processed
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void ExtractParameterUpdateParams(UBYTE *payload_ptr, unsigned int bytes_processed)
{
  PL_CA_USER_PARAMETER_UPDATE app_payload_prmtr_update;
  PL_CA_USER_PARAMETERS_READY app_payload_prmtr_ready;
  UBYTE user_status;
  UBYTE user_id;

  /*Extract the user ID*/
  user_id = payload_ptr[bytes_processed];
  bytes_processed ++;

  /*Extract the user status*/
  user_status = payload_ptr[bytes_processed];
  bytes_processed ++;

  if(user_status == USER_PARAMETERS_READY)
  {
   /*Unfortunately the N3 verfier will send us many events in the state USER_PARAMETERS_READY
     so we makesure we initialse only once*/
   /*We reset this flag back to FALSE if we see that a card has been removed*/

    if(f_init_user == FALSE)
    {
      f_init_user = TRUE;

      app_payload_prmtr_ready.user_id = user_id;
      /*Now that the card is ready, initialise User and Email functionality*/
      CaInitUser(NULL);
      CaInitEmail(NULL);
      /*Post this event to Engine so that Engine knows when to query for card parameters.*/
      CaOsEventSendToApp(EV_CA_USER_PARAMETERS_READY, &app_payload_prmtr_ready, sizeof(PL_CA_USER_PARAMETERS_READY));
    }
  }
  else if(user_status == USER_PARAMETERS_UPDATE)
  {
    app_payload_prmtr_update.user_id = user_id;
    /*Post this event to Engine when user parameters are changed over the air.*/
    CaOsEventSendToApp(EV_CA_USER_PARAMETER_UPDATE, &app_payload_prmtr_update, sizeof(PL_CA_USER_PARAMETER_UPDATE));

#ifdef CA_DEBUG
    CaInfo("GCA: Info: EV_CA_USER_PARAMETER_UPDATE user_id = 0x%X", app_payload_prmtr_update.user_id);
#endif
  }
}

/*******************************************************************************
 *
 *  Function Name : CaSetSafetyPreferences
 *  Description   : Called to set the maximum number of wrong pin entry
 *                  attempts and the locking duration of smart card
 *                  once the limit is reached.
 *
 *  Parameters    : num_of_tries
 *                  freeze_time
 *  Changes       :
 *  Returns       : GCA_OK
 *
 ******************************************************************************/
GCA_STATUS CaSetSafetyPreferences( USHORT flag, UBYTE num_pins, USHORT freeze_time)
{
    GCA_STATUS status;

    status = CaApi_SetSafetyPreferences(flag, num_pins, freeze_time);

    if(status != GCA_OK)
    {
      status = ConvertStatusJupiterToCore(status);
    }
    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : CaGetNumPinTriesLeft
 *  Description   : Called to get the number of wrong pin entry attempts
 *                  before the card is locked for the
 *                  specified duration of time.
 *
 *  Parameters    : num_wrong_attempts_left
 *  Changes       :
 *  Returns       : GCA_OK
 *
 ******************************************************************************/
GCA_STATUS CaGetNumPinTriesLeft(UBYTE *num_wrong_attempts_left)
{
    GCA_STATUS status;

    status = CaApi_GetNumPinTriesLeft(num_wrong_attempts_left);
    if(status != GCA_OK)
    {
      status = ConvertStatusJupiterToCore(status);
    }
    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : CaCalculateHash
 *  Description   : Calculate SHA, Md5 Hash of the given data
 *
 *  Input:        : *data                    - Data itself
 *                : data_len                 - Length of the data
 *                : *result                  - SHA hash result buffer
 *                                            (length of the buffer should be at least 20 bytes!!)
 *                : algorithm_type           - Type of the hashing algorithm
 *
 *  Output:       : *result                  - SHA hash result buffer
 *
 *  Returns       : GCA_OK                   On success
 *
 ******************************************************************************/
GCA_STATUS CaCalculateHash( UBYTE *data, ULONG data_len, UBYTE *result, HASH_ALGORITHM_TYPE algorithm_type )
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;

    if((data != NULL) && (result != NULL) && (data_len > 0))
    {
        switch(algorithm_type)
        {
            case SHA_ALGORITHM_0:
            status = CalculateSHAHash( data, data_len, result, SHA_0 );
            break;

            case SHA_ALGORITHM_1:
            status = CalculateSHAHash( data, data_len, result, SHA_1 );
            break;

            case MD5_ALGORITHM:
            default:
            status = GCA_NOT_SUPPORTED;
            break;
        }
    }

    if((status != GCA_OK) && (status != GCA_INVALID_PARAMETERS) && (status != GCA_NOT_SUPPORTED))
    {
        status = ConvertStatusJupiterToCore(status);
    }

    return (status);
}



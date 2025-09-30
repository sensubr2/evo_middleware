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
*  File Name           :  CaApi.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  API C file for NDS Jupiter N3T009 based CA Module
*                       :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*    08.01.96 - v1.0        Initial version.
*
*  $Revision:   1.15  $$Author:   karthickr  $$Date:   Jul 25 2007 17:25:56  $
*
******************************************************************************/

/* General includes */
#include <stdio.h>
#include <string.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "ucos.h"
#include "netutils.h"

/* Intramodule includes */
#include "_n3t008.h"
#include "n3t009.h"
#include "syntypes.h"
#include "nmt175.h"
#include "sgw_api.h"
#include "coredbg.h"
#include "ca_core.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#include "sac_support.h"
#include "vg_drm.h"
#include "vg_dsam.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "causer.h"
#include "caconfig.h"
#include "caemail.h"
#include "cachain.h"
#include "camsg.h"
#include "casm_ev.h"
#include "ca_diags.h"
#include "cappv.h"
#include "caerr.h"
#include "caprice.h"
#include "caoshndl.h"
#include "cafpapi.h"
#include "cautil.h"
#ifdef ENABLE_QR_CODE_SUPPORT
#include "qr_code.h"
#endif /* ENABLE_QR_CODE_SUPPORT */

#ifdef ENABLE_PROXIMITY_SUPPORT
#include "capxm.h"
#endif /* ENABLE_PROXIMITY_SUPPORT */

#ifndef MAX_CA_EVENTS_CALLBACKS
/* Below clients are registered to get the event notification from CASM
* 1. ATM - ATMLIB Registered for CA_EVENT_CARD_VIEWING_CONFIG and CA_EVENT_PERSONAL_BIT_MODIFIED notifications
* 2. ATM - DPE_MANAGER Registered for CA_EVENT_PERSONAL_BIT_MODIFIED and CA_EVENT_EVENT_ACCOUNT_SLOT_UPDATE notifications
* 3. ASM
* 4. RNC - To get the subscriber ID notification*/
#define MAX_CA_EVENTS_CALLBACKS     4U
#endif


extern CURRENCY_INFO f_currency_info;
extern int isCurrentServiceScrambled(ULONG *scrambledStreams, TAG connection);
extern CA_STB_IDENTITY_EX g_CA_STB_ID_ex;
extern GCA_STATUS ApplyBISSSessionWord(UBYTE *session_word,DVB_EVENT_REF *event_ref,TAG connection);
extern GCA_STATUS CaSetControlClearModePermission (CA_CONTROL_CLEAR_MODE_VIEWING state, DVB_EVENT_REF* event_ref, UBYTE no_of_services);
extern GCA_STATUS GetServiceSubscriptionStatus(ULONG ca_service_id,SUBSCRIPTION_STATUS* subscription_status);
#ifdef ENABLE_QR_CODE_SUPPORT
extern void GetOptionSetPayloadTagAndLength(int set_index, UBYTE subset_index, UBYTE option_number,
                                            TAG *payload_tag, ULONG *payload_length);
#endif /* ENABLE_QR_CODE_SUPPORT */

#ifdef ENABLE_DRMSAC_SUPPORT
extern void VGDRM_Support_GetSACStatus(VGDRM_SAC_STATUS_INFO *sgw_sac_info);
#endif /* ENABLE_DRMSAC_SUPPORT */

extern GCA_STATUS GetSubscriptionMonitoringStatus(SUBSCRIPTION_STATUS *subs_status);

HANDLE f_default_price_tag = NULL;

static CA_EVENT_CALLBACK CaEventNotifier[MAX_CA_EVENTS_CALLBACKS];

CA_DEPLOYMENT_MODE g_deployment_mode = CA_DEPLOYMENT_MODE_DTH;


/****************************************************************************
 *
 *  Function Name : APICaRegisterCallback
 *
 ******************************************************************************/
/*!
 *  \brief              Register callback for CA events
 *
 *  \param[in]          callback             Callback function to receive CA events
 *
 *  \return             GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *                        GCA_CARD_ERROR
 *                        GCA_INVALID_PARAMETERS
 *                        GCA_UNSPECIFIED
 *
 ******************************************************************************/
GCA_STATUS APICaRegisterCallback(CA_EVENT_CALLBACK callback)
{
    int i;
    GCA_STATUS status = GCA_ACTION_FAILED;

    for (i = 0U; i < MAX_CA_EVENTS_CALLBACKS; i++)
    {
        if ( CaEventNotifier[i] == NULL )
        {
            CaEventNotifier[i] = callback;
            status = GCA_OK;
            break;
        }
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name : APICaUnRegisterCallback
 *
 ******************************************************************************/
/*!
 *  \brief              UnRegister callback for CA events
 *
 *  \param[in]          callback             Callback function to receive CA events
 *
 *  \return             GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *                        GCA_CARD_ERROR
 *                        GCA_INVALID_PARAMETERS
 *                        GCA_UNSPECIFIED
 *
 ******************************************************************************/
GCA_STATUS APICaUnRegisterCallback(CA_EVENT_CALLBACK callback)
{
    int i;
    GCA_STATUS status = GCA_ACTION_FAILED;

    for (i = 0U; i < MAX_CA_EVENTS_CALLBACKS; i++)
    {
        if (CaEventNotifier[i] == callback)
        {
            CaEventNotifier[i] = NULL;
            status = GCA_OK;
            break;
        }
    }

    return status;
}

/***************************************************************************************************
*
*  Function Name : APIGetCardInfo
*  Description        Called by the Application to get the service bit map info
*  param[in]          none
*  param[out]        card_info - card information
*
*  Return              In case of success - OK,
*                         Failure case - NOT_OK,
*                         Information not available - GCA_ACTION_FAILED
****************************************************************************************************/
GCA_STATUS APIGetCardInfo(CA_EVENT_INFO_CARD_INFO *card_info)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    if(card_info != NULL)
    {
        status = CaGetCardInfo(card_info);
    }
    return status;
}


/***************************************************************************************************
*
*  Function Name : APIGetCardViewingConfigInfo
*  Description        Called by the RNC to get the Smart Card Subscriber Value
*  param[in]          none
*  param[out]        card_viewing_config - card information
*
*  Return              In case of success - OK,
*                         Information not available - GCA_ACTION_FAILED
****************************************************************************************************/
GCA_STATUS APIGetCardViewingConfigInfo(CA_EVENT_INFO_CARD_VIEWING_CONFIG *card_viewing_config)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    if(card_viewing_config != NULL)
    {
        status = CaGetCardViewingConfigInfo(card_viewing_config);
    }
    return status;
}

/******************************************************************************/
/***********************       USER       *************************************/
/******************************************************************************/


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
GCA_STATUS APICaUserGetNumberSupported(UBYTE *number_users)
{
  GCA_STATUS status;

  status = CaUserGetNumberSupported(number_users);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserGetNumberSupported()->0x%X num_users = %u", status, *number_users);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name :
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaUserLogOn(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
  GCA_STATUS status;

  status = CaUserLogOn(user_id, password, password_length);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserLogOn()->0x%X", status);
#endif

  return (status);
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
GCA_STATUS APICaUserLogOff(void)
{
  GCA_STATUS status;

  status = CaUserLogOff();

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserLogOff()->0x%X", status);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaUserSetPassword
 *  Description   : This is to be used to set new pin when old pin is verified successfully
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaUserSetPassword(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
  GCA_STATUS status;

  status = CaUserSetPassword(user_id, password, password_length);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserSetPassword()->0x%X", status);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaUserSetPasswordWithMasterPin
 *  Description   : Method to change the pin using master pin to be used only when old pin is not known and
 *                  local smart card pin has to be updated with pin set in cloud
 *                  USE CASE: When cloud and card pin are different, and user enters cloud pin,
 *                  DCTAP validates cloud pin and on success calls for updation of card pin with it using this API.
 *                  So the same pin can be used in case of box not connected to network.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaUserSetPasswordWithMasterPin(UBYTE user_id, UBYTE *password, UBYTE password_length,
                                                            UBYTE *magic_pin, UBYTE magic_pin_len)
{
  GCA_STATUS status;

  status = CaUserSetPasswordWithMasterPin(user_id, password, password_length, magic_pin,magic_pin_len);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserSetPasswordWithMasterPin()->0x%X", status);
#endif

  return (status);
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
GCA_STATUS APICaUserVerifyPassword(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
  GCA_STATUS status;

  status = CaUserVerifyPassword(user_id, password, password_length);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserVerifyPassword()->0x%X", status);
#endif

  return (status);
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
GCA_STATUS APICaUserEnableRestrictions(void)
{
  GCA_STATUS status;

  status = CaUserEnableRestrictions();

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserEnableRestrictions()->0x%X", status);
#endif

  return (status);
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
GCA_STATUS APICaUserDisableRestrictions(void)
{
  GCA_STATUS status;

  status = CaUserDisableRestrictions();

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserDisableRestrictions()->0x%X", status);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaUserDisableRestrictionWithMasterPin
 *  Description   :Disables the Parental Lock with out taking the PIN from User
 *
 *  Parameters    :None
 *  Changes       :
 *  Returns       :None
 *
 ******************************************************************************/
GCA_STATUS APICaUserDisableRestrictionWithMasterPin(void)
{
  GCA_STATUS status;

  status = CaUserDisableRestrictionWithMasterPin();

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserDisableRestrictionWithMasterPin()->0x%X", status);
#endif

  return (status);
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
GCA_STATUS APICaUserRequestRestrictionsStatus(UBYTE *restriction_status)
{
  GCA_STATUS status;

  status = CaUserRequestRestrictionsStatus(restriction_status);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserRequestRestrictionsStatus()->0x%X rest = 0x%X", status, *restriction_status);
#endif

  return (status);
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
GCA_STATUS APICaUserSetParentalRating(UBYTE user_id, UBYTE param_value)
{
  GCA_STATUS status;

  status = CaUserSetParentalRating(user_id, param_value);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserSetParentalRating()->0x%X rate = 0x%X", status, param_value);
#endif

  return (status);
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
GCA_STATUS APICaUserGetParentalRating(UBYTE user_id, UBYTE *param_value)
{
  GCA_STATUS status;

  status = CaUserGetParentalRating(user_id, param_value);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserGetParentalRating()->0x%X rate = 0x%X", status, *param_value);
#endif

  return (status);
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
GCA_STATUS APICaUserGetPriceDisplayFormat(CA_PRICE_DISPLAY *price_display)
{
  GCA_STATUS status;

  status = CaUserGetPriceDisplayFormat(price_display);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserGetPriceDisplayFormat()->0x%X", status);
#endif

  return (status);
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
GCA_STATUS APICaUserSetCumulativeSpendingLimit(UBYTE user_id, CA_PRICE *cumulative,
                                                              UBYTE *user_pin, UBYTE pin_len)
{
  GCA_STATUS status;

  status = CaUserSetCumulativeSpendingLimit(user_id, cumulative,user_pin,pin_len);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserSetCumulativeSpendingLimit()->0x%X man = %u exp = %d", status, cumulative->mantissa, cumulative->exponent);
#endif

  return (status);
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
GCA_STATUS APICaUserGetCumulativeSpendingLimit(UBYTE user_id, CA_DATA *cumulative,
                                                      UBYTE *user_pin, UBYTE pin_len)
{
  GCA_STATUS status;

  status = CaUserGetCumulativeSpendingLimit(user_id, cumulative,user_pin,pin_len);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserGetCumulativeSpendingLimit()->0x%X", status);
#endif

  return (status);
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
GCA_STATUS APICaUserSetIndividualSpendingLimit(UBYTE user_id, CA_PRICE *individual)
{
  GCA_STATUS status;

  status = CaUserSetIndividualSpendingLimit(user_id, individual);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserSetIndividualSpendingLimit()->0x%X man = %u exp = %d", status, individual->mantissa, individual->exponent);
#endif

  return (status);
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
GCA_STATUS APICaUserGetIndividualSpendingLimit(UBYTE user_id, CA_DATA *individual)
{
  GCA_STATUS status;

  status = CaUserGetIndividualSpendingLimit(user_id, individual);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaUserGetIndividualSpendingLimit()->0x%X", status);
#endif

  return (status);
}


/******************************************************************************/
/***********************      CONFIG      *************************************/
/******************************************************************************/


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
GCA_STATUS APICaRegionGetProperties(UBYTE *num_of_region_blocks, UBYTE *individual_block_lengths)
{
  GCA_STATUS status;

  status = CaRegionGetProperties(num_of_region_blocks, individual_block_lengths);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaRegionGetProperties()->0x%X num_blocks = %u block_len = %u", status, *num_of_region_blocks, *individual_block_lengths);
#endif

  return (status);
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
GCA_STATUS APICaRegionBlockRead(UBYTE region_block, UBYTE *region_data)
{
  GCA_STATUS status;

  status = CaRegionBlockRead(region_block, region_data);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaRegionBlockRead()->0x%X block = %u", status, region_block);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaAuthenticate
 *  Description   : WRapper for NDS_Authenticate
 *
 *  Parameters    : nonce, user_name, response
 *  Changes       : user_name, response
 *  Returns       : GCA_AUTH_OK
 *                  GCA_CARD_NOT_INSERTED
 *                  GCA_CARD_NOT_ANSWERED
 *                  GCA_CARD_NOT_VALID
 *                  GCA_CARD_NOT_READY_YET
 *                  GCA_GENERAL_FAILURE
 *                  GCA_INVALID_PARAMETERS
******************************************************************************/
GCA_STATUS APICaAuthenticate(UBYTE *nonce, UBYTE *user_name, UBYTE *response)
{
    GCA_STATUS status = GCA_OK;

    if((nonce == NULL) || (user_name == NULL) || (response == NULL))
    {
        status = GCA_INVALID_PARAMETERS;
    }
    else
    {
        status = NDS_Authenticate((char *)nonce, (char *)user_name, (char *)response);
        status = ConvertJupiterCardStatusToGCAStatus(status);
    }

#ifdef CA_DEBUG
    CaInfo("GCA: Info: APICaAuthenticate()-> return status 0x%X", status);
#endif

    return (status);
}

/* CQ978520 */
/***************************************************************************************************
*
*  Function Name : APICaGetCaServiceSubscriptionStatus
*
****************************************************************************************************/
/*!
*  \brief            This function is used to get the subscription status for a given ca service id.
*
*  \param[in]        ca_service_id       service id for which the subscrition needs to be
*  \param[in\out]    subscription_status   out parameter indicating the subscription
*                    status of the service.
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_CARD_ERROR
*                        GCA_INVALID_PARAMETERS
*                        GCA_NOT_AVAILABLE
*
****************************************************************************************************/
GCA_STATUS APICaGetCaServiceSubscriptionStatus(ULONG ca_service_id,SUBSCRIPTION_STATUS* subscription_status)
{

    GCA_STATUS status =  GCA_INVALID_PARAMETERS;

    if((NULL != subscription_status) && (ca_service_id != INVALID_CA_SERVICE_ID))
    {
         status = GetServiceSubscriptionStatus(ca_service_id, subscription_status);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICaLanguageSetCurrent
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaLanguageSetCurrent(CA_ISO639 *ca_ird_language)
{
  GCA_STATUS status;

  status = CaLanguaugeSetCurrent(ca_ird_language);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaLanguageSetCurrent()->0x%X lang = %c%c%c",
          status,
          ca_ird_language->lang[0],
          ca_ird_language->lang[1],
          ca_ird_language->lang[2]);
#endif

  return (status);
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
GCA_STATUS APICaLanguageGetCurrent(CA_ISO639 *ca_ird_language)
{
  GCA_STATUS status;

  status = CaLanguaugeGetCurrent(ca_ird_language);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaLanguageGetCurrent()->0x%X lang = %c%c%c",
          status,
          ca_ird_language->lang[0],
          ca_ird_language->lang[1],
          ca_ird_language->lang[2]);
#endif

  return (status);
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
GCA_STATUS APICaCustomerIdSet(USHORT customer_id)
{
  GCA_STATUS status;

  status = CaCustomerIdSet(customer_id);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaCustomerIdSet()->0x%X id = 0x%X", status, customer_id);
#endif

  return (status);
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
GCA_STATUS APICaDiagnosticGetData(UBYTE *diag_data, USHORT *card_sw_version)
{
  GCA_STATUS status;

  status = CaDiagnosticGetData(diag_data, card_sw_version);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaDiagnosticGetData()->0x%X ver = 0x%X", status, *card_sw_version);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaProximityDiagnosticGetData
 *  Description   : Retrieves Proximity result data for the diagnostic screen.
 *                  Data returned by this routine is displayed as diagnostic
 *                  information for use by technical personnel.
 *
 *  Parameters    : *diag_data     Pointer where diagnostics data will be filled.
 *  Changes       :
 *  Return     :    GCA_OK: Success.
 *              GCA_INVALID_PARAMETERS: If invalid input parameters are provided.
 *              GCA_ACTION_FAILED: Failed to get the info.
 *              GCA_NOT_SUPPORTED: If feature not supported.
 *
 ******************************************************************************/
GCA_STATUS APICaProximityDiagnosticGetData(PROXIMITY_DIAGNOSTICS_DATA* diag_data)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

#ifdef ENABLE_PROXIMITY_SUPPORT
    status = CAPXM_GetProximityDiagnosticData(diag_data);
#endif /* ENABLE_PROXIMITY_SUPPORT */

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaGetMasterCardIDAndCheckDigit
 *  Description   : Gives the master card id and check digit from the CA diagnostic string
 *
 *  Parameters    : [OUT] *masterCardID    Master card id extracted from CA Diagnostic string
 *                  [OUT] *checkdigit      check digit
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *                        GCA_OK
 *                        GCA_CARD_ERROR
 *                        GCA_UNSPECIFIED
 *                        GCA_INVALID_PARAMETERS
 *
 ******************************************************************************/
GCA_STATUS APICaGetMasterCardIDAndCheckDigit (ULONG * masterCardID, USHORT * checkdigit)
{
    GCA_STATUS status;
    UBYTE *diag_data;
    USHORT card_sw_version;
    HANDLE diag_tag;

    if((masterCardID != NULL)&& (checkdigit != NULL))
    {
        if((diag_tag = CORE_MAlloc(MAX_CA_DIAGNOSTIC_STRING_LEN)) != NULL)
        {
            if((diag_data = CORE_MLock(diag_tag)) != NULL)
            {
                if((status = CaDiagnosticGetData((UBYTE *)diag_data, &card_sw_version)) == GCA_OK)
                {
                    status = ExtractMasterCardIDFromDiagData(diag_data, masterCardID);
                    *checkdigit = (UBYTE) CalculateCheckDigit(*masterCardID);
                }
            }
            else
            {
                CORE_MFree(diag_tag);
                CaAssert(CA_MSG_MEMORY_ERROR);
                status = GCA_UNSPECIFIED;
            }
        }
        else
        {
            CaAssert(CA_MSG_MEMORY_ERROR);
            status = GCA_UNSPECIFIED;
        }

        if(diag_tag != NULL)
        {
            CORE_MFree(diag_tag);
        }
#ifdef CA_DEBUG
        CaInfo("GCA: Info: APICaGetMasterCardIDAndCheckDigit()->masterCardID = 0x%X checkdigit = 0x%X", *masterCardID, *checkdigit);
#endif
    }
    else
    {
        status = GCA_INVALID_PARAMETERS;
    }

    return (status);
}


/******************************************************************************/
/***********************       E-MAIL      ************************************/
/******************************************************************************/


/******************************************************************************/
/***********************       CHAINING   *************************************/
/******************************************************************************/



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
GCA_STATUS APICaChainCard(void)
{
  GCA_STATUS status;

  status = CaChainCard();

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaChainCard()->0x%X", status);
#endif

  return (status);
}


/******************************************************************************/
/***********************       CARD       *************************************/
/******************************************************************************/



/*******************************************************************************
 *
 *  Function Name : APICaCardDataRead
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaCardDataRead(UBYTE card_type, UBYTE data_type, USHORT data_index, UBYTE *buffer, USHORT buffer_size, USHORT timeout)
{
  return (GCA_NOT_SUPPORTED);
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
GCA_STATUS APICaCardDataWrite(UBYTE card_type, UBYTE data_type, USHORT data_index, UBYTE *data_ptr, USHORT data_size)
{
  return (GCA_NOT_SUPPORTED);
}


/******************************************************************************/
/***********************      OSD MESSAGE *************************************/
/******************************************************************************/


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
GCA_STATUS APICaMessageGetText(ULONG msg_handle, CA_DATA *msg_data)
{
  GCA_STATUS status;

  status= CaMessageGetText(msg_handle, msg_data);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaMessageGetText()->0x%X handle = 0x%X", status, msg_handle);
#endif

  return (status);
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
GCA_STATUS APICaMessageCancel(ULONG message_handle)
{
  GCA_STATUS status;

  status = CaMessageCancel(message_handle);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaMessageCancel()->0x%X handle = 0x%X", status, message_handle);
#endif

  return (status);
}


/******************************************************************************/
/***********************     PPV          *************************************/
/******************************************************************************/

/*******************************************************************************
 *
 *  Function Name : APICaEventStatusDisable
 *  Description   : Enable the posting of event status information to
 *                  the application. It is expected that the EPG invoke this
 *                  function on entry to an interactive application in order to
 *                  silence viewing and purchase info events.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
GCA_STATUS APICaEventStatusDisable(void)
{
    DisableCaStatusEvents();

#ifdef CA_DEBUG
    CaInfo("GCA: Info: APICaEventStatusDisable() = OK");
#endif

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : APICaEventStatusEnable
 *  Description   : Disable the posting of event status information to
 *                  the application. It is expected that the EPG invoke this
 *                  functon whenever an interactive applications exits.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
GCA_STATUS APICaEventStatusEnable(void)
{
    EnableCaStatusEvents();

#ifdef CA_DEBUG
    CaInfo("GCA: Info: APICaEventStatusEnable() = OK");
#endif

    return OK;
}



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
GCA_STATUS APICaEventEnquiry(const DVB_EVENT_REF *event_ref)
{
    /* copy contents pointed to by event_ref to circumvent const qualifier */
    DVB_EVENT_REF pl_event_ref = *event_ref;
    GCA_STATUS status;

    status = CaOsEventSendToCasm(CA_EV_EVENT_ENQUIRY, &pl_event_ref, sizeof(pl_event_ref));

#ifdef CA_DEBUG
    CaInfo("GCA: Info: APICaEventEnquiry()-> %X, event = 0x%X", status, event_ref->event_id);
#endif

  return (status);
}
/*CQ:867886: Introduced this API to cancel the content enquiry*/
/***************************************************************************************************************
 *  Function Name : APICaCancelContentEnquiry
 *  Description   : API to cancel the content enquiry of an event in between fetching purchase options
 *  Parameters    : event_ref: Pointer to the event reference for which the content enquiry needs to be
                    cancelled.
 *  Changes       :
 *  Returns       : Status of the cancel process.
                    OK: For Successful cancellation
                    NOT_OK: For Unsuccessful cancellation
                    GCA_INVALID_PARAMETERS: If the event ref is a NULL pointer
 *
 ***************************************************************************************************************/
GCA_STATUS APICaCancelContentEnquiry(const DVB_EVENT_REF* event_ref)
{
    GCA_STATUS status = NOT_OK;
    CA_PL_CANCEL_CONTENT_ENQUIRY payload;

    if(event_ref != NULL)
    {
        memcpy(&payload.event_ref,event_ref,sizeof(DVB_EVENT_REF));

        status = CaOsEventSendToCasm(CA_EV_CANCEL_CONTENT_ENQUIRY, &payload, sizeof(payload));
        (status != GCA_OK)?(status = NOT_OK):(status = OK);
    }
    else
    {
        status = GCA_INVALID_PARAMETERS;
    }
    return status;
}
/***************************************************************************************************************
 *
 *  Function Name : APICaContentEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ***************************************************************************************************************/
GCA_STATUS APICaContentEnquiry(TAG xconnection, const DVB_EVENT_REF* event_ref, UBYTE* purchase_bundle)
{
     GCA_STATUS status = NOT_OK;
     CA_PL_CONTENT_ENQUIRY payload;
     HANDLE memory_tag;
     UBYTE* mem_purchase_bundle;

     payload.connection = xconnection;
     memcpy(&payload.event_ref, event_ref, sizeof(DVB_EVENT_REF));
     memory_tag = CORE_MAlloc(CASM_MAX_PURCHASE_BUNDLE_SIZE);
     if(memory_tag != NULL)
     {
        mem_purchase_bundle = (UBYTE *)CORE_MLock((const HANDLE) memory_tag);
        if(mem_purchase_bundle != NULL)
        {
            memcpy(mem_purchase_bundle, purchase_bundle, CASM_MAX_PURCHASE_BUNDLE_SIZE);
            CORE_MUnlock((const HANDLE)memory_tag);
            payload.purchase_bundle_tag = (TAG)memory_tag;
            status = CaOsEventSendToCasm(CA_EV_CONTENT_ENQUIRY, &payload, sizeof(payload));
        }
        else
        {
            CORE_MFree((const HANDLE)memory_tag);
        }
     }

     return status;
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
GCA_STATUS APICaEventGetFirstPurchaseOption(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, ULONG *problem, void *extra_info)
{
  GCA_STATUS status;
  CA_EXTRA_PURCHASE_OPTION_DETAIL local_extra_info = {0};
  CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL local_extra_general_info = {0};

  if (extra_info == NULL)
  {
    status = CaPpvEventGetFirstPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, problem, NULL);
  }
  else
  {
    status = CaPpvEventGetFirstPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, problem, &local_extra_general_info);

    local_extra_info.expiration_date = local_extra_general_info.expiration_date;
    local_extra_info.rent_duration = local_extra_general_info.rent_duration;
    local_extra_info.end_of_blackout = local_extra_general_info.end_of_blackout;
    local_extra_info.purchase_method = local_extra_general_info.purchase_method;
    local_extra_info.stream_types = local_extra_general_info.stream_types;
    local_extra_info.no_of_components = local_extra_general_info.no_of_components;
    local_extra_info.price_type = local_extra_general_info.price_type;

    memcpy(extra_info, &local_extra_info, sizeof(CA_EXTRA_PURCHASE_OPTION_DETAIL));
  }

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEventGetFirstPurchaseOption()->0x%X event = 0x%X tag = 0x%X type = 0x%X status = 0x%X problem = 0x%X  price = %s",
          status,
          event_ref->event_id,
          *option_tag,
          *ent_type,
          *ent_status,
          *problem,
          price->buffer);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaEventGetFirstPurchaseOptionEx
 *  Description   : To get first purchase option details, this is extended version of
 *                          APICaEventGetFirstPurchaseOption
 *
 *  Parameters    :
 *      const DVB_EVENT_REF *    IN    - event reference
 *      TAG *                               OUT - Option tag to purchase
 *      UBYTE *                            OUT - Entitlement type
 *      UBYTE *                            OUT - Entitlement status
 *      CA_DATA *                       OUT - Price information
 *      ULONG *                           OUT - Problems
 *      void *                               OUT - Extra purchase option details
 *  Changes       :
 *  Returns       :
 *      GCA_OK_NO_MORE_OPTIONS_AVAILABLE
 *      GCA_OK_MORE_OPTIONS_AVAILABLE
 *      GCA_ACTION_FAILED
 *      GCA_INVALID_PARAMETERS
 *      GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaEventGetFirstPurchaseOptionEx(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, ULONG *problem, void *extra_info)
{
  GCA_STATUS status;
  CA_EXTRA_PURCHASE_OPTION_DETAIL_EX local_extra_info = {0};
  CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL local_extra_general_info = {0};

  if (extra_info == NULL)
  {
      status = CaPpvEventGetFirstPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, problem, NULL);
  }
  else
  {
      status = CaPpvEventGetFirstPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, problem, &local_extra_general_info);

      local_extra_info.expiration_date = local_extra_general_info.expiration_date;
      local_extra_info.rent_duration = local_extra_general_info.rent_duration;
      local_extra_info.end_of_blackout = local_extra_general_info.end_of_blackout;
      local_extra_info.purchase_method = local_extra_general_info.purchase_method;
      local_extra_info.stream_types = local_extra_general_info.stream_types;
      local_extra_info.ca_service_id = local_extra_general_info.ca_service_id;
      local_extra_info.no_of_components = local_extra_general_info.no_of_components;
      local_extra_info.price_type = local_extra_general_info.price_type;

      memcpy(extra_info, &local_extra_info, sizeof(CA_EXTRA_PURCHASE_OPTION_DETAIL_EX));
  }


#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEventGetFirstPurchaseOptionEx()->0x%X event = 0x%X tag = 0x%X type = 0x%X status = 0x%X problem = 0x%X  price = %s",
          status,
          event_ref->event_id,
          *option_tag,
          *ent_type,
          *ent_status,
          *problem,
          price->buffer);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaEventGetFirstPurchaseOptionByType
 *  Description   : To get first purchase option details, this is extended version of
 *                          APICaEventGetFirstPurchaseOptionEx
 *
 *  Parameters    :
 *      const DVB_EVENT_REF *    IN    - event reference
 *      TAG *                               OUT - Option tag to purchase
 *      UBYTE *                            OUT - Entitlement type
 *      UBYTE *                            OUT - Entitlement status
 *      CA_DATA *                       OUT - Price information
 *      ULONG *                           OUT - Problems
 *        UBYTE                      IN       - extra_info_type
 *      void *                               OUT - Extra purchase option details
 *  Changes       :
 *  Returns       :
 *      GCA_OK_NO_MORE_OPTIONS_AVAILABLE
 *      GCA_OK_MORE_OPTIONS_AVAILABLE
 *      GCA_ACTION_FAILED
 *      GCA_INVALID_PARAMETERS
 *      GCA_NOT_SUPPORTED
 *
 ******************************************************************************/

GCA_STATUS APICaEventGetFirstPurchaseOptionByType(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, ULONG *problem, UBYTE extra_info_type, void *extra_info)
{
  GCA_STATUS status;
  CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL local_extra_general_info = {0};

  if (extra_info == NULL)
  {
    status = CaPpvEventGetFirstPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, problem, NULL);
  }
  else
  {
    status = CaPpvEventGetFirstPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, problem, &local_extra_general_info);

    switch (extra_info_type)
    {
      case TYPE_EXTRA_PURCHASE_OPTION_DATA_OPPV:
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->expiration_date = local_extra_general_info.expiration_date;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->rent_duration = local_extra_general_info.rent_duration;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->end_of_blackout = local_extra_general_info.end_of_blackout;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->stream_types = local_extra_general_info.stream_types;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->series_slot_id = local_extra_general_info.series_slot_id;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->no_of_components = local_extra_general_info.no_of_components;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->price_type = local_extra_general_info.price_type;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->threshold_exceeded = local_extra_general_info.threshold_exceeded;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->ppv_slot_table_almost_full = local_extra_general_info.ppv_slot_table_almost_full;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->entitlement_location = local_extra_general_info.entitlement_location;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->entitlement_slot_number = local_extra_general_info.entitlement_slot_number;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->oppv_expiration_date = local_extra_general_info.oppv_expiration_date;
        break;

      case TYPE_EXTRA_PURCHASE_OPTION_DATA_TPPV:
          ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->expiration_date = local_extra_general_info.expiration_date;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->rent_duration = local_extra_general_info.rent_duration;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->end_of_blackout = local_extra_general_info.end_of_blackout;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->stream_types = local_extra_general_info.stream_types;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->series_slot_id = local_extra_general_info.series_slot_id;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->no_of_components = local_extra_general_info.no_of_components;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->price_type = local_extra_general_info.price_type;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->threshold_exceeded = local_extra_general_info.threshold_exceeded;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->ppv_slot_table_almost_full = local_extra_general_info.ppv_slot_table_almost_full;
        break;

      case TYPE_EXTRA_PURCHASE_OPTION_DATA_MPPV:
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->expiration_date = local_extra_general_info.expiration_date;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->rent_duration = local_extra_general_info.rent_duration;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->end_of_blackout = local_extra_general_info.end_of_blackout;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->stream_types = local_extra_general_info.stream_types;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->no_of_components = local_extra_general_info.no_of_components;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->price_type = local_extra_general_info.price_type;
        break;

      default:
      case TYPE_EXTRA_PURCHASE_OPTION_DATA:
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->expiration_date = local_extra_general_info.expiration_date;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->rent_duration = local_extra_general_info.rent_duration;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->end_of_blackout = local_extra_general_info.end_of_blackout;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->stream_types = local_extra_general_info.stream_types;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->no_of_components = local_extra_general_info.no_of_components;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->price_type = local_extra_general_info.price_type;
        break;
    }
  }

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEventGetFirstPurchaseOptionByType()->0x%X event = 0x%X tag = 0x%X type = 0x%X status = 0x%X problem = 0x%X  info type = 0x%X price = %s",
          status,
          event_ref->event_id,
          *option_tag,
          *ent_type,
          *ent_status,
          *problem,
          extra_info_type,
          price->buffer);
#endif

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : APICaEventGetFirstPurchaseOptionByTypeEx
 *  Description   : To get first purchase option details along with FED, this is extended version of
 *                  APICaEventGetFirstPurchaseOptionByType.( Disclaimer : This function
 *                  needs to be used only for  type : TYPE_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA)
 *
 *  Parameters    :
 *   const DVB_EVENT_REF *    IN  - event reference
 *   TAG *                    OUT - Option tag to purchase
 *   UBYTE *                  OUT - Entitlement type
 *   UBYTE *                  OUT - Entitlement status
 *   CA_DATA *                OUT - Price information
 *   UBYTE                    IN  - extra_info_type
 *   void *                   OUT - Extra purchase option details
 *  Changes       :           None
 *  Returns       :
 *      GCA_OK_NO_MORE_OPTIONS_AVAILABLE
 *      GCA_OK_MORE_OPTIONS_AVAILABLE
 *      GCA_ACTION_FAILED
 *      GCA_INVALID_PARAMETERS
 *      GCA_NOT_SUPPORTED
 *
 ******************************************************************************/

GCA_STATUS APICaEventGetFirstPurchaseOptionByTypeEx(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, UBYTE extra_info_type, void *extra_info)
{
    GCA_STATUS status;
    CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL local_extra_general_info = {0};
    ULONG problem = 0; /* NOT USED. But required to match function signature */

    if (extra_info == NULL)
    {
        status = CaPpvEventGetFirstPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, &problem, NULL);
    }
    else
    {
        status = CaPpvEventGetFirstPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, &problem, &local_extra_general_info);

        switch (extra_info_type)
        {

            case TYPE_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA:
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->expiration_date = local_extra_general_info.expiration_date;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->rent_duration = local_extra_general_info.rent_duration;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->end_of_blackout = local_extra_general_info.end_of_blackout;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->stream_types = local_extra_general_info.stream_types;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->series_slot_id = local_extra_general_info.series_slot_id;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->no_of_components = local_extra_general_info.no_of_components;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->price_type = local_extra_general_info.price_type;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->threshold_exceeded = local_extra_general_info.threshold_exceeded;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->ppv_slot_table_almost_full = local_extra_general_info.ppv_slot_table_almost_full;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->entitlement_location = local_extra_general_info.entitlement_location;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->entitlement_slot_number = local_extra_general_info.entitlement_slot_number;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->oppv_expiration_date = local_extra_general_info.oppv_expiration_date;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->final_expiry_date = local_extra_general_info.final_expiry_date;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->rating = local_extra_general_info.rating;
              (void)memcpy(((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->problem, (void *)local_extra_general_info.problem, CA_MAX_NUM_PROBLEM_BYTES);
#ifdef CA_DEBUG
                CaInfo("GCA: Info: APICaEventGetFirstPurchaseOptionByTypeEx()final_expiry_date [%lu] problem[0] [0x%x] problem[1] [0x%x] problem[2] [0x%x] problem[3] [0x%x]",
                ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->final_expiry_date,
                ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->problem[0],
                ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->problem[1],
                ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->problem[2],
                ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->problem[3]);
#endif
            break;

            default:
                 /*This is for future use*/
            break;
        }
    }

#ifdef CA_DEBUG
    CaInfo("GCA: Info: APICaEventGetFirstPurchaseOptionByTypeEx()->0x%X event = 0x%X tag = 0x%X type = 0x%X status = 0x%X info type = 0x%X price = %s FED =%lu OPPV Exp = %lu Expiration =%lu", status,
           event_ref->event_id,
           *option_tag,
           *ent_type,
           *ent_status,
           extra_info_type,
           price->buffer,
           local_extra_general_info.final_expiry_date,
           local_extra_general_info.oppv_expiration_date,
           local_extra_general_info.expiration_date);
#endif

    return (status);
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
GCA_STATUS APICaEventGetNextPurchaseOption(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, ULONG *problem, void *extra_info)
{
  GCA_STATUS status;
  CA_EXTRA_PURCHASE_OPTION_DETAIL local_extra_info = {0};
  CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL local_extra_general_info = {0};

  if (extra_info == NULL)
  {
    status = CaPpvEventGetNextPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, problem, NULL);
  }
  else
  {
    status = CaPpvEventGetNextPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, problem, &local_extra_general_info);

    local_extra_info.expiration_date = local_extra_general_info.expiration_date;
    local_extra_info.rent_duration = local_extra_general_info.rent_duration;
    local_extra_info.end_of_blackout = local_extra_general_info.end_of_blackout;
    local_extra_info.purchase_method = local_extra_general_info.purchase_method;
    local_extra_info.stream_types = local_extra_general_info.stream_types;
    local_extra_info.no_of_components = local_extra_general_info.no_of_components;
    local_extra_info.price_type = local_extra_general_info.price_type;

    memcpy(extra_info, &local_extra_info, sizeof(CA_EXTRA_PURCHASE_OPTION_DETAIL));
  }

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEventGetNextPurchaseOption()->0x%X event = 0x%X tag = 0x%X type = 0x%X status = 0x%X problem = 0x%X price = %s",
          status,
          event_ref->event_id,
          *option_tag,
          *ent_type,
          *ent_status,
          *problem,
          price->buffer);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaEventGetNextPurchaseOptionEx
 *  Description   : To get next purchase option details, this is extended version of
 *                          APICaEventGetNextPurchaseOption
 *
 *  Parameters    :
 *      const DVB_EVENT_REF *    IN    - event reference
 *      TAG *                               OUT - Option tag to purchase
 *      UBYTE *                            OUT - Entitlement type
 *      UBYTE *                            OUT - Entitlement status
 *      CA_DATA *                       OUT - Price information
 *      ULONG *                           OUT - Problems
 *      void *                               OUT - Extra purchase option details
 *  Changes       :
 *  Returns       :
 *      GCA_OK_NO_MORE_OPTIONS_AVAILABLE
 *      GCA_OK_MORE_OPTIONS_AVAILABLE
 *      GCA_ACTION_FAILED
 *      GCA_INVALID_PARAMETERS
 *      GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaEventGetNextPurchaseOptionEx(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, ULONG *problem, void *extra_info)
{
  GCA_STATUS status;
  CA_EXTRA_PURCHASE_OPTION_DETAIL_EX local_extra_info = {0};
  CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL local_extra_general_info = {0};

  if (extra_info == NULL)
  {
      status = CaPpvEventGetNextPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, problem, NULL);
  }
  else
  {
      status = CaPpvEventGetNextPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, problem, &local_extra_general_info);

      local_extra_info.expiration_date = local_extra_general_info.expiration_date;
      local_extra_info.rent_duration = local_extra_general_info.rent_duration;
      local_extra_info.end_of_blackout = local_extra_general_info.end_of_blackout;
      local_extra_info.purchase_method = local_extra_general_info.purchase_method;
      local_extra_info.stream_types = local_extra_general_info.stream_types;
      local_extra_info.ca_service_id = local_extra_general_info.ca_service_id;
      local_extra_info.no_of_components = local_extra_general_info.no_of_components;
      local_extra_info.price_type = local_extra_general_info.price_type;

      (void)memcpy(extra_info, &local_extra_info, sizeof(CA_EXTRA_PURCHASE_OPTION_DETAIL_EX));
  }


#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEventGetNextPurchaseOptionEx()->0x%X event = 0x%X tag = 0x%X type = 0x%X status = 0x%X problem = 0x%X  price = %s",
          status,
          event_ref->event_id,
          *option_tag,
          *ent_type,
          *ent_status,
          *problem,
          price->buffer);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaEventGetNextPurchaseOptionByType
 *  Description   : To get next purchase option details, this is extended version of
 *                          APICaEventGetNextPurchaseOptionEx
 *
 *  Parameters    :
 *      const DVB_EVENT_REF *    IN    - event reference
 *      TAG *                               OUT - Option tag to purchase
 *      UBYTE *                            OUT - Entitlement type
 *      UBYTE *                            OUT - Entitlement status
 *      CA_DATA *                       OUT - Price information
 *      ULONG *                           OUT - Problems
 *        UBYTE                             IN - extra_info_type
 *      void *                               OUT - Extra purchase option details
 *  Changes       :
 *  Returns       :
 *      GCA_OK_NO_MORE_OPTIONS_AVAILABLE
 *      GCA_OK_MORE_OPTIONS_AVAILABLE
 *      GCA_ACTION_FAILED
 *      GCA_INVALID_PARAMETERS
 *      GCA_NOT_SUPPORTED
 *
 ******************************************************************************/

GCA_STATUS APICaEventGetNextPurchaseOptionByType(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, ULONG *problem, UBYTE extra_info_type, void *extra_info)
{
  GCA_STATUS status;
  CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL local_extra_general_info = {0};

  if (extra_info == NULL)
  {
    status = CaPpvEventGetNextPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, problem, NULL);
  }
  else
  {
    status = CaPpvEventGetNextPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, problem, &local_extra_general_info);

    switch (extra_info_type)
    {
      case TYPE_EXTRA_PURCHASE_OPTION_DATA_OPPV:
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->expiration_date = local_extra_general_info.expiration_date;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->rent_duration = local_extra_general_info.rent_duration;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->end_of_blackout = local_extra_general_info.end_of_blackout;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->stream_types = local_extra_general_info.stream_types;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->series_slot_id = local_extra_general_info.series_slot_id;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->no_of_components = local_extra_general_info.no_of_components;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->price_type = local_extra_general_info.price_type;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->threshold_exceeded = local_extra_general_info.threshold_exceeded;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->ppv_slot_table_almost_full = local_extra_general_info.ppv_slot_table_almost_full;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->entitlement_location = local_extra_general_info.entitlement_location;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->entitlement_slot_number = local_extra_general_info.entitlement_slot_number;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV*)extra_info)->oppv_expiration_date = local_extra_general_info.oppv_expiration_date;
        break;

      case TYPE_EXTRA_PURCHASE_OPTION_DATA_TPPV:
          ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->expiration_date = local_extra_general_info.expiration_date;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->rent_duration = local_extra_general_info.rent_duration;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->end_of_blackout = local_extra_general_info.end_of_blackout;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->stream_types = local_extra_general_info.stream_types;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->series_slot_id = local_extra_general_info.series_slot_id;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->no_of_components = local_extra_general_info.no_of_components;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->price_type = local_extra_general_info.price_type;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->threshold_exceeded = local_extra_general_info.threshold_exceeded;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV*)extra_info)->ppv_slot_table_almost_full = local_extra_general_info.ppv_slot_table_almost_full;
        break;

      case TYPE_EXTRA_PURCHASE_OPTION_DATA_MPPV:
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->expiration_date = local_extra_general_info.expiration_date;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->rent_duration = local_extra_general_info.rent_duration;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->end_of_blackout = local_extra_general_info.end_of_blackout;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->stream_types = local_extra_general_info.stream_types;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->no_of_components = local_extra_general_info.no_of_components;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL_EX*)extra_info)->price_type = local_extra_general_info.price_type;
        break;

      default:
      case TYPE_EXTRA_PURCHASE_OPTION_DATA:
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->expiration_date = local_extra_general_info.expiration_date;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->rent_duration = local_extra_general_info.rent_duration;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->end_of_blackout = local_extra_general_info.end_of_blackout;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->stream_types = local_extra_general_info.stream_types;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->no_of_components = local_extra_general_info.no_of_components;
        ((CA_EXTRA_PURCHASE_OPTION_DETAIL*)extra_info)->price_type = local_extra_general_info.price_type;
        break;
    }
  }

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEventGetNextPurchaseOptionByType()->0x%X event = 0x%X tag = 0x%X type = 0x%X status = 0x%X problem = 0x%X  info type = 0x%X price = %s",
          status,
          event_ref->event_id,
          *option_tag,
          *ent_type,
          *ent_status,
          *problem,
          extra_info_type,
          price->buffer);
#endif

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : APICaEventGetNextPurchaseOptionByTypeEx
 *  Description   : To get next purchase option details along with FED, this is extended version of
 *                  APICaEventGetNextPurchaseOptionByType ( Disclaimer : This function
 *                  needs to be used only for  type : TYPE_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA).
 *
 *  Parameters    :
 *   const DVB_EVENT_REF *    IN  - event reference
 *   TAG *                    OUT - Option tag to purchase
 *   UBYTE *                  OUT - Entitlement type
 *   UBYTE *                  OUT - Entitlement status
 *   CA_DATA *                OUT - Price information
 *   UBYTE                    IN  - extra_info_type
 *   void *                   OUT - Extra purchase option details
 *  Changes       :         None
 *  Returns       :
 *      GCA_OK_NO_MORE_OPTIONS_AVAILABLE
 *      GCA_OK_MORE_OPTIONS_AVAILABLE
 *      GCA_ACTION_FAILED
 *      GCA_INVALID_PARAMETERS
 *      GCA_NOT_SUPPORTED
 *
 ******************************************************************************/

GCA_STATUS APICaEventGetNextPurchaseOptionByTypeEx(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *ent_type, UBYTE *ent_status, CA_DATA *price, UBYTE extra_info_type, void *extra_info)
{
    GCA_STATUS status;
    CA_EXTRA_PURCHASE_OPTION_DETAIL_GENERAL local_extra_general_info = {0};
    ULONG problem = 0; /* NOT USED. But required to match function signature */

    if (extra_info == NULL)
    {
        status = CaPpvEventGetNextPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, &problem, NULL);
    }
    else
    {
        status = CaPpvEventGetNextPurchaseOption(event_ref, option_tag, ent_type, ent_status, price, &problem, &local_extra_general_info);

        switch (extra_info_type)
        {

            case TYPE_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA:
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->expiration_date = local_extra_general_info.expiration_date;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->rent_duration = local_extra_general_info.rent_duration;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->end_of_blackout = local_extra_general_info.end_of_blackout;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->stream_types = local_extra_general_info.stream_types;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->series_slot_id = local_extra_general_info.series_slot_id;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->no_of_components = local_extra_general_info.no_of_components;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->price_type = local_extra_general_info.price_type;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->threshold_exceeded = local_extra_general_info.threshold_exceeded;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->ppv_slot_table_almost_full = local_extra_general_info.ppv_slot_table_almost_full;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->entitlement_location = local_extra_general_info.entitlement_location;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->entitlement_slot_number = local_extra_general_info.entitlement_slot_number;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->oppv_expiration_date = local_extra_general_info.oppv_expiration_date;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->final_expiry_date = local_extra_general_info.final_expiry_date;
              ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->rating = local_extra_general_info.rating;
              (void)memcpy(((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->problem, (void *)local_extra_general_info.problem, CA_MAX_NUM_PROBLEM_BYTES);
#ifdef CA_DEBUG
            CaInfo("GCA: Info: APICaEventGetNextPurchaseOptionByTypeEx()final_expiry_date [%lu] problem[0] [0x%x] problem[1] [0x%x] problem[2] [0x%x] problem[3] [0x%x]",
            ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->final_expiry_date,
            ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->problem[0],
            ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->problem[1],
            ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->problem[2],
            ((CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA*)extra_info)->problem[3]);
#endif
            break;

            default:
                 /*This is for future use*/
            break;
        }

    }

#ifdef CA_DEBUG
    CaInfo("GCA: Info: APICaEventGetNextPurchaseOptionByTypeEx()->0x%X event = 0x%X tag = 0x%X type = 0x%X status = 0x%X info type = 0x%X price = %s, FED = %lu OPPV Exp = %lu Expiration =%lu",
           status,
           event_ref->event_id,
           *option_tag,
           *ent_type,
           *ent_status,
           extra_info_type,
           price->buffer,
           local_extra_general_info.final_expiry_date,
           local_extra_general_info.oppv_expiration_date,
           local_extra_general_info.expiration_date);
#endif

    return (status);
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
GCA_STATUS APICaEventPurchase(const DVB_EVENT_REF *event_ref, TAG option_tag, TAG *account_tag, ULONG *problem, void *extra_info)
{
  GCA_STATUS status;

  status = CaPpvEventPurchase(event_ref, option_tag, account_tag, problem, extra_info);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEventPurchase()->0x%X event = 0x%X tag = 0x%X acc_tag = 0x%X problem = 0x%X",
          status,
          event_ref->event_id,
          option_tag,
          *account_tag,
          *problem);
#endif

  return (status);
}

/* CQ989672-HEP Implementation */
/*******************************************************************************
 *
 *  Function Name : APICaEventPurchaseEx
 *  Description   : This API initiates the purchase request hep or IPPV
 *
 *  Parameters    : event_ref           event reference for the purchase
                    option_tag          options for the purchase
                    ca_purchase_data    offer id and purchase type details for both normal IPPV and HEP
 *  Changes       : None
 *  Returns       : INVALID_PARAMETER
                    GCA_OK
 *
 ******************************************************************************/

GCA_STATUS APICaEventPurchaseEx(const DVB_EVENT_REF *event_ref, TAG option_tag, CA_PURCHASE_INFO *ca_purchase_data)
{
    GCA_STATUS status = INVALID_PARAMETER;

    if(event_ref != NULL && ca_purchase_data != NULL)
    {
        status = PpvOptionsPurchaseOptionEx(event_ref, option_tag, ca_purchase_data);

#ifdef CA_DEBUG
        CaInfo("GCA: Info: APICaEventPurchaseEx()->0x%X event = 0x%X tag = 0x%X",
              status,
              event_ref->event_id,
              option_tag);
#endif
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APICaActionRequestPurchaseData
 *  Description   : This API set the Asset price to Verifier to update
                    cumulative Spending Limit
 *
 *  Parameters    : [IN] param: purchase_req structure which contains price and
                    offer ID details

 *  Changes       : None
 *  Returns       : GCA_INVALID_PARAMETERS: If invalid params passed
                    GCA_MEMORY_UNAVAILABLE: If memory allocation failed
                    GCA_OK: If this API succeeded to post to camtask
 *
 ******************************************************************************/
GCA_STATUS APICaActionRequestPurchaseData(CA_PURCHASE_DATA_REQ *purchase_req)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
#ifdef PULL_EMM
    CA_PURCHASE_DATA_REQ_PL payload;
    UBYTE *price_str = NULL;
    HANDLE memory_tag=NULL;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APICaActionRequestPurchaseData","Entry"));
    if((NULL != purchase_req) && (NULL != purchase_req->price) && (purchase_req->price_length > 0))
    {
        payload.req_type = CA_PURCHASE_REQ_TYPE_UPDATE_CUMULATIVE_BALANCE;
        payload.offer_id = purchase_req->offer_id;
        memory_tag = CORE_MAlloc(purchase_req->price_length);
        if(NULL != memory_tag)
        {
            price_str = (UBYTE *)CORE_MLock((const HANDLE) memory_tag);
            if(price_str != NULL)
            {
                memcpy(price_str, purchase_req->price, purchase_req->price_length);
                CORE_MUnlock((const HANDLE)memory_tag);
                payload.price_tag = memory_tag;
                status = CaOsEventSendToCasm(CA_EV_ACTION_PURCHASE_DATA, &payload, sizeof(payload));
            }

            if(GCA_OK != status)
            {
                CORE_MFree((const HANDLE)payload.price_tag);
            }
        }
        else
        {
            status = GCA_MEMORY_UNAVAILABLE;
        }
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APICaActionRequestPurchaseData",
            "Post event to casm task = %d", status));
    }
#endif /* PULL_EMM */
    return (status);
}
/*******************************************************************************
 *
 *  Function Name : APICASetContentViewStatus
 *  Description   : This API initiates the Content View Status
 *
 *  Parameters    : purchase_receipt   Purchase receipt

                    purchase_receipt_len    length of the purchase receipt

 *  Changes       : None
 *  Returns       : INVALID_PARAMETER
                    GCA_OK
 *
 ******************************************************************************/

GCA_STATUS APICASetContentViewStatus(ULONG offer_id, UBYTE no_of_params,
                                HEP_METADATA_TAG_VALUE *pHep_metadata_info)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;
#ifdef HEP_BILL_ON_VIEW_USED
    if (no_of_params > 0)
    {
        if (NULL != (pHep_metadata_info->value))
        {
            status = HEPSendViewStatusReport(offer_id, no_of_params, pHep_metadata_info);
        }
        else
        {
            status = GCA_INVALID_PARAMETERS;
        }
    }
    else
    {
        status = GCA_INVALID_PARAMETERS;
    }
#endif
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaGetPurchaseHistory
 *  Description   :This API initiates the purchase history request
 *
 *  Parameters    : history_request     filter info for the history request
                    history_handle      handle for the history request
 *  Changes       : None
 *  Returns       : INVALID_PARAMETER
                    GCA_OK
 *
 ******************************************************************************/

GCA_STATUS APICaGetPurchaseHistory(PURCHASE_HISTORY_REQUEST *history_request, ULONG *history_handle)
{
    GCA_STATUS status = INVALID_PARAMETER;

    if(history_request->filter != NULL && history_handle != NULL && history_request->filter_length > 0)
    {
        if(history_request->tag == HEADEND_PURCHASE_TAG)
        {
            status = GetPurchaseHistoryforHep(history_request, history_handle);
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaGetPurchaseHistoryData
 *  Description   : This API is used to get the purchase history data queried
 *
 *  Parameters    : history_handle                      handle for the history request
                    buffer                              buffer to fill the history data
                    purchase_history_buffer_size        size of the buffer
 *  Changes       : None
 *  Returns       : INVALID_PARAMETER
                    GCA_OK
 *
 ******************************************************************************/

GCA_STATUS APICaGetPurchaseHistoryData(ULONG history_handle, UBYTE *buffer, ULONG *purchase_history_buffer_size)
{
    GCA_STATUS status = INVALID_PARAMETER;

    if(buffer != NULL && history_handle != 0 && purchase_history_buffer_size != NULL)
    {
        status = GetPurchaseHistoryDataforHep(history_handle, buffer, purchase_history_buffer_size);
    }

    return (status);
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
GCA_STATUS APICaEventCancelPurchase(TAG account_tag)
{
  GCA_STATUS status;

  status = CaPpvEventCancelPurchase(account_tag);

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEventCancelPurchase()->0x%X acc_tag = 0x%X",
          status,
          account_tag);
#endif

  return (status);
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
GCA_STATUS APICaEventReadAccountSlotByTag(UBYTE account_slot_type, TAG account_tag, void *account_slot_data, void *extra_info)
{
  GCA_STATUS status;
  CA_EXTRA_ACCOUNT_SLOT_DATA_GENERAL local_extra_general_info = {0};

  if(extra_info == NULL)
  {
        status = CaPpvEventReadAccountSlotByTag(account_slot_type, account_tag, account_slot_data, NULL);
  }
  else
  {
        status = CaPpvEventReadAccountSlotByTag(account_slot_type, account_tag, account_slot_data, &local_extra_general_info);

      switch(account_slot_type)
      {
          case CA_ACCOUNT_SLOT_SUBSCRIPTION:
            ((CA_EXTRA_ACCOUNT_SLOT_DATA*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
            break;

          case CA_ACCOUNT_SLOT_PPV:
            ((CA_EXTRA_ACCOUNT_SLOT_DATA*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
            ((CA_EXTRA_ACCOUNT_SLOT_DATA*)extra_info)->purchase_date = local_extra_general_info.purchase_date;
            ((CA_EXTRA_ACCOUNT_SLOT_DATA*)extra_info)->cancellation_date = local_extra_general_info.cancellation_date;
            ((CA_EXTRA_ACCOUNT_SLOT_DATA*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
            break;

          case CA_ACCOUNT_SLOT_SERIES_ACCOUNT:
          default:
            break;
      }
  }

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaEventReadAccountSlotByTag()->0x%X type = 0x%X acc_tag = 0x%X",
          status,
          account_slot_type,
          account_tag);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaGetAccountSlotDataByTag
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaGetAccountSlotDataByTag(UBYTE account_slot_type, TAG account_tag, UBYTE *account_slot_data, ULONG *acc_slot_data_size)
{
	GCA_STATUS status;
	UBYTE uni_buffer[256];

	switch(account_slot_type)
	{

	  case CA_ACCOUNT_SLOT_PPV:

		/*Call to Jupiter to read Card slot*/

		if((status = CaApi_ReadCardSlot((int)account_tag, SLOT_IPPV, &uni_buffer[0])) == GCA_OK)
		{
		  *acc_slot_data_size = sizeof(IPPV_SLOT_DESCRIPTOR);
		  memcpy(account_slot_data,uni_buffer ,sizeof(IPPV_SLOT_DESCRIPTOR));
		}
		else
		{
			status = ConvertStatusJupiterToCore(status);
		}
		break;


	  case CA_ACCOUNT_SLOT_SERVICE_BITMAP_BLOCK:

		/*Call to Jupiter to read Card slot*/
		if((status = CaApi_ReadCardSlot((int)account_tag, SLOT_SERVICE_BITMAP_BLOCK, &uni_buffer[0])) == GCA_OK)
		{
		  *acc_slot_data_size = sizeof(CA_SERVICE_BITMAP_SLOT_DESCRIPTOR);
		  memcpy(account_slot_data,uni_buffer ,sizeof(CA_SERVICE_BITMAP_SLOT_DESCRIPTOR));
		}
		else
		{
			status = ConvertStatusJupiterToCore(status);
		}
		break;

	  case CA_ACCOUNT_SLOT_OPPV_TABLE:

		/*Call to Jupiter to read Card slot*/
		if((status = CaApi_ReadCardSlot((int)account_tag, SLOT_OPPV_ONLY, &uni_buffer[0])) == GCA_OK)
		{
		  *acc_slot_data_size = sizeof(SUBSCRIPTION_SLOT_DESCRIPTOR);
		  memcpy(account_slot_data,uni_buffer ,sizeof(SUBSCRIPTION_SLOT_DESCRIPTOR));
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


#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaGetAccountSlotDataByTag()->0x%X type = 0x%X acc_tag = 0x%X",
          status,
          account_slot_type,
          account_tag);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaReadCardSlot
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
GCA_STATUS APICaReadCardSlot(UBYTE account_slot_type, TAG account_tag, void *account_slot_data, UBYTE extra_info_type, void *extra_info)
{
  GCA_STATUS status;
  CA_EXTRA_ACCOUNT_SLOT_DATA_GENERAL local_extra_general_info = {0};

  if(extra_info == NULL)
  {
      status = CaPpvEventReadAccountSlotByTag(account_slot_type, account_tag, account_slot_data, NULL);
  }
  else
  {
      status = CaPpvEventReadAccountSlotByTag(account_slot_type, account_tag, account_slot_data, &local_extra_general_info);

      switch(account_slot_type)
      {
          case CA_ACCOUNT_SLOT_SUBSCRIPTION:
            ((CA_EXTRA_ACCOUNT_SLOT_DATA*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
            break;

          case CA_ACCOUNT_SLOT_PPV:
            if(extra_info_type == TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID)
            {
                ((CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
                ((CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID*)extra_info)->purchase_date = local_extra_general_info.purchase_date;
                ((CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID*)extra_info)->cancellation_date = local_extra_general_info.cancellation_date;
                ((CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
                ((CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID*)extra_info)->series_slot_id = local_extra_general_info.series_slot_id;
            }
            else
            {
                ((CA_EXTRA_ACCOUNT_SLOT_DATA*)extra_info)->purchase_method = local_extra_general_info.purchase_method;
                ((CA_EXTRA_ACCOUNT_SLOT_DATA*)extra_info)->purchase_date = local_extra_general_info.purchase_date;
                ((CA_EXTRA_ACCOUNT_SLOT_DATA*)extra_info)->cancellation_date = local_extra_general_info.cancellation_date;
                ((CA_EXTRA_ACCOUNT_SLOT_DATA*)extra_info)->ca_service_id = local_extra_general_info.ca_service_id;
            }
            break;

          case CA_ACCOUNT_SLOT_SERIES_ACCOUNT:
          default:
            break;
      }
  }

#ifdef CA_DEBUG
  CaInfo("GCA: Info: APICaReadCardSlot()->0x%X slot_type = 0x%X acc_tag = 0x%X type = 0x%X",
          status,
          account_slot_type,
          account_tag,
          extra_info_type);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaIsCurrentServiceScrambledEx
 *  Description   : This API call is to tell the application if the current
 *                  service is scrambled.
 *  Parameters    : scrambledStreams:Stream to be checked for scrambling
 *	                connection: xconnection
 *  Changes       :
 *  Returns       : A bitfield with bit 0 set if video is scrambled and
 *                                  bit 1 set if audio is scrambled.
 *                  The bitfields are defined by CA_STREAM_TYPE_***
 *                  definitions in ApiCaGen.h
 *
 ******************************************************************************/
/*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
GCA_STATUS APICaIsCurrentServiceScrambledEx(ULONG *scrambledStreams, TAG connection)
{
    GCA_STATUS status;

    status = isCurrentServiceScrambled(scrambledStreams,connection);

#ifdef CA_DEBUG
    CaInfo("GCA: Info: APICaIsServiceScrambled()->0x%X scrambledStreams = 0x%X",
          status,
          *scrambledStreams);
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICaIsCurrentServiceScrambled
 *  Description   : This API call is to tell the application if the current
 *                  service is scrambled.
 *  Parameters    : scrambledStreams :Stream to be checked for scrambling
*
 *  Changes       :
 *  Returns       : A bitfield with bit 0 set if video is scrambled and
 *                                  bit 1 set if audio is scrambled.
 *                  The bitfields are defined by CA_STREAM_TYPE_***
 *                  definitions in ApiCaGen.h
 *
 ******************************************************************************/
GCA_STATUS APICaIsCurrentServiceScrambled(ULONG *scrambledStreams)
{
    GCA_STATUS status;
	TAG connection;

	/*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
  	connection = (TAG)CORE_GetDefaultDecXconn();
    status = isCurrentServiceScrambled(scrambledStreams,connection);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICaGetPriceString
 *  Description   : Converts a token price to a price string using the currently
 *                  acquired currency table
 *  Parameters    : token_price - Price in tokens
 *                  price       - Pointer to a CA_DATA structure for storing the
 *                                price string
 *  Changes       :
 *  Returns       : GCA_OK if successful
 *
 ******************************************************************************/
GCA_STATUS APICaGetPriceString(ULONG token_price, CA_DATA *price_string)
{
    GCA_STATUS status;

    status = CurrencyUnitsToPriceString((USHORT)token_price, price_string);

#ifdef CA_DEBUG
    CaInfo("GCA: Info: APICaGetPriceString()->0x%X", status);
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICaGetCaSTBID
 *  Description   : Get the CA_STB_ID stored in the CASM
 *                :
 *  Parameters    : ca_stb_identity - pointer to the structure CA_STB_IDENTITY
 *  Changes       :
 *  Returns       : GCA_OK if successful
 *                : GCA_INVALID_PARAMETERS if NULL pointer passed in.
 *
 ******************************************************************************/
GCA_STATUS APICaGetCaSTBID(CA_STB_IDENTITY *ca_stb_identity)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    USHORT number_of_valid_bytes;

    if ( (ca_stb_identity != NULL) && (g_CA_STB_ID_ex.num_stb_digits != 0) )
    {
        if( !(g_CA_STB_ID_ex.num_stb_digits % 2) )
        {
            number_of_valid_bytes = (g_CA_STB_ID_ex.num_stb_digits)/2;
        }
        else
        {
            number_of_valid_bytes = (g_CA_STB_ID_ex.num_stb_digits / 2)+1;
        }

        memcpy(ca_stb_identity->CA_STB_ID, g_CA_STB_ID_ex.ca_stb_id, number_of_valid_bytes);
        ca_stb_identity->numOfDigits = g_CA_STB_ID_ex.num_stb_digits;

        status = GCA_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICaGetCaSTBIDEx
 *  Description   : Get the information regarding STB Id and CHIP ID
 *  Parameters    : ca_stb_identity_ex - pointer to the structure CA_STB_IDENTITY_EX
 *  Returns       : GCA_OK if successful
 *                : GCA_INVALID_PARAMETERS if NULL pointer passed in.
 *
 ******************************************************************************/
GCA_STATUS APICaGetCaSTBIDEx(CA_STB_IDENTITY_EX *ca_stb_identity_ex)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;

#ifdef ENABLE_IP_CLIENT_ONEWAY
    CaVgv_GetSTBID();
#endif/*ENABLE_IP_CLIENT_ONEWAY*/
    if (ca_stb_identity_ex != NULL)
    {
        *ca_stb_identity_ex = g_CA_STB_ID_ex;
#ifdef ENABLE_HEP_SUPPORT
        ProcessChipID(ca_stb_identity_ex);
#endif /* ENABLE_HEP_SUPPORT */
         status = GCA_OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICAGetSTBIdentity
 *  Description   : Get the information regarding STB Id and CHIP ID
 *  Parameters    : ca_stb_identity_info - pointer to the structure CA_STB_IDENTITY_INFO
 *  Returns       : GCA_OK if successful
 *                : GCA_INVALID_PARAMETERS if NULL pointer passed in.
 *
 ******************************************************************************/
GCA_STATUS APICAGetSTBIdentity(CA_STB_IDENTITY_INFO *ca_stb_identity_info)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;

    if (ca_stb_identity_info != NULL)
    {
        ca_stb_identity_info->ca_stb_identity_ex = g_CA_STB_ID_ex;
        ProcessStbChipID(ca_stb_identity_info);
        status = GCA_OK;
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : APICaSetBISSSessionWord
 *  Description   : Sets the BISS Session word to all the components of the given service
 *                :
 *  Parameters    : session_word - BISS Session WORD (48 Bits length)
 *                    event_ref     - Event Reference (event id is not considered currently)
 *                : connection   - Xconnection
 *  Changes       : None
 *  Returns       : GCA_OK if successful
 *                : NOT_OK if NULL pointer passed in or any failure.
 *
 ******************************************************************************/
GCA_STATUS APICaSetBISSSessionWord(UBYTE session_word[6],DVB_EVENT_REF event_ref,TAG connection)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;
#ifdef BISS_SUPPORT
    status = ApplyBISSSessionWord(session_word,&event_ref,connection);
#endif /*BISS_SUPPORT*/
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICaCheckSwSignature
 *  Description   : This will pass the FS-signed certificate to verifier
 *                :
 *  Parameters    : reason          - Identifies the type of data for signature check
 *                  data            - Pointer to data to check
 *                  data_length     - Length of data for signature check
 *                  Security_field  - Pointer to security data,which contains the signature
 *  Changes       : None
 *  Returns       : GCA_OK if successful
 *                : GCA_SIGNATURE_FAIL if Signature fail.
 *                : GCA_INVALID_PARAMETERS if Invalid Parameters supplied.
 *
 ******************************************************************************/
GCA_STATUS APICaCheckSwSignature(CA_SW_CHECK_REASON reason,
                                        UBYTE *data,
                                        ULONG data_length,
                                          UBYTE *security_field)
{
#ifdef APP_SIGN

    GCA_STATUS status   = GCA_SIGNATURE_FAIL;
    NDS_STATUS x_status = NOT_OK;

    x_status = X_CheckSwSignature((CHECK_REASON)reason,
                                    (NDS_BYTE *)data,
                                    (NDS_ULONG)data_length,
                                    (NDS_BYTE *)security_field);

    if (x_status == SIGNATURE_OK)
    {
        status = GCA_OK;
    }
    else if (x_status == PARAMETER_FAIL)
    {
        status = GCA_INVALID_PARAMETERS;
    }

    return status;

#else /*APP_SIGN*/

    return GCA_NOT_SUPPORTED;

#endif /*APP_SIGN*/
}

/*******************************************************************************
 *
 *  Function Name : APICaSetDefaultCurrencyTable
 *  Description   : Set default hard coded currency table to use when booted w/o RF.
 *                :
 *  Parameters    : default_cpt     - Byte array of default currency table section
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void APICaSetDefaultCurrencyTable(UBYTE *default_cpt, ULONG size)
{
    UBYTE *p_buff= NULL;

    do
    {
        /* Check Whether Memory was allocated earlier
        If allocated then free the memory so that we can start fresh again */
        if (f_default_price_tag != NULL)
        {
            CORE_MFree(f_default_price_tag);
        }

        f_default_price_tag = CORE_MAlloc(size);

        if(f_default_price_tag == NULL)
        {
#ifdef CA_DEBUG
            CaInfo("CORE_MAlloc() Failed Inside APICaSetDefaultCurrencyTable() for Size = %u ", size);
#endif
            break;
        }

        p_buff = (UBYTE*)CORE_MLock(f_default_price_tag);

        if(p_buff == NULL)
        {
            CORE_MFree(f_default_price_tag);
            f_default_price_tag = NULL;
#ifdef CA_DEBUG
            CaInfo("CORE_MLock() Failed Inside APICaSetDefaultCurrencyTable()");
#endif
            break;
        }

        memcpy(p_buff, default_cpt, size);
        CORE_MUnlock(f_default_price_tag);

    }while(FALSE);
}

/*******************************************************************************
 *
 *  Function Name : APICaGetInformation
 *  Description   : This function will pass the required
                    CA information to Application
 *                :
 *  Parameters    : ca_info: pointer to the buffer to be filled in
                             based on the CA INFO type passed by application
 *  Changes       : None
 *  Returns       : GCA_OK - if successful
 *                : GCA_ACTION_FAILED - if information is not available
 *                  GCA_INVALID_PARAMETERS - if NULL pointer is passsed
 ******************************************************************************/
GCA_STATUS APICaGetInformation(CA_INFO *ca_info)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    if(ca_info != NULL)
    {
        switch(ca_info->type)
        {
            case CA_INFO_TYPE_CURRENCY_ID:
                if(f_currency_info.currency_id != INVALID_CURRENCY_ID)
                {
                    ca_info->data.currency_id = f_currency_info.currency_id;
                    status = GCA_OK;
                }
                break;

            default:
                status = GCA_INVALID_PARAMETERS;
                break;
        }
    }
    else
    {
        status = GCA_INVALID_PARAMETERS;

    }

#ifdef CA_DEBUG
    CaInfo("GCA: Info: APICaGetInformation()-> status: 0x%X currency_id: 0x%X",
            status,
            f_currency_info.currency_id);
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICaRegisterOvertFingerprintCLUT
 *  Description   : This function will registers the CLUT for Overt FP display.
 *                :
 *
 *  Parameters    : overt_fp_clut - pointer to the CLUT.
 *                    fp_clut_color_depth - size of the CLUT
 *
 *  Changes       : None
 *
 *  Returns       : GCA_OK - if successful
 *                    GCA_INVALID_PARAMETERS - if NULL pointer is passsed
 ******************************************************************************/
GCA_STATUS APICaRegisterOvertFingerprintCLUT (const OSDYUVCOLOUR *overt_fp_clut, UBYTE fp_clut_color_depth)
{
    GCA_STATUS status;

    status = CaRegisterCLUT(overt_fp_clut, fp_clut_color_depth);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICaFormPriceString
 *  Description   : Form a price string with the price and currency that are
 *                  provided by EPG.
 *  Parameters    : price - IN - price value
 *                  currency_format - IN - pointer to a CA_PRICE_DISPLAY structure
 *                                      which provides currency format
 *                  price_str - IN/OUT - Pointer to a CA_DATA structure for storing
 *                                the price string
 *
 *  Changes       :
 *  Returns       : NOT_OK - if invalid parameter
 *                  GCA_OK - if successful
 *                  GCA_INVALID_PARAMETERS - if supplied buffer is too short
 *
 ******************************************************************************/
GCA_STATUS APICaFormPriceString(ULONG price, CA_PRICE_DISPLAY *currency_format, CA_DATA *price_str)
{
    GCA_STATUS status;

    status = GetPriceStr(price, price_str, currency_format);
#ifdef CA_DEBUG
    CaInfo("GCA: Info: APICaFormPriceString()->0x%X", status);
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APICaSetSafetyPreferences
 *  Description   : Called by the Application to set the maximum number of wrong
 *                  pin entry attempts and the locking duration of smart card
 *                  once the limit is reached.
 *
 *  Parameters    : num_of_tries
 *                  freeze_time
 *                  flag
 *  Changes       :
 *  Returns       : GCA_OK
 *
 ******************************************************************************/
GCA_STATUS APICaSetSafetyPreferences (USHORT flag,
                                      UBYTE max_wrong_attempts_allowed,
                                      USHORT freeze_time)
{
    GCA_STATUS status;

    status = CaSetSafetyPreferences(flag, max_wrong_attempts_allowed, freeze_time);
    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : APICaGetNumPinTriesLeft
 *  Description   : Called by the Application to get the number of wrong
 *                  pin entry attempts before the card is locked for the
 *                  specified duration of time.
 *
 *  Parameters    : num_wrong_attempts_left
 *
 *  Changes       :
 *  Returns       : GCA_OK
 *
 ******************************************************************************/
GCA_STATUS APICaGetNumPinTriesLeft (UBYTE *num_wrong_attempts_left)
{
    GCA_STATUS status;

    if ( num_wrong_attempts_left != NULL )
    {
        status = CaGetNumPinTriesLeft(num_wrong_attempts_left);
    }
    else
    {
        status = GCA_INVALID_PARAMETERS;
    }

    return ( status );
}


/********************************************************************************
 *
 *  Function Name : APICaControlClearModePermission
 *  Description   : Called by Application to control the ca clear mode viewing
 *                  permission. Allow viewing ignores the ca permission, thus
 *                  allowing user to view FTA content, while Use ca permission
 *                  considers it.
 *                  This api is used only when ca does not allow FTA viewing.
 *
 *  Parameters    : state
 *
 *  Returns       : None
 *
 *******************************************************************************/
void APICaControlClearModePermission (CA_CONTROL_CLEAR_MODE_VIEWING state)
{
#ifdef CA_DEBUG
    CaInfo("GCA: Info: APICaControlClearModePermission()");
#endif

    (void)CaSetControlClearModePermission(state, NULL, 0);
}

/********************************************************************************
 *
 *  Function Name : APICaControlClearModePermissionEx
 *  Description   : Called by Application to set the list of FTA services to allow viewing irrespective of the CA clear mode bit.
 *
 *  Parameters    : state
 *                  event_ref - list of FTA services.
 *                  no_of_services - list count
 *  Returns       : GCA_STATUS : GCA_OK on success,
 *                              others on failure
 *
 *******************************************************************************/
GCA_STATUS APICaControlClearModePermissionEx (CA_CONTROL_CLEAR_MODE_VIEWING state, DVB_EVENT_REF* event_ref, UBYTE no_of_services)
{
#ifdef CA_DEBUG
    CaInfo("GCA: Info: APICaControlClearModePermissionEx()");
#endif

    return CaSetControlClearModePermission(state, event_ref, no_of_services);
}

/*ULive00890931*/
/********************************************************************************
 *
 *  Function Name : APICalculateHash
 *  Description   : Called by the Application to calculate Hash
 *
 *  Input:        : *data                    - Data itself
 *                : data_len                 - Length of the data
 *                : *result                  - SHA hash result buffer
 *                                            (length of the buffer should be at least 20 bytes!!)
 *                : algorithm_type           - Type of the hashing algorithm
 *
 *  Output:       : *result                  - SHA hash result buffer
 *
 *  Returns       : GCA_STATUS
 *                  GCA_OK                   On success
 *
 *******************************************************************************/
GCA_STATUS APICalculateHash( UBYTE *data, ULONG data_len, UBYTE *result, HASH_ALGORITHM_TYPE algorithm_type )
{
    GCA_STATUS status = GCA_UNSPECIFIED;

    status = CaCalculateHash ( data, data_len, result, algorithm_type );

    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : APICaGetVerifierEventPayload
 *  Description   : Called by the Application to get the payload of the CA event which is of
 *                   variable length.
 *  Parameters     : event_id       : verifier event_id.
 *                   payload_handle : Handle for the payload that was received by application when
 *                                    event was posted.
 *                   buffer_size    : Size of data buffer allocated by application.
 *                   data_length    : Length of the actual data returned(in bytes).
 *                   data_buffer    : Buffer to the application buffer.
 *
 *  Changes       :
 *  Returns       : NOT_OK
 *                  GCA_OK
 *
 ******************************************************************************/
GCA_STATUS APICaGetVerifierEventPayload (ULONG event_id, ULONG payload_handle, ULONG buffer_size,
                                         ULONG *data_length, UBYTE *data_buffer)
{
    GCA_STATUS status = GCA_OK;
    ULONG ca_event_id = 0;
    ULONG copied_payload_length = 0;
    ULONG payload_length = 0;
    HANDLE payload_tag = NULL;
    UBYTE *payload_ptr = NULL;

    switch(event_id)
    {
        case EV_CA_EVENT_CHANGE_IN_CARD_DATA:
            ca_event_id = CA_EV_CHANGE_IN_CARD_DATA;
            break;

        default:
            break;
    }

    if((NULL != data_buffer) && (NULL != data_length) && (0 != ca_event_id))
    {
        status = CaApi_GetCaEventPayload(ca_event_id, payload_handle,(int)buffer_size, (int *)data_length, data_buffer);
        if(GCA_OK != status)
        {
            status = NOT_OK;
            CaAssert(CA_OS_JUPITER_GET_EVENT_ERROR);
        }
    }
    else if(0 != ca_event_id)
    {
        if(GCA_OK == CaApi_GetCaEventPayloadLength(ca_event_id, payload_handle, (int *)&payload_length))
        {
            if(0 != payload_length)
            {
                payload_tag = CORE_MAlloc(payload_length); /* Allocating the memory */
                if(NULL != payload_tag)
                {
                    payload_ptr = CORE_MLock(payload_tag); /* Locking the memory */
                    if(NULL != payload_ptr)
                    {
                        /*Retrieve the payload*/
                        if(GCA_OK != CaApi_GetCaEventPayload(ca_event_id, payload_handle, (int)payload_length, (int *)&copied_payload_length, payload_ptr))
                        {
                            CaAssert(CA_OS_JUPITER_GET_EVENT_ERROR);
                        }
                        CORE_MUnlock(payload_tag); /* Unlocking the memory */
                    }
                    else
                    {
                        CaAssert(CA_OS_MEMORY_ERROR);
                    }
                }
                else
                {
                    CaAssert(CA_OS_MEMORY_ERROR);
                }
                /*Free the payload memory if it was required*/
                if(payload_tag != NULL)
                {
                    CORE_MFree(payload_tag);
                }
            }
            else
            {
                CaAssert(CA_OS_NULL_PAYLOAD_ERROR);
            }
        }
        else
        {
            CaAssert(CA_OS_JUPITER_GET_PAYLOAD_ERROR);
        }
    }
    else
    {
#ifdef CA_DEBUG
        CaInfo("APICaGetVerifierEventPayload: Application passed wrong CASM event");
#endif
        status = NOT_OK;
    }
    return status;
}

/***************************************************************************************************
*
*  Function Name : APICaDrmGetDiagnosticParam
*  Description        Called by the Application to get the CADRM diagnostics data
*  param[in]          diagnostic_type             Type of the diagnostics.
*  param[out]        diagnostic_parameter    Actual CADRM diagnsotics data corresponding to dianostics type.
*
*  Return              GCA_OK
*                          NOT_OK, GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APICaDrmGetDiagnosticParam(CADRM_DIAGNOSTIC_TYPE diagnostic_type, CADRM_DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    GCA_STATUS status = GCA_OK;

    switch(diagnostic_type)
    {
        case CADRM_DIAGNOSTIC_TYPE_SAC_STATUS:
#ifdef ENABLE_DRMSAC_SUPPORT
            VGDRM_Support_GetSACStatus(diagnostic_parameter->sgw_sac_info);
#endif /* ENABLE_DRMSAC_SUPPORT */
        break;

        default:
            status = GCA_NOT_SUPPORTED;
        break;
    }
    return status;
}

#ifdef ENABLE_QR_CODE_SUPPORT
/***************************************************************************************************
*
*  Function Name : APICaGenerateQRCodeBM
*
****************************************************************************************************/
/*!
*  \brief               Called by the Application to generate the QR Code bitmap data.
*                       APP should allocate the memory for each and every member of
*                       the BITMAP_IMAGE structure pointer and should pass it as
*                       UBYTE* pointer.
*  \param[in]           *req_info      QR Code generate request informations.
*  \param[in]           *bm_image_buff Buffer for the bit map image.
*  \param[in]           data_size      Size of bitmap buffer allocated by application.
*  \param[in]           palette_size   Size of the palette
*
*  \return              GCA_OK
*                       NOT_OK
****************************************************************************************************/
GCA_STATUS APICaGenerateQRCodeBM
                            (QR_CODE_REQ_INFO *req_info,
                             UBYTE *bm_image_buff,
                             ULONG data_size,
                             UBYTE palette_size)
{
    GCA_STATUS status = NOT_OK;
    PL_CASM_QR_CODE_MSG casm_qr_code_payload;
    UBYTE option_number = 0;
    int subset_index = 0;
    int set_index = 0;
    BOOLEAN flag = FALSE;
    TAG payload_tag = NULL;
    ULONG payload_length = 0;

    CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICaGenerateQRCodeBM", "entry"));

    do
    {
        /* Validate the input parameters */
        status = QRCode_ValidateInputParams(
                                   req_info, bm_image_buff,
                                   data_size, palette_size);

        if(GCA_OK != status)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APICaGenerateQRCodeBM",
                      "QRCode_ValidateInputParams failed status = %d", status));
            break;
        }

        /* Validation of option_tag and event ref */
        if(NULL != req_info->req.purchase_info->purchase_option_tag)
        {
            /* validate the event ref and get the option set index */
            status = ValidateEventRefAndGetSetIndex(
                     &req_info->req.purchase_info->event_ref, &set_index);

            if(NOT_OK == status)
            {
                CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APICaGenerateQRCodeBM",
                        "ValidateEventRefAndGetSetIndex is failed status = %d", status));
                break;
            }
            /* validate the purchase option tag and get the subset index and option number */
            status = ValidateOptionTag(
                            req_info->req.purchase_info->purchase_option_tag,
                            &subset_index, &option_number);

            if(NOT_OK == status)
            {
                CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APICaGenerateQRCodeBM",
                          "ValidateOptionTag status = %d", status));
                break;
            }

            /* Get the payload tag and payload length of option set */
            GetOptionSetPayloadTagAndLength(set_index, (UBYTE)subset_index, option_number,
                                            &payload_tag, &payload_length);

            /* Validating the payload tag */
            if((NULL == payload_tag) || (0 == payload_length))
            {
                status = NOT_OK;
                CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APICaGenerateQRCodeBM",
                          "GetOptionSetPayloadTagAndLength is failed payload_tag = 0x%x, payload_length = %d",
                          payload_tag, payload_length));
                break;
            }
        }
        else
        {
            status = NOT_OK;
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APICaGenerateQRCodeBM",
                        "req_info->req.purchase_info->purchase_option_tag is NULL"));
            break;
        }

        /* memset the payload */
        memset(&casm_qr_code_payload, 0, sizeof(PL_CASM_QR_CODE_MSG));

        /* Filling the casm_qr_code_payload */
        casm_qr_code_payload.buffer         = bm_image_buff;
        casm_qr_code_payload.data_size      = data_size;
        casm_qr_code_payload.palette_size   = palette_size;
        casm_qr_code_payload.req_type       = req_info->req_type;
        casm_qr_code_payload.payload_length = payload_length;
        casm_qr_code_payload.payload_tag    = payload_tag;

        /* Post the CASM_EV_GENERATE_QR_CODE evevnt to casm task */
        status = (GCA_STATUS)SendCasmEvent(CASM_EV_GENERATE_QR_CODE,
                               (void*) &casm_qr_code_payload,
                               sizeof(PL_CASM_QR_CODE_MSG));
    } while(flag);

    CASM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICaGenerateQRCodeBM",
              "exit status = %d", status));

    return (status);
}
#endif /* ENABLE_QR_CODE_SUPPORT */


/***************************************************************************************************
*
*  Function Name : APIDRMGetDRMAStatus
*  Description        Called by the Application to get the DRMA status
*  param[in]          none
*  param[out]        drma_status - drma status.
*
*  Return              GCA_OK
*                         GCA_ACTION_FAILED,  GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMGetDRMAStatus(VGDRM_DRMA_STATUS *drma_status)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
    status = VGDRM_Support_GetDRMAStatus(drma_status);
#endif

    return status;
}

/***************************************************************************************************
*
*  Function Name : APIDRMGetActiveServices
*  Description        Called by the Application to get the Active Services
*  param[in]          none
*  param[out]        active_services - active services.
*
*  Return              GCA_OK
*                         GCA_ACTION_FAILED,  GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMGetActiveServices(VGDRM_ACTIVE_SERVICE *active_services)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

    CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIDRMGetActiveServices", "entry"));

    if(active_services != NULL)
    {
#ifdef ENABLE_DRMSAC_SUPPORT
        status = VGDRM_Support_GetActiveServices((ULONG *)active_services);

        if(status == OK)
        {
            status = GCA_OK;
        }
        else
        {
            status = GCA_GENERAL_FAILURE;
        }
#endif
    }
    else
    {
        status = GCA_INVALID_PARAMETERS;
    }

    CASM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIDRMGetActiveServices",
              "exit status = %d", status));
    return status;
}


/***************************************************************************************************
*
*  Function Name : APIDRMSetListenerProperties
*  Description        Called by the Application to set listener properties
*  param[in]          local_host - NULL terminated ASCII string in IPV4 format(x.x.x.x) representing local STB IP address.
*  param[in]          port_num  - port number to open the listener on.
*
*  Return              GCA_OK
*                         GCA_ACTION_FAILED,  GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMSetListenerProperties(UBYTE *local_host, USHORT port_num)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
    status = VGDRM_Support_SetListenerProperties(local_host, port_num);
#endif

    return status;
}

/***************************************************************************************************
*
*  Function Name    : APIDRMTriggerSACConnection
*  Description      : Called by the Application to get trigger the SAC connection.
*  param            : None
*
*  Return           :   GCA_OK
*                      GCA_ACTION_FAILED,  GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMTriggerSACConnection(void)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

#if defined(ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT) && defined(OCT_USED)
    /* Post an evet CASM. CASM will read SGW from CORE and updates to Verifier */
    status = (GCA_STATUS)SendCasmEvent(CA_EV_SET_SGW_ADDRESS, NULL, 0);
#endif /*ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT && OCT_USED*/

#ifdef CA_DEBUG
    CaInfo("GCA: Info:APIDRMTriggerSACConnection()-> %X", status);
#endif

    return status;
}

/***************************************************************************************************
*
*  Function Name : APIDRMGetDomainId
*  Description        Called by the Application to get domain id.
*  param[in & out]  domain_id_len  - length of domain id.
*  param[out]        domain_id  - NULL terminated ASCII string of length domain_id_len bytes.
*
*  Return              GCA_OK
*                         GCA_ACTION_FAILED,  GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMGetDomainId(UBYTE *domain_id, USHORT *domain_id_len)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
    status = VGDRM_Support_GetDomainId(domain_id, domain_id_len);
#endif

    return status;
}

/********************************************************************************
*
*  Function Name : APIDRMGetDRMDeviceId
*  Description   : This method returns the device id configured by the DRM Server.
*  param[in & out] device_id_len - length of device id.
*  param[out]      device_id     - NULL terminated ASCII string of length
*                                  VGDRM_DEVICE_ID_LENGTH bytes.
*
*  Return        : GCA_STATUS, GCA_OK - if fetching is successful.
*                              GCA_ACTION_FAILED - If error while fetching.
*                              GCA_NOT_SUPPORTED - If API not supported.
*********************************************************************************/
GCA_STATUS APIDRMGetDRMDeviceId(UBYTE *device_id, USHORT *device_id_len)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
    status = VGDRM_Support_GetDeviceId(device_id, device_id_len);
#endif

    return status;
}

/***************************************************************************************************
*
*  Function Name : APIDRMPerformOperation
*  Description        Called by the Application to perform DSAM activation/deactivation.
*  param[in]  dsam_operation  - dsam operation type.
*
*  Return              GCA_OK
*                         GCA_ACTION_FAILED,  GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMPerformOperation(CA_DSAM_OPERATION_TYPE dsam_operation)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

#ifdef ENABLE_DRMSAC_SUPPORT
    status = VGDRM_Support_PerformOperation(dsam_operation);
#endif

    return status;
}

/***************************************************************************************************
*
*  Function Name : APICaPerformVerifierOperation
*  Description
*  param[in]  -
*
*  Return              OK
*                      NOT_OK
****************************************************************************************************/
GCA_STATUS APICaGetExtDiagnosticData(UBYTE *input_data,
                                        		ULONG input_data_size,
                                        		UBYTE *output_data,
                                        		ULONG *output_data_size)
{
	GCA_STATUS status = NOT_OK;
	NDS_STATUS ver_status       = NOT_OK;
	UBYTE uni_buffer[256];
	ULONG uni_buffer_data_size =0;
	ULONG diag_string_length= 0 ;

	if((NULL != input_data) && (NULL != output_data))
    {
        uni_buffer_data_size = sizeof(uni_buffer);
		/* Call verifier interface to perform the necessary operation */
		ver_status = X_PerformVerifierOperation(VOP_GET_DIAGNOSTIC_DATA,
						   (NDS_UBYTE*)input_data,
						   (NDS_ULONG)input_data_size,
						   (NDS_UBYTE*)uni_buffer,
						   (NDS_ULONG*)&uni_buffer_data_size);


		if (OK == ver_status)
		{
			if(uni_buffer[0] == EXTENDED_DIAGNOSTIC_RESPONSE_008_DESCRIPTOR_TAG)
			{
				if(uni_buffer[2] == OK)
				{
					diag_string_length = uni_buffer[1] - 1;
					memcpy(output_data, &uni_buffer[3], diag_string_length);
					*output_data_size = diag_string_length;
					status = OK;
				}
				else
				{
					CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APICaGetExtDiagnosticData",\
						"EXTENDED_DIAGNOSTIC_REQUEST failed status=%d!!!", uni_buffer[2]));
				}
			}

		}
		else
		{
			CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APICaGetExtDiagnosticData",\
				"X_PerformVerifierOperation failed ver_status=%d!!!", ver_status));
		}
    }
	else
	{
		CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APICaGetExtDiagnosticData",\
			"Invalid inputs input_data NULL=%s output_data NULL=%s !!!",\
			((NULL==input_data)?"TRUE":"FALSE"), ((NULL==output_data)?"TRUE":"FALSE")));
	}

	return status;
}

/*******************************************************************************
 *
 *  Function Name : APIVGVDiagnosticGetData
 *  Description   : Called by Application to get VGV version information to
 *                  display it on diagnostic scren
 *  Parameters    : [OUT]diagStrLen -    length of diag str
                    [OUT]diagStr  -      vgv version string
                    [IN]vgv_diag_prop    vgv_diag_prop
 *  Changes       :
 *  Returns       : GCK_OK , GCA_INVALID_PARAMETERS
 *
 ******************************************************************************/
GCA_STATUS APIVGVDiagnosticGetData (ULONG *diagStrlen, UBYTE *diagStr,ULONG vgv_diag_prop)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    if((diagStr !=NULL) &&(diagStrlen !=NULL))
    {
       status = CaVgvDiagnosticGetData(diagStrlen, diagStr,vgv_diag_prop);
    }

#ifdef CA_DEBUG
    CaInfo("GCA: Info: APIVGVDiagnosticGetData()->0x%X ", status);
#endif

   return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICaSetHEPHostHeader
 *  Description   :This API sets the host header for the HEP transaction
 *
 *  Parameters    : [in] host_hdr: Host header string to set.
 *                               Host header woulb reset to default if host_hdr is NULL.
 *  Changes      : None
 *  Returns       :    INVALID_PARAMETER
                            GCA_OK
 *
 ******************************************************************************/
GCA_STATUS APICaSetHEPHostHeader(UBYTE * host_hdr)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

    status = PpvSetHEPHostHeader(host_hdr);
    return (status);
}



/*******************************************************************************
 *
 *  Function Name : CaResetECMSet
 *  Description   : Called by the application to perform reset ECM set while channel change.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : NOT_OK, OK
 *
 ******************************************************************************/
GCA_STATUS CaResetECMSet(void)
{
    GCA_STATUS status;

    status = CaOsEventSendToCasm(CASM_EV_RESET_ECM_SET, NULL, 0);

#ifdef CA_DEBUG
    CaInfo("GCA: Info:CaResetECMSet()-> %X", status);
#endif

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APICasmRequestPullEmm
 *  Description   :This API triggers request to Pull EMM
 *
 *  Parameters    : [in] offer_id: offer id of the asset.
 *  \return            GCA_OK                      on success
 *                     GCA_INVALID_PARAMETERS      on invalid parameter
 *
 ******************************************************************************/
GCA_STATUS APICasmRequestPullEmm ( ULONG offer_id , CASM_API_PULLEMM_RESPONSE_LISTENER callback )
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

#ifdef PULL_EMM

    CA_PULLEMM_REQUEST_PL payload;
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APICasmRequestPullEmm","Entry"));
    if ( (NULL != callback) && (0 != offer_id) )
    {
        payload.offer_id = (PURCHASE_OFFER_ID) offer_id;
        payload.call_back = callback;
        status = CaOsEventSendToCasm(CA_EV_HEP_REQUEST_PULL_EMM, &payload, sizeof(CA_PULLEMM_REQUEST_PL));
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APICasmRequestPullEmm",
            "Post event to casm task = %d", status));
    }

#endif /* PULL_EMM */

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ApiCaSetTempClearmodeViewingPermission
 *  Description   : Called by the application to set temporary clearmode viewing permission
 *
 *  Parameters    :[in] value: to set or reset temorary clearmode viewing
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ApiCaSetTempClearmodeViewingPermission(TEMP_CLEAR_MODE_VIEWING_PERMISSION clear_mode_view_permission)
{
    UBYTE value = 0;
    if(clear_mode_view_permission == TEMP_CLEAR_MODE_VIEWING_NOT_ALLOWED)
    {
        value = CLEAR_MODE_VIEWING_NOT_ALLOWED;
    }
    else if(clear_mode_view_permission == TEMP_CLEAR_MODE_VIEWING_ALLOWED)
    {
        value = CLEAR_MODE_VIEWING_ALLOWED;
    }

    SetTempClearmodeViewingPermission(value);
}

/***************************************************************************************************
*
*  Function Name : APICaGetCaSubscriptionMonitoringStatus
*  Description   : Called by the application to get any subscription is valid in card
*  Param         : SUBSCRIPTION_STATUS -
*                         CA_VALID_SUBSCRIPTION, CA_INVALID_SUBSCRIPTION
*  return        : GCA_STATUS  -  GCA_OK on success
****************************************************************************************************/
GCA_STATUS APICaGetCaSubscriptionMonitoringStatus(SUBSCRIPTION_STATUS *subscription_status)
{
    return GetSubscriptionMonitoringStatus(subscription_status);
}

/***************************************************************************************************
*
*  Function Name : APIDRMGetActivationStatus
*  Description        Called by the Application to get the CASM DRMA Status
*  param[in]          none
*  param[out]        activation_status - CASM DRMA Status
*
*  Return              In case of success - OK,
*                         Failure case - NOT_OK,
*                         Feature not supported - GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMGetActivationStatus(VGDRM_DRMA_STATUS *activation_status)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

#ifdef ENABLE_DRMSAC_SUPPORT
    status = VGDRM_Support_GetActivationStatus(activation_status);
#endif

    return status;
}

/***************************************************************************************************
*
*  Function Name : APIDRMGetReceptionData
*  Description        Called by the Application to get the activation time and activation type info from DSAM
*  param[in]          none
*  param[out]        type - activation type
*  param[out]        timedate - activation time
*
*  Return              In case of success - OK,
*                         Failure case - NOT_OK,
*                         Feature not supported - GCA_NOT_SUPPORTED
****************************************************************************************************/
#ifdef ENABLE_DRMSAC_SUPPORT
GCA_STATUS APIDRMGetReceptionData(uint32_t *type, uint32_t *timedate)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

    status = VGDRM_Support_GetLastReceptionData(type, timedate);
    return status;
}
#endif

/***************************************************************************************************
*
*  Function Name : APIGetServiceBitmapRecords
*  Description        Called by the Application to get the service bit map info
*  param[in]          none
*  param[out]         number_of_service_bitmap_blocks - maximum no of slots
*  param[out]         service_bitmap_block_record_length - length of the bitmap block
*
*  Return              In case of success - OK,
*                         Failure case - NOT_OK,
*                         Feature not supported - GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIGetServiceBitmapRecords(USHORT *number_of_service_bitmap_blocks,
                                      USHORT *service_bitmap_block_record_length)
{
    GCA_STATUS status = GCA_NOT_SUPPORTED;

    status = GetServiceBitmapRecords(number_of_service_bitmap_blocks,service_bitmap_block_record_length);

    return status;
}

/***************************************************************************************************
*
*  Function Name :    CaNotifyClients
*  Description        Called by the CASM to notify registered clients
*  \param[in]          event_type                      CA event
*  \param[in]          payload                         Payload for the events
*  \param[in]          payload_size                    Payload size
*
*  Return              void
*
****************************************************************************************************/
void CaNotifyClients(ULONG event, void *payload, unsigned int payload_size)
{
    uint8_t        i;
    PL_CA_CARD_VIEWING_CONFIG *app_config_payload = NULL;
    PL_CA_CARD_CONFIG_EX *app_card_config_ex_pl = NULL;
    PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *app_payload = NULL;
    PL_CA_CARD_STATUS *ca_card_payload=NULL;
    BOOLEAN notify_clients = FALSE;
    UBYTE err;
    /* Add new tag member in CA_EVENT_INFO struct hence initialize it to avoid junk value*/
    CA_EVENT_INFO info = {0};

    switch(event)
    {
        case EV_CA_CARD_VIEWING_CONFIG:
            app_config_payload = (PL_CA_CARD_VIEWING_CONFIG *) payload;
            info.event = CA_EVENT_CARD_VIEWING_CONFIG;
            info.config.viewing_config.card_id = app_config_payload->card_id;
            info.config.viewing_config.subscriber_id = app_config_payload->subscriber_id;
            info.config.viewing_config.card_type = app_config_payload->card_type;
/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: Card id information from vgc */
            info.config.viewing_config.unchecked_card_id = app_config_payload->unchecked_card_id;
/* END_IRIS_DATA_TMS_PAM */

            notify_clients = TRUE;
            break;
        case EV_CA_CARD_CONFIG_EX:
            app_card_config_ex_pl = (PL_CA_CARD_CONFIG_EX *) payload;
            if(app_card_config_ex_pl->tag ==  CA_CARD_INFO_TAG)
            {
                info.event = CA_EVENT_CARD_INFO;
                info.config.card_info.card_authorised = app_card_config_ex_pl->card_config.card_info.card_authorised;
                info.config.card_info.card_paired = app_card_config_ex_pl->card_config.card_info.card_paired;
                info.config.card_info.card_info_length = app_card_config_ex_pl->card_config.card_info.card_info_length;
                info.config.card_info.valid = TRUE;
                for(i=0; i<CA_MAX_CARD_INFO_BYTES; i++)
                {
                    info.config.card_info.info_bytes[i] = app_card_config_ex_pl->card_config.card_info.info_bytes[i];
                }
                notify_clients = TRUE;
            }
            break;
        case EV_CA_PERSONAL_BIT_MODIFIED:
            info.event = CA_EVENT_PERSONAL_BIT_MODIFIED;
            /* no payload for the event */
            notify_clients = TRUE;
            break;
        case EV_CA_EVENT_ACCOUNT_SLOT_UPDATE:
            app_payload = (PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *)payload;

            info.event = CA_EVENT_EVENT_ACCOUNT_SLOT_UPDATE;
            info.config.slot.account_tag = app_payload->account_tag;
            info.config.slot.account_slot_type = app_payload->account_slot_type;
            notify_clients = TRUE;
            break;
        case EV_CA_CARD_STATUS:
            ca_card_payload = (PL_CA_CARD_STATUS *) payload;

            info.event = CA_EVENT_EVENT_CARD_STATUS;
            info.config.card_status.card_status = ca_card_payload->card_status;
            info.config.card_status.card_type = ca_card_payload->card_type;
            notify_clients = TRUE;
            break;
       default:
            break;
    }

    if(notify_clients == TRUE)
    {
        for (i=0U; i<MAX_CA_EVENTS_CALLBACKS; i++)
        {
            if (CaEventNotifier[i] != NULL)
            {
                CaEventNotifier[i](&info);
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : APICaSetDeploymentMode
 *  Description   : Called by the Application to set the Deployment Mode with CASM
 *
 *  Parameters    :deploymentMode
 *  Returns       : GCA_OK
 *                : GCA_ACTION_FAILED
 *
 ******************************************************************************/
GCA_STATUS APICaSetDeploymentMode (CA_DEPLOYMENT_MODE deployment_mode)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    if(deployment_mode != CA_DEPLOYMENT_MODE_INVALID)
    {
        g_deployment_mode = deployment_mode;
        status = CaSetDeploymentModeToVerifier(deployment_mode);
    }
    CASM_DBG((CORE_SEVERITY_NONE,
                          INS_FILE_LINE,
                          "APICaSetDeploymentMode()",
                          "deploymentMode %d,status = %d  ",deployment_mode,status));
    return ( status );
}

/***************************************************************************************************
*
*  Function Name :CaGetDeploymetMode
*  Description        returns deploment mode stored in casm
*  param[in]          none
*  Return             deployment mode value set with casm
****************************************************************************************************/
CA_DEPLOYMENT_MODE CaGetDeploymetMode(void)
{
    CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,  "CaGetDeploymetMode",
              "g_deployment_mode %d",g_deployment_mode));
    return g_deployment_mode;
}

/***************************************************************************************************
*
*  Function Name  :    APICAUpdateInputResolution
*  Description    :    set the updated resolution to CovertFP client and Verifier
*  param[in]      :    none
*  Returns        :    none

****************************************************************************************************/
#ifdef COVERT_FP_EX
void APICAUpdateInputResolution(void)
{
    CA_UpdateInputResolution();
}
#endif /*COVERT_FP_EX*/


/***************************************************************************************************
*
*  Function Name  :    APICAHandleResolutionUpdateForScrollFP
*  Description    :    Notifies CASM about resolution change due to iTV launch
*  param[in]      :    none
*  Returns        :    none

****************************************************************************************************/
void APICAHandleResolutionUpdateForScrollFP(void)
{
    /*resolution update to be posted only if Scrolling FP is enabled for the project
    i.e only if scroll FP params are configured in client.h*/
    if (TRUE == IsScrollFPEnabled())
    {
        CA_FPResolutionUpdate();
    }
}

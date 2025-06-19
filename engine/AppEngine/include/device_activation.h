/******************************************************************************
*           Copyright (c) 2016       : Cisco                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco.                          *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for sending Http request from the  *
*                         to AMDOCS server                                    *
*  File Name           :  device_activation.h                                 *
*  Author              :  vinita kumari                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         .......................................................*
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:   $$Date:     $                                   *
*                                                                             *
******************************************************************************/
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif


#define DEVICE_ACTIVATION_DEFAULT_PATHNAME             ("vws.cfg")
#define DEVICE_ACTIVATION_URL_MAX_LENGTH               (128)
/* AMDOCS server self activation parnerkey and password length */
#define MAX_PASSWORD_PARTNERKEY_LENGTH              (100)
#define DEVICE_ACTIVATION_REQ_BUFFER_MAX_LEN  (1024)

/* AMDOCS server self activation */
/* signature string will be made by concatinating Timestamp+partnerkey+password*/
#define DEVICE_ACTIVATION_MAX_SIGNATURE_LENGTH                     ((2*MAX_PASSWORD_PARTNERKEY_LENGTH)+STR_FORMATTED_DATE_TIME_STORAGE + DEVICE_ACTIVATION_SMART_CARD_ID_MAX_NO_DIGITS + DEVICE_ACTIVATION_STB_SERIAL_NUMBER_MAX_NO_DIGITS)
#define DEVICE_ACTIVATION_SMART_CARD_ID_MAX_NO_DIGITS                        (12)
#define DEVICE_ACTIVATION_STB_SERIAL_NUMBER_MAX_NO_DIGITS                    (20)
#define DEVICE_ACTIVATION_AMDOCS_MAX_RESPONSE_STATUS_LENGTH                  (8)

/* AMDOCS REF API when it is called from application .It needs to generate JSON Body here
in NWM and then it will be sent outside from Box. JSON Body contain all below information
*/
#define DEVICE_ACTIVATION_SIGINFO                                      "siginfo"
#define DEVICE_ACTIVATION_SIG                                          "sig"
#define DEVICE_ACTIVATION_TIMESTAMP                                    "timestamp"
#define DEVICE_ACTIVATION_BODY                                         "body"
#define DEVICE_ACTIVATION_PARTNER_KEY                                  "partnerkey"
#define DEVICE_ACTIVATION_SMART_CARD_ID                                "smc_id"
#define DEVICE_ACTIVATION_STB_ID                                       "decoder_id"
#define DEVICE_ACTIVATION_RESPONSE_CODE                                "responseCode"
#define DEVICE_ACTIVATION_RESPONSE_MSG                                 "responseMessage"
#define DEVICE_ACTIVATION_RESPONSE_ACCOUNT_ID                          "AccountId"
#define DEVICE_ACTIVATION_RESPONSE_STATUS                              "status"
#define DEVICE_ACTIVATION_API                                          "selfinstalledactivate"

/*AMDOC_CONFIG_DATA fields value read from VWS config and stored in this structure*/
typedef struct _APP_AMDOCS_CONFIG_DATA
{
   uint8_t device_activation_url[DEVICE_ACTIVATION_URL_MAX_LENGTH];  /** @brief unicast box self activation via amdocs server URL */
   uint8_t partner_key[MAX_PASSWORD_PARTNERKEY_LENGTH];  /** @brief unicast box self activation via amdocs server URL */
   uint8_t password[MAX_PASSWORD_PARTNERKEY_LENGTH];
   uint16_t min_ssl_tls_version;    /** @brief server should give the TLS minimum version */
}APP_AMDOCS_CONFIG_DATA;

/*******************************************************************************
 *  Function Name : deviceActivation_Init
 *  Description   : Initialises the module specific resources
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void DeviceActivation_Init(void);
void DeviceActivation_HandleSendActivationHttpRequest(void);


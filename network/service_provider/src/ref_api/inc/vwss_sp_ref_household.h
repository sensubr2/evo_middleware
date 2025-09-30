/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO/NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Service Provider Referemce API implementation
*  Task/Module Name     : sp ref household
*  File Name                   : vwss_sp_ref_household.h
*  Author                       : Sourav Dutta
*  Originated                  : 18-July-2016
*
*  Description         : This file provides the interfaces to interact with the REF household module
*
******************************************************************************/
#ifndef __VWSS_SP_REF_HOUSEHOLD_H__
#define __VWSS_SP_REF_HOUSEHOLD_H__

#define REF_REQ_PATH_HOUSEHOLD                   "/household"

#define REF_REQ_HOUSEHOLD                        "household"
#define REF_REQ_HOUSEHOLD_NOTIFICATIONS          "notifications"
#define REF_REQ_HOUSEHOLD_CREDENTIALS            "credentials"
#define REF_REQ_HOUSEHOLD_PARENTAL_PIN           "parental"
#define REF_REQ_HOUSEHOLD_PINS                   "pins"
#define REF_REQ_HOUSEHOLD_PURCHASE_PIN           "purchase"
#define REF_REQ_HOUSEHOLD_ADULT_PIN              "adult"
#define REF_REQ_HOUSEHOLD_PIN_STATUS             "status"

#define REF_HOUSEHOLD_JSON_STRING_JID            "jid"
#define REF_HOUSEHOLD_JSON_STRING_PASSWD         "password"

#define REF_HOUSEHOLD_JSON_STRING_PIN            "pin"
#define REF_HOUSEHOLD_JSON_STRING_NEW_PIN        "newPin"
#define REF_HOUSEHOLD_TMS_HOST_ID                "hostId"
#define REF_HOUSEHOLD_JSON_STRING_DATA           "data"
#define REF_HOUSEHOLD_JSON_STRING_RETRIES_LEFT   "retriesLeft"
#define REF_HOUSEHOLD_JSON_STRING_TIME_LEFT      "timeLeft"
#define REF_HOUSEHOLD_JSON_BOOL_IS_BLOCKED       "isBlocked"
/*This pin comes from dctap when updation of new pin with master pin is expected to be done */
#define REF_DCTAP_MASTER_PIN                     "FFFF"
#define REF_HOUSEHOLD_ME                         "me"
typedef enum _SP_REF_HOUSEHOLD_REQUEST_TYPE_
{
    REF_HOUSEHOLD_REQ_TYPE_INVALID       = 0x0000,
    REF_HOUSEHOLD_REQ_TYPE_CREDENTIALS   = 0x0101,
    REF_HOUSEHOLD_REQ_TYPE_PARENTAL_PIN  = 0x0102,
    REF_HOUSEHOLD_REQ_TYPE_ADULT_PIN     = 0x0103,
    REF_HOUSEHOLD_REQ_TYPE_PURCHASE_PIN  = 0x0104,
    REF_HOUSEHOLD_REQ_TYPE_PIN_STATUS    = 0x0105,
    REF_HOUSEHOLD_REQ_TYPE_LAST_VALUE    = 0xFFFF
} SP_REF_HOUSEHOLD_REQUEST_TYPE;


typedef struct _SP_REF_HOUSEHOLD_CONTEXT_
{
    VWSS_SP_REQUEST_PARAMS          *request_params;
    VWS_JSON_Context_t              json_resp;
    SP_REF_HOUSEHOLD_REQUEST_TYPE   req_type;
    SYSTEM_STATUS                   status;
    UBYTE                           household_id[MAX_DEVICE_LENGTH];
    USHORT                          host_id;
    UBYTE                           retries_left;
    UBYTE                           time_left;
    BOOLEAN                         is_blocked;
} SP_REF_HOUSEHOLD_CONTEXT;


/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Household_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process '/household' pattern requests.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/

SYSTEM_STATUS VWSS_SP_Ref_Household_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Household_ExecReqAndFrameJSONResp
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      ctx - the service provider request strucutre
 *                      SP_REF_HOUSEHOLD_CONTEXT
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/

SYSTEM_STATUS VWSS_SP_Ref_Household_ExecReqAndFrameJSONResp(SP_REF_HOUSEHOLD_CONTEXT *ctx);
#endif
/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Household_ValidateAndUpdatePin
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      ctx - the service provider request strucutre
 *                      SP_REF_HOUSEHOLD_CONTEXT
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/

SYSTEM_STATUS VWSS_SP_Ref_Household_ValidateAndUpdatePin(SP_REF_HOUSEHOLD_CONTEXT *ctx, SP_REF_HOUSEHOLD_REQUEST_TYPE pin_type);

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Household_GetPinStatus
 ******************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      ctxi, pintype - the service provider request strucutre
 *                      SP_REF_HOUSEHOLD_CONTEXT, SP_REF_HOUSEHOLD_REQUEST_TYPE
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \get            return The time left/retry Count/blocked status
 *
 ******************************************************************************/

SYSTEM_STATUS VWSS_SP_Ref_Household_GetPinStatus(SP_REF_HOUSEHOLD_CONTEXT *ctx, SP_REF_HOUSEHOLD_REQUEST_TYPE pin_type);

/******************************************************************************
 *  Function Name : Is_Number
 *****************************************************************************/
 /*!
 *  \brief          An interface to verify given string is number or not
 *
 *  \return         true - Upon success.
 *                  false - Otherwise.
 *****************************************************************************/

bool Is_Number(UBYTE *input);


#endif /* __VWSS_SP_REF_HOUSEHOLD_H__ */


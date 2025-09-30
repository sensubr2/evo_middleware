/*****************************************************************************
*  Copyright (c) 2015       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider APP_SRV Services
*  Task/Module Name    : SP CCS
*  File Name           : vwss_sp_cmaf_services.h
*  Author                : Vipul Mahajan
*  Originated          : 06-Nov-2015
*
*  Description         : This file provides the interfaces to interact
*                        with the CAMF Services module
*
******************************************************************************/
#ifndef __VWSS_SP_REF_APP_SRV_H__
#define __VWSS_SP_REF_APP_SRV_H__

#define APP_SRV_INTERNAL_ERROR_MSG                  "internal server error"
#define APP_SRV_INVALID_PARAM_MSG                   "invalid parameter"
#define APP_SRV_MANDATORY_PARAM_MSG                 "mandatory parameter missing"
#define APP_SRV_DATA_UNAVAILABLE_MSG                "data unavailable"

#define APP_SRV_PATH_DISCOVERED_DEVICES             "discoveredDevices"
#define VWSS_SP_PATH_APPSRV                         "applicationServices"
#define APP_SRV_DISCOVERED_DEVICES_PATH_LEN         (38)

#define APP_SRV_PATH_REGISTER                       "register"
#define APP_SRV_PATH_REGISTER_LEN                   (9)

#define JSON_STRING_ERROR                   "error"
#define JSON_STRING_CODE                    "code"
#define JSON_STRING_MESSAGE                 "message"

#define JSON_STRING_SERVICES                "services"
#define JSON_STRING_SERVICE_ID              "id"
#define JSON_STRING_SERVICE                 "service"
#define JSON_STRING_DEVICE                  "device"
#define JSON_STRING_IP_ADDRESS              "address"
#define JSON_STRING_SUBNET                  "subnet"
#define JSON_STRING_PORT                    "port"
#define JSON_STRING_HOSTNAME                "hostname"
#define JSON_STRING_TYPE                    "type"
#define JSON_STRING_TOKEN                   "token"
#define JSON_STRING_EXPIRY                  "expiry"

#ifndef VWSS_SP_MAX_APP_SRV_SERVICES
#define VWSS_SP_MAX_APP_SRV_SERVICES      (10)
#endif

#define MAX_SERVICE_STR_LEN (256)
#define MAX_IP_ADDR_STR_LEN (32)
#define MAX_DEVICE_STR_LEN (64)
#define MAX_SUBNET_STR_LEN (32)
#define MAX_HOSTNAME_STR_LEN (256)
#define MAX_IP_TYPE_STR_LEN (8) /* ipv4/ipv6 */
#define MAX_TOKEN_STR_LEN (256)
#define MAX_EXPIRY_STR_LEN (64)
#define MAX_HTTP_RESP_HEADER_LEN (256)

#define MAX_SERVICE_ID_STR_LEN           (32u)

typedef enum _SP_APP_SRV_REQUEST_TYPE_
{
    APPSRV_REQ_TYPE_INVALID,
    APPSRV_REQ_TYPE_SRV_REGISTER,
    APPSRV_REQ_TYPE_SRV_UNREGISTER,
    APPSRV_REQ_TYPE_SRV_QUERY,
    APPSRV_REQ_TYPE_SRV_QUERY_ALL,
    APPSRV_REQ_TYPE_SRV_UPDATE,
    APPSRV_REQ_TYPE_SRV_DISCOVERED_DEVICES_QUERY,
    APPSRV_REQ_TYPE_LAST_VALUE
} SP_APP_SRV_REQUEST_TYPE;

typedef struct _SP_REF_REGISTER_SERVICE_PARAMS_
{
    int8_t service[MAX_SERVICE_STR_LEN];
    int8_t ipAddress[MAX_IP_ADDR_STR_LEN];
    int8_t device[MAX_DEVICE_STR_LEN];
    uint16_t port;
    int8_t subnet[MAX_SUBNET_STR_LEN];
    int8_t hostname[MAX_HOSTNAME_STR_LEN];
    int8_t type[MAX_IP_TYPE_STR_LEN];
    int8_t token[MAX_TOKEN_STR_LEN];
    int8_t expiry[MAX_EXPIRY_STR_LEN];
}SP_REF_REGISTER_SERVICE_PARAMS;


typedef struct _SP_REF_APP_SRV_CONTEXT_
{
    VWSS_SP_REQUEST_PARAMS      *request_params;
    VWS_JSON_Context_t          json_resp;
    SP_APP_SRV_REQUEST_TYPE     req_type;
    SYSTEM_STATUS               status;
    uint32_t                    service_id;
    int8_t                      additionalHeader[MAX_HTTP_RESP_HEADER_LEN];
    union /* Used union for later enhancements*/
    {
        SP_REF_REGISTER_SERVICE_PARAMS reg_service;
    }payload_params;
} SP_REF_APP_SRV_CONTEXT;


/******************************************************************************
 *  Function Name : VWSS_SP_APP_SRV_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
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
SYSTEM_STATUS VWSS_SP_APP_SRV_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);

/******************************************************************************
 *  Function Name : VWSS_SP_APP_SRV_RegisterService
 *****************************************************************************/
 /*!
 *  \brief          This function internal to MW callers for registering a service.
 *
 *  \param[IN]      reg_params - SP_REGISTER_SERVICE_PARAMS
 *
 *  \param[OUT]     service_id - newly generated service id
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_APP_SRV_RegisterService(SP_REF_REGISTER_SERVICE_PARAMS *reg_params,
    ULONG *service_id);

/******************************************************************************
 *  Function Name : VWSS_SP_APP_SRV_DeregisterService
 *****************************************************************************/
 /*!
 *  \brief          This function internal to MW callers for deregister a service.
 *
 *  \param[IN]      service_id
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_APP_SRV_DeregisterService(ULONG service_id);
#endif


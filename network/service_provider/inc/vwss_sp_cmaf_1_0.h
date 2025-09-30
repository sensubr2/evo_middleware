/*****************************************************************************
*  Copyright (c) 2015       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider CMAF 1.0 REST API's
*  Task/Module Name    : SP CMAF 1.0
*  File Name           : vwss_sp_CMAF_1_0.h
*  Author              : Prabahar Karnamaharajan
*  Originated          : 08-Feb-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the CMAF module
*
******************************************************************************/
#ifndef __VWSS_SP_CMAF_1_0_H__
#define __VWSS_SP_CMAF_1_0_H__

#define CMAF_1_0_PATH_CMAF                       "/cmaf"

#define LIST_PROPERTY_ERROR                      "error"
#define LIST_PROPERTY_CONTENTS                   "contents"
#define LIST_PROPERTY_PROVIDER_ID                "providerId"
#define LIST_PROPERTY_PROVIDER_NAME              "ProviderName"
#define LIST_PROPERTY_TYPE                       "type"
#define LIST_PROPERTY_NAME                       "name"
#define LIST_PROPERTY_PACKAGE_ID                 "packageId"
#define LIST_PROPERTY_APPLICATION_ID             "applicationId"
#define LIST_PROPERTY_SYNOPSIS                   "synopsis"
#define LIST_PROPERTY_VERSION                    "version"
#define LIST_PROPERTY_MANIFEST_URI               "manifestURI"
#define LIST_PROPERTY_MANIFEST_VERSION           "manifestVersion"
#define LIST_PROPERTY_TRANSPORT_MEDIUM           "transportMedium"
#define LIST_PROPERTY_HEADER                     "header"
#define LIST_PROPERTY_HEADER_TOTAL               "total"
#define LIST_VALUE_NULL                          "null"
#define LIST_VALUE_OVERLAY                       "Overlay"
#define LIST_VALUE_TRANSPORT_MEDIUM_HYBRID       "hybrid"

#define JSON_STRING_PACKAGE_ID                   "packageId"
#define JSON_STRING_APPLICATION_ID               "applicationId"
#define JSON_STRING_KEYS_LIST                    "keylist"
#define JSON_STRING_ACTION                       "action"
#define JSON_VALUE_CONFIGURE_KEYS                "configurekeys"


#define CMAF_1_0_PATH_LIST                       "/applications/"
#define CMAF_1_0_PATH_CONFIGURE_KEYS             "/configurekeys"

typedef enum _SP_CMAF_1_0_REQUEST_TYPE_
{
    CMAF_1_0_REQ_TYPE_INVALID,
    CMAF_1_0_REQ_TYPE_LIST           = 0x101,
    CMAF_1_0_REQ_TYPE_LIST_ALL       = 0x102,
    CMAF_1_0_REQ_TYPE_INSTALL        = 0x103,
    CMAF_1_0_REQ_TYPE_LAUNCH         = 0x104,
    CMAF_1_0_REQ_TYPE_DESTROY        = 0x105,
    CMAF_1_0_REQ_TYPE_UNINSTALL      = 0x106,
    CMAF_1_0_REQ_TYPE_SHOW           = 0x107,
    CMAF_1_0_REQ_TYPE_CONFIGURE_KEYS = 0x108,
    CMAF_1_0_REQ_TYPE_LAST_VALUE
} SP_CMAF_1_0_REQUEST_TYPE;


typedef struct _SP_CONFIGURE_KEYS_PARAMS_
{
    int8_t    *package_id;
    int8_t    *application_id;
    uint32_t  *keys_list;
    uint16_t   keys_count;
}SP_CONFIGURE_KEYS_PARAMS;


typedef struct _SP_CMAF_1_0_CONTEXT_
{
    VWSS_SP_REQUEST_PARAMS      *request_params;
    VWS_JSON_Context_t          json_resp;
    SP_CMAF_1_0_REQUEST_TYPE    cmaf_req_type;
    SYSTEM_STATUS               status;
    union /* Used union for later enhancements*/
    {
        SP_CONFIGURE_KEYS_PARAMS configure_keys;
    }payload_params;

} SP_CMAF_1_0_CONTEXT;


/******************************************************************************
 *  Function Name : VWSS_SP_CMAF_1_0_ProcessRequest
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
SYSTEM_STATUS VWSS_SP_CMAF_1_0_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);


/******************************************************************************
 *  Function Name : VWSS_SP_CMAF_1_0_ExecReqAndFrameJSONResp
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
SYSTEM_STATUS VWSS_SP_CMAF_1_0_ExecReqAndFrameJSONResp(SP_CMAF_1_0_CONTEXT *ctx);


#endif /* __VWSS_SP_CMAF_1_0_H__ */


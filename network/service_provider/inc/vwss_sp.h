/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider
*  Task/Module Name    : SP
*  File Name           : vwss_sp.h
*  Author              : Anitha S
*  Originated          : 29-Oct-2013
*
*  Description         : This file provides the interfaces required by the
*                        clients to service provider
*
******************************************************************************/

#ifndef VWSS_SP_H_
#define VWSS_SP_H_

#include "sqlite3.h"
#include "stdint.h"
#include "system_common.h"

#ifdef ENABLE_REF_API_SUPPORT
#include "vws_json.h"
#endif

/******************************************************************************
###############################################################################
#                               Defines Section.                              #
###############################################################################
******************************************************************************/
/*!
 *  @ingroup VWSS service provider constants
 *  @{
 */

#define VWSS_SP_REQUEST_PATH_PPS            "/pps/households"
#define VWSS_SP_REQUEST_PATH_UPM            "/upm"
#define VWSS_SP_REQUEST_PATH_HEP            "/hep"
#define VWSS_SP_REQUEST_PATH_UPM_CONFIG     "/upm/configuration"
#define VWSS_SP_REQUEST_PATH_CCS            "/ccs/devices"
#define VWSS_SP_REQUEST_PATH_CMAF           "/cmaf/services"
#define VWSS_SP_REQUEST_PATH_TMS            "/tms"
#define VWSS_SP_REQUEST_PATH_CMAF_1_0       "/cmaf"
#define VWSS_SP_REQUEST_PATH_REF_CONFIG     "/configuration"
#define VWSS_SP_REQUEST_PATH_DEVICES        "/devices"
#define VWSS_SP_REQUEST_PATH_PACKAGES       "packages"
#define VWSS_SP_REQUEST_APPSRV_PATH         "/applicationServices"
#define VWSS_SP_REQUEST_APPSRV_PATH_LEN     (20)

#define VWSS_SP_REF_REQUEST_PATH_USER_PROFILES       "/userProfiles"
#define VWSS_SP_REF_REQUEST_PATH_APPLICATIONS        "/agg/library/applications"

#define VWSS_SP_REF_REQUEST_MIDDLEWARE_API           "/middleware/"

#define VWSS_SP_HTTP_CODE_951               951
#define VWSS_SP_HTTP_CODE_800               800
#define VWSS_SP_HTTP_CODE_700               700
#define VWSS_SP_HTTP_CODE_503               503
#define VWSS_SP_HTTP_CODE_500               500
#define VWSS_SP_HTTP_CODE_400               400
#define VWSS_SP_HTTP_CODE_401               401
#define VWSS_SP_HTTP_CODE_403               403
#define VWSS_SP_HTTP_CODE_404               404
#define VWSS_SP_HTTP_CODE_405               405
#define VWSS_SP_HTTP_CODE_408               408
#define VWSS_SP_HTTP_CODE_200               200
#define VWSS_SP_HTTP_CODE_201               201
#define VWSS_SP_HTTP_CODE_204               204
#define VWSS_SP_HTTP_CODE_0                 0

#define JSON_ERR_CODE_500                  "500"
#define JSON_FORBIDDEN_CODE_403            "403"


#define VWSS_SP_HTTP_CODE_500_STRING                ("Internal Server Error")
#define VWSS_SP_HTTP_CODE_400_INVALID_PARAM_STRING  ("Invalid Parameter")
#define VWSS_SP_HTTP_CODE_400_MISSING_PARAM_STRING  ("Mandatory Parameter Missing")
#define VWSS_SP_HTTP_CODE_404_STRING                ("Not Found")
#define VWSS_SP_HTTP_CODE_204_STRING                ("No Content")
#define VWSS_SP_HTTP_CODE_405_STRING                ("Method not supported")


#define VWSS_SP_CONTENT_TYPE_TEXT_PLAIN       ("text/plain; charset=utf-8")
#define VWSS_SP_CONTENT_TYPE_EVENT_STREAM     ("text/event-stream")
#define VWSS_SP_CONTENT_TYPE_APPLICATION_JSON ("application/json")
#define VWSS_SP_INVALID_PARAM_RESP            ("{ \"Error\" : { \"code\" : 0 } }")


#define DP_COMMON_CONFIG_FILE               "dp_common.cfg"
#define SP_EVENT_DB_FILE_SYSTEM_IDENTIFIER  "/mnt/ram/"
#define SP_SERVICE_DB                       "db_service.db"

#define SP_MAX_DB_FILE_NAME_SIZE            (64)
#define MAX_ERR_LENGTH                      (32)
#define PATH_KEYWORD_LENGTH                 (32)
#define MAX_DEVICE_LENGTH                   (32)
#define MAX_RESP_BUFFER_SIZE                (64)
#define VWS_MAX_EVENT_TITLE_LENGTH          (65)
#define VWS_MAX_MEDIA_URI_LENGTH            (256)
#define VWS_MAX_SHORT_SYNOPSIS_LENGTH       (256)

/*Url separators*/
#define SEPERATOR_SLASH     '/'
#define SEPERATOR_DOT       '.'

#define MAX_JSON_ERROR_MSG_LEN    256
#define MAX_STRING_LENG           32

#define VALIDATE_IN_PARAMS(request_params)    \
       (request_params == NULL || \
        request_params->response_callback == NULL || \
        request_params->path == NULL || (!request_params->path_length) || \
        strlen((const char*)request_params->method) == 0 )

#ifdef IVP_VWS_DEBUG_WITH_PRINTF
#define VWSS_LOG_MIL(msg)          do { printf ("[VWSS]: :: %s:%s():%d: MIL: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_INFO(msg)         do { printf ("[VWSS]: :: %s:%s():%d: INFO: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_WARN(msg)         do { printf ("[VWSS]: :: %s:%s():%d: WARN: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_ERROR(msg)        do { printf ("[VWSS]: :: %s:%s():%d: ERROR: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_FATAL(msg)        do { printf ("[VWSS]: :: %s:%s():%d: FATAL: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_EVENT(msg)        do { printf ("[VWSS]: :: %s:%s():%d: EVENT: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_PARAMS(msg)       do { printf ("[VWSS]: :: %s:%s():%d: PARAM: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#define VWSS_LOG_RETURN(msg)       do { printf ("[VWSS]: :: %s:%s():%d: RETURN: ",__FILE__,__FUNCTION__,__LINE__);printf msg; printf("\n"); } while (0)
#ifdef IVP_VWS_DEBUG_ENTEXIT
#define VWSS_LOG_FN_ENTRY() DIAG_DECLARE_FUNCTION(__func__)
#define VWSS_LOG_FN_EXIT(msg)      do { printf ("[VWSS]: :: %s:%s():%d: EXIT: ",__FILE__,__FUNCTION__,__LINE__);printf(" status: 0x%x",msg); printf("\n"); } while (0)
#endif /* IVP_VWS_DEBUG_ENTEXIT */
#endif /* IVP_VWS_DEBUG_WITH_PRINTF */

/*! @} */

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/


/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/
/*!
 *  \brief Request parameters for making the HTTP request with the Service Provider
 */
typedef struct _VWSS_SP_REQUEST_PARAMS_
{
    uint8_t             method[16];       /*!< method of HTTP rest request */
    uint8_t             *path;            /*!< path of HTTP rest request */
    uint16_t            path_length;      /*!< length of the path in the rest request */
    uint8_t             *query;           /*!< query of HTTP rest request */
    uint16_t            query_length;     /*!< length of the query in the rest request */
    uint8_t             *payload;         /*!< payload of HTTP rest request */
    uint16_t            payload_length;   /*!< length of the payload in the rest request */
    void                *user_data;       /*!< user data passed from the application  */

    /* TODO to change to SP_ResponseCallback */
    VWSS_API_restfulResponseCallback response_callback;
#ifdef ENABLE_REF_API_SUPPORT
    VWSS_HTTP_METHOD    method_code;      /*!< Http method code */
#endif
} VWSS_SP_REQUEST_PARAMS;

typedef enum
{
   VWSS_SERVER_UNDEF = 0U,
   VWSS_SERVER_CMDC,
   VWSS_SERVER_PPS,
   VWSS_SERVER_TMS,
   VWSS_SERVER_ACS,
   VWSS_SERVER_CCS,
   VWSS_SERVER_HEP,
   VWSS_SERVER_DCTAP,
   VWSS_SERVER_DEVICES,
   VWSS_SERVER_LASTVALUE

} VWSS_SERVER_TYPE;

/*Ref high level funciton types to appear in the ref configuration*/
typedef enum
{
   VWSS_REF_FUNCTION_UNDEF = 0U,
   VWSS_REF_FUNCTION_PLANNER,
   VWSS_REF_FUNCTION_DEVICES,
   VWSS_REF_FUNCTION_PLAYOUT,
   VWSS_REF_FUNCTION_PLAYSESSION,
   VWSS_REF_FUNCTION_HOUSEHOLD,
   VWSS_REF_FUNCTION_XMPP,
   VWSS_REF_FUNCTION_LASTVALUE

} VWSS_REF_FUNCTION_TYPE;
/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

/******************************************************************************
 *  Function Name : VWSS_SP_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  start the initialization of the Service Provider Agent.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Service Provider is initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Init(void);

/******************************************************************************
 *  Function Name : VWSS_SP_Term
 *****************************************************************************/
 /*!
 *  \brief          An interface to terminate SP interface. Once all the
 *                  interface are terminated, SP shall destroy all the
 *                  system resources.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            Service Provider is initialized.
 *
 *  \post           Service Provider is uninitialized.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Term(void);

/******************************************************************************
 *  Function Name : VWSS_SP_ExecuteRequest
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the json response
 *                  according the given parameter.
 *
 *  \param[IN]      SP_JSON_REQUEST_PARAMS
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           JSON Response.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_ExecuteRequest(VWSS_SP_REQUEST_PARAMS *params);

/******************************************************************************
 *  Function Name : GetPPMClientHandle
 *****************************************************************************/
 /*!
 *  \brief          This function used to get ppm client
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         PPM_API_CLIENT_HANDLE
 *
 *  \pre            PPM initialization.
 *
 *  \post           NA.
 *
 *****************************************************************************/
uint32_t GetPPMClientHandle(void);

uint32_t VWSS_SP_GetThreadPoolHandle(void);

/******************************************************************************
 *  Function Name : VWSS_SP_ConfigureFifoDevice
 *****************************************************************************/
 /*!
 *  \brief          Attempts to get the FIFO file name from vwss.cfg and open
 *                  it.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_ConfigureFifoDevice(void);

/******************************************************************************
 *  Function Name : VWSS_SP_CloseFifoDevice
 *****************************************************************************/
 /*!
 *  \brief          Attempts to close an open FIFO file.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            VWSS_SP_ConfigureFifoDevice.
 *
 *  \post           None.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_CloseFifoDevice(void);

/******************************************************************************
 *  Function Name : VWSS_SP_GetFifoconfiguration
 *****************************************************************************/
 /*!
 *  \brief          Attempts to get the file handle of the FIFO file.
 *
 *  \param[IN]      int *
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            VWSS_SP_ConfigureFifoDevice.
 *
 *  \post           VWSS_SP_CloseFifoDevice.
 *
 *****************************************************************************/
SYSTEM_STATUS  VWSS_SP_GetFifoconfiguration(int *WriteFD);
#endif /* !SP_H_ */


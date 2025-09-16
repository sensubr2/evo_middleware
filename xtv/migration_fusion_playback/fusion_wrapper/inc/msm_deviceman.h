/*
  Copyright (c) NDS Limited 2005 - 2009

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/



#ifndef MSM_DEVICEMAN_H_
#define MSM_DEVICEMAN_H_

#include "msm_common.h"
#include "mcm_mediaconn.h"
#include "systemlocator.h"
#include "systemobject.h"

/** @cond PUBLIC_API */

/******************************************************************************/
/**
 *   @addtogroup MSM_DEVICEMAN
 *   @{
 *      This Interface allows clients of Media Streaming Management (MSM) to control
 * the media Connection.
******************************************************************************/



/** @brief MSM_DEVICEMAN_STATUS different values */
enum MSM_DEVICEMAN_STAT_VAL
{
	MSM_DEVICEMAN_STAT_VAL_OK = 0,
    MSM_DEVICEMAN_STAT_VAL_DEVICE_IN_USE,
	MSM_DEVICEMAN_STAT_VAL_ERROR,
	MSM_DEVICEMAN_STAT_VAL_NOT_SUPPORTED,
	MSM_DEVICEMAN_STAT_VAL_NOT_IMPLEMENTED,
	MSM_DEVICEMAN_STAT_VAL_DISK_READ_FAILURE,
	MSM_DEVICEMAN_STAT_VAL_DISK_WRITE_FAILURE,
	MSM_DEVICEMAN_STAT_VAL_DISK_OUT_OF_SPACE,
	MSM_DEVICEMAN_STAT_VAL_BUFFERING_FAILURE,
	MSM_DEVICEMAN_STAT_VAL_HARDWARE_ERROR,
	MSM_DEVICEMAN_STAT_VAL_NOT_READY,

	MSM_DEVICEMAN_STAT_VAL_SOCKET_ERROR,
        MSM_DEVICEMAN_STAT_VAL_IPTV_SOCKET_ERROR,
	MSM_DEVICEMAN_STAT_VAL_ERROR_NO_DATA_ON_AV_CHANNEL,
	MSM_DEVICEMAN_STAT_VAL_ERROR_NO_RESPONSE_TO_MSM_COMMAND,
	MSM_DEVICEMAN_STAT_VAL_ERROR_ERROR_RESPONSE_TO_MSM_COMMAND,

	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_400_BAD_REQUEST,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_401_UNAUTHORIZED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_FORBIDDEN,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_1_CONTENT_EXPORT_RESTRICTED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_2_RESOURCE_CONFLICT,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_3_PROXIMITY_CHECK_FAILED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_4_AUTHENTICATION_FAILED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_5_SERVER_ENTITLEMENT_FAILED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_6_CONTENT_EXPORT_DISABLED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_404_NOT_FOUND,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_405_METHOD_NOT_ALLOWED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_406_NOT_ACCEPTABLE,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_407_PROXY_AUTHENTICATION_REQUIRED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_408_REQUEST_TIMEOUT,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_409_CONFLICT,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_410_GONE,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_411_LENGTH_REQUIRED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_412_PRECONDITION_FAILED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_413_REQUEST_ENTITY_TOO_LARGE,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_414_REQUEST_URI_TOO_LONG,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_415_UNSUPPORTED_MEDIA_TYPE,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_416_REQUESTED_RANGE_NOT_SATISFIABLE,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_417_EXPECTATION_FAILED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_500_INTERNAL_SERVER_ERROR,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_501_NOT_IMPLEMENTED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_502_BAD_GATEWAY,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_503_SERVICE_UNAVAILABLE,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_504_GATEWAY_TIMEOUT,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_505_HTTP_ERROR_VERSION_NOT_SUPPORTED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_CONNECTION_ERROR,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_GOT_NOTHING,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_COULDNT_RESOLVE_HOST,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_PARTIAL_FILE,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_SEND_ERROR,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_RECV_ERROR,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_NETWORK_LINE_DISCONNECTED,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_WRONG_NFF_TOC_FORMAT,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_DISK_READ_ERROR,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_API_E_UNSUPPORTED_PROTOCOL,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_API_E_URL_MALFORMAT,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_API_E_HTTP_ERROR_RANGE_ERROR,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_API_E_TOO_MANY_REDIRECTS,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_CA_IMPORT_FAILURE,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_WRONG_NFF_INDEX_FORMAT,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_FAILURE_TO_RETRIEVE_URIS,
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_COULDNT_CONNECT

};

/* ICD RULE - Return status per component interface */

#define MSM_DEVICEMAN_STATUS_OK	(SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_NONE, \
    MSM_DEVICEMAN_STAT_VAL_OK)) /*!< @brief Success  */
#define MSM_DEVICEMAN_STATUS_DEVICE_IN_USE	(SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
    MSM_DEVICEMAN_STAT_VAL_DEVICE_IN_USE)) /*!< @brief Device is in use  */
#define MSM_DEVICEMAN_STATUS_ERROR (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
    MSM_DEVICEMAN_STAT_VAL_ERROR)) /*!< @brief General failure  */
#define MSM_DEVICEMAN_STATUS_NOT_SUPPORTED (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
    MSM_DEVICEMAN_STAT_VAL_NOT_SUPPORTED)) /*!< @brief Functionality not supported */
#define MSM_DEVICEMAN_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
    MSM_DEVICEMAN_STAT_VAL_NOT_IMPLEMENTED)) /*!< @brief Functionality not implemented */
#define MSM_DEVICEMAN_STATUS_DISK_READ_FAILURE (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
    MSM_DEVICEMAN_STAT_VAL_DISK_READ_FAILURE)) /*!< @brief read from disk error */
#define MSM_DEVICEMAN_STATUS_DISK_WRITE_FAILURE (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
    MSM_DEVICEMAN_STAT_VAL_DISK_WRITE_FAILURE)) /*!< @brief write to disk error */
#define MSM_DEVICEMAN_STATUS_DISK_OUT_OF_SPACE (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
    MSM_DEVICEMAN_STAT_VAL_DISK_OUT_OF_SPACE)) /*!< @brief write to disk failed
						 because of insufficient disk space */
#define MSM_DEVICEMAN_STATUS_BUFFERING_FAILURE (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
    MSM_DEVICEMAN_STAT_VAL_BUFFERING_FAILURE)) /*!< @brief not enough memory */
#define MSM_DEVICEMAN_STATUS_HARDWARE_ERROR (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
    MSM_DEVICEMAN_STAT_VAL_HARDWARE_ERROR)) /*!< @brief driver/device error */
#define MSM_DEVICEMAN_STATUS_NOT_READY (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
    MSM_DEVICEMAN_STAT_VAL_NOT_READY)) /*!< @brief MSM_DEVICEMAN not ready for usage */


#define MSM_DEVICEMAN_STATUS_SOCKET_ERROR (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_SOCKET_ERROR)) /*!< @brief network socket error  */
#define MSM_DEVICEMAN_STATUS_IPTV_SOCKET_ERROR (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_IPTV_SOCKET_ERROR)) /*!< @brief iptv socket error  */
#define MSM_DEVICEMAN_STATUS_ERROR_NO_DATA_ON_AV_CHANNEL (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_ERROR_NO_DATA_ON_AV_CHANNEL)) /*!< @brief error on AV channel */
#define MSM_DEVICEMAN_STATUS_ERROR_NO_RESPONSE_TO_MSM_COMMAND (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_ERROR_NO_RESPONSE_TO_MSM_COMMAND)) /*!< @brief no response to MSM command  */
#define MSM_DEVICEMAN_STATUS_ERROR_ERROR_RESPONSE_TO_MSM_COMMAND (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_ERROR_ERROR_RESPONSE_TO_MSM_COMMAND)) /*!< @brief error response to MSM command */


#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_400_BAD_REQUEST (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_400_BAD_REQUEST)) /*!< @brief HTTP error code 400 - bad request  */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_401_UNAUTHORIZED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_401_UNAUTHORIZED)) /*!< @brief HTTP error code 401 - unauthorized */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_FORBIDDEN (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_FORBIDDEN)) /*!< @brief HTTP error code 403 - forbidden */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_1_CONTENT_EXPORT_RESTRICTED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_1_CONTENT_EXPORT_RESTRICTED)) /*!< @brief HTTP error code 403.1 - content export restricted */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_2_RESOURCE_CONFLICT (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_2_RESOURCE_CONFLICT)) /*!< @brief HTTP error code 403.2 - resource conflict */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_3_PROXIMITY_CHECK_FAILED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_3_PROXIMITY_CHECK_FAILED)) /*!< @brief HTTP error code 403.3 - proximity check failed */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_4_AUTHENTICATION_FAILED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_4_AUTHENTICATION_FAILED)) /*!< @brief HTTP error code 403.4 - authentication failed */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_5_SERVER_ENTITLEMENT_FAILED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_5_SERVER_ENTITLEMENT_FAILED)) /*!< @brief HTTP error code 403.5 - server entitlement (Anywhere entitlement) failed */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_403_6_CONTENT_EXPORT_DISABLED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_403_6_CONTENT_EXPORT_DISABLED)) /*!< @brief HTTP error code 403.6 - content export (share content) disabled */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_404_NOT_FOUND (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_404_NOT_FOUND)) /*!< @brief HTTP error code 404 - not found */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_405_METHOD_NOT_ALLOWED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_405_METHOD_NOT_ALLOWED)) /*!< @brief HTTP error code 405 - method not allowed */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_406_NOT_ACCEPTABLE (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_406_NOT_ACCEPTABLE)) /*!< @brief HTTP error code 406 - not acceptable  */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_407_PROXY_AUTHENTICATION_REQUIRED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_407_PROXY_AUTHENTICATION_REQUIRED)) /*!< @brief HTTP error code 407 - proxy authentication required */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_408_REQUEST_TIMEOUT (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_408_REQUEST_TIMEOUT)) /*!< @brief HTTP error code 408 - request timeout */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_409_CONFLICT (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_409_CONFLICT)) /*!< @brief HTTP error code 409 - conflict */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_410_GONE (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_410_GONE)) /*!< @brief HTTP error code 410 - gone */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_411_LENGTH_REQUIRED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_411_LENGTH_REQUIRED)) /*!< @brief HTTP error code 411 - length required */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_412_PRECONDITION_FAILED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_412_PRECONDITION_FAILED)) /*!< @brief HTTP error code 412 - precondition failed */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_413_REQUEST_ENTITY_TOO_LARGE (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_413_REQUEST_ENTITY_TOO_LARGE)) /*!< @brief HTTP error code 413 - request entity too large */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_414_REQUEST_URI_TOO_LONG (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_414_REQUEST_URI_TOO_LONG)) /*!< @brief HTTP error code 414 - request URI too long */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_415_UNSUPPORTED_MEDIA_TYPE (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_415_UNSUPPORTED_MEDIA_TYPE)) /*!< @brief HTTP error code 415 - unsupported media type */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_416_REQUESTED_RANGE_NOT_SATISFIABLE (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_416_REQUESTED_RANGE_NOT_SATISFIABLE)) /*!< @brief HTTP error code 416 - requested range not satisfiable */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_417_EXPECTATION_FAILED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_417_EXPECTATION_FAILED)) /*!< @brief HTTP error code 417 - expectation failed */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_500_INTERNAL_SERVER_ERROR (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_500_INTERNAL_SERVER_ERROR)) /*!< @brief HTTP error code 500 - internal server error */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_501_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_501_NOT_IMPLEMENTED))    /*!< @brief HTTP error code 501 - not implemented */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_502_BAD_GATEWAY (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_502_BAD_GATEWAY)) /*!< @brief HTTP error code 502 - bad gateway */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_503_SERVICE_UNAVAILABLE (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_503_SERVICE_UNAVAILABLE)) /*!< @brief HTTP error code 503 - service unavailable */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_504_GATEWAY_TIMEOUT (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_504_GATEWAY_TIMEOUT)) /*!< @brief HTTP error code 504 - gateway timeout */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_505_HTTP_ERROR_VERSION_NOT_SUPPORTED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_505_HTTP_ERROR_VERSION_NOT_SUPPORTED)) /*!< @brief HTTP error code 505 - HTTP error version not supported */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_CONNECTION_ERROR (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_CONNECTION_ERROR)) /*!< @brief HTTP error - connection error */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_GOT_NOTHING (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_GOT_NOTHING)) /*!< @brief HTTP error - got nothing */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_COULDNT_RESOLVE_HOST (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_COULDNT_RESOLVE_HOST)) /*!< @brief HTTP error - could not resolve host */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_PARTIAL_FILE (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_PARTIAL_FILE)) /*!< @brief HTTP error - paprtial file */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_SEND_ERROR (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_SEND_ERROR)) /*!< @brief HTTP error - send error */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_RECV_ERROR (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_RECV_ERROR)) /*!< @brief HTTP error - receive error */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_NETWORK_LINE_DISCONNECTED (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_NETWORK_LINE_DISCONNECTED)) /*!< @brief HTTP error - network link disconnected */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_WRONG_NFF_TOC_FORMAT (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_WRONG_NFF_TOC_FORMAT)) /*!< @brief HTTP error - wrong NFF TOC format */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_DISK_READ_ERROR (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_DISK_READ_ERROR)) /*!< @brief HTTP error - disk read error */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_API_E_UNSUPPORTED_PROTOCOL (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_API_E_UNSUPPORTED_PROTOCOL)) /*!< @brief HTTP error - unsupported protocol */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_API_E_URL_MALFORMAT  (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_API_E_URL_MALFORMAT)) /*!< @brief HTTP error - URL maleformed */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_API_E_HTTP_ERROR_RANGE_ERROR (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_API_E_HTTP_ERROR_RANGE_ERROR)) /*!< @brief HTTP error - range error */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_API_E_TOO_MANY_REDIRECTS (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_API_E_TOO_MANY_REDIRECTS)) /*!< @brief HTTP error - too many redirects */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_CA_IMPORT_FAILURE (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_CA_IMPORT_FAILURE)) /*!< @brief HTTP error - CA import failure */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_WRONG_NFF_INDEX_FORMAT (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_WRONG_NFF_INDEX_FORMAT)) /*!< @brief HTTP error - wrong NFF index format */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_FAILURE_TO_RETRIEVE_URIS (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_FAILURE_TO_RETRIEVE_URIS)) /*!< @brief HTTP error - failed to retrieve URIs */
#define MSM_DEVICEMAN_STATUS_HTTP_ERROR_COULDNT_CONNECT (SYSTEM_MAKE_COMPONENT_STATUS( \
	MSM_COMP_ID, MSM_DEVICEMAN_IF_ID, SEVERITY_SEVERE, \
	MSM_DEVICEMAN_STAT_VAL_HTTP_ERROR_COULDNT_CONNECT)) /*!< @brief HTTP error - could not connect */


/**  @brief The MSM Media Connection return type
**/
typedef uint32_t MSM_DEVICEMAN_STATUS;


/*
   MSM media connection activities

   The activities should be used in the following order:

   IP VOD
   ------
   1. MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT
   2. MSM_MC_ACT_PLAY_STREAM

   Record
   ------
   1. MSM_MC_ACT_OPEN_INDEX_FILES
   2. MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT
   3. MSM_MC_ACT_OPEN_CONFIGURE_RASP

   Playback
   --------
   1. MSM_MC_ACT_OPEN_INDEX_FILES
   2. MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT
   3. MSM_MC_ACT_BUFFER_STREAM (does not require free)
   4. MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS

*/
typedef enum MSM_DEVICEMAN_ActivityTag
{
    MSM_MC_ACT_UNDEF=0,                     /*!< @brief Undefined */
    MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT,  /*!< @brief Opens and configures chunk
				                        input and starts buffering
							(requires free) */
    MSM_MC_ACT_BUFFER_STREAM,               /*!< @brief Waits until sufficient data is
					                buffered in the chunk input
						        for playback to start */
    MSM_MC_ACT_OPEN_INDEX_FILES,            /*!< @brief (Requires free) */
    MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT, /*!< @brief Opens and configures the
					                demux output
							(requires free) */
    MSM_MC_ACT_OPEN_CONFIGURE_RASP,         /*!< @brief (requires free) */
    MSM_MC_ACT_PLAY_STREAM,                 /*!< @brief Starts streaming from IP
					                to demux for SI parsing
					                (requires free) */

	MSM_MC_ACT_OPEN_CONTENT_FILE,			/*!< @brief Open GHN content file
							,parse its content, and create MESI object
							(requires free) */
    MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES,  /*!< @brief Opens and configures the DRM devices */
	MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS,	/*!< @brief Open Configure transcode output buffer */
    MSM_MC_ACT_LastValue                    /*!< @brief Last Value */
} MSM_DEVICEMAN_Activity;



/*===========================================================================*/
/**  @brief A client-supplied callback function that notifies the client about
 *  the success or failure of individual activities during the Prepare and
 *  Free sequences. The callback is also used to notify the client about error
 *  conditions that occur while the device manager is running or stopping a
 *  media connection. The callback may be made either due to an error condition
 *  occurring or in direct response to a request from the client to change the
 *  state of the Media Connection. The function is registered with the MSM via
 *  the #MSM_DEVICEMAN_RegisterActivityResponseListener() method.
 *  The implementation of this callback function must be such that it is legal
 *  for the callback to be made in the same context as the caller's thread.
 *  {ASYNC}
 *
 *  @param[in] h_media_connection  Media Connection handle which has
 *             undergone a state transition.
 *  @param[in] activity_type The activity type (for example
 *             MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE or
 *             MCM_MEDIACONN_ACTIVITY_TYPE_FREE) that the response status
 *             relates to.
 *  @param[in] activity The activity that the Media Connection has completed,
 *             or in the case of an error, was trying to complete.
 *  @param[in] status  Activity response status, usually #MSM_DEVICEMAN_STATUS_OK
 *             indicating that the state change was successful.
 *	       Error status in the following cases:
 *             #MSM_DEVICEMAN_STATUS_DISK_READ_FAILURE on read error.
 *             #MSM_DEVICEMAN_STATUS_DISK_WRITE_FAILURE on write error.
 *             #MSM_DEVICEMAN_STATUS_DISK_OUT_OF_SPACE on out of space error.
 *             #MSM_DEVICEMAN_STATUS_HARDWARE_ERROR - driver/device error.
 *             #MSM_DEVICEMAN_STATUS_ERROR any other error.
 *
 *  @retval void
 *
 *  @sa #MSM_DEVICEMAN_RegisterActivityResponseListener()
 *  @sa MSM_DEVICEMAN_Activity
 *  @sa MCM_MEDIACONN_ACTIVITY_TYPE_BASE
 *  @sa MCM_MEDIACONN_STATUS_BASE
 */
/*===========================================================================*/
typedef void (*MSM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER)(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
    MSM_DEVICEMAN_Activity activity,
    MSM_DEVICEMAN_STATUS status);

/*===========================================================================*/
/**  @brief A client-supplied callback function that notifies the client about
 *  changes in the status of an activity on a  Media Connection.
 *  The function is registered with the MSM via the
 *  #MSM_DEVICEMAN_RegisterListenerMso method.
 *  {ASYNC}
 *
 *  @param[in] h_media_connection - Media Connection handle on which the
 *             activity has undergone a status change.
 *  @param[in] mso_type - the type of media status object.
 *  @param[in] mso_status - State transition status, usually
 *             MCM_MEDIASTATUS_UPDATE_OK indicating that the status has
 *             changed, otherwise an error.
 *  @param[in] mso_handle - the handle to the Media Status Object.
 *
 *  @retval void
 *
 *  @sa MSM_DEVICEMAN_RegisterListenerMso()
 *  @sa MSM_DEVICEMAN_UnRegisterListenerMso()
 */
/*===========================================================================*/
typedef void (*MSM_DEVICEMAN_MSO_LISTENER)(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_TYPE mso_type,
    SYSTEM_STATUS mso_status,
    SYSTEMOBJECT_HANDLE mso_handle);



/*===========================================================================*/
/**  @brief Initialises the MSM_DEVICEMAN Interface. All clients should call
 *         this before any further calls.
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_Init(void);

/*===========================================================================*/
/**  @brief Terminates the MSM_DEVICEMAN Interface. All clients should call
 *         this after they have finished with the interface.
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_Term(void);

/*===========================================================================*/
/**  @brief Instructs the device manager to initialise any resources needed
 *  for a new media connection.
 *
 *  The device manager will register the Media Connection as valid, allowing
 *  other methods to be called on it.
 *
 *  The device manager will not actually open any devices in this function
 *  call, as this is handled as part of the 'Prepare' method.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] h_replace_mc Optional Media Connection Handle indicating
 *							a Media Connection to replace.
 *  @param[in] mc_type Media Connection type.
 *  @param[in] source_locator The media source information for this media
 *             locator.
 *  @param[in] destination_locator The media destination information for this
 *             media locator.
 *  @param[in] capi_handle  Content protection type (i.e CA/DRM).
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @retval #MSM_DEVICEMAN_STATUS_DISK_READ_FAILURE on read error.
 *  @retval #MSM_DEVICEMAN_STATUS_DISK_WRITE_FAILURE on write error.
 *  @retval #MSM_DEVICEMAN_STATUS_DISK_OUT_OF_SPACE on out of space error.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any other error.
 *	@retval	#MSM_DEVICEMAN_STATUS_NOT_READY when called not in PVR stage.
 *
 *  @pre  The Media Connection has been created by MCM and MDM has assigned
 *        devices to the same Media Connection.
 *  @post If successful, the MSM is now ready to accept methods on the
 *        specified Media Connection. This is a synchronous operation.
 *  @sa   MDM_RESOURCE_AssignDevices
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_Open(
    MCM_MEDIACONN_HANDLE h_media_connection,
	MCM_MEDIACONN_HANDLE h_replace_mc,
    MCM_MEDIACONN_TYPE mc_type,
    SYSTEMLOCATOR_Handle source_locator,
    SYSTEMLOCATOR_Handle destination_locator,
	SYSTEMOBJECT_HANDLE capi_handle);

/*===========================================================================*/
/**  @brief Instructs the device manager to configure CDI devices.
 *
 *  The device manager may have a number of distinct 'Prepare' activities that
 *  need to be performed in a set sequence for a given Media Connection. For
 *  example opening the required front-end devices for a connection could be
 *  one activity and configuring those devices could be a second activity.
 *  The 'activity' parameter denotes which of these is to be performed at a
 *  given time.
 *
 *  The 'Prepare' method is an asynchronous method. The success or failure of
 *  each activity is communicated to the client through a callback to a
 *  MSM_DEVICEMAN_RESPONSE_LISTENER function. It should be noted that a callback
 *  to a MSM_DEVICEMAN_RESPONSE_LISTENER function can be made in the context of
 *  the caller, i.e. within the body of the 'Prepare' method itself.
 *
 *  In the case of failure, a value indicating the reason for the failure will
 *  be communicated to the client in the callback to allow the MCM to decide on
 *  the necessary course of action.
 *  For example, in the case of a device already in use by another Media
 *  Connection, the device manager shall send a status code indicating that the
 *  device is in use.
 *
 *  @param[in] h_media_connection  The Media Connection Handle.
 *  @param[in] activity            The current stage of the 'Prepare' sequence
 *                                 that must be performed at this time.
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @retval #MSM_DEVICEMAN_STATUS_DISK_READ_FAILURE on read error.
 *  @retval #MSM_DEVICEMAN_STATUS_DISK_WRITE_FAILURE on write error.
 *  @retval #MSM_DEVICEMAN_STATUS_DISK_OUT_OF_SPACE on out of space error.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any other error.
 *	@retval	#MSM_DEVICEMAN_STATUS_NOT_READY when called not in PVR stage.
 *
 *  @pre  A call to #MSM_DEVICEMAN_Open has been successfully completed for
 *        this Media Connection.
 *  @post If successful, the MSM is performing all necessary actions for the
 *        requested 'Prepare' activity.
 *
 *  @sa MSM_DEVICEMAN_RESPONSE_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_Prepare(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity);

/*===========================================================================*/
/**  @brief Instructs the device manager to run a Media Connection.
 *
 *  When asked to 'Run', a device manager will perform the necessary actions in
 *  order that the Media Connection is streaming from source to destination.
 *
 *  This is an asynchronous method. The success or failure of the 'Run' method
 *  will be communicated to the client through a callback to a
 *  MSM_DEVICEMAN_RESPONSE_LISTENER function. This callback can be made within
 *  the 'Run' method.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *	@retval	#MSM_DEVICEMAN_STATUS_NOT_READY when called not in PVR stage.

 *  @pre  The MSM has prepared the specified Media Connection.
 *  @post If successful, the MSM is preparing to run the connection. This is
 *        an asynchronous operation.
 *  @sa   MSM_DEVICEMAN_Prepare
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_Run(
    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
/**  @brief Instructs the device manager to stop a Media Connection.
 *
 *  This is an asynchronous method. The success or failure of the 'Stop' method
 *  will be communicated to the client through a callback to a
 *  MSM_DEVICEMAN_RESPONSE_LISTENER function. This callback can be made within
 *  the 'Stop' method.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *	@retval	#MSM_DEVICEMAN_STATUS_NOT_READY when called not in PVR stage.
 *
 *  @pre  #MSM_DEVICEMAN_Run has been successfully called on the specified
 *        Media Connection.
 *  @post If successful, the MSM is stopping the connection. This is
 *        an asynchronous operation.
 *  @sa   MSM_DEVICEMAN_Run
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_Stop(
    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
/**  @brief Instructs the device manager to free a part of the device chain on
 *  the specified Media Connection.
 *
 *  In general, there will be 'Free' activities that correspond to the 'Prepare'
 *  activities of a device manager, although it is not guaranteed that there
 *  will be a one-to-one mapping. For example the 'Free' method called with a
 *  'device open' activity will actually close the device.
 *
 *  The 'Free' method is an asynchronous method. The success or failure of
 *  each activity is communicated to the client through a callback to a
 *  MSM_DEVICEMAN_RESPONSE_LISTENER function. This callback can be made in the
 *  context of the caller, i.e. within the body of the 'Free' method itself.
 *
 *  @param[in] h_media_connection Media Connection handle.
 *  @param[in] activity           The current stage of the 'Free' sequence that
 *                                must be performed at this time.
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK if request is successful.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *	@retval	#MSM_DEVICEMAN_STATUS_NOT_READY when called not in PVR stage.
 *
 *  @pre   The specified Media Connection is currently in any of the 'Opened',
 *         'Prepared' or 'Stopped' states.
 *  @post  The Device Manager is performing all actions necessary for the 'Free'
 *         activity.
 *
 *  @sa MSM_DEVICEMAN_RESPONSE_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_Free(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity);

/*===========================================================================*/
/**  @brief Instructs the device manager to close a Media Connection.
 *
 *  The device manager should free any resources specific to the
 *  given Media Connection (free memory allocations, clear lists of listeners,
 *  etc).
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @retval #MSM_DEVICEMAN_STATUS_DISK_READ_FAILURE on read error.
 *  @retval #MSM_DEVICEMAN_STATUS_DISK_WRITE_FAILURE on write error.
 *  @retval #MSM_DEVICEMAN_STATUS_DISK_OUT_OF_SPACE on out of space error.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *	@retval	#MSM_DEVICEMAN_STATUS_NOT_READY when called not in PVR stage.
 *
 *  @pre  The specified Media Connection is in the 'Opened' or 'Freed' state.
 *  @post The MSM has released all resources for the connection. This is
 *        a synchronous operation.
 *  @sa   MSM_DEVICEMAN_Open
 *  @sa   MSM_DEVICEMAN_Free
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_Close(
    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
/**  @brief Allows MSM clients to register a listener with MSM for status
 *  responses from the individual Prepare and Free activities of the specified
 *  Media Connection.
 *
 *  The MSM will notify the listener of the success or failure of a particular
 *  Prepare or Free activity for the specified Media Connection once the
 *  activity has completed.
 *
 *  @param[in] listener The listener to be called.
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @post If successful MSM has registered the specified listener against the
 *        specified Media Connection.
 */
/*===========================================================================*/
/*SYSTEM_STATUS MSM_DEVICEMAN_RegisterActivityResponseListener(
    MSM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener);*/

/*===========================================================================*/
/**  @brief Allows MSM clients to un-register a listener with MSM.
 *
 *  @param[in] listener The listener to remove.
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @post If successful MSM has un-registered the specified listener.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_UnRegisterActivityResponseListener(
    MSM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener);


/*===========================================================================*/
/**  @brief Allows MSM clients to register a listener with MSM for media status
 *  information on all Media Connection activity.
 *
 *  The MSM will notify the listener when the status of a MSO changes .
 *
 *  @param[in] listener The listener to be called.
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any error
 *
 *  @post If successful, MSM has registered the specified listener for all
 *        Media Connections.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_RegisterListenerMso(
    MSM_DEVICEMAN_MSO_LISTENER listener);

/*===========================================================================*/
/**  @brief Allows MSM clients to un-register a listener with MSM
 *
 *  @param[in] listener The listener to remove.
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any error
 *
 *  @post If successful, MSM has un-registered the specified listener.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_UnRegisterListenerMso(
    MSM_DEVICEMAN_MSO_LISTENER listener);

/*===========================================================================*/
/**  @brief Allows MCM to update the Media Selection Object for the specified
 *  Media Connection on MSM.
 *
 *  @param[in] h_media_connection The media connection to which this Media
 *             Selection Object relates.
 *  @param[in] mso_handle Handle to the Media Selection Object. The
 *             recipient of this handle needs to decode the object using the
 *             appropriate MSO decoder library.
 *
 *  @retval #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *	@retval	#MSM_DEVICEMAN_STATUS_NOT_READY when called not in PVR stage.
 *  @retval #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @post If successful, MSM recognises the MSO type.
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_DEVICEMAN_UpdateMediaSelectionObject(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE mso_handle);

/* @} */

#endif  /* MSM_DEVICEMAN_H_ */




/*
  Copyright (c) Cisco Systems, Inc. 2013

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.


 Scope: Definition of Videoscape Web Service types.
 ======

 History
 ========

 +----------+-------------+------------------------------------------------------+
 |  Author  |   Date      |  Comments                                            |
 +----------+-------------+------------------------------------------------------+
 | Y.CHEN   |  25/02/2013 | Created                                              |
 +----------+-------------+------------------------------------------------------+

*/

#ifndef _VWSS_API_TYPES_H_
#define _VWSS_API_TYPES_H_

#include "system_common.h"

#ifdef __cplusplus
extern "C" {
#endif
#define VWSS_COMP_ID 101
#define CU_ERR_ID    201
#define REF_JSON_FIELD_ERROR_CODE    "errCode"
#define VWSS_CU_ERROR_MAP(X)         (SYSTEM_MAKE_COMPONENT_STATUS(CU_ERR_ID, 1, SEVERITY_SEVERE, X))

/**
 *  @defgroup VWSS_API_TYPES VWSS_API_TYPES : Videoscape Web Service Server API Types
 *
 *  @{
 */

/* SYSTEM_STATUS return values.
 * These are returned by the functions specified in this document.
 */
#define VWSS_API_STATUS_OK                              (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_NONE,     0)) /*!< @brief Success status for VWSS  */
#define VWSS_API_STATUS_INVALID_PARAMETER               (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   2)) /*!< @brief Invalid parameter */
#define VWSS_API_STATUS_ERROR                           (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   6)) /*!< @brief Requested feature generated an internal error */
#define VWSS_API_STATUS_CONTENT_NOT_FOUND               (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   7))/*!< @brief Requested feature generated an internal error */
#define VWSS_API_STATUS_MANDATORY_PARAM_MISSING         (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   8)) /* brief mandatory_param_missing*/
#define VWSS_API_STATUS_INTERNAL_SERVER_ERROR           (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   9)) /* brief internal_server_error*/
#define VWSS_API_STATUS_UNKNOWN_ERROR                   (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   10)) /* brief unknown_error*/
#define VWSS_API_STATUS_ARRAY_OUT_OF_BOUNDS             (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   11)) /* brief unknown_error*/
#define VWSS_API_STATUS_SERVICE_UNAVAILABLE             (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   12)) /* brief service unavailable*/
#define VWSS_API_STATUS_METHOD_NOT_ALLOWED              (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   13)) /* brief HTTP method not allowd. ex: GET, POST etc*/
#define VWSS_API_STATUS_URI_UNAVAILABLE                 (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   14)) /* brief requested resource not available (HTTP 404)*/
#define VWSS_API_STATUS_FORBIDDEN                       (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   15)) /* brief requested resource forbidden (HTTP 403) */
#define VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED         (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   16)) /* brief requested operation is forbidden (HTTP 403) */
#define VWSS_API_STATUS_CHANNEL_ID_NOT_AVAILABLE        (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   17)) /* brief requested channel not available (HTTP 400) */
#define VWSS_API_STATUS_INSTANCE_ID_NOT_AVAILABLE       (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   18)) /* brief requested instance not available (HTTP 400) */
#define VWSS_API_STATUS_CHANNEL_OR_INSTANCE_ID_MISSING  (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   19)) /* brief channel/instance id not present in request (HTTP 400) */
#define VWSS_API_STATUS_INVALID_PIN                     (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   20)) /* brief requested pin is invalid */
#define VWSS_API_STATUS_PIN_MAX_RETRIES_EXCEEDED        (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   21)) /* brief requested pin max retries exceeded */
#define VWSS_API_STATUS_CA_ERROR                        (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   22)) /* brief smart card is not inserted*/
#define VWSS_API_STATUS_OK_BUT_NO_CONTENT               (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   23)) /* brief requested operation is ok but no response*/
#define VWSS_API_STATUS_FORBIDDEN_NOT_SUBSCRIBED        (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   24)) /* brief requested operation is forbidden because a feature is not supported or not enabled for the household.
                                                                                                                                  ex: PVR is not enabled or XTV is not supported etc.(HTTP 403) */
#define VWSS_API_STATUS_RESOURCE_ALREADY_EXISTS         (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   25)) /* brief  Forbidden Resouce already exists*/
#define VWSS_API_STATUS_MAX_STREAMING_SESSIONS_USED     (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   26)) /* brief max streaming session used  */
#define VWSS_API_STATUS_MAX_TRANSFER_SESSIONS_USED      (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   27)) /* brief max transfer session reched */
#define VWSS_API_STATUS_INVALID_TRANSCODING_PROFILE     (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   28)) /* brief max transfer session reched */
#define VWSS_API_STATUS_FORMAT_INVALID_PARAM            (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   29)) /* wrong param passed while requesting format */
#define VWSS_API_STATUS_FORMAT_FAILED                   (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   30)) /* wrong param passed while requesting format */
#define VWSS_API_STATUS_RESET_FACTORY_FAILED            (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   31)) /* wrong param passed while requesting format */
#define VWSS_API_STATUS_FACTORY_RESET_INVALID_PARAM     (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   32)) /* wrong param passed while requesting format */
#define VWSS_API_STATUS_SYSTEM_TIME_NOT_AVAILABLE       (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   33)) /* system time not available (HTTP 403) */
#define VWSS_API_STATUS_PIN_FORMAT_ERROR                (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   34)) /* PIN format error. PIN length exceeds max allowed length */
#define VWSS_API_STATUS_TRANSCODING_NOT_ALLOWED_BY_CONTENT_PROVIDER         (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   35)) /* brief Transcoding not allowed by content provider (HTTP 403) */
#define VWSS_API_STATUS_NOT_IN_PVR_MODE                 (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   36)) /* brief Box not in pvr mode because of HDD connection failure (HTTP 403) */
#define VWSS_API_STATUS_NOT_IMPLEMENTED                 (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   37)) /* ref request not implemented */
#define VWSS_API_STATUS_MEM_ALLOC_FAILED                (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   38)) /* memory allocation failed */
#define VWSS_API_STATUS_SYS_API_FAILED                  (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   39)) /* memory allocation failed */
#define VWSS_API_STATUS_CLIENT_NOT_REGISTERED           (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   40)) /* memory allocation failed */
#define VWSS_API_STATUS_PATH_UNAVAILABLE                (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   41)) /* brief requested resource path not available*/
#define VWSS_API_STATUS_UTIL_ERROR                      (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   42)) /* brief function in vwss util failed*/
#define VWSS_API_STATUS_EXCEEDED_COUNT                  (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   43)) /* brief exceeded max count*/
#define VWSS_API_STATUS_SAFEC_ERROR                     (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   44)) /* brief SafeC error*/
#define VWSS_API_STATUS_BOOKING_ERROR                   (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   45)) /* brief Booking error*/
#define VWSS_API_STATUS_ENGINE_ERROR                    (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   46)) /* brief Error from Engine comp*/
#define VWSS_API_STATUS_DP_ERROR                        (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   47)) /* brief Error from data provider comp*/

#define VWSS_API_STATUS_STANDBY_INVALID_MODE                          (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   48)) /* brief Error from data provider comp*/
#define VWSS_API_STATUS_STANDBY_INVALID_START_TIME                    (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   49)) /* brief Error from data provider comp*/
#define VWSS_API_STATUS_STANDBY_INVALID_END_TIME                      (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   50)) /* brief Error from data provider comp*/
#define VWSS_API_STATUS_STANDBY_INVALID_WARNING_PERIOD                (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   51)) /* brief Error from data provider comp*/
#define VWSS_API_STATUS_STANDBY_INVALID_INACTIVE_PERIOD               (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   52)) /* brief Error from data provider comp*/
#define VWSS_API_STATUS_STANDBY_EQUAL_START_END_TIME                  (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   53)) /* brief Error from data provider comp*/
#define VWSS_API_STATUS_STANDBY_OPERATING_INACTIVE_PERIOD_CONFLICT    (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   54)) /* brief Error from data provider comp*/
#define VWSS_API_STATUS_STANDBY_INACTIVITY_WARNING_PERIOD_CONFLICT    (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   55)) /* brief Error from data provider comp*/

#define VWSS_API_STATUS_EXCEEDS_ACTIVE_TUNER_AVAILABILITY             (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   56)) /* brief Error from Appengine comp*/
#define VWSS_API_STATUS_EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT            (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   57)) /* brief Error from Appengine comp*/
#define VWSS_API_STATUS_FRONTEND_CONFIG_FAILED                        (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   58)) /* brief Error from Appengine comp*/
#define VWSS_API_STATUS_EXCEEDS_MAXIMUM_PROFILE_SUPPORT               (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   59)) /* brief Error from Appengine comp*/
#define VWSS_API_STATUS_CONFLICT_IN_CURRENT_REQUEST                   (SYSTEM_MAKE_COMPONENT_STATUS(VWSS_COMP_ID, 1, SEVERITY_SEVERE,   60)) /* brief Error Can't execute due to current state */

/** @} */

#ifdef __cplusplus
}
#endif

#endif   /* !_VWSS_API_TYPES_H_ */

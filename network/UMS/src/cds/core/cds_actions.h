/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef CDS_ACTIONS_H_
#define CDS_ACTIONS_H_

#include <stdint.h>

#include "systemutil_xml.h"

#include "cds_int_types.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_ACTIONS CDS server actions
 * @ingroup UMS_CDS_SERVER
 *
 * This module exposes "front-line" CDS action functions and where appropriate
 * will farm CDS Browse and CDS Search requests to registered submodules.
 */

 /** @addtogroup UMS_CDS_ACTIONS
 * @{
 */

/**
 * @brief Parses Browse request and passes to Dispatcher.
 *
 * @param[in] action_request - action request ixml
 * @param[out] action_response - action response ixml
 * @param[in] cookie - private data to return to SSM
 */
void UMS_CDSS_ACTION_HandleBrowseRequest(SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_response,
                                         void *cookie);

/**
 * @brief Parses Search request and passes to Dispatcher.
 *
 * @param[in] action_request - action request ixml
 * @param[out] action_response - action response ixml
 * @param[in] cookie - private data to return to SSM
 */
void UMS_CDSS_ACTION_HandleSearchRequest(SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_response,
                                         void *cookie);

/**
 * @brief Parses [X_NDS_]DestroyObject request and passes to Dispatcher.
 *
 * @param[in] action_request - action request ixml
 * @param[out] action_response - action response ixml
 * @param[in] cookie - private data to return to SSM
 */
void UMS_CDSS_ACTION_HandleDestroyObjRequest(SYSTEMUTIL_XML_Node_t action_request,
                                             SYSTEMUTIL_XML_Node_t action_response,
                                             void *cookie);

/**
 * @brief Parses [X_NDS_]UpdateObject request and passes to Dispatcher.
 *
 * @param[in] action_request - action request ixml
 * @param[out] action_response - action response ixml
 * @param[in] cookie - private data to return to SSM
 */
void UMS_CDSS_ACTION_HandleUpdateObjRequest(SYSTEMUTIL_XML_Node_t action_request,
                                            SYSTEMUTIL_XML_Node_t action_response,
                                            void *cookie);

/**
 * @brief Sends an action response to SSM for actions that are not responded to
 * immediately within the UMS server thread context. This is used for time
 * consuming actions, during which the CDS server should not not be blocked from
 * servicing other requests.
 *
 * @param[in] req_hdl - handle to identify request
 * @param[in] upnp_err - the UPnP error code
 * @param[in] error_text - error text (NULL if not used).
 */
void UMS_CDSS_ACTION_SendASyncResponse(void *req_hdl,
                                       int32_t upnp_err,
                                       const char *error_text);

/**
 * @brief Parses the vendor action request and passes to Dispatcher.
 *
 * @param[in] action_name - name of the vendor action
 * @param[in] action_request - action request ixml
 * @param[out] action_response - action response ixml
 * @param[in] cookie - private data to return to SSM
 */
void UMS_CDSS_ACTION_HandleVendorActionRequest(const char *action_name,
                                               SYSTEMUTIL_XML_Node_t action_request,
                                               SYSTEMUTIL_XML_Node_t action_response,
                                               void *cookie);

/**
 * @brief Parses the DeleteResource action request and passes to Dispatcher.
 *
 * @param[in] action_request - action request ixml
 * @param[out] action_response - action response ixml
 * @param[in] cookie - private data to return to SSM
 */
void UMS_CDSS_ACTION_HandleDelResRequest(SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_response,
                                         void *cookie);


/** @} */

/** @endcond */

#endif /* CDS_ACTIONS_H_ */

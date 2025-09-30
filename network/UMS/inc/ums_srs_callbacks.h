/*
 * Copyright (c) NDS Limited 2012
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
 *
 */

#ifndef UMS_SRS_CALLBACKS_H_
#define UMS_SRS_CALLBACKS_H_

#include <stdint.h>
#include "systemutil_xml.h"

/** @brief Callback for vendor (proprietary) SRS action.
* @param [in] action_request - request XML document.
* @param [in] action_result - result XML document.
* @param [in] priv - private data passed into UMS_SRS_RegisterVendorAction().
* @param [in] request_handle - UMS action request handle.
* @return SSM_UPNP_SOAP_E_ACTION_SUCCESS - action to be handled.
* @return SSM_UPNP_SOAP_E_ACTION_FAILED- action can not be handled.
*
*
* This is a non-blocking function.
*
* This function is called when UMS receives the vendor action registered via
* UMS_SRS_RegisterVendorAction(). It is recommended that the callback function
* posts an event to an internal thread in order to process the action so that
* UMS is not blocked.
* The client should parse the \p action_request and after carrying out the
* action, add the result to \p action_result and then call
* UMS_SRS_SendVendorActionResp() with \p request_handle and
* \p action_result.
* This function should return SSM_UPNP_SOAP_E_ACTION_SUCCESS unless there is
* a problem with carrying out the action in which case SSM_UPNP_SOAP_E_ACTION_FAILED
* should be returned and UMS_SRS_SendVendorActionResp() should not be called.
*/
typedef int32_t (*UMS_SRS_VendorAction)(SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_result,
                                         void *priv,
                                         void *request_handle);

#endif /* UMS_SRS_CALLBACKS_H_ */

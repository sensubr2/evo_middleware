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

#ifndef SSM_UPNP_MOCK_H
#define SSM_UPNP_MOCK_H

#include <stdint.h>
#include <stdbool.h>

#include "ixml.h"

#include "system_common.h"

/** Callback prototype for state variable notifications
 *
 * @param[in] value - new value of the state variable
 *
 * @param[in] priv - private data registered in
 * #mock_SSM_registerStateVarListener
 */
typedef void (*state_var_cb)(const char *value, void *priv);

/** Have SSM invoke an action asynchronously */
SYSTEM_STATUS mock_UMS_AsyncAction( const char* actionName,
                                    IXML_Node *request,
                                    IXML_Document **response,
                                    int32_t* upnp_err);

/** Have SSM invoke an action synchronously */
SYSTEM_STATUS mock_UMS_SyncAction( const char* actionName,
                                   IXML_Node *request,
                                   IXML_Document **response,
                                   int32_t* upnp_err);

/** Register a callback for changes to a specific state variable made
 * by calls to SSM_UPNP_Device_Service_SetStateVariablesFromString or
 * SSM_UPNP_Device_Service_SetStateVariablesFromXML.
 *
 * Only a single callback per state variable is supported.
 *
 * @param[in] var_name State variable to monitor.
 *
 * @param[in] cb Function to call on change.
 *
 * @param[in] priv Private data returned in callback.
 *
 * @retval 0 Registered
 *
 * @retval -1 Variable not found
 */
int mock_SSM_registerStateVarListener(const char *var_name,
                                      state_var_cb cb,
                                      void *priv);

/** De-register a callback for state variable changes.
 *
 * @param[in] var_name State variable to stop monitoring.
 *
 * @retval 0 Unregistered
 *
 * @retval -1 Variable not found
 */
int mock_SSM_unregisterStateVarListener(const char *var_name);

/** Simulate the UPNP stack starting and stopping
 *
 * @param[in] start UPNP stack/network is coming up.
 */
void mock_ssm_upnp_start_stop(bool start);

/** Has SSM UPNP been started?
 *
 * @return true if started */
bool mock_ssm_upnp_is_running(void);

/** Has SSM been initialised?
 *
 * @return true if initialised */
bool mock_ssm_is_init(void);

/** How many (local) UPNP devices are available?
 *
 * @return Number of UPNP devices
 */
int mock_ssm_device_count(void);

/** How many (local) UPNP services are available?
 *
 * @return Number of UPNP services
 */
int mock_ssm_service_count(void);

/** Initialise the mock */
void mock_ssm_upnp_init(void);

/** Terminate the mock */
void mock_ssm_upnp_term(void);

/** Reset the mock */
void mock_ssm_upnp_reset(void);

/** Verify service type name
 *
 * @return true for a match */
bool check_service_type(const char *type);

/** Verify service cds version
 *
 * @return true for a match */
bool check_service_cds_version(uint8_t version);

#endif

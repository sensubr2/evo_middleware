/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 * 
 *  rg/pkg/dslhome/main/mt_cwmp.h * 
 * 
 * This file is Jungo's confidential and proprietary property. 
 * This file may not be copied, 
 * distributed or otherwise used in any way without 
 * the express prior approval of Jungo Ltd. 
 * For information contact info@jungo.com
 * 
 * 
 */

#ifndef _CWMP_METHODS_H_
#define _CWMP_METHODS_H_

#include "pan_conf.h"
#include "pan_cmd_reboot_reset.h"
#include "../cwmp_session.h"
#include "../cwmp_params.h"

typedef enum {
	CWMP_EVENT_CODE_BOOTSTRAP = 0,
	CWMP_EVENT_CODE_BOOT = 1,
	CWMP_EVENT_CODE_PERIODIC = 2,
	CWMP_EVENT_CODE_SCHEDULED = 3,
	CWMP_EVENT_CODE_VALUE_CHANGE = 4,
	CWMP_EVENT_CODE_KICKED = 5,
	CWMP_EVENT_CODE_CONNECTION_REQUEST = 6,
	CWMP_EVENT_CODE_TRANSFER_COMPLETE = 7,
	CWMP_EVENT_CODE_DIAGNOSTICS_COMPLETE = 8,
	CWMP_EVENT_CODE_M_DOWNLOAD = 9,
	CWMP_EVENT_CODE_M_UPLOAD = 10,	
	/* Non numeric events. Fixed constants for forward compatibility */
	CWMP_EVENT_CODE_METHOD_PREFIX = 1000,
	CWMP_EVENT_CODE_M_REBOOT = 1001,
} cwmp_event_code_t;

/* Initiates a transaction to ACS, using the event_code as event code in the
 * Inform message. If there is a session currently running - register the
 * request in the entity for later initiation, when current session is
 * completed.
 */
void mt_cwmp_init_transaction(cwmp_event_code_t event_code, char *command_key);

/* Close current session and all pending transaction requests. */
void mt_cwmp_uninit_transaction(void);

/* Set timeout for new sessions in milliseconds (doesn't affect current
 * session). If 0, new sessions become infinite. */
void mt_cwmp_session_timeout_set(int ms);

#if 0 //ylevi: leave this it can be good for debugging
/* CLI status */
void mt_cwmp_status(estream_t *e, int verbose);
#endif

void mt_cwmp_method_ops_register(cwmp_method_ops_t *ops);
void mt_cwmp_method_ops_unregister(cwmp_method_ops_t *ops);

void mt_cwmp_open(void);
void mt_cwmp_close(void);
void mt_cwmp_startup(void);
void mt_cwmp_shutdown(void);

void mt_cwmp_periodic_inform_refresh(void);
void mt_cwmp_acs_url_changed(void);
void mt_cwmp_update_auth_params(void);
/* CODE_CHANGE this method is added to allow custom RPC to indicate factory reset is required 
	params:
		context - pointer to active cwmp object
		factoryResetCmd - a string that will be handed over to RPA for handling.
			New value overrides previous value. String is freed when request is processed
			using 'PANOS_VFree'.
*/
void mt_cwmp_factory_reset_requested(void* context, const PAN_CMD_ResetOptions* factoryResetCmd);
void mt_cwmp_reboot_requested(void* context);

/* NDS_CODE trigger value-change checking and possibly transaction */
void mt_cwmp_trigger_value_change(const char *param_name, const char *param_value);

char *mt_cwmp_req_server_connection_request_URL_get(void);

/* NDS_CODE explicitly try to open a session and process queued items */
void mt_cwmp_retry_transaction(void);

/* NDS_CODE register a session failure handler. If no handler is registered the
default one is used. Function may be called at all times - even before mt_cwmp_startup() 
if not successful return true if failure should be counted */
typedef bool (*session_tracker_t)(bool successful);
int mt_cwmp_register_session_tracker(session_tracker_t handler);
bool default_session_tracker(bool successful);

#endif /* _CWMP_METHODS_H_ */

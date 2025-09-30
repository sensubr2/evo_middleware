/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 *
 *  rg/pkg/dslhome/main/mt_cwmp.c *
 *
 * This file is Jungo's confidential and proprietary property.
 * This file may not be copied,
 * distributed or otherwise used in any way without
 * the express prior approval of Jungo Ltd.
 * For information contact info@jungo.com
 *
 *
 */

#include "mt_cwmp.h"
#include "mt_cwmp_params.h"
#include "../cwmp_params.h"
#include "../cwmp_session.h"
#include "../cwmp_soap_encoder.h"
#include "../cwmp_soap_strings.h"
#include "../cwmp_rpc_methods.h"
#include "rg_conf_entries.h"
#include "misc_funcs.h"
#include "mt_reboot.h"
#include "mt_req_server.h"
#include "tr069_rpa.h"
#include "tr069_cfg.h"
#include "alloc.h"
#include "pan_common.h"
#include "event.h"
#include "pan_mt.h"
#include "pan_conf.h"
#include "pan_main.h"
#include "pan_cmd_reboot_reset.h"
#include "mt_cwmp_params_management_server.h"
#include "mt_transfer.h"
#include <sys/fcntl.h>

#define CWMP_MAX_TRANSACTION_REQUESTS 16
#define CWMP_RECONF_DELAY_MS 1000

#define DEFAULT_BOOT_TRANSACTION_DELAY 30000.0

#define TIMEOUT_DEFAULT  -1

/* Method manipulation handler list */
static cwmp_method_ops_t *method_ops = NULL;

static num2str_t event_codes_initializer[] = {
	{ CWMP_EVENT_CODE_BOOTSTRAP, "0 BOOTSTRAP" },
	{ CWMP_EVENT_CODE_BOOT, "1 BOOT" },
	{ CWMP_EVENT_CODE_PERIODIC, "2 PERIODIC" },
	{ CWMP_EVENT_CODE_SCHEDULED, "3 SCHEDULED" },
	{ CWMP_EVENT_CODE_VALUE_CHANGE, "4 VALUE CHANGE" },
	{ CWMP_EVENT_CODE_KICKED, "5 KICKED" },
	{ CWMP_EVENT_CODE_CONNECTION_REQUEST, "6 CONNECTION REQUEST" },
	{ CWMP_EVENT_CODE_TRANSFER_COMPLETE, "7 TRANSFER COMPLETE" },
	{ CWMP_EVENT_CODE_DIAGNOSTICS_COMPLETE, "8 DIAGNOSTICS COMPLETE" },
	{ CWMP_EVENT_CODE_METHOD_PREFIX, "M " },
	{ CWMP_EVENT_CODE_M_REBOOT, "M Reboot" },
	{ CWMP_EVENT_CODE_M_UPLOAD, "M Upload" },
	{ CWMP_EVENT_CODE_M_DOWNLOAD, "M Download" },
};
static lookup_t event_codes_lookup = {.table = event_codes_initializer, .len = ARRAY_SIZE(event_codes_initializer)};

static num2str_t session_errors_table[] = {
		{ CWMP_SESS_ERR_OK, "No error" },
		{ CWMP_SESS_ERR_FILE_NOT_FOUND, "File not found" },
		{ CWMP_SESS_ERR_NO_RESPONSE, "No response" },
		{ CWMP_SESS_ERR_INTERNAL_ERROR, "WGET internal error" },
		{ CWMP_SESS_ERR_HOSTNAME_RESOLUTION_ERROR, "Could not resolve host" },
		{ CWMP_SESS_ERR_HTTP_AUTH_ERROR, "HTTP authentication error" },
		{ CWMP_SESS_ERR_HTTP_SERVER_ERROR, "HTTP server error" },
		{ CWMP_SESS_ERR_OTHER_ERROR, "WGET other error" },
		{ CWMP_SESS_ERR_TLS_ERROR, "WGET TLS error" },
		{ CWMP_SESS_ERR_TIMEOUT_ERROR, "Timeout" },
		{ CWMP_SESS_ERR_BAD_XML, "Bad XML message" },
		{ CWMP_SESS_ERR_BAD_ENVELOPE, "Bad envelope" },
		{ CWMP_SESS_ERR_METHOD_NOT_FOUND, "Method not found" },
		{ CWMP_SESS_ERR_INTERNAL_SESSION_ERROR, "Internal session error" },
	};
static lookup_t session_errors = {.table = session_errors_table, .len = ARRAY_SIZE(session_errors_table)};

static void *mt_cwmp_inform_response(void *context, xml_t **args, cwmp_session_t *sess);

/* Reboot */
static void save_command_key(void *context, char *command_key);
static void reboot_request(void *context);
static void reboot_postpone(void *context, int postpone);
static void ack_transfer_complete(void *context, char *command_key);


static cwmp_session_methods_t mt_cwmp_session_methods_basic[] = {
	{ CWMP_INFORM_RESPONSE, mt_cwmp_inform_response, 1 },
	{ CWMP_GET_RPC_METHODS, cwmp_rpc_methods },
	{ CWMP_SET_PARAMETER_VALUES, cwmp_params_set_parameter_values },
	{ CWMP_GET_PARAMETER_VALUES, cwmp_params_get_parameter_values },
	{ CWMP_GET_PARAMETER_NAMES, cwmp_params_get_parameter_names },
	{ CWMP_SET_PARAMETER_ATTRIBUTES, cwmp_params_set_parameter_attributes },
	{ CWMP_GET_PARAMETER_ATTRIBUTES, cwmp_params_get_parameter_attributes },
#ifdef PAN_CFG_SUPPORT_ADD_REMOVE_OBJECT_RPC
	{ CWMP_ADD_OBJECT, cwmp_params_add_object },
	{ CWMP_DELETE_OBJECT, cwmp_params_delete_object },
#endif
	{ CWMP_REBOOT, mt_cwmp_reboot },
#ifdef PAN_CFG_SUPPORT_FILE_TRANSFER_RPC
	{ CWMP_DOWNLOAD, mt_cwmp_download },
    { CWMP_UPLOAD, mt_cwmp_upload },	
	{ CWMP_TRANSFER_COMPLETE_RESPONSE, mt_cwmp_transfer_complete_response, 1 },
#endif
	{ NULL }
};

static mt_cwmp_reboot_cb_t mt_cwmp_reboot_cb = {
	save_command_key,
	reboot_request,
};

static mt_cwmp_transfer_cb_t mt_cwmp_transfer_cb = {    
	ack_transfer_complete,
	reboot_postpone,
};

typedef struct transaction_request_t_tag {
	struct transaction_request_t_tag *next;
	cwmp_event_code_t event_code;
	char *command_key;
} transaction_request_t;

typedef struct {
	cwmp_session_t *sess;
	int boot_inform_sent; /* != 0 if Inform message was sent after boot */
	transaction_request_t *pending_requests;
	int unacked_requests; /* number of requests in pending_requests, which were
						   * sent in last Inform but not acked yet. */
	u32 inform_failures; /* number of Inform messages which were not acked */
	int passed_first_period;
	cwmp_param_t *cwmp_params;
	int reboot_requested;
	int factory_reset_requested;
	int reboot_postponed; /* number of clients who asked to postpone reboots.
						   * Used by download, to avoid reboots while download
						   * is in progress. */
	int init_blocked;
	mt_cwmp_transfer_t *transfer;
	char *auth_challenge; /* HTTP auth challenge to send on next transaction */
	/* CODE_CHANGE member added for factory reset command */
	PAN_CMD_ResetOptions factory_reset_command;
	/* NDS_CHANGE following fields used to be global in this file - moved here since changed between
	   runs */
	int session_timeout;
    int session_closed;
} cwmp_t;

static int mt_cwmp_next_retry_delay(cwmp_t * thisCwmp);

static transaction_request_t **transaction_request_find(transaction_request_t **list, cwmp_event_code_t event_code, char *command_key, int nskip, const char * func);
/*static char *transaction_request_dequeue(transaction_request_t **list, cwmp_event_code_t *event_code);*/ /* NDS Changed function, because PANOS_VFree is not a safe macro */
static void transaction_request_dequeue_and_free(transaction_request_t **list, cwmp_event_code_t *event_code); /* NDS new name to the function */
static void transaction_request_remove(transaction_request_t **list,
									   cwmp_event_code_t event_code, char *command_key);
static void uninit_transaction(cwmp_t *cwmp);

static cwmp_t *pThisCwmp = NULL;

/* NDS_CODE session failure handler */
session_tracker_t mt_cwmp_session_tracker = default_session_tracker;

static void init_transaction(cwmp_t *cwmp);
static void init_transaction_if_unblocked(void* data);

/* See: TR-069 Amendment-2, 3.7.1.5 Events, Table 7. */
static inline int is_cumulative_event_code(cwmp_event_code_t ecode)
{
	return ecode == CWMP_EVENT_CODE_M_REBOOT;
}

static void transaction_request_dequeue_and_free(transaction_request_t **list,
										 cwmp_event_code_t *event_code)
{
	transaction_request_t *tmp = *list;
	char *command_key = tmp->command_key;
	
	*list = tmp->next;
	if (event_code)
		*event_code = tmp->event_code;
	PANOS_VFree(tmp);

	PANOS_VFree(command_key); /* NDS change from: return command_key; */
}

static transaction_request_t **transaction_request_find(
	transaction_request_t **list, cwmp_event_code_t event_code,
	char *command_key, int nskip, const char * func)
{
	command_key=command_key==NULL ? "": command_key;
	rg_error (LINFO, "start transaction_request_t, list=%x, event_code=%d, command_key=%s, nskip=%d, calling_func=%s",
					list, event_code, command_key, nskip, func);
	if (NULL==list)
	{
		rg_error (LPANIC, "list==NULL");
		return list;
	}
	for (; *list && nskip--; list = &((*list)->next))
	{
		if (NULL==list)
		{
			rg_error (LPANIC, "list==NULL");
			return list;
		}
	}
	for (; *list && ((*list)->event_code != event_code ||
					 str_cmp((*list)->command_key, command_key)); list = &((*list)->next))
	{
		if (NULL==list)
		{
			rg_error (LPANIC, "list==NULL");
			return list;
		}
	}
	return list;
}
#define transaction_request_find(list,code,key,nskip) transaction_request_find(list,code,key,nskip, __FUNCTION__)

/* Add a new request to the list if there is no such entry already. Start the
 * search of existing entry after nskip entries. */
static void transaction_request_enqueue(transaction_request_t **list,
										cwmp_event_code_t event_code, char *command_key, int nskip)
{
	transaction_request_t **list_head = list;
	int i;

	if (*transaction_request_find(list, event_code, command_key, nskip))
		return; /* duplicate found */

	for (i = 0; *list; list = &(*list)->next, i++);
	if (i >= CWMP_MAX_TRANSACTION_REQUESTS)
		transaction_request_dequeue_and_free(list_head, NULL);
	*list = NULL;
	*list = zalloc_e(sizeof(transaction_request_t));
	(*list)->event_code = event_code;
	(*list)->command_key = strdup_null(command_key);
}


static void transaction_request_remove(transaction_request_t **list,
									   cwmp_event_code_t event_code, char *command_key)
{
	list = transaction_request_find(list, event_code, command_key, 0);
	if (*list)
		transaction_request_dequeue_and_free(list, NULL);
}

/* Scan the list and remove all elements which are duplicates of the first */
static void transaction_request_remove_duplicates(transaction_request_t *list)
{
	transaction_request_t **tmp;
	while (*(tmp = transaction_request_find(&list, list->event_code,
											list->command_key, 1)))
	{
		/* duplicate found - remove it */
		transaction_request_dequeue_and_free(tmp, NULL);
	}
}

static void mt_cwmp_periodic_inform(void *context)
{
	cwmp_t *cwmp = context;
	set_t **set = set_get(rg_conf, Scwmp "/" Speriodic_inform);
	int enabled = set_get_path_flag(set, Senabled);
	u32 interval_sec = set_get_path_u32(set, Sinterval);
	time_t t = set_get_path_int(set, Stime);
	
	rg_error(LDEBUG, "mt_cwmp:periodic_inform - enabled=%d, interval=%u, base_time=%d, boot_inform_sent %d ", enabled, interval_sec, t,cwmp->boot_inform_sent);

	if (!interval_sec || !enabled)
		return;

	if (cwmp->boot_inform_sent)
	{
		time_t current_time; 
		int diff;

		/* Initiate Inform */
		if (cwmp->passed_first_period)
			mt_cwmp_init_transaction(CWMP_EVENT_CODE_PERIODIC, NULL);
			
		cwmp->passed_first_period = 1;
		
		current_time =  PANOS_TIME_GetTime(); 
		diff = current_time - t;

		/* Calculate time to next notification */
		if (diff >= 0)
			interval_sec = interval_sec - diff % interval_sec;
		else
		{
			int temp_interval=(-diff % interval_sec);
			if ( temp_interval != 0 )
			{
				interval_sec =  temp_interval; 
			}
		}
	}
	rg_error(LDEBUG, "mt_cwmp: scheduling next periodic. enabled=%d, interval=%u, base_time=%d ", enabled, interval_sec, t);
	event_timer_set(1000.0 * interval_sec, mt_cwmp_periodic_inform, cwmp);
}

static void mt_cwmp_periodic_inform_cancel(cwmp_t *cwmp)
{
	event_timer_del(mt_cwmp_periodic_inform, cwmp);
	cwmp->passed_first_period = 0;
}

/* Find method by its name */
static cwmp_session_methods_t *method_find(char *method_string)
{
	cwmp_method_ops_t *ops;
	cwmp_session_methods_t *ret = NULL;

	for (ops = method_ops; ops; ops = ops->next)
	{
		for (ret = ops->method_table; ret->method_string; ret++)
		{
			if (!strcmp(ret->method_string, method_string))
				goto Found;
		}
	}
Found:
	return ret;
}

/* NDS_CODE default session tracker */
bool default_session_tracker(bool successful){
	if(!successful){
		if (1==pThisCwmp->inform_failures)
		{
			rg_error(LERR, "mt_cwmp: first failure of session. will retry later");
		}
		else
		{
			rg_error(LDEBUG, "mt_cwmp: session not established, will retry later");
		}
		event_timer_set(mt_cwmp_next_retry_delay(pThisCwmp), init_transaction_if_unblocked, pThisCwmp);
	}
	return !successful;
}

/* Method registration */
void mt_cwmp_method_ops_register(cwmp_method_ops_t *ops)
{
	ops->next = method_ops;
	method_ops = ops;
}

void mt_cwmp_method_ops_unregister(cwmp_method_ops_t *ops)
{
	cwmp_method_ops_t **it = &method_ops;

	for (; *it && *it != ops; it = &(*it)->next);
	if (*it)
		*it = (*it)->next;
}

/* Mandatory methods */
static void open_basic_methods(void *context)
{
	cwmp_t *cwmp = context;

	method_find(CWMP_INFORM_RESPONSE)->context = cwmp;
	method_find(CWMP_GET_RPC_METHODS)->context = cwmp_rpc_methods_open(method_ops);
	method_find(CWMP_SET_PARAMETER_VALUES)->context = cwmp->cwmp_params;
	method_find(CWMP_GET_PARAMETER_VALUES)->context = cwmp->cwmp_params;
	method_find(CWMP_GET_PARAMETER_NAMES)->context = cwmp->cwmp_params;
	method_find(CWMP_SET_PARAMETER_ATTRIBUTES)->context = cwmp->cwmp_params;
	method_find(CWMP_GET_PARAMETER_ATTRIBUTES)->context = cwmp->cwmp_params;
#ifdef PAN_CFG_SUPPORT_ADD_REMOVE_OBJECT_RPC
	method_find(CWMP_ADD_OBJECT)->context = cwmp->cwmp_params;
	method_find(CWMP_DELETE_OBJECT)->context = cwmp->cwmp_params;
#endif
	method_find(CWMP_REBOOT)->context = mt_cwmp_reboot_open(&mt_cwmp_reboot_cb, cwmp);
#ifdef PAN_CFG_SUPPORT_FILE_TRANSFER_RPC
	method_find(CWMP_UPLOAD)->context = cwmp->transfer;
    method_find(CWMP_DOWNLOAD)->context = cwmp->transfer;
    method_find(CWMP_TRANSFER_COMPLETE_RESPONSE)->context = cwmp->transfer;
#endif
}

static void close_basic_methods(void *context)
{
	method_find(CWMP_INFORM_RESPONSE)->context = NULL;
	cwmp_rpc_methods_close(method_find(CWMP_GET_RPC_METHODS)->context);
	mt_cwmp_reboot_close(method_find(CWMP_REBOOT)->context);
}

static cwmp_method_ops_t basic_method_ops =
{
	.open_methods = open_basic_methods,
	.close_methods = close_basic_methods,
	.method_table = mt_cwmp_session_methods_basic
};

/* Open all methods */
static void methods_open(cwmp_t *cwmp)
{
	cwmp_method_ops_t *it;

	for (it = method_ops; it; it = it->next)
		it->open_methods(cwmp);
}

/* Close all methods */
static void methods_close(cwmp_t *cwmp)
{
	cwmp_method_ops_t *it;

	for (it = method_ops; it; it = it->next)
		it->close_methods(cwmp);
}

/* Check if reboot is requested, and if allowed - perform reboot now */
static void reboot_check(cwmp_t *cwmp)
{
	if (!cwmp->reboot_requested || cwmp->sess || cwmp->reboot_postponed)
		return;

	/* NDS_CHANGE was: openrg_reboot(); */
	PAN_MAIN_Cmd_Reboot();
}

static void factory_reset_check(cwmp_t *cwmp)
{
	/* if several clients perform a download then factory reset is postponed,
	 * since it does a reboot at its end. */
	if (!cwmp->factory_reset_requested || cwmp->sess || cwmp->reboot_postponed)
		return;

	/* CODE_CHANGE rest of this function is Panorama's way to do things */
	PAN_MAIN_Cmd_Reset( &cwmp->factory_reset_command );
	
	
	/* initializing reset and reboot fields - Panorama takes care of that */
	cwmp->factory_reset_requested = 0;
	cwmp->reboot_requested = 0;
}


static void auth_challenge_changed(void *context, char *challenge)
{
	cwmp_t *cwmp = context;

	rg_error(LDEBUG, "Auth changed to %s", challenge);
	str_cpy(&cwmp->auth_challenge, challenge);
}

static void session_finished(void *context, cwmp_session_err_t err)
{
	cwmp_t *cwmp = context;
	
	rg_error(LDEBUG, "mt_cwmp: session finished");

        if (!cwmp->session_closed)
        {
            cwmp_session_close(cwmp->sess);
            cwmp->sess = NULL;
            cwmp->session_closed = 1;
        }

	factory_reset_check(cwmp);
	reboot_check(cwmp);

	if (cwmp->unacked_requests || err!=CWMP_SESS_ERR_OK)
	{
		UNUSED_ON_RELEASE(session_errors);
		rg_error(LDEBUG, "mt_cwmp: session error: %s", PAN_LOOKUP_Get(session_errors, err));
		if (mt_cwmp_session_tracker(false /*successful*/))
		{
			cwmp->inform_failures++;
		}
	}
	else
	{
		cwmp->inform_failures = 0;
		mt_cwmp_session_tracker(true /*successful*/);
		if (cwmp->pending_requests)
		{
			init_transaction_if_unblocked(cwmp);
		}
	}
}

static void add_inform_event(cwmp_t *cwmp, xml_t **event,
							 cwmp_event_code_t event_code, char *command_key)
{
	xml_t **event_struct = xml_add(event, CWMP_EVENT_STRUCT);
	const char* eventCodeStr = "";
	eventCodeStr = PAN_LOOKUP_Get(event_codes_lookup,event_code);
	if (eventCodeStr[0] == '\0')
	{
		eventCodeStr = PAN_LOOKUP_Get(event_codes_proj_lookup,event_code);
	}
	xml_set_str(event_struct, CWMP_EVENT_CODE, eventCodeStr);
	xml_set_str(event_struct, CWMP_COMMAND_KEY, command_key);
	rg_error ( LDEBUG, "adding inform event %s", eventCodeStr);
}

static xml_t *create_inform_message(cwmp_t *cwmp)
{
	xml_t *inform = xml_alloc(CWMP_NS(CWMP_INFORM));
	xml_t **device_id, **event, **param_list;
	transaction_request_t *req;
	int changed_params;
	int num_events = 0;
        cwmp_error_t err = {};
	
	rg_error ( LDEBUG, "start");

	device_id = xml_set(&inform, CWMP_DEVICE_ID);
	/* NDS_CODE query DeviceID parameters directly */
	cwmp_params_get_parameter_value(cwmp->cwmp_params, "Device.DeviceInfo.Manufacturer", device_id, CWMP_MANUFACTURER, &err);
	cwmp_params_get_parameter_value(cwmp->cwmp_params, "Device.DeviceInfo.ManufacturerOUI", device_id, CWMP_OUI, &err);
	cwmp_params_get_parameter_value(cwmp->cwmp_params, "Device.DeviceInfo.ProductClass", device_id, CWMP_PRODUCT_CLASS, &err);
	cwmp_params_get_parameter_value(cwmp->cwmp_params, "Device.DeviceInfo.SerialNumber", device_id, CWMP_SERIAL_NUMBER, &err);

	event = xml_set(&inform, CWMP_EVENT);
	for (req=cwmp->pending_requests, cwmp->unacked_requests=0;
		 req; req=req->next, cwmp->unacked_requests++)
	{
		add_inform_event(cwmp, event, req->event_code, req->command_key);
		++num_events;
		if (CWMP_EVENT_CODE_M_UPLOAD == req->event_code || CWMP_EVENT_CODE_M_DOWNLOAD == req->event_code)
		{
			add_inform_event(cwmp, event, CWMP_EVENT_CODE_TRANSFER_COMPLETE, NULL);
			++num_events;
		}
		/* pending_requests may hold duplicate entries in the following
		 * scenario: a new session is created, and before InformResponse is
		 * received - a new request, which is a duplicate of the one just sent,
		 * is added to the list; it is added, since the sent request is not yet
		 * acknowledged. If no InformResponse is received (e.g. ACS is down)
		 * then the next session retry will face the 2 duplicate entries.
		 */
		if (!is_cumulative_event_code(req->event_code))
			transaction_request_remove_duplicates(req);
	}

	xml_set_u32(&inform, CWMP_MAX_ENVELOPES, 1);
	xml_set_datetime(&inform, CWMP_CURRENT_TIME, PANOS_TIME_GetTime());
	xml_set_u32(&inform, CWMP_RETRY_COUNT, cwmp->inform_failures);

	param_list = xml_set(&inform, CWMP_PARAMETER_LIST);
	changed_params = cwmp_params_notify_inform(cwmp->cwmp_params, param_list);
	cwmp_add_array_type_attr(param_list, CWMP_NS(CWMP_PARAMETER_VALUE_STRUCT));

	/* NDS_CODE ignore value-change events during bootstrap */
	if (changed_params)
	{
		add_inform_event(cwmp, event, CWMP_EVENT_CODE_VALUE_CHANGE, NULL);
		++num_events;
	}
	cwmp_add_array_type_attr(event, CWMP_EVENT_STRUCT);

	if((0 == num_events) && (0 == cwmp->inform_failures))
	{
		rg_error ( LDEBUG, "no events queued and no previous failures - inform is dropped");
		xml_free(&inform);
		inform = NULL;
	}

	return inform;
}


static void init_transaction(cwmp_t *cwmp)
{
    xml_t *inform;
    char *envelope = NULL;
#ifdef UPDATE_PANORAMA_SERVERS_PORT 
    bool panReportDisable = FALSE;
#endif
    static cwmp_session_cb_t cwmp_session_cb = {
        session_finished,
        auth_challenge_changed
    };

    cwmp_session_params_t params = {
        .max_envelopes = 1,
        .acs_url = set_get_path_strz(rg_conf, Scwmp "/" Sacs_url),
        .username = set_get_path_strz(rg_conf, Scwmp "/" Susername),
        .passwd = set_get_path_unobscured(rg_conf, Scwmp "/" Spassword),
        .methods = method_ops,
        .timeout_ms = cwmp->session_timeout,
        .cert_file_path = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_CWMP_ACS__CA_CERT_FILE)->ds.string.buf,
        .auth_challenge = cwmp->auth_challenge
    };

    if ('\0' == params.acs_url[0])
    {
        /* simulating empty ACS URL to send bootstrap upon restoration */
        set_set_path_str(rg_conf, Scwmp "/" Slast_bootstrap_url, "");
        uninit_transaction(cwmp);
    }
    else
    {
#ifdef UPDATE_PANORAMA_SERVERS_PORT 
        if((panReportDisable=EVO_PAN_IsReportingDisabled()) == TRUE)
        {

            char  *tmpString = NULL;

            tmpString = (char*)malloc(strlen(params.acs_url)+2);
            strcpy(tmpString,params.acs_url);
            rg_error(LDEBUG, " Actual ACS URL \t%s\n",tmpString);
            if(replaceWithNewPort((char*)tmpString) != 0)
            {
                rg_error(LDEBUG, "Not able to modify the port num in URL");
            }
            
            rg_error(LDEBUG, " Modified ACS URL \t%s\n",tmpString);
            params.acs_url = tmpString;
        }   
#endif
        /* event_timer_del(init_transaction, cwmp); */

        /* value change events are added only as result of true change */
        transaction_request_remove(&cwmp->pending_requests, CWMP_EVENT_CODE_VALUE_CHANGE, NULL);
        
        /* Build Inform message */
        inform = create_inform_message(cwmp);
        if(inform)
        {
        /* Open session */
        cwmp->sess = cwmp_session_open(&params, &cwmp_session_cb, cwmp);
        cwmp->session_closed = 0;
        /* Send message */
        if (NULL!=cwmp->sess)
        {
            envelope = cwmp_soap_encode_envelope(&inform, NULL, cwmp_session_get_csb(cwmp->sess));
            xml_free(&inform);
            if (envelope)
            {   
            cwmp_session_send_envelope(cwmp->sess, envelope, 1);
            }
        }
        }
    }
#ifdef UPDATE_PANORAMA_SERVERS_PORT 
    if(panReportDisable == TRUE)
    {
        free(params.acs_url);
    }   
#endif
        
    PANOS_VFree(params.passwd);
}

static void init_transaction_if_unblocked(void *data)
{
    cwmp_t *cwmp = data;
    
    /* NDS_CHANGE was: if (!cwmp->init_blocked && !cwmp->sess && !cwmp->unacked_requests) */
    if (!cwmp->init_blocked && !cwmp->sess)
	init_transaction(cwmp);
    else if (cwmp->init_blocked)
    {
        	rg_error (LDEBUG, "TRANSACTION BLOCKED");
    }
    else
    {
   	rg_error (LDEBUG, "TRANSACTION BLOCKED: cwmp_session not NULL");
    }
}

void mt_cwmp_init_transaction(cwmp_event_code_t event_code, char *command_key)
{
	cwmp_t *cwmp = pThisCwmp;

	if (!cwmp)
		return;
	transaction_request_enqueue(&cwmp->pending_requests, event_code,
								command_key, cwmp->unacked_requests);
	init_transaction_if_unblocked(cwmp);
}

static void uninit_transaction(cwmp_t *cwmp)
{
	event_timer_del(init_transaction_if_unblocked, cwmp);
	cwmp->reboot_requested = 0;
	cwmp->factory_reset_requested = 0;
	cwmp->unacked_requests = 0;
	while (cwmp->pending_requests)
		transaction_request_dequeue_and_free(&cwmp->pending_requests, NULL);

	if (!cwmp->sess)
		return;

	cwmp_session_close(cwmp->sess);
	cwmp->sess = NULL;
        cwmp->session_closed = 1;
}

void mt_cwmp_uninit_transaction(void)
{
	if (!pThisCwmp)
		return;
	uninit_transaction(pThisCwmp);
}

void mt_cwmp_session_timeout_set(int ms)
{
	if(pThisCwmp){
	pThisCwmp->session_timeout = ms;
	}
}

static void *mt_cwmp_inform_response(void *context, xml_t **args,
									 cwmp_session_t *sess)
{
	cwmp_t *cwmp = context;
	transaction_request_t **list = &cwmp->pending_requests;
	set_t **set;
	int i;
	for (i = cwmp->unacked_requests; i && *list; i--)
	{
		/* TransferComplete events are removed in mt_download */
		if ((*list)->event_code != CWMP_EVENT_CODE_TRANSFER_COMPLETE)
		{
			transaction_request_dequeue_and_free(list, NULL);
			cwmp->unacked_requests--;
		}
		else
			list = &(*list)->next;
	}
	cwmp->boot_inform_sent = 1;
	set_set_path_str(rg_conf, Scwmp "/" Slast_bootstrap_url,
					 cwmp_session_url(cwmp->sess));
	set_free(set_get(rg_conf, Scwmp "/" Scommand_key));

	/* Clean ack'ed events.
	 * InformResponse serves as an ack on events sent by its respective Inform.
	 * Thus, we delete all boot events that were sent in the last Inform
	 * and keep those that were added *since* the last Inform.
	 */
	set = set_get(rg_conf, Scwmp "/" Snext_boot_events);
	for (set = set_get_son(set, 0); set; )
	{
		if (set_get_path_int(set, Ssent))
			set_free(set);
		else
			set = set_get_next(set);
	}
	cwmp_params_notify_inform_response(cwmp->cwmp_params);
    mt_cwmp_transfer_inform_new_session(cwmp->transfer, sess);
	return NULL;
}

static void mt_cwmp_boot_transaction(void *context);
static cwmp_params_cb_t cwmp_params_cb;

/* NDS_CODE CHANGE - DELETED mt_dsl_home_port_get & mgt_srv_dsl_home */

/* NDS_CODE BEGIN - restore active params registration after reboot */
/* implements cwmp_params_notification_iter_cb_t */
static int restore_active_param_registration(void *cb_context, char *name, char *notified_value)
{
	cwmp_param_handler_t *handler;
	u32 indexes[MAX_CWMP_INDEXES];
	int n_indexes;
	int ret = 0;
	
	if(cwmp_params_find_param((cwmp_param_t*)cb_context, name, &handler, indexes, &n_indexes)){
		switch(handler->type){
			case CWMP_PARAM_TYPE_OBJECT:
			case CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT:
				break;
			default:
				(void)tr069_rpa_set_param_notification(handler, indexes, n_indexes, CWMP_NOTIFICATION_ACTIVE);
				break;
		}
	}

	return ret;
}

static void mt_cwmp_register_active_params(void *ctx)
{
	cwmp_t *cwmp=(cwmp_t*)ctx;
	
	/*
	   1. find all active params using mt_cwmp_params_notification_iter
	   2.for each param, translate to handler using cwmp_params_find_param
	   then call tr069_rpa
	   this func should be scheduled for call right after the boot transaction
	*/
	mt_cwmp_params_notification_iter(cwmp/* not really needed */, 1 /* active only */,
									 restore_active_param_registration, cwmp->cwmp_params);
}

/* implement tr-69 retry delay intervals */
static int cwmp_retry_attempts[] = { 5000, 10000, 20000, 40000, 80000, 160000, 320000, 640000, 1280000, 2560000 };

static int mt_cwmp_next_retry_delay(cwmp_t* thisCwmp)
{
	int retry_attempt = thisCwmp->inform_failures;
	int max_index = (int)(sizeof(cwmp_retry_attempts)/sizeof(cwmp_retry_attempts[0])) - 1;
	retry_attempt = retry_attempt <= max_index ? thisCwmp->inform_failures : max_index;
	return (rand() % cwmp_retry_attempts[retry_attempt]) + cwmp_retry_attempts[retry_attempt];
}
/* NDS_CODE END */

void mt_cwmp_startup(void)
{
	PAN_ATTR_VAL attrVal = PAN_UTIL_aDATA_INITIALIZER;

	/* update the initial active ACS URL*/
	attrVal.dt = PAN_DATATYPE_string;
	attrVal.ds.string.buf = set_get_path_strz(rg_conf, Scwmp "/" Sacs_url);
	PAN_CONF_ATTR_Set(PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL, &attrVal);

	pThisCwmp = zalloc_e(sizeof(cwmp_t));
	
	pThisCwmp->session_timeout = TIMEOUT_DEFAULT;
	
	cwmp_session_init(); /* TODO check and handle errors */
	mt_transfer_init();

	pThisCwmp->cwmp_params = cwmp_params_open(&cwmp_params_cb, pThisCwmp);
	pThisCwmp->transfer = mt_transfer_open(&mt_cwmp_transfer_cb, pThisCwmp);
	methods_open(pThisCwmp);
	/* NDS_CODE_CHANGE was:
	   mt_cwmp_params_register(pThisCwmp->cwmp_params);
	   Now tr069_rpa is responsible for that
	*/
	tr069_rpa_registerParams(pThisCwmp->cwmp_params);

	(void)PAN_MT_CallByRef((PAN_MT_CB)mt_req_server_open, NULL);
	
	/* Must be started after all devices are set */
#ifdef PANORAMA_BOOT_TRANSACTION_DELAY
	event_timer_set(PANORAMA_BOOT_TRANSACTION_DELAY, mt_cwmp_boot_transaction, NULL);
	event_timer_set(PANORAMA_BOOT_TRANSACTION_DELAY*2, mt_cwmp_periodic_inform, pThisCwmp);	
#else
	/* Delayed periodic transaction also as it's interval calulation is dependant on boot transaction */
	event_timer_set(DEFAULT_BOOT_TRANSACTION_DELAY, mt_cwmp_boot_transaction, NULL);
	event_timer_set(DEFAULT_BOOT_TRANSACTION_DELAY*2, mt_cwmp_periodic_inform, pThisCwmp);	
#endif	
	

	/* NDS_CODE re-register active param notifications */
	event_timer_set(0.0, mt_cwmp_register_active_params, pThisCwmp);
}

void mt_cwmp_shutdown(void)
{
	if (NULL==pThisCwmp)
	{
		rg_error ( LERR, "mt_cwmp_shutdown call even though pThisCwmp is null");
		return;
	}

	mt_req_server_close();

	mt_cwmp_periodic_inform_cancel(pThisCwmp);

	uninit_transaction(pThisCwmp);

	/* NDS_CODE_CHANGE was:
	   mt_cwmp_params_unregister(pThisCwmp->cwmp_params);
	   Now tr069_rpa is responsible for that
	*/
	tr069_rpa_unregisterParams(pThisCwmp->cwmp_params);

	methods_close(pThisCwmp);
    mt_transfer_close(pThisCwmp->transfer);	
	cwmp_params_close(pThisCwmp->cwmp_params);
	mt_transfer_term();
	cwmp_session_term();	

	event_timer_del(mt_cwmp_boot_transaction, NULL);

	str_free(&pThisCwmp->auth_challenge);
	PANOS_VFree(pThisCwmp);
	pThisCwmp = NULL;
}

void mt_cwmp_close(void)
{
	mt_cwmp_method_ops_unregister(&basic_method_ops);
	if (pThisCwmp)
		mt_cwmp_shutdown();
}

static int mt_cwmp_should_send_bootstrap(void)
{
    int result = FALSE;
    char * acs_url = NULL;
#ifdef UPDATE_PANORAMA_SERVERS_PORT
    bool panReportDisable = FALSE;
    char  *tmpString = NULL;
#endif /* UPDATE_PANORAMA_SERVERS_PORT */

    acs_url = set_get_path_strz(rg_conf, Scwmp "/" Sacs_url);

#ifdef UPDATE_PANORAMA_SERVERS_PORT
    if (((panReportDisable=EVO_PAN_IsReportingDisabled()) == TRUE) && (acs_url !=NULL))
    {
        tmpString = (char*)malloc(strlen(acs_url)+2);
        if (tmpString != NULL)
        {
            strcpy(tmpString,acs_url);
            rg_error(LDEBUG, " Actual ACS URL \t%s\n",tmpString);
            if (replaceWithNewPort((char*)tmpString) != 0)
            {
                rg_error(LDEBUG, "Not able to modify the port num in URL");
                /* URL in wrong format , Send Bootstrap evet */
                free(tmpString);
                return TRUE;
            }
            rg_error(LDEBUG, " Modified ACS URL \t%s\n",tmpString);
            acs_url = tmpString;
        }
    }
#endif /* UPDATE_PANORAMA_SERVERS_PORT */
    //ylevi: TODO get the persistant stored bit that indicate whether we should send a bootstrap here and return it
    result =  strcmp(acs_url, set_get_path_strz(rg_conf, Scwmp "/" Slast_bootstrap_url));

#ifdef UPDATE_PANORAMA_SERVERS_PORT
    if (tmpString != NULL)
    {
        free(tmpString);
    }
#endif /* UPDATE_PANORAMA_SERVERS_PORT */

    return result;
}

static void save_parameter_key(void *context, char *parameter_key)
{
	set_set_path_str(rg_conf, Scwmp "/" Sparameter_key, parameter_key);
}

static void save_command_key(void *context, char *command_key)
{
	set_set_path_str(rg_conf, Scwmp "/" Scommand_key, command_key);
}

static void periodic_inform_refresh_delayed(void *unused){
	//this func is called whenever there is a change in Speriodic_inform (by mt_cwmp_params_management_server.c)
	if (pThisCwmp){
		mt_cwmp_periodic_inform_cancel(pThisCwmp);
		mt_cwmp_periodic_inform(pThisCwmp);
	}
}

void mt_cwmp_periodic_inform_refresh(void){
	event_timer_set(0.0, periodic_inform_refresh_delayed, NULL);
}

void mt_cwmp_update_auth_params(void){
	if (pThisCwmp && pThisCwmp->sess)
	{
		char * tmp=set_get_path_unobscured(rg_conf, Scwmp "/" Spassword);
		cwmp_session_update_auth_params(pThisCwmp->sess,
										set_get_path_strz(rg_conf, Scwmp "/" Susername),
										tmp);
		PANOS_VFree(tmp);
	}
}

void mt_cwmp_acs_url_changed(void){
	PAN_ATTR_VAL attrVal = PAN_UTIL_aDATA_INITIALIZER;
	attrVal.dt = PAN_DATATYPE_string;
	attrVal.ds.string.buf = set_get_path_strz(rg_conf, Scwmp "/" Sacs_url);
	PAN_CONF_ATTR_Set(PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL, &attrVal);
	if (!pThisCwmp){
		/* do nothing */
	}
#ifndef PAN_NO_BOOTSTRAP_ON_ACSURL_CHANGE_IN_OCT
// Prevented the bootstrapping on ACS server IP change as per customer[DBS] request
	else if(mt_cwmp_should_send_bootstrap()){
		rg_error ( LDEBUG, "mt_cwmp_acs_url_changed: new ACS url");
		pThisCwmp->inform_failures=0;
		mt_cwmp_periodic_inform_cancel(pThisCwmp);
		mt_cwmp_init_transaction(CWMP_EVENT_CODE_BOOTSTRAP, NULL);
		mt_cwmp_periodic_inform(pThisCwmp);
	}
	else{
		mt_cwmp_retry_transaction();
	}
#endif
}

/* CODE_CHANGE new method */
void mt_cwmp_reboot_requested(void* context)
{
	cwmp_t *cwmp = context;
	cwmp->reboot_requested = 1;
}

/* CODE_CHANGE new method */
void mt_cwmp_factory_reset_requested(void* context, const PAN_CMD_ResetOptions* resetOptions)
{
	cwmp_t *cwmp = context;
	cwmp->factory_reset_requested = 1;
	memcpy(	&cwmp->factory_reset_command, resetOptions, sizeof(PAN_CMD_ResetOptions) );
}

/* NDS_CODE new method */
void mt_cwmp_trigger_value_change(const char *param_name, const char *param_value)
{
	if(pThisCwmp)
	{
		/* If VALUE_CHANGED transaction request is pending - return here and avoid
		   the lengthy call to cwmp_params_notify_is_changed() */
		if (*transaction_request_find(&pThisCwmp->pending_requests,
									  CWMP_EVENT_CODE_VALUE_CHANGE, NULL, pThisCwmp->unacked_requests))
		{
			return;
		}

		if (mt_cwmp_check_and_init_active_param(param_name, param_value))
		{
			mt_cwmp_init_transaction(CWMP_EVENT_CODE_VALUE_CHANGE, NULL);
		}
	}
}

static void reboot_request(void *context)
{
	cwmp_t *cwmp = context;
	char *command_key = set_get_path_str(rg_conf, Scwmp "/" Scommand_key);
	set_t **set;
	xml_t *resp = xml_alloc(CWMP_NS(CWMP_REBOOT_RESPONSE));
	
	cwmp->reboot_requested = 1;
	reboot_check(cwmp);

	/* Save this event in rg_conf, so that it will be acked on the
	 * next Inform */
	set = set_set(rg_conf, Scwmp "/" Snext_boot_events);
	set = set_index_add(set, SET_IDX_ADD_AUTO);
	set_set_path_int(set, Scode, CWMP_EVENT_CODE_M_REBOOT);
	set_set_path_str(set, Skey, command_key);
	/* NDS_CHANGE */
	PAN_CONF_SaveConf();

	cwmp_session_method_return(cwmp->sess, resp);
}

#if 0
static int factory_reset_request(void *context)
{
	cwmp_t *cwmp = context;

	/* check first to prevent lost of current configuration */
	if (cCONFIG_RG_FACTORY_SETTINGS && !mt_rg_conf_factory_settings_exists())
		return -1;
		
	cwmp->factory_reset_requested = 1;
	
	return 0;
}
#endif
static void reboot_postpone(void *context, int postpone)
{
	cwmp_t *cwmp = context;

	if (postpone)
		cwmp->reboot_postponed++;
	else
	{
		cwmp->reboot_postponed--;
		factory_reset_check(cwmp);
		reboot_check(cwmp);
	}
}

static void ack_transfer_complete(void *context, char *command_key)
{
	cwmp_t *cwmp = context;

	transaction_request_remove(&cwmp->pending_requests,
							   CWMP_EVENT_CODE_TRANSFER_COMPLETE, command_key);
	cwmp->unacked_requests--;
}


static cwmp_params_cb_t cwmp_params_cb = {
	mt_cwmp_params_get_attributes,
	mt_cwmp_params_set_attributes,
	mt_cwmp_params_delete_attributes,
	mt_cwmp_params_notification_iter,
	mt_cwmp_params_get_notified_value,
	mt_cwmp_params_set_notified_value,
	save_parameter_key,
	save_command_key,
	reboot_request,
};

#if 0
static mt_cwmp_factory_reset_cb_t mt_cwmp_factory_reset_cb = {
	factory_reset_request,
};
#endif

static void mt_cwmp_boot_transaction(void *context)
{
	set_t **set;
	const char *acs_url = set_get_path_strz(rg_conf, Scwmp "/" Sacs_url);

	if (!pThisCwmp)
		return;

	/* Send _all_ boot transaction information events */
	pThisCwmp->init_blocked = 1;
        rg_error(LINFO, "blocked transaction");

	/* set default URL in case the active URL is not yet set */
	if ('\0' == acs_url[0])
	{
	    acs_url = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL)->ds.string.buf;

	    if('\0' == acs_url[0])
	    {
		acs_url = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL)->ds.string.buf;
	    }
	    mt_cwmp_param_management_server_set_acs_url(acs_url, NULL);
	}

	/* Initiate Inform */
	if (mt_cwmp_should_send_bootstrap())
	{
		transaction_request_enqueue(&pThisCwmp->pending_requests,
									CWMP_EVENT_CODE_BOOTSTRAP, NULL,
									pThisCwmp->unacked_requests);
	}
	mt_cwmp_init_transaction(CWMP_EVENT_CODE_BOOT,
							 set_get_path_str(rg_conf, Scwmp "/" Scommand_key));
	set = set_get(rg_conf, Scwmp "/" Snext_boot_events);
	for (set = set_get_son(set, 0); set; set = set_get_next(set))
	{
		mt_cwmp_init_transaction(set_get_path_int(set, Scode),
								 set_get_path_str(set, Skey));
		set_set_path_flag(set, Ssent, 1);
	}

	pThisCwmp->init_blocked = 0;
        rg_error(LINFO, "unblocked transaction");
	init_transaction_if_unblocked(pThisCwmp);
	RNC_CFG_SetODSCommunicationTimeOut(15);
}

void mt_cwmp_open(void)
{
	mt_cwmp_method_ops_register(&basic_method_ops);
}

char *mt_cwmp_req_server_connection_request_URL_get(void)
{
	return mt_req_server_connection_request_URL_get();
}

/* NDS_CODE external session failure handler */
void mt_cwmp_retry_transaction(void)
{
	init_transaction_if_unblocked(pThisCwmp);
}

int mt_cwmp_register_session_tracker(session_tracker_t handler)
{
	mt_cwmp_session_tracker = handler;
	return 0;
}



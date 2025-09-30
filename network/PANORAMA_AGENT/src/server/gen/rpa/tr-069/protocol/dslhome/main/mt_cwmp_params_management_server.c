/* LICENSE_CODE JUNGO */

#include <ctype.h>

#include "mt_cwmp_params_management_server.h"
#include "rg_conf_entries.h"
#include "misc_funcs.h"
#include "mt_cwmp.h"
#include "mt_req_server.h"
#include "tr069_rpa.h"
#include "pan_utils.h"

#ifdef PAN_CFG_HTTP_CNR
static cwmp_param_status_t set_cnr_user_pass(cwmp_param_handler_t *param,
	 u32 indexes[MAX_CWMP_INDEXES], cwmp_param_value_t value, cwmp_error_t *err);

static cwmp_param_status_t set_cnr_user_pass(cwmp_param_handler_t *param,
	 u32 indexes[MAX_CWMP_INDEXES], cwmp_param_value_t value, cwmp_error_t *err)
{
	cwmp_param_status_t ret = CWMP_PARAM_STATUS_OK;
	if((value.string == NULL) || (value.string[0] == '\0'))
	{
	cwmp_error_set(err, CWMP_ERR_INVALID_PARM_VAL, "%s value must not be empty", param->name);
	}
	else {
	ret = mt_cwmp_param_gen_set(param, indexes, value, err);
	if(ret == CWMP_PARAM_STATUS_OK)
	{
		mt_req_server_update_auth_params();
	}
	}
	return CWMP_PARAM_STATUS_OK;
}
#endif /* #ifdef PAN_CFG_HTTP_CNR */

static cwmp_param_status_t set_user_pass(cwmp_param_handler_t *param,
	 u32 indexes[MAX_CWMP_INDEXES], cwmp_param_value_t value, cwmp_error_t *err)
{
	cwmp_param_status_t ret;
	ret = mt_cwmp_param_gen_set(param, indexes, value, err);
	if(ret == CWMP_PARAM_STATUS_OK)
	{
		mt_cwmp_update_auth_params();
	}
	return ret;
}

/* Set the URL and verifies its protocol (must be http[s]) and the absence of
 * username/password */
static cwmp_param_status_t mt_cwmp_param_url_set(
	struct cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES],
	cwmp_param_value_t value, cwmp_error_t *err)
{
	mt_cwmp_param_management_server_set_acs_url(value.string, err);
	return CWMP_PARAM_STATUS_OK;
}


static cwmp_param_status_t mt_cwmp_param_periodic_inform_enable_set(
	struct cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES],
	cwmp_param_value_t value, cwmp_error_t *err)
{
	mt_cwmp_periodic_inform_refresh(); //TODO: call this func only if there is a change in the param
	return mt_cwmp_param_gen_set(param, indexes, value, err);
}

static cwmp_param_status_t mt_cwmp_param_periodic_inform_interval_set(
	struct cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES],
	cwmp_param_value_t value, cwmp_error_t *err)
{
	if (value.uint32){
		mt_cwmp_periodic_inform_refresh(); //TODO: call this func only if there is a change in the param
		return mt_cwmp_param_gen_set(param, indexes, value, err);
	}

	cwmp_error_set(err, CWMP_ERR_INVALID_PARM_VAL, "Interval must not be zero");
	return CWMP_PARAM_STATUS_OK;
}

static cwmp_param_value_t mt_cwmp_param_periodic_inform_time_get(
	cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES],
	cwmp_error_t *err)
{
	cwmp_param_value_t retval;

	if (set_get_path_flag(rg_conf, Scwmp "/" Speriodic_inform "/" Stime_set))
	retval = mt_cwmp_param_gen_get(param, indexes, err);
	else
	retval.date = 0;

	return retval;
}

static cwmp_param_status_t mt_cwmp_param_periodic_inform_time_set(
	struct cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES],
	cwmp_param_value_t value, cwmp_error_t *err)
{
	cwmp_param_value_t new_value = value;

	/* If "Unknown Time" was set, we get 0 here, but we would like to
	 * randomize PeriodicInformTime instead of setting it to 0 */
	if (!value.date)
	new_value.date = rand();

	/* cwmp/periodic_inform/time_set will tell us whether a correct time
	 * was set in PeriodicInformTime, or "Unknown Time" was sent */
	set_set_path_flag(rg_conf, Scwmp "/" Speriodic_inform "/" Stime_set, value.date ? 1 : 0);
	mt_cwmp_periodic_inform_refresh(); //TODO: call this func only if there is a change in the param
	return mt_cwmp_param_gen_set(param, indexes, new_value, err);
}

/* we don't currently support it, might be changed in the future */
static cwmp_param_value_t mt_cwmp_param_upgrades_managed_get(
	cwmp_param_handler_t *param,
	u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err)
{
	cwmp_param_value_t retval;

	retval.boolean = 0;
	return retval;
}
/* we don't currently support it, might be changed in the future */
static cwmp_param_status_t mt_cwmp_param_upgrades_managed_set(
	struct cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES],
	cwmp_param_value_t value, cwmp_error_t *err)
{
	if(value.boolean != 0)
	{
		err->code = CWMP_ERR_INVALID_PARM_VAL;
	}
	return CWMP_PARAM_STATUS_OK;
}


#ifdef PAN_CFG_HTTP_CNR
static cwmp_param_value_t mt_cwmp_connection_request_URL_get(
	cwmp_param_handler_t *param,
	u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err)
{
	cwmp_param_value_t retval;

	retval.string = mt_cwmp_req_server_connection_request_URL_get();
	return retval;
}
#endif

cwmp_param_handler_t mt_cwmp_param_management_server_handlers[] = {

	{ PON_management_server, CWMP_PARAM_TYPE_OBJECT,
		CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .object_cb = { cwmp_params_always_exists } } },

	{ MGMT_SERVER_URL, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ_WRITE, CWMP_NOTIFY_DISABLED, NULL,
	{ .simple_cb = { mt_cwmp_param_gen_get, mt_cwmp_param_url_set} },
	Scwmp "/" Sacs_url},

	{ MGMT_SERVER_Username, CWMP_PARAM_TYPE_STRING,
	CWMP_PARAM_ACCESS_READ_WRITE, CWMP_NOTIFY_DISABLED, NULL,
	{ .simple_cb = { mt_cwmp_param_gen_get, set_user_pass} },
	Scwmp "/" Susername},

	{ MGMT_SERVER_Password, CWMP_PARAM_TYPE_STRING,
	CWMP_PARAM_ACCESS_WRITE, CWMP_NOTIFY_DISABLED, NULL,
	{ .simple_cb = { mt_cwmp_param_gen_get, set_user_pass} },
	Scwmp "/" Spassword},

	{ MGMT_SERVER_PeriodicInformEnable, CWMP_PARAM_TYPE_BOOLEAN,
	CWMP_PARAM_ACCESS_READ_WRITE, CWMP_NOTIFY_DISABLED, NULL,
	{ .simple_cb = { mt_cwmp_param_gen_get, mt_cwmp_param_periodic_inform_enable_set} },
	Scwmp "/" Speriodic_inform "/" Senabled},

	{ MGMT_SERVER_PeriodicInformInterval, CWMP_PARAM_TYPE_UNSIGNED_INT,
	CWMP_PARAM_ACCESS_READ_WRITE, CWMP_NOTIFY_DISABLED, NULL,
	{ .simple_cb = { mt_cwmp_param_gen_get,
		mt_cwmp_param_periodic_inform_interval_set} },
	Scwmp "/" Speriodic_inform "/" Sinterval},

	{ MGMT_SERVER_PeriodicInformTime, CWMP_PARAM_TYPE_DATETIME,
	CWMP_PARAM_ACCESS_READ_WRITE, CWMP_NOTIFY_DISABLED, NULL,
	{ .simple_cb = { mt_cwmp_param_periodic_inform_time_get,
	mt_cwmp_param_periodic_inform_time_set} },
	Scwmp "/" Speriodic_inform "/" Stime},

	{ MGMT_SERVER_ParameterKey, CWMP_PARAM_TYPE_STRING,
	CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_FORCE_INFORM, NULL,
	{ .simple_cb = { mt_cwmp_param_gen_get } },
	Scwmp "/" Sparameter_key},

	{ MGMT_SERVER_UpgradesManaged, CWMP_PARAM_TYPE_BOOLEAN,
	CWMP_PARAM_ACCESS_READ_WRITE, CWMP_NOTIFY_DISABLED, NULL,
	{ .simple_cb = { mt_cwmp_param_upgrades_managed_get,
		mt_cwmp_param_upgrades_managed_set} },
	},

#ifdef PAN_CFG_HTTP_CNR
	{ MGMT_SERVER_ConnectionRequestURL, CWMP_PARAM_TYPE_STRING,
	CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_NONE, NULL,
	{ .simple_cb = { mt_cwmp_connection_request_URL_get} },
	},
	{ MGMT_SERVER_ConnectionRequestUsername, CWMP_PARAM_TYPE_STRING,
	CWMP_PARAM_ACCESS_READ_WRITE, CWMP_NOTIFY_DISABLED, NULL,
	{ .simple_cb = { mt_cwmp_param_gen_get, set_cnr_user_pass} },
	Scwmp "/" Sconn_req_username},
	{ MGMT_SERVER_ConnectionRequestPassword, CWMP_PARAM_TYPE_STRING,
	CWMP_PARAM_ACCESS_WRITE, CWMP_NOTIFY_DISABLED, NULL,
	{ .simple_cb = { mt_cwmp_param_gen_get, set_cnr_user_pass} },
	Scwmp "/" Sconn_req_password},
#endif
	{ NULL }
};
const cwmp_param_handler_t* management_server_handlers = mt_cwmp_param_management_server_handlers;

static int validate_acs_url(const char *acs_url)
{
    int rv = -1;
    PAN_URL_INDEX urlIdx;
    const char *allowedProtocols[] = {"http","https"};
    char protocol[10];
    uint32_t idx;

    PANOS_DECLARE_FUNCTION("validate_acs_url");

    if(PAN_STATUS_OK != PAN_URL_MkIndex(acs_url, strlen(acs_url), &urlIdx))
    {
	PANOS_LOG_WARN("URL=%s parsing failed", acs_url);
	goto Exit;
    }

    if(urlIdx.protocol.len > sizeof(protocol))
    {
	PANOS_LOG_WARN("URL=%s protocol parsing failed", acs_url);
	goto Exit;
    }

    memcpy(protocol, urlIdx.protocol.ptr, urlIdx.protocol.len);
    for(idx = 0U ; idx < urlIdx.protocol.len ; ++idx){
	protocol[idx] = tolower(protocol[idx]);
    }

    for(idx = 0U ; idx < ARRAY_SIZE(allowedProtocols) ; ++idx){
	if(urlIdx.protocol.len == strlen(allowedProtocols[idx]) &&
	   ! memcmp(protocol, allowedProtocols[idx],urlIdx.protocol.len)){
	    break;
	}
    }

    if (idx >= ARRAY_SIZE(allowedProtocols))
    {
	PANOS_LOG_WARN("URL=%s protocol=%s is not supported", acs_url, protocol);
	goto Exit;
    }

    if (NULL != urlIdx.username.ptr || NULL != urlIdx.password.ptr)
    {
	PANOS_LOG_WARN("URL=%s username/password not supported", acs_url);
	goto Exit;
    }

    rv = 0;

Exit:
    
    return rv;
}

/* Set the URL and verifies its protocol (must be http[s]) and the absence of
* username/password */
int mt_cwmp_param_management_server_set_acs_url(const char *acs_url, cwmp_error_t *err)
{
	cwmp_error_code_t errCode = CWMP_ERR_NO_ERROR;
	const char *errStr = "";
	int rv = -1;
	const char* current_url = set_get_path_strz(rg_conf, Scwmp "/" Sacs_url);

	if(NULL == acs_url)
	{
	    /* general guard, case should not happen */
	    errCode=CWMP_ERR_INTERNAL_ERROR;
	    errStr="Internal error";
	    goto Exit;
	}

        /* processing only if URL has changed */
	if(strcmp(current_url, acs_url))
	{
	    /* empty URL is ligitimate (when turning CWMP off), other than that
	       URL should be valid */
	    if('\0' != acs_url[0])
	    {
		if(validate_acs_url(acs_url))
		{
		    errCode=CWMP_ERR_INVALID_PARM_VAL;
		    errStr="invalid URL";
		    goto Exit;
		}
	    }
	    set_set_path_str(rg_conf, Scwmp "/" Sacs_url, (char*)acs_url);
	    mt_cwmp_acs_url_changed();    
	}
	
	rv = 0;

Exit:

	if(errCode != CWMP_ERR_NO_ERROR)
	{
		rg_error(LERR, "mt_cwmp_param_management_server_set_acs_url: errCode=%d errStr=%s",
			errCode, errStr);
		cwmp_error_set(err, errCode, errStr);
	}

	return rv;
}

void mt_cwmp_param_management_server_url_update(const char* url){
	mt_cwmp_trigger_value_change(MGMT_SERVER_ConnectionRequestURL, url);
}


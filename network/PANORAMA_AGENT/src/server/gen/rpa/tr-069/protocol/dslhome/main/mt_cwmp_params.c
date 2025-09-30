/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 *
 *  rg/pkg/dslhome/main/mt_cwmp_params.c *
 *
 * This file is Jungo's confidential and proprietary property.
 * This file may not be copied,
 * distributed or otherwise used in any way without
 * the express prior approval of Jungo Ltd.
 * For information contact info@jungo.com
 *
 *
 */

#include "mt_cwmp_params.h"
#include <rg_conf_entries.h>
#include <misc_funcs.h>
#include <util/rg_error.h>

#include "mt_cwmp_params_management_server.h"

cwmp_param_value_t mt_cwmp_param_gen_get(cwmp_param_handler_t *param,
	u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err)
{
	cwmp_param_value_t retval;

	switch (param->type)
	{
	case CWMP_PARAM_TYPE_STRING:
	case CWMP_PARAM_TYPE_HEXBINARY:
	retval.string = strdup_n(set_get_path_str(rg_conf, param->data));
	break;
	case CWMP_PARAM_TYPE_INT:
	retval.int32 = set_get_path_int(rg_conf, param->data);
	break;
	case CWMP_PARAM_TYPE_UNSIGNED_INT:
	retval.uint32 = set_get_path_u32(rg_conf, param->data);
	break;
	case CWMP_PARAM_TYPE_BOOLEAN:
	retval.boolean = set_get_path_flag(rg_conf, param->data);
	break;
	case CWMP_PARAM_TYPE_DATETIME:
	retval.date = set_get_path_int(rg_conf, param->data);
	break;
	case CWMP_PARAM_TYPE_BASE64:
	{
		int len = set_get_path_bin_len(rg_conf, param->data);
		char * buf;

		buf = zalloc_e(len);

		set_get_path_bin_buf(rg_conf, param->data, (uint8_t *)buf);

		retval.base64 = cwmp_base64_alloc((uint8_t *)buf, len);
		PANOS_VFree(buf);
	}
	break;
	default:
	/* never reached */
	retval.int32 = 0;
	break;
	}

	return retval;
}

cwmp_param_status_t mt_cwmp_param_gen_set(cwmp_param_handler_t *param,
	u32 indexes[MAX_CWMP_INDEXES], cwmp_param_value_t value, cwmp_error_t *err)
{
	switch (param->type)
	{
	case CWMP_PARAM_TYPE_STRING:
	case CWMP_PARAM_TYPE_HEXBINARY:
	set_set_path_str(rg_conf, param->data, value.string);
	break;
	case CWMP_PARAM_TYPE_INT:
	set_set_path_int(rg_conf, param->data, value.int32);
	break;
	case CWMP_PARAM_TYPE_UNSIGNED_INT:
	set_set_path_u32(rg_conf, param->data, value.uint32);
	break;
	case CWMP_PARAM_TYPE_BOOLEAN:
	set_set_path_flag(rg_conf, param->data, value.boolean);
	break;
	case CWMP_PARAM_TYPE_DATETIME:
	set_set_path_int(rg_conf, param->data, value.date);
	break;
	case CWMP_PARAM_TYPE_BASE64:
	set_set_path_bin(rg_conf, param->data, value.base64->len,
		value.base64->buf);
	break;
	default:
	/* never reached */
	err->code = CWMP_ERR_INVALID_PARM_TYPE;
	}
	return CWMP_PARAM_STATUS_OK;
}

/* Convert parameter name to rg_conf name by replacing the "." to "/". The
 * caller should free the returned string. */
static char *param_name2rg_conf_name(const char *param_name)
{
	char *rg_conf_name = NULL;

	str_cpy(&rg_conf_name, param_name);
	str_replace(&rg_conf_name, ".", "/");

	return rg_conf_name;
}

/* Return rg_conf set for the parameter named name. If create is non-zero -
 * create a new path if necessary. */
static set_t **get_param_attribute_set(const char *name, int create)
{
	char *rg_conf_name = param_name2rg_conf_name(name);
	set_t **attribs_set = set_set(rg_conf, Scwmp "/" Sattribute);
	set_t **attr_set;
	set_t **unneeded_set;

	if (create)
	{
	attr_set = set_set(attribs_set, rg_conf_name);
	/* Mark this node as parameter */
	/* NDS_CODE was simply set_set(attrib_set, Snotified_value) now we also delete
	   the last node in the new set which is the child of 'notified_value' in order to
	   indicate we don't have a value for this param */
	unneeded_set = set_set(attr_set, Snotified_value);
	set_free(unneeded_set);
	}
	else
	attr_set = set_get(attribs_set, rg_conf_name);

	str_free(&rg_conf_name);

	return attr_set;
}

cwmp_params_attributes_t *mt_cwmp_params_get_attributes(void *context,
	char *name)
{
	static cwmp_params_attributes_t attrib;
	set_t **attr_set = get_param_attribute_set(name, 0);

	attrib.notification = set_get_path_u32(attr_set, Snotification); /* if doesn't exist, used 0==CWMP_NOTIFICATION_OFF as default */
	attrib.access_list = set_get_path_flag(attr_set, Sacs_only_access) ?
	CWMP_ACCESS_NONE : CWMP_ACCESS_SUBSCRIBER;

	return &attrib;
}

void mt_cwmp_params_set_attributes(void *context,
	cwmp_params_set_attributes_t *set_attrib)
{
	set_t **attr_set = get_param_attribute_set(set_attrib->name, 1);

	if (set_attrib->notification_change)
	{
		set_set_path_u32(attr_set, Snotification, set_attrib->attrib.notification);
		/* When setting notification to OFF - remove last notified value; this
		* is not needed now, and when the notification will be turned on in the
		* future - this value may not be correct. */
		if (set_attrib->attrib.notification == CWMP_NOTIFICATION_OFF){
			set_free(attr_set);
		}
	}
	if (set_attrib->access_list_change)
	{
		set_set_path_flag(attr_set, Sacs_only_access,
			set_attrib->attrib.access_list == CWMP_ACCESS_NONE);
	}
}

void mt_cwmp_params_delete_attributes(void *context, char *name)
{
	set_t **attr_set = get_param_attribute_set(name, 0);

	set_free(attr_set);
}

static int mt_cwmp_params_notification_iter_recurs(char *parent_name,
	set_t **attr_set, void *context, int active_only,
	cwmp_params_notification_iter_cb_t cb, void *cb_context)
{
	int ret = 0;
	char *name = NULL;
	set_t **notified_value_set = set_get(attr_set, Snotified_value);

	if (!attr_set || !*attr_set)
		return 0;

	ret = mt_cwmp_params_notification_iter_recurs(parent_name,
		set_get_next(attr_set), context, active_only, cb, cb_context);
	if (ret)
		return ret;

	str_printf(&name, "%s%s.", (parent_name)?parent_name:"",
		set_get_value(attr_set));

	if (notified_value_set)
	{
		char *notified_value;

		switch (set_get_path_u32(attr_set, Snotification)) /* if doesn't exist, used 0==CWMP_NOTIFICATION_OFF as default */
		{
		case CWMP_NOTIFICATION_OFF:
			break;
		case CWMP_NOTIFICATION_PASSIVE:
			if (active_only)
				break;
			/* fall through */
		case CWMP_NOTIFICATION_ACTIVE:
			notified_value = set_get_path_strz(attr_set, Snotified_value);
			/* Remove terminating period */
			name[strlen(name)-1] = 0;
			ret = cb(cb_context, name, notified_value);
			break;
		}
	}
	else
	{
		set_t *old_attrib_set = *attr_set;

		ret = cb(cb_context, name, NULL);
		/* Since cb may delete current set - check that it was not changed */
		if (!ret && *attr_set == old_attrib_set)
		{
			ret = mt_cwmp_params_notification_iter_recurs(name,
				set_get_son(attr_set, 0), context, active_only, cb,
				cb_context);
		}
	}

	str_free(&name);
	return ret;
}

int mt_cwmp_params_notification_iter(void *context, int active_only,
	cwmp_params_notification_iter_cb_t cb, void *cb_context)
{
	set_t **attribs_set = set_set(rg_conf, Scwmp "/" Sattribute);

	return mt_cwmp_params_notification_iter_recurs(NULL,
	set_get_son(attribs_set, 0), context, active_only, cb, cb_context);

}

char *mt_cwmp_params_get_notified_value(void *context, char *name)
{
	set_t **attr_set = get_param_attribute_set(name, 0);

	return set_get_path_str(attr_set, Snotified_value);
}

void mt_cwmp_params_set_notified_value(void *context, char *name, char *value,
	int create)
{
	set_t **attr_set = get_param_attribute_set(name, create);

	set_set_path_str(attr_set, Snotified_value, value);
}

int mt_cwmp_check_and_init_active_param(const char* param_name, const char * param_value)
{
	int rv = 1;
	set_t **attr_set = get_param_attribute_set(param_name, 0);
	set_t **notified_set = NULL;

	if(attr_set)
	{
	/* notified_set should be the first (and only) child of "notified_value" */
		notified_set = set_get(attr_set, Snotified_value);
	notified_set = set_get_son(notified_set, 0);
	}

	if(notified_set)
	{
		if(strcmp(set_get_value(notified_set), param_value))
		{
			rg_error_f(LDEBUG, "param:%s old=%s new=%s", param_name, set_get_value(notified_set), param_value);
		set_free(notified_set);
		}
		else
		{
			rg_error_f(LDEBUG, "param:%s value unchanged=%s", param_name, param_value);
			rv = 0;
		}
	}

	return rv;
}

/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 * 
 *  rg/pkg/dslhome/main/mt_cwmp_params.h * 
 * 
 * This file is Jungo's confidential and proprietary property. 
 * This file may not be copied, 
 * distributed or otherwise used in any way without 
 * the express prior approval of Jungo Ltd. 
 * For information contact info@jungo.com
 * 
 * 
 */

#ifndef _MT_CWMP_PARAMS_H_
#define _MT_CWMP_PARAMS_H_

#include "pan_conf.h"

#include "../cwmp_session.h"
#include "../cwmp_params.h"

/* Read parameter attributes from rg_conf */
cwmp_params_attributes_t *mt_cwmp_params_get_attributes(void *context, char *name);

/* Write parameter attributes to rg_conf */
void mt_cwmp_params_set_attributes(void *context, cwmp_params_set_attributes_t *set_attrib);

/* Delete parameter attributes */
void mt_cwmp_params_delete_attributes(void *context, char *name);

/* If active_only!=0 iterate over all parameters with active notification
 * (either Forced Active notification or requested by ACS) only, otherwise
 * over all parameters with any notification level (including Forced
 * Active notification, Forced Inform or requested by ACS). Return the
 * value returned from last call to cb. */
int mt_cwmp_params_notification_iter(void *context, int active_only,
	cwmp_params_notification_iter_cb_t cb, void *cb_context);

/* Get string representation of last notified value of parameter */
char *mt_cwmp_params_get_notified_value(void *context, char *name);

/* Set string representation of last notified value of parameter. if create
 * is non-zero - create notified value entry even if not exists. */
void mt_cwmp_params_set_notified_value(void *context, char *name, char *value,
	int create);

/* Generic get function that retrieves data from rg_conf, at a location
 * specified in parameter data */
cwmp_param_value_t mt_cwmp_param_gen_get(cwmp_param_handler_t *param,
	u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);

/* Generic set function that sets data in rg_conf, at a location
 * specified in parameter data */
cwmp_param_status_t mt_cwmp_param_gen_set(cwmp_param_handler_t *param,
	u32 indexes[MAX_CWMP_INDEXES], cwmp_param_value_t value, cwmp_error_t *err);

/* Generic get_number_of_entries function that iterates and counts all entries
 * using the get_next function pointed by param->data. */
cwmp_param_value_t mt_cwmp_param_gen_get_number_of_entries(
	cwmp_param_handler_t *param,
	u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);

/* Finds the notified value for an active param with given name. If value differs from the
 * given value the notified value is the reset
 * return value - 0 if given value is identical to notified, other value otherwise
 */
int mt_cwmp_check_and_init_active_param(const char* param_name, const char * param_value);

/* Parameter names.
 * All names start with either PN_ (Parameter Name) for simple parameters,
 * PON_ (Parameter Object Name) for objects or PMION_ (Parameter Multi-Instance
 * Object Name) for multi-instance objects. In addition, where needed, some
 * parameter names start with PLN_ (Parameter Last Name), which refers to the
 * last word of the parameter name.
 * Note that all object names should end with ".".
 */

#define PMIO_INSTANCE_EXT "%u."

#define PON_device "Device."

#endif

/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 * 
 *  rg/pkg/dslhome/main/mt_cwmp_utils.h * 
 * 
 * This file is Jungo's confidential and proprietary property. 
 * This file may not be copied, 
 * distributed or otherwise used in any way without 
 * the express prior approval of Jungo Ltd. 
 * For information contact info@jungo.com
 * 
 * 
 */

#ifndef _MT_CWMP_UTILS_H_
#define _MT_CWMP_UTILS_H_

#include "../cwmp_session.h"
#include "../cwmp_params.h"
#include "mt_cwmp_params.h"

/************************ Common Utilities **********************/

/* Return command key argument, or NULL if invalid */
char *mt_cwmp_command_key_get(xml_t **args, cwmp_session_t *sess);

/* Add/remove trailing dot if needed. Allocates string unless NULL. */
char *mt_cwmp_utils_chomp_dot(char *name);
char *mt_cwmp_utils_unchomp_dot(char *name);

int mt_cwmp_utils_param_name_has_trailing_dot(char *name);

#endif


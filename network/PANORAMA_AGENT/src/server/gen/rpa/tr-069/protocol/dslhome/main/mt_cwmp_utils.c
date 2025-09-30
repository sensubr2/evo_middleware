/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 *
 *  rg/pkg/dslhome/main/mt_cwmp_utils.c *
 *
 * This file is Jungo's confidential and proprietary property.
 * This file may not be copied,
 * distributed or otherwise used in any way without
 * the express prior approval of Jungo Ltd.
 * For information contact info@jungo.com
 *
 *
 */

#include <util/rg_error.h>

#include "../cwmp_soap_strings.h"
#include "../cwmp_soap_encoder.h"
#include "mt_cwmp.h"
#include "mt_cwmp_utils.h"
#include "str.h"

/************************ Common Utilities **********************/

char *mt_cwmp_command_key_get(xml_t **args, cwmp_session_t *sess)
{
	char *command_key = xml_get_str(args, CWMP_COMMAND_KEY);
	if (str_len(command_key) > 32)
	{
	rg_error(LWARN, "CommandKey too long");
	if (sess)
	{
		xml_t *resp = NULL;

		cwmp_soap_encode_fault(&resp, CWMP_ERR_INVALID_ARGS,
		"Command Key must be up up to 32 characters long.");
		cwmp_session_method_return(sess, resp);
	}
		return NULL;
	}
	return command_key;
}

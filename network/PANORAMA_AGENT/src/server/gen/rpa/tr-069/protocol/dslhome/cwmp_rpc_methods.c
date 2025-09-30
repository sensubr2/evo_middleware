/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 *
 *  rg/pkg/dslhome/cwmp_rpc_methods.c *
 *
 * This file is Jungo's confidential and proprietary property.
 * This file may not be copied,
 * distributed or otherwise used in any way without
 * the express prior approval of Jungo Ltd.
 * For information contact info@jungo.com
 *
 *
 */

#include "cwmp_rpc_methods.h"
#include "cwmp_soap_strings.h"
#include "cwmp_soap_encoder.h"

cwmp_rpc_methods_t *cwmp_rpc_methods_open(cwmp_method_ops_t *methods)
{
	return (cwmp_rpc_methods_t *)methods;
}

void *cwmp_rpc_methods(void *context, xml_t **args, cwmp_session_t *sess)
{
	cwmp_method_ops_t *ops;
	cwmp_session_methods_t *method;
	xml_t *doc = xml_alloc(CWMP_NS(CWMP_GET_RPC_METHODS_RESPONSE)),
	  **method_list;

	method_list = xml_set(&doc, CWMP_METHOD_LIST);
	for (ops = context; ops; ops = ops->next)
	{
	for (method = ops->method_table; method->method_string; method++)
	{
		if (method->is_response)
		continue;
		xml_set_str(xml_add(method_list, CWMP_TYPE_STRING), "",
		method->method_string);
	}
	}
	cwmp_add_array_type_attr(method_list, CWMP_NS(CWMP_TYPE_STRING));

	cwmp_session_method_return(sess, doc);
	return NULL;
}

void cwmp_rpc_methods_close(cwmp_rpc_methods_t *rpc_methods)
{
}


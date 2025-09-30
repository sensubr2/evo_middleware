#ifndef __PAN_XMLRPC_EVO_H__
#define __PAN_XMLRPC_EVO_H__

#include "pan_xmlrpc_common.h"


xmlrpc_value * PAN_XMLRPC_PanMwInit(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_PanMwTerm(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_CallCB(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

#endif /* __PAN_XMLRPC_EVO_H__ */

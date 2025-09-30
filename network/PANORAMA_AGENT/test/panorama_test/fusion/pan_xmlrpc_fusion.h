#ifndef __PAN_XMLRPC_FUSION_H__
#define __PAN_XMLRPC_FUSION_H__

#include "pan_xmlrpc_common.h"

xmlrpc_value * PAN_XMLRPC_PanApiReportHEFailure(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_PanApiReportEPGVersion(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_RaiseGFXInputEvent(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_PanApiInit(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_PanApiTerm(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_SetRunLevel(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_GetVersionString(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_SetTime(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_ConfigureStubs(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_SetStubOutParam(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_SetStubReturnParam(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_UpdateUrl(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_CallCB(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_RaiseUAMEvent(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

#endif /* __PAN_XMLRPC_FUSION_H__ */

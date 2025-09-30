#include <unistd.h>
#include <string.h>


#include "system_common.h"
#include "pan_xmlrpc_common.h"
#include "panmw.h"

extern void MW_STUBS_GetPanSetPath(char *path, int size);

xmlrpc_value * PAN_XMLRPC_PanInitWrapper(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_PanTermWrapper(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_RemoveSet(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

extern SYSTEM_STATUS PAN_IosInit(char *acs_url);
extern SYSTEM_STATUS PAN_IosTerm(void);



Rpc_t MW_XMLRPCS[] = {
	{
		.rpc = PAN_XMLRPC_PanInitWrapper,
		.user_friendly = "pan_init_wrapper"
	},
	{
		.rpc = PAN_XMLRPC_PanTermWrapper,
		.user_friendly = "pan_term_wrapper"
	},
	{
		.rpc = PAN_XMLRPC_RemoveSet,
		.user_friendly = "remove_set"
	},
	{
		.rpc = NULL,
		.user_friendly = NULL
	}
};




xmlrpc_value * PAN_XMLRPC_RemoveSet(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	char pan_set[256];

	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);
	MW_STUBS_GetPanSetPath(pan_set, 256);
	printf("<XMLRPC server>: removing %s\n", pan_set);
	unlink(pan_set);
	return xmlrpc_build_value(envP, "i", 0);
}



xmlrpc_value * PAN_XMLRPC_PanInitWrapper(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	const char * str;
	size_t ret = 0;
	SYSTEM_STATUS status;

	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	xmlrpc_decompose_value(envP, param_array, "(s)", &str);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto pan_init_E;
	}

	if (!strcmp(str, "empty")) {
		status = PAN_IosInit(NULL);
	}
	else {
		status = PAN_IosInit(str);
	}

	if (!SYSTEM_STATUS_IS_OK(status)) {
		ret = -1;
	}


pan_init_E:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
	return xmlrpc_build_value(envP, "i", ret);
}

xmlrpc_value * PAN_XMLRPC_PanTermWrapper(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{

	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	PAN_IosTerm();

	return xmlrpc_build_value(envP, "i", 0);
}

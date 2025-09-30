#include "sysinit_api.h"
#include "systemtime.h"
#include "panorama_agent.h"
#include "panorama_agent_api.h"

#include <string.h>
#include <assert.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include "pan_xmlrpc_evo.h"
#include "evo_cb_stub.h"
#include "stubs.h"
#include "rnc_msg.h"

static xmlrpc_value * PAN_XMLRPC_GetShutdownType(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);
static xmlrpc_value * PAN_XMLRPC_SetShutdownRet(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);
static xmlrpc_value * PAN_XMLRPC_SetTVGuideBackground(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);

/*============================================FORWARD FUNCTION DEFINITIONS===================================================*/

/*============================================PUBLIC ATTRIBUTES==============================================================*/

Rpc_t MW_XMLRPCS[] = {
	{
		.rpc = PAN_XMLRPC_PanMwInit,
		.user_friendly = "pan_mw_init"
	},
	{
		.rpc = PAN_XMLRPC_PanMwTerm,
		.user_friendly = "pan_mw_term"
	},
	{
        .rpc = PAN_XMLRPC_GetShutdownType,
        .user_friendly = "get_shutdown_type"
    },
    {
        .rpc = PAN_XMLRPC_SetShutdownRet,
        .user_friendly = "set_shutdown_ret"
    },
    {
        .rpc = PAN_XMLRPC_CallCB,
        .user_friendly = "call_cb"
    },
	{
		.rpc = NULL,
		.user_friendly = NULL
	}
};

/*============================================PUBLIC FUNCTIONS===============================================================*/


#define SEMICOLUMN ";"
#define COMMA      ","

extern void callPANCB(int cbID, int* param);
xmlrpc_value * PAN_XMLRPC_CallCB(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
    int *params;
    xmlrpc_int32 cbId;
    xmlrpc_value * tmp;
	size_t ret = 0;
    int len, i;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

    len = xmlrpc_array_size(envP, param_array);
    params = malloc(len * sizeof(params[0]));

    xmlrpc_array_read_item(envP, param_array, 0, &tmp);
    xmlrpc_decompose_value(envP, tmp, "i", &cbId);
    xmlrpc_DECREF(tmp);

    for (i = 1; i< len; i++)
    {
        xmlrpc_array_read_item(envP, param_array, i, &tmp);
        xmlrpc_decompose_value(envP, tmp, "i", &(params[i-1]));
        xmlrpc_DECREF(tmp);
    }

	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto URL_E;
	}

    callPANCB(cbId, params);

    free(params);

URL_E:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
	return xmlrpc_build_value(envP, "i", ret);
}


int pan_inited=0;
xmlrpc_value * PAN_XMLRPC_PanMwInit(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
    size_t ret = 0;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);
    pan_inited=1;
	ret = (size_t)  (EVO_STUB_CB_init() == 1U)? 0 : 1;
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
    return xmlrpc_build_value(envP, "i", ret);
}
xmlrpc_value * PAN_XMLRPC_PanMwTerm(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
    size_t ret = 0;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);
    pan_inited=0;
	EVO_STUB_CB_term();
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
    return xmlrpc_build_value(envP, "i", ret);
}

static xmlrpc_value * PAN_XMLRPC_SetShutdownRet(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED)
{
	xmlrpc_int32 shutDownRet;
	size_t ret = 0;

	printf("<XMLRPC server>: executing PAN_XMLRPC_SetRunLevel()\n");

	/* Parse our argument array. */
	xmlrpc_decompose_value(envP, param_array, "(i)", &shutDownRet);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: PAN_XMLRPC_SetRunLevel: xmlrpc_decompose_value failed\n");
		ret = -1;
		goto SetShutdownRet_E;
	}
    STUBS_SetShutdownRet(shutDownRet);

SetShutdownRet_E:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
	return xmlrpc_build_value(envP, "i", ret);
}

static xmlrpc_value * PAN_XMLRPC_GetShutdownType(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED)
{
    int numShutdowns;
    const char *lastType;
    STUBS_GetShutdownType(&numShutdowns, &lastType);
    return xmlrpc_build_value(envP, "(is)", numShutdowns, lastType);
}

RNC_MSG_STAT RNC_MSG_Init (void){return  RNC_MSG_STATUS_OK;}
RNC_MSG_STAT RNC_MSG_Term (void){return  RNC_MSG_STATUS_OK;}
RNC_MSG_STAT RNC_MSG_FreeHandle(RNC_MSG_H msg_h){return  RNC_MSG_STATUS_OK;}
RNC_MSG_STAT RNC_MSG_RegisterEventListener (TMS_MSG_TARGET_ID function_id,
											RNC_MSG_EVENT_LISTENER_CB cb,
											uint32_t prv_data,
											RNC_MSG_EVENT_LISTENER_H *listener_h)
{
	*listener_h = 5;
	return  RNC_MSG_STATUS_OK;
}

RNC_MSG_STAT RNC_MSG_UnregisterEventListener (RNC_MSG_EVENT_LISTENER_H listener_h)
{
	return  RNC_MSG_STATUS_OK;
}


#include <unistd.h>
#include <string.h>


#include "system_common.h"
#include "pan_xmlrpc_common.h"
#include "panmw.h"
#include "pan_db.h"
#include "pan_params.h"

extern void MW_STUBS_GetPanSetPath(char *path, int size);

xmlrpc_value * PAN_XMLRPC_RemoveSet(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

xmlrpc_value * PAN_XMLRPC_PutHistoryData(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

Rpc_t MW_XMLRPCS[] = {
	{
		.rpc = PAN_XMLRPC_RemoveSet,
		.user_friendly = "remove_set"
	},
	{
		.rpc = PAN_XMLRPC_PutHistoryData,
		.user_friendly = "sampler_put"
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


static int count = 0;

xmlrpc_value * PAN_XMLRPC_PutHistoryData(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	int ret = 0;

	char value1[128], value2[128];
	uint32_t samplerId, pan_param, val;
	PANDB_SampledParam data[2];
	
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

#if 0
	xmlrpc_decompose_value(envP, param_array, "(iis)", &samplerId, &pan_param, &value);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto Hist_E;
	}
	switch (samplerId) {
		case PAN_SAMPLER_EVENT_LOG :
			printf("<XMLRPC server>: %s sampler id is PAN_SAMPLER_EVENT_LOG \n", __FUNCTION__);
			break;
		case PAN_SAMPLER_PERFORMANCE_LOG:
			printf("<XMLRPC server>: %s sampler id is PAN_SAMPLER_PERFORMANCE_LOG \n", __FUNCTION__);
			break;
		default:
			printf("<XMLRPC server>: %s unknown sampler id\n", __FUNCTION__);
			ret = -1;
			goto Hist_E;
	}
	switch (pan_param) {
		case PAN_PARAM_S_CONTENT_SOURCE :
		case PAN_PARAM_S_EVENT_CODE:
		case PAN_PARAM_S_EVENT_DESCRIPTION:
		case PAN_PARAM_S_CONNECTION_TYPE:
			data->val.dt = PAN_DATATYPE_string;
			data->val.ds.string  = value;
			printf("<XMLRPC server>: %s received param %d, value : %s\n",   __FUNCTION__, pan_param, value);
			break;
		case PAN_PARAM_I_BITRATE:
		case PAN_PARAM_I_BANDWIDTH:
		case PAN_PARAM_I_BUFFER_DURATION:
			data->val.dt = PAN_DATATYPE_uint32;
			data->val.ds.uint32  = val;
			val = atoi(value);
			printf("<XMLRPC server>: %s received param %d, value : %d\n",   __FUNCTION__, pan_param, val);
			break;
		default:
			printf("<XMLRPC server>: %s unknown pan_param %d\n", __FUNCTION__, pan_param);
			ret = -1;
			goto Hist_E;
	}
#endif
	/* Event log */

	count ++;
	
	data[0].param = PAN_PARAM_S_EVENT_CODE;
	data[0].val.dt = PAN_DATATYPE_string;
	snprintf(value1, 128, "code_%d", (count % 10000U));
	data[0].val.ds.string = value1;
	data[0].indexes[0] = 0;

	data[1].param = PAN_PARAM_S_EVENT_DESCRIPTION;
	data[1].val.dt = PAN_DATATYPE_string;
	snprintf(value2, 128, "desc_%d", (count % 10000U));
	data[1].val.ds.string = value2;
	data[1].indexes[0] = 0;
	printf("<XMLRPC server>:%s, adding PAN_PARAM_S_EVENT_CODE:PAN_PARAM_S_EVENT_DESCRIPTION to sampler, counter value is %d\n", __FUNCTION__, (count % 10000U));

	PANDB_PutHistoryData(PAN_SAMPLER_EVENT_LOG, data, 2U);

Hist_E:
	return xmlrpc_build_value(envP, "i", ret);
}




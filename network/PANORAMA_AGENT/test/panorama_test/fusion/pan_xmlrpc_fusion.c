#include "sysinit_api.h"
#include "systemtime.h"
#include "panorama_agent.h"
#include "panorama_agent_api.h"
#include "uam_api.h"
#include "pan_db.h"
#include "pan_params.h"

#include <string.h>
#include <assert.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include "rnc_msg.h"


#include "pan_xmlrpc_fusion.h"
#include "stubs.h"

static xmlrpc_value * PAN_XMLRPC_GetShutdownType(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);
static xmlrpc_value * PAN_XMLRPC_SetShutdownRet(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);
static xmlrpc_value * PAN_XMLRPC_GetStubInParam(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);
static xmlrpc_value * PAN_XMLRPC_SetTVGuideBackground(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);
static xmlrpc_value * PAN_XMLRPC_HoldPortMapping(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);
static xmlrpc_value * PAN_XMLRPC_ResumePortMapping(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);
static xmlrpc_value * PAN_XMLRPC_PopulateTunerSampler(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);

static xmlrpc_value * PAN_XMLRPC_Get_PREFS_Last_FactoryRestore(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);
static xmlrpc_value * PAN_XMLRPC_Clear_PREFS_Last_FactoryRestore(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);

/*============================================FORWARD FUNCTION DEFINITIONS===================================================*/

extern int  FUSION_STUBS_SYSINIT_Wait(void);     /* stubs.c */
extern int  FUSION_STUBS_PopulateStubHash(void);
extern int  FUSION_STUBS_SetStubOutParam(char *symbol, char *type, char *param_name, char **value, int dimension, bool isStruct);
extern int  FUSION_STUBS_SetStubReturnVal(char *symbol, char *type, char *value);

extern RNC_MSG_EVENT_LISTENER_CB l_rnc_register_listener;

/*============================================PUBLIC ATTRIBUTES==============================================================*/

Rpc_t MW_XMLRPCS[] = {
	{
		.rpc = PAN_XMLRPC_GetVersionString,
		.user_friendly = "get_version_string"
	},
	{
		.rpc = PAN_XMLRPC_SetRunLevel,
		.user_friendly = "set_run_level"
	},
	{
		.rpc = PAN_XMLRPC_PanApiInit,
		.user_friendly = "api_init"
	},
	{
		.rpc = PAN_XMLRPC_PanApiTerm,
		.user_friendly = "api_term"
	},
	{
		.rpc = PAN_XMLRPC_PanApiReportEPGVersion,
		.user_friendly = "api_report_epg_version"
	},
	{
		.rpc = PAN_XMLRPC_PanApiReportHEFailure,
		.user_friendly = "api_report_he_failure"
	},
	{
		.rpc = PAN_XMLRPC_ConfigureStubs,
		.user_friendly = "configure_stubs"
	},
	{
		.rpc = PAN_XMLRPC_SetStubOutParam,
		.user_friendly = "set_stub_out_param"
	},
	{
		.rpc = PAN_XMLRPC_GetStubInParam,
		.user_friendly = "get_stub_in_param"
	},
	{
		.rpc = PAN_XMLRPC_SetStubReturnParam,
		.user_friendly = "set_stub_return_param"
	},
	{
        .rpc = PAN_XMLRPC_UpdateUrl,
        .user_friendly = "update_url"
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
        .rpc = PAN_XMLRPC_RaiseUAMEvent,
        .user_friendly = "raise_uam_event"
    },
	{
        .rpc = PAN_XMLRPC_RaiseGFXInputEvent,
        .user_friendly = "raise_gfx_input_event"
    },
	{
		.rpc = PAN_XMLRPC_SetTVGuideBackground,
		.user_friendly = "set_tvguide_background"
	},
	{
		.rpc = PAN_XMLRPC_HoldPortMapping,
		.user_friendly = "holdPortMapping"
	},
	{
		.rpc = PAN_XMLRPC_ResumePortMapping,
		.user_friendly = "resumePortMapping"
	},

	{
		.rpc = PAN_XMLRPC_Get_PREFS_Last_FactoryRestore,
		.user_friendly = "get_last_factory_restore"
	},
	{
		.rpc = PAN_XMLRPC_Clear_PREFS_Last_FactoryRestore,
		.user_friendly = "clear_rpc_last_factory_restore"
	},
	{
	    .rpc = PAN_XMLRPC_PopulateTunerSampler,
	    .user_friendly = "populate_tuner_sampler"
	},
	{
		.rpc = NULL,
		.user_friendly = NULL
	}
};

/*============================================PUBLIC FUNCTIONS===============================================================*/
int pan_api_init=0;
xmlrpc_value * PAN_XMLRPC_PanApiTerm(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
    size_t ret;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);
    pan_api_init=0;
    ret = PAN_API_Term();
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
    return xmlrpc_build_value(envP, "i", ret);
}

xmlrpc_value * PAN_XMLRPC_PanApiInit(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
    size_t ret = 0;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);
    pan_api_init=1;
    ret = (size_t)PAN_API_Init();
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
    return xmlrpc_build_value(envP, "i", ret);
}

extern uint32_t gfx_events_counter;
extern uint32_t gfx_event_keycode;

xmlrpc_value * PAN_XMLRPC_RaiseGFXInputEvent(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	size_t ret = 0;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	xmlrpc_decompose_value(envP, param_array, "(ii)", &gfx_event_keycode, &gfx_events_counter);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto GFX_I_E;
	}

GFX_I_E:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
    return xmlrpc_build_value(envP, "i", ret);
}

xmlrpc_value * PAN_XMLRPC_PanApiReportHEFailure(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	xmlrpc_int32 failure;
	size_t ret = 0;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	xmlrpc_decompose_value(envP, param_array, "(i)", &failure);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto HE_F_E;
	}

	ret = PAN_API_ReportFailure(failure, NULL);

HE_F_E:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
    return xmlrpc_build_value(envP, "i", ret);
}

xmlrpc_value * PAN_XMLRPC_PanApiReportEPGVersion(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	const char * str = NULL;
	size_t ret = 0;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	xmlrpc_decompose_value(envP, param_array, "(s)", &str);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto EPG_V_E;
	}

	ret = PAN_API_ReportEpgVersion(str);

EPG_V_E:
    if (str) {
        free(str);
    }
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
	return xmlrpc_build_value(envP, "i", ret);
}

#define SEMICOLUMN ";"
#define COMMA      ","

static xmlrpc_value * PAN_XMLRPC_GetStubInParam(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED)
{
	void *pParams, **ppParams;
	char *fmt;
	int dimension, unit_size;
	const char * symbol = NULL;
	const char * param = NULL;
	char ret[64];

	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	xmlrpc_decompose_value(envP, param_array, "(ss)", &symbol, &param);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		strcpy(ret,"");
		goto GetStubIn_e;
	}

	printf("<XMLRPC server>: symbol:%s, param:%s\n",
							 symbol, param);
	
	getStubInParam(symbol,param, &pParams, &dimension, &unit_size, &fmt);
	ppParams = (void **)pParams;
	
	snprintf(ret, sizeof(ret), fmt, *(long*)ppParams[0]);

	if (symbol) {free(symbol);}
	if (param) {free(param);}

GetStubIn_e:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning %s\n", __FUNCTION__, ret);
	return xmlrpc_build_value(envP, "s", ret);
}
xmlrpc_value * PAN_XMLRPC_SetStubOutParam(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	const char * symbol = NULL;
	const char * type = NULL;
	const char * param = NULL;
	const char *value;
	char **instances, *p = NULL, *v;
	int dim, isStruct, i;
	size_t ret = 0;

	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	xmlrpc_decompose_value(envP, param_array, "(ssssib)", &symbol, &type, &param, &value, &dim, &isStruct);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto SetStubOut_E;
	}

	assert(dim > 0);
	printf("<XMLRPC server>: symbol:%s, type:%s, param:%s, value:%s, dim:%d, isStruct:%d\n",
							 symbol, type, param, value, dim, isStruct);
	
	instances = (char **)malloc(dim*sizeof(char *));
	assert(instances);

	/* Split the values in the array of char * 'instances' */
	for (i = 0; i < dim; i++) {
		(0 == i) ? (p = strdup(value), v = p) : (v = NULL);
		instances[i] = strtok(v, isStruct ? SEMICOLUMN : COMMA);
	}

	ret = FUSION_STUBS_SetStubOutParam((char *)symbol, (char *)type, (char *)param, instances, dim, isStruct);
	
	if (p) {free(p);}
	if (symbol) {free(symbol);}
	if (type) {free(type);}
	if (param) {free(param);}
	if (value) {free(value);}
	free(instances);

SetStubOut_E:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
	return xmlrpc_build_value(envP, "i", ret);
}

xmlrpc_value * PAN_XMLRPC_SetStubReturnParam(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	const char *symbol;
	const char *type;
	const char *value;
	int ret;

	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	xmlrpc_decompose_value(envP, param_array, "(sss)", &symbol, &type, &value);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto SetStubRet_E;
	}

	printf("<XMLRPC server>: symbol:%s, type:%s  value:%s\n", (char *)symbol, (char *)type, (char *)value);

	ret = FUSION_STUBS_SetStubReturnVal(symbol, type, value);

	if (symbol) {free(symbol);}
	if (type) {free(type);}
	if (value) {free(value);}
SetStubRet_E:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
	return xmlrpc_build_value(envP, "i", ret);
}
extern void callSPMPANCB(const char * str);
xmlrpc_value * PAN_XMLRPC_UpdateUrl(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
    const char * str;
	size_t ret = 0;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	xmlrpc_decompose_value(envP, param_array, "(s)", &str);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto URL_E;
	}

    callSPMPANCB(str);

URL_E:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
	return xmlrpc_build_value(envP, "i", ret);
}

extern void callPANCB(int cbID, int* param);
xmlrpc_value * PAN_XMLRPC_CallCB(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
    int *params;
    xmlrpc_int32 cbId;
    xmlrpc_value * tmp;
	size_t ret = 0;
    int len, index;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

    len = xmlrpc_array_size(envP, param_array);
    params = malloc(len * sizeof(params[0]));

    xmlrpc_array_read_item(envP, param_array, 0, &tmp);
    xmlrpc_decompose_value(envP, tmp, "i", &cbId);
    xmlrpc_DECREF(tmp);

    for (index = 1; index< len; index++)
    {
        xmlrpc_array_read_item(envP, param_array, index, &tmp);
        xmlrpc_decompose_value(envP, tmp, "i", &(params[index-1]));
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

void raiseUAMEvent(uint32_t msg_type, int event, int len, int * des_name, unsigned short* des_len, char ** des_data);
xmlrpc_value * PAN_XMLRPC_RaiseUAMEvent(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	xmlrpc_int32 msg_type;
	xmlrpc_int32 UAMEvent;
    int *des_name;
    unsigned short *des_len;
    char **des_data;
    int *int_values;
	size_t ret = 0;
    int i;
    int len;
    xmlrpc_value * dest_array;
    xmlrpc_value * tmp;

	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);
    
    xmlrpc_array_read_item(envP, param_array, 0, &tmp);
    xmlrpc_decompose_value(envP, tmp, "i", &msg_type);
    xmlrpc_DECREF(tmp);
    xmlrpc_array_read_item(envP, param_array, 1, &tmp);
    xmlrpc_decompose_value(envP, tmp, "i", &UAMEvent);

    xmlrpc_array_read_item(envP, param_array, 2, &dest_array);
    
    len = xmlrpc_array_size(envP, dest_array);

    des_name=malloc(sizeof(*des_name)*len);
    des_len=malloc(sizeof(*des_len)*len);
    des_data=malloc(sizeof(*des_data)*len);
    int_values=malloc(sizeof(int)*len);

    memset(des_data, 0, sizeof(*des_data)*len);
    memset(int_values, 0, sizeof(*int_values)*len);

    for (i = 0; i < len; i++)
    {
    xmlrpc_value* item;
    xmlrpc_value* item_tmp;

    xmlrpc_array_read_item(envP, dest_array, i, &item);

    xmlrpc_array_read_item(envP, item, 0, &item_tmp);
    
    xmlrpc_decompose_value(envP, item_tmp, "i", &(des_name[i]));
    xmlrpc_DECREF(item_tmp);

    xmlrpc_array_read_item(envP, item, 1, &item_tmp);

    if (xmlrpc_value_type(item_tmp)==XMLRPC_TYPE_STRING)
    {
        xmlrpc_decompose_value(envP, item_tmp, "s", &(des_data[i]));
        des_len[i]=strlen(des_data[i]);
    }
    else
    {
        char*tmp = &int_values[i];
        int32_t int_value;
        xmlrpc_decompose_value(envP, item_tmp, "i", &int_value);
        switch (des_name[i])
        {
            case UAM_API_DESC_DESCRAMBLING_STATUS:
            case UAM_API_DESC_SESSION_SETUP_STATUS:
            case UAM_API_DESC_QAM_TUNING_STATUS:
            case UAM_API_DESC_VOD_PUMP_STATUS:
            case UAM_API_DESC_CA_STATUS:
            case UAM_API_DESC_SECURITY_TYPE:
                tmp[0U]=(char)int_value;
                break;
            default:
                tmp[3U] = int_value & 0xFFU;
                tmp[2U] = (int_value >> 8 )  & 0xFFU;
                tmp[1U] = (int_value >> 16 ) & 0xFFU;
                tmp[0U] = (int_value >> 24 ) & 0xFFU;
                break;
        }

        des_data[i]=&(int_values[i]);
        des_len[i]=4U;
    }
    xmlrpc_DECREF(item);
    xmlrpc_DECREF(item_tmp);

    }
    raiseUAMEvent(msg_type, UAMEvent, len, des_name, des_len, des_data);

    for (i = 0; i < len; i++)
    {
        if (des_data[i]!=&(int_values[i]))
        {
            free(des_data[i]);
        }
    }

    free(des_name);
    free(des_len);
    free(des_data);
    free(int_values);
    xmlrpc_DECREF(dest_array);
    xmlrpc_DECREF(tmp);
UAM_E:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
	return xmlrpc_build_value(envP, "i", ret);
}


xmlrpc_value * PAN_XMLRPC_SetRunLevel(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	xmlrpc_int32 runLevel;
	size_t ret = 0;

	printf("<XMLRPC server>: executing PAN_XMLRPC_SetRunLevel()\n");

	/* Parse our argument array. */
	xmlrpc_decompose_value(envP, param_array, "(i)", &runLevel);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: PAN_XMLRPC_SetRunLevel: xmlrpc_decompose_value failed\n");
		ret = -1;
		goto SetRunLevel_E;
	}
	printf("<XMLRPC server>: PAN_XMLRPC_SetRunLevel() : requested runlevel : %d\n", runLevel);
    
	ret = (size_t)PANORAMA_AGENT_RunLevelRequest(runLevel, 0U);
    if (SYSTEM_STATUS_IS_OK(ret))
    {
        if(!FUSION_STUBS_SYSINIT_Wait())
        {
            ret = -1;
        }
    }

SetRunLevel_E:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
	return xmlrpc_build_value(envP, "i", ret);
}

xmlrpc_value * PAN_XMLRPC_GetVersionString(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
    char tmp[COMPONENT_MAX_VERSION_STRING_LENGTH];
    tmp[0] = 0;
    PANORAMA_AGENT_GetVersionString(tmp);

    return xmlrpc_build_value(envP, "(s)", tmp);
}

xmlrpc_value * PAN_XMLRPC_ConfigureStubs(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	size_t ret = 0;

	printf("<XMLRPC server>: executing PAN_XMLRPC_ConfigureStubs()\n");

	ret = FUSION_STUBS_PopulateStubHash();

	return xmlrpc_build_value(envP, "i", ret);
}

static xmlrpc_value * PAN_XMLRPC_SetTVGuideBackground(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED)
{
	const char * str = NULL;
	size_t ret = 0;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	xmlrpc_decompose_value(envP, param_array, "(s)", &str);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto TVG_BG_E;
	}

	FUSION_STUBS_SetTVGuideBackground(str);

TVG_BG_E:
    if (str) {
        free(str);
    }
	/* Return our result. */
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

extern int bootlogFileExists;
static xmlrpc_value * PAN_XMLRPC_GetShutdownType(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED)
{
    int numShutdowns;
    const char *lastType;
    STUBS_GetShutdownType(&numShutdowns, &lastType);
    return xmlrpc_build_value(envP, "(isi)", numShutdowns, lastType, bootlogFileExists);
}


static xmlrpc_value * PAN_XMLRPC_Get_PREFS_Last_FactoryRestore(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED)
{
	const char *lastRestore = STUBS_Get_PREFS_Last_FactoryRestore();
	printf("<XMLRPC server>: %s executed, last factory restore is: %s \n", __FUNCTION__, lastRestore);

	return xmlrpc_build_value(envP, "s", lastRestore);
}

static xmlrpc_value * PAN_XMLRPC_Clear_PREFS_Last_FactoryRestore(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED)
{
	printf("<XMLRPC server>: %s executed \n", __FUNCTION__);
	STUBS_Clear_PREFS_Last_FactoryRestore();
	return xmlrpc_build_value(envP, "i",0 );
}




static xmlrpc_value * PAN_XMLRPC_HoldPortMapping(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED)
{
    printf("<XMLRPC server>: PAN_XMLRPC_HoldPortMapping\n");
    STUBS_HoldPortMapping();
    return xmlrpc_build_value(envP, "i", 0);
}

static xmlrpc_value * PAN_XMLRPC_ResumePortMapping(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED)
{
    printf("<XMLRPC server>: PAN_XMLRPC_ResumePortMapping\n");
    STUBS_ResumePortMapping();
    return xmlrpc_build_value(envP, "i", 0);
}

static xmlrpc_value * PAN_XMLRPC_PopulateTunerSampler(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED)
{
    xmlrpc_int32 num = 0;
    char tunerData[] = "f=12345678,n=1,s=-47,q=123,s=\"not in use\",t=654,qp=98,sp=77";
    PANDB_SampledParam histData[] = { { PAN_PARAM_U_TUNER_ID,{}, {.dt=PAN_DATATYPE_uint32, .ds.uint32 = 23}},
		{ PAN_PARAM_S_TUNER_DATA,{}, {.dt=PAN_DATATYPE_string, .ds.string.buf = tunerData}}};
    printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

    xmlrpc_decompose_value(envP, param_array, "(i)", &num);
    assert (!envP->fault_occurred);

      
    for( ; num > 0 ; --num)
    {
	PANMW_M2P_PutHistoryData(PAN_GROUP_SAMPLER_TUNER, histData, 2U);
    }
    
    return xmlrpc_build_value(envP, "i", 0);
}


RNC_MSG_STAT RNC_MSG_Init (void){return  RNC_MSG_STATUS_OK;}
RNC_MSG_STAT RNC_MSG_Term (void){return  RNC_MSG_STATUS_OK;}
RNC_MSG_STAT RNC_MSG_FreeHandle(RNC_MSG_H msg_h){return  RNC_MSG_STATUS_OK;}
RNC_MSG_STAT RNC_MSG_RegisterEventListener (TMS_MSG_TARGET_ID function_id,
											RNC_MSG_EVENT_LISTENER_CB cb,
											uint32_t prv_data,
											RNC_MSG_EVENT_LISTENER_H *listener_h)
{
	l_rnc_register_listener = cb;
	*listener_h = 5;
	return  RNC_MSG_STATUS_OK;
}

RNC_MSG_STAT RNC_MSG_UnregisterEventListener (RNC_MSG_EVENT_LISTENER_H listener_h)
{
	l_rnc_register_listener = NULL;
	return  RNC_MSG_STATUS_OK;
}




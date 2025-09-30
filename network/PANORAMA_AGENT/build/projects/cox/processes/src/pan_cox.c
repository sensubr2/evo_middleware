#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <poll.h>
#include <fcntl.h>
#include <sys/stat.h>

#include "pan_params.h"
#include "tr069_cfg.h"

#ifdef PAN_USE_SSL
#include <openssl/ssl.h>
#endif

#include <curl/curl.h>

#include "system_common.h"
#include "c2shell.h"
#include "dcf.h"

#define PAN_TEST_PRINTF(fmt, ...) printf("<PANMW_STUBS>:"); printf (fmt, ##__VA_ARGS__); printf("\n")

#define MAX_ERR_PARAM (20)

static struct MW_STUB_Tag{
    struct {
	int int_v;
	bool bool_v;
	char str[256];
    time_t time_v;
    int num_instances;
    } defaults;
    struct {
	PAN_PARAM params[MAX_ERR_PARAM];
	int num;
    }err_params;
}MW_STUB = {
    .defaults.int_v = 0,
    .defaults.bool_v = false,
    .defaults.str = "DEFAULT",
    .defaults.time_v = 0,
    .defaults.num_instances = 1,
    .err_params.num = 0
};

char *get_ip(char *ifname) 
{
	char msg[64];
	FILE *fid;
	char *ptr;
	
	snprintf(msg, 64, "ifconfig|grep -A 2 %s|grep '\\<inet\\>'|awk '{print $2}'", ifname);
	fid = C2SHELL_SendCommand((const char *)msg);
	ptr = C2SHELL_ReadOutput(msg, 64, fid);
	C2SHELL_CloseCmd(fid);

	return ptr;
}


PANMW_STAT PANMW_P2M_NotifyAttrValue(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue)
{
	DIAG_DECLARE_FUNCTION("PANMW_P2M_NotifyAttrValue");
	if(pValue->dt == PAN_DATATYPE_string){
		PAN_TEST_PRINTF("attr=%u val=%s", attrCode, pValue->ds.string);
	}
	else{
		PAN_TEST_PRINTF("attr=%u val=0x%x", attrCode, pValue->ds.uint32);
	}
	return PANMW_STAT_OK;
}

PANMW_STAT PANMW_P2M_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	PAN_PARAM_VAL val;
	bool err = false;
	int i;
	char *ptr;

	DIAG_DECLARE_FUNCTION("PANMW_P2M_GetParam");

	/* handle generic params */
	if(param == g_tr069CfgGenericParams.currentIP.param){
		static char currentIpStr[32];
		ptr = (char *)get_ip("en0"); 
		if(!ptr) {
#if TARGET==ipad
			ptr = "192.168.1.1";
#else
			PANMW_M2P_Failure_Response(reqH, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
			err = true;
#endif
		}
		memcpy((void *)currentIpStr, (const void *)ptr, strlen(ptr));
		val.string = currentIpStr;
	}
	else if(param == g_tr069CfgGenericParams.devId_Manufacturer.param){
		val.string = "ACME";
	}
	else if(param == g_tr069CfgGenericParams.devId_ManufacturerOUI.param){
		val.string = "44438";
	}
	else if(param == g_tr069CfgGenericParams.devId_ProductClass.param){
		val.string = "HD_PVR";
	}
	else if(param == g_tr069CfgGenericParams.devId_SerialNumber.param){
		val.string = "COX_STB_444552224";
	}
	else{
		switch(DCF_GetParamType(param))
		{
			case PAN_DATATYPE_uint32:
			case PAN_DATATYPE_int32:
				val.int32 = MW_STUB.defaults.int_v;
				break;
			case PAN_DATATYPE_boolean:
				val.boolean = MW_STUB.defaults.bool_v;
				break;
			case PAN_DATATYPE_string:
				val.string = MW_STUB.defaults.str;
				break;
			case PAN_DATATYPE_dateTime:
				val.dateTime = MW_STUB.defaults.time_v;
				break;
			default:
				DIAG_LOG_ERROR(PanTestDiagSegment, ("unknown type for param=%u", param));
				PANMW_M2P_Failure_Response(reqH, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
				err = true;
		}
	}

	for(i = 0 ; i < MW_STUB.err_params.num ; i++)
	{
		if(param == MW_STUB.err_params.params[i])
		{
			PANMW_M2P_Failure_Response(reqH, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
			err = true;
			break;
		}
	}

	if(!err)
	{
		PANMW_M2P_GetParam_Response(reqH, &val);
	}
	return PANMW_STAT_OK;
}

PANMW_STAT PANMW_P2M_SetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pVal)
{
    bool err = false;
    int i;
    for(i = 0 ; i < MW_STUB.err_params.num ; i++)
    {
	if(param == MW_STUB.err_params.params[i])
	{
	    PANMW_M2P_Failure_Response(reqH, PANMW_STAT_ERR);
	    err = true;
	    break;
	}
    }

    if(!err)
    {
	PANMW_M2P_SetParam_Response(reqH);
    }
    return PANMW_STAT_OK;
}


PANMW_STAT PANMW_P2M_EnableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PANMW_RELATION relation, const PAN_PARAM_VAL* pThresholdVal)
{
	return PANMW_STAT_NOT_SUPPORTED;
}

void PANMW_P2M_DisableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
}

PANMW_STAT PANMW_P2M_EnableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	DIAG_DECLARE_FUNCTION("PANMW_P2M_EnableValChangeNotification");
	PAN_TEST_PRINTF("param=%d", param);
	return PANMW_STAT_OK;
}

void PANMW_P2M_DisableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
    
}


PANMW_STAT PANMW_P2M_Cmd(PANMW_REQ_H reqH, const char * cmd, const PANMW_CMD_ARG argv[], uint32_t argc)
{
    uint32_t i;
    DIAG_DECLARE_FUNCTION("PANMW_P2M_Cmd");
    PAN_TEST_PRINTF("cmd=%s", cmd);
    for(i = 0U ; i < argc ; i++)
    {
        PAN_TEST_PRINTF("argv[%u]: <%s, %s>", i, argv[i].name, argv[i].value);
    }

    PANMW_M2P_Cmd_Response(reqH, "that was awesome");
    return PANMW_STAT_OK;
}

PANMW_STAT PANMW_P2M_GetIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances)
{
    DIAG_DECLARE_FUNCTION("PANMW_P2M_GetNumInstances");
    *pFirstIndex = 1;
    *pNumInstances = MW_STUB.defaults.num_instances;
    PAN_TEST_PRINTF("num of instances = %d", *pNumInstances);
    return PANMW_STAT_OK;
}

PANMW_STAT PANMW_P2M_ParamListCreate(PANMW_REQ_H reqH, const PAN_PARAM *params, uint32_t numParams)
{
    DIAG_DECLARE_FUNCTION("PANMW_P2M_ParamListCreate");
    PAN_TEST_PRINTF("num of params = %d", numParams);
    PANMW_M2P_ParamListCreate_Response(reqH, numParams);
    return PANMW_STAT_OK;
}

PANMW_STAT PANMW_P2M_ParamListDestroy(PANMW_REQ_H reqH)
{
    DIAG_DECLARE_FUNCTION("PANMW_P2M_ParamListDestroy");
    return PANMW_STAT_OK;
}



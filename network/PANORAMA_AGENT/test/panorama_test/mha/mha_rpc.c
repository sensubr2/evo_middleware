#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <pthread.h>
#include <fcntl.h>
#include <poll.h>

#include "pan_xmlrpc_common.h"
#include "panmw.h"
#include "pan_common.h"
#include "pan_params.h"
#include "pan_enums.h"
#include "pan_tracker.h"
#include "dcf.h"

#include "tr069_cfg.h"
#include "pan_conf.h"
#include "pan_utils.h"
#include "str.h"

#include "panos.h"
#include "test_utils.h"

#include "diag_log.h"

#define PAN_TEST_PRINTF(...) DIAG_LOG_INFO(PanTestDiagSegment, (__VA_ARGS__))
#define PAN_TEST_ERR(...) DIAG_LOG_ERROR(PanTestDiagSegment, (__VA_ARGS__))

#define PAN_XMLRPC_PRINTF(...) printf("<XMLRPC server>:%s:%s:%u:", __FILE__, __FUNCTION__,__LINE__);printf(__VA_ARGS__);printf("\n")
#define XMLRPC_TRY(e) (e); if(envP->fault_occurred){PAN_TEST_ERR("****XMLRPC_FAILURE: %s", #e);goto __e;}(void)0
#define PAN_XMLRPC_CHK_ERR(...) if (envP->fault_occurred) { PAN_XMLRPC_PRINTF(__VA_ARGS__); goto __E;}(void)0

#define MHA_ATTR_DESC_ITEM(a) {a,#a}

uint32_t tDigit(uint32_t num, uint32_t index);


DIAG_LOG_uiSegmentId_t	PanTestDiagSegment;

#define MHA_STUB_FIFO_NAME "./fifo_mw_stub"
static int MHA_STUB_FIFO_FD = 0;

typedef struct MHA_STUB_AsyncFunc_Tag{
    int (*func)(void *data);
    void *data;
} MHA_STUB_AsyncFunc_t;

typedef struct MHA_STUB_GetParamReq_Tag{
    PANMW_REQ_H reqH;
    PAN_PARAM param;
    PAN_PARAM_IVECTOR_t iVec;
} MHA_STUB_GetParamReq_t;

/* static funcs */
static void * MHA_MW_Main(void* args);
static int MHA_MW_AsyncGetParam(void *data);
static int MHA_MW_AsyncExit(void *data);
static void MHA_MW_GetParamResp(const MHA_STUB_GetParamReq_t * req);

/************************************************************************/
/* RPC                                                                  */
/************************************************************************/
static xmlrpc_value * MHA_MW_SetDefaultValues(xmlrpc_env * const envP,
                                              xmlrpc_value * const param_array,
                                              void * const user_data ATTR_UNUSED);

static xmlrpc_value * MHA_MW_SetErrParams(xmlrpc_env * const envP,
                                          xmlrpc_value * const param_array,
                                          void * const user_data ATTR_UNUSED);

static xmlrpc_value * MHA_MW_SetAttrNotification(xmlrpc_env * const envP,
						 xmlrpc_value * const param_array,
						 void * const user_data ATTR_UNUSED);

static xmlrpc_value * MHA_MW_SetAttrValue(xmlrpc_env * const envP,
					  xmlrpc_value * const param_array,
					  void * const user_data ATTR_UNUSED);

static xmlrpc_value * MHA_MW_GetReportedAttr(xmlrpc_env * const envP,
                                             xmlrpc_value * const param_array,
                                             void * const user_data ATTR_UNUSED);

static xmlrpc_value * MHA_MW_SetAsyncResp(xmlrpc_env * const envP,
                                          xmlrpc_value * const param_array,
                                          void * const user_data ATTR_UNUSED);

static xmlrpc_value * MHA_MW_SetValChangeSupport(xmlrpc_env * const envP,
                                                 xmlrpc_value * const param_array,
                                                 void * const user_data ATTR_UNUSED);

static xmlrpc_value * MHA_MW_ReportEvent(xmlrpc_env * const envP,
                                                 xmlrpc_value * const param_array,
                                                 void * const user_data ATTR_UNUSED);


static xmlrpc_value * PAN_XMLRPC_COMMON_PanMWTerm(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);
		
static xmlrpc_value * PAN_XMLRPC_COMMON_PanMWInit(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

static xmlrpc_value * PAN_XMLRPC_HoldPortMapping(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);
static xmlrpc_value * PAN_XMLRPC_ResumePortMapping(
    xmlrpc_env * const envP, xmlrpc_value * const param_array, void * const user_data ATTR_UNUSED);


Rpc_t MW_XMLRPCS[] = {
    {
        .rpc = MHA_MW_SetDefaultValues,
        .user_friendly = "setDefaultValues"
    },
    {
        .rpc = MHA_MW_SetErrParams,
        .user_friendly = "setErrParams"
    },
    {
        .rpc = MHA_MW_SetAttrNotification,
        .user_friendly = "setAttrNotification"
    },
    {
        .rpc = MHA_MW_SetAttrValue,
        .user_friendly = "setAttrValue"
    },
    {
        .rpc = MHA_MW_GetReportedAttr,
        .user_friendly = "getReportedAttr"
    },
    {
        .rpc = MHA_MW_SetAsyncResp,
        .user_friendly = "setAsyncResp"
    },
    {
        .rpc = MHA_MW_SetValChangeSupport,
        .user_friendly = "setValChangeSupport"
    },
	{
        .rpc = MHA_MW_ReportEvent,
        .user_friendly = "reportEvent"
    },
	{
		.rpc = PAN_XMLRPC_COMMON_PanMWTerm,
		.user_friendly = "pan_term"
	},
	{
		.rpc = PAN_XMLRPC_COMMON_PanMWInit,
		.user_friendly = "pan_init"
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
        .rpc = NULL,
        .user_friendly = NULL
    }
};

/* MW stubs */
static struct MW_STUB_Tag{
    struct MW_DEFAULTS_Tag{
        int int_v;
        bool bool_v;
        char str[256];
        char hex[256];
        time_t time_v;
        uint32_t panEnum;
        int num_instances;
    } defaults;
    PAN_PARAM *err_params;
    int asyncDelay;
    int valChangeSupported;
}MW_STUB = {
    .defaults.int_v = 0,
    .defaults.bool_v = false,
    .defaults.str = "DEFAULT",
    .defaults.hex = "572600FF",
    .defaults.time_v = 0,
    .defaults.num_instances = 1,
    .defaults.panEnum = 24U,//PAN_ENUM_MW_HardDisk_Status_Spinning,
    .err_params = NULL,
    .asyncDelay = -1,
    .valChangeSupported = 1
};

static char* attrVals[PANMW_ATTR_CODE_LAST];

static xmlrpc_value * MHA_MW_SetDefaultValues(xmlrpc_env * const envP,
                                              xmlrpc_value * const param_array,
                                              void * const user_data ATTR_UNUSED)
{
    int rv = -1;
    xmlrpc_value *pStruct, *pKey, *pValue;
    int structSize, idx, val;
    char *pStr, *pStrVal;
    DIAG_DECLARE_FUNCTION("MHA_MW_SetDefaultValues");
    XMLRPC_TRY(xmlrpc_array_read_item(envP, param_array, 0U, &pStruct));
    XMLRPC_ASSERT(XMLRPC_TYPE_STRUCT == xmlrpc_value_type(pStruct));
    XMLRPC_TRY(structSize = xmlrpc_struct_size(envP, pStruct));
    for (idx = 0U ; idx < structSize ; idx++)
    {
    	XMLRPC_TRY(xmlrpc_struct_get_key_and_value(envP, pStruct, idx, &pKey, &pValue));
        XMLRPC_TRY(xmlrpc_decompose_value(envP, pKey, "s", &pStr));
        if(!strcmp(pStr, "string"))
        {
            XMLRPC_TRY(xmlrpc_decompose_value(envP, pValue, "s", &pStrVal));
            strcpy(MW_STUB.defaults.str, pStrVal);
            PAN_TEST_ERR("SETTING STRING VALUE  %s", MW_STUB.defaults.str);
	    free(pStrVal);
        }
        else if(!strcmp(pStr, "int"))
        {
            XMLRPC_TRY(xmlrpc_decompose_value(envP, pValue, "i", &MW_STUB.defaults.int_v));
            PAN_TEST_ERR("SETTING INT VALUE  %d", MW_STUB.defaults.int_v);
        }
        else if(!strcmp(pStr, "bool"))
        {
            XMLRPC_TRY(xmlrpc_decompose_value(envP, pValue, "i", &val));
            MW_STUB.defaults.bool_v = (val ? true : false);
        }
        else if(!strcmp(pStr, "hex"))
        {
            XMLRPC_TRY(xmlrpc_decompose_value(envP, pValue, "s", &pStrVal));
            strcpy(MW_STUB.defaults.hex, pStrVal);
	    free(pStrVal);
        }
        else if(!strcmp(pStr, "time"))
        {
            XMLRPC_TRY(xmlrpc_decompose_value(envP, pValue, "i", &MW_STUB.defaults.time_v));
        }
        else if(!strcmp(pStr, "num_instances"))
        {
            XMLRPC_TRY(xmlrpc_decompose_value(envP, pValue, "i", &MW_STUB.defaults.num_instances));
        }
        else{
            PAN_TEST_ERR("unknown setting %s", pStr);
        }
	free(pStr);
    }

    rv = 0;

__e:

    if(pStruct){
        xmlrpc_DECREF(pStruct);
    }

    return xmlrpc_build_value(envP, "i", rv);
}

static xmlrpc_value * MHA_MW_SetErrParams(xmlrpc_env * const envP,
                                          xmlrpc_value * const param_array,
                                          void * const user_data ATTR_UNUSED)
{
    int rv = -1;
    xmlrpc_value *pParamName;
    int numParams, idx;
    char *pStr;
    PAN_PARAM *pWrite;
    DIAG_DECLARE_FUNCTION("MHA_MW_SetErrParams");
    XMLRPC_TRY(numParams = xmlrpc_array_size(envP, param_array));
    
    if(MW_STUB.err_params)
    {
        free(MW_STUB.err_params);
    }
    MW_STUB.err_params = (PAN_PARAM*)calloc(numParams+1, sizeof(PAN_PARAM));
    pWrite = MW_STUB.err_params;
    *pWrite = PAN_PARAM_NULL;

    for (idx = 0U ; idx < numParams ; idx++)
    {
        XMLRPC_TRY(xmlrpc_array_read_item(envP, param_array, 0U, &pParamName));
        XMLRPC_TRY(xmlrpc_decompose_value(envP, pParamName, "s", &pStr));
        *pWrite = PAN_XMLRPC_COMMON_FindParamByName(pStr);
        if(PAN_PARAM_NULL == *pWrite)
        {
            PAN_TEST_ERR("unknown param name: %s", pStr);
        }
        else
        {
            pWrite++;
            *pWrite = *pWrite = PAN_PARAM_NULL;
        }
        if(pParamName){
            xmlrpc_DECREF(pParamName);
        }
        free(pStr);
    }

    rv = 0;

__e:
    return xmlrpc_build_value(envP, "i", rv);
}

static xmlrpc_value * PAN_XMLRPC_COMMON_PanMWTerm(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);
    PANMW_M2P_PanTerm();
    printf("<XMLRPC server>: PANMW_M2P_PanTerm() returned\n");
    return xmlrpc_build_value(envP, "i", 0U);
}

extern int readAttrib(xmlrpc_env * const envP,
                      const xmlrpc_value *pKey,
                      const xmlrpc_value *pVal,
                      PANMW_ATTRIB_T *pNativeAttr);

static xmlrpc_value * PAN_XMLRPC_COMMON_PanMWInit(xmlrpc_env * const envP,
                                         xmlrpc_value * const param_array,
                                         void * const user_data ATTR_UNUSED)
{
    PANMW_ATTRIB_T *attr = NULL;
    int numAttr, idx;
    const xmlrpc_value *pAttrSt = NULL;
    const xmlrpc_value *pKey, *pVal;
    int rv = -1;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

    xmlrpc_array_read_item(envP, param_array, 0U, &pAttrSt);

    numAttr = xmlrpc_struct_size(envP, pAttrSt);
    PAN_XMLRPC_CHK_ERR("xmlrpc_struct_size() for attr array failed");

    attr = calloc(numAttr, sizeof(PANMW_ATTRIB_T));

    for(idx = 0 ; idx < numAttr ; ++idx)
    {
        xmlrpc_struct_read_member(envP, pAttrSt, idx, &pKey, &pVal);
        PAN_XMLRPC_CHK_ERR("xmlrpc_struct_read_member() faild for idx=%d", idx);

        if(readAttrib(envP, pKey, pVal, &attr[idx]))
        {
            PAN_XMLRPC_PRINTF("failed reading attrib idx=%u", idx);
            goto __E;
        }
        if (pKey) {
            xmlrpc_DECREF(pKey);
        }
        if (pVal) {
            xmlrpc_DECREF(pVal);
        }
    }

    rv = PANMW_M2P_PanInit(attr, numAttr);

__E:
    if (pAttrSt) {
        xmlrpc_DECREF(pAttrSt);
    }

    if(attr)
    {
        for(idx = 0 ; idx < numAttr ; ++idx){
            if((attr[idx].value.dt == PAN_DATATYPE_string) && attr[idx].value.ds.string.buf){
                free(attr[idx].value.ds.string.buf);
            }
        }
        free(attr);
    }

	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, rv);
    return xmlrpc_build_value(envP, "i", rv);
}


static xmlrpc_value * MHA_MW_SetAttrNotification(xmlrpc_env * const envP,
						 xmlrpc_value * const param_array,
						 void * const user_data ATTR_UNUSED)
{
    PANMW_ATTR_CODE_t attrCode;
    int enableFlag;
    DIAG_DECLARE_FUNCTION("MHA_MW_SetAttrNotification");
    PAN_TEST_PRINTF("called");
    XMLRPC_TRY(xmlrpc_decompose_value(envP, param_array, "(ii)", &attrCode, &enableFlag));
    PAN_TEST_PRINTF("attr=%u enableFlag=%d", attrCode, enableFlag);
    PANMW_M2P_SetAttrNotification(attrCode,(enableFlag ? true : false));
__e:
    return xmlrpc_build_value(envP, "i", 0);
}

static xmlrpc_value * MHA_MW_SetAttrValue(xmlrpc_env * const envP,
					  xmlrpc_value * const param_array,
					  void * const user_data ATTR_UNUSED)
{
    PANMW_ATTR_CODE_t attr_code;
    char *value = NULL;
    PAN_ATTR_VAL attr_val;
    
    DIAG_DECLARE_FUNCTION("MHA_MW_SetAttrValue");
    PAN_TEST_PRINTF("called");
    /* supporting only string attribs */
    XMLRPC_TRY(xmlrpc_decompose_value(envP, param_array, "(is)", &attr_code, &value));
    PAN_TEST_PRINTF("attr=%u value=%s", attr_code, value);
    attr_val.dt = PAN_DATATYPE_string;
    attr_val.ds.string.buf = value;
    attr_val.ds.string.len = strlen(value);
    PANMW_M2P_SetAttrValue(attr_code, &attr_val);
__e:
    if(value){
	free(value);
    }
    return xmlrpc_build_value(envP, "i", 0);
}

static xmlrpc_value * MHA_MW_GetReportedAttr(xmlrpc_env * const envP,
                                             xmlrpc_value * const param_array,
                                             void * const user_data ATTR_UNUSED)
{
    PANMW_ATTR_CODE_t attrCode;
    xmlrpc_value * rv = NULL;
    DIAG_DECLARE_FUNCTION("MHA_MW_GetReportedAttr");
    PAN_TEST_PRINTF("called");
    XMLRPC_TRY(xmlrpc_decompose_value(envP, param_array, "(i)", &attrCode));
    PAN_TEST_PRINTF("attr=%u", attrCode);
    if(attrVals[attrCode]){
        rv = xmlrpc_build_value(envP, "s", attrVals[attrCode]);
        free(attrVals[attrCode]);
        attrVals[attrCode] = NULL;
    }

__e:

    if(!rv){
        rv = xmlrpc_build_value(envP, "s", "");
    }

    return rv;
}

static xmlrpc_value * MHA_MW_SetAsyncResp(xmlrpc_env * const envP,
                                          xmlrpc_value * const param_array,
                                          void * const user_data ATTR_UNUSED)
{
    DIAG_DECLARE_FUNCTION("MHA_MW_SetAsyncResp");
    PAN_TEST_PRINTF("called");
    XMLRPC_TRY(xmlrpc_decompose_value(envP, param_array, "(i)", &MW_STUB.asyncDelay));
    PAN_TEST_PRINTF("MW_STUB.asyncDelay=%d", MW_STUB.asyncDelay);
__e:
    return xmlrpc_build_value(envP, "i", 0);
}

static xmlrpc_value * MHA_MW_SetValChangeSupport(xmlrpc_env * const envP,
                                                 xmlrpc_value * const param_array,
                                                 void * const user_data ATTR_UNUSED)
{
    DIAG_DECLARE_FUNCTION("MHA_MW_SetValChangeSupport");
    PAN_TEST_PRINTF("called");
    XMLRPC_TRY(xmlrpc_decompose_value(envP, param_array, "(i)", &MW_STUB.valChangeSupported));
    PAN_TEST_PRINTF("MW_STUB.valChangeSupported=%d", MW_STUB.valChangeSupported);
__e:
    return xmlrpc_build_value(envP, "i", 0);
}
uint32_t tDigit(uint32_t num, uint32_t index)
{
	uint32_t i=0;
	for (i=0;i<index;++i)
	{
		num=num/10;
	}
	return num%10;
}
static xmlrpc_value * MHA_MW_ReportEvent(xmlrpc_env * const envP,
                                                 xmlrpc_value * const param_array,
                                                 void * const user_data ATTR_UNUSED)
{
    DIAG_DECLARE_FUNCTION("MHA_MW_ReportEvent");
    PAN_TEST_PRINTF("called");
	uint32_t eventToReport,eventDataToReport,e;
    XMLRPC_TRY(xmlrpc_decompose_value(envP, param_array, "(ii)", &eventToReport, &eventDataToReport));
	e=eventDataToReport;
	PAN_TEST_PRINTF("called with ev=%d,data=%d",eventToReport,e);
	//Calling pan Tracker
	if(eventToReport==1){		
		PANMW_TRACKER_RFTuningEventData ev={tDigit(e,2),(tDigit(e,1)==1),(tDigit(e,0)==1)};
		PAN_TEST_PRINTF("report tuner i=%d, flag1=%d, flag2=%d",tDigit(e,2),tDigit(e,1),tDigit(e,0) );
		PANMW_TRACKER_ReportRFTuningEvent(&ev);
	}
	else if (eventToReport==2)
	{
		PANMW_TRACKER_RecordData ev2={
			.channelName=itoa(tDigit(e,0)),
			.eventName=itoa(tDigit(e,0)),
			.exceptionStr=itoa(tDigit(e,0)),
			.logicalChannelNum=tDigit(e,1),
			.durationSec=tDigit(e,1),
			.actualStartTime=tDigit(e,1),
			.scheduledStartTime=tDigit(e,1),
			.fileSizeMB=tDigit(e,1),
			.bookingType=PANMW_TRACKER_RecordBookingType_Push,
			.status=(tDigit(e,2)==2) ? PANMW_TRACKER_RecordStatus_Success 
			:(tDigit(e,2)==1) ? PANMW_TRACKER_RecordStatus_Partial : PANMW_TRACKER_RecordStatus_Failure,
		};
		if (ev2.status==PANMW_TRACKER_RecordStatus_Success)
		{
			PAN_TEST_PRINTF("report rec strData=%d, fintData=%d",tDigit(e,0),tDigit(e,1) );
		}
		else if (ev2.status==PANMW_TRACKER_RecordStatus_Partial)
		{
			PAN_TEST_PRINTF("report partRec strData=%d, fintData=%d",tDigit(e,0),tDigit(e,1) );
		}
		else if (ev2.status==PANMW_TRACKER_RecordStatus_Failure)
		{
			PAN_TEST_PRINTF("report failRec strData=%d, fintData=%d",tDigit(e,0),tDigit(e,1) );
		}
		PANMW_TRACKER_ReportRecord(&ev2);
	}
	else if (eventToReport==3)
	{
		PANMW_TRACKER_OSDData ev3={.OSDID=itoa(e)};
		PAN_TEST_PRINTF("report osd data=%d",e );
		PANMW_TRACKER_ReportOSD(&ev3);	
	}

        else if (eventToReport==4)
        {
            ReportVodEvent(e);
        }
__e:
    return xmlrpc_build_value(envP, "i", 0);
}

static void * MHA_MW_Main(void* args){
    int st;
    int fd;
    struct pollfd pollFd;
    MHA_STUB_AsyncFunc_t aFunc;

    DIAG_DECLARE_FUNCTION("MHA_MW_Main");

    PAN_TEST_PRINTF("started");

    fd = open(MHA_STUB_FIFO_NAME, O_RDONLY);
    if(!fd){
        PAN_TEST_PRINTF("open %s failed for read errno=%d", MHA_STUB_FIFO_NAME, errno);
    }
    else{
        while(1){
            memset(&pollFd, 0, sizeof(pollFd));
            pollFd.fd = fd;
            pollFd.events = POLLIN;
            
            st = poll(&pollFd, 1, -1);
            if(st <= 0){
                PAN_TEST_PRINTF("unexpected poll result=%d errno=%d", st, errno);
            }
            else if(pollFd.revents & POLLIN){
                st = read(pollFd.fd, &aFunc, sizeof(aFunc));
                if(sizeof(aFunc) != st){
                    PAN_TEST_PRINTF("read %d instead of %d errno=%d", st, sizeof(aFunc), errno);
                }
                else{
                    st = aFunc.func(aFunc.data);
                    if(st){
                        /* exit */
                        break;
                    }
                }
            }
        }
        close(fd);
        unlink(MHA_STUB_FIFO_NAME);
    }

    return NULL;
}

static int MHA_MW_AsyncGetParam(void *data){
    DIAG_DECLARE_FUNCTION("MHA_MW_AsyncGetParam");
    PAN_TEST_PRINTF("called");
    if(MW_STUB.asyncDelay > 0){
        PAN_TEST_PRINTF("sleep %d", MW_STUB.asyncDelay);
        sleep(MW_STUB.asyncDelay);
    }
    MHA_MW_GetParamResp((MHA_STUB_GetParamReq_t*)data);
    free(data);
    return 0;
}

static int MHA_MW_AsyncExit(void *data)
{
    return -1;
}

static void MHA_MW_GetParamResp(const MHA_STUB_GetParamReq_t * req){

    PAN_PARAM_VAL val;
    bool err = false;
    int i;
    const char * paramName;
    PAN_PARAM_IVECTOR_t emptyIVec = PAN_PARAM_IVECTOR_INITIALIZER;
    bool foundParam = false;

    DIAG_DECLARE_FUNCTION("MHA_MW_GetParamResp");

    /* handle specific  params of KDG */
    foundParam = MHA_MW_GetParamRespSpecificParam(req, &val);
 
    if (!foundParam)
    {
        switch(DCF_GetParamType(req->param, true))
        {
        case PAN_DATATYPE_uint32:
        case PAN_DATATYPE_int32:
            val.int32 = MW_STUB.defaults.int_v;
            break;
        case PAN_DATATYPE_boolean:
            val.boolean = MW_STUB.defaults.bool_v;
            break;
        case PAN_DATATYPE_string:
            val.string.buf = MW_STUB.defaults.str;
            break;
        case PAN_DATATYPE_dateTime:
            val.dateTime = MW_STUB.defaults.time_v;
            break;
        case PAN_DATATYPE_panEnum:
            val.panEnum = MW_STUB.defaults.panEnum;
            break;
        default:
            DIAG_LOG_ERROR(PanTestDiagSegment, ("unknown type for param=%u", req->param));
            PANMW_M2P_Failure_Response(req->reqH, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
            err = true;
        }
    }

    for(i = 0 ; MW_STUB.err_params && MW_STUB.err_params[i] != PAN_PARAM_NULL ; i++)
    {
        if(req->param == MW_STUB.err_params[i])
        {
            PANMW_M2P_Failure_Response(req->reqH, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
            err = true;
            break;
        }
    }

    if(!err && (DCF_GetParamNumInstanceIndexes(req->param) <= 0))
    {
	if(memcmp(&emptyIVec, req->iVec, sizeof(emptyIVec))){
            DIAG_LOG_ERROR(PanTestDiagSegment, ("param=%s expected all zero iVec", DCF_GetParamName(req->param)));
	    PANMW_M2P_Failure_Response(req->reqH, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
            err = true;
	}
    }

    if(!err)
    {
        PANMW_M2P_GetParam_Response(req->reqH, &val);
    }
}

void MW_STUBS_Init(void){
    static char* segName = "PAN_TEST";
    int st;
    pthread_t thrId;
    int r;
    DIAG_DECLARE_FUNCTION("MW_STUBS_Init");
    DIAG_LOG_RegisterTraceSegment(segName, strlen(segName), NULL, &PanTestDiagSegment);

    st = mkfifo(MHA_STUB_FIFO_NAME, S_IWUSR | S_IRUSR | S_IRGRP | S_IROTH);
    if(st){
        PAN_TEST_PRINTF("mkfifo %s failed errno=%d", MHA_STUB_FIFO_NAME, errno);
        goto __e;
    }

    st = pthread_create(&thrId, NULL, MHA_MW_Main, NULL);
    if(st){
        PAN_TEST_PRINTF("pthread_create failed errno=%d", errno);
        goto __e;
    }

    for(r = 0 ; r < 5 ; r++){
        st = open(MHA_STUB_FIFO_NAME, O_WRONLY);
        if(!st){
            PAN_TEST_PRINTF("open %s for write failed errno=%d [%d]", MHA_STUB_FIFO_NAME, errno, r);
            sleep(1);
        }
        else{
            MHA_STUB_FIFO_FD = st;
            break;
        }
    }
__e:
    return;
}

void MW_STUBS_Term(void)
{
    int i;
    static MHA_STUB_AsyncFunc_t aFunc = {MHA_MW_AsyncExit,NULL};
    if(MW_STUB.err_params)
    {
        free(MW_STUB.err_params);
    }
    for (i=0; i<sizeof(attrVals)/sizeof(attrVals[0]);i++)
    {
        if(attrVals[i]){
            free(attrVals[i]);
        }
    }
    DIAG_LOG_UnregisterTraceSegment(PanTestDiagSegment);

    if(MHA_STUB_FIFO_FD){
        write(MHA_STUB_FIFO_FD, &aFunc, sizeof(aFunc));
        close(MHA_STUB_FIFO_FD);
        MHA_STUB_FIFO_FD = 0;
    }
}

/* MW stubs */

PANMW_STAT PANMW_P2M_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
    MHA_STUB_GetParamReq_t* req = NULL;
    MHA_STUB_AsyncFunc_t aFunc;
    
    DIAG_DECLARE_FUNCTION("PANMW_P2M_GetParam");

    req = calloc(1, sizeof(MHA_STUB_GetParamReq_t));

    req->reqH = reqH;
    req->param = param;
    if(iVec){
        memcpy(req->iVec, iVec, sizeof(req->iVec));
    }

    if(MW_STUB.asyncDelay >= 0){
        aFunc.func = MHA_MW_AsyncGetParam;
        aFunc.data = req;
        write(MHA_STUB_FIFO_FD, &aFunc, sizeof(aFunc));
    }
    else{
        MHA_MW_GetParamResp(req);
        free(req);
    }

    return PANMW_STAT_OK;
}

PANMW_STAT PANMW_P2M_SetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pVal)
{
    bool err = false;
    int i;

    for(i = 0 ; MW_STUB.err_params && MW_STUB.err_params[i] != PAN_PARAM_NULL ; i++)
    {
        if(param == MW_STUB.err_params[i])
        {
            PANMW_M2P_Failure_Response(reqH, PANMW_STAT_FAILED_TO_RETRIVE_DATA);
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

    PAN_TEST_PRINTF("param=%d valChangeSupport=%d", param, MW_STUB.valChangeSupported);

    return MW_STUB.valChangeSupported ? PANMW_STAT_OK : PANMW_STAT_NOT_SUPPORTED;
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

PANMW_STAT PANMW_P2M_NotifyAttrValue(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue)
{
    DIAG_DECLARE_FUNCTION("PANMW_P2M_NotifyAttrValue");
    if(attrVals[attrCode]){
        free(attrVals[attrCode]);
    }
    attrVals[attrCode] = strdup(PAN_UTIL_aData_toString(pValue));
    PAN_TEST_PRINTF("attr=%u val=%s", attrCode, pValue->ds.string.buf);
    return PANMW_STAT_OK;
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



/*
* EOF.
*/

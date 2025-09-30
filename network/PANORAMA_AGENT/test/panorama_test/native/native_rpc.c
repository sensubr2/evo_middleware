#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <pthread.h>
#include <fcntl.h>
#include <poll.h>

#include "pan_xmlrpc_common.h"
#include "panmw.h"
#include "dcf.h"

#include "tr069_cfg.h"
#include "pan_conf.h"
#include "pan_utils.h"
#include "str.h"

#include "panos.h"
#include "test_utils.h"

#include "diag_log.h"
#include "libpan.h"
#include "pan_params.h"

#define PAN_TEST_PRINTF(...) DIAG_LOG_INFO(PanTestDiagSegment, (__VA_ARGS__))
#define PAN_TEST_ERR(...) DIAG_LOG_ERROR(PanTestDiagSegment, (__VA_ARGS__))

#define PAN_XMLRPC_PRINTF(...) printf("<XMLRPC server>:%s:%s:%u:", __FILE__, __FUNCTION__,__LINE__);printf(__VA_ARGS__);printf("\n")
#define XMLRPC_TRY(e) (e); if(envP->fault_occurred){PAN_TEST_ERR("****XMLRPC_FAILURE: %s", #e);goto __e;}(void)0
#define PAN_XMLRPC_CHK_ERR(...) if (envP->fault_occurred) { PAN_XMLRPC_PRINTF(__VA_ARGS__); goto __E;}(void)0

#define MHA_ATTR_DESC_ITEM(a) {a,#a}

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
static int MHA_MW_AsyncExit(void *data);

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

static xmlrpc_value * MHA_MW_GetReportedAttr(xmlrpc_env * const envP,
                                             xmlrpc_value * const param_array,
                                             void * const user_data ATTR_UNUSED);

static xmlrpc_value * MHA_MW_SetAsyncResp(xmlrpc_env * const envP,
                                          xmlrpc_value * const param_array,
                                          void * const user_data ATTR_UNUSED);

static xmlrpc_value * MHA_MW_SetValChangeSupport(xmlrpc_env * const envP,
                                                 xmlrpc_value * const param_array,
                                                 void * const user_data ATTR_UNUSED);

static xmlrpc_value * PAN_XMLRPC_COMMON_PanMWTerm(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);
		
static xmlrpc_value * PAN_XMLRPC_COMMON_PanMWInit(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED);

/*****************************************************************************************/

static PAN_STAT testGPV(PAN_DataSource self, PAN_PARAM param, 
                        const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL *val);

PAN_STAT testGNI(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, 
                 uint32_t dimension, uint32_t *pIndex);

PAN_STAT testSPV(PAN_DataSource self, PAN_PARAM param, 
		 const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* val);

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
        .rpc = MHA_MW_GetReportedAttr,
        .user_friendly = "getReportedAttr"
    },
    {
        .rpc = MHA_MW_SetAsyncResp,
        .user_friendly = "setAsyncResp"
    },
    {
        .rpc = PAN_XMLRPC_COMMON_PanMWInit,
        .user_friendly = "pan_init"
    },
    {
        .rpc = PAN_XMLRPC_COMMON_PanMWTerm,
        .user_friendly = "pan_term"
    },
    {
        .rpc = MHA_MW_SetValChangeSupport,
        .user_friendly = "setValChangeSupport"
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
    .err_params = NULL,
    .asyncDelay = -1,
    .valChangeSupported = 1
};

static char* attrVals[PANMW_ATTR_CODE_LAST];

static xmlrpc_value * PAN_XMLRPC_COMMON_PanMWTerm(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	int ret;
	int idx;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);
	for (idx=40; idx>=0; idx--)
	{
	PAN_UnregisterDataSource(idx);
	}
	ret = (PANMW_STAT)PAN_Term();
	DIAG_LOG_Term();
    printf("<XMLRPC server>: PANMW_M2P_PanTerm() returned\n");
    return xmlrpc_build_value(envP, "i", ret);
}

static PAN_STAT testGPV(PAN_DataSource self, PAN_PARAM param, 
	const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL *val)
{
	switch (DCF_GetParamType(param, true))
	{
		case PAN_DATATYPE_int32: val->int32 = 0; break;
		case PAN_DATATYPE_uint32: val->uint32 = 0U; break;
		case PAN_DATATYPE_boolean: val->boolean = false; break;
		case PAN_DATATYPE_string: val->string.buf = "STRING"; break;
		case PAN_DATATYPE_dateTime: val->dateTime = 0; break;
	}
//	printf("<XMLRPC server>: param=%s, type=%d\n", DCF_GetParamName(param), DCF_GetParamType(param));
	return PAN_STAT_OK;
}

/**  @brief Set param value request function
  *
  *  @param[in] self DS reference
  *  @param[in] param the param requested
  *  @param[in] iVec the instance indexes.
  *  @param[in] val the value to set the param to, NOTE when this function returns this pointer is no longer valid
  *  @retval PAN_STAT_OK on success
  *  @retval other on failure
  */
PAN_STAT testSPV(PAN_DataSource self, PAN_PARAM param, 
		 const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* val)

{
    return PAN_STAT_OK;
}
							  
PAN_STAT testGNI(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, 
		uint32_t dimension, uint32_t *pIndex)
{
	*pIndex = 1 - *pIndex;
	return PAN_STAT_OK;
}

struct PAN_DataSource_Tag testDS = {
	.getParamVal=testGPV,
	.setParamVal=testSPV,
	.getNextIndex=testGNI,
};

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
    xmlrpc_value *pAttrSt = NULL;
    xmlrpc_value *pKey, *pVal;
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

	DIAG_LOG_Init();
        PAN_ATTRIB_T* tmpAttr;
        tmpAttr->attrCode = attr->attrCode;
        tmpAttr->value = attr->value;
	rv = (int)PAN_Init(tmpAttr, numAttr);
	for (idx=40; idx>=0; idx--)
	{
            if (idx == PAN_GROUP_PAN)
            {
                PAN_RegisterDataSource(idx, &panDs);
            }
            else
            {
                PAN_RegisterDataSource(idx, &testDS);
            }
        }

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
	    free(pStrVal);
        }
        else if(!strcmp(pStr, "int"))
        {
            XMLRPC_TRY(xmlrpc_decompose_value(envP, pValue, "i", &MW_STUB.defaults.int_v));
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
    xmlrpc_value* pParamName;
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


static int MHA_MW_AsyncExit(void *data)
{
    return -1;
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

/*
* EOF.
*/

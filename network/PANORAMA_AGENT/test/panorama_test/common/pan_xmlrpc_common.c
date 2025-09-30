#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include "systemtime.h"
#include "pan_xmlrpc_common.h"


#include "panmw.h"
#include "dcf.h"
#include "mwds.h"

#include "tr069_cfg.h"
#include "pan_conf.h"
#include "rnc_msg.h"
/*============================================DEFINITIONS====================================================================*/

extern struct PAN_PARAM_METADATA_TABLE g_panParamMetadataTable;


static xmlrpc_value * PAN_XMLRPC_RemoveLiveFiles(xmlrpc_env * const envP,
						 xmlrpc_value * const param_array,
						 void * const user_data ATTR_UNUSED);

static xmlrpc_value * PAN_XMLRPC_RemoveDMFile(xmlrpc_env * const envP,
						 xmlrpc_value * const param_array,
						 void * const user_data ATTR_UNUSED);

static xmlrpc_value * PAN_XMLRPC_RestoreDMFile(xmlrpc_env * const envP,
						 xmlrpc_value * const param_array,
						 void * const user_data ATTR_UNUSED);



static xmlrpc_value * PAN_XMLRPC_GetAttributes(xmlrpc_env * const envP,
                                               xmlrpc_value * const param_array,
                                               void * const user_data ATTR_UNUSED);

static xmlrpc_value * PAN_XMLRPC_UpdateConfig(xmlrpc_env * const envP,
					      xmlrpc_value * const param_array,
					      void * const user_data ATTR_UNUSED);

static xmlrpc_value * PAN_XMLRPC_SetTime(xmlrpc_env * const envP,
				  xmlrpc_value * const param_array,
				  void * const user_data ATTR_UNUSED);

int readAttrib(xmlrpc_env * const envP,
                      const xmlrpc_value *pKey,
                      const xmlrpc_value *pVal,
                      PANMW_ATTRIB_T *pNativeAttr);
xmlrpc_value * PAN_XMLRPC_COMMON_PanInit(xmlrpc_env * const envP,
                                         xmlrpc_value * const param_array,
                                         void * const user_data ATTR_UNUSED);
xmlrpc_value * PAN_XMLRPC_COMMON_PanTerm(xmlrpc_env * const envP,
                                         xmlrpc_value * const param_array,
                                         void * const user_data ATTR_UNUSED);

#define PAN_XMLRPC_PRINTF(...) printf("<XMLRPC server>:%s:%s:%u:", __FILE__, __FUNCTION__,__LINE__);printf(__VA_ARGS__);printf("\n")
#define PAN_XMLRPC_CHK_ERR(...) if (envP->fault_occurred) { PAN_XMLRPC_PRINTF(__VA_ARGS__); goto __E;}(void)0

#define CONFIG_FILE "../config/pan.cfg"
#define PAN_PARAM_STR_MAX_LEN (100U)
static void getParamType(const char* strParamName, PAN_DATATYPE_t* paramType);

/*============================================PUBLIC ATTRIBUTES==============================================================*/

Rpc_t PAN_COMMON_XMLRPCS[] = {
	{
		.rpc = PAN_XMLRPC_COMMON_Echo,
		.user_friendly = "echo"
	},
	{
		.rpc = PAN_XMLRPC_COMMON_ConnectionRequest,
		.user_friendly = "cnr"
	},
	{
		.rpc = PAN_XMLRPC_COMMON_ValueChanged,
		.user_friendly = "value_changed"
	},
	{
		.rpc = PAN_XMLRPC_COMMON_Sleep,
		.user_friendly = "sleep"
	},
	{
		.rpc = PAN_XMLRPC_COMMON_PanInit,
		.user_friendly = "tm_init"
	},
	{
		.rpc = PAN_XMLRPC_COMMON_PanTerm,
		.user_friendly = "tm_term"
	},
	{
		.rpc = PAN_XMLRPC_RemoveLiveFiles,
		.user_friendly = "remove_files"
	},
	{
		.rpc = PAN_XMLRPC_RemoveDMFile,
		.user_friendly = "remove_dmFile"
	},
	{
		.rpc = PAN_XMLRPC_RestoreDMFile,
		.user_friendly = "restore_dmFile"
	},

	{
		.rpc = PAN_XMLRPC_Kill,
		.user_friendly = "kill"
	},
	{
	    	.rpc = PAN_XMLRPC_GetAttributes,
		.user_friendly = "get_attributes"
	},
	{
		.rpc = PAN_XMLRPC_UpdateConfig,
		.user_friendly = "update_config"
	},
	{
		.rpc = PAN_XMLRPC_SetTime,
		.user_friendly = "set_time"
	},
	{
		.rpc = PAN_XMLRPC_COMMON_RegisterUploader,
		.user_friendly = "register_uploader"
	},
	{
		.rpc = PAN_XMLRPC_COMMON_RegisterDownloader,
		.user_friendly = "register_downloader"
	},
	{
		.rpc = PAN_XMLRPC_COMMON_GetLastTransferURI,
		.user_friendly = "get_last_transfer_uri"
	},
	{
		.rpc = PAN_XMLRPC_COMMON_NotifyTransferStatus,
		.user_friendly = "notify_transfer_status"
	},
	{
		.rpc = NULL,
		.user_friendly = NULL
	}
};

/*============================================PUBLIC FUNCTIONS===============================================================*/

RNC_MSG_EVENT_LISTENER_CB l_rnc_register_listener = NULL;

xmlrpc_value * PAN_XMLRPC_Kill(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
    printf("KILL!!!!!\n");
    exit(0);
}

PAN_PARAM PAN_XMLRPC_COMMON_FindParamByName(const char * name)
{
    uint32_t i;
    PAN_PARAM rv = PAN_PARAM_NULL;

    for (i = 0U ; i < g_panParamMetadataTable.numRows ; i++)
    {
        if(!strcmp(name, g_panParamMetadataTable.rows[i].name))
        {
            rv = g_panParamMetadataTable.rows[i].param;
            break;
        }
    }
    return rv;
}

int PAN_XMLRPC_COMMON_StartAbyssServer(int ref_port)
{
	int ret = 0;
	Rpc_t *pRpc, **pRpcSet;
	xmlrpc_server_abyss_parms serverparm;
	xmlrpc_registry * registryP;
	xmlrpc_env envP;
    Rpc_t *rpcSets[] = {PAN_COMMON_XMLRPCS, MW_XMLRPCS, NULL};

    MW_STUBS_Init();

	xmlrpc_env_init(&envP);
    xmlInitParser();

	registryP = xmlrpc_registry_new(&envP);

	for (pRpcSet = rpcSets ; *pRpcSet != NULL ; ++pRpcSet) {
		for (pRpc = *pRpcSet; pRpc->rpc != NULL; ++pRpc) {
			xmlrpc_registry_add_method(&envP, registryP, NULL, pRpc->user_friendly, pRpc->rpc, NULL);
		}
	}

	/* In the modern form of the Abyss API, we supply parameters in memory
	   like a normal API.  We select the modern form by setting
	   config_file_name to NULL:
	 */
	serverparm.config_file_name = NULL;
	serverparm.registryP        = registryP;
	/* TODO: define an algorithm to handle the case where the port is already taken */
	serverparm.port_number      = ref_port;
	serverparm.log_file_name    = "/tmp/rcpserver_log";

	printf("Running XML-RPC server on port %d...\n", ref_port);

	xmlrpc_server_abyss(&envP, &serverparm, XMLRPC_APSIZE(log_file_name));

    xmlCleanupParser();
    xmlMemoryDump();
    xmlrpc_registry_free(registryP);

    printf("MW STUBS TERM\n");

    MW_STUBS_Term();

    printf("MW STUBS TERM DONE\n");

	return ret;
}



int PAN_XMLRPC_COMMON_GetDict(xmlrpc_env * const envP,
			      xmlrpc_value * const param_array,
			      Pair_t **ppDict,
			      size_t *pSize)
{
	xmlrpc_value  *v ,* keyP, * valueP;
	size_t size = 0, index, ret = 0;
	const char *str;

	XMLRPC_ASSERT(XMLRPC_TYPE_ARRAY == xmlrpc_value_type(param_array));
	size = xmlrpc_array_size(envP, param_array);
	if (size != 1) {
		printf("<XMLRPC server>: %s: array size is: %d, unexpected\n", __FUNCTION__,size);
		ret = -1;
		goto GetDict_E;
	}
	xmlrpc_array_read_item(envP, param_array, 0U, &v);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_array_read_item failed\n", __FUNCTION__);
		ret = -1;
		goto GetDict_E;
	}
	XMLRPC_ASSERT(XMLRPC_TYPE_STRUCT == xmlrpc_value_type(v));
	size = xmlrpc_struct_size(envP, v);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_struct_size failed\n", __FUNCTION__);
		ret = -1;
		goto GetDict_E;
	}
	*pSize = size;
	printf("<XMLRPC server>: %s: STRUCT received, size is %d\n", __FUNCTION__,size);

	*ppDict = NULL;
	if (size > 0) {
		*ppDict = (Pair_t*)malloc(size*sizeof(Pair_t));
		if (NULL == *ppDict) {
			printf("<XMLRPC server>: %s: out of memory\n", __FUNCTION__);
			ret = -1;
			goto GetDict_E;
		}
		memset(*ppDict, 0, size*sizeof(Pair_t));
		for (index = 0; index < size; index ++) {
			int len;
			xmlrpc_struct_get_key_and_value(envP, v, index, &keyP, &valueP);
			if (envP->fault_occurred) {
				printf("<XMLRPC server>: %s: xmlrpc_struct_get_key_and_value failed\n",__FUNCTION__);
				ret = -1;
				goto GetDict_E;
			}
			xmlrpc_decompose_value(envP, keyP, "s", &str);
			if (envP->fault_occurred) {
				printf("<XMLRPC server>: %s: xmlrpc_decompose_value failed\n",__FUNCTION__);
				ret = -1;
				goto GetDict_E;
			}
			len = strlen(str);
			(*ppDict)[index].key = (char *)malloc(len + 1);
			if (NULL == (*ppDict)[index].key) {
				printf("<XMLRPC server>: %s: out of memory\n", __FUNCTION__);
				ret = -1;
				goto GetDict_E;
			}
			memset((*ppDict)[index].key, 0, len + 1);
			memcpy((*ppDict)[index].key, str, len);
			free((void *)str);
			
			xmlrpc_decompose_value(envP, valueP, "s", &str);
			if (envP->fault_occurred) {
				printf("<XMLRPC server>: %s: xmlrpc_decompose_value failed\n", __FUNCTION__);
				ret = -1;
				goto GetDict_E;
			}
			len = strlen(str);
			(*ppDict)[index].value = (char *)malloc(len + 1);
			if (NULL == (*ppDict)[index].value) {
				printf("<XMLRPC server>: %s: out of memory\n", __FUNCTION__);
				ret = -1;
				goto GetDict_E;
			}
			memset((*ppDict)[index].value, 0, len + 1);
			memcpy((*ppDict)[index].value, str, len);
			free((void *)str);
			printf("<XMLRPC server>: %s: pair : (%s : %s)\n", __FUNCTION__, (*ppDict)[index].key, (*ppDict)[index].value);
		}
	}
GetDict_E:
    if (v) {
        xmlrpc_DECREF(v);
    }
	if (-1 == ret) {
	    if (*ppDict) {
		for (index = 0; index < size; index ++) {
		   free((void*) ((*ppDict)[index].key) );
		   free((void*) ((*ppDict)[index].value) );
		}
		free((void *)*ppDict);
	    }
	}
	return ret;
}

xmlrpc_value * PAN_XMLRPC_COMMON_ValueChanged(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	size_t size = 0, ret = 0;
	Pair_t *pDict;
	PAN_ABSTRACT_DATA val;
        PAN_DATATYPE_t paramType = 0;
	printf("<XMLRPC server>: executing PAN_XMLRPC_COMMON_ValueChanged()\n");
	if (PAN_XMLRPC_COMMON_GetDict(envP,param_array,&pDict, &size) < 0) {
		printf("<XMLRPC server>: %s: PAN_XMLRPC_COMMON_GetDict failed\n");
		ret = -1;
		goto ValueChanged_E;
	}
	memset(&val, 0U, sizeof(val));
        getParamType(pDict->key, &paramType);
        if (paramType != 0)
        {
            switch (paramType)
            {
                case PAN_DATATYPE_boolean:
                    if (strcmp(pDict->value, "true") == 0)
                    {
                        val.ds.boolean = true;
                    }
                    else
                    {
                        val.ds.boolean = false;
                    }
                    break;
                default:
                    val.ds.string.buf = pDict->value;
                    break;
            }
        }
	PAN_NotifyValChanged(PAN_XMLRPC_COMMON_FindParamByName(pDict->key), NULL, &val);
	free(pDict->key);
	free(pDict->value);
	free(pDict);
ValueChanged_E:
	return xmlrpc_build_value(envP, "i", ret);
}

static void getParamType(const char* strParamName, PAN_DATATYPE_t* paramType)
{
	char* separator = "_";
	char* token;
	int i = 0;
	char strToParse[PAN_PARAM_STR_MAX_LEN];

	strncpy_s(strToParse, strParamName, sizeof(strToParse));
	token = (char*)strtok(strToParse, separator);
	while (token != NULL)
	{
		i++;
		if (i == 3)
		{
			switch(*token)
			{
				case 'S':
					*paramType = PAN_DATATYPE_string;
					break;
				case 'U':    
					*paramType = PAN_DATATYPE_uint32;
					break;
				case 'B':
					*paramType = PAN_DATATYPE_boolean;
					break;
				case 'I':
					*paramType = PAN_DATATYPE_int32;
					break;
				case 'D':
					*paramType = PAN_DATATYPE_dateTime;
					break;
				case 'H':
					*paramType = PAN_DATATYPE_hexbinary;
					break;
                                case 'E':
					*paramType = PAN_DATATYPE_panEnum;
					break;
				default:
					*paramType = PAN_DATATYPE_null;
					break;
			}
		}
                token = (char*)strtok(NULL, separator);
        }
}


xmlrpc_value * PAN_XMLRPC_COMMON_PanInit(xmlrpc_env * const envP,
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

    rv = PAN_Init(attr, numAttr);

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

xmlrpc_value * PAN_XMLRPC_COMMON_PanTerm(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);
    PAN_Term();
    printf("<XMLRPC server>: PanTerm() returned\n");
    return xmlrpc_build_value(envP, "i", 0U);
}

static xmlrpc_value * PAN_XMLRPC_RemoveLiveFiles(xmlrpc_env * const envP,
						 xmlrpc_value * const param_array,
						 void * const user_data ATTR_UNUSED)
{
	size_t ret = 0;
        int status = 0;
    static uint32_t instance=1U;
    char newpath[30];
    char * path;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);
    path = "../config/pan.set";
    sprintf(newpath, "%s_%d", path, instance);
	status = rename(path, newpath);
    path = "../config/pan.db";
    sprintf(newpath, "%s_%d", path, instance);
	status = rename(path, newpath);
    path = "/tmp/time_offset";
    sprintf(newpath, "%s_%d", path, instance);
	status = rename(path, newpath);
    instance++;
	return xmlrpc_build_value(envP, "i", ret);
}

static xmlrpc_value * PAN_XMLRPC_RemoveDMFile(xmlrpc_env * const envP,
						 xmlrpc_value * const param_array,
						 void * const user_data ATTR_UNUSED)
{
    size_t ret = 0;
    uint32_t instance=1U;
    char newpath[30];
    char * path;
    printf("<XMLRPC server>: executing %s\n", __FUNCTION__);
    path = "../config/pan_data_model.csv";
    sprintf(newpath, "%s_%d", path, instance);
    rename(path, newpath);
    return xmlrpc_build_value(envP, "i", ret);
}

static xmlrpc_value * PAN_XMLRPC_RestoreDMFile(xmlrpc_env * const envP,
						 xmlrpc_value * const param_array,
						 void * const user_data ATTR_UNUSED)
{
    size_t ret = 0;
    uint32_t instance=1U;
    char oldpath[30];
    char * path;
    printf("<XMLRPC server>: executing %s\n", __FUNCTION__);
    path = "../config/pan_data_model.csv";
    sprintf(oldpath, "%s_%d", path, instance);
    rename(oldpath, path);
    return xmlrpc_build_value(envP, "i", ret);
}

static xmlrpc_value * PAN_XMLRPC_GetAttributes(xmlrpc_env * const envP,
                                               xmlrpc_value * const param_array,
                                               void * const user_data ATTR_UNUSED)
{
    int st = -1;
    PANMW_ATTR_CODE_t idx;
    xmlrpc_value * rv = NULL;
    xmlrpc_value * item = NULL;
    const char *attrName;

    rv = xmlrpc_struct_new(envP);
    PAN_XMLRPC_CHK_ERR("xmlrpc_struct_new() failed");

    for(idx = PANMW_ATTR_CODE_NULL+1U ; idx < PANMW_ATTR_CODE_LAST ; idx++)
    {
        attrName = PAN_CONF_GetAttrName(idx);
        if(NULL != attrName)
        {
            item = xmlrpc_build_value(envP, "i", idx);
	    PAN_XMLRPC_CHK_ERR("xmlrpc_build_value() failed for %s:%u", attrName, idx);
	    
	    xmlrpc_struct_set_value(envP, rv, attrName, item);
	    PAN_XMLRPC_CHK_ERR("xmlrpc_struct_set_value() failed for %s:%u", attrName, idx);
            xmlrpc_DECREF(item);
            item = NULL;
        }
    }

    st = 0;

__E:

    if(item){
        xmlrpc_DECREF(item);
    }

    if(st && rv){
        xmlrpc_DECREF(rv);
        rv = NULL;
    }

    return rv;
}

xmlrpc_value * PAN_XMLRPC_UpdateConfig(xmlrpc_env * const envP,
				       xmlrpc_value * const param_array,
				       void * const user_data ATTR_UNUSED)
{
    const char * str = NULL;
    size_t size, ret = -1;
    int fd = -1;

    printf("<XMLRPC server>: executing PAN_XMLRPC_UpdateConfig()\n");
	
    if (fd = open(CONFIG_FILE, O_CREAT | O_TRUNC | O_RDWR ,0777), fd < 0) {
	PAN_XMLRPC_PRINTF("cannot open %s", CONFIG_FILE);
	goto __E;
    }

    size = xmlrpc_array_size(envP, param_array);
    if (size != 1) {
	PAN_XMLRPC_PRINTF("xmlrpc_array_size() failed");
	goto __E;
    }

    xmlrpc_decompose_value(envP, param_array, "(s)", &str);
    PAN_XMLRPC_CHK_ERR("xmlrpc_decompose_value");

    PAN_XMLRPC_PRINTF("config file is :");
    printf("%s", str);

    if (write(fd, (const void *)str, strlen(str)) < 0) {
	PAN_XMLRPC_PRINTF("cannot write to file %s", CONFIG_FILE);
	goto __E;
    }

    ret = 0;
	
__E:

    if (str) { free((void *)str); }
    if (fd > 0) { close(fd); }
    /* Return our result. */
    return xmlrpc_build_value(envP, "i", ret);
}



xmlrpc_value * PAN_XMLRPC_COMMON_Echo(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	const char * str;
        size_t size, ret = 0;

	size = xmlrpc_array_size(envP, param_array);
	if (size != 1) {
		printf("<XMLRPC server>: %s: array size is: %d, unexpected\n", __FUNCTION__,size);
		ret = -1;
		goto Echo_E;
	}

	xmlrpc_decompose_value(envP, param_array, "(s)", &str);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto Echo_E;
	}
	printf("%s\n", str);
	free((void *)str);
Echo_E:
	return xmlrpc_build_value(envP, "i", ret);
}

xmlrpc_value * PAN_XMLRPC_COMMON_Sleep(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
     xmlrpc_int32 t;
     size_t ret = 0;

    /* Parse our argument array. */
    xmlrpc_decompose_value(envP, param_array, "(i)", &t);
    if (envP->fault_occurred) {
	printf("<XMLRPC server>: %s: xmlrpc_decompose_value\n", __FUNCTION__);
	ret = -1;
    }
    return xmlrpc_build_value(envP, "i", ret);
}

int readAttrib(xmlrpc_env * const envP,
                      const xmlrpc_value *pKey,
                      const xmlrpc_value *pVal,
                      PANMW_ATTRIB_T *pNativeAttr)
{
    int rv = -1;
    char *codeStr = NULL;

    xmlrpc_decompose_value(envP, pKey, "s", &codeStr);
    if (envP->fault_occurred) {
        PAN_XMLRPC_PRINTF("xmlrpc_decompose_value() attribute code failed");
        goto __E;
    }
    pNativeAttr->attrCode = atoi(codeStr);

    pNativeAttr->value.dt = PAN_CONF_GetAttrType(pNativeAttr->attrCode);

    switch(pNativeAttr->value.dt)
    {
    case PAN_DATATYPE_string:
        xmlrpc_decompose_value(envP, pVal, "s", &(pNativeAttr->value.ds.string.buf));
        if (envP->fault_occurred) {
            PAN_XMLRPC_PRINTF("xmlrpc_decompose_value() for value failed attr=%s", PAN_CONF_GetAttrName(pNativeAttr->attrCode));
            goto __E;
        }
        break;
    case PAN_DATATYPE_uint32:
        xmlrpc_decompose_value(envP, pVal, "i", &(pNativeAttr->value.ds.uint32));
        if (envP->fault_occurred) {
            PAN_XMLRPC_PRINTF("xmlrpc_decompose_value() for value failed attr=%s", PAN_CONF_GetAttrName(pNativeAttr->attrCode));
            goto __E;
        }
        break;
    default:
        PAN_XMLRPC_PRINTF("unexpected type=%u for attr=%u", pNativeAttr->value.dt, pNativeAttr->attrCode);
        goto __E;
    }

    rv = 0;

__E:

    if(codeStr){
	free(codeStr);
    }

    return rv;
}



xmlrpc_value * PAN_XMLRPC_COMMON_ConnectionRequest(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
        const char * str;
        size_t size, ret = 0;
	
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	size = xmlrpc_array_size(envP, param_array);
	if (size != 1) {
		printf("<XMLRPC server>: %s: array size is: %d, unexpected\n", __FUNCTION__,size);
		ret = -1;
		goto ConnectionRequest_E;
	}

	xmlrpc_decompose_value(envP, param_array, "(s)", &str);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto ConnectionRequest_E;
	}

        if (!strcmp("RNC",str))
        {
            if ( NULL != l_rnc_register_listener )
            {
                l_rnc_register_listener( TMS_MSG_TARGET_ID_PANORAMA_AGENT, 1,  E_RNC_MSG_EVENT_TYPE_NEW_MSG, NULL, 0 ); 
            }
        }
        else
        {
            PANMW_M2P_NotifyRemoteServerConnectionRequested(str);
        }
	free((void *)str);

ConnectionRequest_E:
       return xmlrpc_build_value(envP, "i", ret);
}

extern void SYSTEMTIME_DB_CB(SYSTEMTIME_TIMEDATE systemtime, uint32_t user_tag);
static xmlrpc_value * PAN_XMLRPC_SetTime(xmlrpc_env * const envP,
                                         xmlrpc_value * const param_array,
                                         void * const user_data ATTR_UNUSED)
{
    size_t ret = 0;
    SYSTEMTIME_CLOCK_CALENDAR utc_time;
    memset(&utc_time, 0, sizeof(utc_time));
    
    printf("<XMLRPC server>: executing PAN_XMLRPC_SetTime()\n");
    
    utc_time.year = 2011;
    utc_time.month = 3;
    utc_time.day = 17;
    utc_time.minute = 22;
    utc_time.second = 34;
    utc_time.day_of_week = 3;
    
    ret = (size_t)SYSTEMTIME_SetTime(&utc_time, 0);
    return xmlrpc_build_value(envP, "i", ret);
}

#define MAX_URI_SIZE 512U
static char lastURI[MAX_URI_SIZE] = {0};
static uint32_t lastUID = 0U;

static PAN_STAT PAN_DownloadHandler1(PAN_FT_DATA_t *downloadData, uint32_t user_tag)
{
	snprintf(lastURI,MAX_URI_SIZE,"%s", downloadData->uri);
	lastURI[MAX_URI_SIZE-1]='0';
	lastUID = downloadData->ftHandle;
	return user_tag;
}
static PAN_STAT PAN_UploadHandler1(PAN_FT_DATA_t *uploadData, uint32_t user_tag)
{
	snprintf(lastURI,MAX_URI_SIZE,"%s", uploadData->uri);
	lastURI[MAX_URI_SIZE-1]='0';
	lastUID = uploadData->ftHandle;
	return user_tag;
}

xmlrpc_value * PAN_XMLRPC_COMMON_RegisterUploader(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	PAN_STAT panStat;
	uint32_t typeReg, returnStatus;
	size_t ret = 0;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	xmlrpc_decompose_value(envP, param_array, "(ii)", &typeReg, &returnStatus);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto FT_E;
	}
	panStat = PAN_RegisterUploadHandler(PAN_UploadHandler1, typeReg, returnStatus /* as user_tag */);
	if (!IS_OK(panStat))
	{
		ret = -1;
		goto FT_E;
	}
FT_E:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
    return xmlrpc_build_value(envP, "i", ret);
}

xmlrpc_value * PAN_XMLRPC_COMMON_RegisterDownloader(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	PAN_STAT panStat;
	uint32_t typeReg, returnStatus;
	size_t ret = 0;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	xmlrpc_decompose_value(envP, param_array, "(ii)", &typeReg, &returnStatus);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto FT_E;
	}
	panStat = PAN_RegisterDownloadHandler(PAN_DownloadHandler1, typeReg, returnStatus /* as user_tag */);
	if (!IS_OK(panStat))
	{
		ret = -1;
		goto FT_E;
	}
FT_E:
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
    return xmlrpc_build_value(envP, "i", ret);
}

xmlrpc_value * PAN_XMLRPC_COMMON_GetLastTransferURI(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	char rv[MAX_URI_SIZE];
	uint32_t uid = lastUID;
	snprintf(rv,MAX_URI_SIZE,"%s",lastURI);
	lastURI[0]='\0'; /* forget the lastURI */
	lastUID = 0U; /* forget the lastUID */
    return xmlrpc_build_value(envP, "(is)", uid, rv);
}

xmlrpc_value * PAN_XMLRPC_COMMON_NotifyTransferStatus(xmlrpc_env * const envP,
		xmlrpc_value * const param_array,
		void * const user_data ATTR_UNUSED)
{
	PAN_STAT panStat;
	uint32_t ftHandle, transferStatus;
	size_t ret = 0;
	const char* errMsg;
	const char* tmpErrMsg;
	printf("<XMLRPC server>: executing %s\n", __FUNCTION__);

	xmlrpc_decompose_value(envP, param_array, "(iiis)", &ftHandle, &transferStatus, &panStat, &errMsg);
	if (envP->fault_occurred) {
		printf("<XMLRPC server>: %s: xmlrpc_read_string failed\n", __FUNCTION__);
		ret = -1;
		goto FT_E;
	}
	if (strcmp(errMsg,"NULL")==0)
	{
		tmpErrMsg = NULL;
	}
	else
	{
		tmpErrMsg = errMsg;
	}
	PAN_NotifyTransferStatus(ftHandle, transferStatus, panStat, tmpErrMsg);
	if (!IS_OK(panStat))
	{
		ret = -1;
		goto FT_E;
	}
FT_E:
    free((void *)errMsg); 
	/* Return our result. */
	printf("<XMLRPC server>: %s returning status 0x%x\n", __FUNCTION__, ret);
    return xmlrpc_build_value(envP, "i", ret);
}


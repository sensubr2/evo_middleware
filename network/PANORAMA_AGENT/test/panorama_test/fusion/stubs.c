#include <semaphore.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <pthread.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/select.h>
#include <fcntl.h>
#include <errno.h>

#include "pan_common.h"
#include "fusion.h"
#include "test_utils.h"
#include "stub_defs.h"
#include "panmw.h"
#include "panorama_mwf_common.h"
#include "systemstring.h"
#include "sysinit_api.h"
#include "systemutil_thread.h"

#include "primitive_types_spec.c"
#include "fusion_types_spec.c"
#include "rnc_cfg.h"
#include "pcat_view.h"
#include "cmdc_hep_api.h"
#include "ncm_wifi.h"
#define PRINT_FUNC printf("stubs:%s\n", __FUNCTION__);
#define EMPTY_SYSTEM_STATUS(__s) { PRINT_FUNC return (__s);}
#define LOG(fmt, ...)   printf("<FUSION_STUBS>:<%s>:<%d> ",__FUNCTION__,__LINE__); printf(fmt, ##__VA_ARGS__); printf("\n")

#ifdef DEBUG_TEST_STUBS
#define DEBUG_LOG(fmt, ...)   printf("<FUSION_STUBS>:<%s>:<%d> ",__FUNCTION__,__LINE__); printf(fmt, ##__VA_ARGS__); printf("\n")
#else
#define DEBUG_LOG(fmt, ...)
#endif 

#define DEFAULT_VAL_STRING		   "COUCOU"
#define DEFAULT_VAL_INT			  (2U)
#define DEFAULT_VAL_HEX_STRING	   "0xCAFE"
#define DEFAULT_NUM_INSTANCES		(2U)

#define LIVE_STUBS_CONFIG		  "fusion_stubs.cfg"
#include "pan_conf.h"
#undef __USE_MISC
#include "ncm.h"
#include "ncm_dhcp_alg.h"
#include "ncm_session.h"
#include "ncm_portmapping.h"
#include "stubs.h"

/*=============================================================PRIVATE ATTRIBUTES================================================================*/

static sem_t				semSysinit;
static int				  run_level_request_ok;
static bool				 bDone = false;
static int				  f_FD;

/* Generated configuration file should look like this:

[FUNCTIONS]
N_FUNCTIONS=n ; the number of stubs 
NAME1="PDM_FS_GetPrimaryDevice" ; a stub name 
  |
  |
  |
NAMEN="<A_stub_name>

[<A_stub_name>_OUT] ; section that specifies the output parameter for the function 'PDM_FS_GetPrimaryDevice' 
N_OUT=n ; number of out paramaters 

NAME1="<a_variable_name>"
TYPE1="time_t" ; Really necessary? 
OBJECT_TYPE1="struct" ; Really necessary? 
SIZE1=2 ; the dimension 
N_FIELDS1=2 ; number of field in time_t 
VALUE1 = "tv_sec:1.2,tv_nsec = 1; tv_sec:3,tv_nsec:2" 

NAME2="aInteger"
TYPE2="int"
OBJECT_TYPE2="primitive"
SIZE2=1
VALUE2=5 

NAME3="anArray"
TYPE3="char *"
OBJECT_TYPE3="primitive"
SIZE3=2
VALUE3="toto;titi"

[<A_stub_name_R]
TYPE="<type>"
VALUE="value"
*/

/* hash table that contains value for each stub */
static LIST_HEAD(noname,struct StubSpec_t) f_stubHash[HASH_STUBS_SIZE];
static struct ShutdownTracker_Tag{
	int counter;
	const char *last;
} ShutdownTracker = {0,""};
/*=============================================================FORWARD FUNCTIONS DEFINITIONS================================================================*/

int  FUSION_STUBS_SYSINIT_Wait(void);
int  FUSION_STUBS_PopulateStubHash(void);
void FUSION_STUBS_Cleanup(void);
int  FUSION_STUBS_SetStubOutParam(char *symbol, char *type, char *param_name, char **value, int dimension, bool isStruct);
int  FUSION_STUBS_SetStubReturnVal(char *symbol, char *type, char *value);

static void *serviceThread(void *data); 
static int  populateConfChunk(SYSTEMCONFIG_HANDLE h, char *section,ConfigChunk_t *pChunk, int param_num, bool doValue);
static int	populateOneParamInStubSpec(ConfigChunk_t conf, StubSpec_t *pSt, char **parsed_values, int param_number, bool in);
static void splitFieldPair(char *field_pair, char **field_type, char **value, char **save_ptr);
static void getTypeProperties(char *obj_type, char *field_type, int *pFieldSize, int *pStructSize, char **fmt, int *pOffset);
static int  getStubReturnVal(char *symbol, void **pReturn);
int  getStubInParam(char *symbol, char *param_name, void **pParams, int *pDimension, int *pUnitSize, char **fmt);
static int  getStubOutParam(char *symbol, char *param_name, void **pParams, int *pDimension, int *pUnitSize, char **fmt);
static int  getStubSpecNode(char *symbol, int symbol_len, StubSpec_t **ppNode);
static int  setStubOutParam(char *symbol, char *type, char *param_name, char **value, int dimension, bool isStruct);
static int setStubReturnVal(char *symbol, char *type, char *value);

/*====================================================================STUBS MEMORY=====================================================================*/
uint32_t gfx_events_counter = 0U;
uint32_t gfx_event_keycode = 0xE300U;

/*====================================================================PRIVATE FUNCTIONS=====================================================================*/

/* Get a chunk of the config file:
   NAME1="<a_variable_name>"
   TYPE1="time_t" 
   OBJECT_TYPE1="struct" 
   SIZE1=1 
   N_FIELDS=2 
   VALUE1 = "tv_sec:1.2,tv_nsec = 1; tv_sec:3,tv_nsec:2" 
*/
static int  populateConfChunk(SYSTEMCONFIG_HANDLE h, char *section, ConfigChunk_t *pChunk, int param_num, bool doValue)
{
	int ret = 0;
	uint32_t size = ITEM_SIZE;
	char buf[ITEM_SIZE];

	DEBUG_LOG("Chunk %d:", param_num);

	memset(pChunk, 0, sizeof(ConfigChunk_t));

	snprintf(buf, ITEM_SIZE, "NAME%d", param_num);
	if (SYSTEMCONFIG_GetStringValue(h, section,	buf, &size, pChunk->name) != SYSTEMCONFIG_STATUS_OK) {
		DEBUG_LOG("SYSTEMCONFIG_GetStringValue failed"); 
		ret = -1;
		goto populateConfChunk_E;
	}
	DEBUG_LOG("NAME : %s", pChunk->name);

	snprintf(buf, ITEM_SIZE, "TYPE%d", param_num);
	size = ITEM_SIZE;
	if (SYSTEMCONFIG_GetStringValue(h, section,	buf, &size, pChunk->type) != SYSTEMCONFIG_STATUS_OK) {
		DEBUG_LOG("SYSTEMCONFIG_GetStringValue failed"); 
		ret = -1;
		goto populateConfChunk_E;
	}
	DEBUG_LOG("TYPE : %s", pChunk->type);

	snprintf(buf, ITEM_SIZE, "OBJECT_TYPE%d", param_num);
	size = ITEM_SIZE;
	if (SYSTEMCONFIG_GetStringValue(h, section,	buf, &size, pChunk->obj_type) != SYSTEMCONFIG_STATUS_OK) {
		DEBUG_LOG("SYSTEMCONFIG_GetStringValue failed"); 
		ret = -1;
		goto populateConfChunk_E;
	}
	DEBUG_LOG("OBJECT_TYPE: %s", pChunk->obj_type);
	
	snprintf(buf, ITEM_SIZE, "SIZE%d", param_num);
	if (SYSTEMCONFIG_GetIntegerValue(h, section, buf, (uint32_t *)(&pChunk->dimension)) != SYSTEMCONFIG_STATUS_OK) {
		DEBUG_LOG("SYSTEMCONFIG_GetIntegerValue failed"); 
		ret = -1;
		goto populateConfChunk_E;
	}
	DEBUG_LOG("SIZE : %d", pChunk->dimension);

	if (!strcmp(pChunk->obj_type, "struct")) {
		snprintf(buf, ITEM_SIZE, "N_FIELDS%d", param_num);
		if (SYSTEMCONFIG_GetIntegerValue(h, section, buf,(uint32_t *)(&pChunk->n_fields)) != SYSTEMCONFIG_STATUS_OK) {
			DEBUG_LOG("SYSTEMCONFIG_GetIntegerValue failed"); 
			ret = -1;
			goto populateConfChunk_E;
		}
		DEBUG_LOG("N_FIELDS : %d", pChunk->n_fields);
	}

	if (doValue)
	{
		snprintf(buf, ITEM_SIZE, "VALUE%d", param_num);
		size = VAL_SIZE;
		if (SYSTEMCONFIG_GetStringValue(h, section,	buf, &size, pChunk->value) != SYSTEMCONFIG_STATUS_OK) {
			DEBUG_LOG("SYSTEMCONFIG_GetStringValue failed"); 
			ret = -1;
		}
		DEBUG_LOG("VALUE: %s", pChunk->value);
	}

populateConfChunk_E:
	return ret;
}

static void splitFieldPair(char *field_pair, char **field_type, char **value, char **save_ptr)
{
	char *u;

	u = strdup(field_pair);
	*save_ptr = u;
	*field_type = strtok(u, ":");
	assert(*field_type);
	*value = strtok(NULL, ":");
	assert(*value);
}


static void getTypeProperties(char *obj_type, 
							 char *field_type,
							 int *pFieldSize,
							 int *pStructSize,
							 char **fmt,
							 int *pOffset)
{

	*pStructSize = -1;
	char *f ;

	/* primitive */
	do {
		*pOffset = 0;
		//*pFieldSize = 0;

		if (!strcmp("STRING", obj_type)) {
			*pStructSize = /*sizeof(STRING)*/256;
			GET_FIELD_FMT_CODE(STRING,f, NULL);
			break;
		}
		if (!strcmp("SYSTEM_STATUS", obj_type)) {
			*pStructSize = sizeof(SYSTEM_STATUS);
			GET_FIELD_FMT_CODE(SYSTEM_STATUS, f, NULL);
			break;
		}
		if (!strcmp("int", obj_type)) {
			*pStructSize = sizeof(int);
			GET_FIELD_FMT_CODE(int, f, NULL);
			break;
		}
		if (!strcmp("uint8_t", obj_type)) {
			*pStructSize = sizeof(uint8_t);
			GET_FIELD_FMT_CODE(uint8_t, f, NULL);
			break;
		}
		if (!strcmp("uint32_t", obj_type)) {
			*pStructSize = sizeof(uint32_t);
			GET_FIELD_FMT_CODE(uint32_t, f, NULL);
			break;
		}
		if (!strcmp("xint64_t", obj_type)) {
			*pStructSize = sizeof(xint64_t);
			GET_FIELD_FMT_CODE(xint64_t, f, NULL);
			break;
		}
		if (!strcmp("bool", obj_type)) {
			*pStructSize = sizeof(bool);
			GET_FIELD_FMT_CODE(bool, f, NULL);
			break;
		}
		if (!strcmp("SYSTEMCOMMON_DEVICE_HANDLE", obj_type)) {
			*pStructSize = sizeof(SYSTEMCOMMON_DEVICE_HANDLE);
			GET_FIELD_FMT_CODE(SYSTEMCOMMON_DEVICE_HANDLE, f, NULL);
			break;
		}
		if (!strcmp("PCAT_VIEW_CLIENT_ID", obj_type)) {
			*pStructSize = sizeof(PCAT_VIEW_CLIENT_ID);
			GET_FIELD_FMT_CODE(PCAT_VIEW_CLIENT_ID, f, NULL);
			break;
		}
		if (!strcmp("PDM_DEVICES_DeviceType", obj_type)) {
			*pStructSize = sizeof(PDM_DEVICES_DeviceType);
			GET_FIELD_FMT_CODE(PDM_DEVICES_DeviceType, f, NULL);
			break;
		}
		if (!strcmp("PDM_FP_STATE", obj_type)) {
			*pStructSize = sizeof(PDM_FP_STATE);
			GET_FIELD_FMT_CODE(PDM_FP_STATE, f, NULL);
			break;
		}
		if (!strcmp("PDM_FP_HANDLE", obj_type)) {
			*pStructSize = sizeof(PDM_FP_HANDLE);
			GET_FIELD_FMT_CODE(PDM_FP_HANDLE, f, NULL);
			break;
		}
		if (!strcmp("SYSTEMSTRING_Handle", obj_type)) {
			*pStructSize = sizeof(SYSTEMSTRING_Handle);
			GET_FIELD_FMT_CODE(SYSTEMSTRING_Handle, f, NULL);
			break;
		}
		if (!strcmp("_Bool", obj_type)) {
			*pStructSize = sizeof(_Bool);
			GET_FIELD_FMT_CODE(_Bool, f, NULL);
			break;
		}
		if (!strcmp("PCAT_VIEW_VALUE_LIST", obj_type)) {
			*pStructSize = sizeof(PCAT_VIEW_VALUE_LIST);
			GET_FIELD_FMT_CODE(PCAT_VIEW_VALUE_LIST, f, NULL);
			break;
		}
		if (!strcmp("PCAT_VIEW_SPEC_HANDLE", obj_type)) {
			*pStructSize = sizeof(PCAT_VIEW_SPEC_HANDLE);
			GET_FIELD_FMT_CODE(PCAT_VIEW_SPEC_HANDLE, f, NULL);
			break;
		}

		if (!strcmp("SYSTEMTIME_TIMEDATE", obj_type)) {
			*pStructSize = sizeof(SYSTEMTIME_TIMEDATE);
			GET_FIELD_FMT_CODE(SYSTEMTIME_TIMEDATE, f, NULL);
			break;
		}
		if (!strcmp("PREFS_API_SessionHandle", obj_type)) {
			*pStructSize = sizeof(PREFS_API_SessionHandle);
			GET_FIELD_FMT_CODE(PREFS_API_SessionHandle, f, NULL);
			break;
		}
		if (!strcmp("SYSTEMLANG_ISO639", obj_type)) {
			*pStructSize = sizeof(SYSTEMLANG_ISO639);
			GET_FIELD_FMT_CODE(SYSTEMLANG_ISO639, f, NULL);
			break;
		}
		if (!strcmp("PREFS_API_LangHandle", obj_type)) {
			*pStructSize = sizeof(PREFS_API_LangHandle);
			GET_FIELD_FMT_CODE(PREFS_API_LangHandle, f, NULL);
			break;
		}
		if (!strcmp("PREFS_API_TerminalHandle", obj_type)) {
			*pStructSize = sizeof(PREFS_API_TerminalHandle);
			GET_FIELD_FMT_CODE(PREFS_API_TerminalHandle, f, NULL);
			break;
		}
		if (!strcmp("PREFS_API_UIHandle", obj_type)) {
			GET_FIELD_FMT_CODE(PREFS_API_UIHandle, f, NULL);
			*pStructSize = sizeof(PREFS_API_UIHandle);
			break;
		}
		if (!strcmp("PREFS_API_ListenerHandle", obj_type)) {
			*pStructSize = sizeof(PREFS_API_ListenerHandle);
			GET_FIELD_FMT_CODE(PREFS_API_ListenerHandle, f, NULL);
			break;
		}
		if (!strcmp("PREFS_API_AccountHandle", obj_type)) {
			*pStructSize = sizeof(PREFS_API_AccountHandle);
			GET_FIELD_FMT_CODE(PREFS_API_AccountHandle, f, NULL);
			break;
		}
		if (!strcmp("PREFS_API_CAHandle", obj_type)) {
			*pStructSize = sizeof(PREFS_API_CAHandle);
			GET_FIELD_FMT_CODE(PREFS_API_CAHandle, f, NULL);
			break;
		}
		if (!strcmp("PREFS_API_RecordHandle", obj_type)) {
			*pStructSize = sizeof(PREFS_API_RecordHandle);
			GET_FIELD_FMT_CODE(PREFS_API_RecordHandle, f, NULL);
			break;
		}
		if (!strcmp("PREFS_API_TERMINAL_PictureFormat", obj_type)) {
			*pStructSize = sizeof(PREFS_API_TERMINAL_PictureFormat);
			GET_FIELD_FMT_CODE(PREFS_API_TERMINAL_PictureFormat, f, NULL);
			break;
		}
		if (!strcmp("PREFS_API_TERMINAL_VideoResolution", obj_type)) {
			*pStructSize = sizeof(PREFS_API_TERMINAL_VideoResolution);
			GET_FIELD_FMT_CODE(PREFS_API_TERMINAL_VideoResolution, f, NULL);
			break;
		}
		if (!strcmp("SPM_API_Network_ConnectionStatus", obj_type)) {
			*pStructSize = sizeof(SPM_API_Network_ConnectionStatus);
			GET_FIELD_FMT_CODE(SPM_API_Network_ConnectionStatus, f, NULL);
			break;
		}
		if (!strcmp("SPM_API_FrontEnd_StatusHandle", obj_type)) {
			*pStructSize = sizeof(SPM_API_FrontEnd_StatusHandle);
			GET_FIELD_FMT_CODE(SPM_API_FrontEnd_StatusHandle, f, NULL);
			break;
		}
		if (!strcmp("SPM_API_Network_MacAddress", obj_type)) {
			/* array of uint_8 typedefed, do this actually a primitive obj_type */
			*pStructSize = sizeof(SPM_API_Network_MacAddress);
			GET_FIELD_FMT_CODE(SPM_API_Network_MacAddress, f, NULL);
			break;
		}
		if (!strcmp("SPM_API_SYSTEM_PVR_STATE", obj_type)) {
			*pStructSize = sizeof(SPM_API_SYSTEM_PVR_STATE);
			GET_FIELD_FMT_CODE(SPM_API_SYSTEM_PVR_STATE, f, NULL);
			break;
		}
		if (!strcmp("RMF_QUOTA_ListenerRequestHandle", obj_type)) {
			*pStructSize = sizeof(RMF_QUOTA_ListenerRequestHandle);
			GET_FIELD_FMT_CODE(RMF_QUOTA_ListenerRequestHandle, f, NULL);
			break;
		}
		if (!strcmp("SPM_API_Network_MacAddress", obj_type)) {
			*pStructSize = sizeof(SPM_API_Network_MacAddress);
			GET_FIELD_FMT_CODE(SPM_API_Network_MacAddress, f, NULL);
			break;
		}
		if (!strcmp("SPM_Network_InterfaceType", obj_type)) {
			*pStructSize = sizeof(SPM_Network_InterfaceType);
			GET_FIELD_FMT_CODE(SPM_Network_InterfaceType, f, NULL);
			break;
		}
		if (!strcmp("NCM_SESSION_Handle_t", obj_type)) {
			*pStructSize = sizeof(NCM_SESSION_Handle_t);
			GET_FIELD_FMT_CODE(NCM_SESSION_Handle_t, f, NULL);
			break;
		}
		if (!strcmp("NCM_Wifi_PowerState_t", obj_type)) {
			*pStructSize = sizeof(NCM_SESSION_Handle_t);
			GET_FIELD_FMT_CODE(NCM_SESSION_Handle_t, f, NULL);
			break;
		}		
    	if (!strcmp("NCM_IF_Name_t", obj_type)) {
			*pStructSize = sizeof(NCM_IF_Name_t);
			GET_FIELD_FMT_CODE(NCM_IF_Name_t, f, NULL);
			break;
		}

		if (!strcmp("PREFS_API_TERMINAL_PropId", obj_type)) {
			*pStructSize = sizeof(PREFS_API_TERMINAL_PropId);
			GET_FIELD_FMT_CODE(PREFS_API_TERMINAL_PropId, f, NULL);
			break;
		}
		if (!strcmp("PREFS_API_UI_PropId", obj_type)) {
			*pStructSize = sizeof(PREFS_API_UI_PropId);
			GET_FIELD_FMT_CODE(PREFS_API_UI_PropId, f, NULL);
			break;
		}
		if (!strcmp("SIM_SI_CLIENT_SESSION_HANDLE", obj_type)) {
			*pStructSize = sizeof(SIM_SI_CLIENT_SESSION_HANDLE);
			GET_FIELD_FMT_CODE(SIM_SI_CLIENT_SESSION_HANDLE, f, NULL);
			break;
		}
		if (!strcmp("SIM_SI_DBASE_HANDLE", obj_type)) {
			*pStructSize = sizeof(SIM_SI_DBASE_HANDLE);
			GET_FIELD_FMT_CODE(SIM_SI_DBASE_HANDLE, f, NULL);
			break;
		}
		if (!strcmp("SIM_SI_REQUEST_HANDLE", obj_type)) {
			*pStructSize = sizeof(SIM_SI_REQUEST_HANDLE);
			GET_FIELD_FMT_CODE(SIM_SI_REQUEST_HANDLE, f, NULL);
			break;
		}
		if (!strcmp("SPM_API_SSU_InfoHandle", obj_type)) {
			*pStructSize = sizeof(SPM_API_SSU_InfoHandle);
			GET_FIELD_FMT_CODE(SPM_API_SSU_InfoHandle, f, NULL);
			break;
		}
		
		/* struct */

		if (!strcmp("PDM_DEVICES_USBInfo", obj_type)) {
			*pStructSize = sizeof(PDM_DEVICES_USBInfo);
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("vendorId", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_USBInfo, vendorId);
				GET_FIELD_FMT_CODE(PDM_DEVICES_USBInfo, f, "vendorId");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_USBInfo,vendorId);
				break;
			}
			if (!strcmp("productId", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_USBInfo, productId);
				GET_FIELD_FMT_CODE(PDM_DEVICES_USBInfo, f, "productId");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_USBInfo,productId);
				break;
			}
			if (!strcmp("usbClass", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_USBInfo, usbClass);
				GET_FIELD_FMT_CODE(PDM_DEVICES_USBInfo, f, "usbClass");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_USBInfo,usbClass);
				break;
			}
			if (!strcmp("subClass", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_USBInfo, subClass);
				GET_FIELD_FMT_CODE(PDM_DEVICES_USBInfo, f, "subClass");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_USBInfo,subClass);
				break;
			}
			if (!strcmp("protocol", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_USBInfo, protocol);
				GET_FIELD_FMT_CODE(PDM_DEVICES_USBInfo, f, "protocol");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_USBInfo,protocol);
				break;
			}
			if (!strcmp("uManufacturer", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_USBInfo, uManufacturer);
				GET_FIELD_FMT_CODE(PDM_DEVICES_USBInfo, f, "uManufacturer");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_USBInfo,uManufacturer);
				break;
			}
			if (!strcmp("serialNumber", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_USBInfo, serialNumber);
				GET_FIELD_FMT_CODE(PDM_DEVICES_USBInfo, f, "serialNumber");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_USBInfo,serialNumber);
				break;
			}
			if (!strcmp("uProduct", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_USBInfo, uProduct);
				GET_FIELD_FMT_CODE(PDM_DEVICES_USBInfo, f, "uProduct");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_USBInfo,uProduct);
				break;
			}
			assert(0==1);
		}

		if (!strcmp("PDM_DEVICES_DeviceInfo", obj_type)) {
			*pStructSize = sizeof(PDM_DEVICES_DeviceInfo);
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("deviceHandle", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_DeviceInfo, deviceHandle);
				GET_FIELD_FMT_CODE(PDM_DEVICES_DeviceInfo, f, "deviceHandle");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_DeviceInfo,deviceHandle);
				break;
			}
			if (!strcmp("deviceType", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_DeviceInfo, deviceType);
				GET_FIELD_FMT_CODE(PDM_DEVICES_DeviceInfo, f, "deviceType");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_DeviceInfo,deviceType);
				break;
			}
			if (!strcmp("deviceName", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_DeviceInfo, deviceName);
				GET_FIELD_FMT_CODE(PDM_DEVICES_DeviceInfo, f, "deviceName");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_DeviceInfo,deviceName);
				break;
			}
			if (!strcmp("isSupported", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_DeviceInfo, isSupported);
				GET_FIELD_FMT_CODE(PDM_DEVICES_DeviceInfo, f, "isSupported");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_DeviceInfo,isSupported);
				break;
			}
			if (!strcmp("isConnected", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_DeviceInfo, isConnected);
				GET_FIELD_FMT_CODE(PDM_DEVICES_DeviceInfo, f, "isConnected");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_DeviceInfo,isConnected);
				break;
			}
			if (!strcmp("lastEvent", field_type)) {
				*pFieldSize = sizeofield(PDM_DEVICES_DeviceInfo, lastEvent);
				GET_FIELD_FMT_CODE(PDM_DEVICES_DeviceInfo, f, "lastEvent");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_DEVICES_DeviceInfo,lastEvent);
				break;
			}
			assert(0==1);
		}



		if (!strcmp("PREFS_API_TERMINAL_EDID_INFO", obj_type)) {
			*pStructSize = sizeof(PREFS_API_TERMINAL_EDID_INFO);
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("model_name", field_type)) {
				*pFieldSize = sizeofield(PREFS_API_TERMINAL_EDID_INFO, model_name);
				GET_FIELD_FMT_CODE(PREFS_API_TERMINAL_EDID_INFO, f, "model_name");
				*pOffset = PAN_TEST_UTILS_OFFSET(PREFS_API_TERMINAL_EDID_INFO, model_name);
				break;
			}
			if (!strcmp("id_manufacturer_id", field_type)) {
				*pFieldSize = sizeofield(PREFS_API_TERMINAL_EDID_INFO, id_manufacturer_id);
				GET_FIELD_FMT_CODE(PREFS_API_TERMINAL_EDID_INFO, f, "id_manufacturer_id");
				*pOffset = PAN_TEST_UTILS_OFFSET(PREFS_API_TERMINAL_EDID_INFO,id_manufacturer_id);
				break;
			}
			if (!strcmp("id_product_code", field_type)) {
				*pFieldSize = sizeofield(PREFS_API_TERMINAL_EDID_INFO, id_product_code);
				GET_FIELD_FMT_CODE(PREFS_API_TERMINAL_EDID_INFO, f, "id_product_code");
				*pOffset = PAN_TEST_UTILS_OFFSET(PREFS_API_TERMINAL_EDID_INFO,id_product_code);
				break;
			}
			if (!strcmp("id_serial_number", field_type)) {
				*pFieldSize = sizeofield(PREFS_API_TERMINAL_EDID_INFO, id_serial_number);
				GET_FIELD_FMT_CODE(PREFS_API_TERMINAL_EDID_INFO, f, "id_serial_number");
				*pOffset = PAN_TEST_UTILS_OFFSET(PREFS_API_TERMINAL_EDID_INFO,id_serial_number);
				break;
			}
			if (!strcmp("week_of_manufacture", field_type)) {
				*pFieldSize = sizeofield(PREFS_API_TERMINAL_EDID_INFO, week_of_manufacture);
				GET_FIELD_FMT_CODE(PREFS_API_TERMINAL_EDID_INFO, f, "week_of_manufacture");
				*pOffset = PAN_TEST_UTILS_OFFSET(PREFS_API_TERMINAL_EDID_INFO,week_of_manufacture);
				break;
			}
			if (!strcmp("preferred_video_mode", field_type)) {
				*pFieldSize = sizeofield(PREFS_API_TERMINAL_EDID_INFO, preferred_video_mode);
				GET_FIELD_FMT_CODE(PREFS_API_TERMINAL_EDID_INFO, f, "preferred_video_mode");
				*pOffset = PAN_TEST_UTILS_OFFSET(PREFS_API_TERMINAL_EDID_INFO,preferred_video_mode);
				break;
			}
			if (!strcmp("year_of_manufacture", field_type)) {
				*pFieldSize = sizeofield(PREFS_API_TERMINAL_EDID_INFO, preferred_video_mode);
				GET_FIELD_FMT_CODE(PREFS_API_TERMINAL_EDID_INFO, f, "year_of_manufacture");
				*pOffset = PAN_TEST_UTILS_OFFSET(PREFS_API_TERMINAL_EDID_INFO,year_of_manufacture);
				break;
			}
		}

		if (!strcmp("SPM_API_Network_ConnectionStatistics", obj_type)) {
			*pStructSize = sizeof(SPM_API_Network_ConnectionStatistics);
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("connection_uptime", field_type)) {
				*pFieldSize = sizeofield(SPM_API_Network_ConnectionStatistics, connection_uptime);
				GET_FIELD_FMT_CODE(SPM_API_Network_ConnectionStatistics, f, "connection_uptime");
				*pOffset = PAN_TEST_UTILS_OFFSET(SPM_API_Network_ConnectionStatistics,connection_uptime);
				break;
			}
			if (!strcmp("totalBytesSent", field_type)) {
				*pFieldSize = sizeofield(SPM_API_Network_ConnectionStatistics, totalBytesSent);
				GET_FIELD_FMT_CODE(SPM_API_Network_ConnectionStatistics, f, "totalBytesSent");
				*pOffset = PAN_TEST_UTILS_OFFSET(SPM_API_Network_ConnectionStatistics,totalBytesSent);
				break;
			}
			if (!strcmp("totalBytesReceived", field_type)) {
				*pFieldSize = sizeofield(SPM_API_Network_ConnectionStatistics, totalBytesReceived);
				GET_FIELD_FMT_CODE(SPM_API_Network_ConnectionStatistics, f, "totalBytesReceived");
				*pOffset = PAN_TEST_UTILS_OFFSET(SPM_API_Network_ConnectionStatistics,totalBytesReceived);
				break;
			}
			if (!strcmp("totalPacketsSent", field_type)) {
				*pFieldSize = sizeofield(SPM_API_Network_ConnectionStatistics, totalPacketsSent);
				GET_FIELD_FMT_CODE(SPM_API_Network_ConnectionStatistics, f, "totalPacketsSent");
				*pOffset = PAN_TEST_UTILS_OFFSET(SPM_API_Network_ConnectionStatistics,totalPacketsSent);
				break;
			}
			if (!strcmp("totalPacketsReceived", field_type)) {
				*pFieldSize = sizeofield(SPM_API_Network_ConnectionStatistics, totalPacketsReceived);
				GET_FIELD_FMT_CODE(SPM_API_Network_ConnectionStatistics, f, "totalPacketsReceived");
				*pOffset = PAN_TEST_UTILS_OFFSET(SPM_API_Network_ConnectionStatistics,totalPacketsReceived);
				break;
			}
			printf("%s\n", field_type);
			assert(0==1);
		}

		if (!strcmp("SPM_API_Network_MainConnConf", obj_type)) {
			*pStructSize = sizeof(SPM_API_Network_MainConnConf);
			if (!pFieldSize) {
				break;
			}

/*			if (!strcmp("dhcp_on", field_type)) {*/
			if (!strcmp("dhcp_on", field_type)) {
				*pFieldSize = sizeofield(SPM_API_Network_MainConnConf, dhcp_on);
				GET_FIELD_FMT_CODE(SPM_API_Network_MainConnConf, f, "dhcp_on");
				*pOffset = PAN_TEST_UTILS_OFFSET(SPM_API_Network_MainConnConf,dhcp_on);
				break;
			}
/*			if (!strcmp("ip_address", field_type)) {*/
			if (!strcmp("ip_address", field_type)) {
				*pFieldSize = sizeofield(SPM_API_Network_MainConnConf, ip_address);
				GET_FIELD_FMT_CODE(SPM_API_Network_MainConnConf, f, "ip_address");
				*pOffset = PAN_TEST_UTILS_OFFSET(SPM_API_Network_MainConnConf,ip_address);
				break;
			}
			if (!strcmp("subnet_mask", field_type)) {
				*pFieldSize = sizeofield(SPM_API_Network_MainConnConf, subnet_mask);
				GET_FIELD_FMT_CODE(SPM_API_Network_MainConnConf, f, "subnet_mask");
				*pOffset = PAN_TEST_UTILS_OFFSET(SPM_API_Network_MainConnConf,subnet_mask);
				break;
			}
/*			if (!strcmp("gateway", field_type)) {*/
			if (!strcmp("gateway", field_type)) {
				*pFieldSize = sizeofield(SPM_API_Network_MainConnConf, gateway);
				GET_FIELD_FMT_CODE(SPM_API_Network_MainConnConf, f, "gateway");
				*pOffset = PAN_TEST_UTILS_OFFSET(SPM_API_Network_MainConnConf,gateway);
				break;
			}
			if (!strcmp("primary_dns", field_type)) {
				*pFieldSize = sizeofield(SPM_API_Network_MainConnConf, primary_dns);
				GET_FIELD_FMT_CODE(SPM_API_Network_MainConnConf, f, "primary_dns");
				*pOffset = PAN_TEST_UTILS_OFFSET(SPM_API_Network_MainConnConf,primary_dns);
				break;
			}
			if (!strcmp("secondary_dns", field_type)) {
				*pFieldSize = sizeofield(SPM_API_Network_MainConnConf, secondary_dns);
				GET_FIELD_FMT_CODE(SPM_API_Network_MainConnConf, f, "secondary_dns");
				*pOffset = PAN_TEST_UTILS_OFFSET(SPM_API_Network_MainConnConf,secondary_dns);
				break;
			}
		}

		if (!strcmp("NCM_DHCP_ALG_Config_t", obj_type)) {
			*pStructSize = sizeof(NCM_DHCP_ALG_Config_t);
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("isEnabled", field_type)) {
				*pFieldSize = sizeofield(NCM_DHCP_ALG_Config_t, isEnabled);
				GET_FIELD_FMT_CODE(NCM_DHCP_ALG_Config_t, f, "isEnabled");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_DHCP_ALG_Config_t, isEnabled);
				break;
			}
			assert(0==1);
		}

		if (!strcmp("NCM_Interface_t", obj_type)) {
			*pStructSize = sizeof(NCM_Interface_t);
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("name", field_type)) {
				*pFieldSize = sizeofield(NCM_Interface_t, name);
				GET_FIELD_FMT_CODE(NCM_Interface_t, f, "name");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Interface_t, name);
				break;
			}
			if (!strcmp("type", field_type)) {
				*pFieldSize = sizeofield(NCM_Interface_t, type);
				GET_FIELD_FMT_CODE(NCM_Interface_t, f, "type");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Interface_t, type);
				break;
			}
			if (!strcmp("accessMethod", field_type)) {
				*pFieldSize = sizeofield(NCM_Interface_t, accessMethod);
				GET_FIELD_FMT_CODE(NCM_Interface_t, f, "accessMethod");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Interface_t, accessMethod);
				break;
			}
			assert(0==1);
		}

                if (!strcmp("NCM_IF_TransportPhysicalSettings_t", obj_type)) {
			*pStructSize = sizeof(NCM_IF_TransportPhysicalSettings_t);
			if (!pFieldSize) {
				break;
			}
			if (!strcmp("speed", field_type)) {
				*pFieldSize = sizeofield(NCM_IF_TransportPhysicalSettings_t, speed);
				GET_FIELD_FMT_CODE(NCM_IF_TransportPhysicalSettings_t, f, "speed");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_IF_TransportPhysicalSettings_t, speed);
				break;
			}
			if (!strcmp("duplex", field_type)) {
				*pFieldSize = sizeofield(NCM_IF_TransportPhysicalSettings_t, duplex);
				GET_FIELD_FMT_CODE(NCM_IF_TransportPhysicalSettings_t, f, "duplex");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_IF_TransportPhysicalSettings_t, duplex);
				break;
			}
			assert(0==1);
		}
		if (!strcmp("NCM_Wifi_InterfaceConfig_t", obj_type)) {
			*pStructSize = sizeof(NCM_Wifi_InterfaceConfig_t);
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("operatingMode", field_type)) {
				*pFieldSize = sizeofield(NCM_Wifi_InterfaceConfig_t, operatingMode);
				GET_FIELD_FMT_CODE(NCM_Wifi_InterfaceConfig_t, f, "operatingMode");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Wifi_InterfaceConfig_t, operatingMode);
				break;
			}
			if (!strcmp("regulatoryDomain", field_type)) {
				*pFieldSize = sizeofield(NCM_Wifi_InterfaceConfig_t, regulatoryDomain);
				GET_FIELD_FMT_CODE(NCM_Wifi_InterfaceConfig_t, f, "regulatoryDomain");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Wifi_InterfaceConfig_t, regulatoryDomain);
				break;
			}
			assert(0==1);
		}

		if (!strcmp("NCM_Wifi_Capabilities_t", obj_type)) {
			*pStructSize = sizeof(NCM_Wifi_Capabilities_t);
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("frequencyBands", field_type)) {
				*pFieldSize = sizeofield(NCM_Wifi_Capabilities_t, frequencyBands);
				GET_FIELD_FMT_CODE(NCM_Wifi_Capabilities_t, f, "frequencyBands");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Wifi_Capabilities_t, frequencyBands);
				break;
			}
            assert(0==1);
		}

		if (!strcmp("NCM_Wifi_AP_Config_t", obj_type)) {
			*pStructSize = sizeof(NCM_Wifi_AP_Config_t);
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("apStandard", field_type)) {
				*pFieldSize = sizeofield(NCM_Wifi_AP_Config_t, apStandard);
				GET_FIELD_FMT_CODE(NCM_Wifi_AP_Config_t, f, "apStandard");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Wifi_AP_Config_t, apStandard);
				break;
			}
			if (!strcmp("apSSID", field_type)) {
				*pFieldSize = sizeofield(NCM_Wifi_AP_Config_t, apSSID);
				GET_FIELD_FMT_CODE(NCM_Wifi_AP_Config_t, f, "apSSID");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Wifi_AP_Config_t, apSSID);
				break;
			}
			if (!strcmp("apChannel", field_type)) {
				*pFieldSize = sizeofield(NCM_Wifi_AP_Config_t, apChannel);
				GET_FIELD_FMT_CODE(NCM_Wifi_AP_Config_t, f, "apChannel");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Wifi_AP_Config_t, apChannel);
				break;
			}
			if (!strcmp("apEncryption.encryptionType", field_type)) {
				*pFieldSize = sizeofield(NCM_Wifi_AP_Config_t, apEncryption.encryptionType);
				GET_FIELD_FMT_CODE(NCM_Wifi_AP_Config_t, f, "apEncryption.encryptionType");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Wifi_AP_Config_t, apEncryption.encryptionType);
				break;
			}
			if (!strcmp("apConnectionKey.encryptionType", field_type)) {
				*pFieldSize = sizeofield(NCM_Wifi_AP_Config_t, apConnectionKey.encryptionType);
				GET_FIELD_FMT_CODE(NCM_Wifi_AP_Config_t, f, "apConnectionKey.encryptionType");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Wifi_AP_Config_t, apConnectionKey.encryptionType);
				break;
			}
			assert(0==1);
		}

		if (!strcmp("NCM_Wifi_AP_t", obj_type)) {
			*pStructSize = sizeof(NCM_Wifi_AP_t);
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("SSID", field_type)) {
				*pFieldSize = sizeofield(NCM_Wifi_AP_t, SSID);
				GET_FIELD_FMT_CODE(NCM_Wifi_AP_t, f, "SSID");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Wifi_AP_t, SSID);
				break;
			}
			assert(0==1);
		}

		if (!strcmp("NCM_Wifi_Connect_t", obj_type)) {
			*pStructSize = sizeof(NCM_Wifi_Connect_t);
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("encryptionType", field_type)) {
				*pFieldSize = sizeofield(NCM_Wifi_Connect_t, encryptionType);
				GET_FIELD_FMT_CODE(NCM_Wifi_Connect_t, f, "encryptionType");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Wifi_Connect_t, encryptionType);
				break;
			}
			assert(0==1);
		}

		if (!strcmp("NCM_Wifi_AP_Information_t", obj_type)) {
			*pStructSize = sizeof(NCM_Wifi_AP_Information_t);
			if (!pFieldSize) {
				break;
			}
			if (!strcmp("primaryChannel", field_type)) {
				*pFieldSize = sizeofield(NCM_Wifi_AP_Information_t, primaryChannel);
				GET_FIELD_FMT_CODE(NCM_Wifi_AP_Information_t, f, "primaryChannel");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Wifi_AP_Information_t, primaryChannel);
				break;
			}
			if (!strcmp("rxSignalLevel", field_type)) {
				*pFieldSize = sizeofield(NCM_Wifi_AP_Information_t, rxSignalLevel);
				GET_FIELD_FMT_CODE(NCM_Wifi_AP_Information_t, f, "rxSignalLevel");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_Wifi_AP_Information_t, rxSignalLevel);
				break;
			}
			assert(0==1);

		}
		if (!strcmp("NCM_DHCP_ALG_Capabilities_t", obj_type)) {
			*pStructSize = sizeof(NCM_DHCP_ALG_Capabilities_t);
			if (!pFieldSize) {
				break;
			}
			/* No fields to copy... */
			assert(0==1);
		}

		if (!strcmp("NCM_DHCP_ALG_Info_t", obj_type)) {
			*pStructSize = sizeof(NCM_DHCP_ALG_Info_t );
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("status", field_type)) {
				*pFieldSize = sizeofield(NCM_DHCP_ALG_Info_t , status);
				GET_FIELD_FMT_CODE(NCM_DHCP_ALG_Info_t , f, "status");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_DHCP_ALG_Info_t , status);
				break;
			}
			assert(0==1);
		}

		if (!strcmp("NCM_DHCP_ALG_Capabilities_t", obj_type)) {
			*pStructSize = sizeof(NCM_DHCP_ALG_Info_t );
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("maxInterfacesInConfig", field_type)) {
				*pFieldSize = sizeofield(NCM_DHCP_ALG_Capabilities_t , maxInterfacesInConfig);
				GET_FIELD_FMT_CODE(NCM_DHCP_ALG_Capabilities_t , f, "maxInterfacesInConfig");
				*pOffset = PAN_TEST_UTILS_OFFSET(NCM_DHCP_ALG_Capabilities_t , maxInterfacesInConfig);
				break;
			}
			assert(0==1);
		}

		if (!strcmp("PDM_FS_DeviceInfo", obj_type)) {
			*pStructSize = sizeof(PDM_FS_DeviceInfo);
			if (!pFieldSize) {
				break;
			}

			if (!strcmp("state", field_type)) {
				*pFieldSize = sizeofield(PDM_FS_DeviceInfo, state);
				GET_FIELD_FMT_CODE(PDM_FS_DeviceInfo, f, "state");
				*pOffset = PAN_TEST_UTILS_OFFSET(PDM_FS_DeviceInfo, state);
				break;
			}
			assert(0==1);
		}

	}while(0);

	if (fmt) {
		*fmt = f;
	}
}

static int	populateOneParamInStubSpec(ConfigChunk_t conf, StubSpec_t *pSt, char **parsed_values, int param_number, bool in)
{
	int ret = 0, i, unit_size = -1, field_size, offset;
	OutParam_t *pOp;
	bool  bIsStruct = false;
	char *format, *p;
	
	if (in)
	{
		pOp=&(pSt->pInValueList[param_number]);
	}
	else
	{
		pOp=&(pSt->pValueList[param_number]);
	}

	snprintf(pOp->name, ITEM_SIZE, "%s", conf.name);
	pOp->dimension = conf.dimension;

	assert(conf.dimension <= N_MAX_DIMENSION);
  	if (!strcmp("struct", conf.obj_type)) {
		bIsStruct = true;
	}
	assert(conf.dimension <= N_MAX_DIMENSION);

	getTypeProperties(conf.type, NULL, NULL, &unit_size, &format, &offset);

	assert(unit_size > 0);
   
	for (i = 0; i==0 || i < conf.dimension; i++) {
		pOp->value[i] = malloc(unit_size + 4U);
		assert(pOp->value[i]);
		memset(pOp->value[i], 0, unit_size);

		pOp->unit_size = unit_size;
		/* For instance: "tv_sec:1, tv_nsecs:2; tv_sec:3, tv_nsec:2": dimension is 2 an each cell has 2 fields.
		 * in this case, we have parsed_values[0] = "tv_sec:1, tv_nsecs:2" and parsed_values[1] = "tv_sec:3, tv_nsec:2".
		 * Or if the type is primitive, we could have "toto;titi" so that parsed_values[0] = "toto" and  parsed_values[1] = "titi".
		 */
		if (bIsStruct) {
			 /* the parameter 'parsed_values' is a set of (field : value) pairs separated by a comma (,); extra parsing is needed
			  * along with the identification of the type of the structure.
			  * We extract each pair and then initialize the memory accordingly.
			  * we assume for the sake of simplicity, that we don't have nested structure i.e. one 
			  * field that is not a primitive type. This would require a more complex syntax to pass 
			  * the value in the config file. Also, each field is supposed to be an integer or a string.
			  */
			char  *u;
			char *field_pair, *f, *v;

			u = strdup(parsed_values[i]);
			field_pair = strtok_r(u, ",", &p);
			do  {
				if (field_pair) {
					char *save_ptr;
					splitFieldPair(field_pair, &f, &v, &save_ptr); 
					getTypeProperties(conf.type, f, &field_size, &unit_size, &format, &offset);
					f = (char *)pOp->value[i];
					sscanf(v, format, &f[offset]); 
					free(save_ptr); /* strdup() within splitFieldPair() */
					field_pair = strtok_r(NULL, ",", &p);
				}
			} while(field_pair);
			free(u);
		}
		else { /* primitive type */
			/* The parsing il already done in this case; e.g. parsed_values[0] = "toto", parsed_values[1] = "titi" */
			pOp->format = format;
			sscanf(parsed_values[i], format, pOp->value[i]);
		}
	}
   
	return ret; 
}

/*====================================================================PUBLIC  FUNCTIONS=====================================================================*/

int  FUSION_STUBS_SYSINIT_Wait(void)
{
	struct timespec searchTimeout;

	clock_gettime(CLOCK_REALTIME, &searchTimeout);
	searchTimeout.tv_sec += 140;
	
	if (-1 == sem_timedwait(&semSysinit, &searchTimeout)) {
		assert(ETIMEDOUT == errno) ;
		LOG("Time out while waiting for sysinit answer");
		return 1;
	}
	return run_level_request_ok;
}

static pthread_t tid;

void MW_STUBS_Init(void)
{
	int ret;

	if (0 != pthread_create(&tid,NULL, serviceThread, NULL)) {
		printf("%s: cannot create service thread, aborting\n");
		exit(1);
	}
	sem_init(&semSysinit,0,0);
	SYSTEMUTIL_THR_Init();
	SYSTEMUTIL_THR_SetProcessName("pan_test", strlen("pan_test"));
	SYSTEMSTRING_Init();
	ret = FUSION_STUBS_PopulateStubHash();
	{
		FILE * f = fopen("/tmp/diag", "w");
		fputs("/NDS/", f);
		fclose(f);
	}
	assert(0 == ret);
}

#define DESTROY_THAT_NODE(_node) \
	do {\
		LIST_REMOVE((_node), list_ref); \
		free((_node)); \
	}while(0)


void FUSION_STUBS_Cleanup(void)
{
	int i;
	for (i = 0; i < HASH_STUBS_SIZE; i++)
	{
		struct StubSpec_t *node, *next;
		for (node=LIST_FIRST(&f_stubHash[i]); node != NULL; node = next) {
			int out, in;
			next = LIST_NEXT(node, list_ref);
			if (node->returnValue) {
				free(node->returnValue);
			}
			for (in=0; in<node->nIns; in++) {
				int d;
				for (d = 0; d==0 || d<node->pInValueList[in].dimension; d++) {
					if (node->pInValueList[in].value[d]) {
						free (node->pInValueList[in].value[d]);
					}
				}
			}
			free (node->pInValueList);
			for (out=0; out<node->nOuts; out++) {
				int d;
				for (d = 0; d<node->pValueList[out].dimension; d++) {
					if (node->pValueList[out].value[d]) {
						free (node->pValueList[out].value[d]);
					}
				}
			}
			free (node->pValueList);
			DESTROY_THAT_NODE(node);
		}
	}
}

bool init_done = false;
void MW_STUBS_Term(void)
{
	void* thr_return;
	FUSION_STUBS_Cleanup();
	SYSTEMSTRING_Term();

	if (write(f_FD, "x_terminate", strlen("x_terminate")) < 0) {
		LOG("write failed");
	} 

        pthread_join(tid, &thr_return);
	SYSTEMUTIL_THR_Term();

	if (init_done)
	{
		/* HTTP doesn't do this so i will */
		DIAG_LOG_Term(); 
		/* SYSTEMSTING doesn't do this so i will */
		DIAG_LOG_Term();
		MEMMAN_API_Term();
		/* DBENGINE doesn't do this so i will */
		SYSTEMALARM_Term();
		MEMMAN_API_Term();
		/* IPC SERVER doesn't do this so i will */
		MEMMAN_API_Term();
		DIAG_LOG_Term(); 
	}
}

int  FUSION_STUBS_PopulateStubHash(void)
{
	SYSTEMCONFIG_HANDLE hdl;
	int ret = 0, offset;
	uint32_t n_functions, i, val;
	unsigned hashCode;
	StubSpec_t *  st_spec_node;
	char t[VAL_SIZE], *fmt;
	char **instances = NULL;

	FUSION_STUBS_Cleanup();

	if (SYSTEMCONFIG_OpenFile(LIVE_STUBS_CONFIG, &hdl) != SYSTEMCONFIG_STATUS_OK) {
		DEBUG_LOG("SYSTEMCONFIG_OpenFile failed"); 
		ret = -1;
		goto populateStubHash_E;
	}
	/* Get the number of stubs */
	if (SYSTEMCONFIG_GetIntegerValue(hdl, 
				"FUNCTIONS",
				"N_FUNCTIONS",
				&n_functions) != SYSTEMCONFIG_STATUS_OK) {
		DEBUG_LOG("SYSTEMCONFIG_GetIntegerValue failed"); 
		ret = -1;
		goto populateStubHash_E;
	}

	/* For each function name, extract each out / return parameter from the
	 * config file and populate a data structure that will be used to configure the
	 * stubs at run time.
	 */
	for (i = 1; i <= n_functions; i++) {
		char key[ITEM_SIZE], value[ITEM_SIZE];
		ConfigChunk_t conf_chunk;
		int j ;

		snprintf(key, ITEM_SIZE, "NAME%d", i);
		val = ITEM_SIZE;
		/* Get the ith function name */
		if (SYSTEMCONFIG_GetStringValue(hdl, 
					"FUNCTIONS",
					key,
					&val,
					value) != SYSTEMCONFIG_STATUS_OK) {
			DEBUG_LOG("SYSTEMCONFIG_GetStringValue failed"); 
			ret = -1;
			goto populateStubHash_E;
		}
		/* Compute the index in the hash table where the stub spec will be stored */
		hashCode = (PAN_TEST_UTILS_fnv_hash((void *)value, strlen(value)) % HASH_STUBS_SIZE);
		st_spec_node = LIST_FIRST(&f_stubHash[hashCode]); 
		/* The is a node at that index but this not our symbol : we have a collision or there is no node */
		if ((st_spec_node && strcmp(st_spec_node->symbolName, value)) /* hash collision */ || !st_spec_node /* no node for that symbol */) {
			st_spec_node = (StubSpec_t *)malloc(sizeof(StubSpec_t));
			if (!st_spec_node) {
				ret = -1;
				goto populateStubHash_E;
			}
			memset(st_spec_node, 0, sizeof(StubSpec_t));
			snprintf(st_spec_node->symbolName, ITEM_SIZE, "%s", value);
			LIST_INSERT_HEAD(&f_stubHash[hashCode], st_spec_node, list_ref); 
		}
		else {
			/*DEBUG_LOG("Symbol already existing in the hash table");*/
		}

		/* TODO: add an instruction ro reinit all fields except symboName */
		/*
		fmt = (char *)st_spec_node;
		memset(&fmt[PAN_TEST_UTILS_OFFSET(StubSpec_t, symbolName)], 0, sizeof(StubSpec_t) - sizeofield(StubSpec_t, symbolName));
		*/

		/* <A_stub_name>_IN*/
		strcat(value, "_IN");
		DEBUG_LOG("Loading in paramaters from %s section", value);

		if (SYSTEMCONFIG_GetIntegerValue(hdl, 
					value,
					"N_INS",
					(uint32_t *)(&st_spec_node->nIns)) != SYSTEMCONFIG_STATUS_OK) {
			DEBUG_LOG("SYSTEMCONFIG_GetIntegerValue failed or the stub does not have in parameters, setting nIns to 0"); 
			st_spec_node->nIns = 0;
		}
		
		DEBUG_LOG("Section %s has %d in parameters", value, st_spec_node->nIns);

		if (st_spec_node->nIns) {
			st_spec_node->pInValueList = (InParam_t *)malloc(st_spec_node->nIns*sizeof(InParam_t));
			if (NULL == st_spec_node->pInValueList) {
				DEBUG_LOG("out of memory");
				ret = -1;
				goto populateStubHash_E;
			}
		}
	
		for (j = 0; j < st_spec_node->nIns; j++) {	
			int k;

			/* Get 1 in parameter spec */
			if (populateConfChunk(hdl, value, &conf_chunk, j + 1, false) < 0) {
				ret = -1;
				goto populateStubHash_E;
			}

			/* TODO: move the next processing block inside populateOneParamInStubSpec() */

			/* Allocate memory for the parameter especially if it has dimension higher than 1 */
			instances = (char **)malloc((1+conf_chunk.dimension)*sizeof(char *));
			if (NULL == instances) {
				DEBUG_LOG("out of memory");
				ret = -1;
				goto populateStubHash_E;
			}	
			/* Split the values in the array of char * 'instances' */
			for (k = 1; k==1 || k <= conf_chunk.dimension; k++) {
				instances[k-1]="0";
			}
			/* populate the stub spec with specification of parameter number j */
			if (populateOneParamInStubSpec(conf_chunk, st_spec_node, instances, j, true) < 0) {
				ret = -1;
				goto populateStubHash_E;
			}
			if (instances) {
				free(instances);
				instances = NULL;
			}
		}

		value[strlen(value) - 3] = '\0';

		/* <A_stub_name>_OUT */
		strcat(value, "_OUT");
		DEBUG_LOG("Loading out paramaters from %s section", value);

		if (SYSTEMCONFIG_GetIntegerValue(hdl, 
					value,
					"N_OUTS",
					(uint32_t *)(&st_spec_node->nOuts)) != SYSTEMCONFIG_STATUS_OK) {
			DEBUG_LOG("SYSTEMCONFIG_GetIntegerValue failed or the stub does not have out parameters, setting nOuts to 0"); 
			st_spec_node->nOuts = 0;
		}
		
		DEBUG_LOG("Section %s has %d out parameters", value, st_spec_node->nOuts);

		if (st_spec_node->nOuts) {
			st_spec_node->pValueList = (OutParam_t *)malloc(st_spec_node->nOuts*sizeof(OutParam_t));
			if (NULL == st_spec_node->pValueList) {
				DEBUG_LOG("out of memory");
				ret = -1;
				goto populateStubHash_E;
			}
		}
	
		for (j = 0; j < st_spec_node->nOuts; j++) {	
			char *p, *v;
			int k;

			/* Get 1 out parameter spec */
			if (populateConfChunk(hdl, value, &conf_chunk, j + 1, true) < 0) {
				ret = -1;
				goto populateStubHash_E;
			}

			/* TODO: move the next processing block inside populateOneParamInStubSpec() */

			/* Allocate memory for the parameter especially if it has dimension higher than 1 */
			instances = (char **)malloc(conf_chunk.dimension*sizeof(char *));
			if (NULL == instances) {
				DEBUG_LOG("out of memory");
				ret = -1;
				goto populateStubHash_E;
			}	
			/* Split the values in the array of char * 'instances' */
			for (k = 1; k <= conf_chunk.dimension; k++) {
				(1 == k) ? (p = strdup(conf_chunk.value), v = p) : (v = NULL);
				instances[k - 1] = strtok(v, ";");
			}
			/* populate the stub spec with specification of parameter number j */
			if (populateOneParamInStubSpec(conf_chunk, st_spec_node, instances, j, false) < 0) {
				ret = -1;
				goto populateStubHash_E;
			}
			if (p) {
				free(p);
			}
			if (instances) {
				free(instances);
				instances = NULL;
			}
		}

		DEBUG_LOG("Getting return value for symbol %s", st_spec_node->symbolName);

		value[strlen(value) - 4] = '\0';
		strcat(value, "_R");
		
		j = VAL_SIZE;
		if (SYSTEMCONFIG_GetStringValue(hdl, value,	"TYPE",	&j, t) != SYSTEMCONFIG_STATUS_OK) {
			DEBUG_LOG("SYSTEMCONFIG_GetStringValue failed"); 
			ret = -1;
			goto populateStubHash_E;
		}
		getTypeProperties(t, NULL, NULL, &val, &fmt, &offset);
		st_spec_node->returnValue = malloc(val);
		if (NULL == st_spec_node->returnValue) {
			DEBUG_LOG("out of memory");
			ret = -1;
			goto populateStubHash_E;
		}
		j = VAL_SIZE;
		if (SYSTEMCONFIG_GetStringValue(hdl, value,	"VALUE", &j, t) != SYSTEMCONFIG_STATUS_OK) {
			DEBUG_LOG("SYSTEMCONFIG_GetStringValue failed"); 
			ret = -1;
			goto populateStubHash_E;
		}
		/* For now assume that we only have primite type returned */
		sscanf(t, fmt, st_spec_node->returnValue);
	}

populateStubHash_E:
	if (ret) {
		if (st_spec_node) {
			if (st_spec_node->pInValueList) {
				free(st_spec_node->pInValueList); 
			}
			if (st_spec_node->pValueList) {
				free(st_spec_node->pValueList); 
			}
			free(st_spec_node);
		}
	}
	SYSTEMCONFIG_CloseFile(hdl);

	return ret;
}

int FUSION_STUBS_SetStubOutParam(char *symbol, char *type, char *param_name, char **value, int dimension, bool isStruct)
{
	return  setStubOutParam(symbol, type, param_name, value, dimension, isStruct);
}

int FUSION_STUBS_SetStubReturnVal(char *symbol, char *type, char *value)
{
	return  setStubReturnVal(symbol, type, value);
}


static int getStubReturnVal(char *symbol, void **pReturn)
{
	int hashCode;
	StubSpec_t *node;

	assert(symbol);

	LOG("Getting return value for symbol: %s", symbol);

	hashCode = PAN_TEST_UTILS_fnv_hash((void *)symbol, strlen(symbol)) % HASH_STUBS_SIZE;

	LIST_FOREACH(node, &f_stubHash[hashCode], list_ref) {
		if (!strcmp(node->symbolName, symbol)) {
			break;
		}
	}
	assert(node);
	*pReturn = node->returnValue;

	return 0;
}

static int setStubReturnVal(char *symbol, char *type, char *value)
{
	int hashCode, unit_size, offset;
	StubSpec_t *node;
	char *format;

	assert(symbol);

	getStubSpecNode(symbol, strlen(symbol), &node);
	assert(0 == strcmp(node->symbolName, symbol));

	getTypeProperties(type, NULL, NULL, &unit_size, &format, &offset);

	/* For now assume that we only have primite type returned */
	sscanf(value, format, node->returnValue);

	return 0;
}

static int getStubSpecNode(char *symbol, int symbol_len, StubSpec_t **ppNode)
{
	int hashCode;

	assert(symbol);
	hashCode = PAN_TEST_UTILS_fnv_hash((void *)symbol, symbol_len) % HASH_STUBS_SIZE;
	LIST_FOREACH(*ppNode, &f_stubHash[hashCode], list_ref) {
		if (!strcmp((*ppNode)->symbolName, symbol)) {
			break;
		}
	}
	assert(*ppNode);

	return 0;
}

int getStubInParam(char *symbol, char *param_name, void **pParam, int *pDimension, int *pUnitSize, char **fmt)
{
	int hashCode, i;
	StubSpec_t *node;

	LOG("Getting in parameter %s for symbol: %s", param_name, symbol);

	assert(symbol);
	hashCode = PAN_TEST_UTILS_fnv_hash((void *)symbol, strlen(symbol)) % HASH_STUBS_SIZE;
	LIST_FOREACH(node, &f_stubHash[hashCode], list_ref) {
		if (!strcmp(node->symbolName, symbol)) {
			break;
		}
	}
	assert(node);
	for (i = 0; i < node->nIns; i++) {
		if (!strcmp((node->pInValueList[i]).name, param_name)) {
			*pParam = node->pInValueList[i].value; /* return a void **; each void * is an instance the case of dimension greater than 1 */
			*pDimension = node->pInValueList[i].dimension;
			*pUnitSize =  node->pInValueList[i].unit_size;
			*fmt = node->pInValueList[i].format;
			break;
		}
	}
	return 0;	
}

static int getStubOutParam(char *symbol, char *param_name, void **pParam, int *pDimension, int *pUnitSize, char **fmt)
{
	int hashCode, i;
	StubSpec_t *node;

	LOG("Getting out parameter %s for symbol: %s", param_name, symbol);

	assert(symbol);
	hashCode = PAN_TEST_UTILS_fnv_hash((void *)symbol, strlen(symbol)) % HASH_STUBS_SIZE;
	LIST_FOREACH(node, &f_stubHash[hashCode], list_ref) {
		if (!strcmp(node->symbolName, symbol)) {
			break;
		}
	}
	assert(node);
	for (i = 0; i < node->nOuts; i++) {
		if (!strcmp((node->pValueList[i]).name, param_name)) {
			*pParam = node->pValueList[i].value; /* return a void **; each void * is an instance the case of dimension greater than 1 */
			*pDimension = node->pValueList[i].dimension;
			*pUnitSize =  node->pValueList[i].unit_size;
			*fmt = node->pValueList[i].format;
			break;
		}
	}
	return 0;	
}

static int setStubOutParam(char *symbol, char *type, char *param_name, char **value, int dimension, bool isStruct)
{
	int i, offset, field_size, unit_size;
	StubSpec_t *node;
	OutParam_t *pOp = NULL;
	char *p, *format;

	getStubSpecNode(symbol, strlen(symbol), &node);
	assert(0 == strcmp(node->symbolName, symbol));

	/* find the memory zone holding the parameter */
	for (i = 0; i < node->nOuts; i++) {
		if (!strcmp(node->pValueList[i].name, param_name)) {
			pOp = &(node->pValueList[i]);
			break;
		}
	}
	assert(pOp);

	if (pOp->dimension != dimension) {
		LOG("Reallocating a parameter is not supported currently");
		return -1;
	}

	for (i = 0; i < dimension; i++) {
		if (!isStruct) {
			assert(pOp->format);
			sscanf(value[i], pOp->format, pOp->value[i]);
		}
		else {
			char  *u;
			char *field_pair, *f, *v;

			u = strdup(value[i]);
			field_pair = strtok_r(u, ",", &p);
			do  {
				if (field_pair) {
					char *save_ptr;
					splitFieldPair(field_pair, &f, &v, &save_ptr);
					assert(f);
					getTypeProperties(type, f, &field_size, &unit_size, &format, &offset);
					f = (char *)pOp->value[i];
					sscanf(v, format, &f[offset]); 
					free(save_ptr); /* strdup() within splitFieldPair() */
					field_pair = strtok_r(NULL, ",", &p);
				}
			} while(field_pair);
			free(u);
		}
	}

	return 0;
}
int bootlogFileExists = 0;
extern int pan_api_init;
static void *serviceThread(void *data)
{

	int fd, ret;
	fd_set readfd;
	char buf[15];
	memset(buf, 0, sizeof(buf));

	FD_ZERO(&readfd);

	unlink("./stub_TEST");
	if (mkfifo("./stub_TEST", 0777) < 0)
	{
		char __error[20];
		LOG("cannot create fifo, error = %s", strerror_r(errno, __error, 20));
		exit(-1);
	}

	fd = open("./stub_TEST", O_RDWR, S_IRWXU);
	if (fd < 0)
	{
		LOG("cannot open fifo");
		exit(-1);
	}
	f_FD = fd;
	FD_SET(fd, &readfd);

	while (!bDone) {
		if (bDone)  {
			LOG("Thread exiting");
		}
		LOG("serviceThread: waiting for order...");
		select(fd +1, &readfd, NULL, NULL, NULL); 
		if (FD_ISSET(fd, (fd_set *)(&readfd))) { 
			if (read(fd, (void *)buf, 15) < 0) {
				LOG("read failed");
				continue;
			}
			LOG("received %s order", buf);
			if (0 == strcmp("reinit", buf)) {
				int tmpFD;
				if (pan_api_init==1)
				{
					PAN_API_Term();
					pan_api_init=0;
				}
				ret = (size_t)PANORAMA_AGENT_RunLevelRequest(PANORAMA_MWF_RUN_LEVEL_REQUEST_Shutdown,0U);
				if (!(SYSTEM_STATUS_IS_OK(ret) && FUSION_STUBS_SYSINIT_Wait())) {
					LOG(" failed to move to shutDown ring level");
				}
				tmpFD = open("/NDS/bootlog.trigger", O_WRONLY ,S_IRUSR | S_IWUSR);
				if (tmpFD<0)
				{
					bootlogFileExists=0;
				}
				else
				{
					close(tmpFD);
					bootlogFileExists=1;
				}
				unlink("/NDS/bootlog.trigger");
				LOG(" calling init ring level");
				ret = (size_t)PANORAMA_AGENT_RunLevelRequest(PANORAMA_MWF_RUN_LEVEL_REQUEST_Initialise,0U);
				if (!(SYSTEM_STATUS_IS_OK(ret) && FUSION_STUBS_SYSINIT_Wait())) {
					LOG(" failed to move to initialize ring level");
				}
				LOG(" calling prepare ring level");
				ret = (size_t)PANORAMA_AGENT_RunLevelRequest(PANORAMA_MWF_RUN_LEVEL_REQUEST_Prepare,0U);
				if (!(SYSTEM_STATUS_IS_OK(ret) && FUSION_STUBS_SYSINIT_Wait())) {
					LOG(" failed to move to prepare ring level");
				}
				LOG(" calling active ring level");
				ret = (size_t)PANORAMA_AGENT_RunLevelRequest(PANORAMA_MWF_RUN_LEVEL_REQUEST_Active,0U);
				if (!(SYSTEM_STATUS_IS_OK(ret) && FUSION_STUBS_SYSINIT_Wait())) {
					LOG(" failed to move to active ring level");
				}
				LOG(" calling pvr ring level");
				ret = (size_t)PANORAMA_AGENT_RunLevelRequest(PANORAMA_MWF_RUN_LEVEL_REQUEST_PVR,0U);
				if (!(SYSTEM_STATUS_IS_OK(ret) && FUSION_STUBS_SYSINIT_Wait())) {
					LOG(" failed to move to shutDown PVR level");
				}
			}
			if (0 == strcmp("x_terminate", buf)) {
				LOG("Bye...");
				break;
			}
		}
	}
	pthread_exit(NULL);
	return NULL;
}

/*=================================================================STUBS IMPLEMENTATION==========================================================*/

#include "fusion_stubs_generated.c"

SYSTEM_STATUS SPM_API_Network_GetDocsisAddress(SPM_API_Network_MacAddress mac_address)
{
	mac_address[1] = 1;
	mac_address[2] = 12;
	mac_address[3] = 18;
	mac_address[4] = 16;
	mac_address[5] = 160;
	return SPM_API_STATUS_OK;
}

SYSTEM_STATUS PCAT_VIEW_VLIST_GetString(PCAT_VIEW_VALUE_LIST valueList ,uint32_t position ,PCAT_VIEW_PROP prop ,SYSTEMSTRING_Handle * pHandle){
	SYSTEMSTRING_Create((uint8_t *)DEFAULT_VAL_STRING,
			strlen(DEFAULT_VAL_STRING),
			SYSTEMSTRING_ENCODING_UTF8,
			*SYSTEMLANG_ISO639_ENGLISH, true, pHandle);
	return PCAT_VIEW_STATUS_OK;
} 

SYSTEM_STATUS PCAT_VIEW_VLIST_GetSystemTime (PCAT_VIEW_VALUE_LIST valueList ,uint32_t position ,PCAT_VIEW_PROP prop ,SYSTEMTIME_TIMEDATE * pTime) {
	SYSTEMTIME_GetTime(pTime);
	return PCAT_VIEW_STATUS_OK;
}
SPM_API_Network_ServerPropListener g_panSPMListener;
SYSTEM_STATUS SPM_API_Network_RegisterServerPropListener(SPM_API_Network_ServerPropListener listener, 
														 uint32_t user_tag , 
														 SPM_API_ListenerHandle *listenerHandle)
{
	g_panSPMListener = listener; 
	return SPM_API_STATUS_OK;
}

static const char * g_spm_acs_url=NULL;
SYSTEMSTRING_Handle g_spm_acs_url_handle;
void callSPMPANCB(const char * str)
{
	g_spm_acs_url = str;
	g_panSPMListener(0,0);
	sem_wait(&semSysinit);
	//SYSTEMSTRING_Destroy(g_spm_acs_url_handle);
}

SYSTEM_STATUS SPM_API_Network_CreateServerStringProp(SPM_API_Network_ServerType type, SPM_API_Network_ServerPropId prop_id, SYSTEMSTRING_Handle *value)
{
	if (type==SPM_API_NETWORK_SERVER_IMG)
	{
		/* getting ImageServer's URI, not need real URI */
		SYSTEMSTRING_Create((uint8_t *)"http://stub/",
			strlen("http://stub/"),
			SYSTEMSTRING_ENCODING_UTF8,
			*SYSTEMLANG_ISO639_ENGLISH, true, value);

	}
	else
	{
		if (g_spm_acs_url==NULL)
		{
			return SPM_API_STATUS_ERROR;
		}
		SYSTEMSTRING_Create((uint8_t *)g_spm_acs_url,
			strlen(g_spm_acs_url),
			SYSTEMSTRING_ENCODING_UTF8,
			*SYSTEMLANG_ISO639_ENGLISH, true, value);
		free(g_spm_acs_url);
		g_spm_acs_url=NULL;
		g_spm_acs_url_handle=*value;
		sem_post(&semSysinit);
	}	
    return SPM_API_STATUS_OK;
}

static char g_TVGuideBackground[64]="FullScreenWithMiniTv";
SYSTEM_STATUS PREFS_API_UI_GetPropSystemString(PREFS_API_UIHandle l_ui_handle, PREFS_API_UI_PropId l_prop_id, SYSTEMSTRING_Handle *l_value)
{
	SYSTEMSTRING_Create((uint8_t *)g_TVGuideBackground,
			strlen(g_TVGuideBackground),
			SYSTEMSTRING_ENCODING_UTF8,
			SYSTEMLANG_ISO639_english, true, l_value);
}
void FUSION_STUBS_SetTVGuideBackground(const char * string)
{
	snprintf(g_TVGuideBackground, sizeof(g_TVGuideBackground), "%s", string);
}
SYSTEM_STATUS PREFS_API_Account_GetPropSystemString(PREFS_API_AccountHandle l_account_handle, PREFS_API_ACCOUNT_PropId l_prop_id, SYSTEMSTRING_Handle *l_value)
{
	SYSTEMSTRING_Create((uint8_t *)DEFAULT_VAL_STRING,
			strlen(DEFAULT_VAL_STRING),
			SYSTEMSTRING_ENCODING_UTF8,
			SYSTEMLANG_ISO639_ENGLISH, true, l_value);
	return SPM_API_STATUS_OK;
}

SYSTEM_STATUS PREFS_API_TERMINAL_GetPropSystemString(PREFS_API_TerminalHandle TerminalHandle, PREFS_API_TERMINAL_PropId l_prop_id, SYSTEMSTRING_Handle *l_value)
{
	SYSTEMSTRING_Create((uint8_t *)DEFAULT_VAL_STRING,
			strlen(DEFAULT_VAL_STRING),
			SYSTEMSTRING_ENCODING_UTF8,
			SYSTEMLANG_ISO639_ENGLISH, true, l_value);
	return SPM_API_STATUS_OK;
}

SYSTEM_STATUS PREFS_API_TERMINAL_SetPropSystemString(PREFS_API_TerminalHandle TerminalHandle, PREFS_API_TERMINAL_PropId l_prop_id, SYSTEMSTRING_Handle l_value)
{
	return SPM_API_STATUS_OK;
}

SYSINIT_STATUS SYSINIT_API_GetVersionInformationString(const char *inputRequest,SYSTEMSTRING_Handle *outputHandle){
	char * ret = DEFAULT_VAL_STRING;
	extern const char* g_manufacturerOUI;
	static const char* manufacturer_oui=NULL;
	if (NULL==manufacturer_oui)/* added to allow jungo to run multiple tests simultaniously */
	{
	manufacturer_oui = g_manufacturerOUI ? g_manufacturerOUI : "44438";
	}
	if (!strcmp(inputRequest, "SSU_OUI_ID"))
	{
		ret = manufacturer_oui;
	}
	SYSTEMSTRING_Create((uint8_t *)ret,
			strlen(ret),
			SYSTEMSTRING_ENCODING_UTF8,
			SYSTEMLANG_ISO639_ENGLISH, true, outputHandle);
	return  SYSINIT_STATUS_OK;
}
SYSINIT_STATUS SYSINIT_API_NotifyRunLevelChanged( SYSINIT_ComponentHandle componentHandle, SYSINIT_API_RunLevelNotification newRunLevel){
	run_level_request_ok = 1;
	if (newRunLevel == SYSINIT_API_RunLevelNotificationPVR)
	{
		init_done=true;	
	}
	sem_post(&semSysinit);
	return SYSINIT_STATUS_OK;

}
SYSTEM_STATUS SYSINIT_API_NotifyRunLevelChangeFailure(SYSINIT_ComponentHandle componentHandle,SYSINIT_API_RunLevelNotification attemptedRunLevel,
		SYSTEM_EXCEPTION_Type reason){
	run_level_request_ok = 0;
	sem_post(&semSysinit);
	return SYSINIT_STATUS_OK;
}

SYSTEM_STATUS g_shutdown_ret_stat = SPM_API_STATUS_OK;
SYSTEM_STATUS SPM_API_Shutdown_Initiate(SPM_API_SHUTDOWN_TYPE shutdownType) 
{
	struct ShutdownStr_t{
		SPM_API_SHUTDOWN_TYPE type; 
		const char* str;
	} shutdownStr[] = {
		{SPM_API_SHUTDOWN_CLEAN_RESTART, "CLEAN_RESTART"},
		{SPM_API_SHUTDOWN_FULL_SYSTEM_RESET, "FULL_SYSTEM_RESET"},
		{SPM_API_SHUTDOWN_FACTORY_RESET_RETAINING_CONTENT, "FACTORY_RESET_RETAINING_CONTENT"},
		{SPM_API_SHUTDOWN_FACTORY_RESET, "FACTORY_RESET"},
		{SPM_API_SHUTDOWN_UNDEF, "UNDEF"}
	};
	const struct ShutdownStr_t *ptr;
	
	if (SPM_API_STATUS_ERROR!=g_shutdown_ret_stat)
	{
		for (ptr = shutdownStr;  ptr->type != SPM_API_SHUTDOWN_UNDEF ; ++ptr)
		{
			if(ptr->type == shutdownType){break;}
		}
		
		++(ShutdownTracker.counter);
		ShutdownTracker.last = ptr->str;

		switch (shutdownType) {
			default:
				if (write(f_FD, "reinit", strlen("reinit")) < 0) {
					LOG("write failed");
				} 
		}
	}
	return g_shutdown_ret_stat;
}
void STUBS_SetShutdownRet(int shutDownRet)
{
	g_shutdown_ret_stat = shutDownRet;
}

void STUBS_GetShutdownType(int *numShutdowns, const char **lastType)
{
	*numShutdowns = ShutdownTracker.counter;
	*lastType = ShutdownTracker.last;
	ShutdownTracker.counter = 0;
	ShutdownTracker.last = "";
}

static char* g_LastFactoryReset = "";

SYSTEM_STATUS PREFS_API_Session_RestoreDefaultsFromHeadEnd(PREFS_API_SessionHandle l_session_handle, PREFS_API_ClassType l_class, bool l_DoSync)
{
	if ( l_DoSync )
		g_LastFactoryReset = "Default";
	else
		g_LastFactoryReset = "Current";
}

char* STUBS_Get_PREFS_Last_FactoryRestore( void )
{

	return g_LastFactoryReset;
}

void STUBS_Clear_PREFS_Last_FactoryRestore( void )
{
	g_LastFactoryReset = "";
}


SYSTEM_STATUS SPM_API_SysInfo_CreateVersionInformationString(SPM_API_SYSINFO_PropId prop_id,SYSTEMSTRING_Handle *handle){

	char * ret = DEFAULT_VAL_STRING;
	extern const char* g_serialNumber;
	static const char*serial_number=NULL;
	if (NULL==serial_number)/* added to allow jungo to run multiple tests simultaniously */
	{
	serial_number=g_serialNumber ? g_serialNumber : "KDG_STB_444552224";
	}
	if (SPM_API_SYSINFO_PROPID_STB_SERIAL_NUM==prop_id)
	{
		ret = serial_number;
	}
	SYSTEMSTRING_Create((uint8_t *)ret,
			strlen(ret),
			SYSTEMSTRING_ENCODING_UTF8,
			SYSTEMLANG_ISO639_ENGLISH, true, handle);
	return SPM_API_STATUS_OK;
}

SYSTEM_STATUS SPM_API_SI_GetCurrentNetworkDetails(SPM_API_SI_ACQUISITION_HANDLE handle, SYSTEMSTRING_Handle *networkName, uint32_t *networkId){
	*networkId = 555;
	SYSTEMSTRING_Create((uint8_t *)DEFAULT_VAL_STRING,
			strlen(DEFAULT_VAL_STRING),
			SYSTEMSTRING_ENCODING_UTF8,
			SYSTEMLANG_ISO639_ENGLISH, true, networkName);
	return SPM_API_STATUS_OK;
}

/*
eyaron:
Due to the unique async behavior of SIM_SI functions, the following functions should simulate
the async behavior of this functions.

Currently, I choose to simulate the async by calling the listeners directly.
Future simulation may be using a real async (e.g. by using xmlrpc's thread).
*/

SYSTEM_STATUS SIM_SI_ClientSession_RegisterEventListener(SIM_SI_CLIENT_SESSION_HANDLE handle, SIM_SI_CLIENT_SESSION_EVENT_TYPE event_mask, SIM_SI_CLIENT_SESSION_EVENT_LISTENER listener, SIM_SI_TAG user_tag)
{
	// async out
	SIM_SI_CLIENT_SESSION_EVENT_DATA event_data;
	SIM_SI_CLIENT_SESSION_EVENT_DATA* p_event_data=&event_data;
	// end of async out

	// After code

	// - for extra branch coverage
	p_event_data->event = 0; 
	listener(user_tag, p_event_data);

	// - vanilla case
	p_event_data->event = SIM_SI_CLIENT_SESSION_EVENT_CACHE_STATE;
	p_event_data->payload.cache_state_update.cache_state.current_depth = 167;
	p_event_data->payload.cache_state_update.cache_state.flags = SIM_CACHE_FLAGS_CACHE_UP_TO_DATE;
	listener(user_tag, p_event_data);
	
	// - for extra branch coverage
	p_event_data->event = SIM_SI_CLIENT_SESSION_EVENT_CACHE_STATE; 
	listener(user_tag, p_event_data);

	// - for extra branch coverage
	p_event_data->payload.cache_state_update.cache_state.flags = 0U;
	listener(user_tag, p_event_data);

	// End of After code

	return SIM_SI_STATUS_OK;
}
/* eyaron: this is how the generated code should look like after adding async/before&after support to stubs.
SYSTEM_STATUS SIM_SI_ClientSession_RegisterEventListener(SIM_SI_CLIENT_SESSION_HANDLE handle, SIM_SI_CLIENT_SESSION_EVENT_TYPE event_mask, SIM_SI_CLIENT_SESSION_EVENT_LISTENER listener, SIM_SI_TAG user_tag)
{
	void *returnVal;
	
	// async out
	SIM_SI_CLIENT_SESSION_EVENT_DATA event_data;
	SIM_SI_CLIENT_SESSION_EVENT_DATA* p_event_data=&event_data;
	// end of async out

	getStubReturnVal((char *)__FUNCTION__, &returnVal);

	// After code
	
	// - for extra branch coverage
	p_event_data->event = 0; 
	listener(user_tag, p_event_data);

	// - vanilla case
	p_event_data->event = SIM_SI_CLIENT_SESSION_EVENT_CACHE_STATE;
#ifdef SIM_USE_CLASSIC_OPTIMISED
	p_event_data->payload.cache_state.current_depth = 167;
#else
	p_event_data->payload.cache_state_update.cache_state.current_depth = 167;
#endif
	listener(user_tag, p_event_data);
	
	// - for extra branch coverage
	p_event_data->event = SIM_SI_CLIENT_SESSION_EVENT_CACHE_STATE; 
	listener(user_tag, p_event_data);

	// End of After code

	LOG("\treturn status is %#x:",  *((SYSTEM_STATUS *)returnVal));

	return *((SYSTEM_STATUS *)returnVal);
}
*/


SYSTEM_STATUS SIM_SI_ClientSession_Create(SIM_SI_RETRIEVAL_LISTENER listener, SIM_SI_TAG user_tag, SIM_SI_REQUEST_HANDLE *request)
{
	// async out
	SYSTEM_STATUS completion_status;
	// end of async out

	*request=(SIM_SI_REQUEST_HANDLE)5;

	// After code

	// - for extra cov
	completion_status = SIM_SI_STATUS_FAILED;
	listener(user_tag,completion_status,(SIM_SI_HANDLE) 5);

	// - vanilla case
	completion_status = SIM_SI_STATUS_OK;
	listener(user_tag,completion_status,(SIM_SI_HANDLE) 5);
	
	// - for extra cov
	completion_status = SIM_SI_STATUS_OK;
	listener(user_tag,completion_status,(SIM_SI_HANDLE) 5);

	// End of After code

	return SIM_SI_STATUS_OK;
}


/* eyaron: this is how the generated code should look like after adding async/before&after support to stubs.
SYSTEM_STATUS SIM_SI_ClientSession_Create(SIM_SI_RETRIEVAL_LISTENER listener, SIM_SI_TAG user_tag, SIM_SI_REQUEST_HANDLE *request)
{
	void *returnVal;
	void *pParams, **ppParams;
	char *fmt;
	int dimension, unit_size, i;
	// async out
	SYSTEM_STATUS completion_status;
	// end of async out
	LOG("entering stub %s", __FUNCTION__);

	if (request) {
		getStubOutParam((char *)__FUNCTION__,"request", &pParams, &dimension, &unit_size, &fmt);
		ppParams = (void **)pParams;
		for (i = 0; i < dimension; i++) {
			int field_size, struct_size, offset;
			char tmp[64];
			char *f;

			memcpy(&request[i], ppParams[i], unit_size);
			getTypeProperties("SIM_SI_REQUEST_HANDLE", NULL, &field_size, &struct_size, &f, &offset);
			LOG("instance %d of request has value : ", i);
			LOG(f, request[i]);
		}
	}

	getStubReturnVal((char *)__FUNCTION__, &returnVal);

	// After code

	// - for extra cov
	completion_status = SIM_SI_STATUS_FAILED;
	listener(user_tag,completion_status,(SIM_SI_HANDLE) 5);

	// - vanilla case
	completion_status = SIM_SI_STATUS_OK;
	listener(user_tag,completion_status,(SIM_SI_HANDLE) 5);
	
	// - for extra cov
	completion_status = SIM_SI_STATUS_OK;
	listener(user_tag,completion_status,(SIM_SI_HANDLE) 5);

	// End of After code

	LOG("\treturn status is %#x:",  *((SYSTEM_STATUS *)returnVal));

	return *((SYSTEM_STATUS *)returnVal);
}
*/

SYSTEM_STATUS SIM_SI_Dbase_CreateServiceList(SIM_SI_DBASE_HANDLE handle, SIM_SI_FROM data_source, SIM_SI_NETWORK_INTERFACE_ID network_interface_id, uint32_t no_of_filters, SIM_SI_SERVICE_FILTER *filters, SIM_SI_SORT_SERVICES_BY order, SIM_SI_LIST_CREATE_LISTENER create_listener, SIM_SI_LIST_CHANGE_LISTENER change_listener, SIM_SI_TAG user_tag, SIM_SI_REQUEST_HANDLE *request)
{
	// async out
	SYSTEM_STATUS completion_status=SIM_SI_STATUS_OK;	
	// end of async out

	*request=(SIM_SI_REQUEST_HANDLE)5;
	
	// After code

	// - for extra cov
	completion_status=SIM_SI_STATUS_FAILED;
	create_listener(user_tag, completion_status, handle); //user_tag must be gigo-real (checked in mwds), handle isn't real

	// - vanilla case
	completion_status=SIM_SI_STATUS_OK;
	create_listener(user_tag, completion_status, handle); //user_tag must be gigo-real (checked in mwds), handle isn't real
	
	// - for extra cov
	completion_status=SIM_SI_STATUS_OK;
	create_listener(user_tag, completion_status, handle); //user_tag must be gigo-real (checked in mwds), handle isn't real
	
	
	// End of After code

	return SIM_SI_STATUS_OK;
}

/* eyaron: this is how the generated code should look like after adding async/before&after support to stubs.
SYSTEM_STATUS SIM_SI_Dbase_CreateServiceList(SIM_SI_DBASE_HANDLE handle, SIM_SI_FROM data_source, SIM_SI_NETWORK_INTERFACE_ID network_interface_id, uint32_t no_of_filters, SIM_SI_SERVICE_FILTER *filters, SIM_SI_SORT_SERVICES_BY order, SIM_SI_LIST_CREATE_LISTENER create_listener, SIM_SI_LIST_CHANGE_LISTENER change_listener, SIM_SI_TAG user_tag, SIM_SI_REQUEST_HANDLE *request)
{
	void *returnVal;
	void *pParams, **ppParams;
	char *fmt;
	int dimension, unit_size, i;
	// async out
	SYSTEM_STATUS completion_status=SIM_SI_STATUS_OK;
	// end of async out
	LOG("entering stub %s", __FUNCTION__);

	if (request) {
		getStubOutParam((char *)__FUNCTION__,"request", &pParams, &dimension, &unit_size, &fmt);
		ppParams = (void **)pParams;
		for (i = 0; i < dimension; i++) {
			int field_size, struct_size, offset;
			char tmp[64];
			char *f;

			memcpy(&request[i], ppParams[i], unit_size);
			getTypeProperties("SIM_SI_REQUEST_HANDLE", NULL, &field_size, &struct_size, &f, &offset);
			LOG("instance %d of request has value : ", i);
			LOG(f, request[i]);
		}
	}

	getStubReturnVal((char *)__FUNCTION__, &returnVal);
	
	// After code
	create_listener(user_tag, completion_status, handle); //user_tag must be gigo-real (checked in mwds), handle isn't real
	// End of After code

	LOG("\treturn status is %#x:",  *((SYSTEM_STATUS *)returnVal));

	return *((SYSTEM_STATUS *)returnVal);
}
*/

static PREFS_API_SyncStateListener s_prefs_ps_cb;
SYSTEM_STATUS PREFS_API_RegisterSyncStateListener(PREFS_API_SyncStateListener Listener, uint32_t UserTag, PREFS_API_ListenerHandle* Handle)
{
	s_prefs_ps_cb = Listener;
	return PREFS_API_STATUS_OK;
}

static PREFS_API_TERMINAL_HdmiStateListener s_prefs_hdmi_cb;
SYSTEM_STATUS PREFS_API_TERMINAL_RegisterHdmiStateListener(
	PREFS_API_TerminalHandle l_terminal_handle, PREFS_API_TERMINAL_HdmiStateListener hdmi_state_listener, uint32_t user_tag)
{
	s_prefs_hdmi_cb = hdmi_state_listener;
	return PREFS_API_STATUS_OK;
}

static RNC_CFG_LISTENER_CB s_rnc_cb;
RNC_CFG_STAT RNC_CFG_RegisterEventListener(RNC_CFG_LISTENER_CB cb, uint32_t prv_data, RNC_CFG_LISTENER_H *listener_h)
{
	s_rnc_cb = cb;
	return RNC_CFG_STATUS_OK;
}

static SPM_API_Network_SACErrorListener s_spm_sac_cb;
SYSTEM_STATUS SPM_API_Network_RegisterSACErrorListener(SPM_API_Network_SACErrorListener listener,
													   uint32_t user_tag,
													   SPM_API_Network_ListenerHandle *handle)
{
	s_spm_sac_cb = listener;
	return SPM_API_STATUS_OK;
}

static SPM_API_Network_PSConnectivityListener  s_spm_ps_cb;
SYSTEM_STATUS SPM_API_Network_RegisterPSConnectivityListener(SPM_API_Network_PSConnectivityListener listener,
														   uint32_t user_tag,
														   SPM_API_Network_ListenerHandle *handle)
{
	s_spm_ps_cb = listener;
	return SPM_API_STATUS_OK;
}

static SPM_API_Network_SDMSStatusListener s_spm_sdms_cb;
SYSTEM_STATUS SPM_API_Network_RegisterSDMSErrorListener(SPM_API_Network_SDMSStatusListener listener,  uint32_t user_tag, SPM_API_Network_ListenerHandle *listenerHandle)
{
    s_spm_sdms_cb = listener;
    return SPM_API_STATUS_OK;
}
static CMDC_API_MonitorErrorCallback s_cmdc_cb; 
SYSTEM_STATUS CMDC_API_SetErrorMonitorCallback(CMDC_API_MonitorErrorCallback monitorErrCallback)
{
	s_cmdc_cb = monitorErrCallback;
	return CMDC_API_STATUS_OK;
}

static CMDC_HEP_API_MonitorErrorCallback s_hep_cmdc_cb; 
SYSTEM_STATUS CMDC_HEP_API_SetErrorMonitorCallback(CMDC_HEP_API_MonitorErrorCallback monitorErrCallback)
{
	s_hep_cmdc_cb = monitorErrCallback;
	return CMDC_API_STATUS_OK;
}

static SPM_API_FrontEnd_FrontEndStateListener s_spm_fe_cb;
SYSTEM_STATUS SPM_API_FrontEnd_RegisterAllFrontEndStateListener(SPM_API_FrontEnd_FrontEndStateListener listener, uint32_t user_tag, SPM_API_FrontEnd_ListenerHandle *spm_handle)
{
	s_spm_fe_cb = listener;
	return SPM_API_STATUS_OK;
}

static PREFS_API_SystemStateListener s_prefs_state_cb;
SYSTEM_STATUS PREFS_API_RegisterSystemStateListener(PREFS_API_SystemStateListener l_my_listener,uint32_t user_tag,PREFS_API_ListenerHandle *l_my_handle)
{
	s_prefs_state_cb = l_my_listener;
	return PREFS_API_STATUS_OK;
}

static OFS_API_ObjectUriError s_ofs_cb;
static uint8_t* s_ofs_cb_param2;
SYSTEM_STATUS OFS_API_StartMonitoringURI (const uint8_t* uri, OFS_API_ObjectUriError callback)
{
	s_ofs_cb = callback;
	s_ofs_cb_param2 = uri;
	return OFS_API_STATUS_OK;
}

void callPANCB(int cbID, int* params)
{
	PREFS_API_SyncInfo i;
	switch(cbID)
	{
		case 0: s_rnc_cb(0U, params[0], NULL, 0U);break;
		case 1: s_spm_sac_cb((SPM_API_Network_SACStatus)params[0], 0U);break;
		case 2: s_cmdc_cb(NULL, params[0], NULL);break;
		case 3: s_spm_ps_cb((SPM_API_Network_SACStatus)params[0], 0U);break;
		case 4: s_prefs_hdmi_cb(params[0], 0U);break;
		case 5: s_spm_fe_cb((SPM_API_FrontEnd_Types)params[0],
							(SPM_API_FrontEnd_SignalStatus_Types)params[1],
							(SPM_API_FrontEnd_Job_Type)params[2],
							0U); break;
		case 6: s_prefs_state_cb((PREFS_API_SystemStateNotification)params[0], 0U);break;
		case 7: s_prefs_ps_cb((PREFS_API_SyncState)params[0], i, 0U);break;
        case 8: s_spm_sdms_cb((SPM_API_Network_SDMSStatus)params[0], 0U);break;
		case 9: s_ofs_cb((OFS_API_ObjectHandle)params[0], s_ofs_cb_param2, OFS_API_STATUS_NOT_FOUND);break;
                case 10: s_hep_cmdc_cb(NULL, params[0], NULL);break;

	}
}

static struct {
	UAM_CALLBACK_FUNC func;
	UAM_API_DATA_CLIENTS_MSG msg;
} uamCBs[] = {
{ .msg=UAM_API_DATA_CLIENTS_MSG_OSDS},
{ .msg=UAM_API_DATA_CLIENTS_MSG_RECORDING},
{ .msg=UAM_API_DATA_CLIENTS_MSG_VOD},
{ .msg=UAM_API_DATA_CLIENTS_MSG_SYSTEM_FAILURES},
};

SYSTEM_STATUS  UAM_API_RegisterClient(unsigned char*			client_id,
									  UAM_CALLBACK_FUNC*		callback_func,
									  UAM_API_DATA_CLIENTS_MSG  client_params )
{
	int i;
	for (i=0; i<sizeof(uamCBs)/sizeof(uamCBs[0]); i++)
	{
		if (uamCBs[i].msg==client_params)
		{
			uamCBs[i].func = callback_func;
			return i;
		}
	}
	return UAM_API_STATUS_OK;
}

struct {
int *des_name;
unsigned short *des_len;
char **des_data;
int i;
int len;
} uam_data;

void raiseUAMEvent(uint32_t msg_type, int event, int len, int * des_name, unsigned short* des_len, char ** des_data)
{
	uam_data.des_name=des_name;
	uam_data.des_len=des_len;
	uam_data.des_data=des_data;
	uam_data.len=len;
	uam_data.i=0;
	int i;
	for (i=0; i<sizeof(uamCBs)/sizeof(uamCBs[0]); i++)
	{
		if (uamCBs[i].msg==(UAM_API_DATA_CLIENTS_MSG)msg_type)
		{
			uamCBs[i].func(0U, event);
			return;
		}
	}
}

SYSTEM_STATUS UAM_API_ParamData_ReadDescriptor(UAM_API_PARAM_DATA_HANDLE paramDataHandle, UAM_API_DESCRIPTOR_NAME *des_name, 
											   unsigned short *des_len, char **des_data)
{
	static char my_des_data[256];
	if (uam_data.i>=uam_data.len)
	{
	return UAM_API_STATUS_END_OF_PAYLOAD;
	}
//	*des_data = uam_data.des_data[uam_data.i];
	*des_name = uam_data.des_name[uam_data.i]; 
	*des_len = uam_data.des_len[uam_data.i];
	memcpy(my_des_data, uam_data.des_data[uam_data.i], *des_len);
	my_des_data[*des_len]='q';
	my_des_data[*des_len+1]=0;
	*des_data=my_des_data;
	uam_data.i++;
	return UAM_API_STATUS_OK;
}

static NCM_PortMapping_t s_portMapping;
static NCM_SESSION_Listener_t s_listener;

#define NCM_STUB_MAX_SESSIONS (10U)
#define NCM_STUB_MAX_EVENTS (10U)

typedef struct NcmStubRegisteredEvents_tag{
	NCM_SESSION_Event_t events[NCM_STUB_MAX_EVENTS];
	uint32_t count;
}NcmStubRegisteredEvents_t;

static struct NcmStubSessions_tag{
	NCM_SESSION_Listener_t	listener;
	NcmStubRegisteredEvents_t events;
} NcmStubSessions[NCM_STUB_MAX_SESSIONS];

static struct NcmStubPortMappingData_tag{
    NCM_SESSION_Handle_t sessionHandle;
    NCM_PortMapping_Handle_t portMappingHandle;
    int holdPortMapping;
} NcmStubPortMappingData = { .holdPortMapping = 0 };

static int NCM_Counter = 0;

SYSTEM_STATUS NCM_Init(void)
{
    DEBUG_LOG("NCM_Counter : %d", NCM_Counter);
    if (NCM_Counter <= 0)
    {
        memset(NcmStubSessions, 0, sizeof(NcmStubSessions));
    }
    NCM_Counter++;
    return NCM_STATUS_OK;
}

SYSTEM_STATUS NCM_Term(void)
{
    NCM_Counter--;
    return NCM_STATUS_OK;
}


SYSTEM_STATUS NCM_SESSION_CreateSession(
		NCM_SESSION_Handle_t	* sessionHandle,
		NCM_SESSION_Listener_t	sListener,
		void					* sUserContext)
{
	SYSTEM_STATUS st = NCM_STATUS_FAILURE;
	int i;
	for(i = 0 ; i < NCM_STUB_MAX_SESSIONS ; ++i)
	{
		if(NULL == NcmStubSessions[i].listener){
			NcmStubSessions[i].listener = sListener;
			NcmStubSessions[i].events.count = 0U;
			*sessionHandle = i+1;
			st = NCM_STATUS_OK;
                        break;
		}
	}
	return st;
}

SYSTEM_STATUS NCM_SESSION_MonitorEvents(
		NCM_SESSION_Handle_t		sessionHandle,
		const NCM_SESSION_Event_t   * sEvents,
		uint32_t					sNumEvents)
{
	SYSTEM_STATUS st = NCM_STATUS_OK;
	NcmStubRegisteredEvents_t *ev = &NcmStubSessions[sessionHandle - 1].events;
	if(NCM_SESSION_EVENT_TYPE_NONE == sEvents[0].events){
		ev->count = 0U;
	}
	else if(sNumEvents + ev->count > NCM_STUB_MAX_EVENTS){
	st = NCM_STATUS_FAILURE;
	}
	else{
	memcpy(&ev->events[ev->count], sEvents, sizeof(sEvents[0])*sNumEvents);
	ev->count += sNumEvents;
	}
    return st;
}

SYSTEM_STATUS NCM_PORTMAPPING_AddEntry(NCM_SESSION_Handle_t	sessionHandle,
						const NCM_PortMapping_t * portMapping,
						NCM_PortMapping_Handle_t * portMappingHandle)
{
    SYSTEM_STATUS status = NCM_STATUS_OK;
    s_portMapping = *portMapping;
    s_portMapping.externalPort = s_portMapping.internalPort;
    *portMappingHandle = 117U;
    strcpy(s_portMapping.ifName, "defaultGW");
    PAN_TEST_UTILS_get_ip_struct(SIOCGIFADDR, "eth0", &((struct sockaddr_in*)&s_portMapping.externalAddress)->sin_addr);
    NcmStubPortMappingData.sessionHandle = sessionHandle;
    NcmStubPortMappingData.portMappingHandle = *portMappingHandle;
    if (!NcmStubPortMappingData.holdPortMapping){
	STUBS_ResumePortMapping();
    }

    return status;
}

SYSTEM_STATUS NCM_PORTMAPPING_DeleteEntryByHandle(NCM_SESSION_Handle_t	sessionHandle,
						  NCM_PortMapping_Handle_t portMappingHandle)
{
    return NCM_STATUS_OK;
}

SYSTEM_STATUS NCM_PORTMAPPING_GetEntryByHandle(
						NCM_SESSION_Handle_t	 sessionHandle,
						NCM_PortMapping_Handle_t portMappingHandle,
						NCM_PortMapping_t	  * portMapping)
{
	*portMapping = s_portMapping;
	return NCM_STATUS_OK;
}

SYSTEM_STATUS NCM_SESSION_DestroySession(NCM_SESSION_Handle_t  sessionHandle){
	NcmStubSessions[sessionHandle-1].listener = NULL;
	return NCM_STATUS_OK;
}

void STUBS_HoldPortMapping(void){
    NcmStubPortMappingData.holdPortMapping = 1;
}
void STUBS_ResumePortMapping(void){
    NCM_SESSION_Event_t ev;

    ev.events = NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED;
    ev.ncm_event_u.portMappingHandle = NcmStubPortMappingData.portMappingHandle;
    if (NcmStubSessions[NcmStubPortMappingData.sessionHandle-1].listener != NULL)
    {
        NcmStubSessions[NcmStubPortMappingData.sessionHandle-1].listener(NcmStubPortMappingData.sessionHandle, &ev, NULL);
        NcmStubPortMappingData.holdPortMapping = 0;
    }
    else
    {
        DEBUG_LOG("RESUME PORT MAPPING NULL POINTER");
    }
}

SYSTEM_STATUS GFX_INPUT_EVENTBUFFER_CreateFromDevices (uint32_t aDeviceTypeMask, GFX_INPUT_EventBufferHandle *anEventBuffer)
{
	*anEventBuffer = (GFX_INPUT_EventBufferHandle) 4U;
	return GFX_INPUT_STATUS_OK;
}
SYSTEM_STATUS GFX_INPUT_EVENTBUFFER_Destroy (GFX_INPUT_EventBufferHandle anEventBuffer)
{
	assert(anEventBuffer==4U);
	return GFX_INPUT_STATUS_OK;
}

SYSTEM_STATUS GFX_INPUT_EVENTBUFFER_GetEvent (GFX_INPUT_EventBufferHandle  anEventBuffer, GFX_INPUT_Event *anEvent)
{
	SYSTEM_STATUS rv = GFX_INPUT_STATUS_NOEVENT;
	if (gfx_events_counter--)
	{
		anEvent->type = GFX_INPUT_KEYPRESS;
		/* only the last event will have the correct keycode, to verify panorama takes the last */
		anEvent->key_code = (gfx_events_counter) ? 0U : gfx_event_keycode;
		rv = GFX_INPUT_STATUS_OK;
	}
	return rv;
}

SYSTEM_STATUS SPM_API_Network_GetNetworkConnConfV46(SPM_API_Network_ConnectivityType type, SPM_API_Network_ConnConfV46 *network_conf)
{
	SPM_API_Network_V4 v = { true, SPM_API_NETWORK_CONFIGV4_DHCP, { 1073954570 } , 24, { 4261625610 }};
	network_conf->sin_family = AF_INET;
	network_conf->family.v4 = v;
	uint32_t dns[] = {1073954570, 1073954572}; 
	memcpy(&(network_conf->dns_servers[0]),&dns[0], sizeof(dns[0]));
	memcpy(&(network_conf->dns_servers[1]),&dns[1], sizeof(dns[0]));
	return SPM_API_STATUS_OK;
}

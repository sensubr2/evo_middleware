/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP Panorama porting layer
	Created		: 02/03/2010
******************************************************************************/
#ifdef _PANORAMA_

#include <stdlib.h>
#include "ber.h"
#include "snmp_init.h"
#include "snmp_data_m.h"
#include "snmp_pack_struct.h"
#include "snmp_platf_abs.h"
#include "snmp_os_abs.h"
#include "snmp_conf.h"
#include "snmp_time.h"
#include "snmp_main.h"
#include "utils.h"
#include "util_trace.h"
#include "util_str.h"
#include "util_rnd.h"
#include "dcf.h"
#include "pan_mt.h"
#include "panos.h"
#include "pan_params.h"
#include "sampler.h"

static PAN_MT_DELAYED_CALL_H s_delay_trap_handler = 0;
static PAN_MT_DELAYED_CALL_H s_delay_conf_file_handler = 0;
static DCF_TRAP_h 		 s_trap_handler = 0;
static char			s_is_first_trap = TRUE;
static char			s_send_reason[20];
static DCF_TRAP_h s_boot_trap_H = DCF_TRAP_NULL;
static char			s_snmp_enabled = FALSE;
static uint32_t		s_error_code = PAN_PARAM_ERR_UNDEF;
static const char*	s_error_desc = NULL;
static char			s_boot_seq = 1;
static int			s_current_trap_type;
static bool			s_suppress_failed_params = false;

static int 	periodic_trap 	(void);
static void threshold_trap  (DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH);
static const char* getErrDesc(int code);
static void boot_trap(DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH);

struct threshold_map {
	char 	snmp_th_op;
	char 	pan_th_op;
};

struct threshold_map 	threshold_map_tab[] = {
//	SNMP op						Panorama op
	{OP_DO_NOT_CARE,			DCF_THRESHOLD_RELATION_UNDEF	},
	{OP_EQUAL,					DCF_THRESHOLD_RELATION_EQ	},
	{OP_NOT_EQUAL,				DCF_THRESHOLD_RELATION_NE	},
	{OP_GREATER_THAN,			DCF_THRESHOLD_RELATION_GT	},
	{OP_LESS_THAN,				DCF_THRESHOLD_RELATION_LT	},
	{OP_GREATER_OR_EQUAL,		DCF_THRESHOLD_RELATION_GE	},
	{OP_LESS_OR_EQUAL,			DCF_THRESHOLD_RELATION_LE	},
	{OP_END_ENUM, 				DCF_THRESHOLD_RELATION_LAST	}
};

/************************************************************************/
/* VF Project DS														*/
/************************************************************************/

static SAMPLER_PARAM_TUPLE samplerSchema[] = {
	{PAN_PARAM_U_FPS_CURRENT, NULL},
	{PAN_PARAM_U_VIDEO_DEC_ERRORS_10S_CURRENT, NULL},
	{PAN_PARAM_U_VIDEO_DEC_ERRORS_60S_CURRENT, NULL},
	{PAN_PARAM_U_CPU_USAGE_CURRENT, NULL},
	{PAN_PARAM_U_MEM_USAGE_CURRENT, NULL},
	{PAN_PARAM_U_VIDEO_BUFFER_LEVEL_CURRENT, NULL},
	{PAN_PARAM_U_AUDIO_BUFFER_LEVEL_CURRENT, NULL},
	{PAN_PARAM_U_CONTINUITY_COUNT_ERROR_CURRENT, NULL},
	{PAN_PARAM_NULL, 0}
};

struct VF_AGG_PARAM_MAP{
	struct VF_AGG_PARAM_MAP_ENTRY{
		PAN_PARAM minParam;
		PAN_PARAM maxParam;
		PAN_PARAM avgParam;
	} entries[sizeof(samplerSchema)/sizeof(samplerSchema[0])];
	SAMPLER_h sampler;
};

static int VFDS_Init(void);
static void VFDS_Term(void);
static int VFDS_InitSamplerMap(struct VF_AGG_PARAM_MAP *pSamplerMap);
static SYSTEM_STATUS VFDS_GetParamVal(PAN_PARAM param, PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal);
static SYSTEM_STATUS VFDS_SetParamVal(PAN_PARAM param, PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal);
static PAN_DATATYPE_t VFDS_getParamType(PAN_PARAM param);
static const char* VFDS_getParamName(PAN_PARAM param);
static void VFDS_InitSamplerCfg(void);

static DCF_DS vfDs = {
	.getParamVal=VFDS_GetParamVal,
	.setParamVal=VFDS_SetParamVal,
	.getParamType=VFDS_getParamType,
	.getParamName=VFDS_getParamName
};

const DCF_DS *pProjDs = &vfDs;

static struct VF_AGG_PARAM_MAP longSampler = {.sampler = SAMPLER_NULL_h};
static struct VF_AGG_PARAM_MAP shortSampler = {.sampler = SAMPLER_NULL_h};

static struct VFDS_SAMPLER_CFG{
	int shortCapacity;
	int shortInterval;
	int longCapacity;
	int longInterval;
} vfdsSamplerCfg;

/******************************************************************************
 * Panorama RPA API
 *****************************************************************************/

/**
 * @brief Function called by Panorama to initialize the agent
 */
SYSTEM_STATUS 	SNMP_RPA_Init	(){

	/* define this static to be available for the rest of the run */
	static char snmp_cfg[64];
	uint32_t i;
	SYSTEM_STATUS stat;

	/* look for file in init attribs */
	for (i = 0U ; i < g_init_attrib.numAttr ; i++)
	{
		if(!strcmp(g_init_attrib.attr[i].name, "snmp_cfg"))
		{
			strcpy(snmp_cfg, g_init_attrib.attr[i].value);
			snmp_cfg_file = snmp_cfg;
			TRACE(TRACE_INFO, __FILE__, __LINE__, "Setting %s as SNMP config file found in init attrib",
				snmp_cfg_file);
			break;
		}
	}

	/* try to read from PANO's cfg file */
	if(snmp_cfg_file == NULL)
	{
		uint32_t snmp_cfg_l = sizeof(snmp_cfg);
		stat = SYSTEMCONFIG_GetStringValue(g_cfg_file_h, "SNMP", "cfg_file", &snmp_cfg_l, snmp_cfg);

		if(SYSTEMCONFIG_STATUS_OK == stat)
		{
			snmp_cfg_file = snmp_cfg;
			TRACE(TRACE_INFO, __FILE__, __LINE__, "Setting %s as SNMP config file found in PANO's cfg",
				snmp_cfg_file);
		}
	}

	stat = SYSTEMCONFIG_GetBooleanValue(g_cfg_file_h, "SNMP", "suppress_failed_params", &s_suppress_failed_params);
	if(SYSTEMCONFIG_STATUS_OK == stat)
	{
		TRACE(TRACE_INFO, __FILE__, __LINE__, "from config file s_suppress_failed_params=%d", s_suppress_failed_params);
	}
	else {
			TRACE(TRACE_INFO, __FILE__, __LINE__, "s_suppress_failed_params by default set to false", s_suppress_failed_params);
			s_suppress_failed_params = false;
		}

	if (snmp_init() != 0){
		TRACE(TRACE_FATAL, __FILE__, __LINE__, "Failed to initialize SNMP agent. Aborting!");
		return -1;
	}

	PAN_CONF_SetDefaultPullInterval(snmp_conf_get_qual_threshold_interval());

	if(DCF_TRAP_New(boot_trap, &s_boot_trap_H) == PAN_STATUS_OK)
	{
		DCF_TRAP_AddValChangeListener(s_boot_trap_H, PAN_PARAM_U_ERROR_CODE, NULL);
	}

	return 0;
}

/**
 * @brief Function used by Panorama to inform of a user-generated trigger
 */
void SNMP_RPA_NotifyConReq(void *data){
	snmp_struct_send_trap(TRAP_USER);
}
/******************************************************************************
*******************************************************************************
 * Code calling Panorama functions
 ******************************************************************************
******************************************************************************/

/******************************************************************************
 * Public functions
 *****************************************************************************/
/**
 * @brief Operations to be exectued before sending a trap
 * @param [in] trap_type type of trap
 */
void snmp_platf_pre_trap_ops(int trap_type){
	switch(trap_type)
	{
	case TRAP_USER: strcpy(s_send_reason, "manual"); break;
	case TRAP_THRESHOLD: strcpy(s_send_reason, "threshold"); break;
	case TRAP_PERIODIC: strcpy(s_send_reason, "interval"); break;
	case TRAP_BOOT: strcpy(s_send_reason, "boot"); break;
	default: strcpy(s_send_reason, "unknown");
	}
	s_current_trap_type = trap_type;
}

/**
 * @brief Operations to be executed after sending a trap
 * @param [in] trap_type type of trap
 */
void snmp_platf_post_trap_ops(int trap_type){
	s_error_code = PAN_PARAM_ERR_UNDEF;
	s_error_desc = NULL;
}

/**
 * @brief Operations to be executed before parsing the agent's config file
 */
void snmp_platf_pre_conf_file_parse (){
	// delete current triggers
	if (s_trap_handler){
		DCF_TRAP_Delete(s_trap_handler);
		s_trap_handler = 0;
	}

	if(s_delay_trap_handler)
	{
		PAN_MT_DelayedCallCancel(s_delay_trap_handler);
	}

	DCF_DisableAutoPulling();
}

/**
 * @brief Operations to be executed after parsing the agent's config file
 */
void snmp_platf_post_conf_file_parse () {
	int delay;

	if(init_dest_host())
	{
		s_snmp_enabled = FALSE;
	}
	else
	{
		s_snmp_enabled = TRUE;
	}

	if(s_snmp_enabled)
	{
		DCF_EnableAutoPulling();

		if(snmp_conf_get_qual_threshold_interval() >= 10)
		{
			VFDS_Init();
		}

		delay = snmp_conf_get_periodic_trap_interval() * 60 * 1000;
		if(delay)
		{
			delay = delay * rnd_generate_nb(100) / 100;
			TRACE(TRACE_DEBUG, __FILE__, __LINE__, "snmp_platf_post_conf_file_parse: first trap delay %d s", delay/1000);
			PAN_MT_DelayedCallByRef(periodic_trap, NULL, delay, &s_delay_trap_handler);
		}
		else
		{
			TRACE(TRACE_WARN, __FILE__, __LINE__, "periodic interval is zero - disabled");
		}
	}
	else
	{
		VFDS_Term();
	}

	// convert from hours to milliseconds
	delay = snmp_conf_get_read_file_interval() * 3600 * 1000;
	TRACE(TRACE_DEBUG, __FILE__, __LINE__, "Conf file read scheduled in %d h", snmp_conf_get_read_file_interval());
	// TODO commented for testing with stubs, remove comment on next line when integrating with Panorama
	PAN_MT_DelayedCallByRef(snmp_conf_parse_file, NULL, delay, &s_delay_conf_file_handler);
}

/**
 * @brief Inform Panorama of a threshold
 */
int snmp_platf_set_threshold(int param_id, int index, char op, int threshold_val){
	int		i;
	PAN_PARAM_VAL	param_val;

	if (s_trap_handler == 0){
		DCF_TRAP_New(threshold_trap, &s_trap_handler);
	}

	param_val.uint32 = (unsigned)threshold_val;
	for (i=0; threshold_map_tab[i].snmp_th_op != OP_END_ENUM; i++){
		if (threshold_map_tab[i].snmp_th_op == op){
			op = threshold_map_tab[i].pan_th_op;
			break;
		}
	}
	TRACE(TRACE_DEBUG, __FILE__, __LINE__, "snmp_platf_set_threshold param_index=%u, param_id=%u",
		param_id, snmp_data_m_oid_get_param_id(param_id));

	DCF_TRAP_AddThresholdConstraint(s_trap_handler, snmp_data_m_oid_get_param_id(param_id), 0, op, &param_val);
	return 0;
}

/**
 * @brief Extracts one parameter
 * @param [in] param_id parameter identifier
 * @param [out] buf buffer to store the parameter's value
 * @param [in] buf_size effective (excluding nul termination) maximum size of dest buffer
 * @return 0 if value extracted successfully, -1 otherwise
 */
int snmp_platf_get_param_value(int param_id, char* buf, size_t buf_max_size){
	int 			rc;
	PAN_PARAM_VAL 	param_val;
	char			data_type;
	char			param_val_str [PAN_PARAM_MAX_STRLEN];
	SYSTEM_STATUS	dcfStat = PAN_STATUS_OK;

	param_val.string = param_val_str;

	dcfStat = DCF_GetParamVal (snmp_data_m_oid_get_param_id(param_id), 0, &param_val);
	if(s_suppress_failed_params && (dcfStat != PAN_STATUS_OK))
	{
		return -1;
	}

	//check the parameter's data type
	data_type = snmp_data_m_get_data_type(param_id);
	switch (data_type){
		case BER_INTEGER :
			if(dcfStat != PAN_STATUS_OK){
				param_val.int32 = -1;
			}
			sprintf(buf, "%d", param_val.int32);

			break;
		case BER_OCTET_STR :
			if(dcfStat != PAN_STATUS_OK){
				param_val.string[0] = '\0';
			}
			str_nul_term_strncpy(buf, param_val.string, buf_max_size);
			break;
		default:
			TRACE(TRACE_WARN, __FILE__, __LINE__, "Received parameter with unrecognized data type. Ignoring");
			return -1;
	}
	return 0;
}

/**
 * @brief Sets the threshold interval (seconds) in Panorama
 */
void snmp_platf_set_threshold_interval(int interval){
	PAN_CONF_SetDefaultPullInterval(interval);
}

int snmp_platf_is_trap_allowed (int trap_type){
	int rv = 1;
	if(!s_snmp_enabled){
		TRACE(TRACE_ERROR, __FILE__, __LINE__, "traps are disabled");
		rv = 0;
	}
	else if(s_boot_seq && (trap_type != TRAP_BOOT))
	{
		TRACE(TRACE_ERROR, __FILE__, __LINE__, "traps are disabled during boot sequence");
		rv = 0;
	}
	else if (trap_type == TRAP_THRESHOLD && !snmp_time_allow_trap()){
		rv = 0;
	}
	return rv;
}

/******************************************************************************
 * Private functions
 *****************************************************************************/

/**
 * @brief Callback invoked when a periodic trap has to be sent
 */
static int periodic_trap(){
	int delay = snmp_conf_get_periodic_trap_interval() * 60 * 1000;
	snmp_struct_send_trap(TRAP_PERIODIC);
	SAMPLER_Wipe(longSampler.sampler);
	TRACE(TRACE_DEBUG, __FILE__, __LINE__, "Periodic trap scheduled in %d s", delay/1000);
	PAN_MT_DelayedCallByRef(periodic_trap, NULL, delay, &s_delay_trap_handler);
	return 0;
}

/**
 * @brief Callback invoked by Panorama when a threshold is crossed
 */
static void 	threshold_trap  (DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH){
	PAN_PARAM param = DCF_TRAP_EVENT_GetParam(eventH);
	static char thresholdDesc[100];
	int oid2i = 0;
	int paramIdx = snmp_data_m_oid_get_param_index(param);
	char *tmp, *suffix = NULL;

	if(paramIdx < 0)
	{
		TRACE(TRACE_ERROR, __FILE__, __LINE__, "threshold on param=%u could not be resolved", param);
	}
	else
	{
		for(tmp = snmp_data_m_get_oid(paramIdx); *tmp != '\0' ; tmp++)
		{
		if(*tmp == '.'){suffix = tmp+1;}
		}

		if(suffix){
		oid2i = atoi(suffix);
		}
		s_error_code = 1000 + oid2i;
		TRACE(TRACE_ERROR, __FILE__, __LINE__, "found error code is %d", s_error_code);
		sprintf(thresholdDesc, "Threshold %s_1 crossed", snmp_data_m_get_name(paramIdx));
		s_error_desc = thresholdDesc;
	}
	snmp_struct_send_trap(TRAP_THRESHOLD);
}

static const char* getErrDesc(int code)
{
	const char *errStr;
	static char unknown[32];
	switch(code)
	{
	case PAN_PARAM_ERR_UNDEF						: errStr = "OK / No error"; break;
	case PAN_PARAM_ERR_GENERAL_FAILURE				: errStr = "Failure (general)"; break;
	case PAN_PARAM_ERR_PING_DNS_FAILED				: errStr = "Ping DNS failed"; break;
	case PAN_PARAM_ERR_CANNOT_RESOLVE_MW_SERVER		: errStr = "Resolve middleware server DNS failed"; break;
	case PAN_PARAM_ERR_PING_NDS_FAILED				: errStr = "Ping nds.tv.vodafone.de failed"; break;
	case PAN_PARAM_ERR_CANNOT_RESOLVE_NDS1_NDS2		: errStr = "Resolve nds1.tv.Vodafone.de and nds2.tv.Vodafone.de failed"; break;
	case PAN_PARAM_ERR_PING_ACTIVE_NDS_SRV_FAILED	: errStr = "Ping active NDS server failed"; break;
	case PAN_PARAM_ERR_HTTP_REQ_FAILED				: errStr = "HTTP request to middleware server failed"; break;
	case PAN_PARAM_ERR_INTERNAL						: errStr = "Internal Error"; break;
	case PAN_PARAM_ERR_MCAST_STREAM_UNAVAILABLE		: errStr = "Upgrade multicast stream not available"; break;
	case PAN_PARAM_ERR_WRONG_FW_SIGNATURE			: errStr = "Upgrade firmware signature is wrong"; break;
	case PAN_PARAM_ERR_VIDEO_UNAVAILABLE			: errStr = "No video available"; break;
	case PAN_PARAM_ERR_ETH_10MBPS					: errStr = "Ethernet link at 10Mbps instead of 100Mbps"; break;
	default:
		sprintf(unknown, "UNKNOWN(%d)", code);
		errStr = unknown;
	}
	return errStr;
}

static void boot_trap(DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH)
{
	PAN_PARAM_VAL val;
	s_error_code = DCF_TRAP_EVENT_GetParamVal(eventH)->uint32;
	if(!s_error_code)
	{
		s_boot_seq = 0;
		DCF_TRAP_Delete(trapH);
	}
	else
	{
		snmp_struct_send_trap(TRAP_BOOT);
	}
}

/******************************************************************************
 * Panorama implementation of the OS abstraction layer
 *****************************************************************************/

/**
 * @brief Panorama implementation of malloc
 */
void* abs_malloc (size_t size){
	return MEMMAN_API_AllocStaticP(g_pan_mem_pool_handle, size);
}

/**
 * @brief Panorama implementation of free
 */
void abs_free (void* ptr){
	MEMMAN_API_FreeStaticP(g_pan_mem_pool_handle, ptr);
}

static int VFDS_Init(void)
{
	int rv = 0;

	VFDS_Term();

	VFDS_InitSamplerCfg();

	if(vfdsSamplerCfg.longCapacity > 0)
	{
		longSampler.sampler = SAMPLER_New("sampler", samplerSchema, vfdsSamplerCfg.longCapacity, vfdsSamplerCfg.longInterval);
		if(longSampler.sampler == SAMPLER_NULL_h){
			rv=-1;
		}
		else
		{
			rv = VFDS_InitSamplerMap(&longSampler);
		}
	}

	if(!rv && (vfdsSamplerCfg.shortCapacity > 0))
	{
		shortSampler.sampler = SAMPLER_New("sampler", samplerSchema, vfdsSamplerCfg.shortCapacity, vfdsSamplerCfg.shortInterval);
		if(shortSampler.sampler == SAMPLER_NULL_h){
			rv=-1;
		}
		else
		{
			rv = VFDS_InitSamplerMap(&shortSampler);
		}
	}

	return rv;
}

static void VFDS_Term(void)
{
	if(longSampler.sampler != SAMPLER_NULL_h)
	{
		SAMPLER_Delete(longSampler.sampler);
		longSampler.sampler = SAMPLER_NULL_h;
	}

	if(shortSampler.sampler != SAMPLER_NULL_h)
	{
		SAMPLER_Delete(shortSampler.sampler);
		shortSampler.sampler = SAMPLER_NULL_h;
	}
}

static int VFDS_InitSamplerMap(struct VF_AGG_PARAM_MAP *pSamplerMap)
{
	int i;
	const PAN_PARAM *virtualParams = SAMPLER_GetVirtualParams(pSamplerMap->sampler);

	for (i = 0U ; samplerSchema[i].param != PAN_PARAM_NULL ; i++)
	{
		pSamplerMap->entries[i].avgParam = SAMPLER_NewAggregateParam(virtualParams[i], SAMPLER_AGG_FUNC_AVG, false);
		pSamplerMap->entries[i].minParam = SAMPLER_NewAggregateParam(virtualParams[i], SAMPLER_AGG_FUNC_MIN, false);
		pSamplerMap->entries[i].maxParam = SAMPLER_NewAggregateParam(virtualParams[i], SAMPLER_AGG_FUNC_MAX, false);
	}
	PANOS_VFree(virtualParams);

	return 0;
}

static SYSTEM_STATUS VFDS_GetParamVal(PAN_PARAM param, PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	struct VF_AGG_PARAM_MAP *pSamplerMap = &shortSampler;
	int i;
	PAN_PARAM vParam = PAN_PARAM_NULL;

	switch(param)
	{
	case SNMP_VIRTAUL_PARAM_SEND_REASON:
		strcpy(pParamVal->string, s_send_reason);
		break;

	case SNMP_VIRTAUL_PARAM_ERROR_DESC:
		if(s_error_desc == NULL)
		{
			s_error_desc = getErrDesc(s_error_code);
		}
		strcpy(pParamVal->string, s_error_desc);
		break;

	case SNMP_VIRTAUL_PARAM_ERROR_CODE:
		pParamVal->uint32 = s_error_code;
		break;

	default:
		if(s_current_trap_type == TRAP_PERIODIC)
		{
			pSamplerMap = &longSampler;
		}

		if(pSamplerMap->sampler == SAMPLER_NULL_h)
		{
			stat = PAN_STATUS_FAILURE;
		}
		else
		{
			for(i = 0 ; samplerSchema[i].param != PAN_PARAM_NULL ; i++)
			{
				if((param & 0xffff) == samplerSchema[i].param)
				{
					switch(PARAM_2_FUNC(param))
					{
					case SNMP_AGG_MIN: vParam = pSamplerMap->entries[i].minParam;
						break;
					case SNMP_AGG_MAX: vParam = pSamplerMap->entries[i].maxParam;
						break;
					case SNMP_AGG_AVG: vParam = pSamplerMap->entries[i].avgParam;
						break;
					}
					stat = DCF_GetParamVal(vParam, NULL, pParamVal);
					break;
				}
			}
		}
	}

	return stat;
}

static SYSTEM_STATUS VFDS_SetParamVal(PAN_PARAM param, PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal)
{
	return PAN_STATUS_FAILURE;
}

static PAN_DATATYPE_t VFDS_getParamType(PAN_PARAM param)
{
	PAN_DATATYPE_t rv;
	switch(param)
	{
	case SNMP_VIRTAUL_PARAM_SEND_REASON:
	case SNMP_VIRTAUL_PARAM_ERROR_DESC:
		rv = PAN_DATATYPE_string;
		break;
	default:
		rv = PAN_DATATYPE_uint32;
	}
	return rv;
}

static const char* VFDS_getParamName(PAN_PARAM param)
{
	static char name[100];
	char *baseName = "";
	char tmp[100];

	switch(param)
	{
	case SNMP_VIRTAUL_PARAM_SEND_REASON:
		baseName = "SNMP_VIRTAUL_PARAM_SEND_REASON";
		break;

	case SNMP_VIRTAUL_PARAM_ERROR_DESC:
		baseName = "SNMP_VIRTAUL_PARAM_ERROR_DESC";
		break;

	case SNMP_VIRTAUL_PARAM_ERROR_CODE:
		baseName = "SNMP_VIRTAUL_PARAM_ERROR_CODE";
		break;

	default:
		{
			char *sampler = "SHORT";
			char *func = "";

			if(s_current_trap_type == TRAP_PERIODIC)
			{
				sampler = "LONG";
			}

			switch(PARAM_2_FUNC(param))
			{
			case SNMP_AGG_MIN: func = "MIN";
				break;
			case SNMP_AGG_MAX: func = "MAX";
				break;
				case SNMP_AGG_AVG: func = "AVG";
				break;
			}

			sprintf(tmp, "%s_%s_%s_", sampler, func, DCF_GetParamName(param&0xffffU));
			baseName = tmp;
		}
	}

	sprintf(name, "%s(0x%x)", baseName, param);
	return name;
}

static void VFDS_InitSamplerCfg(void)
{
	int sampleRate = snmp_conf_get_qual_threshold_interval();
	int fixedSampleRate = 20;

	memset(&vfdsSamplerCfg, 0, sizeof(vfdsSamplerCfg));

	if(sampleRate > 0 && sampleRate < 10){
		sampleRate = 10;
	}

	if(snmp_conf_get_short_sampling_interval())
	{
		vfdsSamplerCfg.shortInterval = sampleRate;
		if(vfdsSamplerCfg.shortInterval == 0)
		{
			vfdsSamplerCfg.shortInterval = snmp_conf_get_short_sampling_interval()/fixedSampleRate;
			if(vfdsSamplerCfg.shortInterval < 10)
			{
				vfdsSamplerCfg.shortInterval = 10;
			}
		}

		vfdsSamplerCfg.shortCapacity = snmp_conf_get_short_sampling_interval()/vfdsSamplerCfg.shortInterval;
		if(vfdsSamplerCfg.shortCapacity == 0)
		{
			vfdsSamplerCfg.shortCapacity = 1;
		}
	}

	if(snmp_conf_get_periodic_trap_interval())
	{
		vfdsSamplerCfg.longInterval = sampleRate;
		if(vfdsSamplerCfg.longInterval == 0)
		{
			vfdsSamplerCfg.longInterval = snmp_conf_get_periodic_trap_interval()*60/fixedSampleRate;
			if(vfdsSamplerCfg.longInterval < 10)
			{
				vfdsSamplerCfg.longInterval = 10;
			}
		}

		vfdsSamplerCfg.longCapacity = snmp_conf_get_periodic_trap_interval()*60/vfdsSamplerCfg.longInterval;
		if(vfdsSamplerCfg.longCapacity == 0)
		{
			vfdsSamplerCfg.longCapacity = 1;
		}
	}
}

#endif // _PANORAMA_

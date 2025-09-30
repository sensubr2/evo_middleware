#include <semaphore.h>
#include <string.h>
#include "pan_common.h"
#include "pan_params.h"
#include "pan_conf.h"
#include "dcf.h"
#include "proj_dcf_cfg.h"
#include "set.h"
#include "pan_mt.h"
#include "mt_cwmp.h"
#include "mt_cwmp_params_management_server.h" /*added for the prototype of the call to mt_cwmp_param_management_server_set_acs_url() function  */
#include "tr069_rpc_common.h"
#include "upc_port_mapping.h"

#define RETRIES_BEFORE_FALLBACK 5U

static PAN_STAT PROJ_DS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal);
static bool upcSessionTracker(bool successful);
void projDsAttribCb(PAN_ATTR_CODE_t attrCode, const PAN_ABSTRACT_DATA *pValue);
static void CacheDefaultValues(void);

const struct PAN_DataSource_Tag projDs =
{
    .getParamVal=PROJ_DS_GetParamVal,
    .setParamVal=NULL,
    .enableValChangeNotification=NULL,
    .disableValChangeNotification=NULL,
	.beginSetSession=NULL,
	.rollbackSetSession=NULL,
	.commitSetSession=NULL,
	.getNextIndex=NULL,
	.addObject=NULL,
	.deleteObject=NULL,
};


extern set_t** PanConf;

/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
SYSTEM_STATUS PROJ_DS_Init(void)
{

	set_t **set;
        SYSTEM_STATUS stat = PAN_STATUS_OK;

	PANOS_DECLARE_FUNCTION("PROJ_DS_Init");
	PANOS_LOG_FN_ENTRY();

	mt_cwmp_register_session_tracker(upcSessionTracker);

	(void)PAN_SetAttrNotification(PANMW_ATTR_CODE_S_CWMP_ACS__BROADCAST_DEFAULT_URL, projDsAttribCb);
	PAN_CONF_ATTR_RegisterChangeListener(projDsAttribCb);
	if (PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_B_STARTUP__UNEXPECTED_SHUTDOWN)->ds.boolean)
	{
		set = set_set(rg_conf, Scwmp "/" Snext_boot_events);
		set = set_index_add(set, SET_IDX_ADD_AUTO);
		(void)set_set_path_int(set, Scode, X_NDS_COM_UNEXPECTED_SHUTDOWN_EVENT);
	}
        CacheDefaultValues();
	PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL, Scwmp "/" Sacs_url); 
	UPC_PORT_MAPPING_Init();
	PAN_RegisterDataSource(PAN_GROUP_PROJ, &projDs);
        return stat;

}

    static void CacheDefaultValues(void)
    {
        PANOS_DECLARE_FUNCTION("PAN_CONF_CacheDefaultValues");
        char* str = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_GENERIC__MANUFACTURER_OUI)->ds.string.buf;
        if (str[0] != 0)
        {
            PANDB_SampledParam val = { PAN_PARAM_S_INFO_MANUFACTURER_OUI, {0,0,0,0}, {.dt = PAN_DATATYPE_string, .ds.string.buf = str}};
            PANMW_M2P_CacheParam(&val, false);
            PANOS_LOG_INFO("Cache Default Values for Manufacturer OUI: %s", str);
        }
        else
        {
            PANOS_LOG_INFO("Cache Default Values for Manufacturer OUI not found");
        }
    }


typedef struct stat_and_sem_tag {
	sem_t sem;
	SYSTEM_STATUS stat;
} stat_and_sem;
/*----------------------------------------------------------------------------*\
  Description: Terminated the DataSource
\*----------------------------------------------------------------------------*/

void PROJ_DS_Term(void)
{
	PANOS_DECLARE_FUNCTION("PROJ_DS_Term");
	PANOS_LOG_FN_ENTRY();
	UPC_PORT_MAPPING_Term();
	PAN_UnregisterDataSource(PAN_GROUP_PROJ);
}

/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static PAN_STAT PROJ_DS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal)
{
	SYSTEM_STATUS		   sysStat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("PROJ_DS_GetParamVal");
	switch(param)
	{
			case PAN_PARAM_U_VOD_TOTAL_FAILURES:
            {
				pParamVal->uint32 = PANDB_GetSamplerAttrib(PAN_GROUP_SAMPLER_DESCR_FAILURE, PANDB_ATTRIB_NumItems) +
								PANDB_GetSamplerAttrib(PAN_GROUP_SAMPLER_SESS_SETUP_FAILURE, PANDB_ATTRIB_NumItems) +
								PANDB_GetSamplerAttrib(PAN_GROUP_SAMPLER_TUNING_FAILURE, PANDB_ATTRIB_NumItems) +
                                                                PANDB_GetSamplerAttrib(PAN_GROUP_SAMPLER_PUMP_FAILURE, PANDB_ATTRIB_NumItems);
				PANOS_LOG_INFO("TOTAL_FAILURES=%u", pParamVal->uint32); break;
            }
		default:
			return PAN_STATUS_FAILURE;
	}

	return sysStat;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static uint32_t numOfAcsUrlFailures;

void projDsAttribCb(PAN_ATTR_CODE_t attrCode, const PAN_ABSTRACT_DATA *pValue)
{
	char * url =	 set_get_path_strz(PanConf,Scwmp "/" Sacs_url);
	char * initial = pValue->ds.string.buf == NULL ? "" : pValue->ds.string.buf;
		int compareUrl = strcmp(url, initial); /*this modification was made in order to avoid klocwork logical expr. sideeffects warning.*/
	PANOS_DECLARE_FUNCTION("projDsAttribCb");
	/*PANOS_LOG_ASSERT(PANMW_ATTR_CODE_S_CWMP_ACS__BROADCAST_DEFAULT_URL==attrCode);*/
	
		/*However maybe there's no need here since strcmp doesn't really change anything.*/
	set_set_path_str(PanConf,Scwmp "/" Sinitial_acs_url, pValue->ds.string.buf);
		if ((*url=='\0' && *initial!='\0') ||
			 (numOfAcsUrlFailures>=((uint32_t)RETRIES_BEFORE_FALLBACK) && initial[0]!='\0' &&
			 compareUrl))
		{
			mt_cwmp_param_management_server_set_acs_url(initial, NULL);
	}
}

static bool upcSessionTracker(bool successful)
{
	PANOS_DECLARE_FUNCTION("upcSessionTracker");
	char * url =	 set_get_path_strz(PanConf,Scwmp "/" Sacs_url);
	char * initial = set_get_path_strz(PanConf,Scwmp "/" Sinitial_acs_url);
	PANOS_LOG_INFO("successful=%s\turl=%s\tinitial=%s", successful?"true":"false", url, initial);
	int compareUrl = strcmp(url, initial);
	if (successful)
	{
		numOfAcsUrlFailures = 0U;
		default_session_tracker(successful);
	}
	else if ((*url=='\0' && *initial!='\0') ||
			 (numOfAcsUrlFailures>=RETRIES_BEFORE_FALLBACK && initial[0]!='\0' &&
			  compareUrl))
	{
		numOfAcsUrlFailures=0;
		successful=true;
		mt_cwmp_param_management_server_set_acs_url(initial, NULL);
	}
	else
	{
		numOfAcsUrlFailures++;
		default_session_tracker(successful);
	}
	if (*url=='\0')
	{
		successful=true;
	}
	PANOS_LOG_INFO("returning %s", (!successful)?"true":"false");
	return !successful;
}



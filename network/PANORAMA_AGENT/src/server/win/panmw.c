#include "panmw.h"


#define MK_ATTR_S(attr, val)             {attr, { .dt = PAN_DATATYPE_string , { .string.buf = val }}}
#define MK_ATTR_U(attr, val)             {attr, { .dt = PAN_DATATYPE_uint32 , { .uint32 = val }}}

static PANMW_ATTRIB_T attr[] = { 
		MK_ATTR_S(PANMW_ATTR_CODE_S_ROOTFS, ""),
		MK_ATTR_S(PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR, "c:\\"),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL, "http://10.63.3.64:4321/acs"),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CFG_FILE, ""),
		MK_ATTR_U(PANMW_ATTR_CODE_U_MAIN_THREAD__PRIORITY, 5), 
		MK_ATTR_U(PANMW_ATTR_CODE_U_SYSTEMUTIL_THREAD__PAN_SERVER_STACKSIZE, 32768),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__USERNAME, "user"),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__PASSWORD, "pass"),
		MK_ATTR_U(PANMW_ATTR_CODE_U_CWMP__PERIODIC_INFORM_ENABLED, 1), 
		MK_ATTR_U(PANMW_ATTR_CODE_U_CWMP__PERIODIC_INFORM_INTERVAL, 30),
		MK_ATTR_S(PANMW_ATTR_CODE_S_GENERIC__CPE_PROFILE, "profile"),
		MK_ATTR_S(PANMW_ATTR_CODE_S_GENERIC__CPE_DESCRIPTION, "description"),
		MK_ATTR_S(PANMW_ATTR_CODE_S_GENERIC__PRODUCT_CLASS, "product class"),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__CA_CERT_FILE, ""),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP__CONN_REQ_USERNAME, ""),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP__CONN_REQ_PASSWORD, ""),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP__CONN_REQ_REALM, ""),
		MK_ATTR_S(PANMW_ATTR_CODE_S_FILES__SAMPLER_STORAGE_DIR, "c:\\"),
		MK_ATTR_S(PANMW_ATTR_CODE_S_FILES__SNMP_CFG_FILE, ""),
		MK_ATTR_S(PANMW_ATTR_CODE_S_GENERIC__DM_FILE_NAME, ""),
};  


void PAN_WIN_Init(void){
	PANMW_M2P_PanInit(attr, sizeof(attr)/sizeof(attr[0]));

}
#include "tr069_cfg.h"

PANMW_STAT PANMW_P2M_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	PAN_PARAM_VAL val;

	/* handle generic params */
	if(param == g_tr069CfgGenericParams.currentIP.param){
		val.string.buf = "mbogotlt1";
	}
	else if(param == g_tr069CfgGenericParams.devId_Manufacturer.param){
		val.string.buf = "ACME";
	}
	else if(param == g_tr069CfgGenericParams.devId_ManufacturerOUI.param){
		val.string.buf = "44438";
	}
	else if(param == g_tr069CfgGenericParams.devId_ProductClass.param){
		val.string.buf = "HD_PVR";
	}
	else if(param == g_tr069CfgGenericParams.devId_SerialNumber.param){
		val.string.buf = "COX_STB_444552224";
	}
	else
	{
		PANMW_M2P_Failure_Response(reqH, PANMW_STAT_ERR);
		return PANMW_STAT_ERR;
	}
	PANMW_M2P_GetParam_Response(reqH, &val);
}

PANMW_STAT PANMW_P2M_SetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pVal)
{
	PANMW_M2P_SetParam_Response(reqH);
	return PANMW_STAT_ERR;
}
PANMW_STAT PANMW_P2M_EnableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	return PANMW_STAT_ERR;
}
void PANMW_P2M_DisableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
}
PANMW_STAT PANMW_P2M_EnableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PANMW_RELATION relation, const PAN_PARAM_VAL* pThresholdVal)
{
	return PANMW_STAT_ERR;
}
void PANMW_P2M_DisableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
}
PANMW_STAT PANMW_P2M_GetNumInstances(PAN_PARAM param, int32_t dimension, int32_t *pNumInstances)
{
	return PANMW_STAT_ERR;
}
PANMW_STAT PANMW_P2M_GetIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances)
{
	*pFirstIndex=*pNumInstances=0;
	return PANMW_STAT_OK;
}
PANMW_STAT PANMW_P2M_Cmd(PANMW_REQ_H reqH, const char * cmd, const PANMW_CMD_ARG argv[], uint32_t argc)
{
	return PANMW_STAT_ERR;
}
PANMW_STAT PANMW_P2M_ParamListCreate(PANMW_REQ_H reqH, const PAN_PARAM *params, uint32_t numParams)
{
	return PANMW_STAT_ERR;
}
PANMW_STAT PANMW_P2M_ParamListDestroy(PANMW_REQ_H reqH)
{
	return PANMW_STAT_ERR;
}
PANMW_STAT PANMW_P2M_NotifyAttrValue(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue)
{
	return PANMW_STAT_ERR;
}


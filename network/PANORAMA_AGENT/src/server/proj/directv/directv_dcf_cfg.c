
/*Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

    


/* FILE GENERATED FROM pan_params.h */

#include "pan_params.h"
#include "dcf.h"
#include "pan_db.h"
#include "pan_conf.h"

#define MAKE_PARAM_METADATA(a, b, c) {a, #a, b, c}

static struct MW_DS_PARAM_DATA rows[] = {
MAKE_PARAM_METADATA(PAN_PARAM_S_INFO_HW_VERSION,                                PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_INFO_MANUFACTURER,                              PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_INFO_MANUFACTURER_OUI,                          PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_INFO_PRODUCT_CLASS,                             PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_INFO_SERIAL_NUMBER,                             PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_INFO_SW_VERSION,                                PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_X_NDS_COM_APPVERSION,                           PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_X_NDS_COM_DRMVERSION,                           PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_X_NDS_COM_SDKVERSION,                           PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_3G_IPADDRESS,                                   PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_ACTIVE_LAN_IP,                                  PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_ACTIVE_MACADDRESS,                              PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_IP_CONNECTION_TYPE,                             PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_SCREEN_INPUT_CAPABILITIES,                      PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_SCREEN_ORIENTATION,                             PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_SCREEN_RESOLUTION,                              PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_SYSTEM_INFO_CPU,                                PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_SYSTEM_INFO_OS,                                 PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_USER_ACCOUNT_ID,                                PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_USER_LOCATION,                                  PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_U_WLAN_CONNECTION_SPEED,                          PAN_DATATYPE_uint32, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_WLAN_ENCRYPTION,                                PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_WLAN_IPADDRESS,                                 PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_WLAN_MACADDRESS,                                PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_U_WLAN_SSID,                                      PAN_DATATYPE_uint32, 0),
MAKE_PARAM_METADATA(PAN_PARAM_U_WLAN_SIGNAL_STRENGTH,                           PAN_DATATYPE_uint32, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_EVENT_CODE,													 PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_EVENT_DESCRIPTION,											 PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_CONNECTION_TYPE,                                              PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_S_CONTENT_SOURCE,                                               PAN_DATATYPE_string, 0),
MAKE_PARAM_METADATA(PAN_PARAM_I_BITRATE,                                                      PAN_DATATYPE_uint32, 0),
MAKE_PARAM_METADATA(PAN_PARAM_I_BANDWIDTH,                                                    PAN_DATATYPE_uint32, 0),
MAKE_PARAM_METADATA(PAN_PARAM_I_BUFFER_DURATION,                                              PAN_DATATYPE_uint32, 0)
};



struct MW_DS_PARAM_DATA_TABLE mwDsParamDataTable = {
    .rows = rows,
    .numRows = sizeof(rows)/sizeof(rows[0])
};

const char * PROJ_GetSamplerName(PANDB_Sampler sampler)
{
	DIAG_DECLARE_FUNCTION("PROJ_GetSamplerName");
	switch (sampler) {
		case PAN_SAMPLER_PERFORMANCE_LOG: return "PAN_SAMPLER_PERFORMANCE_LOG"; break;
		case PAN_SAMPLER_EVENT_LOG: return "PAN_SAMPLER_EVENT_LOG"; break;
		default: DIAG_LOG_ERROR(g_pan_diag_handle, ("Invalid SAMPLER id %u",sampler)); break;
	}
	return NULL;
}

static SYSTEM_STATUS PROJ_DS_Init(void);
static void PROJ_DS_Term(void);
static SYSTEM_STATUS PROJ_DS_GetParamVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal);
static PAN_DATATYPE_t PROJ_DS_GetParamType(PAN_PARAM param);
static SYSTEM_STATUS PROJ_DS_GetIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex,  uint32_t *pNumInstances);
static int32_t PROJ_DS_GetParamNumInstanceIndexes(PAN_PARAM param);
static SYSTEM_STATUS PROJ_DS_paramListCreate(const PAN_PARAM *params, uint32_t numParams);
static SYSTEM_STATUS PROJ_DS_paramListDestroy(void);
static SYSTEM_STATUS PROJ_DS_SetParamVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal);
static SYSTEM_STATUS PROJ_DS_enableValChangeNotification(PAN_PARAM param, const int32_t *iVec);
static void PROJ_DS_disableValChangeNotification(PAN_PARAM param, const int32_t *iVec);

static DCF_DS projDs =
{
    .init=PROJ_DS_Init,
    .term=PROJ_DS_Term,
    .getParamVal=PROJ_DS_GetParamVal,
    .setParamVal=PROJ_DS_SetParamVal,
    .getParamType=PROJ_DS_GetParamType,
    .getParamName=NULL,
    .getParamNumInstanceIndexes=PROJ_DS_GetParamNumInstanceIndexes,
    .getParamIndexRange=PROJ_DS_GetIndexRange,
    .paramListCreate=PROJ_DS_paramListCreate,
    .paramListDestroy=PROJ_DS_paramListDestroy,
    .enableValChangeNotification=PROJ_DS_enableValChangeNotification,
    .disableValChangeNotification=PROJ_DS_disableValChangeNotification
};

const DCF_DS* pProjDs = &projDs;

static SYSTEM_STATUS PROJ_DS_Init(void)
{
	PANDB_SetSamplerAttrib(PAN_SAMPLER_EVENT_LOG, PANDB_ATTRIB_MaxItems, 100U);
	PANDB_SetSamplerAttrib(PAN_SAMPLER_PERFORMANCE_LOG, PANDB_ATTRIB_MaxItems, 100U);

	PANDB_SetSamplerAttrib(PAN_SAMPLER_EVENT_LOG, PANDB_ATTRIB_TimeDepth, 100U);
	PANDB_SetSamplerAttrib(PAN_SAMPLER_PERFORMANCE_LOG, PANDB_ATTRIB_TimeDepth, 100U);

    return PAN_STATUS_OK;
}

static void PROJ_DS_Term(void)
{
}

static SYSTEM_STATUS PROJ_DS_GetIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex,  uint32_t *pNumInstances)
{
    return PAN_STATUS_OK;
}

static SYSTEM_STATUS PROJ_DS_SetParamVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal)
{
    SYSTEM_STATUS sysStat = PAN_STATUS_OK;
    switch(param){
            break;
    }
    return sysStat;
}

/*----------------------------------------------------------------------------*  Description:
  Returns    :
  Paremeters :
\*----------------------------------------------------------------------------*/
static SYSTEM_STATUS PROJ_DS_GetParamVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal)
{
    SYSTEM_STATUS           sysStat = PAN_STATUS_OK;

    DIAG_DECLARE_FUNCTION("PROJ_DS_GetParamVal");

    switch(param)
    {
        break;
    }

    return sysStat;
}

/*----------------------------------------------------------------------------*  Description:
  Returns    :
  Paremeters :
\*----------------------------------------------------------------------------*/
static PAN_DATATYPE_t PROJ_DS_GetParamType(PAN_PARAM param)
{
    PAN_DATATYPE_t  paramType;

    DIAG_DECLARE_FUNCTION("PROJ_DS_GetParamType");
    switch(param)
    {
        break;
    }

    return paramType;
}
static SYSTEM_STATUS PROJ_DS_enableValChangeNotification(PAN_PARAM param, const int32_t *iVec)
{
    SYSTEM_STATUS sysStat = PAN_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("PROJ_DS_enableValChangeNotification");
    return sysStat;
}

static void PROJ_DS_disableValChangeNotification(PAN_PARAM param, const int32_t *iVec)
{
    DIAG_DECLARE_FUNCTION("PROJ_DS_disableValChangeNotification");
}

static int32_t PROJ_DS_GetParamNumInstanceIndexes(PAN_PARAM param)
{
    return 0;
}

/*----------------------------------------------------------------------------*  Description:
  Returns    :
  Paremeters :
\*----------------------------------------------------------------------------*/
static SYSTEM_STATUS PROJ_DS_paramListCreate(const PAN_PARAM *params, uint32_t numParams)
{
    return PAN_STATUS_OK;
}

/*----------------------------------------------------------------------------*  Description:
  Returns    :
  Paremeters :
\*----------------------------------------------------------------------------*/
static SYSTEM_STATUS PROJ_DS_paramListDestroy(void)
{
    return PAN_STATUS_OK;
}
    



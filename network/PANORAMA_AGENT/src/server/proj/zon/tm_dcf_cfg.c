#include "pan_common.h"
#include "zon_port_mapping.h"
#include "mwds.h"
#include "pan_params.h"
#include "pan_db.h"

const char* currentIpParamName = "Device.X_NDS_COM_Obj.LAN.%u.IPAddress";

void restoreLoggingInterval(void* data);
void notifyCounterChange(void* data);
static PAN_STAT PROJ_DS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal);

const struct PAN_DataSource_Tag projDs =
{
    .getParamVal=PROJ_DS_GetParamVal,
    .setParamVal=NULL,
    .enableValChangeNotification=NULL,
    .disableValChangeNotification=NULL,
};


SYSTEM_STATUS PROJ_DS_Init(void)
{
    ZON_PORT_MAPPING_Init();
    PAN_RegisterDataSource(PAN_GROUP_PROJ, &projDs);
    return PAN_STATUS_OK;
}

void PROJ_DS_Term(void)
{
    ZON_PORT_MAPPING_Term();
}

void restoreLoggingInterval(void* data)
{
}

void notifyCounterChange(void* data)
{
}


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

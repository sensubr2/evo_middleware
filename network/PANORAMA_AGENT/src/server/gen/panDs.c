#include "pan_common.h"
#include "pan_params.h"
#include "pan_enums.h"
#include "sampler.h"
#include "pan_conf.h"
#include "dcf.h"
#include "str.h"
#include "mt_cwmp.h"
#include "mt_req_server.h"
#include "mt_cwmp_params_management_server.h"

#define STRING_DEVICE_STATUS_UP "Up"
#define PAN_DS_ID                    1U 
static struct timespec StartTime;

static SYSTEM_STATUS PAN_DS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal);
static PAN_STAT PAN_DS_SetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal);
static void PAN_DS_disableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const int32_t *iVec);
static SYSTEM_STATUS PAN_DS_enableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const int32_t *iVec);
void PAN_DS_Term(void);

/*PAN DATA SOURCE*/

SYSTEM_STATUS PAN_DS_Init(void);

const struct PAN_DataSource_Tag panDs =
{
       .getParamVal=PAN_DS_GetParamVal,
       .setParamVal=PAN_DS_SetParamVal,
	.enableValChangeNotification=PAN_DS_enableValChangeNotification,
	.disableValChangeNotification=PAN_DS_disableValChangeNotification,
};


SYSTEM_STATUS PAN_DS_Init(void)
{
    PAN_ATTR_VAL attrVal;
    PANOS_DECLARE_FUNCTION("PAN_DS_Init");
    PANOS_LOG_FN_ENTRY();

	PANOS_TIME_GetMonotonic(&StartTime);

    PAN_RegisterDataSource(PAN_GROUP_PAN, &panDs);
    attrVal.dt = PAN_DATATYPE_string;
    attrVal.ds.string.buf = set_get_path_strz(rg_conf, Scwmp "/" Sprovisioning_code);
    PAN_CONF_ATTR_Set(PANMW_ATTR_CODE_S_PROV_CODE, &attrVal);
    PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_S_GENERIC__CPE_DESCRIPTION, Snon_persistent "/" Scpe_description);
    return PAN_STATUS_OK;
}

static SYSTEM_STATUS PAN_DS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal)
{
	SYSTEM_STATUS	 sysStat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("PAN_DS_GetParamVal");
	switch(param)
	{
		case PAN_PARAM_S_PAN_DeviceSummary:
		{
                    const PAN_ATTR_VAL* ret = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_GENERIC__DEVICE_SUMMARY);
                    if (!ret)
                    {
                        pParamVal->string.buf = "";
                    }
                    else
                    {
                        pParamVal->string.buf=ret->ds.string.buf;
                    }
		    break;
		}
            case PAN_PARAM_U_PAN_UpTime:
            {
              	long tmp;
                struct timespec currentT;

                PANOS_TIME_GetMonotonic(&currentT);
                tmp = currentT.tv_sec - StartTime.tv_sec;
                pParamVal->uint32 = (unsigned)tmp;
                break;
            }
            case PAN_PARAM_E_PAN_DeviceStatus:
            {
                pParamVal->panEnum = PAN_ENUM_PAN_DeviceStatus_Up;
                break;
            }
            case PAN_PARAM_S_PAN_ProductClass:
            {
                pParamVal->string.buf=PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_GENERIC__PRODUCT_CLASS)->ds.string.buf;
                break;
            }
            case PAN_PARAM_S_PAN_Description:
            {
                pParamVal->string.buf=set_get_path_str(rg_conf, Snon_persistent "/" Scpe_description);
                break;
            }
            case PAN_PARAM_S_PAN_ConnectionRequestPassword:
            {
                pParamVal->string.buf = set_get_path_str(rg_conf, Scwmp "/" Sconn_req_password);
                break;
            }
            case PAN_PARAM_S_PAN_ConnectionRequestURL:
            {
                char* tmpBuf = mt_cwmp_req_server_connection_request_URL_get();
                strncpy(pParamVal->string.buf, tmpBuf, PAN_PARAM_MAX_STRLEN); 
                PANOS_LOG_INFO("GOT URL %s", pParamVal->string.buf);
                PANOS_VZFree(tmpBuf);
                break;
            }
            case PAN_PARAM_S_PAN_ConnectionRequestUsername:
            {
                pParamVal->string.buf = set_get_path_str(rg_conf, Scwmp "/" Sconn_req_username);
                break;                                 
            }
            case PAN_PARAM_S_PAN_ParameterKey:
            {
                pParamVal->string.buf = set_get_path_strz(rg_conf, Scwmp "/" Sparameter_key);
                break;                                 
            }
            case PAN_PARAM_B_PAN_PeriodicInformEnable:
            {
                pParamVal->boolean = set_get_path_flag(rg_conf, Scwmp "/" Speriodic_inform "/" Senabled);
                break;                                 
            }
            case PAN_PARAM_U_PAN_PeriodicInformInterval:
            {
                pParamVal->uint32 = set_get_path_u32(rg_conf, Scwmp "/" Speriodic_inform "/" Sinterval);
                break;                                 
            }
            case PAN_PARAM_D_PAN_PeriodicInformTime:
            {
                if (set_get_path_flag(rg_conf, Scwmp "/" Speriodic_inform "/" Stime_set))
                {
                    pParamVal->dateTime = set_get_path_int(rg_conf, Scwmp "/" Speriodic_inform "/" Stime);
                }
                else
                {
                    pParamVal->dateTime = 0;
                }
                break;
            }
            case PAN_PARAM_S_PAN_URL:
            {
                pParamVal->string.buf = set_get_path_str(rg_conf, Scwmp "/" Sacs_url);
                break;
            }
            case PAN_PARAM_B_PAN_UpgradesManaged:
            {
                pParamVal->boolean = 0;
                break;
            }

            default:
            {
                PANOS_LOG_INFO("Unable to resolve param name: param %d", param);
                sysStat = PAN_STATUS_FAILURE;
				break;
            }

        }
	return sysStat;
}

static PAN_STAT PAN_DS_SetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal)
{
    SYSTEM_STATUS sysStat=PAN_STATUS_OK;
    PANOS_DECLARE_FUNCTION("PAN_DS_SetParamVal");
    switch(param)
    {
        
        case PAN_PARAM_S_PAN_ConnectionRequestPassword:
        {
            if((pParamVal->string.buf == NULL) || (pParamVal->string.buf[0] == '\0'))
            {
                PANOS_LOG_WARN("Value must not be empty");
                sysStat = PAN_STATUS_FAILURE;
            }
            else 
            {
                set_set_path_str(rg_conf, Scwmp "/" Sconn_req_password, pParamVal->string.buf);
                PANOS_LOG_INFO("Set Password to a value %s", pParamVal->string.buf);
                mt_req_server_update_auth_params();
            }
            break;
        }
        case PAN_PARAM_S_PAN_ConnectionRequestUsername:
        {
            if((pParamVal->string.buf == NULL) || (pParamVal->string.buf[0] == '\0'))
            {
                PANOS_LOG_WARN("Value must not be empty");
                sysStat = PAN_STATUS_FAILURE;
            }
            else 
            {
                set_set_path_str(rg_conf, Scwmp "/" Sconn_req_username, pParamVal->string.buf);
                PANOS_LOG_INFO("Set Username to a value %s", pParamVal->string.buf);
                mt_req_server_update_auth_params();
            }
            break;
        }
        case PAN_PARAM_B_PAN_PeriodicInformEnable:
        {
            mt_cwmp_periodic_inform_refresh();
            set_set_path_flag(rg_conf, Scwmp "/" Speriodic_inform "/" Senabled, pParamVal->boolean);
            break;                                 
        }
        case PAN_PARAM_S_PAN_ParameterKey:
        {
            mt_cwmp_periodic_inform_refresh();
            set_set_path_str(rg_conf, Scwmp "/" Sparameter_key, pParamVal->string.buf);
            break;                                 
        }
        case PAN_PARAM_U_PAN_PeriodicInformInterval:
        {
            if (pParamVal->uint32)
            {
                mt_cwmp_periodic_inform_refresh();
                set_set_path_u32(rg_conf, Scwmp "/" Speriodic_inform "/" Sinterval, pParamVal->uint32);
                PANOS_LOG_INFO("Interval set to %d", pParamVal->uint32);
            }
            else
            {
                PANOS_LOG_WARN("Interval must not be zero");
                sysStat = PAN_STATUS_FAILURE;
            }
            break;                                 
        }
        case PAN_PARAM_D_PAN_PeriodicInformTime:
        {
            cwmp_param_value_t new_value;
            new_value.date = pParamVal->dateTime;
            if (!pParamVal->dateTime)
            {
                new_value.date = rand();
            }
            set_set_path_flag(rg_conf, Scwmp "/" Speriodic_inform "/" Stime_set, pParamVal->dateTime ? 1 : 0);
            mt_cwmp_periodic_inform_refresh();
            set_set_path_int(rg_conf, Scwmp "/" Speriodic_inform "/" Stime, new_value.date);
            break;
        }
        case PAN_PARAM_S_PAN_URL:
        {
            cwmp_error_t err;
            mt_cwmp_param_management_server_set_acs_url(pParamVal->string.buf, &err);
            break;
        }
        case PAN_PARAM_B_PAN_UpgradesManaged:
        {
            if (pParamVal->boolean != 0)
            {
                sysStat = PAN_STATUS_FAILURE;
            }
            break;
        }
        
        default:
        {
            PANOS_LOG_INFO("Unable to resolve param name: param %d", param);
            sysStat = PAN_STATUS_FAILURE;
			break;
        }


    }
    return sysStat;
}

static SYSTEM_STATUS PAN_DS_enableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const int32_t *iVec)
{
	SYSTEM_STATUS sysStat = PANMW_STAT_NOT_SUPPORTED;
	PANOS_DECLARE_FUNCTION("PROJ_DS_enableValChangeNotification");
	PANOS_LOG_FN_ENTRY();
	if (PAN_PARAM_S_PAN_ConnectionRequestURL==param)
	{
			sysStat=PAN_STATUS_OK;
	}
	return sysStat;
}

static void PAN_DS_disableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const int32_t *iVec)
{
	PANOS_DECLARE_FUNCTION("PROJ_DS_disableValChangeNotification");
	PANOS_LOG_FN_ENTRY();
}


void PAN_DS_Term(void)
{
	PANOS_DECLARE_FUNCTION("PAN_DS_Term");
	
	PAN_UnregisterDataSource(PAN_DS_ID);

}

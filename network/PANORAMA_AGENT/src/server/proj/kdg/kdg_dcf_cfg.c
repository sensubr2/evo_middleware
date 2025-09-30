/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <errno.h>
#include "pan_params.h"
#include "dcf.h"
#include "mwds.h"
#include "sampler.h"
#include "pan_conf.h"
#include "pan_common.h"
#include "kdg_dcf_cfg.h"
#include "set.h"
#include "pan_mt.h"
#include "libpan.h"
#include "kdg_acs_url.h"
#include "str.h"
#include "mt_cwmp.h"
#include "mt_req_server.h"
#include "mt_cwmp_params_management_server.h"
#include "pan_cmd.h"
#include "MhwClock.h"

/* sampler */

#define SAMPLER_CAPACITY		  255
#define SAMPLER_INTERVAL		  3600

static SAMPLER_PARAM_TUPLE schema[] = {
	{ PAN_PARAM_U_NETWORK_INFO_TUNER_i_FREQUENCY	 , {WILDCARD_INSTANCE_INDEX} },
	{ PAN_PARAM_I_NETWORK_INFO_TUNER_i_SIGNAL_STRENGTH,{WILDCARD_INSTANCE_INDEX} },
	{ PAN_PARAM_U_NETWORK_INFO_TUNER_i_BER		   , {WILDCARD_INSTANCE_INDEX}  },
	{ PAN_PARAM_S_NETWORK_INFO_TUNER_i_MODULATION	, {WILDCARD_INSTANCE_INDEX}  },
	{ PAN_PARAM_B_INFO_IN_STANDBY,					 {WILDCARD_INSTANCE_INDEX}  },
	{ PAN_PARAM_NULL  }
};

typedef struct _PROJ_VIRTUAL_PARAM {
	PAN_PARAM param;
	int paramIndexOffset;  /* offset of the index which represents the param instance (e.g. 2nd tuner) */
	int sampleIndexOffset; /* offset of the index which represents the sample (e.g. 4th sample) */
} PROJ_VIRTUAL_PARAM;

/* order should be coherent with the schema order */
static PROJ_VIRTUAL_PARAM projVirtualParams[] = {
	{ VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_FREQUENCY,	   1 , 0 },
	{ VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_SIG_STRENGTH,	1 , 0 },
	{ VIRTUAL_PARAM_U_SIGNAL_LOG_i_TUNER_i_SIG_QUALITY,	 1 , 0 },
	{ VIRTUAL_PARAM_S_SIGNAL_LOG_i_TUNER_i_MODULATION,	  1 , 0 },
	{ VIRTUAL_PARAM_B_SIGNAL_LOG_i_IN_STANDBY,			  1 , 0 },
        {PAN_PARAM_U_MON_SignalLoggingInterval, 1,0},
        {PAN_PARAM_U_MON_SignalLogFallbackDuration,1,0},
        {PAN_PARAM_U_MON_SignalRFLogFullCouner,1,0},
        {PAN_PARAM_D_MON_LogIntervalEndDate,1,0},
	{ PAN_PARAM_NULL,						   0 , 0 }
};

typedef struct _PROJ_TS_VIRTUAL_PARAM {
	PAN_PARAM param;
	int paramIndexOffset;
	int sampleIndexOffset; /* offset of the index which represents the sample (e.g. 4th sample) */
} PROJ_TS_VIRTUAL_PARAM;

static PROJ_TS_VIRTUAL_PARAM projTsVirtualParams[] = {
    { VIRTUAL_PARAM_D_SIGNAL_LOG_i_TUNER_i_TIMESTAMP, 1, 0 },
    { PAN_PARAM_NULL,					0,  0 },
};

typedef struct _SAMPLER {
	SAMPLER_PARAM_TUPLE*	schema;
	PAN_PARAM*			  virtualParams;
	PROJ_VIRTUAL_PARAM*	 projVirtualParams;
	PROJ_TS_VIRTUAL_PARAM*  projTsVirtualParams;
	SAMPLER_h			   handle;
} SAMPLER;

static SAMPLER sampler = {
	.schema = schema,
	.projVirtualParams = projVirtualParams,
	.projTsVirtualParams = projTsVirtualParams
};

static PAN_STAT PROJ_DS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal);
static SYSTEM_STATUS PROJ_DS_GetNextParamIndex(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, uint32_t dimension, uint32_t *pIndex);
static int32_t PROJ_DS_FindVirtualParam(SAMPLER* pSampler, PAN_PARAM virtualParam);
static bool PROJ_DS_IsTimestampParam(SAMPLER* pSampler, PAN_PARAM param, PROJ_TS_VIRTUAL_PARAM** ppTsParam);
static SAMPLER* PROJ_DS_FindSamplerByParam(PAN_PARAM param);
static void PROJ_DS_SampleTemperature(void *data);
static PAN_STAT PROJ_DS_SetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal);
static void SetLoggingInterval(uint32_t newVal);
static void SetLoggingInterval_MonitorSignal(void* data);
static void PROJ_DS_disableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const int32_t *iVec);
static SYSTEM_STATUS PROJ_DS_enableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const int32_t *iVec);
static bool isValidQOEValue(PAN_PARAM param, uint32_t val);
static void SetFallbackDuration(uint32_t newVal);
void PanMhwClockSyncListener(unsigned char* section, int length, int64_t timeDifference, void* ctx);
static void PROJ_DS_InitSampling(void* data);
SAMPLER_h GetTunerSamplerHandle(void);

/*whether Mhw interface notified of time synchronization*/
static int timeSyncPerformed = 0;

const struct PAN_DataSource_Tag projDs =
{
	.getParamVal=PROJ_DS_GetParamVal,
	.getNextIndex=PROJ_DS_GetNextParamIndex,
        .setParamVal=PROJ_DS_SetParamVal,
	.enableValChangeNotification=PROJ_DS_enableValChangeNotification,
	.disableValChangeNotification=PROJ_DS_disableValChangeNotification,
};

static void  PROJ_DS_Initiate_Samplers(void* data);

#define Sproj_params "proj_params"
#define Stime_over_max_temp "time_over_max_temp"
#define Sqoe_sampler  "qoe_sampler"
#define SloggingInterval "logging_interval"
#define SfallbackDuration "fallback_duration"
#define SloggingEndDate "logging_enddate"
#define SwindowFullCounter "window_full_counter"

#define DEFAULT_LOGGING_INTERVAL_MIN_VALUE 15
#define DEFAULT_LOGGING_INTERVAL_MAX_VALUE 3600
#define DEFAULT_FALLBACK_DURATION_MIN_VALUE 0
#define DEFAULT_FALLBACK_DURATION_MAX_VALUE 864000

/* may be defined from the outside - for testing purposes */
#ifndef TEMPERATURE_SAMPLING_INTERVAL
#define TEMPERATURE_SAMPLING_INTERVAL (60U)
#endif

static PAN_MT_DELAYED_CALL_H temperatureSamplerCallH = PAN_MT_DELAYED_CALL_NULL;

/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
SYSTEM_STATUS PROJ_DS_Init(void)
{
	SYSTEM_STATUS	sysStat = PAN_STATUS_OK;
	

	PANOS_DECLARE_FUNCTION("PROJ_DS_Init");
	PANOS_LOG_FN_ENTRY();


	PAN_RegisterDataSource(PAN_GROUP_PROJ, &projDs);
        sysStat = PAN_MT_CallByRef(PROJ_DS_Initiate_Samplers, NULL); 
        sysStat = PAN_MT_CallByRef(KDG_ACS_URL_Init, NULL); 
        PAN_RegisterRebootFunc(PROJ_DS_Reboot);
        return sysStat;
        
}

/**********************************************************************************/

static void  PROJ_DS_Initiate_Samplers(void* data)
{
    uint32_t			sampleCapacity;
    uint32_t                    sampleInterval = 0;   

    SYSTEM_STATUS sysStat = PAN_STATUS_OK;
    PANOS_DECLARE_FUNCTION("PROJ_DS_Initiate_Samplers");
    
    sampleCapacity = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_SAMPLER__CAPACITY)->ds.uint32;
    if (sampleCapacity == 0)
    {
	PANOS_LOG_INFO("sample capacity not available from file, use default");
	sampleCapacity = SAMPLER_CAPACITY;
    }
    PANOS_LOG_INFO("sampleInterval = %u, sampleCapacity = %u", sampleInterval, sampleCapacity);

    if (SAMPLER_NULL_h == sampler.handle)
    {
	SAMPLER_Init();
	sampler.handle = SAMPLER_New("pullSampler", schema, sampleCapacity, sampleInterval, SAMPLER_NO_EXPIRATION, SAMPLER_FLAGS_NONE);
	E_SET(sampler.handle != SAMPLER_NULL_h, sysStat, PAN_STATUS_FAILURE);

	sampler.virtualParams = SAMPLER_GetVirtualParams(sampler.handle);
	E_SET(sampler.virtualParams, sysStat, PAN_STATUS_FAILURE);
    }
    /*register for time sync callback and check time availability*/
    MhwClockRegisterTOTCallBack(PanMhwClockSyncListener, NULL);

    /*check whether the time was already synced:*/
    if (MhwClockIsTimeFromStream())
    {
        PANOS_LOG_INFO("On init time is already from stream %d", PANOS_TIME_GetTime());
        PROJ_DS_InitSampling(NULL);
    }


E_EXIT:

    return;
}

/***********************************************************************************/
/*To be called by MW when time synched with the stream*/
/************************************************************************************/
void PanMhwClockSyncListener(unsigned char* section, int length, int64_t timeDifference, void* ctx)
{
    SYSTEM_STATUS sysStat = PAN_STATUS_OK;
    PANOS_DECLARE_FUNCTION("PanMhwClockSyncListener");
    PANOS_LOG_INFO("Received time sync callback, current time: %d", PANOS_TIME_GetTime());
    sysStat = PAN_MT_CallByRef(PROJ_DS_InitSampling, NULL); E(sysStat);
E_EXIT:
    return;
}
/***********************************************************************************/
/*actually starts sapling*/
/***********************************************************************************/
static void PROJ_DS_InitSampling(void* data)
{
    SYSTEM_STATUS sysStat = PAN_STATUS_OK;
    uint32_t                    fallbackDuration = 0;   
    time_t                      loggingEndDate = 0;
    uint32_t                    sampleInterval = 0;
    PANOS_DECLARE_FUNCTION("PROJ_DS_InitSampling");
    
    if (!timeSyncPerformed)
    {
        /*init temperature sampling*/
        sysStat = PAN_MT_CallByRef(PROJ_DS_SampleTemperature, NULL); E(sysStat);

        /*set interval and init tuners sampling*/
        /*load default value from the config file for logging interval. If value already exists,*/
        /*it will remain unchanged*/
        sysStat = PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_U_QOE_SAMPLER__LOGGING_INTERVAL, Sqoe_sampler "/" SloggingInterval);
        /*Load qoe values from the set*/
        sampleInterval = set_get_path_u32(PanConf, Sqoe_sampler "/" SloggingInterval);
        loggingEndDate = set_get_path_int(PanConf, Sqoe_sampler "/" SloggingEndDate);
        fallbackDuration = set_get_path_u32(PanConf, Sqoe_sampler "/" SfallbackDuration);

        /*int full counter*/
        set_set_path_u32(PanConf, Sqoe_sampler "/" SwindowFullCounter, 0);

        PANOS_LOG_INFO("sample interval %d, logging end date: %d, fallbackDuration %d", sampleInterval, loggingEndDate, fallbackDuration);
        /*if end time is in the past, and duration is not 0, meaning qoe take place before restart*/
        /*but interval ended while the STB was down, restore qoe parameters*/
        if ((loggingEndDate < PANOS_TIME_GetTime()) && (fallbackDuration != 0))
        {
            sampleInterval = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_QOE_SAMPLER__LOGGING_INTERVAL)->ds.uint32;
            set_set_path_u32(PanConf, Sqoe_sampler "/" SfallbackDuration, 0);
            set_set_path_u32(PanConf, Sqoe_sampler "/" SloggingInterval, sampleInterval);
        }

        SAMPLER_SetInterval(sampleInterval, loggingEndDate, GetTunerSamplerHandle());
        /*time sync performed*/
        timeSyncPerformed = 1;
    }
    
E_EXIT:
    if (!timeSyncPerformed)
    {
        PANOS_LOG_INFO("Init sampling failed");
    }
    return;
}

/*----------------------------------------------------------------------------*\
  Description: Terminated the DataSource
\*----------------------------------------------------------------------------*/
void PROJ_DS_Term(void)
{
	PANOS_DECLARE_FUNCTION("PROJ_DS_Term");
	PANOS_LOG_FN_ENTRY();

        PAN_CMD_UnRegisterRebootFunc();
        KDG_ACS_URL_Term();

	if (SAMPLER_NULL_h != sampler.handle){
		PANOS_VFree(sampler.virtualParams);
		sampler.virtualParams=NULL;
	SAMPLER_Delete(sampler.handle);
	sampler.handle = SAMPLER_NULL_h;
		SAMPLER_Term();
	}
	PAN_UnregisterDataSource(PAN_GROUP_PROJ);
	if(PAN_MT_DELAYED_CALL_NULL != temperatureSamplerCallH){
	PAN_MT_DelayedCallCancel(temperatureSamplerCallH);
        MhwClockRemoveTOTCallBack(PanMhwClockSyncListener);
        timeSyncPerformed = 0;
	
   }
}

/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static PAN_STAT PROJ_DS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal)
{
	SYSTEM_STATUS		   sysStat = PAN_STATUS_OK;
	PAN_PARAM			   samplerParam;
	PAN_PARAM_IVECTOR_t	 locIVec = PAN_PARAM_IVECTOR_INITIALIZER;
	int32_t				 col;
	SAMPLER*				pSampler;
	PROJ_TS_VIRTUAL_PARAM*  pTsParam;
	
	PANOS_DECLARE_FUNCTION("PROJ_DS_GetParamVal");
	PANOS_LOG_FN_ENTRY();

	PANOS_LOG_INFO("param = 0x%08x, iVec = {%d,%d}",
					  param, iVec[0], iVec[1]);
	
	switch(param)
	{
	case VIRTUAL_PARAM_S_EMPTY_STR:
		pParamVal->string.buf[0] = '\0';
		break;
	case VIRTUAL_PARAM_U_HDD_FREE_SPACE:
		locIVec [0] = 1;
		sysStat = DCF_GetParamVal(PAN_PARAM_U_HDD_i_FREE_SPACE, locIVec, pParamVal);
		break;
	case VIRTUAL_PARAM_U_TIME_OVER_MAX_TEMP:
		sysStat = PAN_STATUS_OK;
		pParamVal->uint32 = set_get_path_u32(PanConf, Sproj_params "/" Stime_over_max_temp);
		break;
        case PAN_PARAM_S_PROJ_Username:
                pParamVal->string.buf = set_get_path_str(PanConf, Scwmp "/" Susername);
		PANOS_LOG_INFO("Username %s", pParamVal->string.buf);
                break;
        case PAN_PARAM_S_PROJ_Password:
                pParamVal->string.buf = set_get_path_str(PanConf, Scwmp "/" Spassword);
		PANOS_LOG_INFO("Password %s", pParamVal->string.buf);
                break;
        case PAN_PARAM_S_INFO_ENABLED_OPTIONS:
            {
                pParamVal->string.buf = "";
                break;
            }
        case PAN_PARAM_S_INFO_ADDITIONAL_SW_VERSION:
            {
                pParamVal->string.buf = "";
                break;
            }
        case PAN_PARAM_S_PROJ_ProvisioningCode:
            {
	        pParamVal->string.buf = set_get_path_strz(rg_conf, Scwmp "/" Sprovisioning_code);
                break;
            }
        case PAN_PARAM_U_MON_SignalLoggingInterval:
        {
            pParamVal->uint32 = set_get_path_u32(PanConf, Sqoe_sampler "/" SloggingInterval);
            break;
        }
        case PAN_PARAM_U_MON_SignalLogFallbackDuration:
        {
             pParamVal->uint32 = set_get_path_u32(PanConf, Sqoe_sampler "/" SfallbackDuration);
            /*if not in the set, get default*/
            break;
        }
        case PAN_PARAM_U_MON_SignalRFLogFullCouner:
        {
            pParamVal->uint32 = set_get_path_u32(PanConf, Sqoe_sampler "/" SwindowFullCounter);
            break;
        }
        case PAN_PARAM_D_MON_LogIntervalEndDate:
        {
            /*only get from the set, no default for this*/
            pParamVal->dateTime =  set_get_path_int(PanConf, Sqoe_sampler "/" SloggingEndDate);
            break;
        }


	default:

		pSampler = PROJ_DS_FindSamplerByParam(param);
		E_SET(pSampler, sysStat, PAN_STATUS_FAILURE);
		
		if (PROJ_DS_IsTimestampParam(pSampler, param, &pTsParam))
		{
		locIVec [0] = iVec[pTsParam->sampleIndexOffset];
		samplerParam = SAMPLER_GetTimestampParam(pSampler->handle);
		}
		else
		{
			col = PROJ_DS_FindVirtualParam(pSampler, param);
			E_SET(col >= 0, sysStat, PAN_STATUS_FAILURE);
			locIVec [0] = iVec[projVirtualParams[col].paramIndexOffset];
			locIVec [1] = iVec[projVirtualParams[col].sampleIndexOffset];
			samplerParam = pSampler->virtualParams[col];
		}

		PANOS_LOG_INFO("samplerParam = 0x%08x", samplerParam);
		E_SET(samplerParam != PAN_PARAM_NULL, sysStat, PAN_STATUS_FAILURE);
		sysStat = SAMPLER_GetParamVal(samplerParam, locIVec, pParamVal);
	}

E_EXIT:

	return sysStat;
}

/****************************************************************************************/
static PAN_STAT PROJ_DS_SetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal)
{
     SYSTEM_STATUS sysStat=PAN_STATUS_OK;
     PANOS_DECLARE_FUNCTION("PAN_DS_SetParamVal");
     switch(param)
     {
         case PAN_PARAM_S_PROJ_Username:
         {
             set_set_path_str(PanConf, Scwmp "/" Susername, pParamVal->string.buf);
             mt_cwmp_update_auth_params();
             break;
         }
        case PAN_PARAM_S_PROJ_Password:
        {
             set_set_path_str(PanConf, Scwmp "/" Spassword, pParamVal->string.buf);
             mt_cwmp_update_auth_params();
             break;
        }
        case PAN_PARAM_S_PROJ_ProvisioningCode:
        {
            PAN_ATTR_VAL attrVal;
            attrVal.dt = PAN_DATATYPE_string;
            attrVal.ds.string.buf = pParamVal->string.buf;
            PAN_CONF_ATTR_Set(PANMW_ATTR_CODE_S_PROV_CODE, &attrVal);
	    set_set_path_str(rg_conf, Scwmp "/" Sprovisioning_code, pParamVal->string.buf);
            break;
        }
        case PAN_PARAM_U_MON_SignalLoggingInterval:
        {
            if (isValidQOEValue(param, pParamVal->uint32))
            {
                SetLoggingInterval(pParamVal->uint32);
            }
            else
            {
                sysStat = PAN_STATUS_FAILURE;
            }
            break;
        }
        case PAN_PARAM_U_MON_SignalLogFallbackDuration:
        {
            if (isValidQOEValue(param, pParamVal->uint32))
            {
                /*set the new logging duration in the set. This shouldn't have any effect
                  on the logging interval currently set*/
                SetFallbackDuration(pParamVal->uint32);
            }
            else
            {
                sysStat = PAN_STATUS_FAILURE;
            }
            break;
        }
        default:
        {
            PANOS_LOG_INFO("Unable to resolve param name: param %d", param);
            sysStat = PAN_STATUS_FAILURE;
        }
     }/*end switch param*/
     return sysStat;
}

/*********************************************************************************/
static void SetFallbackDuration(uint32_t newVal)
{
    uint32_t oldFallback = 0;
    time_t endTime = 0;
    uint32_t defaultInterval = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_QOE_SAMPLER__LOGGING_INTERVAL)->ds.uint32;
    uint32_t interval = set_get_path_u32(PanConf, Sqoe_sampler "/" SloggingInterval);
    PANOS_DECLARE_FUNCTION("SetFallbackDuration");

    /*get the old fallback before modifying it*/
    oldFallback = set_get_path_u32(PanConf, Sqoe_sampler "/" SfallbackDuration);
    /*set new duration and end time in the set*/
    set_set_path_u32(PanConf, Sqoe_sampler "/" SfallbackDuration, newVal);
    endTime = PANOS_TIME_GetTime()+newVal;
    set_set_path_int(PanConf, Sqoe_sampler "/" SloggingEndDate, endTime);
    /*if old fallbackDuration was 0, or the interval is the same as default */
    /*means there's no active qoe and therefore*/
    /*no need to change anything in the  sampling*/
    PANOS_LOG_INFO("BEFORE Set Fallback called interval %d, fallback %d, endTime %d", interval, newVal, endTime);
    if ((oldFallback != 0) || (defaultInterval != interval))
    {
        PAN_PARAM param = PAN_PARAM_U_MON_SignalLoggingInterval;
        /*get the existing interval and call SetInterval with same interval and new loggingEndDate*/
        SAMPLER* pSampler = PROJ_DS_FindSamplerByParam(param);
        PANOS_LOG_INFO("Set Fallback called interval %d, falback %d, endTime %d", interval, newVal, endTime);
        SAMPLER_SetInterval(interval, endTime, pSampler->handle);
    }
    
}
/*********************************************************************************/

/*******************************************************************************/
/*name: isValidQOEValue*/
/*description: check the value is in the range of values defined in the config file.*/
/*currently valid only for logging interval and fallback duration parameters*/
/*******************************************************************************/
static bool isValidQOEValue(PAN_PARAM param, uint32_t val)
{
    uint32_t minValue = 0;
    uint32_t maxValue = 0;
    bool ret = true;
    PANOS_DECLARE_FUNCTION("isValidQOEValue");
    /*get min and max values according to param*/
    switch (param)
    {
        case PAN_PARAM_U_MON_SignalLoggingInterval:
        {
            minValue = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_QOE_SAMPLER__LOGGING_INTERVAL_MIN_VAL)->ds.uint32;
            maxValue = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_QOE_SAMPLER__LOGGING_INTERVAL_MAX_VAL)->ds.uint32;
            /*if both 0 mans not set, take default*/
            if ((minValue == 0) && (maxValue == 0))
            {
                minValue = DEFAULT_LOGGING_INTERVAL_MIN_VALUE;
                maxValue = DEFAULT_LOGGING_INTERVAL_MAX_VALUE;
            }
            break;
        }
        case PAN_PARAM_U_MON_SignalLogFallbackDuration:
        {
            minValue = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_QOE_SAMPLER__FALLBACK_DURATION_MIN_VAL)->ds.uint32;
            maxValue = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_QOE_SAMPLER__FALLBACK_DURATION_MAX_VAL)->ds.uint32;
            /*if both 0 mans not set, take default*/
            if ((minValue == 0) && (maxValue == 0))
            {
                minValue = DEFAULT_FALLBACK_DURATION_MIN_VALUE;
                maxValue = DEFAULT_FALLBACK_DURATION_MAX_VALUE;
            }

            break;
        }
        default:
        {
            PANOS_LOG_INFO("Function used for invalid parameter: %d", param);
            PANOS_LOG_ASSERT(0);
            break;
        }
    }
    /*check validity*/
    if ((val < minValue) || (val > maxValue))
    {
        PANOS_LOG_WARN("The provided value %d is out of range, expected: min = %d, max = %d", val, minValue, maxValue);
        ret = false;
    }
    return ret;
}

/*******************************************************************************/
/*Set Logging interval*/
/******************************************************************************/



static void SetLoggingInterval(uint32_t newVal)
{
    (void)PAN_MT_CallByVal(SetLoggingInterval_MonitorSignal, &newVal, sizeof(newVal));
    return;
}


static void SetLoggingInterval_MonitorSignal(void* data)
{
    SYSTEM_STATUS stat = PAN_STATUS_OK;
    time_t loggingEndTime = 0; 
    
    uint32_t newVal = *((uint32_t*)data);

    PANOS_DECLARE_FUNCTION("SetSignalLoggingInterval_MonitorSignal");

    /*set the interval value in the set*/
    set_set_path_u32(PanConf, Sqoe_sampler "/" SloggingInterval, newVal);

    /*get logging end time from the set*/
    loggingEndTime = set_get_path_int(PanConf, Sqoe_sampler "/" SloggingEndDate);

    /*set the end time for this interval*/
    PANOS_LOG_INFO("Set interval: %d, loggingEndTime: %d", newVal, loggingEndTime);
    stat = SAMPLER_SetInterval(newVal, loggingEndTime, GetTunerSamplerHandle());
    /*reset counter*/
    set_set_path_u32(PanConf, Sqoe_sampler "/" SwindowFullCounter, 0);

    E(stat);
    
E_EXIT:
    return;
}

SAMPLER_h GetTunerSamplerHandle()
{
   SAMPLER_h handle = 0; 
   SAMPLER* pSampler;
   PAN_PARAM param = PAN_PARAM_U_MON_SignalLoggingInterval;
   pSampler = PROJ_DS_FindSamplerByParam(param);
   if (pSampler != NULL)
   {
       handle = pSampler->handle;
   }
   return handle;
   
}

/*******************************************************************************/
/*RestoreLoggingInterval*/
/******************************************************************************/
void restoreLoggingInterval(void* data)
{
    SAMPLER_h handle = (SAMPLER_h)data;
    uint32_t defaultInterval;
    SYSTEM_STATUS stat = PAN_STATUS_OK;
    PAN_ABSTRACT_DATA pVal;
    PAN_PARAM_IVECTOR_t indexes = PAN_PARAM_IVECTOR_INITIALIZER;
    PANOS_DECLARE_FUNCTION("restoreLoggingInterval");
	memset(&pVal, 0, sizeof(pVal));
    /*get default logging interval*/
    defaultInterval = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_QOE_SAMPLER__LOGGING_INTERVAL)->ds.uint32;

    //set default values in the set
    set_set_path_int(PanConf, Sqoe_sampler "/" SfallbackDuration, 0);
    set_set_path_u32(PanConf, Sqoe_sampler "/" SloggingInterval, defaultInterval);
    
    /*decided not to reset counter when logging counter disabled*/
    /*it will continue counting but not send notification*/
    //set_set_path_u32(PanConf, Sqoe_sampler "/" SwindowFullCounter, 0);

    stat = SAMPLER_SetInterval(defaultInterval, 0, handle);
    PANOS_LOG_INFO("restoring logging interval default value: %d", defaultInterval);

    pVal.dt = PAN_DATATYPE_uint32;
    pVal.ds.uint32 = defaultInterval;    
    PAN_NotifyValChanged(PAN_PARAM_U_MON_SignalLoggingInterval, indexes, &pVal);
    return;
}

/******************************************************************************/
/*Notify counter change*/
/******************************************************************************/
void notifyCounterChange(void* data)
{
   /*check whether logging interval enabled*/
   //time_t endTime = set_get_path_int(PanConf, Sqoe_sampler "/" SloggingEndDate);
   uint32_t interval = set_get_path_u32(PanConf, Sqoe_sampler "/" SloggingInterval);
   PAN_ABSTRACT_DATA pVal;
   PANOS_DECLARE_FUNCTION("notifyCounterChange");
   memset(&pVal, 0, sizeof(pVal));
   pVal.dt = PAN_DATATYPE_uint32;
   pVal.ds.uint32 = set_get_path_u32(PanConf, Sqoe_sampler "/" SwindowFullCounter)+1;
   set_set_path_u32(PanConf, Sqoe_sampler "/" SwindowFullCounter, pVal.ds.uint32);
   PANOS_LOG_INFO("notifycounterChange: interval: %d", interval);
   /*if logging interval enabled*/
   if (interval != 0)
   {
       PAN_PARAM_IVECTOR_t indexes = PAN_PARAM_IVECTOR_INITIALIZER;
       PAN_NotifyValChanged(PAN_PARAM_U_MON_SignalRFLogFullCouner, indexes, &pVal);
   }
   return;
}
/*****************************************************************************/
/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static SYSTEM_STATUS PROJ_DS_GetNextParamIndex(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, uint32_t dimension, uint32_t *pIndex)
{
	SYSTEM_STATUS   sysStat = PAN_STATUS_OK;
	int32_t		 col;
	SAMPLER*		pSampler;
	PAN_PARAM_VAL   paramVal;
        PROJ_TS_VIRTUAL_PARAM*  pTsParam;


	PANOS_DECLARE_FUNCTION("PROJ_DS_GetParamIndexRange");

	switch(param)
	{
		case VIRTUAL_PARAM_U_DUMMY_VOD_FREQUENCY_i:
		case VIRTUAL_PARAM_U_DUMMY_TEST_SIGNAL_STANDARD_i:
		case VIRTUAL_PARAM_U_DUMMY_TEST_SIGNAL_ADVANCED_i:
			{
				struct { PAN_PARAM virt; PAN_PARAM mw;} indexResolvers[]=
				{
					{VIRTUAL_PARAM_U_DUMMY_VOD_FREQUENCY_i, PAN_PARAM_I_NETWORK_INFO_VOD_FREQUENCY_NUM_ENTRIES},
					{VIRTUAL_PARAM_U_DUMMY_TEST_SIGNAL_STANDARD_i, PAN_PARAM_I_TEST_SIGNAL_STANDARD_NUM_ENTRIES},
					{VIRTUAL_PARAM_U_DUMMY_TEST_SIGNAL_ADVANCED_i, PAN_PARAM_I_TEST_SIGNAL_ADVANCED_NUM_ENTRIES},
				};
				int i;
				for (i = 0U; i<sizeof(indexResolvers)/sizeof(indexResolvers[0]); i++)
				{
					if (indexResolvers[i].virt==param)
					{
						param=indexResolvers[i].mw;
						break;
					}
				}
				sysStat = DCF_GetParamVal(param, iVec, &paramVal); E(sysStat);
				if (*pIndex<paramVal.int32)
				{
					(*pIndex)++;
				}
				else
				{
					(*pIndex)=0U;
				}
				break;
			}
		default:
			pSampler = PROJ_DS_FindSamplerByParam(param);
			E_SET(pSampler, sysStat, PAN_STATUS_FAILURE);

                        if (PROJ_DS_IsTimestampParam(pSampler, param, &pTsParam))
                        {

                            if (dimension == pTsParam->paramIndexOffset) /* num of param instances */
                            {
				sysStat = DCF_GetNextParamIndex(pTsParam->param, iVec, 0U, pIndex);
				E_SET(IS_OK(sysStat), sysStat, PAN_STATUS_FAILURE);
                            }
                            else if (dimension == pTsParam->sampleIndexOffset) /* num of samples */
                            {
				int tmp = SAMPLER_GetSize(pSampler->handle);
				*pIndex = (*pIndex)<tmp ? (*pIndex)+1: 0U;
                            }
                            else
                            {
                                /* this must be a result of index verification.
                                      This index is meaningless, since the same timestamp is used
                                         for all multi-instance parameters, a big enough number 
                                            is returned so it will exceed any number requested by ACS. In practice 
                                               size is bounded by the number of tuners which is much smaller
                                               then the given value */
                                *pIndex = 0;
                            }
                        }
                        else
                        {
                            col = PROJ_DS_FindVirtualParam(pSampler, param);
                            E_SET(col >= 0, sysStat, PAN_STATUS_FAILURE);
                            
                            if (dimension == projVirtualParams[col].paramIndexOffset) /* num of param instances */
                            {
				sysStat = DCF_GetNextParamIndex(pSampler->schema[col].param, iVec, 0U, pIndex);
				E_SET(IS_OK(sysStat), sysStat, PAN_STATUS_FAILURE);
                            }
                            else if (dimension == projVirtualParams[col].sampleIndexOffset) /* num of samples */
                            {
				int tmp = SAMPLER_GetSize(pSampler->handle);
				*pIndex = (*pIndex)<tmp ? (*pIndex)+1: 0U;
                            }
                            else
                            {
				E_SET(false, sysStat, PAN_STATUS_FAILURE);
                            }
                        }
			break;
        }
	sysStat = PAN_STATUS_OK;

E_EXIT:

	return sysStat;
}


/*----------------------------------------------------------------------------*\
  Description: Returns the sampler's schema column of the specified virtual param
  Returns	: -1 in case of failure
  Paremeters :
\*----------------------------------------------------------------------------*/
static int32_t PROJ_DS_FindVirtualParam(SAMPLER* pSampler, PAN_PARAM virtualParam)
{
	PROJ_VIRTUAL_PARAM*	 pProjVirtualParam;
	uint32_t				col;
	bool					found = false;

	PANOS_DECLARE_FUNCTION("PROJ_DS_FindVirtualParam");

	for (pProjVirtualParam = pSampler->projVirtualParams, col = 0 ;
		 pProjVirtualParam->param != PAN_PARAM_NULL ;
		 pProjVirtualParam++, col++)
	{
		if (pProjVirtualParam->param == virtualParam)
		{
			found = true;
			break;
		}
	}

	if (!found)
	{
		col = -1;
	}

	return col;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static bool PROJ_DS_IsTimestampParam(SAMPLER* pSampler, PAN_PARAM param, PROJ_TS_VIRTUAL_PARAM** ppTsParam)
{
	PROJ_TS_VIRTUAL_PARAM*  pTsParam;
	bool					found = false;

	PANOS_DECLARE_FUNCTION("PROJ_DS_IsTimestampParam");

	for (pTsParam = pSampler->projTsVirtualParams ;
		 pTsParam->param != PAN_PARAM_NULL ;
		 pTsParam++)
	{
		if (pTsParam->param == param)
		{
			found = true;
			break;
		}
	}

	if (ppTsParam != NULL)
	{
		*ppTsParam = pTsParam;
	}
	return found;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static SAMPLER* PROJ_DS_FindSamplerByParam(PAN_PARAM param)
{
	SAMPLER*	pSampler = NULL;

	if (PROJ_DS_IsTimestampParam(&sampler, param, NULL)  ||
		PROJ_DS_FindVirtualParam(&sampler, param) >= 0)
	{
		pSampler = &sampler;
	}

	return pSampler;
}

static void PROJ_DS_SampleTemperature(void *data)
{
	uint32_t currentVal;
	PAN_PARAM_VAL val;
	PAN_PARAM_IVECTOR_t iVec = PAN_PARAM_IVECTOR_INITIALIZER;
	struct timespec currentT;
	time_t prevT = data ? *(time_t*)data : 0;
	
	PANOS_DECLARE_FUNCTION("PROJ_DS_SampleTemperature");

	PANOS_TIME_GetMonotonic(&currentT);
	
	/* prevT may be zero if previous reading was below the limit,
	   the value may be larger than current time if someone tampered with
	   the clock */
	if(prevT)
	{
		currentVal = set_get_path_u32(PanConf, Sproj_params "/" Stime_over_max_temp);
		PANOS_LOG_INFO("incrementing time over max temp=%u by %u secs", currentVal, (uint32_t)(currentT.tv_sec - prevT));
		currentVal += (uint32_t)(currentT.tv_sec - prevT);
		set_set_path_u32(PanConf, Sproj_params "/" Stime_over_max_temp, currentVal);
		PAN_CONF_SaveConf();
	}

	currentT.tv_sec = 0;
	/* patch until official type is updated */
	if((PAN_STATUS_OK == DCF_GetParamVal(PAN_PARAM_I_INFO_STB_TEMPERATURE, iVec, &val)) && (val.int32 >= 50))
	{
		PANOS_TIME_GetMonotonic(&currentT);
	}

	PAN_MT_DelayedCallByVal(PROJ_DS_SampleTemperature, &(currentT.tv_sec), sizeof(currentT.tv_sec),
							TEMPERATURE_SAMPLING_INTERVAL*1000U, &temperatureSamplerCallH);

	return;
}

static SYSTEM_STATUS PROJ_DS_enableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const int32_t *iVec)
{
	SYSTEM_STATUS sysStat = PANMW_STAT_NOT_SUPPORTED;
	PANOS_DECLARE_FUNCTION("PROJ_DS_enableValChangeNotification");
	PANOS_LOG_FN_ENTRY();
	if ((PAN_PARAM_U_MON_SignalLoggingInterval==param)|| (PAN_PARAM_U_MON_SignalRFLogFullCouner == param))
	{
			sysStat=PAN_STATUS_OK;
	}
	return sysStat;
}

static void PROJ_DS_disableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const int32_t *iVec)
{
	PANOS_DECLARE_FUNCTION("PROJ_DS_disableValChangeNotification");
	PANOS_LOG_FN_ENTRY();
}

/**************************************************************************************************/
/*Reboot and reset functions for KDG *************************************************************/
/**************************************************************************************************/


PANMW_STAT PROJ_DS_Reboot(void)
{
    SYSTEM_STATUS status = PANMW_STAT_OK;
    PANOS_DECLARE_FUNCTION("PROJ_DS_Reboot");
    PANOS_LOG_INFO("REBOOT INITIATED");

    status = PAN_CMD_Exec("Reboot", "", "", false, NULL);
  
    return status;
}

/**********************************************************************************************/


PAN_GROUP_NAME_t panGroupNameTable[PAN_GROUP_LAST] = {
{ PAN_GROUP_MW                   , "MW" },
{ PAN_GROUP_PAN                  , "PAN" },
{ PAN_GROUP_PROJ                  , "PROJ" },
};

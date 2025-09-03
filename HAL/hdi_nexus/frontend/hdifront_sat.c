/****************************************************************************
    Header file Inclusion
****************************************************************************/

#include <math.h>

#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdievent.h"
#include "hdifront_sat_lnb.h"

#include "bstd.h"
#include "bkni.h"

#include "nexus_base.h"
#include "nexus_frontend.h"
#include "nexus_frontend_satellite.h"

#ifndef NEXUS_BCM_HDI_TWEAK
#include "nexus_frontend_7346.h"
#include "bkni_event_group.h"
#endif //NEXUS_BCM_HDI_TWEAK

#include "ntimer.h"
#include "bspcfg.h"
#include "bcmtaskpriority.h"
#include "hdifront_impl.h"
#include "hdifront_sat.h"
#include "diagout.h"
#include "tuner.h"

BDBG_MODULE(hdifront_sat);

#ifdef _DEBUG
#define DBG_MSG_FRONTEND_SAT(X)			NEXUS_SHIM_MSG(X)
#define DBG_WRN_FRONTEND_SAT(X) 		NEXUS_SHIM_WRN(X)
#define DBG_ERR_FRONTEND_SAT(X) 		NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_FRONTEND_SAT(X)
#define DBG_WRN_FRONTEND_SAT(X)
#define DBG_ERR_FRONTEND_SAT(X)
#endif //_DEBUG

typedef enum _frontend_type
{
    FRONTEND_INVALID,
    FRONTEND_SATELLITE  = 0x0001,
    FRONTEND_CABLE      = 0x0002,
    FRONTEND_TERRISTRIAL= 0x0004,
    FRONTEND_MEMORY     = 0x0008,
    FRONTEND_IP         = 0x0010
}FRONTEND_TYPE_EX;

typedef enum
{
	SATELLITE_DVB_S,
	SATELLITE_DVB_S2,
	SATELLITE_ABS_S,
	CABLE_ANNEX_A,
	CABLE_ANNEX_B,
	CABLE_ANNEX_C,
	CABLE_ANNEX_D,
	CABLE_ANALOGUE,
	CABLE_DVB_C2,
	TERR_DVB_T,
	TERR_DVB_T2,
	TERR_ATSC,
	TERR_ISDB_T,
	TERR_ANALOGUE,
}TUNER_MODE;

typedef struct fe_modulation
{
    ULONG  qam; /* QAM_MODE  */
    ULONG  psk;
    ULONG  analogue;
    ULONG  vsb;   /* ATSC_MODULATION */
}DTTV_FRONTEND_MODULATION;

typedef struct digital_fe_caps
{
    TUNER_MODE           		mode; /* TERRESTRIAL based TUNER_MODE */
    DTTV_FRONTEND_MODULATION  	mod;
    UBYTE                		reserved[32];
} DIGITAL_FRONTEND_CAPSXT;

typedef struct cable_fe_caps
{
    TUNER_MODE 	mode; /* cable based TUNER_MODE */
    void*       extension_info;
    ULONG       tuning_step;
    BOOLEAN     auto_scanning;
    BOOLEAN     analogue_fe;
    BOOLEAN     auto_symbol;
    USHORT      supported_qam_bitmap; /* QAM_TYPE */
    USHORT      channel_width;
    USHORT      capture_range;
    UBYTE       reserved[32];
} CABLE_FRONTEND_CAPS;

typedef struct _fe_device
{
    FRONTEND_TYPE_EX    fe_caps;    /* Front end FRONTEND_**/
    ULONG               reserved;	/* reserved */
}FE_CAPABILITIES;

typedef struct sat_fe_caps
{
    TUNER_MODE			mode;			/* Satellite based TUNER_MODE */
    SAT_MODULATION_CAPS mod; 			/* from SAT_FRONT_END_CAPS */
    SAT_ROLLOFF_CAPS    rolloff; 		/* from SAT_FRONT_END_CAPS */
    BOOLEAN             bLnbVoltage;    /* from CORESetLnbSupportedModesXt */
    BOOLEAN             bLnbCurrent;    /* from CORESetLnbSupportedModesXt */
    BOOLEAN             bLnbPulse;   	/* from CORESetLnbSupportedModesXt */
    UBYTE               reserved[32];
}SAT_FRONTEND_CAPS;

typedef struct rf_fe_caps
{
	FRONTEND_TYPE_EX	fe_type; 		/* anyone of FRONTEND_*; it will be used to identify the caps from union */
	ULONG            	min_frequency;  /* from CORESetRfRangeXt */
	ULONG            	max_frequency;  /* from CORESetRfRangeXt */

	union
	{
		SAT_FRONTEND_CAPS		satCaps;
		CABLE_FRONTEND_CAPS		cableCaps;
		DIGITAL_FRONTEND_CAPSXT	terrCaps;
		UBYTE					reserved[64];
	}u;

}RF_FE_CAPS;

typedef struct fe_caps
{
   ULONG        fe_types;  		/* one or more combination of FRONTEND_TYPE */
   UBYTE        device_no;  	/* device number of the tuner */
   UBYTE        numOfCaps;  	/* number of tuner Caps included in *pTunerCaps */
   RF_FE_CAPS   *pTunerCaps; 	/* (numOfCaps * sizeof(RF_FE_CAPS)) shall be allocated to this pointer to retrieve FE caps */
}FRONTEND_CAPABILITIES;

 /**
 * min and max tuning frequency in KHz for satellite tuner.
 */
#ifdef WIDEBAND_TUNING
#define MIN_DTTV_FREQ_KHZ           250000  /**< 250MHz */
#define MAX_DTTV_FREQ_KHZ           2150000 /**< 2150MHz */
#else
#define MIN_DTTV_FREQ_KHZ           950000  /**< 950MHz */
#define MAX_DTTV_FREQ_KHZ           2150000 /**< 2150MHz */
#endif

static const TunerCapsDVBS dvbs_tuner_caps =  {
    .frequencyMin           =   MIN_DTTV_FREQ_KHZ,  /**< frequencyMin in KHz */
    .frequencyMax           =   MAX_DTTV_FREQ_KHZ,  /**< frequencyMax in KHz */
    .symbolRateMin          =   1000000,            /**< symbolRateMin in symbols per sec */
    .symbolRateMax          =   45000000,           /**< symbolRateMax in symbols per sec */
    .fecs                   =   TUNER_FEC_AUTO | TUNER_FEC_1_2 | TUNER_FEC_2_3 | TUNER_FEC_3_4 |
                                TUNER_FEC_5_6  | TUNER_FEC_7_8, /**< FEC code rate */
    .carrierLockTimeMax     =   1000,               /**< carrierLockTimeMax */
    .signalStrengthMin      =   0,                  /**< signalStrengthMin, about -127.5dBm */
    .signalStrengthMax      =   255,                /**< signalStrengthMax, about 0dBm */
    .numLNBConnections      =   1,        /**< numLNBConnections */ //CDI_NUM_LNB
};

static const TunerCnrCaps cnr_caps = {
    .cnrMin                 = 0,
    .cnrMax                 = 255,
    .cnrDelay               = 0,
    .cnrScaleFactor         = 1,
};

static UBYTE bcm_tuner_p_get_cnr(unsigned snr_estimate);

/****************************************************************************
    This should be defined in hdifront.h
****************************************************************************/
#ifdef BSPCFG_DISEQC_TWOPOINTZERO
extern HDI_STATUS COREDiseqcResponseXt( DEVICE_NO 	device_no,
										USHORT 		response_len,
										const UBYTE *response,
										TAG 		tag);
#endif

/* aychella/07May2018 - this api is not required. it will be handled for specific fe */
#if 0
void* GetFrontendHandleForAssociatedInputband(ULONG uInputBand)
{
	int 				loop	= 0;
	BCMFRONT_SAT_Tuner *pTuner	= NULL;

	for(loop = 0; loop < NEXUS_CONFIG_NUM_TUNER_DEVICES; loop++)
	{
		pTuner = &(gSatContext.astTuners[loop]);

		if(pTuner->InputBand == uInputBand)
		{
			return pTuner->frontend;
		}
	}
	DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv Inp Band [%ld] Tuner Devices [%d]\n"
											,	uInputBand
											,	NEXUS_CONFIG_NUM_TUNER_DEVICES ));
	return NULL;
}
#else
void* GetSatFrontendHandleForAssociatedInputband(ULONG uInputBand)
{
	int 				loop	= 0;
	BCMFRONT_SAT_Tuner *pTuner	= NULL;

	for(loop = 0; loop < NEXUS_CONFIG_NUM_TUNER_DEVICES; loop++)
	{
		pTuner = &(gSatContext.astTuners[loop]);

		if(pTuner->InputBand == uInputBand)
		{
			return pTuner->frontend;
		}
	}
	DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv Inp Band [%ld] Tuner Devices [%d]\n"
											,	uInputBand
											,	NEXUS_CONFIG_NUM_TUNER_DEVICES ));
	return NULL;
}
#endif /* #if 0 */


/****************************************************************************
    Initialize the satellite portion of the frontend driver
****************************************************************************/
HDI_STATUS BCMFRONT_Sat_Init(int *num_sat_frontends)
{
    int i;
    int numFrontends;
    BERR_Code rc;
    NEXUS_FrontendCapabilities capabilities;
	const FrontendConfig *pFrontendConfig;

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, ""));

    BKNI_Memset(&gSatContext, 0x00, sizeof(gSatContext));

	rc = GetFrontendConfig(&pFrontendConfig);
	if(rc)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",	rc));
        return rc;
    }

    /* General purpose frontend mutex */
    rc = BKNI_CreateMutex(&(gSatContext.hFrontendMutex));
	if(rc)
	{
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",	rc));
        return rc;
    }

    /* Loop through the NEXUS frontends and find the satellite FEs */
    numFrontends = 0;

	for (i = 0; i < NEXUS_CONFIG_NUM_TUNER_DEVICES; i++)
	{
		NEXUS_FrontendHandle 			frontend 		= NULL;
		NEXUS_FrontendDiseqcSettings 	diseqcSettings	= {0};

		// Configuration to acquire the frontend handle as nexus client.
    	NEXUS_FrontendAcquireSettings settings = {0};

    	NEXUS_Frontend_GetDefaultAcquireSettings(&settings);

    	settings.mode	= NEXUS_FrontendAcquireMode_eByIndex;
		settings.index	= i;
		frontend	   	= NEXUS_Frontend_Acquire(&settings);

		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "i %d, frontend 0x%X",	i, frontend));

		if (NULL != frontend)
		{
			memset(&capabilities, 0, sizeof(capabilities));
			NEXUS_Frontend_GetCapabilities(frontend, &capabilities);
		}

		if(capabilities.satellite)
		{
			BCMFRONT_SAT_Tuner * pTuner = &(gSatContext.astTuners[numFrontends]);

			/* Found a satellite tuner. Initialize our tuner context */
			pTuner->frontend = frontend;
			pTuner->InputBand	= i;

			//NEXUS_CallbackDesc_Init(&(pTuner->cbDiseqcComplete));

			pTuner->cbDiseqcComplete.callback = BCMFRONT_P_Diseqc_Callback;
			pTuner->cbDiseqcComplete.context = pTuner;
			pTuner->cbDiseqcComplete.param = numFrontends;
			pTuner->pFrontendSatConfig = &pFrontendConfig->sat[numFrontends];

			/* Initialize the synchronization objects required to handle diseqc commands */
			rc = BKNI_CreateMutex(&(pTuner->hDiseqcMessageMutex));
			if(rc)
			{
	            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",	rc));
	            return rc;
            }

			rc = BKNI_CreateEvent(&(pTuner->hDiseqcSendEvent));
			if(rc)
			{
	            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",	rc));
	            return rc;
            }

			rc = BKNI_CreateEvent(&(pTuner->hDiseqcDoneEvent));
			if(rc)
			{
	            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",	rc));
	            return rc;
            }

            /* Create a diseqc "send" task. We have multiple entry points that must be serialized,
               plus we need to wait for a diseqc command to successfully complete before we can
               issue the next command. The easiest way to do this will be with a serialization
               task.
            */
            {
                unsigned int taskPriority;
                NEXUS_ThreadSettings threadSettings;

                NEXUS_Thread_GetDefaultSettings(&threadSettings);

				if(!BCMTaskMgr_GetTaskPriority(eTaskPriorityBand_Normal, &taskPriority))
				{
					DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "get task priority failed"));
                    BDBG_ASSERT(0);
                }

                threadSettings.priority = taskPriority;
                NEXUS_Thread_Create("BCMFRONT_P_DiseqcSendTask", BCMFRONT_P_DiseqcSendTask, (void *)pTuner, &threadSettings);
            }

			/*Diseqc TX mode setting*/
			NEXUS_Frontend_GetDiseqcSettings(pTuner->frontend, &diseqcSettings);

			diseqcSettings.toneMode		= pTuner->pFrontendSatConfig->diseqc.eToneMode;
			diseqcSettings.toneBurst	= NEXUS_FrontendDiseqcToneBurst_eNone;

			rc = NEXUS_Frontend_SetDiseqcSettings(pTuner->frontend, &diseqcSettings);
			if(rc)
			{
				DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",	rc));
				return rc;
			}

			/* After setting Diseqc Tone TX mode, Reset need to be called*/
			rc = NEXUS_Frontend_ResetDiseqc(pTuner->frontend, 0x0);
			if(rc)
			{
				DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",	rc));
				return rc;
			}

			/*Nexus doesn't intialise diseqc params, so HDI need to initialise diseqc params as to chip default*/
			NEXUS_Frontend_GetDiseqcSettings(pTuner->frontend, &diseqcSettings);

			/* Initially we set the disqqc as 18v with horizontal polarization
			 * with 22Khz off as low band as initiallization.
			 */
			diseqcSettings.lnbEnabled 	= TRUE;
			diseqcSettings.voltage		= NEXUS_FrontendDiseqcVoltage_e18v;
			diseqcSettings.toneEnabled	= FALSE;

			rc = NEXUS_Frontend_SetDiseqcSettings(pTuner->frontend, &diseqcSettings);
			if(rc)
			{
				DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",	rc));
				return rc;
			}

			rc = BKNI_CreateMutex(&(pTuner->hStateMachineMutex));
			if(rc)
			{
				DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",	rc));
				return rc;
			}

			//rc = BCMFRONT_InitLNB(i);
			if(rc)
			{
				DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",	rc));
				rc = BERR_SUCCESS;
			}

			//rc = BCMFRONT_EnableLNB(i, HORIZONTAL);
			if (rc)
			{
				DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",	rc));
				rc = BERR_SUCCESS;
			}

			pTuner->ePolarizationMode 	= VOLTAGE_MODE;
			pTuner->polarisation 		= HORIZONTAL;

			/* Bump the count and range check */
			numFrontends++;

			if (numFrontends >= BSPCFG_NUM_SATTUNERS)
			{
				break;
			}
		}
	}

    if ( numFrontends < BSPCFG_NUM_SATTUNERS )
	{
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Platform has %d frontends. Only %d supported, capabilities.satellite %d",BSPCFG_NUM_SATTUNERS, numFrontends, capabilities.satellite));
    }
    gSatContext.ulNumSatTuners = numFrontends;
    *num_sat_frontends = numFrontends;
    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%d tuners", gSatContext.ulNumSatTuners)) ;

    return OK;
}

/****************************************************************************
    Active a satellite frontend
****************************************************************************/
HDI_STATUS BCMFRONT_Sat_ActivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no)
{
    HDI_STATUS hdiStatus = OK;
    BCMFRONT_SAT_Tuner * pTuner;

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xconn=0x%lx, device_no=%ld", xconnection, device_no));

    if (device_no >= gSatContext.ulNumSatTuners)
	{
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device_no %ld", device_no));
        return PARAMETER_ERROR;
    }

    pTuner = &gSatContext.astTuners[device_no];

    BKNI_AcquireMutex(gSatContext.hFrontendMutex);

    if (pTuner->usageCount >= pTuner->pFrontendSatConfig->uMaxXconnections)
	 {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld in use max %d times"
		  													,	device_no
		  													,	pTuner->pFrontendSatConfig->uMaxXconnections ));
        hdiStatus = MAX_XCONNECTIONS_ASSIGNED;
        goto errComplete;
    }

    pTuner->xconn[pTuner->usageCount] = xconnection;
    pTuner->usageCount++;

errComplete:
    BKNI_ReleaseMutex(gSatContext.hFrontendMutex);

    return hdiStatus;
}

/****************************************************************************
    Deactivate a satellite frontend
****************************************************************************/
HDI_STATUS BCMFRONT_Sat_DeactivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no)
{
    int i;
    int j;
    HDI_STATUS hdiStatus = OK;
    BCMFRONT_SAT_Tuner * pTuner;

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xconn=0x%lx, device_no=%ld", xconnection, device_no));

	if(device_no >= gSatContext.ulNumSatTuners)
	{
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld not exist.", device_no));
        return PARAMETER_ERROR;
    }

    pTuner = &gSatContext.astTuners[device_no];

    BKNI_AcquireMutex(gSatContext.hFrontendMutex);

	for ( i = 0; i < pTuner ->usageCount; i++ )
	{
		if ( pTuner->xconn[i] == xconnection )
		{
            /* Shift all other xonnection entries to the front of the array */
			for ( j = i; j < pTuner ->usageCount - 1; j++ )
			{
                pTuner->xconn[j] = pTuner->xconn[j+1];
            }

            break;
        }
    }

	if ( i < pTuner->usageCount )
	{
        pTuner->xconn[pTuner->usageCount] = 0;
        pTuner->usageCount--;

		DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Frontend device %ld deactivated xconn 0x%lx (%d)."
														,	device_no
														,	xconnection
														,	pTuner ->usageCount ) );
	}
	else
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld is not in use." ,device_no));
        hdiStatus = NOT_OK;
        goto errComplete;
    }

errComplete:
    BKNI_ReleaseMutex(gSatContext.hFrontendMutex);

    return hdiStatus;
}

/****************************************************************************
    Return the RF signal strength for the sateliite frontend
****************************************************************************/
HDI_STATUS BCMFRONT_Sat_GetRfSignalStrengthCapXt(DEVICE_NO device_no, RF_STRENGTH_CAPS *strength_caps_p)
{
    HDI_STATUS hdiStatus = OK;

    if (device_no >= gSatContext.ulNumSatTuners)
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld does not exist.", device_no));
        return PARAMETER_ERROR;
    }

    BKNI_AcquireMutex(gSatContext.hFrontendMutex);

    strength_caps_p->signal_strength_min = dvbs_tuner_caps.signalStrengthMin;
    strength_caps_p->signal_strength_max = dvbs_tuner_caps.signalStrengthMax;

errComplete:
    BKNI_ReleaseMutex(gSatContext.hFrontendMutex);

    return hdiStatus;
}

HDI_STATUS BCMFRONT_Sat_GetRfSignalStrengthXt(DEVICE_NO device_no, UBYTE *signal_strength_p)
{
    NEXUS_Error rc;
    HDI_STATUS hdiStatus = OK;
    BCMFRONT_SAT_Tuner * pTuner;
    NEXUS_FrontendSatelliteStatus satStatus;

    if (signal_strength_p == NULL)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NULL signal strength pararm."));
        return PARAMETER_ERROR;
    }

    if (device_no >= gSatContext.ulNumSatTuners)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld does not exist.", device_no));
        return PARAMETER_ERROR;
    }

    pTuner = &(gSatContext.astTuners[device_no]);

    BKNI_AcquireMutex(gSatContext.hFrontendMutex);

    rc = NEXUS_Frontend_GetSatelliteStatus(pTuner->frontend, &satStatus);

	if (rc != NEXUS_SUCCESS)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Get Satellitestauts EC %d \n", rc));
        hdiStatus = NOT_OK;
        goto errComplete;
    }

	/* Use SNR to measure the signal strength */
	*signal_strength_p = 0;

	if (satStatus.demodLocked)
	{
		int dbm;
		uint8_t percentage_strength;

		BCMFRONT_P_GetInputPower(0,
								 0,
								 satStatus.rfAgc,
								 satStatus.ifAgc,
								 satStatus.agf,
								 satStatus.frequency,
								 &dbm);
#if (NEXUS_ENABLE_EXTERNAL_LNA == 1)
		/* The LNA gain must be substraced to be more accurate*/
		dbm -= pTuner->pFrontendSatConfig->lna.ulLnaGainShift;
#endif
		DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "dbm = %d", dbm));

		if(dbm >= 0)
		{
			percentage_strength = 100;
		}
		else if(dbm >= -100)
		{
			percentage_strength = 100 + dbm;
		}
		else
		{
			percentage_strength = 0;
		}

		*signal_strength_p = (uint8_t)(((percentage_strength) * 255 + 50)/100);
	}

errComplete:
    BKNI_ReleaseMutex(gSatContext.hFrontendMutex);

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device %ld, strength %d", device_no, *signal_strength_p));

    return hdiStatus;
}

/****************************************************************************
    Return the BERT signal strength for the satellite frontend
****************************************************************************/
HDI_STATUS BCMFRONT_Sat_GetSignalBERXt(DEVICE_NO device_no, ULONG *error_count_p, ULONG *count_window_p)
{
	BCMFRONT_SAT_Tuner * pTuner;

	if (device_no >= gSatContext.ulNumSatTuners)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld does not exist.", device_no));
		return PARAMETER_ERROR;
	}

	if ((error_count_p == NULL) || (count_window_p == NULL))
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NULL signal error_count pararms."));
		return PARAMETER_ERROR;
	}

	pTuner = &(gSatContext.astTuners[device_no]);

    /* These values get modified in the state machine */
    BKNI_AcquireMutex(pTuner->hStateMachineMutex);

	*error_count_p = pTuner->bitErros;
	*count_window_p = pTuner->count_window;

    BKNI_ReleaseMutex(pTuner->hStateMachineMutex);

	return OK;
}

HDI_STATUS BCMFRONT_Sat_GetRfCNRCapabilityXt(DEVICE_NO device_no, RF_CNR_CAPS *cnr_caps_p)
{
    HDI_STATUS hdiStatus = OK;

    cnr_caps_p->cnr_min = cnr_caps.cnrMin;
    cnr_caps_p->cnr_max = cnr_caps.cnrMax;
    cnr_caps_p->cnr_delay = cnr_caps.cnrDelay;
    cnr_caps_p->cnr_scale_factor = cnr_caps.cnrScaleFactor;

    return hdiStatus;
}

HDI_STATUS BCMFRONT_Sat_GetRfCNRXtEx(DEVICE_NO device_no, USHORT* cnr_p)
{
    NEXUS_Error rc;
    HDI_STATUS hdiStatus = OK;
    BCMFRONT_SAT_Tuner * pTuner;
    NEXUS_FrontendSatelliteStatus satStatus;

    if (device_no >= gSatContext.ulNumSatTuners)
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld does not exist.", device_no));
        return PARAMETER_ERROR;
    }

    pTuner = &(gSatContext.astTuners[device_no]);

    BKNI_AcquireMutex(gSatContext.hFrontendMutex);

    rc = NEXUS_Frontend_GetSatelliteStatus(pTuner->frontend, &satStatus);

    if (rc != NEXUS_SUCCESS)
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Get CNR %d \n", rc));
        hdiStatus = NOT_OK;
        goto errComplete;
    }

    if (satStatus.demodLocked)
    {
        *cnr_p = bcm_tuner_p_get_cnr(satStatus.snrEstimate);
    }
    else
    {
        *cnr_p = 0;
    }

errComplete:
    BKNI_ReleaseMutex(gSatContext.hFrontendMutex);

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device %ld, CNR %d", device_no, *cnr_p));

    return hdiStatus;
}

/**
 * Convert Nexus SNR to CDI CNR
 *
 * Nexus SNR estimate is in 1/100dB.
 * CDI CNR is 0.1 dB units between 0 and 255 where:
 *    255 = 25.5 dB
 *      0 = 0 dB
 */
static UBYTE bcm_tuner_p_get_cnr(unsigned snr_estimate)
{
    UBYTE cnr;
    unsigned temp;

    if (snr_estimate > 2550) { /* 2550 = 25.5 dB */
        cnr = 255;
    } else {
        /* Capture rounding error */
        temp = snr_estimate + 5;
        temp /= 10;
        cnr = temp;
    }

    return cnr;
}

/****************************************************************************
    Send a Diseqc command string to the frontend
****************************************************************************/
HDI_STATUS HDISendDiseqcCommandXt(DEVICE_NO device_no, USHORT command_len, const UBYTE *command, TAG tag)
{
	BCMFRONT_SAT_Tuner * pTuner;

	DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %ld, command_len %d, tag %p"
																	,	device_no
																	,	command_len
																	,	tag ));

	if (command == NULL || command_len == 0)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid command_len = %d, command = %d"
																		,	command_len
																		,	command));
		return PARAMETER_ERROR;
	}

	if (device_no >= gSatContext.ulNumSatTuners)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device %ld", device_no));
		return HARDWARE_RESTRICTION;
	}

	pTuner = &(gSatContext.astTuners[device_no]);

	if(pTuner->pFrontendSatConfig->diseqc.bIsDiseqSupported == FALSE)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Front End device %ld does not support Diseqc", device_no));
		return HARDWARE_RESTRICTION;
	}

#if BCMFRONT_DISEQC_DEBUG
	{
		int i;

		DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "command"));

		for (i=0; i<command_len; i++)
		{
			BKNI_Printf("%02x ", command[i]);
		}
		BKNI_Printf("\n");
	}
#endif

	/* bookkeeping */
	if(command_len > BCMFRONT_DISEQC_COMMAND_BUF_SIZE)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "command_len %ld is too long", command_len));
		return PARAMETER_ERROR;
	}

    BKNI_AcquireMutex(pTuner->hDiseqcMessageMutex);

    /* Indicate that this is a new message */
    pTuner->diseqcCommand.bNewMessage = TRUE;
    pTuner->diseqcCommand.tag = tag;
    pTuner->diseqcCommand.length = command_len;

    BKNI_Memcpy(pTuner->diseqcCommand.command, command, command_len);
    BKNI_ReleaseMutex(pTuner->hDiseqcMessageMutex);
    BKNI_SetEvent(pTuner->hDiseqcSendEvent);

	return OK;
}

/****************************************************************************
    Set the upper and lower search boundaries
****************************************************************************/
HDI_STATUS HDISetSatFreqSearchRange(USHORT upper_bound, USHORT lower_bound)
{
    return (FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    Request a satellite frontend lock
****************************************************************************/
HDI_STATUS HDIRequestSatLockXt(DEVICE_NO device_no, MODULATION_PARAMS *modulation_p, RATE_PARAMS *rate_p)
{
    MODULATION_PARAMS_EX stModParamsEx;

    /* HDI4 is setup such that HDIRequestSatLockXt supports parameters for
       DVB-S and HDIRequestSatLockXtEx supports both DVB-S and DVB-S2. Avoid
       duplication of effort -- if HDIRequestSatLockXt is called, fill in
       the missing pieces and funnel everything through HDIRequestSatLockXtEx

       Do some minimal checks to make sure we don't crash...
    */

	printf("%d %s>>%s() - time %u\n", __LINE__, __FILE__, __FUNCTION__, OSTimeGetInMilliSecs());

	if ((modulation_p == NULL) || (rate_p == NULL))
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NULL mod and rat params."));
        return PARAMETER_ERROR;
    }

	DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Bef conversion Freq[%lu] SyRt[%lu] Device No[%d] CodeRate[%d]\n"
													,	modulation_p->frequency
													,	rate_p ->symbol_rate
													,	device_no
													,	rate_p ->code_rate ));

   stModParamsEx.frequency 	= modulation_p->frequency ;/// HDI_FREQUENCY_UNITS;
	stModParamsEx.modulation = modulation_p->modulation;
	rate_p->symbol_rate 	 = rate_p->symbol_rate;

    stModParamsEx.mod_sys = SAT_DVB_S;
    stModParamsEx.rolloff = ROLLOFF_0_35;

    return HDIRequestSatLockXtEx(device_no, &stModParamsEx, rate_p);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIRequestSatLockXtEx(DEVICE_NO device_no,
                      MODULATION_PARAMS_EX *modulation_p,
                      RATE_PARAMS *rate_p)
{
	NEXUS_Error rc;
	HDI_STATUS hdiStatus = OK;
	BCMFRONT_SAT_Tuner * pTuner;
	NEXUS_FrontendSatelliteSettings satSettings;

	unsigned int freq = 0, srate = 0;

	/* validate input parameters */
	if ( ( modulation_p == NULL ) || ( rate_p == NULL ) )
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NULL mod and rat params."));
		return PARAMETER_ERROR;
	}

	if ( device_no >= gSatContext.ulNumSatTuners )
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device %ld", device_no));
		return (PARAMETER_ERROR);
	}

	pTuner = &(gSatContext.astTuners[device_no]);

	DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "device %ld, freq %lu, code_rate %d, sym_rate %lu, mod %lu, sys %lu, rolloff %d"
																	,	device_no
																	,	modulation_p->frequency
																	,	rate_p->code_rate
																	,	rate_p->symbol_rate
																	,	modulation_p->modulation
																	,	modulation_p->mod_sys
																	,	modulation_p->rolloff));

	/* check connection */
	if(pTuner->usageCount == 0)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_XCONNECTION %d",	NO_XCONNECTION));
		/* not call active first */
		hdiStatus = (NO_XCONNECTION);
		goto errComplete;
	}

	/* Qualify FEC rate */
	if( rate_p->code_rate != FEC_NONE && rate_p->code_rate != FEC_AUTO )
	{
		if ( ( rate_p->code_rate < FEC_1_2 ) || ( rate_p->code_rate > FEC_9_10 ) )
		{
			DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d",	PARAMETER_ERROR));
		    hdiStatus = (PARAMETER_ERROR);
			goto errComplete;
		}
	}

	/* Check if Cust.doc supports FEC*/
	{
		ULONG uFecMask = 0;
		uint8_t uFecCapType = 0;

		if(modulation_p->mod_sys == SAT_DVB_S)
		{
			uFecCapType = BSPCFG_DemodType_Dvbs;
		}
		else
		{
			if( ( modulation_p->modulation == QPSK_SPECT_NON_INV ) || \
					( modulation_p->modulation == QPSK_SPECT_INV ) )
			{
				uFecCapType = BSPCFG_DemodType_Ldpc_Qpsk;
			}
			else if ( ( modulation_p->modulation == SAT_8PSK_SPECT_NON_INV ) ||\
							( modulation_p->modulation == SAT_8PSK_SPECT_INV ) )
			{
				uFecCapType = BSPCFG_DemodType_Ldpc_8psk;
			}
		}

		switch(rate_p->code_rate)
		{
			case FEC_1_2:
				uFecMask = BSPCFG_FEC_1_2;
				break;

			case FEC_2_3:
				uFecMask = BSPCFG_FEC_2_3;
				break;

			case FEC_3_4:
				uFecMask = BSPCFG_FEC_3_4;
				break;

			case FEC_5_6:
				uFecMask = BSPCFG_FEC_5_6;
				break;

			case FEC_7_8:
				uFecMask = BSPCFG_FEC_7_8;
				break;

			case FEC_1_3:
				uFecMask = BSPCFG_FEC_1_3;
				break;

			case FEC_1_4:
				uFecMask = BSPCFG_FEC_1_4;
				break;

			case FEC_2_4:
				uFecMask = BSPCFG_FEC_2_4;
				break;

			case FEC_2_5:
				uFecMask = BSPCFG_FEC_2_5;
				break;

			case FEC_3_5:
				uFecMask = BSPCFG_FEC_3_5;
				break;

			case FEC_4_5:
				uFecMask = BSPCFG_FEC_4_5;
				break;

			case FEC_8_9:
				uFecMask = BSPCFG_FEC_8_9;
				break;

			case FEC_9_10:
				uFecMask = BSPCFG_FEC_9_10;
				break;

			case FEC_AUTO:
				uFecMask = BSPCFG_FEC_AUTO;
				break;

			case FEC_NONE:
				uFecMask = BSPCFG_FEC_NONE;
				break;

			default:
				hdiStatus = (PARAMETER_ERROR);
				DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d",	PARAMETER_ERROR));
				goto errComplete;
				break;
		}

		if( ( pTuner->pFrontendSatConfig->nim.ulFecCaps[ uFecCapType ] & uFecMask ) == 0x0000 )
		{
			DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HARDWARE_RESTRICTION %d", HARDWARE_RESTRICTION));
			hdiStatus = (HARDWARE_RESTRICTION);
			goto errComplete;
		}
	}

	/* Validate symbol rate parameter based on NDS spec */
	if ( ( rate_p->symbol_rate <HDI_LOWER_SYMBOLERATES ) || \
		  ( rate_p->symbol_rate > HDI_UPPER_SYMBOLERATES ) )
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
		hdiStatus = (PARAMETER_ERROR);
		goto errComplete;
	}

	/* Check if Cust.doc supports FEC*/
	if ((rate_p->symbol_rate < ((modulation_p->mod_sys == SAT_DVB_S)?
		pTuner->pFrontendSatConfig->nim.ulLowerSymbolRateDvbs: pTuner->pFrontendSatConfig->nim.uLowerSymbolRateLdpc)) ||
		(rate_p->symbol_rate > ((modulation_p->mod_sys == SAT_DVB_S)?
		pTuner->pFrontendSatConfig->nim.ulUpperSymbolRateDvbs: pTuner->pFrontendSatConfig->nim.uUpperSymbolRateLdpc)))
	{
			DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HARDWARE_RESTRICTION %d", HARDWARE_RESTRICTION));
		    hdiStatus = (HARDWARE_RESTRICTION);
		    goto errComplete;
	}

	/* Qualify the roll-off */
	if ( ( modulation_p->rolloff < ROLLOFF_0_35 ) || \
		 ( modulation_p->rolloff > ROLLOFF_AUTO ) )
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
	    hdiStatus = (PARAMETER_ERROR);
	    goto errComplete;
	}

	/* Check if Cust.doc supports rolloff*/
	{
		ULONG uRollOffMask = 0;

		switch(modulation_p->rolloff)
		{
			case ROLLOFF_0_35:
				uRollOffMask = SAT_CAPS_ROLLOFF_0_35;
				break;

			case ROLLOFF_0_25:
				uRollOffMask = SAT_CAPS_ROLLOFF_0_25;
				break;

			case ROLLOFF_0_20:
				uRollOffMask = SAT_CAPS_ROLLOFF_0_20;
				break;

			case ROLLOFF_AUTO:
				uRollOffMask = SAT_CAPS_ROLLOFF_AUTO;
				break;

			default:
				hdiStatus = (PARAMETER_ERROR);
				DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
				goto errComplete;
				break;
		}

		if( ( pTuner->pFrontendSatConfig->nim.ulRollOffCaps & uRollOffMask ) == 0x0000 )
		{
			DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HARDWARE_RESTRICTION %d", HARDWARE_RESTRICTION));
			hdiStatus = (HARDWARE_RESTRICTION);
			goto errComplete;
		}
	}

	/* Qualify the SAT mod system */
	if ( ( modulation_p->mod_sys != SAT_DVB_S ) &&\
		  ( modulation_p->mod_sys != SAT_DVB_S2 ) )
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
	    hdiStatus = (PARAMETER_ERROR);
	    goto errComplete;
	}

	/* Check if Cust.doc supports modulation*/
	{
		ULONG uModeMask = 0;

		switch ( modulation_p->modulation )
		{
			case QPSK_SPECT_NON_INV:
				uModeMask = BSPCFG_QPSK_SPECT_NON_INV;
				break;

			case QPSK_SPECT_INV:
				uModeMask = BSPCFG_QPSK_SPECT_INV;
				break;

			case BPSK_TYPE_1:
				uModeMask = BSPCFG_BPSK_TYPE_1;
				break;

			case BPSK_TYPE_2:
				uModeMask = BSPCFG_BPSK_TYPE_2;
				break;

			case SAT_8PSK_SPECT_NON_INV:
				uModeMask = BSPCFG_SAT_8PSK_SPECT_NON_INV;
				break;

			case SAT_8PSK_SPECT_INV:
				uModeMask = BSPCFG_SAT_8PSK_SPECT_INV;
				break;

			case SAT_16APSK_SPECT_NON_INV:
				uModeMask = BSPCFG_SAT_16APSK_SPECT_NON_INV;
				break;

			case SAT_16APSK_SPECT_INV:
				uModeMask = BSPCFG_SAT_16APSK_SPECT_INV;
				break;

			case SAT_32APSK_SPECT_NON_INV:
				uModeMask = BSPCFG_SAT_32APSK_SPECT_NON_INV;
				break;

			case SAT_32APSK_SPECT_INV:
				uModeMask = BSPCFG_SAT_32APSK_SPECT_INV;
				break;

			default:
				DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
				hdiStatus = (PARAMETER_ERROR);
				goto errComplete;
				break;
		}

		if( ( pTuner->pFrontendSatConfig->nim.uModeCaps & uModeMask ) == 0x0000 )
		{
			DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HARDWARE_RESTRICTION %d", HARDWARE_RESTRICTION));
			hdiStatus = (HARDWARE_RESTRICTION);
			goto errComplete;
		}
	}

	{
		ULONG ulFreq = modulation_p->frequency;

		/* Validate frequency parameter based on NDS spec */
		if ( ( ulFreq < HDI_LOWER_FREQUENCY ) || ( ulFreq > HDI_UPPER_FREQUENCY ) )
		{
			DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frequency %ld out of range (%ld, %ld)"
																		,	ulFreq
																		,	HDI_LOWER_FREQUENCY
																		,	HDI_UPPER_FREQUENCY ));
			hdiStatus = PARAMETER_ERROR;
			goto errComplete;
		}

		/* Now validate it based on our FE hardware */
		if( ( ulFreq < pTuner->pFrontendSatConfig->nim.ulLowerFreq ) || \
			 ( ulFreq > pTuner->pFrontendSatConfig->nim.ulUpperFreq ) )
		{
			DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frequency %ld out of h/w range (%ld, %ld)"
													,	ulFreq
													,	pTuner->pFrontendSatConfig->nim.ulLowerFreq
													,	pTuner->pFrontendSatConfig->nim.ulUpperFreq ));

			hdiStatus = HARDWARE_RESTRICTION;
			goto errComplete;
		}
	}

/* Copy modulation parameters for our tune request */
	BKNI_Memcpy(&(pTuner->modParams), modulation_p, sizeof(pTuner->modParams));
	BKNI_Memcpy(&(pTuner->rateParams), rate_p, sizeof(pTuner->rateParams));

	NEXUS_Frontend_GetDefaultSatelliteSettings(&satSettings);

	/* Convert NDS parameters to AST porting interface */
	satSettings.frequency = pTuner->modParams.frequency * HDI_FREQUENCY_UNITS;
	satSettings.symbolRate = pTuner->rateParams.symbol_rate * HDI_SYM_RATE_UNITS;
	satSettings.mode 			= BCMFRONT_P_GetModulationType( pTuner->modParams.mod_sys,
																pTuner->modParams.modulation );

	satSettings.lockCallback.callback 	= FRONT_P_LockStatus_Callback;
	satSettings.lockCallback.context 	= pTuner;
	satSettings.lockCallback.param		= device_no;

	/* Shrivan - If enable the below codeRate param then the signal is not locked.
	 * So configure the param bFecAutoAlways as TRUE in satInitsettings. bspcfg.c
	 */
	satSettings.codeRate = BCMFRONT_P_GetCodeRateParams( pTuner->rateParams.code_rate,
																		  pTuner->pFrontendSatConfig->nim.bFecAutoAlways );

	switch(pTuner->modParams.rolloff)
	{
		case ROLLOFF_0_35:
			satSettings.nyquist20 = FALSE;
			break;

		/* Can not set Nyquist vaule for 0.25, so set it as 0.20 for the time being*/
		case ROLLOFF_0_25:
			satSettings.nyquist20 = TRUE;
			break;

		case ROLLOFF_0_20:
			satSettings.nyquist20 = TRUE;
			break;

		default:
			break;
	}
	satSettings.ldpcPilotScan   		= TRUE;
	satSettings.searchRange 			= pTuner->pFrontendSatConfig->nim.uFreqSerchRage * HDI_FREQUENCY_UNITS;
	satSettings.nyquistRolloff			= NEXUS_FrontendSatelliteNyquistFilter_e35;
	satSettings.ldpcPilotScan   		= FALSE;

	pTuner->modParams.rolloff			= FALSE;
	pTuner->eSatLockStatusLast			= SAT_FRONT_END_NOT_LOCKED;

	DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "[B4 TuneSat] device_no %d, frontend 0x%X, freq %lu, sr %lu, mode %d, cr %d TunModParFreq[0x%X-%lu] TunModParSyRt[0x%X-%lu]\n"
														,	device_no
														,	pTuner->frontend
														,	satSettings.frequency
														,	satSettings.symbolRate
														,	satSettings.mode
														,	satSettings.codeRate
														,	pTuner->modParams.frequency
														,	pTuner->modParams.frequency
														,	pTuner->rateParams.symbol_rate
														,	pTuner->rateParams.symbol_rate ) );

	rc = NEXUS_Frontend_TuneSatellite(pTuner->frontend, &satSettings);

	if (rc != NEXUS_SUCCESS)
	{
	    hdiStatus = NOT_OK;
	    goto errComplete;
	}

	BKNI_AcquireMutex(pTuner->hStateMachineMutex);

	/*After receiving symbol_rate from core, we can calculate count_window for Ber*/
	if(satSettings.mode == NEXUS_FrontendSatelliteMode_eDvb && pTuner->pFrontendSatConfig->nim.bIsPreViterbiBerUsedForDvbs)
	{
		pTuner->count_window = pTuner->rateParams.symbol_rate* HDI_SYM_RATE_UNITS*BCMFRONT_BER_BIT_WINDOW;
	}
	else
	{
		pTuner->count_window =  BCMFRONT_WINDOWCOUNT_BER;
	}

	/* Should we set this to unlock -- what if we're currently locked? */
	pTuner->eSatLockStatus 				= SAT_FRONT_END_NOT_LOCKED;
	pTuner->PlDigitalLocked.locked_rate = rate_p->rate_params_index;

	{
		if(pTuner->hTimerLock)
		{
			NTIMER_CancelTimer(pTuner->hTimerLock);
			pTuner->hTimerLock = NULL;
		}

		/* Stop 100ms timer */
		if (pTuner->hTimerDebounce)
		{
			NTIMER_CancelTimer(pTuner->hTimerDebounce);
			pTuner->hTimerDebounce = NULL;
		}

		if (pTuner->hTimerStatus)
		{
			NTIMER_CancelTimer(pTuner->hTimerStatus);
			pTuner->hTimerStatus = NULL;
		}

		/*Stop Ber Timer*/
		if(pTuner->hTimerMonitorBer)
		{
			NTIMER_CancelTimer(pTuner->hTimerMonitorBer);
			pTuner->hTimerMonitorBer = NULL;
		}

		/*Stop DiseqcPeriodic*/
		if(pTuner->hTimerDiseqcPeriodic)
		{
			NTIMER_CancelTimer(pTuner->hTimerDiseqcPeriodic);
			pTuner->hTimerDiseqcPeriodic = NULL;
		}
	}
	BCMFRONT_P_TuneStateMachine(pTuner, BCMFRONT_P_TunerMsg_eRequestTune);

	BKNI_ReleaseMutex(pTuner->hStateMachineMutex);

	return OK;

errComplete:

	return hdiStatus;
}

/****************************************************************************
    Return the lock status of the frontend
****************************************************************************/
HDI_STATUS HDIRequestSatStatusXt(DEVICE_NO device_no, SAT_LOCK_STATUS *sat_status_p, TAG *lock_rate_p)
{
    BCMFRONT_SAT_Tuner * pTuner;

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, ""));

    if (device_no >= gSatContext.ulNumSatTuners)
	{
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device %ld", device_no));
        return PARAMETER_ERROR;
    }

    pTuner = &(gSatContext.astTuners[device_no]);

    /* check connection */
    if (pTuner->usageCount == 0)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_XCONNECTION %d", NO_XCONNECTION));
        /* Tuner isn't active */
        return (NO_XCONNECTION);
    }

    /* Push this check down here to make QCT happy */
    if ((sat_status_p == NULL) || (lock_rate_p == NULL))
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
        return (PARAMETER_ERROR);
    }

    /* These values get modified in the state machine */
    BKNI_AcquireMutex(pTuner->hStateMachineMutex);

    *sat_status_p = pTuner->eSatLockStatus;
    *lock_rate_p = pTuner->PlDigitalLocked.locked_rate;

    BKNI_ReleaseMutex(pTuner->hStateMachineMutex);

    return OK;
}

/****************************************************************************
    Specify alternate rate parameters
****************************************************************************/
HDI_STATUS HDIAddSatRateParameters(RATE_PARAMS *alternative_rate_p)
{
    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, ""));

    /* validate input parameters */
    if (alternative_rate_p == NULL)
	{
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "alternative_rate_p is NULL"));
        return PARAMETER_ERROR;
    }

    /* check available rate parameters */
    if (gSatContext.iNumRateParams >= HDI_MAX_NUM_RATE_PARAMS)
	{
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "RateParam list full"));
        return SIGNAL_LIST_FULL;
    }

    /* copy rate parameters */
    BKNI_Memcpy(&(gSatContext.astRateParams[gSatContext.iNumRateParams]),
                alternative_rate_p,
                sizeof(gSatContext.astRateParams[0]));

    gSatContext.iNumRateParams++;

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIGetSatCapabilityXt(DEVICE_NO device_no, SAT_FRONT_END_CAPS *sat_capability_p)
{
	BCMFRONT_SAT_Tuner * pTuner;
	NEXUS_FrontendCapabilities capabilities;

	if (sat_capability_p == NULL)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "alternative_rate_p is NULL"));
		return PARAMETER_ERROR;
	}

	if (device_no >= gSatContext.ulNumSatTuners)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device %ld", device_no));
		return PARAMETER_ERROR;
	}

	pTuner = &(gSatContext.astTuners[device_no]);

	NEXUS_Frontend_GetCapabilities(pTuner->frontend, &capabilities);

	/* Start by clearing everything out */
	BKNI_Memset(sat_capability_p, 0x00, sizeof(*sat_capability_p));

	if (capabilities.satelliteModes[NEXUS_FrontendSatelliteMode_eDvb])
	{
		sat_capability_p->dvbs  = TRUE;
		sat_capability_p->sat_mode |= SAT_CAPS_QPSK_MODULATION;
	}

	if (capabilities.satelliteModes[NEXUS_FrontendSatelliteMode_eQpskLdpc])
	{
		sat_capability_p->dvbs2 = TRUE;
		sat_capability_p->sat_mode |= SAT_CAPS_QPSK_MODULATION;
	}

	if (capabilities.satelliteModes[NEXUS_FrontendSatelliteMode_e8pskLdpc])
	{
		sat_capability_p->dvbs2 = TRUE;
		sat_capability_p->sat_mode |= SAT_CAPS_8PSK_MODULATION;
	}

	sat_capability_p->rolloff = pTuner->pFrontendSatConfig->nim.ulRollOffCaps;
	return OK;
}

/****************************************************************************
****************************************************************************/
BOOLEAN BCMSatIsDeviceValid(DEVICE_NO device_no)
{
    if (device_no >= gSatContext.ulNumSatTuners)
{
        return FALSE;
    }

    return TRUE;
}

/****************************************************************************
    Select the method of LNB polarization control
****************************************************************************/
HDI_STATUS BCMFRONT_Sat_SelectLnbPolarisationControlXt( DEVICE_NO device_no, POLARISATION_MODES mode )
{
	NEXUS_Error rc;
	HDI_STATUS hdiStatus = OK;
	NEXUS_FrontendDiseqcSettings diseqcSettings;
	BCMFRONT_SAT_Tuner * pTuner;

	DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "device_no %ld mode %d", device_no, mode));

	if (device_no >= gSatContext.ulNumSatTuners)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld not exist.", device_no));
		return PARAMETER_ERROR;
	}

	pTuner = &(gSatContext.astTuners[device_no]);

   BKNI_AcquireMutex(gSatContext.hFrontendMutex);

	NEXUS_Frontend_GetDiseqcSettings(pTuner->frontend, &diseqcSettings);
	diseqcSettings.lnbEnabled = TRUE;

	switch( mode )
	{
		case VOLTAGE_MODE:
		{
			if ( ( pTuner->pFrontendSatConfig->lnb.ulPolarisationModeCap & BSPCFG_VOLTAGE_MODE ) == 0x0000 )
			{
			    hdiStatus = UNSUPPORTED_MODE;
			    goto errComplete;
			}
		}
		break;

		case PULSE_MODE:
		{
			if ( ( pTuner->pFrontendSatConfig->lnb.ulPolarisationModeCap & BSPCFG_PULSE_MODE ) == 0x0000 )
			{
			    hdiStatus = UNSUPPORTED_MODE;
			    goto errComplete;
			}
		}
		break;

		case CURRENT_MODE:
		{
			if ( ( pTuner->pFrontendSatConfig->lnb.ulPolarisationModeCap & BSPCFG_CURRENT_MODE ) == 0x0000 )
			{
			    hdiStatus = UNSUPPORTED_MODE;
			    goto errComplete;
			}
		}
		break;

		case NO_POLARISATION_CONTROL:
		{
			diseqcSettings.lnbEnabled = FALSE;
			rc = BCMFRONT_DisableLNB(device_no);
		}
		break;

		default:
		break;
	}

	rc = NEXUS_Frontend_SetDiseqcSettings(pTuner->frontend, &diseqcSettings);
	if ( rc != NEXUS_SUCCESS )
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "SetDiseqcSetting ERR: EC [%d]", rc));
		hdiStatus = NOT_OK;
		goto errComplete;
	}

	pTuner->ePolarizationMode = mode;

errComplete:
    BKNI_ReleaseMutex(gSatContext.hFrontendMutex);

	return hdiStatus;
}

/****************************************************************************
    Set the LNB polarization
****************************************************************************/
HDI_STATUS BCMFRONT_Sat_SetLnbPolarisationXt( DEVICE_NO device_no, POLARISATION signal_polarisation )
{
	NEXUS_Error rc;
	HDI_STATUS hdiStatus = OK;
	BCMFRONT_SAT_Tuner * pTuner;
	NEXUS_FrontendDiseqcSettings diseqcSettings;

	DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %ld polar %d", device_no, signal_polarisation));

	if (device_no >= gSatContext.ulNumSatTuners)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld not exist.", device_no));
		return PARAMETER_ERROR;
	}

	/* polarisation is already range checked by hdifront caller */
	pTuner = &(gSatContext.astTuners[device_no]);
   BKNI_AcquireMutex(gSatContext.hFrontendMutex);

	if ( pTuner->ePolarizationMode == NO_POLARISATION_CONTROL )
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "POLARISATION_CONTROL_DISABLED %d", POLARISATION_CONTROL_DISABLED));
		hdiStatus = (POLARISATION_CONTROL_DISABLED);
		goto errComplete;
	}

	pTuner->polarisation = signal_polarisation;

	NEXUS_Frontend_GetDiseqcSettings( pTuner->frontend, &diseqcSettings );

	switch (signal_polarisation)
	{
		case HORIZONTAL:
		{
			if ( ( pTuner->pFrontendSatConfig->lnb.ulPolarisationCap & BSPCFG_HORIZONTAL ) == 0x0000 )
			{
				 hdiStatus = PARAMETER_ERROR;
				 goto errComplete;
			}

			diseqcSettings.voltage = NEXUS_FrontendDiseqcVoltage_e18v;
		}
			break;

		case LHCP:
		{
			if ( ( pTuner->pFrontendSatConfig->lnb.ulPolarisationCap & BSPCFG_LHCP ) == 0x0000 )
			{
			    hdiStatus = PARAMETER_ERROR;
			    goto errComplete;
			}

			diseqcSettings.voltage = NEXUS_FrontendDiseqcVoltage_e18v;
		}
			break;

		case VERTICAL:
		{
			if ( ( pTuner->pFrontendSatConfig->lnb.ulPolarisationCap & BSPCFG_VERTICAL ) == 0x0000 )
			{
			    hdiStatus = PARAMETER_ERROR;
			    goto errComplete;
			}

			diseqcSettings.voltage = NEXUS_FrontendDiseqcVoltage_e13v;
		}
			break;

		case RHCP:
		{
			if ( ( pTuner->pFrontendSatConfig->lnb.ulPolarisationCap & BSPCFG_RHCP ) == 0x0000 )
			{
			    hdiStatus = PARAMETER_ERROR;
			    goto errComplete;
			}

			diseqcSettings.voltage = NEXUS_FrontendDiseqcVoltage_e13v;
		}
			break;
	}

	rc = NEXUS_Frontend_SetDiseqcSettings( pTuner->frontend, &diseqcSettings );

	if (rc != NEXUS_SUCCESS)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
		hdiStatus = NOT_OK;
		goto errComplete;
	}

	/* EnableLNB function contains only I2C_Write functionality with hard-coded
	 * address, so it seems i2cwrite failure was happens which leads to the
	 * system crash. so need to find the route cause for the i2c_write failure
	 * and need to enble this. As of now, this comment doesnt imply any functional
	 * drawback to set the polarization.
	 */
#if 0
	/*Control LNBP*/
	rc = BCMFRONT_EnableLNB(device_no, signal_polarisation);
	if (rc != NEXUS_SUCCESS)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
		rc = (rc);
		hdiStatus = NOT_OK;
		goto errComplete;
	}
#endif

errComplete:
    BKNI_ReleaseMutex(gSatContext.hFrontendMutex);

	return hdiStatus;
}

/****************************************************************************
    Control the 22KHz tone
****************************************************************************/
HDI_STATUS BCMFRONT_Sat_ActivateLnb22KHzToneXt(DEVICE_NO device_no, BOOLEAN state)
{
	NEXUS_Error rc;
	HDI_STATUS hdiStatus = OK;
	BCMFRONT_SAT_Tuner * pTuner;
	NEXUS_FrontendDiseqcSettings diseqcSettings;

	DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %ld state %d", device_no, state));

	if ( device_no >= gSatContext.ulNumSatTuners )
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld not exist.", device_no));
	  	return PARAMETER_ERROR;
	}

	/* state is already range checked by hidfront caller */
	pTuner = &(gSatContext.astTuners[device_no]);

	BKNI_AcquireMutex(gSatContext.hFrontendMutex);

	NEXUS_Frontend_GetDiseqcSettings(pTuner->frontend, &diseqcSettings);

	diseqcSettings.toneEnabled = state;

	rc = NEXUS_Frontend_SetDiseqcSettings( pTuner->frontend, &diseqcSettings );

	if ( rc != NEXUS_SUCCESS )
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "SetDiseqc EC %d ", rc));
	  	hdiStatus = NOT_OK;
	  	goto errComplete;
	}

	errComplete:
	BKNI_ReleaseMutex(gSatContext.hFrontendMutex);

	return hdiStatus;
}

/****************************************************************************
    Report satellite configuration to the core
****************************************************************************/
HDI_STATUS BCMFRONT_Sat_FrontEndReport(void)
{
    int i;
	BCMFRONT_SAT_Tuner * pTuner;
	FRONTEND_CAPABILITIES	stcapabilties_ex	= {0};
	RF_FE_CAPS   			stpTunerCaps		= {0};

    /* Report to the NDS Core */
    for(i = 0; i < gSatContext.ulNumSatTuners; i++)
	{
         pTuner = &(gSatContext.astTuners[i]);

        /* Set the tuning range to the NDS Core */
        CORESetRfRangeXt(SATELLITE,
        				 i,
            			 pTuner->pFrontendSatConfig->nim.ulLowerFreq,
            			 pTuner->pFrontendSatConfig->nim.ulUpperFreq);

        /* Set LNB polarization control methods to the NDS Core */
        CORESetLnbSupportedModesXt(SATELLITE, i,
                                   (BOOLEAN)pTuner->pFrontendSatConfig->lnb.ulPolarisationModeCap&BSPCFG_VOLTAGE_MODE,
                                   (BOOLEAN)(pTuner->pFrontendSatConfig->lnb.ulPolarisationModeCap&BSPCFG_CURRENT_MODE)>>2,
                                   (BOOLEAN)(pTuner->pFrontendSatConfig->lnb.ulPolarisationModeCap&BSPCFG_PULSE_MODE)>>1);
    }

		stpTunerCaps.fe_type				= FRONTEND_SATELLITE;
		stpTunerCaps.min_frequency			= pTuner->pFrontendSatConfig->nim.ulLowerFreq;
		stpTunerCaps.max_frequency			= pTuner->pFrontendSatConfig->nim.ulUpperFreq;
		stpTunerCaps.u.satCaps.mode			= SATELLITE_DVB_S;
		stpTunerCaps.u.satCaps.mode			= SATELLITE_DVB_S2;
		stpTunerCaps.u.satCaps.mod			= SAT_CAPS_QPSK_MODULATION;
		stpTunerCaps.u.satCaps.rolloff		= SAT_CAPS_ROLLOFF_AUTO;
		stpTunerCaps.u.satCaps.bLnbVoltage	= (BOOLEAN)pTuner->pFrontendSatConfig->lnb.ulPolarisationModeCap&BSPCFG_VOLTAGE_MODE;
		stpTunerCaps.u.satCaps.bLnbCurrent	= (BOOLEAN)(pTuner->pFrontendSatConfig->lnb.ulPolarisationModeCap&BSPCFG_CURRENT_MODE)>>2;
		stpTunerCaps.u.satCaps.bLnbPulse	= (BOOLEAN)(pTuner->pFrontendSatConfig->lnb.ulPolarisationModeCap&BSPCFG_PULSE_MODE)>>1;

		stcapabilties_ex.fe_types	= FRONTEND_SATELLITE;
		stcapabilties_ex.device_no 	= 0;
		stcapabilties_ex.numOfCaps	= 1;
		stcapabilties_ex.pTunerCaps	= &stpTunerCaps;

		CORESetRfFrontendCapabilities(1, &stcapabilties_ex);
    return OK;
}

/****************************************************************************
    Private Functions
****************************************************************************/
/****************************************************************************
    Convert HDI mod type to Nexus Params
****************************************************************************/
static NEXUS_FrontendSatelliteMode BCMFRONT_P_GetModulationType( SAT_MODULATION_SYSTEM mod_sys, SAT_MODULATION modulation)
{
	NEXUS_FrontendSatelliteMode modeType = NEXUS_FrontendSatelliteMode_eMax;

	if (mod_sys == SAT_DVB_S2)
	{
		if ((modulation == QPSK_SPECT_NON_INV) || \
			(modulation == QPSK_SPECT_INV))
		{
			modeType = NEXUS_FrontendSatelliteMode_eQpskLdpc;
		}
		if ((modulation == SAT_8PSK_SPECT_NON_INV) || \
			(modulation == SAT_8PSK_SPECT_INV))
		{
			modeType = NEXUS_FrontendSatelliteMode_e8pskLdpc;
		}
	}
	else if (mod_sys == SAT_DVB_S)
	{
		modeType = NEXUS_FrontendSatelliteMode_eDvb;
	}

	return modeType;
}

/****************************************************************************
    Convert HDI Code_Rate type to Nexus
****************************************************************************/
static NEXUS_FrontendSatelliteCodeRate BCMFRONT_P_GetCodeRateParams(FEC_RATES eFecRate, bool bFecAutoAlways)
{
	NEXUS_FrontendSatelliteCodeRate aCodeRate = {0, 0, 0}; /* Scan mode*/
	FEC_RATES FecRate;
	uint8_t uFecTransformsize = sizeof(gFecTransform)/sizeof(gFecTransform[0]);
	uint8_t i = 0;

	DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "FecAutoAlways[%d] TransSz[%d]\n"
													,	bFecAutoAlways
													,	uFecTransformsize ));

	if(bFecAutoAlways == TRUE)
	{
		DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Set FEC_AUTO "));
		FecRate = FEC_AUTO;
	}
	else
	{
		FecRate = eFecRate;
	}

	for(i = 0; i < uFecTransformsize; i++)
	{
		if(FecRate == gFecTransform[i].eFecRate)
		{
			aCodeRate = gFecTransform[i].CodeRate;
			break;
		}
	}

	if(FecRate == FEC_AUTO)
	{
		DBG_WRN_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "***************************************************************************************"));
		DBG_WRN_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "* FEC_AUTO from NDS core "));
		DBG_WRN_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "WARNING: FEC_AUTO scans FEC rate and also scans LDPC modulation"));
		DBG_WRN_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Both LDPC QPSK and LDPC 8PSK will be lock regardless SAT_MODULATION from NDS core"));
		DBG_WRN_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "***************************************************************************************"));
	}
	return aCodeRate;
}

/****************************************************************************
   Calculate Ber Peroidically.
   DVBS1: with preViterbiErrorCount
   LDPC: with M1 Method
****************************************************************************/
static HDI_STATUS BCMFRONT_P_Calculate_ber(BCMFRONT_SAT_Tuner * pTuner)
{
	BERR_Code rc = BERR_SUCCESS;
	NEXUS_FrontendSatelliteStatus satStatus;

	rc = NEXUS_Frontend_GetSatelliteStatus(pTuner->frontend, &satStatus);
	if(rc != BERR_SUCCESS)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
		return NOT_OK;
	}
	/*This satus is always Lock staus*/

	switch(BCMFRONT_P_GetModulationType(pTuner->modParams.mod_sys, pTuner->modParams.modulation))
	{
		/*If modualtaion is DVBS1, we calculate Ber with preViterbiError*/
		case NEXUS_FrontendSatelliteMode_eDvb:
		{
			if(pTuner->pFrontendSatConfig->nim.bIsPreViterbiBerUsedForDvbs == TRUE)
			{
				if(pTuner->validBiterrors == TRUE)
				{
					pTuner->bitErros = satStatus.preViterbiErrorCount - pTuner->preAccumulatedBiterros;
					pTuner->preAccumulatedBiterros = satStatus.preViterbiErrorCount;
					DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "bitErros = %d, count_window = %d", pTuner->bitErros, pTuner->count_window));
				}
				else
				{
					/*If lock was lost once, we have to renew preAccumulatedBiterros first*/
					pTuner->preAccumulatedBiterros = satStatus.preViterbiErrorCount;
					pTuner->validBiterrors = TRUE;
				}

			}
			}
			break;

		case NEXUS_FrontendSatelliteMode_eQpskLdpc:
    	case NEXUS_FrontendSatelliteMode_e8pskLdpc:
		{
			pTuner->bitErros = BCMFRONT_P_BerGetErrorCnt(satStatus.snrEstimate, pTuner->count_window);
    	}
		break;

		default:
			return NOT_OK;
		break;
	}
	return rc;
}

/****************************************************************************
    Report lock status to the core
****************************************************************************/
static void BCMFRONT_P_PostLockStatus(BCMFRONT_SAT_Tuner * pTuner, BOOLEAN bIsLocked)
{
	int i;
	HDI_PL_SAT_FRONT_END_LOCKED_XT	*pPlLocked;
	HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT	*pPlNotLocked;

	BDBG_ASSERT(pTuner);

	pPlLocked 		= &(pTuner->PlDigitalLocked);
	pPlNotLocked	= &(pTuner->PlDigitalNotLocked);

	DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "bIsLocked %d, usageCount %d\n", bIsLocked, pTuner->usageCount));

	for (i=0; i<pTuner->usageCount; i++)
	{
		if (bIsLocked)
		{
			pPlLocked->xconnection = pTuner->xconn[i];

			//printf("%d %s>>%s() - pPlLocked->xconnection %d\n", __LINE__, __FILE__, __FUNCTION__, pPlLocked->xconnection);
			OSQPostToCore(HDI_EV_SAT_FRONT_END_LOCKED_XT, pPlLocked, sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));
		}
		else
		{
			pPlNotLocked->xconnection = pTuner->xconn[i];

			/*It's very hard to know what is the cause of Unlock. So we guess that failure comes from no signal*/
			if(BCMFRONT_GetLnbFault(pTuner->cbDiseqcComplete.param) == TRUE &&
					pTuner->ePolarizationMode != NO_POLARISATION_CONTROL)
			{
				pPlNotLocked->sat_lock_failure_reason = SAT_LNB_FAULT;
			}
			else
			{
				pPlNotLocked->sat_lock_failure_reason = SAT_NO_SIGNAL;
			}
			printf("%d %s>>%s() - time %u\n", __LINE__, __FILE__, __FUNCTION__, OSTimeGetInMilliSecs());
			OSQPostToCore(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, pPlNotLocked, sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT));
		}
	}
#if 0
	BCMFRONT_P_PrintStatus(pTuner);
#endif
}

/****************************************************************************
****************************************************************************/
static ULONG BCMFRONT_P_BerGetErrorCnt(ULONG snrDb100times, ULONG uCountWindow)
{
	uint16_t i;
	ULONG	errorCount = 0;
	uint16_t snrDb10times;

	snrDb10times = ((snrDb100times + 5) / 10);

	if(snrDb10times <= 60)
	{
		errorCount = uCountWindow;
	}
	else if(snrDb10times >= 61 && snrDb10times <= 150)
	{
		for(i = 0; i < 90; i++)
		{
			if(gBerTransform[i].snrDb10times == snrDb10times)
			{
				errorCount = gBerTransform[i].errorCount;
				break;
			}
		}
	}
	else if(snrDb10times >= 151 && snrDb10times <= 160)
	{
		errorCount = 0;
	}
	else
	{
		errorCount = 0;
	}

	return errorCount;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS BCMFRONT_P_PrintStatus(BCMFRONT_SAT_Tuner *pTuner)
{
//    UBYTE snr;
//    UBYTE range;
    NEXUS_Error rc;
    NEXUS_FrontendSatelliteStatus satStatus;

    BSTD_UNUSED(BCMFRONT_P_PrintStatus);

    BDBG_ASSERT(pTuner);

    BKNI_Sleep(100);

    rc = NEXUS_Frontend_GetSatelliteStatus(pTuner->frontend, &satStatus);

    if (rc != NEXUS_SUCCESS)
	{
        return NOT_OK;
    }

#if 0 /* Clean this up later */
    gSatContext.pstNimConfig->GetSNR(status.mode,
                                          status.snrEstimate,
                                          &snr);

    BCMFRONT_P_SnrToRange(snr, &range);

    DBG_ERR_FRONTEND_SAT(("frontend          = SAT%ld", device_no));
    DBG_ERR_FRONTEND_SAT(("modulation        = %d", status.mode));
    DBG_ERR_FRONTEND_SAT(("symbol_rate       = %u Baud", (unsigned int)status.symbolRate));
    DBG_ERR_FRONTEND_SAT(("symbol_rate_error = %d Baud", (int)status.symbolRateError));
    DBG_ERR_FRONTEND_SAT(("carrier_offset    = %d Hz", (int)status.carrierOffset));
    DBG_ERR_FRONTEND_SAT(("carrier_error     = %d Hz", (int)status.carrierError));
    DBG_ERR_FRONTEND_SAT(("raw_snr           = %d", status.snrEstimate));
    DBG_ERR_FRONTEND_SAT(("output_bit_rate   = %u bps", (unsigned int)status.outputBitrate));
    DBG_ERR_FRONTEND_SAT(("BER errors        = %u", (unsigned int)status.berErrors));
    DBG_ERR_FRONTEND_SAT(("MPEG frame errors = %u", (unsigned int)status.mpegErrors));
    DBG_ERR_FRONTEND_SAT(("MPEG frame count  = %u", (unsigned int)status.mpegCount));
    DBG_ERR_FRONTEND_SAT(("Reacquisitions    = %u", (unsigned int)status.reacqCount));
    DBG_ERR_FRONTEND_SAT(("snr               = %d (0-255)", range));
    DBG_ERR_FRONTEND_SAT(("internal BERT is  = %s", status.bBertLocked ? "LOCKED" : "not locked"));
    DBG_ERR_FRONTEND_SAT(("Demod is          = %s", status.bDemodLocked ? "LOCKED" : "not locked"));
    DBG_ERR_FRONTEND_SAT((" "));
#endif

    return OK;
}

/****************************************************************************
    This is the function that change the tuner state machine to the destination
    state and do proper action
****************************************************************************/
static void BCMFRONT_P_GotoState(BCMFRONT_SAT_Tuner * pTuner, BCMFRONT_P_TunerState eNewTunerState)
{
	BDBG_ASSERT(pTuner);

	switch (eNewTunerState)
	{
		case BCMFRONT_P_TunerState_eUnlocked:
		{
			DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TUNER_UNLOCKED, eSatLockStatusLast %d", pTuner->eSatLockStatusLast));

			/* Stop 2-second timer */
			if (pTuner->hTimerLock)
			{
				NTIMER_CancelTimer(pTuner->hTimerLock);
				pTuner->hTimerLock = NULL;
			}

			/* Stop 100ms timer */
			if (pTuner->hTimerDebounce)
			{
				NTIMER_CancelTimer(pTuner->hTimerDebounce);
				pTuner->hTimerDebounce = NULL;
			}

			/* Send unlocked event to Core */
			/* If unlocked has been sent last time, skip this */
			if (pTuner->eSatLockStatusLast != SAT_FRONT_END_NOT_LOCKED)
			{
				pTuner->eSatLockStatusLast = SAT_FRONT_END_NOT_LOCKED;
				BCMFRONT_P_PostLockStatus(pTuner, FALSE);
			}

			/*Stop Ber Timer*/
			if(pTuner->hTimerMonitorBer)
			{
				NTIMER_CancelTimer(pTuner->hTimerMonitorBer);
				pTuner->hTimerMonitorBer = NULL;
			}

			/*Send Diseqc message periodically*/
			pTuner->hTimerDiseqcPeriodic = NTIMER_ScheduleTimer(BCMFRONT_UNLOCK_PERIODIC,
																BCMFRONT_P_TuneTimer_Callback,
																pTuner,
																BCMFRONT_P_TunerMsg_eUnlockPeriodic);

			/* Set state to unlocked */
			pTuner->eSatLockStatus = SAT_FRONT_END_NOT_LOCKED;
			pTuner->validBiterrors =FALSE;
			pTuner->bitErros = pTuner->count_window;
		}
		break;

		case BCMFRONT_P_TunerState_eLocking:
		{
			DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TUNER_LOCKING, eSatLockStatusLast %d", pTuner->eSatLockStatusLast));

			/* Start 2-second timer */
			pTuner->hTimerLock = NTIMER_ScheduleTimer(BCMFRONT_LOCK_TIMEOUT,
													  BCMFRONT_P_TuneTimer_Callback,
													  pTuner,
													  BCMFRONT_P_TunerMsg_eLockTimeout);

			/* Stop 100ms timer */
			if (pTuner->hTimerDebounce)
			{
				NTIMER_CancelTimer(pTuner->hTimerDebounce);
				pTuner->hTimerDebounce = NULL;
			}

			/*Stop Ber Timer*/
			if(pTuner->hTimerMonitorBer)
			{
				NTIMER_CancelTimer(pTuner->hTimerMonitorBer);
				pTuner->hTimerMonitorBer = NULL;
			}

			/*Stop DiseqcPeriodic*/
			if(pTuner->hTimerDiseqcPeriodic)
			{
				NTIMER_CancelTimer(pTuner->hTimerDiseqcPeriodic);
				pTuner->hTimerDiseqcPeriodic = NULL;
			}

			/* Set state to unlocked */
			pTuner->eSatLockStatus = SAT_FRONT_END_NOT_LOCKED;
			pTuner->validBiterrors =FALSE;
			pTuner->bitErros = pTuner->count_window;

			/* Set last reported status to invalid value so we will always
			 * report locked or unlocked after new tune
			*/
			pTuner->eSatLockStatusLast = -1;
		}
		break;

		case BCMFRONT_P_TunerState_eInitialLock:
		{
			DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TUNER_INITIAL_LOCK, eSatLockStatusLast %d", pTuner->eSatLockStatusLast));

			/* Stop 2-second timer */
			if (pTuner->hTimerLock)
			{
				NTIMER_CancelTimer(pTuner->hTimerLock);
				pTuner->hTimerLock = NULL;
			}

			/* Start 100ms timer */
			pTuner->hTimerDebounce = NTIMER_ScheduleTimer(BCMFRONT_DEBOUNCE_TIMEOUT,
														  BCMFRONT_P_TuneTimer_Callback,
														  pTuner,
														  BCMFRONT_P_TunerMsg_eDebounceTimeout);

			DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pTuner 0x%X pTuner->hTimerDebounce 0x%X", pTuner, pTuner->hTimerDebounce));

			/* Set state to locked */
			pTuner->eSatLockStatus = SAT_FRONT_END_LOCKED;
		}
		break;

		case BCMFRONT_P_TunerState_eStableLock:
		{
			DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TUNER_STABLE_LOCK, eSatLockStatusLast %d", pTuner->eSatLockStatusLast));

			/* Stop 2-second timer */
			if (pTuner->hTimerLock)
			{
				NTIMER_CancelTimer(pTuner->hTimerLock);
				pTuner->hTimerLock = NULL;
			}

			/* Stop 100ms timer */
			if (pTuner->hTimerDebounce)
			{
				NTIMER_CancelTimer(pTuner->hTimerDebounce);
				pTuner->hTimerDebounce = NULL;
			}

			/* To get a BER one sec, we need to call it in this point*/
			BCMFRONT_P_Calculate_ber(pTuner);

			pTuner->hTimerMonitorBer = NTIMER_ScheduleTimer(BCMFRONT_MONITOR_BER,
															BCMFRONT_P_TuneTimer_Callback,
															pTuner,
															BCMFRONT_P_TunerMsg_eMonitorBer);

			/* Send locked event to Core */
			if(pTuner->eSatLockStatusLast != SAT_FRONT_END_LOCKED)
			{
				pTuner->eSatLockStatusLast = SAT_FRONT_END_LOCKED;
				BCMFRONT_P_PostLockStatus(pTuner, TRUE);
			}

			/* Set state to locked */
			pTuner->eSatLockStatus = SAT_FRONT_END_LOCKED;
		}
		break;

		case BCMFRONT_P_TunerState_eLosingLock:
		{
			DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TUNER_LOSING_LOCK, eSatLockStatusLast %d", pTuner->eSatLockStatusLast));

			/* Start 2-second timer */
			pTuner->hTimerLock = NTIMER_ScheduleTimer(BCMFRONT_LOCK_TIMEOUT,
													  BCMFRONT_P_TuneTimer_Callback,
													  pTuner,
													  BCMFRONT_P_TunerMsg_eLockTimeout);

			/* Stop 100ms timer */
			if (pTuner->hTimerDebounce)
			{
				NTIMER_CancelTimer(pTuner->hTimerDebounce);
				pTuner->hTimerDebounce = NULL;
			}

			/*Stop Ber Timer*/
			if(pTuner->hTimerMonitorBer)
			{
				NTIMER_CancelTimer(pTuner->hTimerMonitorBer);
				pTuner->hTimerMonitorBer = NULL;
			}

			/* Set state to unlocked */
			pTuner->eSatLockStatus = SAT_FRONT_END_NOT_LOCKED;
			pTuner->validBiterrors =FALSE;
			pTuner->bitErros = pTuner->count_window;
		}
		break;
	}	/* End of switch */

	/* Now set the new state */
	pTuner->eTunerState = eNewTunerState;
}

/****************************************************************************
****************************************************************************/
static void BCMFRONT_P_TuneStateMachine(BCMFRONT_SAT_Tuner * pTuner, BCMFRONT_P_TunerMsg msg)
{
    BDBG_ASSERT(pTuner);

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "eTunerState %d, TunerMsg %d", pTuner->eTunerState, msg));

    switch(pTuner->eTunerState)
	{
        case BCMFRONT_P_TunerState_eUnlocked:
		{
            /* This is the initial state, and whenever tuner goes unlocked for 2 seconds. */
            if (msg == BCMFRONT_P_TunerMsg_eRequestTune)
			{
				/* Received request command */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eLocking);
            }
			else if(msg == BCMFRONT_P_TunerMsg_eLockInterrupt)
			{
				/* Tuner changes from unlocked to locked */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eInitialLock);
			}
 			else if(msg == BCMFRONT_P_TunerMsg_eUnlockPeriodic)
 			{
 			 	/*Diseqc Retry. No state transition required */
 			 	BKNI_SetEvent(pTuner->hDiseqcSendEvent);

				/*Lnbp Recovery*/
				if((BCMFRONT_GetLnbFault(pTuner->cbDiseqcComplete.param) == TRUE) &&
				   (pTuner->ePolarizationMode != NO_POLARISATION_CONTROL))
				{
					DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Lnb has fault. Please look into Lnbp recovery"));
					BCMFRONT_RecoverLnbFault(pTuner->cbDiseqcComplete.param);
					BCMFRONT_EnableLNB(pTuner->cbDiseqcComplete.param, pTuner->polarisation);
				}

 			    pTuner->hTimerDiseqcPeriodic = NTIMER_ScheduleTimer( BCMFRONT_UNLOCK_PERIODIC,
																	 BCMFRONT_P_TuneTimer_Callback,
																	 pTuner,
																	 BCMFRONT_P_TunerMsg_eUnlockPeriodic );
 			}
			/* It's not possible for this state to receive all other commands. Ignore. */
    	}
		break;

        case BCMFRONT_P_TunerState_eLocking:
		{
            /* This is the state the tuner is trying to lock to a signal */
			if(msg == BCMFRONT_P_TunerMsg_eRequestTune)
			{
				/* Received request command */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eLocking);
			}
			else if(msg == BCMFRONT_P_TunerMsg_eLockInterrupt)
			{
				/* Tuner changes from unlocked to locked */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eInitialLock);
			}
			else if(msg == BCMFRONT_P_TunerMsg_eLockTimeout)
			{
				/* Unlocked for 2 seconds */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eUnlocked);
			}

            /* It's not possible for this state to receive all other commands. Ignore. */
        }
		break;

        case BCMFRONT_P_TunerState_eInitialLock:
		{
            /* This is the state the tuner is locked to a signal the first time */
			if(msg == BCMFRONT_P_TunerMsg_eRequestTune)
			{
				/* Received request command */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eLocking);
			}
			else if(msg == BCMFRONT_P_TunerMsg_eUnlockInterrupt)
			{
				/* Tuner changes from unlocked to locked */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eLosingLock);
			}
			else if(msg == BCMFRONT_P_TunerMsg_eDebounceTimeout)
			{
				/* Unlocked for 2 seconds */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eStableLock);
			}
            /* It's not possible for this state to receive all other
               commands. Ignore. PI can still post several additional
               locked events, but we just ignore.
            */
		}
		break;

        case BCMFRONT_P_TunerState_eStableLock:
		{
#ifdef DBG_TUNER_STATUS_TIMER
			/* Report status and kick off our status timer again */
            BCMFRONT_P_PrintStatus(pTuner);
	        pTuner->hTimerStatus = NTIMER_ScheduleTimer(BCMFRONT_STATUS_FREQ,
														BCMFRONT_P_TuneTimer_Callback,
														pTuner,
														BCMFRONT_P_TunerMsg_ePeriodicStatus);
#endif

			if (msg == BCMFRONT_P_TunerMsg_eMonitorBer)
			{
				/*calculate Bererror. No state transition required */
				BCMFRONT_P_Calculate_ber(pTuner);

				pTuner->hTimerMonitorBer = NTIMER_ScheduleTimer(BCMFRONT_MONITOR_BER,
																BCMFRONT_P_TuneTimer_Callback,
																pTuner,
																BCMFRONT_P_TunerMsg_eMonitorBer);
			}
            /* This is the state the tuner remains locked for 100 ms */
            else if(msg == BCMFRONT_P_TunerMsg_eRequestTune)
			{
				/* Received request command */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eLocking);
            }
            else if(msg == BCMFRONT_P_TunerMsg_eUnlockInterrupt)
			{
				/* Tuner changes from unlocked to locked */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eLosingLock);
            }
            /* It's not possible for this state to receive all other commands. Ignore. */
        }
		break;

        case BCMFRONT_P_TunerState_eLosingLock:
		{
            /* This is the state the tuner becomes unlocked from locked */

			if(msg == BCMFRONT_P_TunerMsg_eRequestTune)
			{
				/* Received request command */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eLocking);
            }
            else if(msg == BCMFRONT_P_TunerMsg_eLockInterrupt)
			{
				/* Tuner changes from unlocked to locked */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eInitialLock);
            }
            else if(msg == BCMFRONT_P_TunerMsg_eLockTimeout)
			{
				/* Unlocked for 2 seconds */
                BCMFRONT_P_GotoState(pTuner, BCMFRONT_P_TunerState_eUnlocked);
            }

            /* It's not possible for this state to receive all other commands. Ignore. */
        }
		break;

        case BCMFRONT_P_TunerMsg_ePeriodicStatus:
		{
			BCMFRONT_P_PrintStatus(pTuner);
		}
		break;

        default:
            break;
    }
}

/****************************************************************************
    This is the function to check whether any tuner timer is up
****************************************************************************/
static void BCMFRONT_P_TuneTimer_Callback(void *context, int param)
{
    BCMFRONT_SAT_Tuner * pTuner = (BCMFRONT_SAT_Tuner *)context;

	DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Entry pTuner 0x%X, TunerMsg %d", pTuner, param));

    if (pTuner == NULL)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received context is NULL"));
        return;
    }

    /* Timer has fired and is expired. Clear it on our side -- but we need
       to know which timer this is. Look at the message
    */
    switch (param)
	{
        case BCMFRONT_P_TunerMsg_eLockTimeout:
            pTuner->hTimerLock = NULL;
            break;

        case BCMFRONT_P_TunerMsg_eDebounceTimeout:
            pTuner->hTimerDebounce = NULL;
            break;

        case BCMFRONT_P_TunerMsg_ePeriodicStatus:
            pTuner->hTimerStatus = NULL;
			 break;

		case BCMFRONT_P_TunerMsg_eMonitorBer:
			pTuner->hTimerMonitorBer = NULL;
            break;

		case BCMFRONT_P_TunerMsg_eUnlockPeriodic:
			pTuner->hTimerDiseqcPeriodic = NULL;
            break;
    }

    /* Send the tuner and the message to the state machine */
    BKNI_AcquireMutex(pTuner->hStateMachineMutex);
    BCMFRONT_P_TuneStateMachine(pTuner, param);
    BKNI_ReleaseMutex(pTuner->hStateMachineMutex);
}

/****************************************************************************
****************************************************************************/
static void FRONT_P_LockStatus_Callback(void *context, int param)
{
    BCMFRONT_SAT_Tuner * pTuner;
    NEXUS_FrontendSatelliteStatus status;

    pTuner = (BCMFRONT_SAT_Tuner *)context;

	if ( pTuner == NULL )
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "IS NULL"));
        return;
    }

    NEXUS_Frontend_GetSatelliteStatus(pTuner->frontend, &status);

	DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "LockStatus_Callback - \ndemodLocked %d \nFreq %u Hz \nSymRt %u"
															,	status.demodLocked
															,	status.frequency
															,	status.symbolRate ));

    /* Send the lock status to the tune state machine */
    BKNI_AcquireMutex(pTuner->hStateMachineMutex);
    BCMFRONT_P_TuneStateMachine(pTuner, status.demodLocked ? BCMFRONT_P_TunerMsg_eLockInterrupt : BCMFRONT_P_TunerMsg_eUnlockInterrupt);
    BKNI_ReleaseMutex(pTuner->hStateMachineMutex);
}

/****************************************************************************
****************************************************************************/
static void BCMFRONT_P_Diseqc_Callback(void *context, int param)
{
	BERR_Code rc = BERR_SUCCESS;
	BCMFRONT_SAT_Tuner * pTuner = (BCMFRONT_SAT_Tuner *)context;
	size_t ReplyLength;
	NEXUS_FrontendDiseqcMessageStatus	diseqcStatus;
	uint8_t 							aReplyBuffer[BCMFRONT_DISEQC_REPLY_BUF_SIZE];

    //DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Diseqc Send Complete"));

    if (pTuner == NULL)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_INVALID_PARAMETER %d", NEXUS_INVALID_PARAMETER));
	    rc = (NEXUS_INVALID_PARAMETER);
	    return;
    }

    rc = NEXUS_Frontend_GetDiseqcReply(pTuner->frontend, &diseqcStatus, aReplyBuffer, BCMFRONT_DISEQC_REPLY_BUF_SIZE, &ReplyLength);
	if (rc != BERR_SUCCESS)
	{
	    DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "BAST_GetDiseqcStatus failed"));
    }
	else
	{
	    switch (diseqcStatus)
	    {
            case NEXUS_FrontendDiseqcMessageStatus_eSuccess:
#ifdef BSPCFG_DISEQC_TWOPOINTZERO
                if (ReplyLength <= 0)
				{
                    break;
                }

                /* On the callback, we need to use the savedDiseqcCommand. This is what
                   our "send" task used and it avoids the fact that the application can
                   call in at anytime with a new command, corrupting some of the values
                   that we need until the command sequence has completed.

                   if tag == 0, it means an unsolicited response
                */
#if 0
                {
                    int i;
                    DBG_MSG_FRONTEND_SAT(("DISEQC reply_data (%d bytes): ", ReplyLength));
                    for (i=0;i<ReplyLength;i++)
					{
                        DBG_MSG_FRONTEND_SAT(("%02x ", aReplyBuffer[i]));
                    }
                }
#endif
                if (COREDiseqcResponseXt(param, ReplyLength, &aReplyBuffer[0], pTuner->savedDiseqcCommand.tag) != OK)
				{
                    DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "COREDiseqcResponseXt failed"));
                }
                /* Clear the tag so that we know solicited response is done */
                pTuner->diseqcCommand.tag = 0;
#endif
            break;

            case NEXUS_FrontendDiseqcMessageStatus_eRxOverflow:
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "DISEQC rx overflow"));
            break;

            case NEXUS_FrontendDiseqcMessageStatus_eRxReplyTimeout:
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "DISEQC rx reply timeout"));
            break;

            case NEXUS_FrontendDiseqcMessageStatus_eRxParityError:
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "DISEQC rx parity error"));
            break;

            default:
            break;
        }
	}
	BKNI_SetEvent(pTuner->hDiseqcDoneEvent);
}

/****************************************************************************
****************************************************************************/
static NEXUS_FrontendHandle BCMFRONT_P_SatOpen(uint8_t frontNum, bool bIsCustomerLna)
{
#ifndef NEXUS_BCM_HDI_TWEAK
	NEXUS_7346FrontendSettings frontendSettings;

	NEXUS_Frontend_GetDefault7346Settings(&frontendSettings);
	frontendSettings.channelNumber = frontNum;

#if (NEXUS_ENABLE_EXTERNAL_LNA == 1)
	if(bIsCustomerLna == true)
	{
		/*Customer might need to do something for customer LNA*/
	}
	else
	{
		frontendSettings.lnaSettings.out0 = NEXUS_7346LnaInput_eNone;
		frontendSettings.lnaSettings.out1 = NEXUS_7346LnaInput_eNone;
		frontendSettings.lnaSettings.daisy = NEXUS_7346LnaInput_eNone;
		frontendSettings.isInternalLna = false;
	}
#else
	frontendSettings.lnaSettings.out0 = NEXUS_7346LnaInput_eIn0;
	frontendSettings.lnaSettings.out1 = NEXUS_7346LnaInput_eNone;
	frontendSettings.lnaSettings.daisy = NEXUS_7346LnaInput_eNone;
	frontendSettings.isInternalLna = true;
#endif

	return(NEXUS_Frontend_Open7346(&frontendSettings));
#else
	printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
#endif //!NEXUS_BCM_HDI_TWEAK
}

/****************************************************************************
	Diseqc Reset when Diseqc H/W is hanged up.
****************************************************************************/
static HDI_STATUS BCMFRONT_P_DiseqcReset(BCMFRONT_SAT_Tuner * pTuner)
{
	BERR_Code rc;
	HDI_STATUS hdiStatus = OK;
	NEXUS_FrontendDiseqcSettings diseqcSettings;

	rc = NEXUS_Frontend_ResetDiseqc(pTuner->frontend, 0x0);
	if(rc)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
        return NOT_OK;
	}

    BKNI_AcquireMutex(gSatContext.hFrontendMutex);

	/*Restore Diseqc settings*/
	NEXUS_Frontend_GetDiseqcSettings(pTuner->frontend, &diseqcSettings);

	rc = NEXUS_Frontend_SetDiseqcSettings(pTuner->frontend, &diseqcSettings);

	if (rc)
	{
		DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
		hdiStatus = NOT_OK;
		goto errComplete;
	}

errComplete:
    BKNI_ReleaseMutex(gSatContext.hFrontendMutex);

    return hdiStatus;
}

extern OS_EVENT *driver_sync_sem;

/****************************************************************************
	Diseqc Message Task
****************************************************************************/
static void BCMFRONT_P_DiseqcSendTask(void *param)
{
    BERR_Code berr;
    NEXUS_Error nerr;
    BCMFRONT_DISEQC_PARAMS * pDiseqcCmd;
	BCMFRONT_SAT_Tuner * pTuner = (BCMFRONT_SAT_Tuner *)param;
	UBYTE err;

	DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "released driver_sync_sem"));

    /* We're going to do a lot of work with the "saved command" structure. Create
       an abbreviated pointer
    */
    pDiseqcCmd = &pTuner->savedDiseqcCommand;

    while (1)
	{
        /* Wait forever for someone to tell us a new message is ready to be sent */
        berr = BKNI_WaitForEvent(pTuner->hDiseqcSendEvent, BKNI_INFINITE);

        /* Just in case we have multiple events pending...*/
        BKNI_ResetEvent(pTuner->hDiseqcSendEvent);

        if (berr != BERR_SUCCESS)
		{
            /* Something bad happened with our event mechanism. Not sure we can recover
               from this, but we'll try
            */
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "berr %d", berr));
            BKNI_Sleep(500);
            continue;
        }

        /* Lock the diseqc data and copy into our local variables. We don't want another
           call from the app to corrupt the data while we're trying to send it.
        */
    	BKNI_AcquireMutex(pTuner->hDiseqcMessageMutex);

    	if (pTuner->diseqcCommand.bNewMessage == TRUE)
		{
    	    /* We have a new message available. Copy the message details into our local
    	       variable
    	    */
    	    BKNI_Memcpy(pDiseqcCmd, &(pTuner->diseqcCommand), sizeof(*pDiseqcCmd));

    	    /* Clear the "new" flag */
    	    pTuner->diseqcCommand.bNewMessage = FALSE;
    	    pDiseqcCmd->bSatCr = FALSE;
    	}

    	BKNI_ReleaseMutex(pTuner->hDiseqcMessageMutex);

    	/* We're not supposed to resend SatCR commands */
    	if (pDiseqcCmd->bSatCr == TRUE)
		{
        	continue;
    	}

        /* Nothing to do if there is no command */
        if (pDiseqcCmd->length == 0)
		{
            continue;
        }

        if (pDiseqcCmd->bNewMessage == TRUE)
		{
            uint8_t i;
            uint8_t command_order = 0;
            NEXUS_FrontendDiseqcSettings diseqcSettings;

            /* Only need to do this once */
            pDiseqcCmd->bNewMessage = FALSE;

            BKNI_AcquireMutex(gSatContext.hFrontendMutex);

            NEXUS_Frontend_GetDiseqcSettings(pTuner->frontend, &diseqcSettings);
            diseqcSettings.toneBurst = NEXUS_FrontendDiseqcToneBurst_eNone;

            for (i=0; i<pDiseqcCmd->length; i++)
			{
				if (pDiseqcCmd->command[i] != 0xFF)
				{
                    command_order++;
                }

                /*Command Byte*/
                if (command_order == BCMFRONT_DISEQC_COMMAND_BYTE)
				{
                    /*SatCr command*/
                    if (pDiseqcCmd->command[i] == BCMFRONT_DISEQC_SATCR_A || pDiseqcCmd->command[i] == BCMFRONT_DISEQC_SATCR_B)
					{
                        /* SatCR commands are not repeated on our periodic unlock tick */
                        pDiseqcCmd->bSatCr = TRUE;
                    }
					else
					{
                        /*Diseqc command*/
                        pDiseqcCmd->bSatCr = FALSE;

                        /*Tone_Burst Mode setting*/
                        if (pDiseqcCmd->command[i] == BCMFRONT_DISEQC_SET_POS_A)
						{
                            diseqcSettings.toneBurst = NEXUS_FrontendDiseqcToneBurst_eUnmodulated;
                        }
                        else if (pDiseqcCmd->command[i] == BCMFRONT_DISEQC_SET_POS_B)
						{
                            /*Data_Burst Mode setting*/
                            diseqcSettings.toneBurst = NEXUS_FrontendDiseqcToneBurst_eNominal;
                        }
                    }
                }
            }

            nerr = NEXUS_Frontend_SetDiseqcSettings(pTuner->frontend, &diseqcSettings);

            BKNI_ReleaseMutex(gSatContext.hFrontendMutex);

			if (nerr != NEXUS_SUCCESS)
			{
				DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerr %d", nerr));
                continue;
            }
        }

        nerr = NEXUS_Frontend_SendDiseqcMessage(pTuner->frontend,
                								pDiseqcCmd->command,
                								pDiseqcCmd->length,
                								&(pTuner->cbDiseqcComplete));

        if (nerr != NEXUS_SUCCESS)
		{
            /* Our send attempt failed. I would think this is likely a problem with the
               s/w layer and not the FE hardware. Try reseting and continue.
            */
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Send Failed nerr %d", nerr));
            BCMFRONT_P_DiseqcReset(pTuner);
            continue;
        }

        /* Now we need to wait for the response from the frontend. Hopefully this will
           never fail, but we need to be prepared for that possiblity.
        */
        berr = BKNI_WaitForEvent(pTuner->hDiseqcDoneEvent, BCMFRONT_DISEQC_TIMEOUT_COMPLETE);

        if (berr == BERR_TIMEOUT)
		{
            /* We never got a response. Should we reset right away or use a fail count? */
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Diseqc Msg Timeout"));
            BCMFRONT_P_DiseqcReset(pTuner);
        }
    };
}

/******************************************************************************
 BCMFRONT_P_GetInputPower() - Estimate input power in dBm
 Below code comes from AST PI and diags\satfe
******************************************************************************/
void BCMFRONT_P_MultU32U32(uint32_t A, uint32_t B, uint32_t *P_hi, uint32_t *P_lo)
{
   uint32_t A_lo = A & 0xFFFF;
   uint32_t A_hi = (A >> 16) & 0xFFFF;
   uint32_t B_lo = B & 0xFFFF;
   uint32_t B_hi = (B >> 16) & 0xFFFF;
   uint32_t P, P0, P1, P2, P3, c;

   P = B_lo * A_lo;
   P0 = P & 0xFFFF;
   P1 = (P >> 16) & 0xFFFF;

   P = B_hi * A_hi;
   P2 = P & 0xFFFF;
   P3 = (P >> 16) & 0xFFFF;

   P = B_lo * A_hi;
   P1 += (P & 0xFFFF);
   P2 += ((P >> 16) & 0xFFFF);

   P = B_hi * A_lo;
   P1 += (P & 0xFFFF);
   P2 += ((P >> 16) & 0xFFFF);

   c = (P1 >> 16) & 0xFFFF;

   if (c)
   {
	  P1 &= 0xFFFF;
	  P2 += c;
   }

   c = (P2 >> 16) & 0xFFFF;

   if (c)
   {
	  P2 &= 0xFFFF;
	  P3 += c;
   }

   P3 &= 0xFFFF;
   *P_hi = P2 | (P3 << 16);
   *P_lo = P0 | (P1 << 16);
}

void BCMFRONT_P_DivU64U32(uint32_t A_hi, uint32_t A_lo, uint32_t B, uint32_t *Q_hi, uint32_t *Q_lo)
{
   uint32_t X;
   int i;

   X = *Q_hi = *Q_lo = 0;

   for (i = 63; i >= 0; i--)
   {
	  X = (X << 1);

	  if (i >= 32)
	  {
		 *Q_hi = *Q_hi << 1;
		 X |= ((A_hi & (1 << (i - 32))) ? 1 : 0);
	  }
	  else
	  {
		 *Q_lo = *Q_lo << 1;
		 X |= ((A_lo & (1 << i)) ? 1 : 0);
	  }

	  if (X >= B)
	  {
		 if (i >= 32)
			*Q_hi |= 1;
		 else
			*Q_lo |= 1;
		 X -= B;
	  }
   }
}

uint32_t BCMFRONT_P_findmsb(uint32_t i)
{
   uint32_t j=0;

   while (i>0)
   {
      i>>=1;
      j++;
   }
   return j;
}


uint32_t BCMFRONT_P_log10(uint32_t i)
{
   uint32_t log10=0x34936000,log2,fixans;
   uint32_t diff,den;
   uint32_t divh,divl,j,ansl,mul1h,mul1l,mul2h,mul2l,logh,logl;

   log10=882073600;
   j=BCMFRONT_P_findmsb(i);	/*the msb position is equal to log2base2*/

   diff =(i-(1<<(j-1)));
   den=(1<<j)-(1<<(j-1));

   BCMFRONT_P_DivU64U32(diff,0,den,&divh,&divl); /*the slope calculated for interpolation*/
   j--;
   log2=j+divh;/*found the log2base2*/

   BCMFRONT_P_DivU64U32(log2,divl,3321,&divh,&ansl);/*convert log2base2 to log2base10 3.321 is log10tobase2*/
   BCMFRONT_P_MultU32U32(divh,1000,&mul1h,&mul1l);
   BCMFRONT_P_MultU32U32(ansl,1000,&mul2h,&mul2l);

   logh=mul1h+mul2h;
   logl=mul1l+mul2l;

   fixans=(logh & 0xf)<<28;/*convert to 4.28 format*/
   fixans+=((logl >> 4));

   return fixans;
}

static void BCMFRONT_P_GetInputPower(uint32_t lnaAgc, uint32_t bbAgc, uint32_t rfagc, uint32_t ifagc,
									int32_t agf,uint32_t tuner_freq, int *pPower)
{
   int32_t G_lna, G_rfpga, G_ifpga, G_fga, G_aif, G_agt, P_ndfctl, P_freq, P_adj, a, d;
   uint32_t P_hi, P_lo, Q_hi, Q_lo, b, c, val32;
   int32_t r1, r2, r3;

   *pPower = 0;

   r1 = (lnaAgc >> 26) & 0x3F;
   r2 = (bbAgc >> 26) & 0x3F;

   /* internal SDS tuner */
   r3 = (ifagc >> 26) & 0x3F;

   if (r3 >= 54)
	  r3 = 54;

   G_lna = ((63-r1) << 23) - (16 << 24); /* scaled 2^24 */
   G_rfpga = 300312166 - (r2*5033165);	 /* scaled 2^24 */
   G_ifpga = (3<<24) - (r3*(1<<23)); /* scaled 2^24 */
   G_fga = -251658240; /* scaled 2^24 */

   b = BCMFRONT_P_log10(agf & 0xFFFFFF00); /* Q28 */
   b = (b >> 8);
   b &= ~0xFF000000;
   G_aif = -20 * (int32_t)b; /* Q20 */

   if ((agf & 0x0F) != 0x0A)
	  G_agt = 114293106;
   else
	  G_agt = 0;

   switch (agf & 0xC0)
   {
	  case 0x00: /* quarterband */
		 P_ndfctl = 0; /* no adjustment */
		 break;

	  case 0x40: /* thirdband */
		 P_ndfctl = 41943040; /* adjust by 20log10(.75)*2^24 */
		 break;

	  case 0x80: /* halfband */
		 P_ndfctl = 6<<24; /* adjust by 20log10(.5)*2^24 */
		 break;

	  default: /* sharpened halfband */
		 P_ndfctl = 12<<24; /* adjust by 20log10(.25)*2^24 */
		 break;
   }

   if (tuner_freq <= 950000000UL)
	{
	  P_freq = 22<<24; /* 22.0*2^24 */
	}
   else if (tuner_freq > 2150000000UL)
	  P_freq = 327155712; /* 19.5*2^24 */
   else
   {
	  /* P_freq = a*(tuner_freq-b)/c + d */
	  if (tuner_freq <= 1085000000UL)
	  {
		 /* P_freq = 22.0 - (((float)tuner_freq - 950000000.0) / 135000000.0) */
		 a = 1;
		 b = 950000000UL;
		 c = 135000000;
		 d = 22<<24;
	  }
	  else if (tuner_freq <= 1300000000UL)
	  {
		 /* P_freq = 21.0 + (1.5*((float)tuner_freq - 1085000000.0) / 215000000.0) */
		 a = 25165824;
		 b = 1085000000UL;
		 c = 215000000;
		 d = 21<<24;
	  }
	  else if (tuner_freq <= 1445000000UL)
	  {
		 /* P_freq = 22.5 - (1.5 *((float)tuner_freq - 1300000000.0) / 145000000.0) */
		 a = -25165824;
		 b = 1300000000UL;
		 c = 145000000;
		 d = 377487360;
	  }
	  else if (tuner_freq <= 1575000000UL)
	  {
		 /* P_freq = 21.0 */
		 a = 0;
		 b = 0;
		 c = 1;
		 d = 21<<24;
	  }
	  else if (tuner_freq <= 1665000000UL)
	  {
		 /* P_freq = 21.0 + (0.5 *((float)tuner_freq - 1575000000.0) / 90000000.0) */
		 a = 8388608;
		 b = 1575000000UL;
		 c = 90000000;
		 d = 21<<24;
	  }
	  else /* (tuner_freq <= 2150000000UL) */
	  {
		 /* P_freq = 21.5 - (2.0 *((float)tuner_freq - 1665000000.0) / 485000000.0) */
		 a = -33554432;
		 b = 1665000000UL;
		 c = 485000000;
		 d = 360710144;
	  }

	  if (a >= 0)
		 val32 = (uint32_t)a;
	  else
		 val32 = (uint32_t)-a;

	  BCMFRONT_P_MultU32U32(tuner_freq - b, val32, &P_hi, &P_lo);
	  BCMFRONT_P_DivU64U32(P_hi, P_lo, c, &Q_hi, &Q_lo);

	  if (a >= 0)
		 P_freq = (int32_t)Q_lo;
	  else
		 P_freq = (int32_t)-Q_lo;

	  P_freq += d;
	  P_freq = -P_freq;
   }

   P_adj = (int32_t)(168<<20); /* scaled 2^20 */
   *pPower = (G_lna + G_rfpga + G_ifpga + G_fga + G_agt + P_ndfctl + P_freq) / 16777216;
   *pPower += (G_aif + P_adj) / 1048576;

   return;
}


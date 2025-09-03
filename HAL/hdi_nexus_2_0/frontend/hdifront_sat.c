#include <math.h>
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdievent.h"
#include "hdifront_sat_lnb.h"

#include "nexus_base.h"
#include "nexus_frontend.h"
#include "nexus_frontend_satellite.h"

#include "ntimer.h"
#include "hdifront_sat.h"
#include "diagout.h"

BDBG_MODULE(hdifront_sat);

#ifdef _DEBUG
#define DBG_MSG_FRONTEND_SAT(X)         //NEXUS_SHIM_MSG(X)
#define DBG_WRN_FRONTEND_SAT(X)         //NEXUS_SHIM_WRN(X)
#define DBG_ERR_FRONTEND_SAT(X)         NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_FRONTEND_SAT(X)
#define DBG_WRN_FRONTEND_SAT(X)
#define DBG_ERR_FRONTEND_SAT(X)
#endif //_DEBUG

#define FE_SAT_EV_PROCESS_DISEQC_CMD    0
#define FE_SAT_EV_NOTIFY_SIGNAL_STATUS  1

static ULONG    fe_sat_task_stack[(32 * 1024)/4];
#define         fe_sat_q_size    (200)
OS_EVENT        *fe_sat_ev_queue;
static void     *fe_sat_queue[fe_sat_q_size];

static UBYTE bcm_tuner_p_get_cnr(unsigned snr_estimate);
BOOLEAN FE_GetLnbFault(DEVICE_NO device_no);

void* SAT_Get_Inputband_Handle(ULONG uInputBand)
{
    int loop = 0;

    for(loop = 0; loop < gpst_fe_sat_context->no_of_sat_tuners; loop++)
    {
        if(gpst_fe_sat_context->pst_sat_fe[loop].in_use && (gpst_fe_sat_context->pst_sat_fe[loop].InputBand == uInputBand))
        {
            DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "uInputBand %ld, h_frontend 0x%X", uInputBand, gpst_fe_sat_context->pst_sat_fe[loop].h_frontend));
            return gpst_fe_sat_context->pst_sat_fe[loop].h_frontend;
        }
    }
    return NULL;
}

FE_SAT_INFO* get_fe_sat_info_slot(DEVICE_NO device_no)
{
    int loop = 0;

    for(loop = 0; loop < gpst_fe_sat_context->no_of_sat_tuners; ++loop)
    {
        if(gpst_fe_sat_context->pst_sat_fe[loop].InputBand == device_no)
        {
            return &gpst_fe_sat_context->pst_sat_fe[loop];
        }
    }
    return NULL;
}

BOOLEAN is_valid_fe_sat_device(DEVICE_NO device_no)
{
    if(get_fe_sat_info_slot(device_no))
    {
        return TRUE;
    }
    else
    {
        FALSE;
    }
}

HDI_STATUS FE_Sat_ReleaseInputBand(NEXUS_InputBand device_no)
{
    FE_SAT_INFO *get_fe_sat = NULL;
    BERR_Code   rc          = OK;

    do
    {
        if(NULL == (get_fe_sat = get_fe_sat_info_slot(device_no)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received device number is not available"));
            rc = NOT_OK; break;
        }
        //NEXUS_Frontend_Close(get_fe_sat->h_frontend);
        NEXUS_Frontend_Release(get_fe_sat->h_frontend);
        get_fe_sat->h_frontend  = NULL;
        get_fe_sat->in_use      = FALSE;

    }while(0);
}

HDI_STATUS FE_Sat_ConfigureInputBand(NEXUS_InputBand device_no)
{
    NEXUS_FrontendDiseqcSettings    diseqc_settings     = {0};
    NEXUS_FrontendAcquireSettings   acquire_settings    = {0};
    NEXUS_FrontendCapabilities      fe_capabilities     = {0};
    FE_SAT_INFO                     *get_fe_sat         = NULL;
    BERR_Code                       rc                  = OK;

    do
    {
        if(NULL == (get_fe_sat = get_fe_sat_info_slot(device_no)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received device number is not available"));
            rc = NOT_OK;
            break;
        }

        NEXUS_Frontend_GetDefaultAcquireSettings(&acquire_settings);

        acquire_settings.mode   = NEXUS_FrontendAcquireMode_eByIndex;
        acquire_settings.index  = device_no; //fe device number

        if(NULL == (get_fe_sat->h_frontend = NEXUS_Frontend_Acquire(&acquire_settings)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL,
                                    "fe acquire failed, device_no %d, inputband %d",
                                    device_no, get_fe_sat->InputBand));
            rc = NOT_OK;
            break;
        }
        DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "inputBand_no %d, h_frontend 0x%X",
            get_fe_sat->InputBand, get_fe_sat->h_frontend));

        memset(&fe_capabilities, 0, sizeof(fe_capabilities));
        NEXUS_Frontend_GetCapabilities(get_fe_sat->h_frontend, &fe_capabilities);

        if(!fe_capabilities.satellite)
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL,
                                            "not a satellite device - device_no %d", device_no));
            rc = NOT_OK;
            break;
        }

        /*Diseqc TX mode setting*/
        NEXUS_Frontend_GetDiseqcSettings(get_fe_sat->h_frontend, &diseqc_settings);

        diseqc_settings.toneMode    = NEXUS_FrontendDiseqcToneMode_eTone;
        diseqc_settings.toneBurst    = NEXUS_FrontendDiseqcToneBurst_eNone;

        if(OK != (rc = NEXUS_Frontend_SetDiseqcSettings(get_fe_sat->h_frontend, &diseqc_settings)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",    rc));
            break;
        }

        /* After setting Diseqc Tone TX mode, Reset need to be called*/
        if(OK != (rc = NEXUS_Frontend_ResetDiseqc(get_fe_sat->h_frontend, 0x0)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",    rc));
            break;
        }
        /*Nexus doesn't intialise diseqc params, so HDI need to initialise diseqc params as to chip default*/
        NEXUS_Frontend_GetDiseqcSettings(get_fe_sat->h_frontend, &diseqc_settings);

        /* Initially we set the disqqc as 18v with horizontal polarization
         * with 22Khz off as low band as initiallization.
         */
        diseqc_settings.lnbEnabled     = TRUE;
        diseqc_settings.voltage        = NEXUS_FrontendDiseqcVoltage_e18v;
        diseqc_settings.toneEnabled    = FALSE;

        if(OK != (rc = NEXUS_Frontend_SetDiseqcSettings(get_fe_sat->h_frontend, &diseqc_settings)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",    rc));
            break;
        }
    }while(0);

    return rc;
}

HDI_STATUS FrontEnd_Sat_Init(int *num_sat_frontends)
{
    int         loop    = 0;
    HDI_STATUS  status  = OK;

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "entry"));

    do
    {
        *num_sat_frontends = 0;

        if(NULL == (gpst_fe_sat_context = shim_memory_alloc(sizeof(FE_SAT_Context))))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "memory allocation failure"));
            status = NOT_OK;
            break;
        }
        memset(gpst_fe_sat_context, 0, sizeof(FE_SAT_Context));

        gpst_fe_sat_context->max_no_of_tuners   = get_caps_max_no_of_fe();
        gpst_fe_sat_context->no_of_sat_tuners   = get_caps_no_of_satellite_fe();

        DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "max_fe %d, no_sat_fe %d",
            gpst_fe_sat_context->max_no_of_tuners, gpst_fe_sat_context->no_of_sat_tuners));

        if(NULL == (gpst_fe_sat_context->pst_sat_fe = shim_memory_alloc(gpst_fe_sat_context->no_of_sat_tuners * sizeof(FE_SAT_INFO))))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "memory allocation failure"));
            status = NOT_OK;
            break;
        }
        memset(gpst_fe_sat_context->pst_sat_fe, 0, (gpst_fe_sat_context->no_of_sat_tuners * sizeof(FE_SAT_INFO)));

        for(loop = 0; loop < gpst_fe_sat_context->no_of_sat_tuners; ++loop)
        {
            FE_SAT_INFO                 *pTuner             = NULL;
            RF_FE_CAPS                  *pst_fe_sat_cap_ext = NULL;
            NEXUS_FRONTEND_CAPABILITIES *pst_fe_sat_cap     = NULL;

            if(NULL == (pst_fe_sat_cap = get_caps_satellite_fe_cap(loop)))
            {
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received NULL pst_fe_sat_cap"));
                status = NOT_OK;
                break;
            }

            if(NULL == (pst_fe_sat_cap_ext = get_caps_satellite_fe_cap_ext(loop)))
            {
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received NULL pst_fe_sat_cap_ext"));
                status = NOT_OK;
                break;
            }

            pTuner = &gpst_fe_sat_context->pst_sat_fe[loop]; // this cannot be null

            pTuner->in_use      = FALSE;
            pTuner->InputBand   = pst_fe_sat_cap->device_no;
            pTuner->num_of_caps = 1; //number of caps is always 1 for one particular fe type

            memcpy(&pTuner->st_fe_sat_caps, pst_fe_sat_cap_ext, sizeof(RF_FE_CAPS));

            DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "iband %d, no_caps %d, fe_type 0x%X, min %u, max %u, mode %d, mod %d, rolloff %d, lnbv %d lnbc %d, lnbp %d",
                    pTuner->InputBand,
                    pTuner->num_of_caps,
                    pTuner->st_fe_sat_caps.fe_type,
                    pTuner->st_fe_sat_caps.min_frequency,
                    pTuner->st_fe_sat_caps.max_frequency,
                    pTuner->st_fe_sat_caps.u.satCaps.mode,
                    pTuner->st_fe_sat_caps.u.satCaps.mod,
                    pTuner->st_fe_sat_caps.u.satCaps.rolloff,
                    pTuner->st_fe_sat_caps.u.satCaps.bLnbVoltage,
                    pTuner->st_fe_sat_caps.u.satCaps.bLnbCurrent,
                    pTuner->st_fe_sat_caps.u.satCaps.bLnbPulse));

            if(OK != (status = Mutex_Init(&pTuner->hFrontendMutex, NULL)))
            {
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "status %d",  status));
                status = NOT_OK;
                break;
            }
            pTuner->cbDiseqcComplete.callback   = FE_P_Diseqc_Callback;
            pTuner->cbDiseqcComplete.context    = pTuner;
            pTuner->cbDiseqcComplete.param      = pTuner->InputBand;
            pTuner->ePolarizationMode           = VOLTAGE_MODE;
            pTuner->polarisation                = HORIZONTAL;
        }

    }while(0);

    if(OK != status)
    {
        if(gpst_fe_sat_context && gpst_fe_sat_context->pst_sat_fe)
        {
            shim_memory_free(gpst_fe_sat_context->pst_sat_fe);
            gpst_fe_sat_context->pst_sat_fe = NULL;
        }

        if(gpst_fe_sat_context)
        {
            shim_memory_free(gpst_fe_sat_context);
            gpst_fe_sat_context = NULL;
        }
    }
    else
    {
        unsigned int taskPriority = 80;

        /* Create a diseqc "send" task. We have multiple entry points that must be serialized,
           plus we need to wait for a diseqc command to successfully complete before we can
           issue the next command. The easiest way to do this will be with a serialization
           task.
        */
        if(NULL == (fe_sat_ev_queue = OSQCreate(fe_sat_queue, fe_sat_q_size)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "psi_fltrq_ev_queue is NULL"));
            status = NOT_OK;
        }
        else if(OK != (status = OSAddTask(FE_Sat_Task, taskPriority, fe_sat_task_stack, 32 * 1024)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in creating DiseqcSendTask"));
        }
        else
        {
            *num_sat_frontends = gpst_fe_sat_context->no_of_sat_tuners;
        }
    }
    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "status %d, no_of_sat_tuners %d",
                                                                status, gpst_fe_sat_context->no_of_sat_tuners));
    return status;
}

extern unsigned int ser_chge_time_ticks, ser_chge_time_milli_secs;

//move this logic to init
HDI_STATUS FE_Sat_ActivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no)
{
    HDI_STATUS                      hdiStatus           = OK;
    FE_SAT_INFO                     *get_fe_sat         = NULL;
    NEXUS_FrontendDiseqcSettings    diseqc_settings     = {0};
    NEXUS_FrontendAcquireSettings   acquire_settings    = {0};
    NEXUS_FrontendCapabilities      fe_capabilities     = {0};
    BERR_Code                       rc                  = OK;

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xconn=0x%lx, device_no=%ld", xconnection, device_no));

    do
    {
        if(NULL == (get_fe_sat = get_fe_sat_info_slot(device_no)))
        {
           DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device_no %ld", device_no));
           hdiStatus = NOT_OK;
           break;
        }

        DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "activate_rf() - In - dev %d, xcon %d, inuse %d, time %u %u, diff %d %d\n",
                            device_no, xconnection, get_fe_sat->in_use,
                            OSTimeGet(), OSTimeGetInMilliSecs(),
                            (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs)));

        if(!get_fe_sat->in_use)
        {
            NEXUS_Frontend_GetDefaultAcquireSettings(&acquire_settings);

            acquire_settings.mode   = NEXUS_FrontendAcquireMode_eByIndex;
            acquire_settings.index  = device_no; //fe device number

            if(NULL == (get_fe_sat->h_frontend = NEXUS_Frontend_Acquire(&acquire_settings)))
            {
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL,
                                        "fe acquire failed, device_no %d, inputband %d",
                                        device_no, get_fe_sat->InputBand));
                hdiStatus = NOT_OK;
                break;
            }
            DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "inputBand_no %d, h_frontend 0x%X",
                                                                    get_fe_sat->InputBand,
                                                                    get_fe_sat->h_frontend));
            memset(&fe_capabilities, 0, sizeof(fe_capabilities));
            NEXUS_Frontend_GetCapabilities(get_fe_sat->h_frontend, &fe_capabilities);

            if(!fe_capabilities.satellite)
            {
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL,
                                                "not a satellite device - device_no %d", device_no));
                hdiStatus = NOT_OK;
                break;
            }

            /*Diseqc TX mode setting*/
            NEXUS_Frontend_GetDiseqcSettings(get_fe_sat->h_frontend, &diseqc_settings);

            diseqc_settings.toneMode    = NEXUS_FrontendDiseqcToneMode_eTone;
            diseqc_settings.toneBurst    = NEXUS_FrontendDiseqcToneBurst_eNone;

            if(OK != (rc = NEXUS_Frontend_SetDiseqcSettings(get_fe_sat->h_frontend, &diseqc_settings)))
            {
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
                hdiStatus = NOT_OK;
                break;
            }

            /* After setting Diseqc Tone TX mode, Reset need to be called*/
            if(OK != (rc = NEXUS_Frontend_ResetDiseqc(get_fe_sat->h_frontend, 0x0)))
            {
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",    rc));
                hdiStatus = NOT_OK;
                break;
            }
            /*Nexus doesn't intialise diseqc params, so HDI need to initialise diseqc params as to chip default*/
            NEXUS_Frontend_GetDiseqcSettings(get_fe_sat->h_frontend, &diseqc_settings);

            /* Initially we set the disqqc as 18v with horizontal polarization
             * with 22Khz off as low band as initiallization.
             */
            diseqc_settings.lnbEnabled     = TRUE;
            diseqc_settings.voltage        = NEXUS_FrontendDiseqcVoltage_e18v;
            diseqc_settings.toneEnabled    = FALSE;

            if(OK != (rc = NEXUS_Frontend_SetDiseqcSettings(get_fe_sat->h_frontend, &diseqc_settings)))
            {
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
                hdiStatus = NOT_OK;
                break;
            }
            get_fe_sat->in_use = TRUE;
        }
        else
        {
			HDI_PL_SAT_FRONT_END_LOCKED_XT		*pPlLocked;
			HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT	*pPlNotLocked;

            DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "fe %d is already configured with other xcon, new_xcon %d", device_no, xconnection));

			pPlLocked		= &get_fe_sat->PlDigitalLocked;
			pPlNotLocked	= &get_fe_sat->PlDigitalNotLocked;

			/* If it is already locked / unlocked post it to the xconn */
			if(get_fe_sat->eSatLockStatus == SAT_FRONT_END_LOCKED)
			{
				pPlLocked->xconnection = xconnection;
				OSQPostToCore(HDI_EV_SAT_FRONT_END_LOCKED_XT, pPlLocked, sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));
			}
			else
			{
				pPlNotLocked->xconnection				= xconnection;
				pPlNotLocked->sat_lock_failure_reason	= SAT_NO_SIGNAL;
				OSQPostToCore(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, pPlNotLocked, sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT));
			}
        }
        get_fe_sat->xconn[get_fe_sat->usageCount] = xconnection;
        get_fe_sat->usageCount++;

    }while(0);

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "activate_rf() - Out - dev %d, xcon %d, time %u %u, diff %d %d\n",
                        device_no, xconnection,
                        OSTimeGet(), OSTimeGetInMilliSecs(),
                        (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs)));

    return hdiStatus;
}

HDI_STATUS FE_Sat_DeactivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no)
{
    int         i,
                j;
    HDI_STATUS  hdiStatus   = OK;
    FE_SAT_INFO *pTuner     = NULL;

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xconn=0x%lx, device_no=%ld", xconnection, device_no));

    do
    {
        if(NULL == (pTuner = get_fe_sat_info_slot(device_no)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld not exist.", device_no));
            hdiStatus = NOT_OK;
            break;
        }

        printf("deactivate_rf() - In - dev %d, xcon %d, time %u %u, diff %d %d\n",
                            device_no, xconnection,
                            OSTimeGet(), OSTimeGetInMilliSecs(),
                            (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs));

        Mutex_Lock(pTuner->hFrontendMutex);

        for(i = 0; i < pTuner->usageCount; i++)
        {
            if(pTuner->xconn[i] == xconnection)
            {
                /* Shift all other xonnection entries to the front of the array */
                for(j = i; j < pTuner ->usageCount - 1; j++)
                {
                    pTuner->xconn[j] = pTuner->xconn[j+1];
                }
                break;
            }
        }

        if(i < pTuner->usageCount)
        {
            pTuner->xconn[pTuner->usageCount - 1] = 0;
            pTuner->usageCount--;

            DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Frontend device %ld deactivated xconn 0x%lx (%d)."
                                                            ,    device_no
                                                            ,    xconnection
                                                            ,    pTuner ->usageCount));
        }
        else
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld is not in use." ,device_no));
            hdiStatus = NOT_OK;
            break;
        }

        if(!pTuner->usageCount) //release tuner if it is not associated any xconnection
        {
            // not req NEXUS_Frontend_Close(pTuner->h_frontend);
            NEXUS_Frontend_Untune(pTuner->h_frontend);
            //NEXUS_Frontend_Release(pTuner->h_frontend);
            //pTuner->h_frontend  = NULL;
            //pTuner->in_use      = FALSE;
        }

    }while(0);

    if(pTuner)
    {
        Mutex_Unlock(pTuner->hFrontendMutex);
    }

    printf("deactivate_rf() - Out - dev %d, xcon %d, time %u %u, diff %d %d\n",
                        device_no, xconnection,
                        OSTimeGet(), OSTimeGetInMilliSecs(),
                        (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs));

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "hdiStatus %d", hdiStatus));
    return hdiStatus;
}

HDI_STATUS FE_Sat_GetRfSignalStrengthCapXt(DEVICE_NO device_no, RF_STRENGTH_CAPS *strength_caps_p)
{
    HDI_STATUS  hdiStatus   = OK;
    FE_SAT_INFO *pTuner     = NULL;

    //Mutex_Lock(pTuner->hFrontendMutex);

    do
    {
        if(NULL == (pTuner = get_fe_sat_info_slot(device_no)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld does not exist.", device_no));
            hdiStatus = NOT_OK;
            break;
        }

        strength_caps_p->signal_strength_min = 0;
        strength_caps_p->signal_strength_max = 255; //TBD how to do

    }while(0);

    //Mutex_Unlock(pTuner->hFrontendMutex);

    return hdiStatus;
}

HDI_STATUS FE_Sat_GetRfSignalStrengthXt(DEVICE_NO device_no, UBYTE *signal_strength_p)
{
    NEXUS_Error                     rc;
    HDI_STATUS                      hdiStatus   = OK;
    FE_SAT_INFO                     *pTuner     = NULL;
    NEXUS_FrontendSatelliteStatus   satStatus;

    //Mutex_Lock(pTuner->hFrontendMutex);

    do
    {
        if(signal_strength_p == NULL)
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NULL signal strength pararm."));
            hdiStatus = PARAMETER_ERROR; break;
        }

        if(NULL == (pTuner = get_fe_sat_info_slot(device_no)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld does not exist.", device_no));
            hdiStatus = PARAMETER_ERROR; break;
        }

        if(NEXUS_SUCCESS != (rc = NEXUS_Frontend_GetSatelliteStatus(pTuner->h_frontend, &satStatus)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Get Satellitestauts EC %d \n", rc));
            hdiStatus = NOT_OK; break;
        }

        /* Use SNR to measure the signal strength */
        *signal_strength_p = 0;

        if(satStatus.demodLocked)
        {
            int     dbm;
            uint8_t percentage_strength;

            FE_P_GetInputPower(0, 0, satStatus.rfAgc, satStatus.ifAgc, satStatus.agf, satStatus.frequency, &dbm);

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
    }while(0);

    //Mutex_Unlock(pTuner->hFrontendMutex);

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "hdiStatus %d, device %ld, strength %d", hdiStatus, device_no, *signal_strength_p));

    return hdiStatus;
}

HDI_STATUS FE_Sat_GetSignalBERXt(DEVICE_NO device_no, ULONG *error_count_p, ULONG *count_window_p)
{
    FE_SAT_INFO *pTuner;

    if(NULL == (pTuner = get_fe_sat_info_slot(device_no)))
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld does not exist.", device_no));
        return PARAMETER_ERROR;
    }

    if((error_count_p == NULL) || (count_window_p == NULL))
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NULL signal error_count pararms."));
        return PARAMETER_ERROR;
    }

    *error_count_p  = pTuner->bitErros;
    *count_window_p = pTuner->count_window;     //impement BER TODO

    return OK;
}

HDI_STATUS FE_Sat_GetRfCNRCapabilityXt(DEVICE_NO device_no, RF_CNR_CAPS *cnr_caps_p)
{
    HDI_STATUS hdiStatus = OK;

    cnr_caps_p->cnr_min             = 0;
    cnr_caps_p->cnr_max             = 255;
    cnr_caps_p->cnr_delay           = 0;
    cnr_caps_p->cnr_scale_factor    = 1;

    return hdiStatus;
}

HDI_STATUS FE_Sat_GetRfCNRXtEx(DEVICE_NO device_no, USHORT *cnr_p)
{
    NEXUS_Error                     rc;
    HDI_STATUS                      hdiStatus   = OK;
    FE_SAT_INFO                     *pTuner     = NULL;
    NEXUS_FrontendSatelliteStatus   satStatus;

    //Mutex_Lock(pTuner->hFrontendMutex);

    do
    {
        *cnr_p = 0;

        if(NULL == (pTuner = get_fe_sat_info_slot(device_no)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld does not exist.", device_no));
            hdiStatus = PARAMETER_ERROR; break;
        }

        if(NEXUS_SUCCESS != (rc = (NEXUS_Frontend_GetSatelliteStatus(pTuner->h_frontend, &satStatus))))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Get CNR %d \n", rc));
            hdiStatus = NOT_OK; break;
        }

        if(satStatus.demodLocked)
        {
            *cnr_p = bcm_tuner_p_get_cnr(satStatus.snrEstimate);
        }

    }while(0);

    //Mutex_Unlock(pTuner->hFrontendMutex);

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "hdiStatus %d, device %ld, CNR %d", hdiStatus, device_no, *cnr_p));

    return hdiStatus;
}

/*
 * Convert Nexus SNR to CDI CNR
 * Nexus SNR estimate is in 1/100dB.
 * CDI CNR is 0.1 dB units between 0 and 255 where:
 *    255 = 25.5 dB
 *      0 = 0 dB
 */
static UBYTE bcm_tuner_p_get_cnr(unsigned snr_estimate)
{
    UBYTE cnr;
    unsigned temp;

    if(snr_estimate > 2550)
    { /* 2550 = 25.5 dB */
        cnr = 255;
    }
    else
    {
        /* Capture rounding error */
        temp = snr_estimate + 5;
        temp /= 10;
        cnr = temp;
    }
    return cnr;
}

HDI_STATUS HDISendDiseqcCommandXt(DEVICE_NO device_no, USHORT command_len, const UBYTE *command, TAG tag)
{
    HDI_STATUS    status  = NOT_OK;
    FE_SAT_INFO *pTuner = NULL;

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %ld, command_len %d, tag %p"
                                                                    ,    device_no
                                                                    ,    command_len
                                                                    ,    tag ));

    if(command == NULL || command_len == 0)
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid command_len = %d, command = %d"
                                                                        ,    command_len
                                                                        ,    command));
        return PARAMETER_ERROR;
    }

    if(NULL == (pTuner = get_fe_sat_info_slot(device_no)))
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device %ld", device_no));
        return HARDWARE_RESTRICTION;
    }

    {
        int i;

        DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "command"));

        for(i = 0; i < command_len; ++i)
        {
            DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "0x%02X", command[i]));
        }
    }

    /* bookkeeping */
    if(command_len > FE_SAT_DISEQC_COMMAND_BUF_SIZE)
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "command_len %ld is too long", command_len));
        return PARAMETER_ERROR;
    }

    pTuner->diseqcCommand.bNewMessage   = TRUE;
    pTuner->diseqcCommand.tag           = tag;
    pTuner->diseqcCommand.length        = command_len;
    memcpy(pTuner->diseqcCommand.command, command, command_len);

    if(OK != (status = OSQPostPayload(fe_sat_ev_queue, FE_SAT_EV_PROCESS_DISEQC_CMD, &pTuner, sizeof(void *))))
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pTuner &0x%X 0x%X, status %d", &pTuner, pTuner, status));
    }
    return status;
}

HDI_STATUS HDISetSatFreqSearchRange(USHORT upper_bound, USHORT lower_bound)
{
    DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_IMPLEMENTED"));
    return FEATURE_NOT_IMPLEMENTED;
}

/****************************************************************************
    Request a satellite frontend lock
****************************************************************************/
HDI_STATUS HDIRequestSatLockXt(DEVICE_NO device_no, MODULATION_PARAMS *modulation_p, RATE_PARAMS *rate_p)
{
    MODULATION_PARAMS_EX stModParamsEx;

    if((modulation_p == NULL) || (rate_p == NULL))
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NULL mod and rat params."));
        return PARAMETER_ERROR;
    }
    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Bef conversion Freq[%lu] SyRt[%lu] Device No[%d] CodeRate[%d]\n"
                                                    , modulation_p->frequency
                                                    , rate_p ->symbol_rate
                                                    , device_no
                                                    , rate_p ->code_rate));

    stModParamsEx.frequency     = modulation_p->frequency;
    stModParamsEx.modulation    = modulation_p->modulation;
    rate_p->symbol_rate         = rate_p->symbol_rate;

    stModParamsEx.mod_sys = SAT_DVB_S;
    stModParamsEx.rolloff = ROLLOFF_0_35;

    return HDIRequestSatLockXtEx(device_no, &stModParamsEx, rate_p);
}

HDI_STATUS HDIRequestSatLockXtEx(DEVICE_NO              device_no,
                                  MODULATION_PARAMS_EX  *modulation_p,
                                  RATE_PARAMS           *rate_p)
{
    NEXUS_Error                     rc          = OK;
    HDI_STATUS                      hdiStatus   = OK;
    FE_SAT_INFO                     *pTuner     = NULL;
    unsigned int                    freq        = 0,
                                    srate       = 0;
    NEXUS_FrontendSatelliteSettings satSettings;
    unsigned int                    loc_time_1 = 0,
                                    loc_time_2 = 0;
    do
    {
        printf("requestlock() - In - time %u %u, diff %d %d\n",
                            OSTimeGet(), OSTimeGetInMilliSecs(),
                            (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs));

        /* validate input parameters */
        if((modulation_p == NULL) || (rate_p == NULL))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NULL mod and rat params."));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        if(NULL == (pTuner = get_fe_sat_info_slot(device_no)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device %ld", device_no));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "device %ld, freq %lu, code_rate %d, sym_rate %lu, mod %lu, sys %lu, rolloff %d"
                                                                        , device_no
                                                                        , modulation_p->frequency
                                                                        , rate_p->code_rate
                                                                        , rate_p->symbol_rate
                                                                        , modulation_p->modulation
                                                                        , modulation_p->mod_sys
                                                                        , modulation_p->rolloff));
        /* check connection */
        if(pTuner->usageCount == 0)
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_XCONNECTION %d",  NO_XCONNECTION));
            hdiStatus = NO_XCONNECTION;
            break;
        }

        /* Qualify FEC rate */
        if((rate_p->code_rate != FEC_NONE) && (rate_p->code_rate != FEC_AUTO))
        {
            if((rate_p->code_rate < FEC_1_2) || (rate_p->code_rate > FEC_9_10))
            {
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
                hdiStatus = PARAMETER_ERROR;
                break;
            }
        }

        /* Validate symbol rate parameter based on NDS spec */
        if((rate_p->symbol_rate < HDI_LOWER_SYMBOLERATES) || (rate_p->symbol_rate > HDI_UPPER_SYMBOLERATES))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        /* Qualify the roll-off */
        if((modulation_p->rolloff < ROLLOFF_0_35) || (modulation_p->rolloff > ROLLOFF_AUTO))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        /* Qualify the SAT mod system */
        if((modulation_p->mod_sys != SAT_DVB_S) && (modulation_p->mod_sys != SAT_DVB_S2))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        /* Validate frequency parameter based on NDS spec */
        if((modulation_p->frequency < HDI_LOWER_FREQUENCY) || (modulation_p->frequency > HDI_UPPER_FREQUENCY))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frequency %ld out of range (%ld, %ld)"
                                                                        ,   modulation_p->frequency
                                                                        ,   HDI_LOWER_FREQUENCY
                                                                        ,   HDI_UPPER_FREQUENCY ));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        /* Copy modulation parameters for our tune request */
        memcpy(&(pTuner->modParams), modulation_p, sizeof(pTuner->modParams));
        memcpy(&(pTuner->rateParams), rate_p, sizeof(pTuner->rateParams));

        NEXUS_Frontend_GetDefaultSatelliteSettings(&satSettings);

        /* Convert NDS parameters to AST porting interface */
        satSettings.frequency   = pTuner->modParams.frequency * HDI_FREQUENCY_UNITS;
        satSettings.symbolRate  = pTuner->rateParams.symbol_rate * HDI_SYM_RATE_UNITS;
        satSettings.mode        = FE_P_GetModulationType(pTuner->modParams.mod_sys,
                                                            pTuner->modParams.modulation);

        satSettings.lockCallback.callback   = FRONT_P_LockStatus_Callback;
        satSettings.lockCallback.context    = pTuner;
        satSettings.lockCallback.param      = device_no;

        /* Shrivan - If enable the below codeRate param then the signal is not locked.
         * So configure the param bFecAutoAlways as TRUE in satInitsettings. bspcfg.c
         */
    /* aychella/26Jun2018 - For testing */
#if 0
        satSettings.codeRate = FE_P_GetCodeRateParams(pTuner->rateParams.code_rate,
                                                            pTuner->pFrontendSatConfig->nim.bFecAutoAlways);
#endif /* #if 0 */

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
        satSettings.ldpcPilotScan   = TRUE;
        satSettings.nyquistRolloff  = NEXUS_FrontendSatelliteNyquistFilter_e35;
        satSettings.ldpcPilotScan   = FALSE;

        pTuner->modParams.rolloff           = FALSE;
        pTuner->eSatLockStatusLast          = SAT_FRONT_END_NOT_LOCKED;
        pTuner->eSatLockStatus              = SAT_FRONT_END_NOT_LOCKED;
        pTuner->PlDigitalLocked.locked_rate = rate_p->rate_params_index;

        DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "[B4 TuneSat] device_no %d, frontend 0x%X, freq %lu, sr %lu, mode %d, cr %d TunModParFreq[0x%X-%lu] TunModParSyRt[0x%X-%lu]\n"
                                                            ,   device_no
                                                            ,   pTuner->h_frontend
                                                            ,   satSettings.frequency
                                                            ,   satSettings.symbolRate
                                                            ,   satSettings.mode
                                                            ,   satSettings.codeRate
                                                            ,   pTuner->modParams.frequency
                                                            ,   pTuner->modParams.frequency
                                                            ,   pTuner->rateParams.symbol_rate
                                                            ,   pTuner->rateParams.symbol_rate));

        loc_time_1 = OSTimeGetInMilliSecs();

        if(NEXUS_SUCCESS != (rc = NEXUS_Frontend_TuneSatellite(pTuner->h_frontend, &satSettings)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "tunesat failed, rc %d", rc));
            hdiStatus = NOT_OK;
            break;
        }
        print_get_lock_status();
        loc_time_2 = OSTimeGetInMilliSecs();

    }while(0);

    printf("requestlock() - Out - status %d, loc_time %u %u, time %u %u, diff %d %d\n",
                        hdiStatus,
                        loc_time_2, loc_time_1,
                        OSTimeGet(), OSTimeGetInMilliSecs(),
                        (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs));

    return hdiStatus;
}

HDI_STATUS HDIRequestSatStatusXt(DEVICE_NO device_no, SAT_LOCK_STATUS *sat_status_p, TAG *lock_rate_p)
{
    NEXUS_Error                     nerr        = OK;
    HDI_STATUS                      hdi_status  = OK;
    FE_SAT_INFO                     *pTuner     = NULL;
    NEXUS_FrontendSatelliteStatus   status;

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, ""));

    do
    {
        if(NULL == (pTuner = get_fe_sat_info_slot(device_no)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device %ld", device_no));
            hdi_status = PARAMETER_ERROR;
            break;
        }

        Mutex_Lock(pTuner->hFrontendMutex);

        /* check connection */
        if(pTuner->usageCount == 0)
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_XCONNECTION %d", NO_XCONNECTION));
            hdi_status = NO_XCONNECTION;
            break;
        }

        /* Push this check down here to make QCT happy */
        if((sat_status_p == NULL) || (lock_rate_p == NULL))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
            hdi_status = PARAMETER_ERROR;
            break;
        }

        if(OK != (nerr = NEXUS_Frontend_GetSatelliteStatus(pTuner->h_frontend, &status)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in getting sat status, nerr %d", nerr));
            hdi_status = PARAMETER_ERROR;
            break;
        }
        *sat_status_p   = (status.tunerLocked && status.demodLocked) ? SAT_FRONT_END_LOCKED : SAT_FRONT_END_NOT_LOCKED;
        *lock_rate_p    = pTuner->PlDigitalLocked.locked_rate;

    }while(0);

    if(pTuner)
    {
        Mutex_Unlock(pTuner->hFrontendMutex);
    }
    return hdi_status;
}

HDI_STATUS HDIGetSatCapabilityXt(DEVICE_NO device_no, SAT_FRONT_END_CAPS *sat_capability_p)
{
    FE_SAT_INFO                 *pTuner;
    NEXUS_FrontendCapabilities  capabilities;

    if(sat_capability_p == NULL)
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "alternative_rate_p is NULL"));
        return PARAMETER_ERROR;
    }

    if(NULL == (pTuner = get_fe_sat_info_slot(device_no)))
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device %ld", device_no));
        return PARAMETER_ERROR;
    }

    NEXUS_Frontend_GetCapabilities(pTuner->h_frontend, &capabilities);

    /* Start by clearing everything out */
    memset(sat_capability_p, 0x00, sizeof(*sat_capability_p));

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
    return OK;
}

HDI_STATUS FE_Sat_SelectLnbPolarisationControlXt(DEVICE_NO device_no, POLARISATION_MODES mode)
{
    NEXUS_Error                     rc;
    HDI_STATUS                      hdiStatus = OK;
    NEXUS_FrontendDiseqcSettings    diseqcSettings;
    FE_SAT_INFO                     *pTuner;

    do
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "device_no %ld mode %d", device_no, mode));

        if(NULL == (pTuner = get_fe_sat_info_slot(device_no)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld not exist.", device_no));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        Mutex_Lock(pTuner->hFrontendMutex);

        if((mode == CURRENT_MODE) || (mode == PULSE_MODE))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Mode %d is not supported. Returning UNSUPPORTED_MODE",mode));
            hdiStatus = FEATURE_NOT_SUPPORTED;
            break;
        }

        NEXUS_Frontend_GetDiseqcSettings(pTuner->h_frontend, &diseqcSettings);

        switch(mode)
        {
            case VOLTAGE_MODE:
            {
                diseqcSettings.lnbEnabled = TRUE;
            }
            break;

            case NO_POLARISATION_CONTROL:
            default:
            {
                diseqcSettings.lnbEnabled = FALSE;
            }
            break;
        }

        if(NEXUS_SUCCESS != (rc = NEXUS_Frontend_SetDiseqcSettings(pTuner->h_frontend, &diseqcSettings)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "SetDiseqcSetting ERR: EC [%d]", rc));
            hdiStatus = NOT_OK;
            break;
        }
        pTuner->ePolarizationMode = mode;

    }while(0);

    if(pTuner)
    {
        Mutex_Unlock(pTuner->hFrontendMutex);
    }
    return hdiStatus;
}

HDI_STATUS FE_Sat_SetLnbPolarisationXt( DEVICE_NO device_no, POLARISATION signal_polarisation )
{
    NEXUS_Error                     rc;
    HDI_STATUS                      hdiStatus = OK;
    FE_SAT_INFO                     *pTuner;
    NEXUS_FrontendDiseqcSettings    diseqcSettings;

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %ld polar %d", device_no, signal_polarisation));

    do
    {
        if(NULL == (pTuner = get_fe_sat_info_slot(device_no)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld not exist.", device_no));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        Mutex_Lock(pTuner->hFrontendMutex);

        if(pTuner->ePolarizationMode == NO_POLARISATION_CONTROL)
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "POLARISATION_CONTROL_DISABLED %d", POLARISATION_CONTROL_DISABLED));
            hdiStatus = POLARISATION_CONTROL_DISABLED;
            break;
        }
        pTuner->polarisation = signal_polarisation;

        NEXUS_Frontend_GetDiseqcSettings(pTuner->h_frontend, &diseqcSettings);

        switch(signal_polarisation)
        {
            case HORIZONTAL:
            case LHCP:
            {
                diseqcSettings.voltage = NEXUS_FrontendDiseqcVoltage_e18v;
            }
            break;

            case VERTICAL:
            case RHCP:
            {
                diseqcSettings.voltage = NEXUS_FrontendDiseqcVoltage_e13v;
            }
            break;
        }

        if (NEXUS_SUCCESS != (rc = NEXUS_Frontend_SetDiseqcSettings(pTuner->h_frontend, &diseqcSettings)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
            hdiStatus = NOT_OK;
            break;
        }

    }while(0);

    if(pTuner)
    {
        Mutex_Unlock(pTuner->hFrontendMutex);
    }
    return hdiStatus;
}

HDI_STATUS FE_Sat_ActivateLnb22KHzToneXt(DEVICE_NO device_no, BOOLEAN state)
{
    NEXUS_Error                     rc;
    HDI_STATUS                      hdiStatus = OK;
    FE_SAT_INFO                     *pTuner;
    NEXUS_FrontendDiseqcSettings    diseqcSettings;

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no %ld state %d", device_no, state));

    do
    {
        if(NULL == (pTuner = get_fe_sat_info_slot(device_no)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld not exist.", device_no));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        Mutex_Lock(pTuner->hFrontendMutex);

        NEXUS_Frontend_GetDiseqcSettings(pTuner->h_frontend, &diseqcSettings);

        diseqcSettings.toneEnabled = state;

        if(NEXUS_SUCCESS != (rc = NEXUS_Frontend_SetDiseqcSettings(pTuner->h_frontend, &diseqcSettings)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "SetDiseqc EC %d ", rc));
            hdiStatus = NOT_OK;
            break;
        }
    }while(0);

    if(pTuner)
    {
        Mutex_Unlock(pTuner->hFrontendMutex);
    }
    return hdiStatus;
}

static NEXUS_FrontendSatelliteMode FE_P_GetModulationType( SAT_MODULATION_SYSTEM mod_sys, SAT_MODULATION modulation)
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

static NEXUS_FrontendSatelliteCodeRate FE_P_GetCodeRateParams(FEC_RATES eFecRate, bool bFecAutoAlways)
{
    NEXUS_FrontendSatelliteCodeRate aCodeRate = {0, 0, 0}; /* Scan mode*/
    FEC_RATES FecRate;
    uint8_t uFecTransformsize = sizeof(gFecTransform)/sizeof(gFecTransform[0]);
    uint8_t i = 0;

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "FecAutoAlways[%d] TransSz[%d]\n"
                                                    ,    bFecAutoAlways
                                                    ,    uFecTransformsize ));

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

static HDI_STATUS FE_P_Calculate_ber(FE_SAT_INFO * pTuner)
{
    BERR_Code rc = BERR_SUCCESS;
    NEXUS_FrontendSatelliteStatus satStatus;

    rc = NEXUS_Frontend_GetSatelliteStatus(pTuner->h_frontend, &satStatus);
    if(rc != BERR_SUCCESS)
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
        return NOT_OK;
    }
    /*This satus is always Lock staus*/

    switch(FE_P_GetModulationType(pTuner->modParams.mod_sys, pTuner->modParams.modulation))
    {
        /*If modualtaion is DVBS1, we calculate Ber with preViterbiError*/
        case NEXUS_FrontendSatelliteMode_eDvb:
        {
/* aychella/26Jun2018 - For testing */
#if 0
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
#endif /* #if 0 */
        }
        break;

        case NEXUS_FrontendSatelliteMode_eQpskLdpc:
        case NEXUS_FrontendSatelliteMode_e8pskLdpc:
        {
            pTuner->bitErros = FE_P_BerGetErrorCnt(satStatus.snrEstimate, pTuner->count_window);
        }
        break;

        default:
            return NOT_OK;
        break;
    }
    return rc;
}

static void FE_P_PostLockStatus(FE_SAT_INFO * pTuner)
{
    int                                 i;
    NEXUS_Error                         nerr    = NEXUS_SUCCESS;
    NEXUS_FrontendSatelliteStatus       status;
    HDI_PL_SAT_FRONT_END_LOCKED_XT      *pPlLocked;
    HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT  *pPlNotLocked;

    if(OK != (nerr = NEXUS_Frontend_GetSatelliteStatus(pTuner->h_frontend, &status)))
    {
        DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "LockStatus_Callback - nerr %d", nerr));
        return;
    }
    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "LockStatus_Callback - \nnerr %d \ntunerLocked %d \ndemodLocked %d \nFreq %u Hz \nSymRt %u \nUsg_cnt %u"
                                                            , nerr
                                                            , status.tunerLocked
                                                            , status.demodLocked
                                                            , status.frequency
                                                            , status.symbolRate
                                                            , pTuner->usageCount));

/* aychella/08Sep2018 - For testing */
#if 0
    printf("LockStatus_Callback - \nnerr %d \ntunerLocked %d \ndemodLocked %d \nFreq %u Hz \nSymRt %u \nUsg_cnt %u \ntime %u %u \ndiff %d %d \n\n"
                                                            , nerr
                                                            , status.tunerLocked
                                                            , status.demodLocked
                                                            , status.frequency
                                                            , status.symbolRate
                                                            , pTuner->usageCount
                                                            , OSTimeGet(), OSTimeGetInMilliSecs()
                                                            , (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs));
#endif /* #if 0 */
    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "LockStatus - nerr %d, t_lock %d, d_lock %d, freq %u, srate %u, xconn_cnt %u, time %u %u, diff %d %d \n\n"
                                                            , nerr
                                                            , status.tunerLocked
                                                            , status.demodLocked
                                                            , status.frequency
                                                            , status.symbolRate
                                                            , pTuner->usageCount
                                                            , OSTimeGet(), OSTimeGetInMilliSecs()
                                                            , (OSTimeGet() - ser_chge_time_ticks), (OSTimeGetInMilliSecs() - ser_chge_time_milli_secs)));
    pPlLocked       = &pTuner->PlDigitalLocked;
    pPlNotLocked    = &pTuner->PlDigitalNotLocked;

	pTuner->eSatLockStatus = (status.tunerLocked && status.demodLocked) ? SAT_FRONT_END_LOCKED : SAT_FRONT_END_NOT_LOCKED;

    for(i = 0; i < pTuner->usageCount; ++i)
    {
        if((status.tunerLocked && status.demodLocked))
        {
            pPlLocked->xconnection = pTuner->xconn[i];
            OSQPostToCore(HDI_EV_SAT_FRONT_END_LOCKED_XT, pPlLocked, sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));
        }
        else
        {
            pPlNotLocked->xconnection               = pTuner->xconn[i];
            pPlNotLocked->sat_lock_failure_reason   = SAT_NO_SIGNAL;
            OSQPostToCore(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, pPlNotLocked, sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT));
        }
    }
/* aychella/29Aug2018 - For testing */
#if 0
    FE_P_PrintStatus(pTuner);
#endif /* #if 0 */
}

static ULONG FE_P_BerGetErrorCnt(ULONG snrDb100times, ULONG uCountWindow)
{
    uint16_t i;
    ULONG    errorCount = 0;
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
static HDI_STATUS FE_P_PrintStatus(FE_SAT_INFO *pTuner)
{
//    UBYTE snr;
//    UBYTE range;
    NEXUS_Error rc;
    NEXUS_FrontendSatelliteStatus satStatus;

    rc = NEXUS_Frontend_GetSatelliteStatus(pTuner->h_frontend, &satStatus);

    if (rc != NEXUS_SUCCESS)
    {
        return NOT_OK;
    }

#if 0 /* Clean this up later */
    gpst_fe_sat_context->pstNimConfig->GetSNR(status.mode,
                                          status.snrEstimate,
                                          &snr);

    FE_P_SnrToRange(snr, &range);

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

static void FRONT_P_LockStatus_Callback(void *context, int param)
{
    HDI_STATUS status = OK;

    DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Entry"));

    do
    {
        if(context == NULL)
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received context is NULL"));
            status = NOT_OK;
            break;
        }
        else if(OK != (status = OSQPostPayload(fe_sat_ev_queue, FE_SAT_EV_NOTIFY_SIGNAL_STATUS, &context, sizeof(void *))))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context &0x%X 0x%X, status %d", &context, context, status));
            status = NOT_OK;
            break;
        }
        else if(OK != (status = OSQPostPayload(fe_sat_ev_queue, FE_SAT_EV_PROCESS_DISEQC_CMD, &context, sizeof(void *))))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context &0x%X 0x%X, status %d", &context, context, status));
            status = NOT_OK;
            break;
        }
    }while(0);

    DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Exit status %d", status));
}

static void FE_P_Diseqc_Callback(void *context, int param)
{
    BERR_Code                           rc = BERR_SUCCESS;
    FE_SAT_INFO                         *pTuner = (FE_SAT_INFO *)context;
    size_t                              ReplyLength;
    NEXUS_FrontendDiseqcMessageStatus    diseqcStatus;
    uint8_t                             aReplyBuffer[FE_SAT_DISEQC_REPLY_BUF_SIZE];

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Diseqc Send Complete"));

    if(pTuner == NULL)
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_INVALID_PARAMETER %d", NEXUS_INVALID_PARAMETER));
        rc = NEXUS_INVALID_PARAMETER;
        return;
    }

    if(BERR_SUCCESS != (rc = NEXUS_Frontend_GetDiseqcReply(pTuner->h_frontend,
                                                            &diseqcStatus,
                                                            aReplyBuffer,
                                                            FE_SAT_DISEQC_REPLY_BUF_SIZE,
                                                            &ReplyLength)))
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "BAST_GetDiseqcStatus failed"));
    }
    else
    {
        switch(diseqcStatus)
        {
            case NEXUS_FrontendDiseqcMessageStatus_eSuccess:
            {
                int i = 0;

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
                DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "DISEQC reply_data (%d bytes): ", ReplyLength));
                for(i = 0; i < ReplyLength; ++i)
                {
                    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "0x%02X ", aReplyBuffer[i]));
                }

                if(COREDiseqcResponseXt(param, ReplyLength, &aReplyBuffer[0], pTuner->savedDiseqcCommand.tag) != OK)
                {
                    DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "COREDiseqcResponseXt failed"));
                }
                /* Clear the tag so that we know solicited response is done */
                pTuner->diseqcCommand.tag = 0;
            }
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
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "invalid diseqcStatus %d", diseqcStatus));
            break;
        }
    }

    DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Diseqc Send Complete - exit"));
}

static HDI_STATUS FE_P_DiseqcReset(FE_SAT_INFO * pTuner)
{
    BERR_Code                       rc;
    HDI_STATUS                      hdiStatus = OK;
    NEXUS_FrontendDiseqcSettings    diseqcSettings;

    do
    {
        if(OK != (rc = NEXUS_Frontend_ResetDiseqc(pTuner->h_frontend, 0x0)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
            hdiStatus = NOT_OK;
            break;
        }

        /*Restore Diseqc settings*/
        NEXUS_Frontend_GetDiseqcSettings(pTuner->h_frontend, &diseqcSettings);

        if(OK != (rc = NEXUS_Frontend_SetDiseqcSettings(pTuner->h_frontend, &diseqcSettings)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
            hdiStatus = NOT_OK;
            break;
        }

    }while(0);

    return hdiStatus;
}

HDI_STATUS FE_P_ProcessDiseqcCommand(FE_SAT_INFO *pTuner)
{
    NEXUS_Error             nerr        = OK;
    FE_SAT_DISEQC_PARAMS    *pDiseqcCmd = NULL;

    pDiseqcCmd = &pTuner->savedDiseqcCommand;

    do
    {
        if(pTuner->diseqcCommand.bNewMessage == TRUE)
        {
            memcpy(pDiseqcCmd, &(pTuner->diseqcCommand), sizeof(*pDiseqcCmd));
            pTuner->diseqcCommand.bNewMessage = FALSE;
            pDiseqcCmd->bSatCr = FALSE;
        }

        /* We're not supposed to resend SatCR commands */
        if(pDiseqcCmd->bSatCr == TRUE)
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Don't Send SATCR again"));
            nerr = OK;
            break;
        }

        if(pDiseqcCmd->length == 0)
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Zero diseqc cmd"));
            nerr = PARAMETER_ERROR;
            break;
        }

        if(pDiseqcCmd->bNewMessage == TRUE)
        {
            uint8_t                         i;
            uint8_t                         command_order = 0;
            NEXUS_FrontendDiseqcSettings    diseqcSettings;

            /* Only need to do this once */
            pDiseqcCmd->bNewMessage = FALSE;

            NEXUS_Frontend_GetDiseqcSettings(pTuner->h_frontend, &diseqcSettings);
            diseqcSettings.toneBurst = NEXUS_FrontendDiseqcToneBurst_eNone;

            for(i = 0; i < pDiseqcCmd->length; i++)
            {
                if(pDiseqcCmd->command[i] != 0xFF)
                {
                    command_order++;
                }

                /*Command Byte*/
                if(command_order == FE_SAT_DISEQC_COMMAND_BYTE)
                {
                    /*SatCr command*/
                    if(pDiseqcCmd->command[i] == FE_SAT_DISEQC_SATCR_A || \
                            pDiseqcCmd->command[i] == FE_SAT_DISEQC_SATCR_B)
                    {
                        /* SatCR commands are not repeated on our periodic unlock tick */
                        pDiseqcCmd->bSatCr = TRUE;
                    }
                    else
                    {
                        /*Diseqc command*/
                        pDiseqcCmd->bSatCr = FALSE;

                        /*Tone_Burst Mode setting*/
                        if (pDiseqcCmd->command[i] == FE_SAT_DISEQC_SET_POS_A)
                        {
                            diseqcSettings.toneBurst = NEXUS_FrontendDiseqcToneBurst_eUnmodulated;
                        }
                        else if (pDiseqcCmd->command[i] == FE_SAT_DISEQC_SET_POS_B)
                        {
                            /*Data_Burst Mode setting*/
                            diseqcSettings.toneBurst = NEXUS_FrontendDiseqcToneBurst_eNominal;
                        }
                    }
                }
            }

            if(NEXUS_SUCCESS != (nerr = NEXUS_Frontend_SetDiseqcSettings(pTuner->h_frontend, &diseqcSettings)))
            {
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerr %d", nerr));
                break;
            }
        }

        if(NEXUS_SUCCESS != (nerr = NEXUS_Frontend_SendDiseqcMessage(pTuner->h_frontend,
                                                                    pDiseqcCmd->command,
                                                                    pDiseqcCmd->length,
                                                                    &(pTuner->cbDiseqcComplete))))
        {
            FE_P_DiseqcReset(pTuner);
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Send Failed, nerr %d", nerr));
            break;
        }

        BKNI_Sleep(FE_SAT_DISEQC_TIMEOUT_COMPLETE);
    }while(0);

    DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Exit, nerr %d", nerr));
}


static void FE_Sat_Task(void *param)
{
    UBYTE                   err;
    NEXUS_Error             nerr;
    FE_SAT_INFO             *pTuner     = NULL;
    FE_SAT_DISEQC_PARAMS    *pDiseqcCmd = NULL;
    OSMsg                   *msg        = NULL;

    pDiseqcCmd = &pTuner->savedDiseqcCommand;

    while(1)
    {
        if(NULL == (msg = OSQPend(fe_sat_ev_queue, 0, &err)))
        {
            DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Q empty"));
            continue;
        }

        pTuner = (FE_SAT_INFO *)(*((void **)msg->msg_pl));

        Mutex_Lock(pTuner->hFrontendMutex);

        switch(msg->msg_ev)
        {
            case FE_SAT_EV_PROCESS_DISEQC_CMD:
            {
                FE_P_ProcessDiseqcCommand(pTuner);
            }
            break;

            case FE_SAT_EV_NOTIFY_SIGNAL_STATUS:
            {
                FE_P_PostLockStatus(pTuner);
            }
            break;
        }
        OSFreeMsgBuffer(msg);

        Mutex_Unlock(pTuner->hFrontendMutex);
    };
}

void FE_P_MultU32U32(uint32_t A, uint32_t B, uint32_t *P_hi, uint32_t *P_lo)
{
   uint32_t A_lo = A & 0xFFFF;
   uint32_t A_hi = (A >> 16) & 0xFFFF;
   uint32_t B_lo = B & 0xFFFF;
   uint32_t B_hi = (B >> 16) & 0xFFFF;
   uint32_t P, P0, P1, P2, P3, c;

   P    = B_lo * A_lo;
   P0   = P & 0xFFFF;
   P1   = (P >> 16) & 0xFFFF;

   P    = B_hi * A_hi;
   P2   = P & 0xFFFF;
   P3   = (P >> 16) & 0xFFFF;

   P    = B_lo * A_hi;
   P1   += (P & 0xFFFF);
   P2   += ((P >> 16) & 0xFFFF);

   P    = B_hi * A_lo;
   P1   += (P & 0xFFFF);
   P2   += ((P >> 16) & 0xFFFF);

   c = (P1 >> 16) & 0xFFFF;
   if(c)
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

void FE_P_DivU64U32(uint32_t A_hi, uint32_t A_lo, uint32_t B, uint32_t *Q_hi, uint32_t *Q_lo)
{
   uint32_t X;
   int i;

   X = *Q_hi = *Q_lo = 0;

   for(i = 63; i >= 0; i--)
   {
      X = (X << 1);

      if(i >= 32)
      {
         *Q_hi = *Q_hi << 1;
         X |= ((A_hi & (1 << (i - 32))) ? 1 : 0);
      }
      else
      {
         *Q_lo = *Q_lo << 1;
         X |= ((A_lo & (1 << i)) ? 1 : 0);
      }

      if(X >= B)
      {
         if (i >= 32)
            *Q_hi |= 1;
         else
            *Q_lo |= 1;
         X -= B;
      }
   }
}

uint32_t FE_P_findmsb(uint32_t i)
{
   uint32_t j=0;

   while(i > 0)
   {
      i>>=1;
      j++;
   }
   return j;
}

uint32_t FE_P_log10(uint32_t i)
{
   uint32_t log10=0x34936000,log2,fixans;
   uint32_t diff,den;
   uint32_t divh,divl,j,ansl,mul1h,mul1l,mul2h,mul2l,logh,logl;

   log10=882073600;
   j=FE_P_findmsb(i);    /*the msb position is equal to log2base2*/

   diff = (i-(1<<(j-1)));
   den  = (1<<j)-(1<<(j-1));

   FE_P_DivU64U32(diff,0,den,&divh,&divl); /*the slope calculated for interpolation*/
   j--;
   log2=j+divh;/*found the log2base2*/

   FE_P_DivU64U32(log2,divl,3321,&divh,&ansl);/*convert log2base2 to log2base10 3.321 is log10tobase2*/
   FE_P_MultU32U32(divh,1000,&mul1h,&mul1l);
   FE_P_MultU32U32(ansl,1000,&mul2h,&mul2l);

   logh = mul1h+mul2h;
   logl = mul1l+mul2l;

   fixans=(logh & 0xf)<<28;/*convert to 4.28 format*/
   fixans+=((logl >> 4));

   return fixans;
}

static void FE_P_GetInputPower(uint32_t lnaAgc, uint32_t bbAgc, uint32_t rfagc, uint32_t ifagc,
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

   G_lna    = ((63-r1) << 23) - (16 << 24); /* scaled 2^24 */
   G_rfpga  = 300312166 - (r2*5033165);     /* scaled 2^24 */
   G_ifpga  = (3<<24) - (r3*(1<<23)); /* scaled 2^24 */
   G_fga    = -251658240; /* scaled 2^24 */

   b = FE_P_log10(agf & 0xFFFFFF00); /* Q28 */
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

    if(tuner_freq <= 950000000UL)
    {
        P_freq = 22<<24; /* 22.0*2^24 */
    }
    else if (tuner_freq > 2150000000UL)
      P_freq = 327155712; /* 19.5*2^24 */
    else
    {
        /* P_freq = a*(tuner_freq-b)/c + d */
        if(tuner_freq <= 1085000000UL)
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

        FE_P_MultU32U32(tuner_freq - b, val32, &P_hi, &P_lo);
        FE_P_DivU64U32(P_hi, P_lo, c, &Q_hi, &Q_lo);

        if(a >= 0)
            P_freq = (int32_t)Q_lo;
        else
            P_freq = (int32_t)-Q_lo;

      P_freq += d;
      P_freq = -P_freq;
   }

   P_adj    = (int32_t)(168<<20); /* scaled 2^20 */
   *pPower  = (G_lna + G_rfpga + G_ifpga + G_fga + G_agt + P_ndfctl + P_freq) / 16777216;
   *pPower += (G_aif + P_adj) / 1048576;

   return;
}

BOOLEAN FE_GetLnbFault(DEVICE_NO device_no)
{
    DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TBD revisit"));
    return FALSE;
}

void FE_RecoverLnbFault(DEVICE_NO device_no)
{
    DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TBD revisit"));
}

HDI_STATUS FE_EnableLNB(DEVICE_NO device_no, POLARISATION signal_polarisation)
{
    DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TBD revisit"));
    return 0;
}

HDI_STATUS FE_DisableLNB(DEVICE_NO device_no)
{
    DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TBD revisit"));
    return 0;
}

void print_get_lock_status(void)
{
    NEXUS_FrontendSatelliteStatus pStatus;
    NEXUS_FrontendHandle h_inputband = (NEXUS_FrontendHandle )SAT_Get_Inputband_Handle(NEXUS_InputBand_e0);

    if(h_inputband)
    {
        NEXUS_Frontend_GetSatelliteStatus(h_inputband, &pStatus);

        DBG_MSG_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "frontend 0x%X, demodLocked = %s",
                                                h_inputband
                                            ,   (pStatus.demodLocked ? "locked" : "unlocked")));

    }
    else
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NULL"));
    }
}


HDI_STATUS HDIRequestSatLockXt(DEVICE_NO device_no, MODULATION_PARAMS *modulation_p, RATE_PARAMS *rate_p);
HDI_STATUS HDISHIM_DemuxRouteXt(DEVICE_NO           demux_device,
                                 XCONNECTION        xconnection,
                                 PRODUCER_DEV_TYPE  prod_type,
                                 DEVICE_NO          prod_device,
                                 CONSUMER_DEV_TYPE  cons_type,
                                 DEVICE_NO          cons_device);
#define TUNER_DEV_0     0
#define TUNER_DEV_1     1

#define DEMUX_DEV_0     0
#define DEMUX_DEV_1     1
#define DEMUX_DEV_2     2

#define DECODER_DEV_0   0

#define XCONN_NO_0      1
#define XCONN_NO_1      2
#define XCONN_NO_2      3
#define XCONN_NO_3      4

#include "hdisectn.h"

int Frontend_TestCase(void)
{
    SUB_TABLE_PARAMS    sub_table_filter_params;
    ACQUISITION_PARAMS  acquisition_filter_params;
    USHORT              event_qualifier;
    TAG                 request_tag;
    TAG                 acquisition_tag;
    int                 status          = NOT_OK;
    RATE_PARAMS         rate_p          = {0, 3000000, FEC_1_2};
    MODULATION_PARAMS   modulation_p    = {1232000, 0};
    MODULATION_PARAMS_EX modulationEx_p = {0};

    return 0;

    //10982 - 9750 = 1232 * 1000
    //10790 - 9750 = 1040
    //11960 - 9750 = 2210

    modulationEx_p.frequency    = modulation_p.frequency;
    modulationEx_p.modulation   = modulation_p.modulation;
    modulationEx_p.mod_sys      = SAT_DVB_S;
    modulationEx_p.rolloff      = ROLLOFF_0_35;

    sub_table_filter_params.table_id                = 0x00;
    sub_table_filter_params.table_id_extension_1    = 1;
    sub_table_filter_params.table_id_extension_2    = 2;
    sub_table_filter_params.table_id_extension_3    = 3;
    sub_table_filter_params.sub_table_id_mask       = EXTENSIONS_NONE;
    acquisition_filter_params.pid                   = 0;
    acquisition_filter_params.first_section_number  = 0;
    acquisition_filter_params.last_section_number   = 0;
    acquisition_filter_params.version_number        = 0;
    acquisition_filter_params.acquisition_mask      = ACQUIRE_SUB_TABLE;
    event_qualifier                                 = 1;

    //XCONN_NO_0, TUNER_DEV_0, DEMUX_DEV_0
    status = HDIActivateRfFrontEndXt(XCONN_NO_0, SATELLITE, TUNER_DEV_0);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISHIM_DemuxRouteXt(DEMUX_DEV_0, XCONN_NO_0, PDT_SATFRONTEND, TUNER_DEV_0, CDT_UNSPECIFIED, 0);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIRequestSatLockXtEx(TUNER_DEV_0, &modulationEx_p, &rate_p);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISHIM_RequestSectionAcquisitionXtEx(DEMUX_DEV_0,
                                                    XCONN_NO_0,
                                                    &sub_table_filter_params,
                                                    &acquisition_filter_params,
                                                    event_qualifier,
                                                    &request_tag,
                                                    &acquisition_tag);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    //XCONN_NO_1, TUNER_DEV_1, DEMUX_DEV_1
    status = HDIActivateRfFrontEndXt(XCONN_NO_1, SATELLITE, TUNER_DEV_1);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISHIM_DemuxRouteXt(DEMUX_DEV_1, XCONN_NO_1, PDT_SATFRONTEND, TUNER_DEV_1, CDT_UNSPECIFIED, 0);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    modulationEx_p.mod_sys      = SAT_DVB_S2;
    modulationEx_p.modulation   = SAT_8PSK_SPECT_NON_INV;
    modulationEx_p.rolloff      = ROLLOFF_0_35;
    modulationEx_p.frequency    = 1040000;
    status = HDIRequestSatLockXtEx(TUNER_DEV_1, &modulationEx_p, &rate_p);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISHIM_RequestSectionAcquisitionXtEx(DEMUX_DEV_1,
                                                    XCONN_NO_1,
                                                    &sub_table_filter_params,
                                                    &acquisition_filter_params,
                                                    event_qualifier,
                                                    &request_tag,
                                                    &acquisition_tag);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    //XCONN_NO_2, TUNER_DEV_0, DEMUX_DEV_0
    status = HDIActivateRfFrontEndXt(XCONN_NO_2, SATELLITE, TUNER_DEV_0);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISHIM_DemuxRouteXt(DEMUX_DEV_0, XCONN_NO_2, PDT_SATFRONTEND, TUNER_DEV_0, CDT_UNSPECIFIED, 0);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    modulationEx_p.mod_sys      = SAT_DVB_S;
    modulationEx_p.modulation   = QPSK_SPECT_NON_INV;
    modulationEx_p.rolloff      = ROLLOFF_0_35;
    modulationEx_p.frequency    = 1232000;
    status = HDIRequestSatLockXtEx(TUNER_DEV_0, &modulationEx_p, &rate_p);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISHIM_RequestSectionAcquisitionXtEx(DEMUX_DEV_0,
                                                    XCONN_NO_2,
                                                    &sub_table_filter_params,
                                                    &acquisition_filter_params,
                                                    event_qualifier,
                                                    &request_tag,
                                                    &acquisition_tag);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    //XCONN_NO_3, TUNER_DEV_1, DEMUX_DEV_1
    status = HDIActivateRfFrontEndXt(XCONN_NO_3, SATELLITE, TUNER_DEV_1);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISHIM_DemuxRouteXt(DEMUX_DEV_1, XCONN_NO_3, PDT_SATFRONTEND, TUNER_DEV_1, CDT_UNSPECIFIED, 0);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    modulationEx_p.mod_sys      = SAT_DVB_S2;
    modulationEx_p.modulation   = SAT_8PSK_SPECT_NON_INV;
    modulationEx_p.rolloff      = ROLLOFF_0_35;
    modulationEx_p.frequency    = 1040000;
    status = HDIRequestSatLockXtEx(TUNER_DEV_1, &modulationEx_p, &rate_p);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISHIM_RequestSectionAcquisitionXtEx(DEMUX_DEV_1,
                                                    XCONN_NO_3,
                                                    &sub_table_filter_params,
                                                    &acquisition_filter_params,
                                                    event_qualifier,
                                                    &request_tag,
                                                    &acquisition_tag);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    sleep(600);

    return status;
}
/* aychella/28Aug2018 - For testing */
#if 0

//copy this after NEXUS_Frontend_TuneSatellite - hdifront_sat.c
last_status         = 0xFF;
is_tune_initiated   = 0;

//-------------------

int                     last_status = 0xFF;
NEXUS_FrontendHandle    is_tune_initiated;
static ULONG fe_sat_poll_task_stack[(32 * 1024)/4];

//copy this to frontend init
void code_for_poll(void)
{
    HDI_STATUS status;

    if(OK != (status = OSAddTask(fe_poll_task, 81, fe_sat_poll_task_stack, 32 * 1024)))
    {
        DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in creating fe_poll_task"));
    }
}

static HDI_STATUS fe_poll_task(void *param)
{
    NEXUS_Error                     rc;
    NEXUS_FrontendSatelliteStatus   satStatus;
    BCMFRONT_SAT_Tuner              *pTuner;

    while(1)
    {
        sleep(1);

        if(is_tune_initiated)
        {
            if(NEXUS_SUCCESS != (rc = NEXUS_Frontend_GetSatelliteStatus(pTuner->fxXXXXXXXx, &satStatus)))
            {
                DBG_ERR_FRONTEND_SAT((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in NEXUS_Frontend_GetSatelliteStatus"));
                return NOT_OK;
            }

            if(last_status != satStatus.demodLocked)
            {
                pTuner = &(gSatFeCntxt.astTuners[0]);

                last_status = satStatus.demodLocked;
                BCMFRONT_P_PostLockStatus(pTuner, last_status); //rework
            }
        }
    }
}

#endif /* #if 0 */

#if 0
#include "shim_ip.h"

#define FILE_NAME_1     "1"
#define FILE_NAME_2     "3"

#define RECORD_DURATION 300

void test_record(void)
{
    SUB_TABLE_PARAMS    sub_table_filter_params;
    ACQUISITION_PARAMS  acquisition_filter_params;
    USHORT              event_qualifier;
    TAG                 request_tag;
    TAG                 acquisition_tag;
    int                 status          = NOT_OK;
    RATE_PARAMS         rate_p          = {0, 3000000, FEC_1_2};
    MODULATION_PARAMS   modulation_p    = {1232000, 0};
    MODULATION_PARAMS_EX modulationEx_p = {0};
    unsigned int        tag_p;
    SHIM_OPEN_PARAMS    params          = {0};
    ESDESC              pid_list[10]    = {0};

    //return;
    //10982 - 9750 = 1232 * 1000
    //10790 - 9750 = 1040
    //11960 - 9750 = 2210
    //XCONN_NO_1, TUNER_DEV_1, DEMUX_DEV_1
    status = HDIActivateRfFrontEndXt(XCONN_NO_1, SATELLITE, TUNER_DEV_1);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    modulationEx_p.frequency    = modulation_p.frequency;
    modulationEx_p.modulation   = modulation_p.modulation;
    modulationEx_p.mod_sys      = SAT_DVB_S;
    modulationEx_p.rolloff      = ROLLOFF_0_35;
    status = HDIRequestSatLockXtEx(TUNER_DEV_1, &modulationEx_p, &rate_p);
    printf("%d %s>>satlock requested - status %d\n", __LINE__, __FUNCTION__, status);
    sleep(2);

#if 0
    printf("%d %s>>~~~~~~~~~~recording starts 1~~~~~~~~~~\n", __LINE__, __FUNCTION__);

    status = HDISHIM_DemuxRouteXt(DEMUX_DEV_1, XCONN_NO_1, PDT_SATFRONTEND, TUNER_DEV_1, CDT_FILE, 0);
    printf("%d %s>>recording demux routed - status %d\n", __LINE__, __FUNCTION__, status);

    params.open_params.rec_params.open_mode = 0;
    params.open_params.rec_params.disk_path = FILE_NAME_1;
    status = HDISHIM_OpenRecordXt(XCONN_NO_1, &params, &tag_p);
    printf("%d %s>>recording file opened - status %d, tag_p %d\n", __LINE__, __FUNCTION__, status, tag_p);

    pid_list[0].type    = 0x0F;
    pid_list[0].es_pid  = 1304;
    pid_list[1].type    = 0x04;
    pid_list[1].es_pid  = 1307;
    pid_list[2].type    = 0x04;
    pid_list[2].es_pid  = 1308;

    status = HDISHIM_SetConsumerPidsXt(DEMUX_DEV_1, XCONN_NO_1, 3, &pid_list);
    printf("%d %s>>recording set consumer pids - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStartRecordXt(tag_p);
    printf("%d %s>>recording started - status %d\n", __LINE__, __FUNCTION__, status);

    sleep(RECORD_DURATION);

    status = HDIStopRecordXt(tag_p);
    printf("%d %s>>recording stopped - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDICloseFileXt(tag_p);
    printf("%d %s>>recording file closed - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISHIM_DemuxUnrouteXt(DEMUX_DEV_1, tag_p);
    printf("%d %s>>recording demux unroute - status %d\n", __LINE__, __FUNCTION__, status);
#endif

#if 0
    printf("%d %s>>~~~~~~~~~~recording starts 2~~~~~~~~~~\n", __LINE__, __FUNCTION__);

    status = HDISHIM_DemuxRouteXt(DEMUX_DEV_1, XCONN_NO_1, PDT_SATFRONTEND, TUNER_DEV_1, CDT_FILE, 0);
    printf("%d %s>>recording demux routed - status %d\n", __LINE__, __FUNCTION__, status);

    params.open_params.rec_params.open_mode = 0;
    params.open_params.rec_params.disk_path = FILE_NAME_2;
    status = HDISHIM_OpenRecordXt(XCONN_NO_1, &params, &tag_p);
    printf("%d %s>>recording file opened - status %d, tag_p %d\n", __LINE__, __FUNCTION__, status, tag_p);

/* aychella/29Nov2018 - For testing */
#if 0
    pid_list[0].type    = 0x0F;
    pid_list[0].es_pid  = 1351;
    pid_list[1].type    = 0x04;
    pid_list[1].es_pid  = 1352;
    pid_list[2].type    = 0x04;
    pid_list[2].es_pid  = 1353;
#else
    pid_list[0].type    = 0x02;
    pid_list[0].es_pid  = 0x241;
    pid_list[1].type    = 0x04;
    pid_list[1].es_pid  = 0x242;
    pid_list[2].type    = 0x04;
    pid_list[2].es_pid  = 0x243;
#endif /* #if 0 */

    status = HDISHIM_SetConsumerPidsXt(DEMUX_DEV_1, XCONN_NO_1, 3, &pid_list);
    printf("%d %s>>recording set consumer pids - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStartRecordXt(tag_p);
    printf("%d %s>>recording started - status %d\n", __LINE__, __FUNCTION__, status);

    sleep(RECORD_DURATION);

    status = HDIStopRecordXt(tag_p);
    printf("%d %s>>recording stopped - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDICloseFileXt(tag_p);
    printf("%d %s>>recording file closed - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISHIM_DemuxUnrouteXt(DEMUX_DEV_1, tag_p);
    printf("%d %s>>recording demux unroute - status %d\n", __LINE__, __FUNCTION__, status);
#endif /* #if 0 */

/* aychella/29Nov2018 - For testing */
#if 0
    printf("%d %s>>~~~~~~~~~~playback starts 1~~~~~~~~~~\n", __LINE__, __FUNCTION__);

    params.open_params.pfromHdd_params.disk_path = FILE_NAME_1;
    status = HDISHIM_OpenPlayXt(XCONN_NO_2, &params, &tag_p);
    printf("%d %s>>playback file opened - status %d, tag_p %d\n", __LINE__, __FUNCTION__, status, tag_p);

    status = HDISHIM_DemuxRouteXt(DEMUX_DEV_2, tag_p, PDT_FILE, 0, CDT_DECODER, 0);
    printf("%d %s>>playback demux routed - status %d\n", __LINE__, __FUNCTION__, status);

    pid_list[0].type    = 0x0F;
    pid_list[0].es_pid  = 1304;
    pid_list[1].type    = 0x04;
    pid_list[1].es_pid  = 1308;
    pid_list[2].type    = 0xFF;
    pid_list[2].es_pid  = 1304;

    status = HDISHIM_SetConsumerPidsXt(DEMUX_DEV_2, tag_p, 3, &pid_list);
    printf("%d %s>>playback setconsumer pids - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIEnablePcrRecoveryXt(DEMUX_DEV_2);
    status = HDIEnableDecoderXt(tag_p, 0);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIEnableVideoXt(0, 1);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIEnableVideoPlaneXt(0, 1);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStartVideoXt(0);
    printf("%d %s>>playback video started - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStartAudioXt(0);
    printf("%d %s>>playback audio started - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStartPlayXt(tag_p);
    printf("%d %s>>playback started - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStopPlayXt(tag_p);
    printf("%d %s>>playback stopped - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDICloseFileXt(tag_p);
    printf("%d %s>>playback file closed - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStopVideoXt(0, 0);
    printf("%d %s>>playback video stopped - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStopAudioXt(0);
    printf("%d %s>>playback audio stopped - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIDisablePcrRecoveryXt(DEMUX_DEV_2);
    printf("%d %s>>HDIDisablePcrRecoveryXt - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIDisableDecoderXt(0);
    printf("%d %s>>HDIDisableDecoderXt - status %d\n", __LINE__, __FUNCTION__, status);

/* aychella/21Nov2018 - For testing */
#if 0
    status = HDIEnableVideoXt(0, 0);
    printf("%d %s>>HDIEnableVideoXt - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIEnableVideoPlaneXt(0, 0);
    printf("%d %s>>HDIEnableVideoPlaneXt - status %d\n", __LINE__, __FUNCTION__, status);
#endif /* #if 0 */

    status = HDISHIM_DemuxUnrouteXt(DEMUX_DEV_2, tag_p);
    printf("%d %s>>playback demux unrouted - status %d\n", __LINE__, __FUNCTION__, status);
#endif /* #if 0 */

#if 0
    printf("%d %s>>~~~~~~~~~~playback starts 2~~~~~~~~~~\n", __LINE__, __FUNCTION__);

    params.open_params.pfromHdd_params.disk_path = FILE_NAME_2;
    status = HDISHIM_OpenPlayXt(XCONN_NO_3, &params, &tag_p);
    printf("%d %s>>playback file opened - status %d, tag_p %d\n", __LINE__, __FUNCTION__, status, tag_p);

    status = HDISHIM_DemuxRouteXt(DEMUX_DEV_2, tag_p, PDT_FILE, 0, CDT_DECODER, 0);
    printf("%d %s>>playback demux routed - status %d\n", __LINE__, __FUNCTION__, status);

/* aychella/29Nov2018 - For testing */
#if 0
    pid_list[0].type    = 0x0F;
    pid_list[0].es_pid  = 1351;
    pid_list[1].type    = 0x04;
    pid_list[1].es_pid  = 1352;
    pid_list[2].type    = 0xFF;
    pid_list[2].es_pid  = 1351;
#else
    pid_list[0].type    = 0x02;
    pid_list[0].es_pid  = 0x241;
    pid_list[1].type    = 0x04;
    pid_list[1].es_pid  = 0x242;
    pid_list[2].type    = 0xFF;
    pid_list[2].es_pid  = 0x241;
#endif /* #if 0 */

    status = HDISHIM_SetConsumerPidsXt(DEMUX_DEV_2, tag_p, 3, &pid_list);
    printf("%d %s>>playback setconsumer pids - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIEnablePcrRecoveryXt(DEMUX_DEV_2);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);
    //sleep(5);

    status = HDIEnableDecoderXt(tag_p, 0);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);
    //sleep(5);
    status = HDIEnableVideoXt(0, 1);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIEnableVideoPlaneXt(0, 1);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStartVideoXt(0);
    printf("%d %s>>playback video started - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStartAudioXt(0);
    printf("%d %s>>playback audio started - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISetPlayPositionXt(tag_p, 0, 2 * 60 * 1000);
    //sleep(2);
    status = HDIStartPlayXt(tag_p);
    printf("%d %s>>playback started - status %d\n", __LINE__, __FUNCTION__, status);
#endif /* #if 1 */

    return status;
}
#endif

#include "shim_ip.h"

#define FILE_NAME_1     "00"
#define FILE_NAME_2     "01"

#define RECORD_DURATION 120

void test_record(void)
{
    SUB_TABLE_PARAMS    sub_table_filter_params;
    ACQUISITION_PARAMS  acquisition_filter_params;
    USHORT              event_qualifier;
    TAG                 request_tag;
    TAG                 acquisition_tag;
    int                 status          = NOT_OK;
    RATE_PARAMS         rate_p          = {0, 3000000, FEC_1_2};
    MODULATION_PARAMS   modulation_p    = {1232000, 0};
    MODULATION_PARAMS_EX modulationEx_p = {0};
    unsigned int        tag_p;
    SHIM_OPEN_PARAMS    params          = {0};
    ESDESC              pid_list[10]    = {0};

    return;

    //10982 - 9750 = 1232 * 1000
    //10790 - 9750 = 1040
    //11960 - 9750 = 2210
    //XCONN_NO_1, TUNER_DEV_1, DEMUX_DEV_1
    status = HDIActivateRfFrontEndXt(XCONN_NO_1, SATELLITE, TUNER_DEV_1);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    modulationEx_p.frequency    = modulation_p.frequency;
    modulationEx_p.modulation   = modulation_p.modulation;
    modulationEx_p.mod_sys      = SAT_DVB_S;
    modulationEx_p.rolloff      = ROLLOFF_0_35;
    status = HDIRequestSatLockXtEx(TUNER_DEV_1, &modulationEx_p, &rate_p);
    printf("%d %s>>satlock requested - status %d\n", __LINE__, __FUNCTION__, status);
    sleep(2);

#if 1
    printf("%d %s>>~~~~~~~~~~recording starts 1~~~~~~~~~~\n", __LINE__, __FUNCTION__);

    status = HDISHIM_DemuxRouteXt(DEMUX_DEV_1, XCONN_NO_1, PDT_SATFRONTEND, TUNER_DEV_1, CDT_FILE, 0);
    printf("%d %s>>recording demux routed - status %d\n", __LINE__, __FUNCTION__, status);

    params.open_params.rec_params.open_mode = 0;
    params.open_params.rec_params.disk_path = FILE_NAME_1;
    status = HDISHIM_OpenRecordXt(XCONN_NO_1, &params, &tag_p);
    printf("%d %s>>recording file opened - status %d, tag_p %d\n", __LINE__, __FUNCTION__, status, tag_p);

    pid_list[0].type    = 0x02;
    pid_list[0].es_pid  = 0x241;
    pid_list[1].type    = 0x04;
    pid_list[1].es_pid  = 0x242;
    pid_list[2].type    = 0x04;
    pid_list[2].es_pid  = 0x243;

    status = HDISHIM_SetConsumerPidsXt(DEMUX_DEV_1, XCONN_NO_1, 3, &pid_list);
    printf("%d %s>>recording set consumer pids - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStartRecordXt(tag_p);
    printf("%d %s>>recording started - status %d\n", __LINE__, __FUNCTION__, status);

    sleep(RECORD_DURATION);

    status = HDIStopRecordXt(tag_p);
    printf("%d %s>>recording stopped - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDICloseFileXt(tag_p);
    printf("%d %s>>recording file closed - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISHIM_DemuxUnrouteXt(DEMUX_DEV_1, tag_p);
    printf("%d %s>>recording demux unroute - status %d\n", __LINE__, __FUNCTION__, status);
#endif

#if 0
    printf("%d %s>>~~~~~~~~~~recording starts 2~~~~~~~~~~\n", __LINE__, __FUNCTION__);

    status = HDISHIM_DemuxRouteXt(DEMUX_DEV_1, XCONN_NO_1, PDT_SATFRONTEND, TUNER_DEV_1, CDT_FILE, 0);
    printf("%d %s>>recording demux routed - status %d\n", __LINE__, __FUNCTION__, status);

    params.open_params.rec_params.open_mode = 0;
    params.open_params.rec_params.disk_path = FILE_NAME_2;
    status = HDISHIM_OpenRecordXt(XCONN_NO_1, &params, &tag_p);
    printf("%d %s>>recording file opened - status %d, tag_p %d\n", __LINE__, __FUNCTION__, status, tag_p);

    pid_list[0].type    = 0x02;
    pid_list[0].es_pid  = 0x241;
    pid_list[1].type    = 0x04;
    pid_list[1].es_pid  = 0x242;
    pid_list[2].type    = 0x04;
    pid_list[2].es_pid  = 0x243;

    status = HDISHIM_SetConsumerPidsXt(DEMUX_DEV_1, XCONN_NO_1, 3, &pid_list);
    printf("%d %s>>recording set consumer pids - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStartRecordXt(tag_p);
    printf("%d %s>>recording started - status %d\n", __LINE__, __FUNCTION__, status);

    sleep(RECORD_DURATION);

    status = HDIStopRecordXt(tag_p);
    printf("%d %s>>recording stopped - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDICloseFileXt(tag_p);
    printf("%d %s>>recording file closed - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDISHIM_DemuxUnrouteXt(DEMUX_DEV_1, tag_p);
    printf("%d %s>>recording demux unroute - status %d\n", __LINE__, __FUNCTION__, status);
#endif /* #if 0 */

/* aychella/29Nov2018 - For testing */
#if 0
    printf("%d %s>>~~~~~~~~~~playback starts 1~~~~~~~~~~\n", __LINE__, __FUNCTION__);

    params.open_params.pfromHdd_params.disk_path = FILE_NAME_1;
    status = HDISHIM_OpenPlayXt(XCONN_NO_2, &params, &tag_p);
    printf("%d %s>>playback file opened - status %d, tag_p %d\n", __LINE__, __FUNCTION__, status, tag_p);

    status = HDISHIM_DemuxRouteXt(DEMUX_DEV_2, tag_p, PDT_FILE, 0, CDT_DECODER, 0);
    printf("%d %s>>playback demux routed - status %d\n", __LINE__, __FUNCTION__, status);

    pid_list[0].type    = 0x02;
    pid_list[0].es_pid  = 0x241;
    pid_list[1].type    = 0x04;
    pid_list[1].es_pid  = 0x242;
    pid_list[2].type    = 0xFF;
    pid_list[2].es_pid  = 0x241;

    status = HDISHIM_SetConsumerPidsXt(DEMUX_DEV_2, tag_p, 3, &pid_list);
    printf("%d %s>>playback setconsumer pids - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIEnablePcrRecoveryXt(DEMUX_DEV_2);
    status = HDIEnableDecoderXt(tag_p, 0);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIEnableVideoXt(0, 1);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIEnableVideoPlaneXt(0, 1);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStartVideoXt(0);
    printf("%d %s>>playback video started - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStartAudioXt(0);
    printf("%d %s>>playback audio started - status %d\n", __LINE__, __FUNCTION__, status);

    //usleep(timeout_millis*1000); /*msec to usec*/
    status = HDIStartPlayXt(tag_p);
    printf("%d %s>>playback started - status %d\n", __LINE__, __FUNCTION__, status);
    //sleep(RECORD_DURATION-1);
    usleep((RECORD_DURATION * 1000 * 1000) - (200 * 1000));

    status = HDIStopPlayXt(tag_p);
    printf("%d %s>>playback stopped - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDICloseFileXt(tag_p);
    printf("%d %s>>playback file closed - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStopVideoXt(0, 0);
    printf("%d %s>>playback video stopped - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIStopAudioXt(0);
    printf("%d %s>>playback audio stopped - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIDisablePcrRecoveryXt(DEMUX_DEV_2);
    printf("%d %s>>HDIDisablePcrRecoveryXt - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIDisableDecoderXt(0);
    printf("%d %s>>HDIDisableDecoderXt - status %d\n", __LINE__, __FUNCTION__, status);

/* aychella/21Nov2018 - For testing */
#if 0
    status = HDIEnableVideoXt(0, 0);
    printf("%d %s>>HDIEnableVideoXt - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIEnableVideoPlaneXt(0, 0);
    printf("%d %s>>HDIEnableVideoPlaneXt - status %d\n", __LINE__, __FUNCTION__, status);
#endif /* #if 0 */

    status = HDISHIM_DemuxUnrouteXt(DEMUX_DEV_2, tag_p);
    printf("%d %s>>playback demux unrouted - status %d\n", __LINE__, __FUNCTION__, status);
#endif /* #if 0 */

#if 0
    printf("%d %s>>~~~~~~~~~~playback starts 2~~~~~~~~~~\n", __LINE__, __FUNCTION__);

    params.open_params.pfromHdd_params.disk_path = FILE_NAME_2;
    status = HDISHIM_OpenPlayXt(XCONN_NO_3, &params, &tag_p);
    printf("%d %s>>playback file opened - status %d, tag_p %d\n", __LINE__, __FUNCTION__, status, tag_p);

    status = HDISHIM_DemuxRouteXt(DEMUX_DEV_2, tag_p, PDT_FILE, 0, CDT_DECODER, 0);
    printf("%d %s>>playback demux routed - status %d\n", __LINE__, __FUNCTION__, status);

    pid_list[0].type    = 0x02;
    pid_list[0].es_pid  = 0x241;
    pid_list[1].type    = 0x04;
    pid_list[1].es_pid  = 0x242;
    pid_list[2].type    = 0xFF;
    pid_list[2].es_pid  = 0x241;

    status = HDISHIM_SetConsumerPidsXt(DEMUX_DEV_2, tag_p, 3, &pid_list);
    printf("%d %s>>playback setconsumer pids - status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIEnablePcrRecoveryXt(DEMUX_DEV_2);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);
    //sleep(2);

    status = HDIEnableDecoderXt(tag_p, 0);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);
    //sleep(2);

    status = HDIEnableVideoXt(0, 1);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);

    status = HDIEnableVideoPlaneXt(0, 1);
    printf("%d %s>>status %d\n", __LINE__, __FUNCTION__, status);
    //sleep(2);

    status = HDIStartVideoXt(0);
    printf("%d %s>>playback video started - status %d\n", __LINE__, __FUNCTION__, status);
    //sleep(2);

    status = HDIStartAudioXt(0);
    printf("%d %s>>playback audio started - status %d\n", __LINE__, __FUNCTION__, status);
    //sleep(2);

    //status = HDISetPlayPositionXt(tag_p, 0, 2 * 60 * 1000);
    //sleep(2);

    status = HDIStartPlayXt(tag_p);
    printf("%d %s>>playback started - status %d\n", __LINE__, __FUNCTION__, status);
    sleep(40);
#endif /* #if 1 */

    return status;
}




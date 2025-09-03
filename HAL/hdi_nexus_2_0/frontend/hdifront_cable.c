/***************************************************************************
*     Copyright (c) 2004-2009, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: hdifront_cable.c $
* $brcm_Revision: 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2 $
* $brcm_Date: 4/29/09 3:56p $
*
* Module Description: HDI 4.0 RF Front End for Cable
*
* Created: 04/19/2004 by LinCheng Wang
*
* Revision History:
*
* $brcm_Log: /HDI/Hdi_4/frontend/hdifront_cable.c $
*
* 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   4/29/09 3:56p cnovak
* CSP226228: Move towards a standard naming convention for our functions.
*
* 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   8/27/08 6:31p cnovak
* CSP179515: Change names in hopes of some consistency.
*
* cnovak_97454_NDS_HDI4/2   9/20/07 12:48p cnovak
* CSP114980: HDI 4 implementation
*
* cnovak_97454_NDS_HDI4/1   9/17/07 5:59p cnovak
* CSP114793:
*
***************************************************************************/

#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdievent.h"

#include "ucos.h"
#include "hditype.h"
#include "hdifront.h"

#include "bstd.h"
#include "bkni.h"

#include "nexus_base.h"
#include "nexus_frontend.h"

#include "ntimer.h"
#include "bcmtaskpriority.h"
//#include "hdifront_sat.h"
#include "diagout.h"
#include "tuner.h"

#ifdef _DEBUG
#define DBG_MSG_FRONTEND_CABLE(X)       NEXUS_SHIM_MSG(X)
#define DBG_WRN_FRONTEND_CABLE(X)         NEXUS_SHIM_WRN(X)
#define DBG_ERR_FRONTEND_CABLE(X)         NEXUS_SHIM_ERR(X)
#else

#define DBG_MSG_FRONTEND_CABLE(X)       NEXUS_SHIM_MSG(X)
#define DBG_WRN_FRONTEND_CABLE(X)         NEXUS_SHIM_WRN(X)
#define DBG_ERR_FRONTEND_CABLE(X)         NEXUS_SHIM_ERR(X)

/* aychella/04May2018 - For testing */
#if 0
#define DBG_MSG_FRONTEND_CABLE(X)
#define DBG_WRN_FRONTEND_CABLE(X)
#define DBG_ERR_FRONTEND_CABLE(X)
#endif /* #if 0 */
#endif //_DEBUG

/****************************************************************************
    Enums
****************************************************************************/
typedef enum
{
    BCMFRONT_P_TunerMsg_eRequestTune,
    BCMFRONT_P_TunerMsg_eLockInterrupt,
    BCMFRONT_P_TunerMsg_eUnlockInterrupt,
    BCMFRONT_P_TunerMsg_eDebounceTimeout,
    BCMFRONT_P_TunerMsg_eLockTimeout,
    BCMFRONT_P_TunerMsg_ePeriodicStatus,
    BCMFRONT_P_TunerMsg_eMonitorBer,
    BCMFRONT_P_TunerMsg_eUnlockPeriodic,
} BCMFRONT_P_TunerMsg;

typedef enum
{
    BCMFRONT_P_TunerState_eUnlocked,
    BCMFRONT_P_TunerState_eLocking,
    BCMFRONT_P_TunerState_eInitialLock,
    BCMFRONT_P_TunerState_eStableLock,
    BCMFRONT_P_TunerState_eLosingLock,
} BCMFRONT_P_TunerState;

#define HDI_LOWER_FREQUENCY        900000
#define HDI_UPPER_FREQUENCY        2200000
#define HDI_LOWER_SYMBOLERATES    100000
#define HDI_UPPER_SYMBOLERATES    5000000
#define    HDI_MAX_NUM_RATE_PARAMS     4 /*Spec says that this number is less than 5.*/
#define HDI_SYM_RATE_UNITS          10
#define HDI_FREQUENCY_UNITS         1000

#define BCMFRONT_LOCK_TIMEOUT       2000 /* 2s frontend lock timer */
#define BCMFRONT_DEBOUNCE_TIMEOUT   100 /* 100ms debounce timer */
#define BCMFRONT_STATUS_FREQ        2000

#define BCMFRONT_BER_BIT_WINDOW     2    /* To accumulate 2 Window, we need 1 second*/
#define BCMFRONT_WINDOWCOUNT_BER     10000000 /*For LDPC, this is error count*/

/* BER_BIT_WINDOW/2 means the time to collect ber_window count*/
#define BCMFRONT_MONITOR_BER        (BCMFRONT_BER_BIT_WINDOW / 2)* 1000

/****************************************************************************
    Component Context
****************************************************************************/

typedef struct
{
    NEXUS_FrontendHandle        frontend;
    NEXUS_InputBand                InputBand;
/* aychella/03May2018 - For testing */
#if 0
    BSPCFG_FrontendSatConfig    *pFrontendSatConfig;
#endif /* #if 0 */
    RATE_PARAMS                 rateParams;
    MODULATION_PARAMS_EX        modParams;
    DVB_CABLE_PARAMS            stDvbCableParams;
    LONG                        usageCount;
    XCONNECTION                 xconn[MAX_XCONNECTIONS];
    CABLE_LOCK_STATUS           eQamLockStatus;
    CABLE_LOCK_STATUS           eQamLockStatusLast;

    /*To Ger biterros per count_window*/
    bool                        validBiterrors;
    uint32_t                    preAccumulatedBiterros;
    uint32_t                    bitErros;
    uint32_t                    count_window;

    /* We're no longer using an OS message Q to send messages to our state
     machine. Make sure we protect it against re-entry
    */
    BKNI_MutexHandle            hStateMachineMutex;
    BCMFRONT_P_TunerState        eTunerState;
    NTIMER_TimerHandle             hTimerLock;
    NTIMER_TimerHandle             hTimerDebounce;
    NTIMER_TimerHandle             hTimerStatus;
    NTIMER_TimerHandle             hTimerMonitorBer;

    /* Event payload to NDS */
    HDI_PL_CABLE_FRONT_END_LOCKED_XT        PlDigitalLocked;
    HDI_PL_CABLE_FRONT_END_NOT_LOCKED_XT    PlDigitalNotLocked;

} BCMFRONT_CABLE_Tuner;

typedef struct
{
    ULONG                   ulNumCableTuners;
    BCMFRONT_CABLE_Tuner    astTuners[BSPCFG_NUM_CABLETUNERS];  /* Additional rate parameters to be used by all tuners */
    LONG                     iNumRateParams;
    RATE_PARAMS              astRateParams[HDI_MAX_NUM_RATE_PARAMS];
    Mutex_t                 hFrontendMutex;    /* General purpose frontend mutex */

} BCMFRONT_CABLE_Context;

static void BCMFRONT_P_TuneStateMachine(BCMFRONT_CABLE_Tuner *pTuner, BCMFRONT_P_TunerMsg msg);

static BCMFRONT_CABLE_Context gCableFeCntxt;

/****************************************************************************
    Initialize the cable frontend
****************************************************************************/
HDI_STATUS FRONT_Cable_Init(int *num_cable_frontends)
{
    int                         i;
    int                         numFrontends;
    BERR_Code                   rc;
    NEXUS_FrontendCapabilities  frontendCapabilities;
/* aychella/04May2018 - For testing */
#if 0
    const FrontendConfig        *pFrontendConfig;
#endif /* #if 0 */

    DBG_MSG_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, ""));

    *num_cable_frontends = 0;

    memset(&gCableFeCntxt, 0, sizeof(gCableFeCntxt));

/* aychella/03May2018 - For testing */
#if 0
    if(OK != (rc = GetFrontendConfig(&pFrontendConfig)))
    {
        DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",  rc));
        return rc;
    }
#endif /* #if 0 */

    /* General purpose frontend mutex */
    if(OK != (rc = Mutex_Init(&gCableFeCntxt.hFrontendMutex, NULL)))
    {
        DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",  rc));
        return rc;
    }

    /* Loop through the NEXUS frontends and find the satellite FEs */
    numFrontends = 0;
    for (i = 0; i < NEXUS_CONFIG_NUM_TUNER_DEVICES; i++)
    {
        NEXUS_FrontendHandle    frontend = NULL;
        NEXUS_FrontendAcquireSettings settings = {0};

        NEXUS_Frontend_GetDefaultAcquireSettings(&settings);

        DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "i %d, mode %d, qam %d, vsb %d, ofdm %d, sat %d, oob %d, ifd %d\n",
                                                            i,
                                                            settings.mode,
                                                            settings.capabilities.qam,
                                                            settings.capabilities.vsb,
                                                            settings.capabilities.ofdm,
                                                            settings.capabilities.satellite,
                                                            settings.capabilities.outOfBand,
                                                            settings.capabilities.ifd));

        settings.mode               = NEXUS_FrontendAcquireMode_eByCapabilities;
        settings.mode               = NEXUS_FrontendAcquireMode_eByIndex;
        settings.index                = NEXUS_ANY_ID;
        settings.capabilities.qam   = true;

        if(NULL != (frontend = NEXUS_Frontend_Acquire(&settings)))
        {
            memset(&frontendCapabilities, 0, sizeof(frontendCapabilities));
            NEXUS_Frontend_GetCapabilities(frontend, &frontendCapabilities);

            printf("%d %s>>i %d, analog %d, ifd %d, ifdac %d, qam %d, docsis %s, vsb %d, sat %d, out %d, upstr %d, ofdm %d, scan %d\n",
                                                                    __LINE__,
                                                                    __FILE__,
                                                                    i,
                                                                    frontendCapabilities.analog,
                                                                    frontendCapabilities.ifd,
                                                                    frontendCapabilities.ifdac,
                                                                    frontendCapabilities.qam,
                                                                    frontendCapabilities.docsis,
                                                                    frontendCapabilities.vsb,
                                                                    frontendCapabilities.satellite,
                                                                    frontendCapabilities.outOfBand,
                                                                    frontendCapabilities.upstream,
                                                                    frontendCapabilities.ofdm,
                                                                    frontendCapabilities.scan);

        if(1 || frontendCapabilities.qam || frontendCapabilities.ifdac)
        {
            BCMFRONT_CABLE_Tuner * pTuner = &(gCableFeCntxt.astTuners[numFrontends]);

            /* Found a qam tuner. Initialize our tuner context */
            pTuner->frontend    = frontend;
            pTuner->InputBand   = i;

/* aychella/03May2018 - For testing */
#if 0
            pTuner->pFrontendSatConfig = &pFrontendConfig->sat[numFrontends];
#endif /* #if 0 */
                if(OK != (rc = Mutex_Init(&pTuner->hStateMachineMutex, NULL)))
            {
                DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d",  rc));
                return rc;
            }

            /* Bump the count and range check */
            numFrontends++;
            if (numFrontends >= BSPCFG_NUM_CABLETUNERS)
            {
                break;
            }
        }
    }
        else
        {
            DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "i %d, frontend 0x%X", i, frontend));
        }
    }

    if(numFrontends < BSPCFG_NUM_CABLETUNERS)
    {
        DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL,
                    "Platform has %d frontends. Only %d supported, frontendCapabilities.qam %d, frontendCapabilities.ifdac %d",
                    BSPCFG_NUM_CABLETUNERS,
                    numFrontends,
                    frontendCapabilities.qam,
                    frontendCapabilities.ifdac));
    }

    gCableFeCntxt.ulNumCableTuners = numFrontends;
    *num_cable_frontends = numFrontends;
    DBG_MSG_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%d tuners", gCableFeCntxt.ulNumCableTuners)) ;
    return OK;
}

HDI_STATUS BCMFRONT_Qam_FrontEndReport(void)
{
    int                     i;
    BCMFRONT_CABLE_Tuner    *pTuner;
    FRONTEND_CAPABILITIES    stcapabilties_ex    = {0};
    RF_FE_CAPS               stpTunerCaps        = {0};

    /* Report to the NDS Core */
    for(i = 0; i < gCableFeCntxt.ulNumCableTuners; i++)
    {
         pTuner = &(gCableFeCntxt.astTuners[i]);

        /* Set the tuning range to the NDS Core */
        CORESetRfRangeXt(CABLE, i, HDI_LOWER_FREQUENCY, HDI_UPPER_FREQUENCY);
    }

    stpTunerCaps.fe_type        = FRONTEND_CABLE;
    stpTunerCaps.min_frequency    = HDI_LOWER_FREQUENCY;
    stpTunerCaps.max_frequency  = HDI_UPPER_FREQUENCY;

    stpTunerCaps.u.cableCaps.mode            = CABLE_ANNEX_B;
    stpTunerCaps.u.cableCaps.extension_info  = NULL;

    stcapabilties_ex.fe_types    = FRONTEND_CABLE;
    stcapabilties_ex.device_no     = 0;
    stcapabilties_ex.numOfCaps    = 1;
    stcapabilties_ex.pTunerCaps    = &stpTunerCaps;

    CORESetRfFrontendCapabilities(1, &stcapabilties_ex);
    return OK;
}

HDI_STATUS BCMFRONT_Cable_FrontEndReport(void)
{
    return OK;
}

BOOLEAN BCMFRONT_Cable_IsDeviceValid(DEVICE_NO device_no)
{
    return FALSE;
}

HDI_STATUS BCMFRONT_Cable_GetRfSignalStrengthXt(DEVICE_NO device_no, UBYTE *signal_strength_p)
{
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS BCMFRONT_Cable_GetSignalBERXt(DEVICE_NO device_no, ULONG *error_count_p, ULONG *count_window_p)
{
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS BCMFRONT_Cable_ActivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no)
{
    HDI_STATUS              hdiStatus = OK;
    BCMFRONT_CABLE_Tuner    *pTuner;

    DBG_MSG_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xconn=0x%lx, device_no=%ld", xconnection, device_no));

    if(device_no >= gCableFeCntxt.ulNumCableTuners)
    {
        DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device_no %ld", device_no));
        return PARAMETER_ERROR;
    }
    pTuner = &gCableFeCntxt.astTuners[device_no];

    Mutex_Lock(gCableFeCntxt.hFrontendMutex);

/* aychella/07May2018 - For testing */
#if 0
    if(pTuner->usageCount >= pTuner->pFrontendSatConfig->uMaxXconnections)
     {
        DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Frontend device %ld in use max %d times"
                                                            ,   device_no
                                                            ,   pTuner->pFrontendSatConfig->uMaxXconnections ));
        hdiStatus = MAX_XCONNECTIONS_ASSIGNED;
        goto errComplete;
    }
#endif /* #if 0 */

    pTuner->xconn[pTuner->usageCount] = xconnection;
    pTuner->usageCount++;

errComplete:
    Mutex_Unlock(gCableFeCntxt.hFrontendMutex);

    return hdiStatus;
}


HDI_STATUS BCMFRONT_Cable_DeactivateRfFrontEndXt(XCONNECTION xconnection, DEVICE_NO device_no)
{
    return HARDWARE_RESTRICTION;
}

HDI_STATUS BCMFRONT_Cable_SelectLnbPolarisationControlXt(DEVICE_NO device_no, POLARISATION_MODES mode)
{
    return HARDWARE_RESTRICTION;
}

HDI_STATUS BCMFRONT_Cable_SetLnbPolarisationXt(DEVICE_NO device_no, POLARISATION signal_polarisation)
{
    return HARDWARE_RESTRICTION;
}

HDI_STATUS BCMFRONT_Cable_ActivateLnb22KHzToneXt(DEVICE_NO device_no, BOOLEAN state)
{
    return HARDWARE_RESTRICTION;
}

HDI_STATUS HDIRequestAnalogueLock(USHORT channel_number)
{
    return FEATURE_NOT_SUPPORTED;
}

static void BCMFRONT_P_PostLockStatus(BCMFRONT_CABLE_Tuner * pTuner, BOOLEAN bIsLocked)
{
    int i;
    HDI_PL_CABLE_FRONT_END_LOCKED_XT        *pPlLocked;
    HDI_PL_CABLE_FRONT_END_NOT_LOCKED_XT    *pPlNotLocked;

    //BDBG_ASSERT(pTuner);

    pPlLocked         = &(pTuner->PlDigitalLocked);
    pPlNotLocked    = &(pTuner->PlDigitalNotLocked);

    DBG_MSG_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "bIsLocked %d, usageCount %d\n", bIsLocked, pTuner->usageCount));

    for (i=0; i<pTuner->usageCount; i++)
    {
        if (bIsLocked)
        {
            pPlLocked->xconnection  = pTuner->xconn[i];
            pPlLocked->cable_params = pTuner->stDvbCableParams;

            OSQPostToCore(HDI_EV_CABLE_FRONT_END_LOCKED_XT, pPlLocked, sizeof(HDI_PL_CABLE_FRONT_END_LOCKED_XT));
        }
        else
        {
            pPlNotLocked->xconnection = pTuner->xconn[i];

            OSQPostToCore(HDI_EV_CABLE_FRONT_END_NOT_LOCKED_XT, pPlNotLocked, sizeof(HDI_PL_CABLE_FRONT_END_NOT_LOCKED_XT));
        }
    }
}

static void BCMFRONT_P_TuneTimer_Callback(void *context, int param)
{
    BCMFRONT_CABLE_Tuner * pTuner = (BCMFRONT_CABLE_Tuner *)context;

    //DBG_MSG_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Entry pTuner 0x%X, TunerMsg %d", pTuner, param));
    if (pTuner == NULL)
    {
        DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received context is NULL"));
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
            //pTuner->hTimerDiseqcPeriodic = NULL;
        break;
    }
    /* Send the tuner and the message to the state machine */
    Mutex_Lock(pTuner->hStateMachineMutex);
    BCMFRONT_P_TuneStateMachine(pTuner, param);
    Mutex_Unlock(pTuner->hStateMachineMutex);
}

static void BCMFRONT_P_GotoState(BCMFRONT_CABLE_Tuner * pTuner, BCMFRONT_P_TunerState eNewTunerState)
{
    //BDBG_ASSERT(pTuner);

    switch (eNewTunerState)
    {
        case BCMFRONT_P_TunerState_eUnlocked:
        {
            DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TUNER_UNLOCKED, eQamLockStatusLast %d", pTuner->eQamLockStatusLast));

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
            if (pTuner->eQamLockStatusLast != SAT_FRONT_END_NOT_LOCKED)
            {
                pTuner->eQamLockStatusLast = SAT_FRONT_END_NOT_LOCKED;
                BCMFRONT_P_PostLockStatus(pTuner, FALSE);
            }

            /*Stop Ber Timer*/
            if(pTuner->hTimerMonitorBer)
            {
                NTIMER_CancelTimer(pTuner->hTimerMonitorBer);
                pTuner->hTimerMonitorBer = NULL;
            }

            /* Set state to unlocked */
            pTuner->eQamLockStatus = SAT_FRONT_END_NOT_LOCKED;
            pTuner->validBiterrors =FALSE;
            pTuner->bitErros = pTuner->count_window;
        }
        break;

        case BCMFRONT_P_TunerState_eLocking:
        {
            DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TUNER_LOCKING, eQamLockStatusLast %d", pTuner->eQamLockStatusLast));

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
            pTuner->eQamLockStatus  = SAT_FRONT_END_NOT_LOCKED;
            pTuner->validBiterrors  = FALSE;
            pTuner->bitErros        = pTuner->count_window;

            /* Set last reported status to invalid value so we will always
             * report locked or unlocked after new tune
            */
            pTuner->eQamLockStatusLast = -1;
        }
        break;

        case BCMFRONT_P_TunerState_eInitialLock:
        {
            DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TUNER_INITIAL_LOCK, eQamLockStatusLast %d", pTuner->eQamLockStatusLast));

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

            DBG_MSG_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pTuner 0x%X pTuner->hTimerDebounce 0x%X", pTuner, pTuner->hTimerDebounce));

            /* Set state to locked */
            pTuner->eQamLockStatus = SAT_FRONT_END_LOCKED;
        }
        break;

        case BCMFRONT_P_TunerState_eStableLock:
        {
            DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TUNER_STABLE_LOCK, eQamLockStatusLast %d", pTuner->eQamLockStatusLast));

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
/* aychella/04May2018 - For testing */
#if 0
            BCMFRONT_P_Calculate_ber(pTuner);
#endif /* #if 0 */
            pTuner->hTimerMonitorBer = NTIMER_ScheduleTimer(BCMFRONT_MONITOR_BER,
                                                            BCMFRONT_P_TuneTimer_Callback,
                                                            pTuner,
                                                            BCMFRONT_P_TunerMsg_eMonitorBer);

            /* Send locked event to Core */
            if(pTuner->eQamLockStatusLast != SAT_FRONT_END_LOCKED)
            {
                pTuner->eQamLockStatusLast = SAT_FRONT_END_LOCKED;
                BCMFRONT_P_PostLockStatus(pTuner, TRUE);
            }

            /* Set state to locked */
            pTuner->eQamLockStatus = SAT_FRONT_END_LOCKED;
        }
        break;

        case BCMFRONT_P_TunerState_eLosingLock:
        {
            DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TUNER_LOSING_LOCK, eQamLockStatusLast %d", pTuner->eQamLockStatusLast));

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
            pTuner->eQamLockStatus  = SAT_FRONT_END_NOT_LOCKED;
            pTuner->validBiterrors  = FALSE;
            pTuner->bitErros        = pTuner->count_window;
        }
        break;
    }    /* End of switch */
    /* Now set the new state */
    pTuner->eTunerState = eNewTunerState;
}

static void BCMFRONT_P_TuneStateMachine(BCMFRONT_CABLE_Tuner *pTuner, BCMFRONT_P_TunerMsg msg)
{
    //BDBG_ASSERT(pTuner);
    //DBG_MSG_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "eTunerState %d, TunerMsg %d", pTuner->eTunerState, msg));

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
            if(msg == BCMFRONT_P_TunerMsg_eMonitorBer)
            {
                /*calculate Bererror. No state transition required */
/* aychella/04May2018 - For testing */
#if 0
                BCMFRONT_P_Calculate_ber(pTuner);
#endif /* #if 0 */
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
/* aychella/04May2018 - For testing */
#if 0
            BCMFRONT_P_PrintStatus(pTuner);
#endif /* #if 0 */
        }
        break;

        default:
            break;
    }
}

static void FRONT_P_LockStatus_Callback(void *context, int param)
{
    BCMFRONT_CABLE_Tuner    *pTuner = (BCMFRONT_CABLE_Tuner *)context;
    NEXUS_FrontendQamStatus status;

    if ( pTuner == NULL )
    {
        DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "IS NULL"));
        return;
    }

    NEXUS_Frontend_GetQamStatus(pTuner->frontend, &status);
/* aychella/04May2018 - For testing */
#if 0
    DBG_MSG_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "LockStatus_Callback - \n\
                                                                            receiverLock %d \n\
                                                                            fecLock %u \n\
                                                                            opllLock %u \n\
                                                                            spectrumInverted %u \n\
                                                                            frequency %u \n\
                                                                            symbolRate %u\n",
                                                            ,    status.receiverLock
                                                            ,   status.fecLock
                                                            ,   status.opllLock
                                                            ,   status.spectrumInverted
                                                            ,    status.settings.frequency
                                                            ,    status.settings.symbolRate));
#endif /* #if 0 */

    /* Send the lock status to the tune state machine */
    Mutex_Lock(pTuner->hStateMachineMutex);
    BCMFRONT_P_TuneStateMachine(pTuner, status.receiverLock ? BCMFRONT_P_TunerMsg_eLockInterrupt : BCMFRONT_P_TunerMsg_eUnlockInterrupt);
    Mutex_Unlock(pTuner->hStateMachineMutex);
}


HDI_STATUS HDIRequestCableLockXt(DEVICE_NO device_no, DVB_CABLE_PARAMS *cable_p)
{
    NEXUS_Error                 rc;
    HDI_STATUS                  hdiStatus = OK;
    BCMFRONT_CABLE_Tuner        *pTuner;
    NEXUS_FrontendQamSettings   qamSettings;
    ULONG                       qam_mode = 0;
    ULONG                       uFecMask = 0;
    uint8_t                     uFecCapType = 0;

    unsigned int freq = 0, srate = 0;

    if(device_no >= gCableFeCntxt.ulNumCableTuners)
    {
        DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid device %ld", device_no));
        return (PARAMETER_ERROR);
    }

    pTuner = &(gCableFeCntxt.astTuners[device_no]);

    pTuner->stDvbCableParams = (DVB_CABLE_PARAMS)*cable_p;

    /* check connection */
    if(pTuner->usageCount == 0)
    {
        DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_XCONNECTION %d",  NO_XCONNECTION));
        /* not call active first */
        hdiStatus = (NO_XCONNECTION);
        goto errComplete;
    }

    /* Check if Cust.doc supports FEC*/
    switch(cable_p->code_rate)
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
            DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
            goto errComplete;
        break;
    }

    /* Check if Cust.doc supports modulation*/
    switch(cable_p->cable_qam_mode)
    {
        case CABLE_QAM16:
            qam_mode = NEXUS_FrontendQamMode_e16;
        break;

        case CABLE_QAM32:
            qam_mode = NEXUS_FrontendQamMode_e32;
        break;

        case CABLE_QAM64:
            qam_mode = NEXUS_FrontendQamMode_e64;
        break;

        case CABLE_QAM128:
            qam_mode = NEXUS_FrontendQamMode_e128;
        break;

        case CABLE_QAM256:
            qam_mode = NEXUS_FrontendQamMode_e256;
        break;

        default:
            DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
            hdiStatus = (PARAMETER_ERROR);
            goto errComplete;
        break;
    }

    NEXUS_Frontend_GetDefaultQamSettings(&qamSettings);

    NEXUS_Frontend_GetDefaultSatelliteSettings(&qamSettings);

    /* Convert NDS parameters to AST porting interface */
    qamSettings.frequency   = cable_p->frequency * HDI_FREQUENCY_UNITS;
    qamSettings.symbolRate  = cable_p->symbol_rate * HDI_SYM_RATE_UNITS;
    qamSettings.mode        = qam_mode;
    qamSettings.annex       = NEXUS_FrontendQamAnnex_eB;
/* aychella/03May2018 - For testing */
#if 1
    qamSettings.bandwidth   = NEXUS_FrontendQamBandwidth_e8Mhz;
#endif /* #if 1 */
    qamSettings.lockCallback.callback   = FRONT_P_LockStatus_Callback;
    qamSettings.lockCallback.context    = pTuner;
    qamSettings.lockCallback.param      = device_no;

    pTuner->eQamLockStatusLast          = SAT_FRONT_END_NOT_LOCKED;

    rc = NEXUS_Frontend_TuneQam(pTuner->frontend, &qamSettings);

    DBG_MSG_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "rc %d, device_no %d, frontend 0x%X, freq %lu, sr %lu, mode %d"
                                                        ,   rc
                                                        ,   device_no
                                                        ,   pTuner->frontend
                                                        ,   qamSettings.frequency
                                                        ,   qamSettings.symbolRate
                                                        ,   qamSettings.mode));
    rc = NEXUS_SUCCESS;

    if (rc != NEXUS_SUCCESS)
    {
        hdiStatus = NOT_OK;
        goto errComplete;
    }

    Mutex_Lock(pTuner->hStateMachineMutex);

    /* aychella/03May2018 - For testing */
    /*After receiving symbol_rate from core, we can calculate count_window for Ber*/
    if(0)//qamSettings.mode == NEXUS_FrontendSatelliteMode_eDvb && pTuner->pFrontendSatConfig->nim.bIsPreViterbiBerUsedForDvbs)
    {
        pTuner->count_window = pTuner->rateParams.symbol_rate * HDI_SYM_RATE_UNITS * BCMFRONT_BER_BIT_WINDOW;
    }
    else
    {
        pTuner->count_window =  BCMFRONT_WINDOWCOUNT_BER;
    }

    /* Should we set this to unlock -- what if we're currently locked? */
    pTuner->eQamLockStatus  = SAT_FRONT_END_NOT_LOCKED;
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
    BCMFRONT_P_TuneStateMachine(pTuner, BCMFRONT_P_TunerMsg_eRequestTune);

    Mutex_Unlock(pTuner->hStateMachineMutex);

    return OK;

errComplete:
    return hdiStatus;
}

HDI_STATUS HDIRequestCableStatusXt(DEVICE_NO device_no, CABLE_LOCK_STATUS *cable_status_p, DVB_CABLE_PARAMS *cable_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIGetCableCapabilityXt(DEVICE_NO device_no, CABLE_FRONT_END_CAPS **cable_capability_p)
{
    printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetCableBandPlanXt(DEVICE_NO device_no, CHANNEL_MODE channel_mode)
{
    printf("%d %s>>%s() - channel_mode %d\n", __LINE__, __FILE__, __FUNCTION__, channel_mode);
    return FEATURE_NOT_SUPPORTED;
}

void* GetQamFrontendHandleForAssociatedInputband(ULONG uInputBand)
{
    int                     loop    = 0;
    BCMFRONT_CABLE_Tuner    *pTuner    = NULL;

    for(loop = 0; loop < NEXUS_CONFIG_NUM_TUNER_DEVICES; loop++)
    {
        pTuner = &(gCableFeCntxt.astTuners[loop]);

        if(pTuner->InputBand == uInputBand)
        {
            return pTuner->frontend;
        }
    }
    DBG_ERR_FRONTEND_CABLE((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv Inp Band [%ld] Tuner Devices [%d]\n"
                                            ,    uInputBand
                                            ,    NEXUS_CONFIG_NUM_TUNER_DEVICES ));
    return NULL;
}

BOOLEAN BCMCableIsDeviceValid(DEVICE_NO device_no)
{
    if (device_no >= gCableFeCntxt.ulNumCableTuners)
    {
        return FALSE;
    }
    return TRUE;
}


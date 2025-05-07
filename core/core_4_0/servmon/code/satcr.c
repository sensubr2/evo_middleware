/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : SATCR CONTROL
*  File Name        : satcr.c
*  Author           :
*  Originated       : 26/03/2010
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "xt_t048.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"

#ifdef CDI
#include "hdishim_common.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apirtc.h"

/* Intermodule includes */
#include "ucos.h"
#include "coretask.h"
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "rtc.h"
#include "coredbg.h"

/* Intramodule includes */
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "stepscan.h"
#include "satcr.h"

/*******  SATCR MACROS  ***************/
#define MAX_NUMBER_USER_BANDS       (MAX_USERBAND - 1)

#define MAX_USER_BAND_FREQ          (2150000)
#define MIN_USER_BAND_FREQ          (950000)
#define MILLI_SECS_PER_OS_TICKS     (10)

#ifndef SATCR_TUNE_REQ_TIMER_DLY
#define SATCR_TUNE_REQ_TIMER_DLY    (120) /* Delay of 2400ms introduced as we are supposed to receive
                                             locked/unlocked notification from Driver within 2 seconds.
                                             For safer side, 400ms extra is added. */
#endif/* SATCR_TUNE_REQ_TIMER_DLY */

#define SATCR_POWER_OFF_TIMER_DLY   (25)  /* Dealy of 500ms introduced as we are expecting
                                             Locked event to be received within 500ms, if the
                                             previous stream is still playing. */
#define INVALID_DEVICE              (0xFFFFFFFF)
#define INTER_USER_BAND_DELAY       (180) /* Delay between UBs, introduced during collision */
#define SATCR_MAXIMUM_NO_OF_RETRY   (2)   /* Maximum number of retries allowed for step scan */

#ifndef CORE_SATCR_TD_MAX_VALUE
#define CORE_SATCR_TD_MAX_VALUE     (2)  /* in ticks */
#endif

#ifndef CORE_SATCR_TA_MAX_VALUE
#define CORE_SATCR_TA_MAX_VALUE     (10)  /* in ticks */
#endif

#ifndef NUM_SATCRS_CONNECTED
#define NUM_SATCRS_CONNECTED (1)
#endif

/**************************************/
OS_EVENT  *SATCR_EV_QUEUE;

BOOLEAN   satcr_step_scan_running      = FALSE;
ULONG   satcr_ub_set_config      = 0;
extern UBYTE diseqc10_switch_databyte [ XC_MAX_NUM_PRODUCERS ];

typedef struct
{
    ULONG                 user_band_frequency;  /* UB frequency set at installation time. UB is associated with tuner.
                                                   A UB can be associated only with one tuner at a time. */
    USHORT                user_band;            /* User Band(UB)associated with the tuner */
} USERBAND_INFO;

/* Structure defining the information required for SATCR LNB functionality */
typedef struct
{
    MODULATION_PARAMS_EX  modulation_parameters; /* Modulation parameters corresponding to a device*/
    SATCR_LNB_PARAMS      lnb_parameter;   /* LNB(Low Noise Block) parameters corresponding to a device*/
    RATE_PARAMS           rate_parameters; /* Rate parameters corresponding to a device*/
    USERBAND_INFO         ub_info[NUM_SATCRS_CONNECTED];
    XCONNECTION           xconnection;     /* xconnection related to a specific device number */
    XCONNECTION_HANDLE           xconn_handle;     /* xconnection handle related to a specific device number */
    ULONG                 frontend_caps;   /* Front end capability - DVBS / DVBS2*/
    ULONG                 timer_id_power_off;   /* timer id associated with satcr UB power off command */
    ULONG                 timer_id_lock;        /* timer id associated with satcr UB tune request */
    USHORT                lock_count;           /* Counter for number of retries done for tune request */
} SATCR_INFO;

static SATCR_INFO f_satcr_lnb_info[XC_MAX_NUM_PRODUCERS] =
{
    {
        {SAT_DVB_S},
        {0},
        {0},
        {{0,0}},
        XCONNECTION_INVALID,
        XC_FRONTEND_DVB_S,
        INVALID_TIMER_ID,
        INVALID_TIMER_ID,
        0
    },

    {
        {SAT_DVB_S},
        {0},
        {0},
        {{0,0}},
        XCONNECTION_INVALID,
        XC_FRONTEND_DVB_S,
        INVALID_TIMER_ID,
        INVALID_TIMER_ID,
        0
    },

    {
        {SAT_DVB_S},
        {0},
        {0},
        {{0,0}},
        XCONNECTION_INVALID,
        XC_FRONTEND_DVB_S,
        INVALID_TIMER_ID,
        INVALID_TIMER_ID,
        0
    },

    {
        {SAT_DVB_S},
        {0},
        {0},
        {{0,0}},
        XCONNECTION_INVALID,
        XC_FRONTEND_DVB_S,
        INVALID_TIMER_ID,
        INVALID_TIMER_ID,
        0
    }
};

/* SATCR related function prototypes */
STATUS ProcessSetSatCRUserBandInfo (void *payload);
STATUS ProcessSetDiSEqCSwitchMode (void);
HDI_STATUS ProcessCoreRequestSATCRThirdPartyTSLock(void* payload);
HDI_STATUS ProcessCoreRequestHomeTSLock(void *payload);
STATUS ProcessSATCRSignalNotLocked(void *payload);
STATUS RetrySATCRTuneRequest(DEVICE_NO device_no, BOOLEAN tune);
STATUS RetrySATCRPowerOffRequest(DEVICE_NO device_no);
STATUS GetDeviceNumberFromTimerId(ULONG timer_id, DEVICE_NO *device_no);
STATUS GetXconnHandleFromTimerId(ULONG timer_id, XCONNECTION xconn, XCONNECTION_HANDLE *xconn_handle);
SATCR_INFO *GetSatCRDeviceInfo(DEVICE_NO device_no);
STATUS RetrySATCRTuneRequestTimer(void *payload);
STATUS RetrySATCRPowerOffRequestTimer(void *payload);
STATUS ProcessFrontEndNotLockedEvent(void *payload);
STATUS ProcessFrontEndLockedEvent(void *payload);
STATUS ProcessRetryElapsedTuneRequestTimer(void *payload);
STATUS ProcessRetryElapsedPowerOffTimer(void *payload);
STATUS ProcessTimersOnXconnDestroyed(void *payload);
STATUS ProcessRetrySDTLockRequest(void *payload);
STATUS SendSATCRCommand(SATCR_INFO *satcr_info, BOOLEAN retry_flag, DEVICE_NO device_no);
STATUS SendSATCRPowerOffCommand(DEVICE_NO device_no, UBYTE user_band, BOOLEAN retry_flag);
STATUS CoreRequestSendLockForNewTS(void *payload);
STATUS CorePostSignalLockedToSVM(void *payload);
STATUS CorePostSignalNotLockedToSVM(XCONNECTION xconn, XCONNECTION_HANDLE xconn_handle);
BOOLEAN SATCR_IsStepScanSearching(void);
STATUS HandleNonDiSEqcSATCRswitch(SATCR_INFO *satcr_info, DEVICE_NO device_no, BOOLEAN retry_flag);
STATUS HandleNonDiSEqcSATCRswitchPowerOffCommand(DEVICE_NO device_no, UBYTE user_band, BOOLEAN retry_flag);

static ULONG ApplyCorrectionFactorToSatcrUBFreq(const SATCR_INFO *satcr_info);

extern DISEQC_SWITCH_MODE GetDiSEqCSwitchMode(void);

/***************************************************************************
 *  Function Name  : ProcessSetSatCRUserBandInfo
 *  Description    : Stores the SATCR info of selected LNB into a global so
 *                   that it can be used while sending SATCR DiSEqC command.
 *  Pre            : None
 *  Post           : None
 *  Parameters:    : payload.
 *  Returns:       : OK
 *                   PARAMETER_ERROR
 *                   NOT_OK
 ***************************************************************************/
STATUS ProcessSetSatCRUserBandInfo (void *payload)
{
    STATUS status = OK;
    BOOLEAN flag = FALSE;
    SATCR_PL_USER_BAND_INFO *user_band_info = {0};

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"ProcessSetSatCRUserBandInfo", "entered "));

    user_band_info = (SATCR_PL_USER_BAND_INFO *)payload;

    if(payload != NULL)
    {
        do
        {
            if( XCCheckTunerIDConnected(user_band_info->tuner_device_id ,PDT_SATFRONTEND) == NOT_OK)
            {
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSetSatCRUserBandInfo","Frontend device %d does not exist", (int)user_band_info->tuner_device_id));
                status = ILLEGAL_PARAMETER;
                break;
            }
            if( user_band_info->user_band > MAX_NUMBER_USER_BANDS )
            {
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSetSatCRUserBandInfo","PARAMETER_ERROR"));
                status = ILLEGAL_PARAMETER;
                break;
            }

            if((user_band_info->user_band_freq > MAX_USER_BAND_FREQ) || (user_band_info->user_band_freq < MIN_USER_BAND_FREQ))
            {
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSetSatCRUserBandInfo","frequency not in LIMIT"));
                status = ILLEGAL_PARAMETER;
                break;
            }

            if(user_band_info->satcr_no  > (NUM_SATCRS_CONNECTED - 1))
            {
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSetSatCRUserBandInfo","satcr number is not permitted"));
                status = ILLEGAL_PARAMETER;
                break;
            }

            f_satcr_lnb_info[user_band_info->tuner_device_id].ub_info[user_band_info->satcr_no].user_band = user_band_info->user_band;
            f_satcr_lnb_info[user_band_info->tuner_device_id].ub_info[user_band_info->satcr_no].user_band_frequency = user_band_info->user_band_freq;

            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSetSatCRUserBandInfo", "TUNE_DBG SATCR - user_band_info->tuner_device_id %d user_band_info->satcr_no %d user_band %d user_band_frequency %d",
                        user_band_info->tuner_device_id,
                        user_band_info->satcr_no,
                        f_satcr_lnb_info[user_band_info->tuner_device_id].ub_info[user_band_info->satcr_no].user_band,
                        f_satcr_lnb_info[user_band_info->tuner_device_id].ub_info[user_band_info->satcr_no].user_band_frequency));

        }
        while(flag);
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"ProcessSetSatCRUserBandInfo", "Exit ret stat %d",status));
    return (status);
}

/***************************************************************************
 Function Name  : ProcessCoreRequestSATCRThirdPartyTSLock
 Description    : Sends SATCR DiSEqC command for the third party services and
                  tunes to TS for the given modulation parameters
 Pre            : None
 Post           : None
 Parameters:    : payload
 Returns:       : OK or NOT_OK
 ***************************************************************************/
HDI_STATUS ProcessCoreRequestSATCRThirdPartyTSLock(void* payload)
{
    CORE_CONNECTION         *pccon = NULL;
    SATCR_PL_TUNE_REQUEST   *pl_tune_request = NULL;
    MODULATION_PARAMS       modulation = {0};
    SATCR_INFO              *ptr_satcr_lnb_info = NULL;
    HDI_STATUS              hdi_status = NOT_OK;
    STATUS                  status = NOT_OK;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"ProcessCoreRequestSATCRThirdPartyTSLock","Entered"));

    pl_tune_request = (SATCR_PL_TUNE_REQUEST *)payload;

    if(pl_tune_request != NULL)
    {
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCoreRequestSATCRThirdPartyTSLock", "TUNE_DBG SATCR - TUNING Tuner ID %d  Satellite Pos %d Pol %d Band %d",
                    pl_tune_request->device_no,
                    pl_tune_request->lnb_params.Satellite_position,
                    pl_tune_request->lnb_params.Polarization,
                    pl_tune_request->lnb_params.LNB_band));

        ptr_satcr_lnb_info = GetSatCRDeviceInfo(pl_tune_request->device_no);

        if(ptr_satcr_lnb_info != NULL)
        {
            /*Check if any of the timers are alive for the given tuner device. If yes, make them invalid */
            if(ptr_satcr_lnb_info->timer_id_power_off != INVALID_TIMER_ID)
            {
                (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_power_off);
                ptr_satcr_lnb_info->timer_id_power_off = INVALID_TIMER_ID;
            }

            if(ptr_satcr_lnb_info->timer_id_lock != INVALID_TIMER_ID)
            {
                (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_lock);
                ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
            }

            memcpy(&(ptr_satcr_lnb_info->rate_parameters), &pl_tune_request->rate, sizeof(pl_tune_request->rate));
            memcpy(&(ptr_satcr_lnb_info->modulation_parameters), &(pl_tune_request->modulation_ex), sizeof(pl_tune_request->modulation_ex));
            memcpy(&(ptr_satcr_lnb_info->lnb_parameter), &pl_tune_request->lnb_params, sizeof(pl_tune_request->lnb_params));
            ptr_satcr_lnb_info->frontend_caps = pl_tune_request->frontend_caps;
            ptr_satcr_lnb_info->xconnection   = pl_tune_request->xconn;

            /*If tune req is set as TRUE actual request to SHIM then prev and curr del desc are same. Hence generate the handle exactly before request sat lock*/
            if((TRUE == StepScan_IsSearching()) && (TRUE == StepScan_GetTuneReqStatus()))
            {
                XCGetLock();
                XCGetCoreConnection(ptr_satcr_lnb_info->xconnection, &pccon);
                /*Generate the new handle only if the handle is illegal in case of same entry point is tuned again during scan*/
                if((NULL != pccon) && (XCONNECTION_HANDLE_ILLEGAL == pccon->xconn_handle))
                {
                    pccon->xconn_handle = XCGenerateXconnHandle();
                    if(OK != HDISHIMSetXconnHandle(pccon->pprod->selected_fe, pl_tune_request->device_no, pccon->xconnection, pccon->xconn_handle))
                    {
                        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCoreRequestSATCRThirdPartyTSLock",
                                 "xconn[%lu] is not sharing the devivce no[%lu] or xconn_handle is not valid\n",
                                                               pccon->xconnection, pl_tune_request->device_no));
                    }
                    else
                    {
                        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCoreRequestSATCRThirdPartyTSLock",
                                                                               "xconn_handle[%lu] for index[%u]",
                                                                                            pccon->xconn_handle));
                    }
                    ptr_satcr_lnb_info->xconn_handle = pccon->xconn_handle;
                }
                XCFreeLock();
            }

            status = SendSATCRPowerOffCommand(pl_tune_request->device_no,
                             (UBYTE)ptr_satcr_lnb_info->ub_info[ptr_satcr_lnb_info->lnb_parameter.satcr_no].user_band, FALSE);

            if(status == OK)
            {
                if (pl_tune_request->frontend_caps & XC_FRONTEND_DVB_S2)
                {
                    pl_tune_request->modulation_ex.frequency = ptr_satcr_lnb_info->ub_info[ptr_satcr_lnb_info->lnb_parameter.satcr_no].user_band_frequency;

                    hdi_status = HDIRequestSatLockXtEx(pl_tune_request->device_no, &(pl_tune_request->modulation_ex), &pl_tune_request->rate);
                    TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCoreRequestSATCRThirdPartyTSLock","SATCR - HDIRequestSatLockXtEx return status %d", hdi_status));
                }
                else
                {
                    modulation.modulation = pl_tune_request->modulation_ex.modulation;
                    modulation.frequency = ptr_satcr_lnb_info->ub_info[ptr_satcr_lnb_info->lnb_parameter.satcr_no].user_band_frequency;
                    hdi_status = HDIRequestSatLockXt(pl_tune_request->device_no, &modulation, &pl_tune_request->rate);
                    TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCoreRequestSATCRThirdPartyTSLock","SATCR - HDIRequestSatLockXt return status %d", hdi_status));
                }
            }

            if(hdi_status == OK)
            {
                status = TimerSetTimerEx(&(ptr_satcr_lnb_info->timer_id_power_off), SATCR_POWER_OFF_TIMER_DLY, SATCR_EV_QUEUE,
                                            SATCR_TASK, OSGetTaskID(), SATCR_EV_TIMER_RETRY_POWER_OFF);
                if (status != OK)
                {
                    ptr_satcr_lnb_info->timer_id_power_off = INVALID_TIMER_ID;
                    TUNE_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ProcessCoreRequestSATCRThirdPartyTSLock",
                                                                    "TimerSetTimerEx FAILED ret stat %d",status));
                }
            }
            else
            {
                TUNE_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ProcessCoreRequestSATCRThirdPartyTSLock",
                                                                "Satcr power off  FAILED ret stat %d",status));
            }
        }
    }
    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"ProcessCoreRequestSATCRThirdPartyTSLock", "ret stat %d",hdi_status));
    return hdi_status;
}

/***************************************************************************
 Function Name  : ProcessCoreRequestHomeTSLock
 Description    : Sends SATCR DiSEqC command for the home n/w services and
                  tunes to TS for the given modulation parameters
 Pre            : None
 Post           : None
 Parameters:    : payload
 Returns:       : OK or NOT_OK
 ***************************************************************************/
HDI_STATUS ProcessCoreRequestHomeTSLock(void *payload)
{
    MODULATION_PARAMS       modulation = {0};
    SATCR_PL_TUNE_REQUEST   *pl_tune_request = {NULL};
    SATCR_INFO              *ptr_satcr_lnb_info = NULL;
    HDI_STATUS              hdi_status = NOT_OK;
    STATUS                  status = NOT_OK;
    ULONG                   freq_ub = 0;
    CORE_CONNECTION         *pccon = NULL;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessCoreRequestHomeTSLock", "entered"));

    pl_tune_request = (SATCR_PL_TUNE_REQUEST *)payload;

    if(pl_tune_request != NULL)
    {
        ptr_satcr_lnb_info = GetSatCRDeviceInfo(pl_tune_request->device_no);

        if(ptr_satcr_lnb_info != NULL)
        {
            if(ptr_satcr_lnb_info->timer_id_power_off != INVALID_TIMER_ID)
            {
                (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_power_off);
                ptr_satcr_lnb_info->timer_id_power_off = INVALID_TIMER_ID;
            }

            if(ptr_satcr_lnb_info->timer_id_lock != INVALID_TIMER_ID)
            {
                (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_lock);
                ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
            }

            memcpy(&(ptr_satcr_lnb_info->rate_parameters), &pl_tune_request->rate, sizeof(pl_tune_request->rate));
            memcpy(&(ptr_satcr_lnb_info->modulation_parameters), &(pl_tune_request->modulation_ex), sizeof(pl_tune_request->modulation_ex));
            memcpy(&(ptr_satcr_lnb_info->lnb_parameter), &pl_tune_request->lnb_params, sizeof(pl_tune_request->lnb_params));
            ptr_satcr_lnb_info->frontend_caps = pl_tune_request->frontend_caps;
            ptr_satcr_lnb_info->xconnection   = pl_tune_request->xconn;

            /*If tune req is set as TRUE actual request to SHIM then prev and curr del desc are same. Hence generate the handle exactly before request sat lock*/
            if((TRUE == StepScan_IsSearching()) && (TRUE == StepScan_GetTuneReqStatus()))
            {
                XCGetLock();
                XCGetCoreConnection(ptr_satcr_lnb_info->xconnection, &pccon);
                /*Generate the new handle only if the handle is illegal in case of same entry point is tuned again during scan*/
                if((NULL != pccon) && (XCONNECTION_HANDLE_ILLEGAL == pccon->xconn_handle))
                {
                    pccon->xconn_handle = XCGenerateXconnHandle();
                    if(OK != HDISHIMSetXconnHandle(pccon->pprod->selected_fe, pl_tune_request->device_no, pccon->xconnection, pccon->xconn_handle))
                    {
                        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCoreRequestHomeTSLock",
                                  "xconn[%lu] is not sharing the devivce no[%lu] or xconn_handle is not valid\n",
                                                    pccon->xconnection, pl_tune_request->device_no));
                    }
                    else
                    {
                        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCoreRequestHomeTSLock",
                                                                   "xconn_handle[%lu] for index[%u]",
                                                                                pccon->xconn_handle));
                    }
                    ptr_satcr_lnb_info->xconn_handle = pccon->xconn_handle;
                }
                XCFreeLock();
            }

            status = SendSATCRCommand(ptr_satcr_lnb_info, FALSE, pl_tune_request->device_no);

            /* Call HDIRequestSatLockXtEx only if SendSATCRCommand passes */
            if(status == OK)
            {
                freq_ub = ApplyCorrectionFactorToSatcrUBFreq(ptr_satcr_lnb_info);

                TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCoreRequestHomeTSLock","userband_frequnecy %d", freq_ub));

                if (pl_tune_request->frontend_caps & XC_FRONTEND_DVB_S2)
                {
                    pl_tune_request->modulation_ex.frequency = freq_ub;

                    hdi_status = HDIRequestSatLockXtEx(pl_tune_request->device_no, &(pl_tune_request->modulation_ex), &pl_tune_request->rate);
                    TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCoreRequestHomeTSLock","SATCR - HDIRequestSatLockXtEx return status %d", hdi_status));
                }
                else
                {
                    modulation.modulation = pl_tune_request->modulation_ex.modulation;
                    modulation.frequency = freq_ub;
                    hdi_status = HDIRequestSatLockXt(pl_tune_request->device_no, &modulation, &pl_tune_request->rate );
                    TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCoreRequestHomeTSLock","SATCR - HDIRequestSatLockXt return status %d", hdi_status));
                }
            }
            if(hdi_status == OK)
            {
                status = TimerSetTimerEx(&(ptr_satcr_lnb_info->timer_id_lock), SATCR_TUNE_REQ_TIMER_DLY, SATCR_EV_QUEUE,
                                            SATCR_TASK, OSGetTaskID(), SATCR_EV_TIMER_RETRY_TUNE_REQUEST);
                if (status != OK)
                {
                    ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
                    TUNE_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ProcessCoreRequestHomeTSLock",
                                                                    "TimerSetTimerEx FAILED ret stat %d",status));
                }
            }
            else
            {
                TUNE_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ProcessCoreRequestHomeTSLock",
                                                                "SendSATCRCommand() ret stat %d",status));
            }
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"ProcessCoreRequestHomeTSLock", "ret stat %d",hdi_status));
    return (hdi_status);
}

/***************************************************************************
 Function Name  : ProcessSATCRSignalNotLocked
 Description    : Sends SATCR DiSEqC command to tune to requested TS
                  for the given modulation parameters
 Pre            : None
 Post           : None
 Parameters:    : payload
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS ProcessSATCRSignalNotLocked(void *payload)
{
    CORE_CONNECTION         *pccon = NULL;
    SATCR_INFO              *ptr_satcr_lnb_info = NULL;
    MODULATION_PARAMS       modulation;
    MODULATION_PARAMS_EX    modulation_ex = {SAT_DVB_S};
    HDI_STATUS              hdi_status = NOT_OK;
    STATUS                  status = NOT_OK;
    ULONG                   freq_ub = 0;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessSATCRSignalNotLocked", "Entered"));

    if(payload != NULL)
    {
        status = XCGetCoreConnection((((HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT *)payload)->xconnection),&pccon);

        if((status == OK) && (pccon->pprod != NULL))
        {
            ptr_satcr_lnb_info = GetSatCRDeviceInfo(pccon->pprod->prod_device.dev_no);

            if(ptr_satcr_lnb_info != NULL)
            {
                if(ptr_satcr_lnb_info->timer_id_lock != INVALID_TIMER_ID)
                {
                    (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_lock);
                    ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
                }
                ptr_satcr_lnb_info->xconnection = pccon->xconnection;
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
                if(TRUE == XCIsXconnProdOnReqFE(pccon->xconnection, PDT_SATFRONTEND))
#else
                if(PDT_SATFRONTEND == pccon->pprod->selected_fe)
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
                {
                    status = OK;
                }
                else
                {
                    /*as the xconn is moved from SATCR to other front end and hence no need to retry satcr command*/
                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessSATCRSignalNotLocked", "xconn %u reconfigured to other frontend or not on sat frontend and hence no need to retry satcr", pccon->xconnection));
                    status = NOT_OK;
                    ptr_satcr_lnb_info->lock_count = SATCR_MAXIMUM_NO_OF_RETRY;
                }
                if(OK == status)
                {
                    status = SendSATCRCommand(ptr_satcr_lnb_info, TRUE, pccon->pprod->prod_device.dev_no);

                    /* Call HDIRequestSatLockXtEx only if SendSATCRCommand passes */
                    if(status == OK)
                    {
                        freq_ub = ApplyCorrectionFactorToSatcrUBFreq(ptr_satcr_lnb_info);

                        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessSATCRSignalNotLocked", "userband_frequency %d", freq_ub));

                        if (ptr_satcr_lnb_info->frontend_caps & XC_FRONTEND_DVB_S2)
                        {
                            memcpy(&(modulation_ex), &(ptr_satcr_lnb_info->modulation_parameters), sizeof(modulation_ex));
                            modulation_ex.frequency = freq_ub;

                            hdi_status = HDIRequestSatLockXtEx(pccon->pprod->prod_device.dev_no, &(modulation_ex), &(ptr_satcr_lnb_info->rate_parameters));
                            TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSATCRSignalNotLocked","SATCR - HDIRequestSatLockXtEx return status %d", hdi_status));
                        }
                        else
                        {
                            modulation.modulation = ptr_satcr_lnb_info->modulation_parameters.modulation;
                            modulation.frequency = freq_ub;

                            hdi_status = HDIRequestSatLockXt(pccon->pprod->prod_device.dev_no, &modulation, &(ptr_satcr_lnb_info->rate_parameters));
                            TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSATCRSignalNotLocked","SATCR - HDIRequestSatLockXt return status %d", hdi_status));
                        }
                    }

                    if(hdi_status == OK)
                    {
                        status = TimerSetTimerEx(&(ptr_satcr_lnb_info->timer_id_lock), SATCR_TUNE_REQ_TIMER_DLY, SATCR_EV_QUEUE,
                        SATCR_TASK, OSGetTaskID(), SATCR_EV_TIMER_RETRY_TUNE_REQUEST);
                        if (status != OK)
                        {
                            ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
                            TUNE_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ProcessSATCRSignalNotLocked",
                                                    "TimerSetTimerEx FAILED ret stat %d",status));
                        }
                    }
                    else
                    {
                        TUNE_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"ProcessSATCRSignalNotLocked",
                        "SendSATCRCommand() ret stat %d",status));
                    }
                }
            }
        }
        else
        {
            TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessSATCRSignalNotLocked","SATCR - xconn is INVALID"));
        }
    }
    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"ProcessSATCRSignalNotLocked", "ret stat %d",hdi_status));
    return (status);
}
/***************************************************************************
 *  Function Name  : RetrySATCRTuneRequest
 *  Description    : Retyring the SATCR request for tuning to the requested TS.
 *                   SATCR command is sent and timer is invoked.
 *                   if TS is not tuned, timer event is posted to SVM_handler
 *
 *  Parameters:    : device_no - Tuner device on which the tune request is done
 *  Returns        : OK / NOT_OK
 ***************************************************************************/
STATUS RetrySATCRTuneRequest(DEVICE_NO device_no, BOOLEAN tune)
{
    MODULATION_PARAMS_EX    modulation_ex = {SAT_DVB_S};
    MODULATION_PARAMS   modulation = {0};
    SATCR_INFO          *ptr_satcr_lnb_info = NULL;
    HDI_STATUS          hdi_status = NOT_OK;
    STATUS              status = NOT_OK;
    ULONG               freq_ub = 0;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "RetrySATCRTuneRequest", "entered(tuner %u, tune %u)", device_no, tune));

    ptr_satcr_lnb_info = GetSatCRDeviceInfo(device_no);

    if(ptr_satcr_lnb_info != NULL)
    {
        status = SendSATCRCommand(ptr_satcr_lnb_info, TRUE, device_no);

        /* Call HDIRequestSatLockXtEx only if SendSATCRCommand passes */
        if((status == OK) && (tune == TRUE))
        {
            freq_ub = ApplyCorrectionFactorToSatcrUBFreq(ptr_satcr_lnb_info);

            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrySATCRTuneRequest", "userband_frequency %d", freq_ub));

            if (ptr_satcr_lnb_info->frontend_caps & XC_FRONTEND_DVB_S2)
            {
                memcpy(&(modulation_ex), &(ptr_satcr_lnb_info->modulation_parameters), sizeof(modulation_ex));
                modulation_ex.frequency = freq_ub;

                hdi_status = HDIRequestSatLockXtEx(device_no, &(modulation_ex), &(ptr_satcr_lnb_info->rate_parameters));
                TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrySATCRTuneRequest","SATCR - HDIRequestSatLockXtEx return status %d", hdi_status));
            }
            else
            {
                modulation.frequency = freq_ub;
                modulation.modulation = ptr_satcr_lnb_info->modulation_parameters.modulation;

                hdi_status = HDIRequestSatLockXt(device_no, &modulation, &(ptr_satcr_lnb_info->rate_parameters));
                TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrySATCRTuneRequest","SATCR - HDIRequestSatLockXt return status %d", hdi_status));
            }
            if(hdi_status == OK)
	        {
	            status = TimerSetTimerEx(&(ptr_satcr_lnb_info->timer_id_lock), SATCR_TUNE_REQ_TIMER_DLY, SATCR_EV_QUEUE,
	                                SATCR_TASK, OSGetTaskID(), SATCR_EV_TIMER_RETRY_TUNE_REQUEST);
	            if (status != OK)
	            {
	                TUNE_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RetrySATCRTuneRequest",
	                                                                "TimerSetTimerEx FAILED ret stat %d",status));
	            }
	        }
	        else
	        {
	            TUNE_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RetrySATCRTuneRequest",
	                                                            "SendSATCRCommand() ret stat %d",status));
	        }
        }
    }
    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RetrySATCRTuneRequest", "ret stat %d device = %d",
                                        status, device_no));
    return (status);
}

/***************************************************************************
 *  Function Name  : RetrySATCRPowerOffRequest
 *  Description    : Retyring the SATCR request for un-locking from the
 *                   previously locked TS SATCR power off command is sent
 *                   and timer is invoked. If TS is still tuned, timer event
 *                   is posted to SVM_handler to unlock the TS.
 *
 *  Parameters:    : device_no - Tuner device on which the tune request is done
 *  Returns        : OK / NOT_OK
 ***************************************************************************/
STATUS RetrySATCRPowerOffRequest(DEVICE_NO device_no)
{
    MODULATION_PARAMS_EX    modulation_ex = {SAT_DVB_S};
    MODULATION_PARAMS   modulation = {0};
    SATCR_INFO          *ptr_satcr_lnb_info = NULL;
    HDI_STATUS          hdi_status = NOT_OK;
    STATUS              status = NOT_OK;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "RetrySATCRPowerOffRequest", "Entered"));

    ptr_satcr_lnb_info = GetSatCRDeviceInfo(device_no);

    if(ptr_satcr_lnb_info != NULL)
    {
        status = SendSATCRPowerOffCommand(device_no, (UBYTE)(ptr_satcr_lnb_info->ub_info[ptr_satcr_lnb_info->lnb_parameter.satcr_no].user_band), TRUE);

        if(status == OK)
        {
            if (ptr_satcr_lnb_info->frontend_caps & XC_FRONTEND_DVB_S2)
            {
                memcpy(&(modulation_ex), &(ptr_satcr_lnb_info->modulation_parameters), sizeof(modulation_ex));
                modulation_ex.frequency = ptr_satcr_lnb_info->ub_info[ptr_satcr_lnb_info->lnb_parameter.satcr_no].user_band_frequency;

                hdi_status = HDIRequestSatLockXtEx(device_no, &(modulation_ex), &(ptr_satcr_lnb_info->rate_parameters));
                TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrySATCRPowerOffRequest","SATCR - HDIRequestSatLockXtEx return status %d", hdi_status));
            }
            else
            {
                modulation.frequency = ptr_satcr_lnb_info->ub_info[ptr_satcr_lnb_info->lnb_parameter.satcr_no].user_band_frequency;
                modulation.modulation = ptr_satcr_lnb_info->modulation_parameters.modulation;

                hdi_status = HDIRequestSatLockXt(device_no, &modulation, &(ptr_satcr_lnb_info->rate_parameters));
                TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrySATCRPowerOffRequest","SATCR - HDIRequestSatLockXt return status %d", hdi_status));
            }
        }

        if(hdi_status == OK)
        {
            status = TimerSetTimerEx(&(ptr_satcr_lnb_info->timer_id_power_off), SATCR_POWER_OFF_TIMER_DLY, SATCR_EV_QUEUE,
                                                SATCR_TASK, OSGetTaskID(), SATCR_EV_TIMER_RETRY_POWER_OFF);
            if (status != OK)
            {
                TUNE_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RetrySATCRPowerOffRequest",
                                                                "TimerSetTimerEx FAILED ret stat %d",status));
            }
        }
        else
        {
            TUNE_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"RetrySATCRPowerOffRequest",
                                                    "SendSATCRCommand() ret stat %d", status));
        }
    }
    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RetrySATCRPowerOffRequest", "ret stat %d deice = %d",
                    status, device_no));
    return (status);
}

/***************************************************************************
 Function Name  : GetDeviceNumberFromTimerId
 Description    : Get FrontEnd device number using the associated timer id.
 Pre            : None
 Post           : None
 Parameters:    : timer_id - Iid of timer for which is used for monitoring
                            power off or TS tuned requet
                  *device_no - device number on which signal is monitored
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS GetDeviceNumberFromTimerId(ULONG timer_id, DEVICE_NO *device_no)
{
    DEVICE_NO dev_no = INVALID_DEVICE;
    STATUS status = NOT_OK;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetDeviceNumberFromTimerId",
                                                        "timer id %d",timer_id));

    for(dev_no = 0; dev_no < XC_MAX_NUM_PRODUCERS; dev_no++)
    {
        if( (timer_id == f_satcr_lnb_info[dev_no].timer_id_power_off) ||
                (timer_id == f_satcr_lnb_info[dev_no].timer_id_lock) )
        {
            *device_no = dev_no;
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetDeviceNumberFromTimerId:",
                                        " dev %d pow off %d lock %d",
                                         *device_no,
                                         f_satcr_lnb_info[dev_no].timer_id_power_off,
                                         f_satcr_lnb_info[dev_no].timer_id_lock));
            status = OK;
            break;
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetDeviceNumberFromTimerId",
                                    "ret stat %d, dev no %d",status, *device_no));
    return (status);
}

/***************************************************************************
 Function Name  : GetXconnHandleFromTimerId
 Description    : Get FrontEnd device number using the associated timer id.
 Pre            : None
 Post           : None
 Parameters:    : timer_id - Iid of timer for which is used for monitoring
                            power off or TS tuned requet
                  xconn - xconnection for which timer is started
                  *xconn_handle - xconn handle corresponding to the device
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS GetXconnHandleFromTimerId(ULONG timer_id, XCONNECTION xconn, XCONNECTION_HANDLE *xconn_handle)
{
    DEVICE_NO dev_no = INVALID_DEVICE;
    STATUS status = NOT_OK;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetXconnHandleFromTimerId",
                                                        "timer id %d",timer_id));

    for(dev_no = 0; dev_no < XC_MAX_NUM_PRODUCERS; dev_no++)
    {
        if( ((timer_id == f_satcr_lnb_info[dev_no].timer_id_power_off) ||
                (timer_id == f_satcr_lnb_info[dev_no].timer_id_lock)) &&
                (xconn == f_satcr_lnb_info[dev_no].xconnection))
        {
            * xconn_handle =  f_satcr_lnb_info[dev_no].xconn_handle;
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetXconnHandleFromTimerId:",
                                        " xconn %lu xconn_hanlde %lu pow off %d lock %d",
                                        xconn,
                                        *xconn_handle,
                                        f_satcr_lnb_info[dev_no].timer_id_power_off,
                                        f_satcr_lnb_info[dev_no].timer_id_lock));
            status = OK;
            break;
        }
        else
        {
            * xconn_handle = XCONNECTION_HANDLE_ILLEGAL;
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetXconnHandleFromTimerId",
                                    "ret stat %d, xconn %lu xconn_hanlde %lu",status, xconn, *xconn_handle));
    return (status);
}

/***************************************************************************
 *  Function Name  : GetSatCRDeviceInfo
 *  Description    : Gets the satcr lnb info corresponding to device number
 *  Parameters:    : device_no - device number on which signal is monitored
 *  Returns        : ptr_satcr_lnb_info
 ***************************************************************************/
SATCR_INFO *GetSatCRDeviceInfo(DEVICE_NO device_no)
{
    SATCR_INFO *ptr_satcr_lnb_info = NULL;

    if(device_no < XC_MAX_NUM_PRODUCERS)
    {
        ptr_satcr_lnb_info = (SATCR_INFO *)(&f_satcr_lnb_info[device_no]);
    }

    return ptr_satcr_lnb_info;
}

/***************************************************************************
 *  Function Name  : RetrySATCRTuneRequestTimer
 *  Description    : Function acts on event given form SVM task for retrying
                     tune request on associated tuner
 *  Parameters:    : payload
 *  Returns        : OK/ NOT_OK
 ***************************************************************************/
STATUS RetrySATCRTuneRequestTimer(void *payload)
{
    SATCR_INFO          *ptr_satcr_lnb_info = NULL;
    EV_PL_TIMER_TIMEOUT *current_timer = NULL;
    DEVICE_NO           device_no = INVALID_DEVICE;
    STATUS              status = NOT_OK;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "RetrySATCRTuneRequestTimer", "Entered"));

    if(payload != NULL)
    {
        current_timer = (EV_PL_TIMER_TIMEOUT *)payload;

        status = GetDeviceNumberFromTimerId(current_timer->TimerId, &device_no);

        if(status == OK)
        {
            ptr_satcr_lnb_info = GetSatCRDeviceInfo(device_no);

            if(ptr_satcr_lnb_info != NULL)
            {
                ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
                TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrySATCRTuneRequestTimer"," current_timer %d, dev %d, stat %d",current_timer->TimerId, device_no, status));

                status = RetrySATCRTuneRequest(device_no, TRUE);
            }
        }
        else
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrySATCRTuneRequestTimer", "dint get corresponding device"));
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RetrySATCRTuneRequestTimer", "ret stat %d",status));
    return (status);
}

/***************************************************************************
 Function Name  : RetrySATCRPowerOffRequestTimer
 Description    : Function acts on event given form SVM task for retrying
                  power off request on associated tuner
 Pre            : None
 Post           : None
 Parameters:    : payload - payload for the event handler
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS RetrySATCRPowerOffRequestTimer(void *payload)
{
    SATCR_INFO          *ptr_satcr_lnb_info = NULL;
    EV_PL_TIMER_TIMEOUT *current_timer = NULL;
    DEVICE_NO           device_no = INVALID_DEVICE;
    STATUS              status = NOT_OK;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "RetrySATCRPowerOffRequestTimer", "Entered"));

    if(payload != NULL)
    {
        current_timer = (EV_PL_TIMER_TIMEOUT *)payload;

        status = GetDeviceNumberFromTimerId(current_timer->TimerId, &device_no);

        if(status == OK)
        {
            ptr_satcr_lnb_info = GetSatCRDeviceInfo(device_no);

            if(ptr_satcr_lnb_info != NULL)
            {
                ptr_satcr_lnb_info->timer_id_power_off = INVALID_TIMER_ID;
                TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrySATCRPowerOffRequestTimer:"," current_timer %d, dev %d, stat %d",current_timer->TimerId, device_no, status));

                status = RetrySATCRPowerOffRequest(device_no);
            }
        }
        else
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrySATCRTuneRequestTimer", "dint get corresponding device"));
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RetrySATCRPowerOffRequestTimer", "ret stat %d",status));
    return (status);
}

/***************************************************************************
 Function Name  : ProcessFrontEndNotLockedEvent
 Description    : Function acts on event given from SATCR task for either
                  1. Retrying TS power off request on associated tuner
                  2. Tune to requested TS on getting the event for the
                     currently playing TS.
                  3. In case of stepscan, notifying SVM ,application if
                     power off does not happen after two retries.
 Pre            : None
 Post           : None
 Parameters:    : payload - payload for the event handler
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS ProcessFrontEndNotLockedEvent(void *payload)
{
    CORE_CONNECTION       *pccon = NULL;
    SATCR_INFO            *ptr_satcr_lnb_info = NULL;
    XCONNECTION           xconnection = XCONNECTION_INVALID;
    STATUS                status = NOT_OK;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessFrontEndNotLockedEvent", "entered"));
    xconnection = ((HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT *)payload)->xconnection;
    status = XCGetCoreConnection(xconnection, &pccon);

    if((status == OK) && (pccon->pprod != NULL)
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        && (TRUE == XCIsXconnProdOnReqFE(xconnection, PDT_SATFRONTEND))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
        )
    {
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessFrontEndNotLockedEvent", "HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT XCON %d, dev %d",
                                                                    xconnection, pccon->pprod->prod_device.dev_no));
        ptr_satcr_lnb_info = GetSatCRDeviceInfo(pccon->pprod->prod_device.dev_no);

        if(ptr_satcr_lnb_info != NULL)
        {
            if (ptr_satcr_lnb_info->timer_id_power_off != INVALID_TIMER_ID)
            {
                /* TS powered off properly, now lock to the new TS */
                status = CoreRequestSendLockForNewTS(payload);
            }
            else
            {
                if(SATCR_IsStepScanSearching())
                {
                    if(ptr_satcr_lnb_info->lock_count != SATCR_MAXIMUM_NO_OF_RETRY)
                    {
                        status = ProcessSATCRSignalNotLocked(payload);
                        ptr_satcr_lnb_info->lock_count++;
                    }
                    else
                    {
                        /*clear the previous timer set in ProcessSATCRSignalNotLocked after retry for satcr command*/
                        if(ptr_satcr_lnb_info->timer_id_lock != INVALID_TIMER_ID)
                        {
                            (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_lock);
                            ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
                        }
                        status = CorePostSignalNotLockedToSVM(xconnection, (((HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT *)payload)->xconn_handle));
                        ptr_satcr_lnb_info->lock_count = 0;
                    }
                }
                else
                {
                    status = CorePostSignalNotLockedToSVM(xconnection, (((HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT *)payload)->xconn_handle));
                    /* SATCR device goes to inconsistent state intermittenly which requires retry by sending Diseq command.
                     * Else booting/ch_zap all the box at the same time, No signal observed randomly due to collision on at least 2 boxes.
                     * Timer and other parameter is reset to avoid any race condition
                     */
                    status = ProcessSATCRSignalNotLocked(payload);
                }
            }
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ProcessFrontEndNotLockedEvent", "ret stat %d",status));
    return (status);
}

/***************************************************************************
 Function Name  : ProcessFrontEndLockedEvent
 Description    : Function acts on event given from SATCR task for either
                  1. Retrying TS tune request on associated tuner
                  2. In case of stepscan, notifying SVM ,application if
                     tune to requested TS does not happen after two retries.
 Pre            : None
 Post           : None
 Parameters:    : payload - payload for the event handler
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS ProcessFrontEndLockedEvent(void *payload)
{
    CORE_CONNECTION       *pccon = NULL;
    SATCR_INFO            *ptr_satcr_lnb_info = NULL;
    XCONNECTION           xconnection = XCONNECTION_INVALID;
    STATUS                status = NOT_OK;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessFrontEndLockedEvent", "entered"));
    xconnection = ((HDI_PL_SAT_FRONT_END_LOCKED_XT *)payload)->xconnection;
    status = XCGetCoreConnection(xconnection, &pccon);

    if((status == OK) && (pccon->pprod != NULL)
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
        && (TRUE == XCIsXconnProdOnReqFE(xconnection, PDT_SATFRONTEND))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
        )
    {
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessFrontEndLockedEvent", "HDI_EV_SAT_FRONT_END_LOCKED_XT XCON %d, dev %d",
                                                                    xconnection, pccon->pprod->prod_device.dev_no));

        ptr_satcr_lnb_info = GetSatCRDeviceInfo(pccon->pprod->prod_device.dev_no);

        if(ptr_satcr_lnb_info != NULL)
        {
            if (ptr_satcr_lnb_info->timer_id_power_off != INVALID_TIMER_ID)
            {
                /* We had set power off timer but we got LOCKED event which means
                 * command collided. We need to clear the power off timer and retry.
                 */
                (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_power_off);
                ptr_satcr_lnb_info->timer_id_power_off = INVALID_TIMER_ID;
                status = RetrySATCRPowerOffRequest(pccon->pprod->prod_device.dev_no);
            }
            else if(ptr_satcr_lnb_info->timer_id_lock != INVALID_TIMER_ID)
            {
                (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_lock);
                ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;

                status = CorePostSignalLockedToSVM(payload);
            }
            else
            {
                /* Post the lock status even for Invalid Timer Id Lock. This will ensure
                   that the tuner device which is shared between multiple xconnections are
                   handled */
                status = CorePostSignalLockedToSVM(payload);
            }

            if(SATCR_IsStepScanSearching())
            {
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessFrontEndLockedEvent", "clear lock %u", ptr_satcr_lnb_info->lock_count));
                ptr_satcr_lnb_info->lock_count = 0;
            }
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ProcessFrontEndLockedEvent", "ret stat %d",status));
    return (status);
}

/***************************************************************************
 Function Name  : ProcessRetryElapsedTuneRequestTimer
 Description    : Function acts on event given from SATCR task for retrying
                  TS tune request on associated tuner
 Pre            : None
 Post           : None
 Parameters:    : payload - payload for the event handler
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS ProcessRetryElapsedTuneRequestTimer(void *payload)
{
    SATCR_INFO            *ptr_satcr_lnb_info = NULL;
    EV_PL_TIMER_TIMEOUT   *current_timer = NULL ;
    DEVICE_NO             device_no = INVALID_DEVICE;
    STATUS                status = NOT_OK;
    CORE_CONNECTION       *pcc = NULL;
    XCONNECTION_HANDLE  xconn_handle = XCONNECTION_HANDLE_ILLEGAL;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessRetryElapsedTuneRequestTimer", "entered"));

    if(payload != NULL)
    {
        current_timer = (EV_PL_TIMER_TIMEOUT *)payload;
        GetDeviceNumberFromTimerId(current_timer->TimerId, &device_no);
        ptr_satcr_lnb_info = GetSatCRDeviceInfo(device_no);

        if(ptr_satcr_lnb_info != NULL)
        {
            XCGetCoreConnection(ptr_satcr_lnb_info->xconnection, &pcc);
            XCONN_LEVEL3_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessRetryElapsedTuneRequestTimer",
                                "xconnection: %d timer_id_lock %lu", ptr_satcr_lnb_info->xconnection, current_timer->TimerId));

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            if((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode()) &&
                (TRUE == XCIsXconnProdOnReqFE(ptr_satcr_lnb_info->xconnection, PDT_SATFRONTEND)))
#else
            if(((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())|| (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode()))
                && (PDT_SATFRONTEND == pcc->pprod->selected_fe))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
            {
                /*whether xconnection got from device is primary or secondary? */
                (void)GetXconnHandleFromTimerId(current_timer->TimerId, ptr_satcr_lnb_info->xconnection, &xconn_handle);
                if(SATCR_IsStepScanSearching())
                {
                    if(ptr_satcr_lnb_info->lock_count != SATCR_MAXIMUM_NO_OF_RETRY)
                    {
                        status = RetrySATCRTuneRequestTimer(payload);
                        ptr_satcr_lnb_info->lock_count++;
                    }
                    else
                    {
                        /*clear the previous timer set in RetrySATCRTuneRequestTimer after retry for satcr command*/
                        if(ptr_satcr_lnb_info->timer_id_lock != INVALID_TIMER_ID)
                        {
                            (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_lock);
                            ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
                        }
                        status = CorePostSignalNotLockedToSVM(ptr_satcr_lnb_info->xconnection, xconn_handle);
                        ptr_satcr_lnb_info->lock_count = 0;
                    }
                }
                else
                {
                    (void)CorePostSignalNotLockedToSVM(ptr_satcr_lnb_info->xconnection, xconn_handle);
                    status = RetrySATCRTuneRequestTimer(payload);
                }
            }
            else
            {
                if(ptr_satcr_lnb_info->timer_id_lock != INVALID_TIMER_ID)
                {
                    (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_lock);
                    ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
                }
                if(ptr_satcr_lnb_info->timer_id_power_off!= INVALID_TIMER_ID)
                {
                    (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_power_off);
                    ptr_satcr_lnb_info->timer_id_power_off = INVALID_TIMER_ID;
                }
            }
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ProcessRetryElapsedTuneRequestTimer", "ret stat %d",status));
    return (status);
}

/***************************************************************************
 Function Name  : ProcessRetryElapsedPowerOffTimer
 Description    : Function acts on event given from SATCR task for retrying TS
                  power off request on associated tuner
 Pre            : None
 Post           : None
 Parameters:    : payload - payload for the event handler
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS ProcessRetryElapsedPowerOffTimer(void *payload)
{
    SATCR_INFO                          *ptr_satcr_lnb_info = NULL;
    EV_PL_TIMER_TIMEOUT                 *current_timer = NULL ;
    DEVICE_NO                           device_no = INVALID_DEVICE;
    STATUS                              status = NOT_OK;
    HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT  pl_xconn_not_locked;
    CORE_CONNECTION                     *pcc = NULL;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessRetryElapsedPowerOffTimer", "entered"));

    if(payload != NULL)
    {
        current_timer = (EV_PL_TIMER_TIMEOUT *)payload;
        GetDeviceNumberFromTimerId(current_timer->TimerId, &device_no);
        ptr_satcr_lnb_info = GetSatCRDeviceInfo(device_no);

        if(ptr_satcr_lnb_info != NULL)
        {
            XCGetCoreConnection(ptr_satcr_lnb_info->xconnection, &pcc);
            XCONN_LEVEL3_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessRetryElapsedPowerOffTimer",
                                "xconnection: %d poweroff_timer %lu", ptr_satcr_lnb_info->xconnection, current_timer->TimerId));

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            if((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode()) &&
                (TRUE == XCIsXconnProdOnReqFE(ptr_satcr_lnb_info->xconnection, PDT_SATFRONTEND)))
#else
            if(((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())|| (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode()))
                && (PDT_SATFRONTEND == pcc->pprod->selected_fe))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/

            {
                /* The UB should have been powered off properly */
                pl_xconn_not_locked.xconnection = ptr_satcr_lnb_info->xconnection;
                /* no need to wait for NOT_LOCKED event, can go for lock */
                status = CoreRequestSendLockForNewTS(&pl_xconn_not_locked);
            }
            else
            {
                /* Timers were set but switch mode is changed from SATCR to DiSEqC
                 * then we need to clear timers.
                 */
                if(ptr_satcr_lnb_info->timer_id_lock != INVALID_TIMER_ID)
                {
                    (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_lock);
                    ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
                }
                if(ptr_satcr_lnb_info->timer_id_power_off!= INVALID_TIMER_ID)
                {
                    (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_power_off);
                    ptr_satcr_lnb_info->timer_id_power_off = INVALID_TIMER_ID;
                }
            }
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ProcessRetryElapsedPowerOffTimer", "ret stat %d",status));
    return (status);
}

/***************************************************************************
 Function Name  : ProcessTimersOnXconnDestroyed
 Description    : Function acts on event given from SATCR task on destroying
                  xconn. Timers are cleared so that the RTC does not send
                  the timers and retry, when the xconn does not exist.
                  Lock count is cleared considering the scenario where abort
                  of step scan is done by user, thus destroying the xconn.
 Pre            : None
 Post           : None
 Parameters:    : payload - payload for the event handler
 Returns:       : OK
 ***************************************************************************/
STATUS ProcessTimersOnXconnDestroyed(void *payload)
{
    CORE_CONNECTION       *pccon = NULL;
    SATCR_INFO            *ptr_satcr_lnb_info = NULL;
    XCONNECTION           xconnection = XCONNECTION_INVALID;
    STATUS                status = OK;
    SATCR_PL_XCONNECTION_DESTROYED *satcr_xcon = {XCONNECTION_INVALID};

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessTimersOnXconnDestroyed", "entered"));

    satcr_xcon = (SATCR_PL_XCONNECTION_DESTROYED *)payload;
    xconnection = satcr_xcon->xconnection;

    if(XCGetCoreConnection(xconnection, &pccon) == OK)
    {
        if(pccon->pprod != NULL)
        {
            ptr_satcr_lnb_info = GetSatCRDeviceInfo(pccon->pprod->prod_device.dev_no);

            if(ptr_satcr_lnb_info != NULL)
            {
                if(ptr_satcr_lnb_info->timer_id_lock != INVALID_TIMER_ID)
                {
                    (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_lock);
                    ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
                }
                if(ptr_satcr_lnb_info->timer_id_power_off!= INVALID_TIMER_ID)
                {
                    (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_power_off);
                    ptr_satcr_lnb_info->timer_id_power_off = INVALID_TIMER_ID;
                }
                ptr_satcr_lnb_info->lock_count = 0;
            }
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ProcessTimersOnXconnDestroyed", "ret stat %d",status));
    return (status);
}

/***************************************************************************
 Function Name  : ProcessRetrySDTLockRequest
 Description    : Function acts on event given form SVM task for retrying TS
                  locking request on associated tuner
 Pre            : None
 Post           : None
 Parameters:    : payload - payload for the event handler
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS ProcessRetrySDTLockRequest(void *payload)
{
    CORE_CONNECTION     *pccon = NULL;
    SATCR_INFO          *ptr_satcr_lnb_info = NULL;
    STATUS              status = NOT_OK;
    SATCR_PL_SDT_RETRY_TUNE_REQUEST *pld = {0};
    DBM_PL_RETRY_TS_DETECTION	pl_retry;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ProcessRetrySDTLockRequest", "entered"));

    if(payload != NULL)
    {
        pld = (SATCR_PL_SDT_RETRY_TUNE_REQUEST *)payload;
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessRetrySDTLockRequest", " xcon %d",pld->xconnection));

        status = XCGetCoreConnection(pld->xconnection, &pccon);
        if((status == OK) && (pccon->pprod != NULL))
        {
            ptr_satcr_lnb_info = GetSatCRDeviceInfo(pccon->pprod->prod_device.dev_no);

            if(ptr_satcr_lnb_info != NULL)
            {
                (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_lock);
                ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
                status = RetrySATCRTuneRequest(pccon->pprod->prod_device.dev_no, FALSE);
                /* CQ 1265219 Send the DBM_EV_RETRY_TS_DETECTION event to update
                the ts dection state */
                pl_retry.xconnection = pld->xconnection;
                OSQEasyPostDlyLoop(
                    &pl_retry,
                    sizeof(DBM_PL_RETRY_TS_DETECTION),
                    DBM_EV_QUEUE,
                    SATCR_TASK, DBM_TASK, DBM_EV_RETRY_TS_DETECTION, 2, 0);
            }
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ProcessRetrySDTLockRequest", "ret stat %d",status));
    return (status);
}

/***************************************************************************
 Function Name  : HandleNonDiSEqcSATCRswitch
 Description    : Frames and sends the SATCR NonDiSEqC command based the input
                    modulation parameters
 Pre            : None
 Post           : None
 Parameters:    : satcr_info - satcr info for which the command has to be sent
                  retry_flag - deciding flag based on which delay will be
                  introduced if retry for sending SATRC Diseqc command is done.
                  device_no - device id of tuner for which SATCR input is connected
 Returns:       : OK or NOT_OK
 ***************************************************************************/

STATUS HandleNonDiSEqcSATCRswitch(SATCR_INFO *satcr_info, DEVICE_NO device_no, BOOLEAN retry_flag)
{
    STATUS      status = OK;
    HDI_STATUS  hdi_status = NOT_OK;
    ULONG       frequency = 0L;
    ULONG       frequency_hex = 0L;
    UBYTE        lnb_number = 0;
    UBYTE        diseqc_command[5] = {0};
    BOOLEAN     flag = FALSE;
    USHORT      delay_in_os_ticks = 0;
    DBM_PL_NEW_TS_STATUS new_ts_status = {0};

    do
    {

        if(XCCheckTunerIDConnected(device_no, PDT_SATFRONTEND) == NOT_OK)
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch",
                                    "Frontend device %d does not exist", (int)device_no));
            status = PARAMETER_ERROR;
            break;
        }

        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch","request sat lock Ex params"));

        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch","FeStatus.frequency = %u\n", satcr_info->modulation_parameters.frequency));
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch","FeStatus.symbolRate = %u", satcr_info->rate_parameters.symbol_rate));
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch","FeStatus.fec = %u", satcr_info->rate_parameters.code_rate));
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch","satcr_info->lnb_parameter.LNB_band = %u", satcr_info->lnb_parameter.LNB_band));
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch","satcr_info->lnb_parameter.Polarization = %u", satcr_info->lnb_parameter.Polarization));
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch","satcr_info->lnb_parameter.Satellite_position = %u",satcr_info->lnb_parameter.Satellite_position));
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch","FeStatus.bank number = %u", lnb_number));
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch","FeStatus.band number = %u, band frq %u",
                                                                            satcr_info->ub_info[satcr_info->lnb_parameter.satcr_no].user_band, satcr_info->ub_info[satcr_info->lnb_parameter.satcr_no].user_band_frequency));

        /* retry_flag is used so that if one box is used with Satcr/ if more than 1 boxes are used and they are requested to be
                tuned in different intervals, then introduction of delay is avoided. If only one box is used, then locking happens as expected.
                if more than one box is used, then in first call to tune to new TS - the collision happens, in second call delay will be
                introduced based on the user band(UB) unique to the boxes. */
        if(retry_flag)
        {
            /* Delay introduced in order to avoid collision between two user band sending command simultaneously.*/
            if (satcr_ub_set_config != 0)
            {
                /* the legacy algorithm of UB_Num * 180ms delay calculation does not hold good for the 24 UB satcr type,
                * because 24 * 180 = 4.3 sec, which is huge delay on channel change time. so impl new delay algorithm.
                *if box having 8 tuner and satcr cap is 24 ub, then 24/8 = 3, so satcr_ub_set_config will have the value 1, 2, 3 & etc.,
                */
                delay_in_os_ticks = ((satcr_ub_set_config * INTER_USER_BAND_DELAY) / MILLI_SECS_PER_OS_TICKS);
            }
            else /* legacy algorithm */
            {
                delay_in_os_ticks = (USHORT)((satcr_info->ub_info[satcr_info->lnb_parameter.satcr_no].user_band + 1) * INTER_USER_BAND_DELAY)/MILLI_SECS_PER_OS_TICKS;

                /* EVOFOUTATASKY-1271 Avoid tables(sdta) timeout if retry delay time is high
                 * Make stream inactive which will be activated on detection of new stream, so that tables acq time will be hold
                 */
                new_ts_status.ts_status = TRANSPORT_STREAM_INACTIVE;
                new_ts_status.xconnection = satcr_info->xconnection;
                XCSendEventFromProducer(
                    satcr_info->xconnection,
                    &new_ts_status, sizeof(DBM_PL_NEW_TS_STATUS),
                    DBM_EV_QUEUE, DBM_TASK, SVM_TASK,
                    DBM_EV_NEW_TS_STATUS, 1, 0);
            }
            TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch: ","delay_in_os_ticks %d", delay_in_os_ticks));
            OSTimeDly(delay_in_os_ticks);
        }

        if(satcr_info->lnb_parameter.LNB_band == 0)
        {
           if(satcr_info->lnb_parameter.Polarization == (UBYTE)VERTICAL)
           {
             lnb_number = 0x00;
           }
           else
           {
             lnb_number = 0x02;
           }
        }
        else
        {
           if(satcr_info->lnb_parameter.Polarization == (UBYTE)VERTICAL)
           {
             lnb_number = 0x01;
           }
           else
           {
             lnb_number = 0x03;
           }
        }

        /*IF(intermediate frequency) frequency equ to required center user band frequency according to EN50607
        FUB = T + 100
        T = FIF - 100
        FUB = FIF
        where T is tuning word
        FUB center user band frequency
        */

        frequency = satcr_info->modulation_parameters.frequency;

        frequency = frequency/1000;/*converting to Mhz*/

        /* T = FIF -100*/
        frequency = frequency - 100;

        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch","tuning word frequency %d", frequency));

        /*0x7FF  according to EN50607 spec tuning word frequncy has alloated 11 bits so adding 0x7FF */
        frequency_hex = frequency & 0x7FF;

        diseqc_command[0] = (UBYTE)0x70;  /*Framing byte*/

         /*2nd and 3rd are data bytes*/

         /*------------------ 2nd byte -------------------*/
         /*  7  |  6  |  5  |  4  |  3  |  2  |  1  |  0  */
         /*-----------------------------------------------*/
         /*         UB [4:0]            | Freq [10:8]     */
         /*-----------------------------------------------*/

         diseqc_command[1] = (BYTE)(((satcr_info->ub_info[satcr_info->lnb_parameter.satcr_no].user_band & 0x1F) << 3) |
                       ((frequency_hex & 0x700) >> 8));

         /*------------------ 3rd byte -------------------*/
         /*  7  |  6  |  5  |  4  |  3  |  2  |  1  |  0  */
         /*-----------------------------------------------*/
         /*              Freq [7:0]                       */
         /*-----------------------------------------------*/

         diseqc_command[2] = (BYTE)((frequency_hex & 0x0FF));

         /*Committed switches lnb_number*/

         diseqc_command[3] = lnb_number;

        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch",
                        "Time Delay configured td %d ta %d",CORE_SATCR_TD_MAX_VALUE, CORE_SATCR_TA_MAX_VALUE));

        /*SATCR Diseqc command is sent at a high voltage. It needs a delay of
          15 ms after raising the voltage and before actually sending the command.
          After sending the command, the voltage should be low.
          Intermediate time to send a Diseqc command is 80 ms. And since the
          sendDiseq() is non blocking, we are giving the delay here.
        */

        hdi_status = HDISetLnbPolarisationXt(SATELLITE, device_no, HORIZONTAL);
        if(hdi_status != OK)
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch",
                                "Setting HORIZONTAL polarization FAILED %d", hdi_status));
            status = NOT_OK;
            break;
        }
        /* wait 20 ms after sending High voltage and then send SATCR command */
        OSTimeDly(CORE_SATCR_TD_MAX_VALUE);

        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch",
                            "Sending HDISendDiseqcCommandXt dev %d",device_no));

        hdi_status = HDISendDiseqcCommandXt(device_no, 4, diseqc_command, NULL);
        if(hdi_status != OK)
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch",
                                        "Send Diseq command FAILED %d", hdi_status));
            status = NOT_OK;
            break;
        }
        /* need to reset the previously sent diseqc command as we sent SATCR command */
        if (diseqc10_switch_databyte[device_no] != 0 )
        {
            diseqc10_switch_databyte[device_no] = 0;
        }

        /* wait 100 ms after sending SATCR command and then send Low voltage */
        OSTimeDly(CORE_SATCR_TA_MAX_VALUE);

        hdi_status = HDISetLnbPolarisationXt(SATELLITE, device_no, VERTICAL);
        if(hdi_status != OK)
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitch",
                                "Setting VERTICAL polarization FAILED %d", hdi_status));
            status = NOT_OK;
            break;
        }
    }while(flag);
    return status;

}


/***************************************************************************
 Function Name  : SendSATCRCommand
 Description    : Frames and sends the SATCR DiSEqC command based the input
                    modulation parameters
 Pre            : None
 Post           : None
 Parameters:    : satcr_info - satcr info for which the command has to be sent
                  retry_flag - deciding flag based on which delay will be
                  introduced if retry for sending SATRC Diseqc command is done.
                  device_no - device id of tuner for which SATCR input is connected
 Returns:       : OK or NOT_OK
 ***************************************************************************/

STATUS SendSATCRCommand(SATCR_INFO *satcr_info, BOOLEAN retry_flag, DEVICE_NO device_no)
{
    USHORT      lnb_number = 0;
    ULONG       frequency = 0;
    ULONG       frequency_hex = 0;
    UBYTE        diseqc_command[5];
    HDI_STATUS  hdi_status = NOT_OK;
    STATUS      status = OK;
    BOOLEAN     flag = FALSE;
    USHORT      delay_in_os_ticks = 0;
    BOOLEAN     is_satcr_mode = FALSE;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"SendSATCRCommand","Tuner Device No:%d, retry flag %d", device_no, retry_flag));

    if(GetDiSEqCSwitchMode() == SWITCH_MODE_EN50607)
    {
        status = HandleNonDiSEqcSATCRswitch(satcr_info, device_no, retry_flag);
    }
    else
    {
        /* retry_flag is used so that if one box is used with Satcr/ if more than 1 boxes are used and they are requested to be
                tuned in different intervals, then introduction of delay is avoided. If only one box is used, then locking happens as expected.
                if more than one box is used, then in first call to tune to new TS - the collision happens, in second call delay will be
                introduced based on the user band(UB) unique to the boxes. */
        if(retry_flag)
        {
            /* Delay introduced in order to avoid collision between two user band sending command simultaneously.*/
            delay_in_os_ticks = (USHORT)((satcr_info->ub_info[satcr_info->lnb_parameter.satcr_no].user_band + 1) * INTER_USER_BAND_DELAY)/MILLI_SECS_PER_OS_TICKS;
            TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand: ","delay_in_os_ticks %d", delay_in_os_ticks));
            OSTimeDly( delay_in_os_ticks );
        }

        /*We are checking for CheckDiSEqC?SwitchMode after OSTimeDly,
        this need to be done to avoid a very edge case scenario...
        i.e. the LNB can be changed to Universal LNB before delay is over.*/
        is_satcr_mode = IsSwitchModeSATCR();
        if((is_satcr_mode)
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
            && (TRUE == XCIsXconnProdOnReqFE(satcr_info->xconnection, PDT_SATFRONTEND))
#endif /*ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY*/
            )
        {
            do
            {

                if(XCCheckTunerIDConnected(device_no, PDT_SATFRONTEND) == NOT_OK)
                {
                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand",
                                            "Frontend device %d does not exist", (int)device_no));
                    status = PARAMETER_ERROR;
                    break;
                }

                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand","request sat lock Ex params"));
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand","FeStatus.frequency = %u\n", satcr_info->modulation_parameters.frequency));
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand","FeStatus.symbolRate = %u", satcr_info->rate_parameters.symbol_rate));
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand","FeStatus.fec = %u", satcr_info->rate_parameters.code_rate));
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand","satcr_info->lnb_parameter.LNB_band = %u", satcr_info->lnb_parameter.LNB_band));
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand","satcr_info->lnb_parameter.Polarization = %u", satcr_info->lnb_parameter.Polarization));

                /* 0 - low band, 1 - High band */
                if(satcr_info->lnb_parameter.LNB_band == 0)
                {
                    if(satcr_info->lnb_parameter.Polarization == (UBYTE)VERTICAL)
                    {
                        lnb_number = 0;
                    }
                    else
                    {
                        lnb_number = 2;
                    }
                }
                else
                {
                    if(satcr_info->lnb_parameter.Polarization == (UBYTE)VERTICAL)
                    {
                        lnb_number = 1;
                    }
                    else
                    {
                        lnb_number = 3;
                    }
                }

                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand","satcr_info->lnb_parameter.Satellite_position = %u",satcr_info->lnb_parameter.Satellite_position));

                /*If Satellite position is 1, it is a request for the next transponder*/
                if(satcr_info->lnb_parameter.Satellite_position)
                {
                    lnb_number += 4;
                }

                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand","FeStatus.bank number = %u", lnb_number));
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand","FeStatus.band number = %u, band frq %u",
                                                                                    satcr_info->ub_info[satcr_info->lnb_parameter.satcr_no].user_band, satcr_info->ub_info[satcr_info->lnb_parameter.satcr_no].user_band_frequency));

                /*compress the frequency to be sent to the SATCR*/
                frequency = (satcr_info->ub_info[satcr_info->lnb_parameter.satcr_no].user_band_frequency + satcr_info->modulation_parameters.frequency)/1000;

                /* [receiver side] The tuning word calculated should be rounded off, [SATCR side] ensuring, this should
                not lead to enlarge the frequncy range in the signal acquisition sequence by unknown unpredictable rounding
                calculation effects.(expected drift should be within +/-2 MHz)  */
                /* CQ 796170: Core to apply Correction factor on calculating Tuning Frequency in SATCR connection */
                frequency = (frequency + 2) / 4;

                frequency -= 350;

                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand","frequency %d", frequency));

                frequency_hex = frequency & 0xFFF;

                diseqc_command[0] = (UBYTE)0xE0;  /*Framing byte*/
                diseqc_command[1] = 0x10;  /*Address byte*/
                diseqc_command[2] = 0x5A;  /*Command byte*/

                /*4th and 5th are data bytes*/

                /*------------------ 4th byte -------------------*/
                /*  7  |  6  |  5  |  4  |  3  |  2  |  1  |  0  */
                /*-----------------------------------------------*/
                /*     UB [2:0]    |    Bank [2:0]   | Freq [9:8]*/
                /*-----------------------------------------------*/

                diseqc_command[3] = (BYTE)(((satcr_info->ub_info[satcr_info->lnb_parameter.satcr_no].user_band & 0x7) << 5) |
                              ((lnb_number & 0x7) << 2) |
                              ((frequency_hex & 0x300) >> 8));

                /*Least significant 8 bits of frequency will be the 5th byte*/
                diseqc_command[4] = (BYTE)(frequency_hex & 0xFF);

                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand",
                                "DiSEqC data bytes 0x%X 0x%X", diseqc_command[3], diseqc_command[4]));
                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand",
                                "Time Delay configured td %d ta %d",CORE_SATCR_TD_MAX_VALUE, CORE_SATCR_TA_MAX_VALUE));

                /*SATCR Diseqc command is sent at a high voltage. It needs a delay of
                  15 ms after raising the voltage and before actually sending the command.
                  After sending the command, the voltage should be low.
                  Intermediate time to send a Diseqc command is 80 ms. And since the
                  sendDiseq() is non blocking, we are giving the delay here.
                */

                hdi_status = HDISetLnbPolarisationXt(SATELLITE, device_no, HORIZONTAL);
                if(hdi_status != OK)
                {
                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand",
                                        "Setting HORIZONTAL polarization FAILED %d", hdi_status));
                    status = NOT_OK;
                    break;
                }

                /* wait 20 ms after sending High voltage and then send SATCR command */
                OSTimeDly(CORE_SATCR_TD_MAX_VALUE);

                /*We are checking for CheckDiSEqC?SwitchMode after OSTimeDly,
                this need to be done to avoid a very edge case scenario...
                i.e. the LNB can be changed to Universal LNB before delay is over.*/
                is_satcr_mode = IsSwitchModeSATCR();
                if(is_satcr_mode == FALSE)
                {
                    status = NOT_OK;
                    break;
                }

                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand",
                                    "Sending HDISendDiseqcCommandXt dev %d",device_no));

                hdi_status = HDISendDiseqcCommandXt(device_no, 5, diseqc_command, NULL);
                if(hdi_status != OK)
                {
                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand",
                                                "Send Diseq command FAILED %d", hdi_status));
                    status = NOT_OK;
                    break;
                }

                /* need to reset the previously sent diseqc command as we sent SATCR command */
                if (diseqc10_switch_databyte[device_no] != 0 )
                {
                    diseqc10_switch_databyte[device_no] = 0;
                }

                /* wait 100 ms after sending SATCR command and then send Low voltage */
                OSTimeDly(CORE_SATCR_TA_MAX_VALUE);

                /*We are checking for CheckDiSEqC?SwitchMode after OSTimeDly,
                this need to be done to avoid a very edge case scenario...
                i.e. the LNB can be changed to Universal LNB before delay is over.*/
                is_satcr_mode = IsSwitchModeSATCR();
                if(is_satcr_mode == FALSE)
                {
                    status = NOT_OK;
                    break;
                }

                hdi_status = HDISetLnbPolarisationXt(SATELLITE, device_no, VERTICAL);
                if(hdi_status != OK)
                {
                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRCommand",
                                        "Setting VERTICAL polarization FAILED %d", hdi_status));
                    status = NOT_OK;
                    break;
                }
            }while(flag);
        }
        else
        {
            status = NOT_OK;
        }
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SendSATCRCommand", "ret stat %d",status));
    return (status);
}


/***************************************************************************
* Function Name  : ApplyCorrectionFactorToSatcrUBFreq
* Description    : Compensates userband frequency with all possible rounding
*                  in the tuning word calculation
*
* Parameters:    : [IN] SATCR_INFO *satcr_info
*
* Returns:       : freq_start  userband frequency compasated with all possible rounding
*                  in the tuning word calculation
****************************************************************************/
static ULONG ApplyCorrectionFactorToSatcrUBFreq(const SATCR_INFO *satcr_info)
{
    ULONG freq_start = 0;
    ULONG freq_ub = satcr_info->ub_info[satcr_info->lnb_parameter.satcr_no].user_band_frequency;
    ULONG freq_actual = satcr_info->modulation_parameters.frequency;
    ULONG tuning_word = 0;
    LONG correction = 0; /* signed variable */

    /* The correction applied to get the round off value(tuning word) also needs to be applied to the UB frequency.
    Hence the tuner(receiver) starts searching the signal at a frequency that compensates all possible
    rounding in the tuning word calculation.*/
    /* CQ 796170: Core to apply Correction factor on calculating Tuning Frequency in SATCR connection */

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ApplyCorrectionFactorToSatcrUBFreq", "before correction userband_frequency %d", freq_ub));
    /* As per new spec correction is not required */
    if(GetDiSEqCSwitchMode() == SWITCH_MODE_EN50607)
    {
        freq_start = freq_ub;
    }
    else
    {
        tuning_word = (freq_ub + freq_actual)/1000;
        tuning_word = ((tuning_word + 2)/ 4) - 350;

        /* correction can be 0 or +/-1 or +/-2 */
        correction = (LONG)(((((tuning_word + 350) * 4) * 1000) - freq_ub) - freq_actual);

        freq_start = (ULONG)((LONG)freq_ub + correction);
    }

    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ApplyCorrectionFactorToSatcrUBFreq", "correction %d  after correction userband_frequency %d", correction, freq_start));

    return freq_start;
}

/***************************************************************************
 Function Name  : HandleNonDiSEqcSATCRswitchPowerOffCommand
 Description    : Frames and sends the SATCR NonDiSEqC Power OFF command based on the
                        input user band
 Pre            : None
 Post           : None
 Parameters:    : device_no - device id of tuner forv which SATCR input is connected
                  user_band - user band info for which power off has to be done
                  retry_flag - deciding flag based on which delay will be
                  introduced if retry for sending SATRC Diseqc command is done.
 Returns:       : OK or NOT_OK
 ***************************************************************************/

STATUS HandleNonDiSEqcSATCRswitchPowerOffCommand(DEVICE_NO device_no, UBYTE user_band, BOOLEAN retry_flag)
{
    UBYTE            diseqc_command[5] = {0};
    HDI_STATUS      hdi_status = NOT_OK;
    STATUS          status = OK;
    BOOLEAN         flag = FALSE;
    BOOLEAN         is_satcr_mode = FALSE;
    USHORT      delay_in_os_ticks = 0;

    do
    {
        if(XCCheckTunerIDConnected(device_no, PDT_SATFRONTEND) == NOT_OK)
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitchPowerOffCommand",
                                    "Frontend device %d does not exist", (int)device_no));
            status = PARAMETER_ERROR;
            break;
        }

        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitchPowerOffCommand","user_band = %u\n", user_band));

        /* This is used so that if one box is used with Satcr/ if more than 1 boxes are used and they are requested to be
                powered off in different intervals, then introduction of delay is avoided.
                If only one box is used, then power off happens as expected. If more than one box is used, then in first call the
                collision happens, in second call delay will be introduced based on the user band(UB) unique to the boxes. */
        if(retry_flag)
        {
            /* Delay introduced in order to avoid collision between two box sending command simultaneously.*/
            if (satcr_ub_set_config != 0)
            {
                /* the legacy algorithm of UB_Num * 180ms delay calculation does not hold good for the 24 UB satcr type,
                * because 24 * 180 = 4.3 sec, which is huge delay on channel change time. so impl new delay algorithm.
                *if box having 8 tuner and satcr cap is 24 ub, then 24/8 = 3, so satcr_ub_set_config will have the value 1, 2, 3 & etc.,
                */
                delay_in_os_ticks = ((satcr_ub_set_config * INTER_USER_BAND_DELAY) / MILLI_SECS_PER_OS_TICKS);
            }
            else/* legacy algorithm */
            {
                delay_in_os_ticks = (USHORT)((user_band + 1) * INTER_USER_BAND_DELAY)/MILLI_SECS_PER_OS_TICKS;
            }
            TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitchPowerOffCommand: ","delay_in_os_ticks %d", delay_in_os_ticks));
            OSTimeDly( delay_in_os_ticks );
        }

        diseqc_command[0] = (UBYTE)0x70;  /*Framing byte*/

        /*2nd and 3rd are data bytes*/
        /*------------------ 2nd byte -------------------*/
        /*  7   |  6  |  5  |  4  |  3  |  2  |  1  |  0  */
        /*-----------------------------------------------*/
        /*      UB [4:0]                |  0  |  0  |  0 |*/
        /*-----------------------------------------------*/
        diseqc_command[1] = (BYTE)(user_band << 3);

        /*Least significant 8 bits of frequency will be the 3rd byte*/
        diseqc_command[2] = (BYTE)(0x00);
        diseqc_command[3] = (BYTE)(0x00);

        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitchPowerOffCommand","DiSEqC data bytes 0x%X 0x%X",diseqc_command[2], diseqc_command[3]));

        /*SATCR Diseqc command is sent at a high voltage. It needs a delay of
        15 ms after raising the voltage and before actually sending the command.
        After sending the command, the voltage should be low.
        Intermediate time to send a Diseqc command is 80 ms. And since the
        sendDiseq() is non blocking, we are giving the delay here.
        */
        hdi_status = HDISetLnbPolarisationXt(SATELLITE, device_no, HORIZONTAL);
        if(hdi_status != OK)
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitchPowerOffCommand",
                                "Setting HORIZONTAL polarization FAILED %d", hdi_status));
            status = NOT_OK;
            break;
        }

        /* wait 20 ms after sending High voltage and then send SATCR command */
        OSTimeDly(CORE_SATCR_TD_MAX_VALUE);
        /*We are checking for CheckDiSEqC?SwitchMode after OSTimeDly,
        this need to be done to avoid a very edge case scenario...
        i.e. the LNB can be changed to Universal LNB before delay is over.*/
        is_satcr_mode = IsSwitchModeSATCR();
        if(is_satcr_mode == FALSE)
        {
            status = NOT_OK;
            break;
        }
        hdi_status = HDISendDiseqcCommandXt(device_no, 4, diseqc_command, NULL);
        if(hdi_status != OK)
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitchPowerOffCommand",
                                    "Send Diseq command FAILED %d", hdi_status));
            status = NOT_OK;
            break;
        }

        /* need to reset the previously sent diseqc command as we sent SATCR command */
        if (diseqc10_switch_databyte[device_no] != 0 )
        {
            diseqc10_switch_databyte[device_no] = 0;
        }

        /* wait 100 ms after sending SATCR command and then send Low voltage */
        OSTimeDly(CORE_SATCR_TA_MAX_VALUE);
        /*We are checking for CheckDiSEqC?SwitchMode after OSTimeDly,
        this need to be done to avoid a very edge case scenario...
        i.e. the LNB can be changed to Universal LNB before delay is over.*/
        is_satcr_mode = IsSwitchModeSATCR();
        if(is_satcr_mode == FALSE)
        {
            status = NOT_OK;
            break;
        }
        hdi_status = HDISetLnbPolarisationXt(SATELLITE, device_no, VERTICAL);
        if(hdi_status != OK)
        {
            TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleNonDiSEqcSATCRswitchPowerOffCommand",
                                "Setting VERTICAL polarization FAILED %d", hdi_status));
            status = NOT_OK;
            break;
        }
    }
    while(flag);
    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleNonDiSEqcSATCRswitchPowerOffCommand", "ret stat %d",status));
    return (status);

}


/***************************************************************************
 Function Name  : SendSATCRPowerOffCommand
 Description    : Frames and sends the SATCR DiSEqC Power OFF command based on the
                        input user band
 Pre            : None
 Post           : None
 Parameters:    : device_no - device id of tuner forv which SATCR input is connected
                  user_band - user band info for which power off has to be done
                  retry_flag - deciding flag based on which delay will be
                  introduced if retry for sending SATRC Diseqc command is done.
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS SendSATCRPowerOffCommand(DEVICE_NO device_no, UBYTE user_band, BOOLEAN retry_flag)
{
    UBYTE            diseqc_command[5];
    HDI_STATUS      hdi_status = NOT_OK;
    STATUS          status = OK;
    BOOLEAN         flag = FALSE;
    USHORT          delay_in_os_ticks = 0;
    BOOLEAN         is_satcr_mode = FALSE;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"SendSATCRPowerOffCommand","Tuner Device No:%d, UB %d, retry_flag %d", device_no, user_band, retry_flag));

    if(GetDiSEqCSwitchMode() == SWITCH_MODE_EN50607)
    {
        status = HandleNonDiSEqcSATCRswitchPowerOffCommand(device_no, user_band,retry_flag);
    }
    else
    {
        /* This is used so that if one box is used with Satcr/ if more than 1 boxes are used and they are requested to be
                powered off in different intervals, then introduction of delay is avoided.
                If only one box is used, then power off happens as expected. If more than one box is used, then in first call the
                collision happens, in second call delay will be introduced based on the user band(UB) unique to the boxes. */
        if(retry_flag) /* retry should not happen immediately */
        {
            /* Delay introduced in order to avoid collision between two user band sending command simultaneously.*/
            delay_in_os_ticks = (USHORT)((user_band + 1) * INTER_USER_BAND_DELAY)/MILLI_SECS_PER_OS_TICKS;
            TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRPowerOffCommand: ","delay %d",delay_in_os_ticks));
            OSTimeDly( delay_in_os_ticks );
        }

        /*We are checking for CheckDiSEqC?SwitchMode after OSTimeDly,
        this need to be done to avoid a very edge case scenario...
        i.e. the LNB can be changed to Universal LNB before delay is over.*/
        is_satcr_mode = IsSwitchModeSATCR();

        if(is_satcr_mode)
        {
            do
            {
                if(XCCheckTunerIDConnected(device_no, PDT_SATFRONTEND) == NOT_OK)
                {
                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRPowerOffCommand",
                                            "Frontend device %d does not exist", (int)device_no));
                    status = PARAMETER_ERROR;
                    break;
                }

                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRPowerOffCommand","user_band = %u\n", user_band));

                diseqc_command[0] = (UBYTE)0xE0;  /*Framing byte*/
                diseqc_command[1] = 0x10;  /*Address byte*/
                diseqc_command[2] = 0x5A;  /*Command byte*/

                /*4th and 5th are data bytes*/

                /*------------------ 4th byte -------------------*/
                /*  7  |  6  |  5  |  4  |  3  |  2  |  1  |  0  */
                /*-----------------------------------------------*/
                /*     UB [2:0]    |  0  |  0  | 0  |  0   | 0   */
                /*-----------------------------------------------*/
                /* UB[2:0] bits selects the UserBand(UB)  slot that must be turnes OFF. */

                diseqc_command[3] = (BYTE)(user_band << 5);

                /*Least significant 8 bits of frequency will be the 5th byte*/
                diseqc_command[4] = (BYTE)(0x00);

                TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRPowerOffCommand","DiSEqC data bytes 0x%X 0x%X",diseqc_command[3], diseqc_command[4]));

                /*SATCR Diseqc command is sent at a high voltage. It needs a delay of
                15 ms after raising the voltage and before actually sending the command.
                After sending the command, the voltage should be low.
                Intermediate time to send a Diseqc command is 80 ms. And since the
                sendDiseq() is non blocking, we are giving the delay here.
                */
                hdi_status = HDISetLnbPolarisationXt(SATELLITE, device_no, HORIZONTAL);
                if(hdi_status != OK)
                {
                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRPowerOffCommand",
                                        "Setting HORIZONTAL polarization FAILED %d", hdi_status));
                    status = NOT_OK;
                    break;
                }

                /* wait 20 ms after sending High voltage and then send SATCR command */
                OSTimeDly(CORE_SATCR_TD_MAX_VALUE);
                /*We are checking for CheckDiSEqC?SwitchMode after OSTimeDly,
                this need to be done to avoid a very edge case scenario...
                i.e. the LNB can be changed to Universal LNB before delay is over.*/
                is_satcr_mode = IsSwitchModeSATCR();
                if(is_satcr_mode == FALSE)
                {
                    status = NOT_OK;
                    break;
                }

                hdi_status = HDISendDiseqcCommandXt(device_no, 5, diseqc_command, NULL);

                if(hdi_status != OK)
                {
                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRPowerOffCommand",
                                            "Send Diseq command FAILED %d", hdi_status));
                    status = NOT_OK;
                    break;
                }

                /* need to reset the previously sent diseqc command as we sent SATCR command */
                if (diseqc10_switch_databyte[device_no] != 0 )
                {
                    diseqc10_switch_databyte[device_no] = 0;
                }

                /* wait 100 ms after sending SATCR command and then send Low voltage */
                OSTimeDly(CORE_SATCR_TA_MAX_VALUE);
                /*We are checking for CheckDiSEqC?SwitchMode after OSTimeDly,
                this need to be done to avoid a very edge case scenario...
                i.e. the LNB can be changed to Universal LNB before delay is over.*/
                is_satcr_mode = IsSwitchModeSATCR();
                if(is_satcr_mode == FALSE)
                {
                    status = NOT_OK;
                    break;
                }

                hdi_status = HDISetLnbPolarisationXt(SATELLITE, device_no, VERTICAL);
                if(hdi_status != OK)
                {
                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendSATCRPowerOffCommand",
                                        "Setting VERTICAL polarization FAILED %d", hdi_status));
                    status = NOT_OK;
                    break;
                }
            }
            while(flag);
        }
        else
        {
            status = NOT_OK;
        }

    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SendSATCRPowerOffCommand", "ret stat %d",status));
    return (status);
}


/***************************************************************************
 Function Name  : CoreRequestSendLockForNewTS
 Description    : Request tuning to new TS by calling SATCR diseqc command
 Pre            : none
 Post           : None
 Parameters:    : payload - payload to be passed for locking.
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS CoreRequestSendLockForNewTS(void *payload)
{
    CORE_CONNECTION         *pccon = NULL;
    MODULATION_PARAMS       modulation = {0};
    MODULATION_PARAMS_EX    modulation_ex = {SAT_DVB_S};
    SATCR_INFO              *ptr_satcr_lnb_info = NULL;
    HDI_STATUS              hdi_status = NOT_OK;
    STATUS                  status = NOT_OK;
    ULONG                   freq_ub = 0;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"CoreRequestSendLockForNewTS","Entered"));

    if (XCGetCoreConnection((((HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT *)payload)->xconnection), &pccon) == OK)
    {
        if (pccon->pprod != NULL)
        {
            ptr_satcr_lnb_info = GetSatCRDeviceInfo(pccon->pprod->prod_device.dev_no);

            if(ptr_satcr_lnb_info != NULL)
            {
                /*Check if any of the timers are alive for the given tuner device. If yes, make them invalid */
                if ( INVALID_TIMER_ID != ptr_satcr_lnb_info->timer_id_power_off )
                {
                    (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_power_off);
                    ptr_satcr_lnb_info->timer_id_power_off = INVALID_TIMER_ID;
                }

                if(ptr_satcr_lnb_info->timer_id_lock != INVALID_TIMER_ID)
                {
                    (void)TimerClearTimerEx(OSGetTaskID(), ptr_satcr_lnb_info->timer_id_lock);
                    ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID;
                }


                status = SendSATCRCommand(ptr_satcr_lnb_info, FALSE, pccon->pprod->prod_device.dev_no);

                /* Call HDIRequestSatLockXtEx only if SendSATCRCommand passes */
                if(status == OK)
                {
                    freq_ub = ApplyCorrectionFactorToSatcrUBFreq(ptr_satcr_lnb_info);

                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreRequestSendLockForNewTS", "userband_frequency %d", freq_ub));

                    if (ptr_satcr_lnb_info->frontend_caps & XC_FRONTEND_DVB_S2)
                    {
                        memcpy(&(modulation_ex), &(ptr_satcr_lnb_info->modulation_parameters), sizeof(modulation_ex));
                        modulation_ex.frequency = freq_ub;

                        hdi_status = HDIRequestSatLockXtEx(pccon->pprod->prod_device.dev_no, &(modulation_ex), &ptr_satcr_lnb_info->rate_parameters);
                        TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreRequestSendLockForNewTS","SATCR - HDIRequestSatLockXtEx return status %d", hdi_status));
                    }
                    else
                    {
                        modulation.modulation = ptr_satcr_lnb_info->modulation_parameters.modulation;
                        modulation.frequency = freq_ub;

                        hdi_status = HDIRequestSatLockXt(pccon->pprod->prod_device.dev_no, &modulation, &ptr_satcr_lnb_info->rate_parameters );
                        TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreRequestSendLockForNewTS","SATCR - HDIRequestSatLockXt return status %d", hdi_status));
                    }
                }

                if(hdi_status == OK)
                {
                    status = TimerSetTimerEx(&(ptr_satcr_lnb_info->timer_id_lock), SATCR_TUNE_REQ_TIMER_DLY, SATCR_EV_QUEUE,
                                SATCR_TASK, OSGetTaskID(), SATCR_EV_TIMER_RETRY_TUNE_REQUEST);

                    if(status != OK)
                    {
                        ptr_satcr_lnb_info->timer_id_lock = INVALID_TIMER_ID; /* ie timer set and running */
                        TUNE_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"CoreRequestSendLockForNewTS",
                                                                    "TimerSetTimerEx FAILED ret stat %d",status));
                    }
                }
                else
                {
                    TUNE_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"CoreRequestSendLockForNewTS",
                                                            "HDIRequestSatLockXt() ret stat %d", hdi_status));
                }
            }
        }
    }
    else
    {
        TUNE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreRequestSendLockForNewTS:"," XCGetCoreConnection returns NOT_OK "));
    }

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CoreRequestSendLockForNewTS", "ret stat %d",status));
    return (status);
    }

/***************************************************************************
 Function Name  : CorePostSignalLockedToSVM
 Description    : Core informs SVM about front end being locked to
                  requested TS
 Pre            : payload
 Post           : None
 Parameters:    : payload - payload to be passed for locking.
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS CorePostSignalLockedToSVM(void  *payload)
{
    STATUS    status = NOT_OK;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"CorePostSignalLockedToSVM","Entered"));

    status = OSQEasyPost(payload,
                sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT),
                SVM_EV_QUEUE,
                SATCR_TASK,
                SVM_TASK,
                HDI_EV_SAT_FRONT_END_LOCKED_XT);

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CorePostSignalLockedToSVM", "ret stat %d",status));
    return (status);
}

/***************************************************************************
 Function Name  : CorePostSignalNotLockedToSVM
 Description    : Core informs SVM about front end not being locked to
                  requested TS
 Pre            : payload
 Post           : None
 Parameters:    : xconnection - notify SVM of the not locked xconn.
 Returns:       : OK or NOT_OK
 ***************************************************************************/
STATUS CorePostSignalNotLockedToSVM(XCONNECTION xconnection, XCONNECTION_HANDLE xconn_handle)
{
    HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT payload;
    STATUS                             status = NOT_OK;

    TUNE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"CorePostSignalNotLockedToSVM","Entered xconn %d xconn_handle %lu",xconnection, xconn_handle));


    payload.xconnection = xconnection;
    payload.xconn_handle = xconn_handle;

    status = OSQEasyPost((void *) &payload,
                sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT),
                SVM_EV_QUEUE,
                SATCR_TASK,
                SVM_TASK,
                HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT);

    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CorePostSignalNotLockedToSVM", "ret stat %d", status));

    return (status);
}

/***************************************************************************
 Function Name  : SATCRTask
 Description    : SATCR Task
 Pre            : None
 Post           : None
 Parameters:    : pdata
 Returns:       : None
 ***************************************************************************/
void SATCRTask(void *pdata)
{
    OSMsg *msg;
    UBYTE err;
    void *payload;
    SATCR_PL_SYNC_RETURN  sync_return = {NOT_OK};

    OSSemPend(task_sync_sem, 0, &err);

    pdata   = pdata;    /* Added to remove Lint warnings */

    OSSemPost(task_sync_sem);

    for (;;)
    {
        msg = OSQPend(SATCR_EV_QUEUE, 0, &err);
        payload = msg->msg_pl;

        switch (msg->msg_ev)
        {
            case HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT:
                ProcessFrontEndNotLockedEvent(payload);
                break;

            case HDI_EV_SAT_FRONT_END_LOCKED_XT:
                ProcessFrontEndLockedEvent(payload);
                break;

            case SATCR_EV_TIMER_RETRY_TUNE_REQUEST:
                ProcessRetryElapsedTuneRequestTimer(payload);
                break;

            case SATCR_EV_TIMER_RETRY_POWER_OFF:
                ProcessRetryElapsedPowerOffTimer(payload);
                break;

            case SATCR_EV_SDT_RETRY_TUNE_REQUEST:
                ProcessRetrySDTLockRequest(payload);
                break;

            case SATCR_EV_NEW_TS_THIRD_PARTY_TUNE_REQUEST:
                sync_return.status = ProcessCoreRequestSATCRThirdPartyTSLock(payload);
                break;

            case SATCR_EV_NEW_HOME_TS_TUNE_REQUEST:
                sync_return.status = ProcessCoreRequestHomeTSLock(payload);
                break;

            case SATCR_EV_STEP_SCAN_STATE_CHANGED:
                satcr_step_scan_running   = ((SATCR_PL_STEP_SCAN_STATE_CHANGED *)payload)->step_scan_running;
                break;

            case SATCR_EV_XCONNECTION_DESTROYED:
                sync_return.status = ProcessTimersOnXconnDestroyed(payload);
                break;

            case SATCR_EV_SET_USER_BAND_INFO:
                sync_return.status = ProcessSetSatCRUserBandInfo(payload);
                break;

            case SATCR_EV_SET_DISEQC_MODE:    /*CQ968212*/
                ProcessSetDiSEqCSwitchMode();
                break;

            /* applicable only if the SATCR switch mode set to SWITCH_MODE_EN50607*/
            case SATCR_EV_UB_CONFIG_SET:
                if(satcr_ub_set_config != ((SATCR_PL_UB_CONFIG_SET *)payload)->ub_set_used)
                {
                    satcr_ub_set_config = ((SATCR_PL_UB_CONFIG_SET *)payload)->ub_set_used;
                    TUNE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SATCRTask", "SATCR_EV_UB_CONFIG_SET %u", satcr_ub_set_config));
                }
                break;

            default:
                break;
        }

        if (msg->mailbox)
        {
            OSSyncResponse(&sync_return, sizeof(sync_return), msg->mailbox, SATCR_TASK, SVM_TASK, SATCR_EV_SYNC_RETURN, msg->mb_count);
        }

        OSFreeMsgBuffer(msg);
    }
}

/***************************************************************************
 *  Function Name  : ProcessSetDiSEqCSwitchMode
 *  Description    :
 *  Parameters:    : void
 *  Returns:       :
 ***************************************************************************/
STATUS ProcessSetDiSEqCSwitchMode (void)
{
    SATCR_INFO  *satcr_info = f_satcr_lnb_info;
    SATCR_INFO  *end_satcr_info = f_satcr_lnb_info + XC_MAX_NUM_PRODUCERS;

    /*remove timers*/
    for (; satcr_info < end_satcr_info;  satcr_info++)
    {
        if(satcr_info->timer_id_lock != INVALID_TIMER_ID)
        {
            (void)TimerClearTimerEx(OSGetTaskID(), satcr_info->timer_id_lock);
            satcr_info->timer_id_lock = INVALID_TIMER_ID;
        }
        if(satcr_info->timer_id_power_off != INVALID_TIMER_ID)
        {
            (void)TimerClearTimerEx(OSGetTaskID(), satcr_info->timer_id_power_off);
            satcr_info->timer_id_power_off = INVALID_TIMER_ID;
        }
    }

    return OK;
}

/***************************************************************************
 *  Function Name  : CheckForSATCRRetry
 *  Description    : Checks whether the STB is in SATCR mode.
 *  Parameters:    : void
 *  Returns:       : BOOLEAN
 ***************************************************************************/
BOOLEAN IsSwitchModeSATCR(void)
{
    return (BOOLEAN)((SWITCH_MODE_SATCR == GetDiSEqCSwitchMode())
        || (SWITCH_MODE_EN50607 == GetDiSEqCSwitchMode()));
}

/*******************************************************************************
 *
 *  Function Name : SATCR_IsStepScanSearching
 *  Description   : Checks whether step scan is active.
 *
 *  Parameters    : none
 *  Returns       : TRUE / FALSE
 *
 ******************************************************************************/

BOOLEAN SATCR_IsStepScanSearching(void)
{
    /* evaluate if we are currently doin step searching */
    return satcr_step_scan_running;
}

/*******************************************************************************
 *
 *  Function Name : RetrySATCRRequest
 *  Description   : This functios posts an event to SATCR task for retrying
 *                  when the requested Home TS reference doesnt match with the
 *                  one in the SDTA.
 *  Parameters    : xconn
 *  Changes       : None.
 *  Returns       : Status
 *
 ******************************************************************************/
STATUS RetrySATCRRequest(XCONNECTION xconn)
{
    SATCR_PL_SDT_RETRY_TUNE_REQUEST sdta_pld = {0};
    STATUS status = NOT_OK;

    sdta_pld.xconnection = xconn;
    status = OSQEasyPost(&sdta_pld, sizeof(SATCR_PL_SDT_RETRY_TUNE_REQUEST), SATCR_EV_QUEUE, DBM_TASK, SATCR_TASK, SATCR_EV_SDT_RETRY_TUNE_REQUEST);

    if(status != OK)
    {
        TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrySATCRRequest", " - posting to SATCR task failed status %d", status));
    }
    return status;
}


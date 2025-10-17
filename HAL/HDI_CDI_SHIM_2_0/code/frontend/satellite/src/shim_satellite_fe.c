/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_satellite_fe.c   
*  Author               :  
*  Originated          :  1/10/2008
*
*  Description         :  Implementation of Satellite Front end module
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:                                    $
*  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Oct 1 2008 19:09:29   $
*******************************************************************************/
/*
CQ=>ULive00621527: SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00654632: Shim 1.0 Changes related to satellite front end needs to be ported to Shim 2.0 - Version 1.18
CQ=>ULive00654614: DVB-S to DVB S2 black Screen issue - v1.18 
CQ=>ULive00654978: Video Freeze when the there is Signal Loss - v1.19 
CQ=>ULive00682822: Stub function for HDISHIM_SetSatSingleRFInletMode needs to be added - V1.30 
CQ=>ULive00688926-CLONE of 680427: [HDDVR] Only one tuner active in Sat CR mode 1.42
CQ=>ULive00688926-CLONE of 680427: [HDDVR] Only one tuner active in Sat CR mode 1.43
CQ=>ULive00782599-shim is posting incorrect tuner status to core (Clone of ULive00773776 ) v1.59
CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59
CQ=>ULive00782599-shim is posting incorrect tuner status to core (Clone of ULive00773776 ) v1.59
CQ=> ULive00770980-[GET LIVE][ON]Signal not recovered on connecting RF back. v1.60
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive00878268->Defer the posting of UNLOCK event to core by 2 Second for satellite frontend (Clone of ULive00690927 ) v1.83,v1.84
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00797577- CLONE of 770887: Dual mode (cable and ATSC Terrestrial) tuner Implementation v1.90
CQ=>ULive00889288- CLONE of 877315: [Onsite]- Find option not working as expected, when STB connected to direct Nilesat Feed V1.90
CQ=>ULive01108573 - Viewport ,DENC configuration and tuner lock changes as per STBS requirement v2.25
CQ=>ULive01288819 - CLONE of 1258601: CLONE of 1113720: Intermittently momentary AV drop is seen on few service after initial tu ... CI_226_v2.98
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234,v3.13_CI_242
CQ=>ULive01471346 - Led activate/deactivate on signal lock/unlock. CI_265
CQ=>Ulive01462600 - ABSS Tuner support to CHINA DTH, vCI_277
CQ=>ULive01151318 - DVBS2 Tuner 8PSK Modulation and FECs - CI_285
CQ=> ULive01506916-SatCR  No signal on channel zap in SatCR collision CI_317
CQ=>ULive01736267 - Not locked status update to tuner to notify fresh tune request CI_0364
CQ=>ULive01739822 - reset LNB when switching from single inlet RF mode(loop through) to normal mode without rebooting  (clone:ULive01736500) - CI_370
CQ=>ULive01486621-Initial changes to support for NSR support CI_403
CQ=>ULive01918827 - Using this CQ to remove unwanted code
CQ=>ULive02084122 - Fixing the issues found for  tuner and demux caps refactoring CI_469
CQ=>ULive02068559  - Genie Tool Support: For (IR & FP) Keys and Front End Support (SAT) CI_479
CQ=>ULive01929851 - karaoke -When there is a signal loss, SHIM needs to send new notification to core CI_485
CQ=>ULive02380415-[Genie] Genie Changes for simulating device-unconnected status on stb boot-up

*/
#include "shim_fe_inc.h"
#include "shim_satellite_fe_inc.h"
#ifdef STBS
#include "ucos.h"
#endif /*STBS*/
#include "hdishim_pvr.h"
#include "hdishim_av.h"
#include "hdishim_demux.h"


/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
#ifdef SAT_FRONTEND_SUPPORTED
SHIM_SATELLITE_FE_STATUS gSATFE;
#ifdef SHIM_CONFIG_SINGLE_RF_LNB
static BOOLEAN g_SHIM_IsSingleRFInletMode = false;
#endif
extern OS_EVENT *g_SHIM_tuner_sync_sem;
extern OS_EVENT *g_SHIM_tuner_sem;
extern unsigned long gTotalSatTuners;
extern unsigned long gTotalTuners;
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
extern TYPE_MAP typeMap[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
#else
extern SHIM_RF_FRONTEND gTunerInfo[];
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
#endif

#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
#include "shim_usrio_priv.h"
extern OS_EVENT *irkey_sem;
bool g_fe_locked = FALSE; /*used to know if satellite locked is a success or not*/ 
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/

extern int gtunerWriteFifoFd; /* write fd of the FIFO for notifying the Hybrid task */

extern bool isgenie; 

#ifdef SHIM_GENIE_TOOL_SUPPORT
extern bool isgenie_RF_CONNECT;
#endif
/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
#ifdef SAT_FRONTEND_SUPPORTED
static HDI_STATUS    SHIMRequestSatLockXt(DEVICE_NO device_no,
                      MODULATION_PARAMS *modulation_p,
                      RATE_PARAMS    *rate_p);
#endif /* SAT_FRONTEND_SUPPORTED */

HDI_STATUS SHIMRequestSatLockXtEx(DEVICE_NO device_no,
                  MODULATION_PARAMS_EX *modulation_p,
                  RATE_PARAMS *rate_p);

#ifdef SAT_FRONTEND_SUPPORTED
static HDI_STATUS SHIMCDIToHDIRolloffFactors(uint8_t rollOff_cdi ,SAT_ROLLOFF_CAPS  *rolloff_hdi );
static HDI_STATUS SHIMCDIToHDIModulations(TunerModulation modulation_cdi ,SAT_MODULATION_CAPS *modultaion_hdi);
static HDI_STATUS SHIMHDIToCDIModulation(SAT_MODULATION hdi_modulation ,TunerModulation *cdi_modulation_p);
static HDI_STATUS SHIMCheckValidModulationandFECRates(uint32_t cdifec,SAT_MODULATION hdi_modulation);
#ifdef SHIM_CONFIG_ABS_SUPPORT
static HDI_STATUS SHIMHDIToCDIModulation_ABSS(SAT_MODULATION hdi_modulation , uint32_t *cdi_modulation_p);
#endif
static HDI_STATUS SHIMHDIToCDIInversion(SAT_MODULATION  hdi_inversion,uint8_t *cdi_inversion);
static HDI_STATUS SHIMHDIToCDIRollOffFactor(ROLLOFF_FACTORS hdi_rollOff,uint8_t *cdi_rollOff);

uint32_t SHIMHdiToCdiFEC(FEC_RATES hdifec);
FEC_RATES SHIMCdiToHdiFEC(uint32_t cdifec);
uint8_t SHIMHdiToCdiPolarization(POLARISATION hdipolarization);

#ifdef SHIM_NO_CODE
static uint8_t SHIMHdiToCdiModulation(SAT_MODULATION hdimodulation);
#endif

void SHIMUpdateSatCRLockStatus();
bool SHIMValidateRollOffFactor(ROLLOFF_FACTORS rolloff,DEVICE_NO device_no);
void SHIMGetTunerStatus(int device_no);
void SatFrontEndHandle(struct pollfd *pollfds, int pollval, int *satPollTimeOut);
void SHIMSatFrontEndTask(void *pdata);
void SHIMSendDiseqCommandOnSignalLoss(void);

HDI_STATUS SHIMRestartSatTunerDevices(void); 
HDI_STATUS SHIMAttachSatTunersToSingleInlet(void); 
extern OS_STATUS SHIM_TunerOSQPostToCore(ULONG event, void *payload, USHORT payload_size);

#if 0 /*ADAPT_SHIM_2_HDI_4_0*/
extern HDI_STATUS    SHIMSendDiseqcCommandXt(DEVICE_NO device_no,
                    USHORT command_len,
                    const BYTE *command,
                    TAG tag);
#else
extern HDI_STATUS    SHIMSendDiseqcCommandXt(DEVICE_NO device_no,
                    USHORT command_len,
                    const UBYTE *command,
                    TAG tag);
#endif

extern HDI_STATUS SHIMAttachLNBInNormalMode(void);
extern void SHIMRestartLnbDevices(void);
#endif

/* Group all the LOCK events */
#define SHIM_LOCK_EVENTS (TUNER_EVENT_CARRIER_LOCKED | TUNER_EVENT_DEMOD_LOCKED  | TUNER_EVENT_SYNC_LOCKED)
/* Group all the UNLOCK events */
#define SHIM_UNLOCK_EVENTS   (TUNER_EVENT_CARRIER_UNLOCKED | TUNER_EVENT_DEMOD_UNLOCKED | TUNER_EVENT_SYNC_UNLOCKED)

/* return bitmasks corresponding to Lock events */
#define HAS_UNLOCK_EVENTS(events)  ((events) & SHIM_UNLOCK_EVENTS)
/* return bitmasks corresponding to Unlock events */
#define HAS_LOCK_EVENTS(events)  ((events) & SHIM_LOCK_EVENTS)

#define DVBS2_QPSK_FEC (TUNER_FEC_1_4 | TUNER_FEC_1_3 | TUNER_FEC_2_5 | TUNER_FEC_1_2 |  TUNER_FEC_3_5 | TUNER_FEC_2_3 | TUNER_FEC_3_4 | TUNER_FEC_4_5 | TUNER_FEC_5_6 | TUNER_FEC_8_9 | TUNER_FEC_9_10)
#define DVBS2_8PSK_FEC (TUNER_FEC_3_5 | TUNER_FEC_2_3 | TUNER_FEC_3_4 | TUNER_FEC_5_6 | TUNER_FEC_8_9 |  TUNER_FEC_9_10)
#define DVBS2_16APSK_FEC  (TUNER_FEC_2_3 | TUNER_FEC_3_4 | TUNER_FEC_4_5 | TUNER_FEC_5_6 | TUNER_FEC_8_9 | TUNER_FEC_9_10)
#define DVBS2_32APSK_FEC  (TUNER_FEC_3_4 | TUNER_FEC_4_5 | TUNER_FEC_5_6 | TUNER_FEC_8_9 | TUNER_FEC_9_10)       

#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING
extern UBYTE  SHIM_FindMinimumTimeOutPeriodOfSameFrontEnd(FRONTEND_TYPE frontendType);
#endif
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
extern SHIM_RF_FRONTEND gTunerInfo[];
#endif
HDI_STATUS HDISHIM_SetSatSingleRFInletMode(BOOLEAN bSingleRFInletModeFlag);

extern HDI_STATUS HDISHIMSetXconnHandle(PRODUCER_DEV_TYPE device_type,DEVICE_NO device_no, XCONNECTION xconn, XCONNECTION_HANDLE xconn_handle);
extern XCONNECTION_HANDLE HDISHIMGetXconnHandle(PRODUCER_DEV_TYPE device_type, DEVICE_NO device_no, XCONNECTION xconn);
extern HDI_STATUS HDISHIMReSetXconnHandle(PRODUCER_DEV_TYPE device_type, DEVICE_NO device_no, XCONNECTION xconn);

/******************************************************************************
 * Function:      HDISetSatFreqSearchRange()
 * Inputs:        upper_bound    :    upper signal search boundary.
 *                lower_bound    :    lower signal serach boundary
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function sets the upper and lower limit of signal search
 ******************************************************************************/
#ifdef ADAPT_SHIM_2_HDI_4_0
HDI_STATUS    HDISetSatFreqSearchRange(USHORT upper_bound, USHORT lower_bound)
#else
HDI_STATUS    HDISetSatFreqSearchRange(ULONG upper_bound, ULONG lower_bound)
#endif
{
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Returning FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
}

#ifdef SAT_FRONTEND_SUPPORTED
/******************************************************************************
 * Function:      SHIMRequestSatLockXt()
 * Inputs:        device_no       : satellite front device number.
 *                modulation_p : structure contains L-band freq and modulation
 *                rate_p       : structure containing symbol and FEC rate
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function allows a satellite front end module to lock to a 
 *               satellite signal with the parameters passed.
 ******************************************************************************/
HDI_STATUS    SHIMRequestSatLockXt(DEVICE_NO device_no,
        MODULATION_PARAMS *modulation_p,
        RATE_PARAMS    *rate_p)
{
    SHIM_SAT_TUNER_DEVICE    *pSatDev = NULL;
    TunerTune        TuneParams;
#ifndef SHIM_CONFIG_ABS_SUPPORT
    TunerCaps        *tuner_caps = NULL;
#endif

#ifndef SHIM_CONFIG_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG   
    int xconnection_index=0;
    HDI_PL_SAT_FRONT_END_LOCKED_XT   pLocked;
#endif/*SHIM_CONFIG_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG*/

#ifdef SHIM_CONFIG_ABS_SUPPORT
    TunerCapsABSS       *tuner_caps_abss = NULL;
    TunerTuneABSS       TuneParamABSS;
    HDI_STATUS retVal = OK;
#endif /* SHIM_CONFIG_ABS_SUPPORT */

#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
    char buffer[NOTIFY_FD_BUFFER_SIZE]={0};
#endif

#ifdef STBS
        ULONG ulSecs = 0;
        ULONG ulNSecs = 0;
        int iRetVal = 0;
#endif/*STBS*/
#ifdef SHIM_GENIE_TOOL_SUPPORT
        HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT  pNotLocked;
#endif
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Tuner Device No: %d Freq : %d, Modulation : %d, SymbolRate  :%d, FEC  : %d",device_no,modulation_p->frequency,modulation_p->modulation,rate_p->symbol_rate,rate_p->code_rate);

    if (FALSE == SHIM_IsDeviceInserted(device_no, SATELLITE))
    {
        return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
    }

    memset(&TuneParams,0,sizeof(TunerTune));
    
#ifdef SHIM_CONFIG_ABS_SUPPORT
    TuneParams.u.reserved = &TuneParamABSS;
#endif /* SHIM_CONFIG_ABS_SUPPORT */

    /* Verify if a valid device number has been passed */    
    if(device_no >= (DEVICE_NO)gTotalSatTuners)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Device %d does not exist.",(int)device_no);
        return HARDWARE_RESTRICTION;
    }

    /* Validate the input parameters */
    if(modulation_p == NULL || rate_p == NULL)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error");
        return (PARAMETER_ERROR);
    }

    pSatDev = &gSATFE.TunerDevice[device_no];

#ifdef SHIM_CONFIG_ABS_SUPPORT               
        /* Check if the params are same as previously passed values */
        if( (SAT_FRONT_END_LOCKED  ==  gSATFE.TunerDevice[device_no].lock_status)
                && (gSATFE.TunerDevice[device_no].abss_modulation.frequency == modulation_p->frequency)
                && (gSATFE.TunerDevice[device_no].abss_modulation.modulation == modulation_p->modulation)
                && (gSATFE.TunerDevice[device_no].rate.symbol_rate == rate_p->symbol_rate)
                && (gSATFE.TunerDevice[device_no].rate.code_rate == rate_p->code_rate)                        
                && (gSATFE.TunerDevice[device_no].ConfiguredMode== TUNER_MODE_ABS_S))
        {
            /* Inform LOCKED status for all the XConn's shared by the tuner device */
            for(xconnection_index=0;xconnection_index < gSATFE.TunerDevice[device_no].num_shares;xconnection_index++)
            {
#ifdef SHIM_GENIE_TOOL_SUPPORT
                if (!isgenie_RF_CONNECT)
                {
                    pNotLocked.xconnection = gSATFE.TunerDevice[device_no].xconnection[xconnection_index];
                    pNotLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, pNotLocked.xconnection);
                    pNotLocked.sat_lock_failure_reason = SAT_NO_SIGNAL;
                    SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, &pNotLocked,
                                            (USHORT)sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT)); 
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Tuner is locked already, but doing NOT_LOCKED core notification for Xconnection %d as genie RF not connected",
                              pNotLocked.xconnection);
                }
                else
#endif
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Since Parameter is same notifying the core LOCKED status ");
                    pLocked.xconnection = gSATFE.TunerDevice[device_no].xconnection[xconnection_index];
                    pLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, pLocked.xconnection);
                    pLocked.locked_rate = gSATFE.TunerDevice[device_no].rate.rate_params_index;
                    SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_LOCKED_XT, &pLocked,
                                            (USHORT)sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));
                }
            }
#ifndef STBS
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
            pSatDev->requestTimeInMSec = OSTimeGetInMilliSecs();
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTimeInMSec[%lu]", pSatDev->requestTimeInMSec);
#else
            pSatDev->requestTime = time(NULL);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTime[%lu]", pSatDev->requestTime);
#endif 
#endif 
        }
        else
        {
            /* Verify if the tuner device was activated by calling HDIActivateRfFrontEndXt */            
            if(!pSatDev->in_use)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Attempt to tune device_no %d before it is Activated ", (int)device_no);
                return NO_XCONNECTION;
            }

            tuner_caps_abss = &gSATFE.TunerDevice[device_no].abss_tuner_caps;

            /* Verify the parameters */
                
            if((modulation_p->frequency < tuner_caps_abss->frequencyMin) ||
                    (modulation_p->frequency > tuner_caps_abss->frequencyMax))
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error: frequency = %d ",modulation_p->frequency);
                return HARDWARE_RESTRICTION;
            }
    
            if((rate_p->symbol_rate*CDI_SYMBOL_RATE_CONVERSION_FACTOR < tuner_caps_abss->symbolRateMin) ||
                    (rate_p->symbol_rate*CDI_SYMBOL_RATE_CONVERSION_FACTOR > tuner_caps_abss->symbolRateMax))
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error: symbol_rate = %d ",rate_p->symbol_rate);
                return HARDWARE_RESTRICTION;
            }
    
            if(modulation_p->modulation > QPSK_SPECT_INV)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Parameter error: modulation is wrong %d",modulation_p->modulation);
                //return HARDWARE_RESTRICTION;
            }

            if((rate_p->code_rate < FEC_1_2) || (rate_p->code_rate > FEC_NONE))
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error: FEC = %d ",rate_p->code_rate);
                return PARAMETER_ERROR;
            }

            /* As we are about to tune the tuner, set the lock_status for the device as NOT_LOCKED */
            /* This lock status will be updated to LOCKED in SHIMSatFrontEndTask, if the driver is locked */
            pSatDev->lock_status = SAT_FRONT_END_NOT_LOCKED;
            pSatDev->lock_requested = TRUE;
#ifdef ISSUE_DISEQC_ON_SIGNAL_LOSS 
            pSatDev->bTunerParamsSet = TRUE;
#endif

            /* Store the timestamp when the request is made */ 
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
        pSatDev->requestTimeInMSec = OSTimeGetInMilliSecs();
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTimeInMSec[%lu]", pSatDev->requestTimeInMSec);
#else
            pSatDev->requestTime = time(NULL);
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTime[%lu]", pSatDev->requestTime);
#endif

            memcpy(&(pSatDev->abss_modulation), modulation_p, sizeof(MODULATION_PARAMS_EX));
            memcpy(&(pSatDev->rate), rate_p, sizeof(RATE_PARAMS));

            TuneParams.mode = TUNER_MODE_ABS_S;
                
            ((TunerTuneABSS *)TuneParams.u.reserved)->frequency = (uint32_t)modulation_p->frequency;          
            ((TunerTuneABSS *)TuneParams.u.reserved)->symbolRate = (uint32_t)rate_p->symbol_rate*CDI_SYMBOL_RATE_CONVERSION_FACTOR; /*convert to Sym/s */

            retVal = SHIMHDIToCDIModulation_ABSS(modulation_p->modulation,&(((TunerTuneABSS *)TuneParams.u.reserved)->modulation));
            if(NOT_OK == retVal)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No matching HDI to CDI modulation conversion ");
                return HARDWARE_RESTRICTION;
            }

            retVal = SHIMHDIToCDIInversion(modulation_p->modulation,&(((TunerTuneABSS *)TuneParams.u.reserved)->inversion));
            if(NOT_OK == retVal)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No matching HDI to CDI inversion conversion ");
                return HARDWARE_RESTRICTION;
            }
            
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ABSS Params.... ");
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.frequency = %u ",((TunerTuneABSS *)TuneParams.u.reserved)->frequency);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.symbolRate = %u ",((TunerTuneABSS *)TuneParams.u.reserved)->symbolRate);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.inversion = %u ",((TunerTuneABSS *)TuneParams.u.reserved)->inversion);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.modulation = %u ",((TunerTuneABSS *)TuneParams.u.reserved)->modulation);

            pSatDev->ConfiguredMode = TUNER_MODE_ABS_S;
            gSATFE.TunerDevice[device_no].ConfiguredMode = TUNER_MODE_ABS_S;
            
            /* Tune the tuner with the above parameters */
            if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_TUNE, &TuneParams) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Ioctl TUNER_TUNE returned failure, errno = %d ",errno);
                return NOT_OK;
            }
        }
#else /* !SHIM_CONFIG_ABS_SUPPORT */

    /* Check if the params are same as previously passed values */
#ifndef SHIM_CONFIG_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG
    if((SAT_FRONT_END_LOCKED  ==  gSATFE.TunerDevice[device_no].lock_status)
            && (gSATFE.TunerDevice[device_no].dvbs_modulation.frequency == modulation_p->frequency)
            && (gSATFE.TunerDevice[device_no].dvbs_modulation.modulation == modulation_p->modulation)
            && (gSATFE.TunerDevice[device_no].rate.symbol_rate == rate_p->symbol_rate)
            && (gSATFE.TunerDevice[device_no].rate.code_rate == rate_p->code_rate) 
            && (gSATFE.TunerDevice[device_no].ConfiguredMode == TUNER_MODE_SAT_DVB_S))
    {
        /* As the parameters are same as the current ones, return LOCKED status to CORE */
        for(xconnection_index=0;xconnection_index<gSATFE.TunerDevice[device_no].num_shares;xconnection_index++)
        {

#ifdef SHIM_GENIE_TOOL_SUPPORT
            if (!isgenie_RF_CONNECT)
            {
                pNotLocked.xconnection = gSATFE.TunerDevice[device_no].xconnection[xconnection_index];
                pNotLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, pNotLocked.xconnection);
                pNotLocked.sat_lock_failure_reason = SAT_NO_SIGNAL;
                SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, &pNotLocked,
                                        (USHORT)sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT)); 
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Tuner is locked already, but doing NOT_LOCKED core notification for Xconnection %d as genie RF not connected",
                                       pNotLocked.xconnection);
                    
    
            }
            else
#endif
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Since Parameters are same notifying LOCKED status");
                pLocked.xconnection = gSATFE.TunerDevice[device_no].xconnection[xconnection_index];
                pLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, pLocked.xconnection);
                pLocked.locked_rate = gSATFE.TunerDevice[device_no].rate.rate_params_index;
                SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_LOCKED_XT, &pLocked,
                                        (USHORT)sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));
            }
        }

#ifndef STBS
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
        pSatDev->requestTimeInMSec = OSTimeGetInMilliSecs();
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTimeInMSec[%lu]", pSatDev->requestTimeInMSec);
#else
        pSatDev->requestTime = time(NULL);
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTime[%lu]", pSatDev->requestTime);
#endif 
#endif     
    }
    else
#endif /* !SHIM_CONFIG_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG */
    {
        /* Verify if the tuner device was activated by calling HDIActivateRfFrontEndXt */  
        if(!pSatDev->in_use)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Attempt to tune device_no %d before it is activated", (int)device_no);
            return NO_XCONNECTION;
        }

        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"frequency    = %ld ", modulation_p->frequency);
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"modulation   = %d ", modulation_p->modulation);
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"symbol_rate  = %ld ", rate_p->symbol_rate);
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"code_rate    = %d ", rate_p->code_rate);

        tuner_caps = &gSATFE.TunerDevice[device_no].dvbs_tuner_caps;

        /* Validate the parameters with the driver capabilities */
        if((modulation_p->frequency < tuner_caps->u.DVBS.frequencyMin) ||
                (modulation_p->frequency > tuner_caps->u.DVBS.frequencyMax))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error: frequency = %d ",modulation_p->frequency);
            return HARDWARE_RESTRICTION;
        }

        if((rate_p->symbol_rate*CDI_SYMBOL_RATE_CONVERSION_FACTOR < tuner_caps->u.DVBS.symbolRateMin) ||
                (rate_p->symbol_rate*CDI_SYMBOL_RATE_CONVERSION_FACTOR > tuner_caps->u.DVBS.symbolRateMax))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Parameter error: symbol_rate = %d ",rate_p->symbol_rate);
            return HARDWARE_RESTRICTION;  
        }

        if(modulation_p->modulation > QPSK_SPECT_INV)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Parameter error: modulation is wrong %d",modulation_p->modulation);
            return HARDWARE_RESTRICTION;
        }

        /* Check code_rate */
        if((rate_p->code_rate < FEC_1_2) || (rate_p->code_rate > FEC_NONE))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error: FEC = %d ",rate_p->code_rate);
            return PARAMETER_ERROR;
        }

        /* As we are about to tune the tuner, set the lock_status for the device as NOT_LOCKED */
        /* This lock status will be updated to LOCKED in SHIMSatFrontEndTask, if the driver is locked
           with the tuned parameters */
        pSatDev->lock_status = SAT_FRONT_END_NOT_LOCKED;

        /* Set the lock_requested state to TRUE */
        pSatDev->lock_requested = TRUE;

#ifdef ISSUE_DISEQC_ON_SIGNAL_LOSS 
        pSatDev->bTunerParamsSet = TRUE;
#endif
 
#ifdef STBS
        iRetVal = OS_GetClockTime(&ulSecs, &ulNSecs);
        if ( -1 != iRetVal )
        {
            pSatDev->requestTime = ulSecs;
        }   
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OS_GetClockTime failed");                
        }           
#else
        /* Store the timestamp when the request is made */ 
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
        pSatDev->requestTimeInMSec = OSTimeGetInMilliSecs();
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTimeInMSec[%lu]", pSatDev->requestTimeInMSec);
#else
        pSatDev->requestTime = time(NULL);
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTime[%lu]", pSatDev->requestTime);
#endif
#endif/*STBS*/

        memcpy(&(pSatDev->dvbs_modulation), modulation_p, sizeof(MODULATION_PARAMS));
        memcpy(&(pSatDev->rate), rate_p, sizeof(RATE_PARAMS));

        /* Tune the front end */
        if(TUNER_MODE_SAT_DVB_S & pSatDev->mode)
        {
            pSatDev->ConfiguredMode = TUNER_MODE_SAT_DVB_S;
            TuneParams.mode = TUNER_MODE_SAT_DVB_S;
            TuneParams.u.DVBS.frequency = (uint32_t)modulation_p->frequency;
            TuneParams.u.DVBS.symbolRate = (uint32_t)rate_p->symbol_rate*CDI_SYMBOL_RATE_CONVERSION_FACTOR; /*convert to Sym/s */
            TuneParams.u.DVBS.fec = SHIMHdiToCdiFEC(rate_p->code_rate);
            TuneParams.u.DVBS.inversion = TUNER_INVERSION_AUTO; 

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Mode         = %s ", (TuneParams.mode == TUNER_MODE_SAT_DVB_S ? "DVBS":"DVBS2"));         
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"frequency    = %ld ", TuneParams.u.DVBS.frequency);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"symbol_rate  = %ld ", TuneParams.u.DVBS.symbolRate);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"code_rate    = %d ", TuneParams.u.DVBS.fec);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Inversion    = %d ", TuneParams.u.DVBS.inversion);

            /* Tune the tuner with the new parameters */
            if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_TUNE, &TuneParams) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Ioctl TUNER_TUNE returned failure. errno = %d ",errno);
                return NOT_OK;
            }
        }
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unknown Mode 0x%x ",pSatDev->mode);
            return NOT_OK;
        }
    }

#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING
    memset(buffer,0,sizeof(buffer));
    strncpy(buffer,TUNE_LOCK_REQUEST,sizeof(buffer));
    write(gtunerWriteFifoFd,buffer,strlen(buffer));
#endif
#endif

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  : OK");
    return OK;
}
#endif
/******************************************************************************
 * Function:      HDIRequestSatLockXt()
 * Inputs:        device_no       : satellite front device number.
 *                modulation_p : structure contains L-band freq and modulation
 *                rate_p       : structure containing symbol and FEC rate
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function allows a satellite front end module to lock to a 
 *               satellite signal with the parameters passed.
 ******************************************************************************/
HDI_STATUS    HDIRequestSatLockXt(DEVICE_NO device_no,
                                MODULATION_PARAMS *modulation_p,
                                RATE_PARAMS    *rate_p)
{
#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else 
    UBYTE os_err;
    HDI_STATUS retval;

    TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "device_no = %d.", device_no);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        device_no = gTunerInfo[device_no].satFeIndex;
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

    /* Take semaphore to protect concurrent access to the global datastructures  */  
    OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
    if(os_err != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure. errno = %d",os_err);
        return NOT_OK;
    }
    retval = SHIMRequestSatLockXt(device_no,
                                modulation_p,
                                rate_p);
    /* Release the semaphore */  
    OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"retval = %d",retval);
    return retval;
#endif   
}
/******************************************************************************
 * Function:      HDIRequestSatStatusXt()
 * Inputs:        device_no    : satellite front device number.
 *                sat_status_p : satellite tuner lock status
 *                lock_rate_p  : rate_params_index
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function retrieves lock status of satellite front-end module
 ******************************************************************************/
HDI_STATUS    HDIRequestSatStatusXt(DEVICE_NO device_no,
        SAT_LOCK_STATUS    *sat_status_p,
        TAG    *lock_rate_p)
{

#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else 
    SHIM_SAT_TUNER_DEVICE *pSatDev = NULL;
    HDI_STATUS retval = NOT_OK;
    UBYTE os_err=OS_NO_ERR;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No:%d ",device_no);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    device_no = gTunerInfo[device_no].satFeIndex;
#endif

    if (FALSE == SHIM_IsDeviceInserted(device_no, SATELLITE))
    {
        return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
    }    

    /* Verify if the device number is valid */    
    if(device_no >= (DEVICE_NO)gTotalSatTuners)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend device %d does not exist ",(int)device_no);
        retval = PARAMETER_ERROR;
    }

    /* Validate the input parameters */
    if((sat_status_p == NULL) || (lock_rate_p == NULL))
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"NULL Parameter passed as argument");
        retval = PARAMETER_ERROR;
    }
    else
    {
        /* Take the semaphore */ 
        OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
        if( OS_NO_ERR != os_err )
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d ",os_err);
            retval =  NOT_OK;
        }
        else
        {
            pSatDev = &gSATFE.TunerDevice[device_no];

            /* Verify if the tuner device was activated by calling HDIActivateRfFrontEndXt */              
            if(!pSatDev->in_use)
            {    
                *sat_status_p =  SAT_FRONT_END_NOT_LOCKED;
                *lock_rate_p = NULL;
                OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend device_no %d is not Activated ",(int)device_no);
                return NO_XCONNECTION ;
            }

            /* If the satellite tuner is locked, copy the rate params into the structure passed */
            if(SAT_FRONT_END_LOCKED ==  pSatDev->lock_status)
            {
                *sat_status_p =  SAT_FRONT_END_LOCKED;
                *lock_rate_p = gSATFE.TunerDevice[device_no].rate.rate_params_index;
                retval = OK;
            }
            else
            {
                *sat_status_p =  SAT_FRONT_END_NOT_LOCKED;
                *lock_rate_p = NULL;
                retval = OK;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Sat status is %d ",*sat_status_p);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"lock rate is %d ",*lock_rate_p);

            /* Release the semaphore */
            os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d ",os_err);
                retval= NOT_OK;
            }
        }
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status  : %d",retval);
    return retval;
#endif
}

/******************************************************************************
 * Function:      HDIGetSatCapabilityXt()
 * Inputs:        device_no       : satellite frontend device number.
 *                sat_capability_p : structure contains frontend capabilities
 * Ouputs:        sat_capability_p
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function returns the capabilities of the satellite frontend device
 ******************************************************************************/
HDI_STATUS HDIGetSatCapabilityXt(DEVICE_NO device_no, SAT_FRONT_END_CAPS *sat_capability_p)
{
#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Feature not supported. Tuner Device No: %d",device_no);
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS retVal = OK;
    UBYTE os_err;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No: %d",device_no);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        device_no = gTunerInfo[device_no].satFeIndex;
#endif

    /* Take the semaphore */
    OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
    if(os_err != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d ",os_err);
        return NOT_OK;
    }
    else
    {
        /* Validate the input parameters */
        if(NULL == sat_capability_p)
        {
            retVal = PARAMETER_ERROR;
        }
        else
        {
            sat_capability_p->dvbs2 = FALSE;
            sat_capability_p->dvbs = FALSE;
            /* Copy the capabilities to sat_capability_p*/
            if(TUNER_MODE_SAT_DVB_S2 & gSATFE.TunerDevice[device_no].mode )
            {
                sat_capability_p->dvbs2 = TRUE;
                SHIMCDIToHDIRolloffFactors(gSATFE.TunerDevice[device_no].dvbs2_tuner_caps.u.DVBS2.rollOff,&sat_capability_p->rolloff);
                SHIMCDIToHDIModulations(gSATFE.TunerDevice[device_no].dvbs2_tuner_caps.u.DVBS2.modulations,&sat_capability_p->sat_mode);
            }

            if(gSATFE.TunerDevice[device_no].mode  & TUNER_MODE_SAT_DVB_S
#ifdef SHIM_CONFIG_ABS_SUPPORT
                || (gSATFE.TunerDevice[device_no].mode  & TUNER_MODE_ABS_S)
#endif /* SHIM_CONFIG_ABS_SUPPORT */
                )
            {
                sat_capability_p->dvbs = TRUE; /* STB Can support either DVBS or ABSS at the same time
                                                                                       so updating dvbs in case of ABSS also, in-order to not to define
                                                                                       separate BOOLEAN for ABSS */
            }
        }
    }

    /* Release the semaphore */
    OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status: %d",retVal);
    return retVal;
#endif
}

/******************************************************************************
 * Function:      SHIMRequestSatLockXtEx()
 * Inputs:        device_no       : satellite front device number.
 *                modulation_p : structure contains L-band freq and modulation
 *                rate_p       : structure containing symbol and FEC rate
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function allows a satellite front end module to lock to a 
 *               satellite signal with the parameters passed.
 ******************************************************************************/
HDI_STATUS SHIMRequestSatLockXtEx(DEVICE_NO device_no,
                  MODULATION_PARAMS_EX *modulation_p,
                  RATE_PARAMS *rate_p)
{
#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS retVal = OK;
    SHIM_SAT_TUNER_DEVICE    *pSatDev = NULL;
    TunerTune        TuneParams;
    TunerCaps        *tuner_caps = NULL;


#ifndef SHIM_CONFIG_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG    
    int xconnection_index=0;
    HDI_PL_SAT_FRONT_END_LOCKED_XT   pLocked;
#endif/*SHIM_CONFIG_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG*/    
    MODULATION_PARAMS dvbs_modulation_p;

#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
    char buffer[NOTIFY_FD_BUFFER_SIZE]={0};
#endif

#ifdef SHIM_GENIE_TOOL_SUPPORT
    HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT  pNotLocked;
#endif
    memset(&TuneParams,0,sizeof(TunerTune));
    memset(&dvbs_modulation_p,0,sizeof(MODULATION_PARAMS));

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Tuner Device No: %d Freq : %d,Modulation : %d,SymbolRate  :%d,FEC  : %d",device_no,modulation_p->frequency,modulation_p->modulation,rate_p->symbol_rate,rate_p->code_rate);



    if (FALSE == SHIM_IsDeviceInserted(device_no, SATELLITE))
    {
        return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
    }

    /* Verify if the device_no is a valid device */
    if(device_no >= (DEVICE_NO)gTotalSatTuners)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend device %d does not exist. ", (int)device_no);
        return(HARDWARE_RESTRICTION);
    }

    /* validate input parameters */    
    if(modulation_p == NULL || rate_p == NULL)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," NULL value passed as argument ");
        return (PARAMETER_ERROR);
    }

    if( (SAT_DVB_S2 == modulation_p->mod_sys) &&
            (TUNER_MODE_SAT_DVB_S2 & gSATFE.TunerDevice[device_no].mode))
    {
        pSatDev = &gSATFE.TunerDevice[device_no];
        /* Check if the params are same as previously passed values */
#ifndef SHIM_CONFIG_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG
        if( (SAT_FRONT_END_LOCKED  ==  gSATFE.TunerDevice[device_no].lock_status)
                && (gSATFE.TunerDevice[device_no].dvbs2_modulation.frequency == modulation_p->frequency)
                && (gSATFE.TunerDevice[device_no].dvbs2_modulation.modulation == modulation_p->modulation)
                && (gSATFE.TunerDevice[device_no].rate.symbol_rate == rate_p->symbol_rate)
                && (gSATFE.TunerDevice[device_no].rate.code_rate == rate_p->code_rate)
                        && (gSATFE.TunerDevice[device_no].dvbs2_modulation.rolloff == modulation_p->rolloff)
                        && (gSATFE.TunerDevice[device_no].ConfiguredMode== TUNER_MODE_SAT_DVB_S2))
        {
            /* Inform LOCKED status for all the XConn's shared by the tuner device */
            for(xconnection_index=0;xconnection_index < gSATFE.TunerDevice[device_no].num_shares;xconnection_index++)
            {
#ifdef SHIM_GENIE_TOOL_SUPPORT
                if (!isgenie_RF_CONNECT)
                {
                    pNotLocked.xconnection = gSATFE.TunerDevice[device_no].xconnection[xconnection_index];
                    pNotLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, pNotLocked.xconnection);
                    pNotLocked.sat_lock_failure_reason = SAT_NO_SIGNAL;
                    SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, &pNotLocked,
                                            (USHORT)sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT)); 
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Tuner is locked already, but doing NOT_LOCKED core notification for Xconnection %d as genie RF not connected",
                              pNotLocked.xconnection);
                    
    
                }
                else
#endif
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Since Parameter is same notifying the core LOCKED status ");
                    pLocked.xconnection = gSATFE.TunerDevice[device_no].xconnection[xconnection_index];
                    pLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, pLocked.xconnection);
                    pLocked.locked_rate = gSATFE.TunerDevice[device_no].rate.rate_params_index;
                    SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_LOCKED_XT, &pLocked,
                                            (USHORT)sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));
                }
 
               
            }                                   

#ifndef STBS
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
            pSatDev->requestTimeInMSec = OSTimeGetInMilliSecs();
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTimeInMSec[%lu]", pSatDev->requestTimeInMSec);
#else
            pSatDev->requestTime = time(NULL);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTime[%lu]", pSatDev->requestTime);
#endif
#endif
        }
        else
#endif /* !SHIM_CONFIG_DISEQC_COMMANDS_ON_EVERY_CHANN_CHG */
        {

            /* Verify if the tuner device was activated by calling HDIActivateRfFrontEndXt */            
            if(!pSatDev->in_use)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Attempt to tune device_no %d before it is Activated ", (int)device_no);
                return NO_XCONNECTION;
            }

            tuner_caps = &gSATFE.TunerDevice[device_no].dvbs2_tuner_caps;

            /* Verify the parameters */
            if((modulation_p->frequency < tuner_caps->u.DVBS2.frequencyMin) ||
                    (modulation_p->frequency > tuner_caps->u.DVBS2.frequencyMax))
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error: frequency = %d ",modulation_p->frequency);
                return HARDWARE_RESTRICTION;
            }

            if((rate_p->symbol_rate*CDI_SYMBOL_RATE_CONVERSION_FACTOR < tuner_caps->u.DVBS2.symbolRateMin) ||
                    (rate_p->symbol_rate*CDI_SYMBOL_RATE_CONVERSION_FACTOR > tuner_caps->u.DVBS2.symbolRateMax))
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error: symbol_rate = %d ",rate_p->symbol_rate);
                return HARDWARE_RESTRICTION;
            }

            if(FALSE == SHIMValidateRollOffFactor(modulation_p->rolloff,device_no))
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error: rolloff = %d ",modulation_p->rolloff);
                return PARAMETER_ERROR;
            }

            if((rate_p->code_rate < FEC_1_2) || (rate_p->code_rate > FEC_NONE))
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error: FEC = %d ",rate_p->code_rate);
                return PARAMETER_ERROR;
            }

            /* As we are about to tune the tuner, set the lock_status for the device as NOT_LOCKED */
            /* This lock status will be updated to LOCKED in SHIMSatFrontEndTask, if the driver is locked */
            pSatDev->lock_status = SAT_FRONT_END_NOT_LOCKED;
            pSatDev->lock_requested = TRUE;
#ifdef ISSUE_DISEQC_ON_SIGNAL_LOSS 
                     pSatDev->bTunerParamsSet = TRUE;
#endif
            /* Store the timestamp when the request is made */ 
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
            pSatDev->requestTimeInMSec = OSTimeGetInMilliSecs();
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTimeInMSec[%lu]", pSatDev->requestTimeInMSec);
#else
            pSatDev->requestTime = time(NULL);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTime[%lu]", pSatDev->requestTime);
#endif

            memcpy(&(pSatDev->dvbs2_modulation), modulation_p, sizeof(MODULATION_PARAMS_EX));
            memcpy(&(pSatDev->rate), rate_p, sizeof(RATE_PARAMS));

            TuneParams.mode = TUNER_MODE_SAT_DVB_S2;
            TuneParams.u.DVBS2.frequency = (uint32_t)modulation_p->frequency;
            TuneParams.u.DVBS2.symbolRate = (uint32_t)rate_p->symbol_rate*CDI_SYMBOL_RATE_CONVERSION_FACTOR; /*convert to Sym/s */
            TuneParams.u.DVBS2.fec = SHIMHdiToCdiFEC(rate_p->code_rate);

            retVal = SHIMHDIToCDIModulation(modulation_p->modulation,&TuneParams.u.DVBS2.modulation);
            if(NOT_OK == retVal)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No matching HDI to CDI modulation conversion ");
                return HARDWARE_RESTRICTION;
            }

            retVal = SHIMCheckValidModulationandFECRates(TuneParams.u.DVBS2.fec,modulation_p->modulation);
            if(NOT_OK == retVal)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEC and Modulation is not as per CDI spec");
            }            

            retVal = SHIMHDIToCDIInversion(modulation_p->modulation,&TuneParams.u.DVBS2.inversion);
            if(NOT_OK == retVal)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No matching HDI to CDI inversion conversion ");
                return HARDWARE_RESTRICTION;
            }

            retVal =SHIMHDIToCDIRollOffFactor(modulation_p->rolloff,&TuneParams.u.DVBS2.rollOff);
            if(NOT_OK == retVal)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No matching HDI to CDI rolloff conversion ");
                return HARDWARE_RESTRICTION;
            }

            TuneParams.u.DVBS2.inversion = TUNER_INVERSION_AUTO;
            
#ifdef SHIM_CONFIG_TUNER_ROLLOFF_AUTO            
            /* REMOTE THIS PIECE OF CODE AFTER TESTING */
     
            TuneParams.u.DVBS2.rollOff   = TUNER_ROLL_OFF_AUTO;
#endif /* SHIM_CONFIG_TUNER_ROLLOFF_AUTO */
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVBS2 Params.... ");
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.frequency = %u ",TuneParams.u.DVBS2.frequency);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.symbolRate = %u ",TuneParams.u.DVBS2.symbolRate);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.fec = %u ",TuneParams.u.DVBS2.fec);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.inversion = %u ",TuneParams.u.DVBS2.inversion);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.rolloff = %u ",TuneParams.u.DVBS2.rollOff);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.modulation = %u ",TuneParams.u.DVBS2.modulation.psk);

            gSATFE.TunerDevice[device_no].ConfiguredMode = TUNER_MODE_SAT_DVB_S2;
            
            /* Tune the tuner with the above parameters */
            if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_TUNE, &TuneParams) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Ioctl TUNER_TUNE returned failure, errno = %d ",errno);
                retVal = NOT_OK;
            }

#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING
            memset(buffer,0,sizeof(buffer));
            strncpy(buffer,TUNE_LOCK_REQUEST,sizeof(buffer));
            write(gtunerWriteFifoFd,buffer,strlen(buffer));
#endif            
        }

    }
    else if (SAT_DVB_S == modulation_p->mod_sys &&
            (TUNER_MODE_SAT_DVB_S & gSATFE.TunerDevice[device_no].mode))
    {
        /* Mode is DVBS mode, call HDIRequestSatLockXt */
        dvbs_modulation_p.frequency = modulation_p->frequency;
        dvbs_modulation_p.modulation =modulation_p->modulation;
        retVal = SHIMRequestSatLockXt(device_no,&dvbs_modulation_p,rate_p);
    }
    else
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SAT_MODULATION_SYSTEM passed is invalid ");
        retVal = NOT_OK;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %d",retVal);

    return retVal;
#endif
}

/******************************************************************************
 * Function:      HDIRequestSatLockXtEx()
 * Inputs:        device_no       : satellite front device number.
 *                modulation_p : structure contains L-band freq and modulation
 *                rate_p       : structure containing symbol and FEC rate
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function allows a satellite front end module to lock to a 
 *               satellite signal with the parameters passed.
 ******************************************************************************/
HDI_STATUS HDIRequestSatLockXtEx(DEVICE_NO device_no,
                 MODULATION_PARAMS_EX *modulation_p,
                 RATE_PARAMS *rate_p)
{
#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else 
    HDI_STATUS retval;
    UBYTE os_err;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No: %d ",device_no);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        device_no = gTunerInfo[device_no].satFeIndex;
#endif

    /* Take the semaphore */
    OSSemPend(g_SHIM_tuner_sem, OS_NO_TIMEOUT, &os_err);
    if(os_err != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d ",os_err);
    }

    OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
    if(os_err != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d ",os_err);
    }
    retval = SHIMRequestSatLockXtEx(device_no,
                    modulation_p,
                    rate_p);
    /* Release the semaphore */
    OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);

    OSSemPost(g_SHIM_tuner_sem);

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status : %d",retval);
    return retval;
#endif
}
/******************************************************************************
 * Function:      HDIAddSatRateParameters()
 * Inputs:        alternative_rate_p - structure containing alternate rate params.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function allows to set alternative rate parameters
 ******************************************************************************/
HDI_STATUS    HDIAddSatRateParameters(RATE_PARAMS *alternative_rate_p)
{
#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else 
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Status : returning FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif
}

/******************************************************************************
 * Function:      HDISHIMSetXconnHandle()
 * Inputs:        device_no       : satellite front device number.
 *                  xconn : xconn number
 *                  xconn_handle: request handle genrated for during request sat lock
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function allows to set xconn request handle in gSATFE structure. 
                        As of now this API is used only to set handle for satellite xconn
 ******************************************************************************/
HDI_STATUS HDISHIMSetXconnHandle(PRODUCER_DEV_TYPE device_type, DEVICE_NO device_no, XCONNECTION xconn, XCONNECTION_HANDLE xconn_handle)
{
    HDI_STATUS retval = NOT_OK;
    int xconnection_index=0;

    switch(device_type)
    {
        case PDT_SATFRONTEND:
        {
#ifndef SAT_FRONTEND_SUPPORTED
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
            if (FALSE == SHIM_IsDeviceInserted(device_no, SATELLITE))
            {
                return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
            }

            /* Verify if the device_no is a valid device */
            if(device_no >= (DEVICE_NO)gTotalSatTuners)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend device %d does not exist. ", (int)device_no);
                return(HARDWARE_RESTRICTION);
            }

            if((XCONNECTION_INVALID != xconn) && (XCONNECTION_HANDLE_ILLEGAL != xconn_handle) && (XCONNECTION_HANDLE_INVALID != xconn_handle))
            {
                for(xconnection_index=0;xconnection_index < gSATFE.TunerDevice[device_no].num_shares;xconnection_index++)
                {
                        if(xconn ==  gSATFE.TunerDevice[device_no].xconnection[xconnection_index])
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Setting xconn handle[%lu] for xconn[%lu]", xconn_handle,xconn);
                            gSATFE.TunerDevice[device_no].xconn_handle[xconnection_index] = xconn_handle;
                            retval = OK;
                        }
                }
            }
#endif
        }
        break;

        case PDT_CABLEFRONTEND:
        case PDT_DTTVFRONTEND:
        case PDT_FILE:
        case PDT_MEMORYFRONTEND:
        case PDT_IPFRONTEND:
        case PDT_UNSPECIFIED:
        default:
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"device_type[%d] is not satellite hence xconn handle is not set", device_type);
            break;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDISHIMSetXconnHandle returned : %d ",retval);
    return retval;
}

/******************************************************************************
 * Function:      HDISHIMGetXconnHandle()
 * Inputs:        device_no       : satellite front device number.
 *                  xconn : xconn number
 * Ouputs:        xconn_handle: request handle genrated for during request sat lock
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function fetch to set xconn request handle in gSATFE structure.
                         As of now this API is used only to get handle for satellite xconn
 ******************************************************************************/
XCONNECTION_HANDLE HDISHIMGetXconnHandle(PRODUCER_DEV_TYPE device_type, DEVICE_NO device_no, XCONNECTION xconn)
{
    XCONNECTION_HANDLE xconn_handle = XCONNECTION_HANDLE_ILLEGAL;
    int xconnection_index=0;

    switch(device_type)
    {
        case PDT_SATFRONTEND:
        {
#ifndef SAT_FRONTEND_SUPPORTED
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
            if (FALSE == SHIM_IsDeviceInserted(device_no, SATELLITE))
            {
                return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
            }

            /* Verify if the device_no is a valid device */
            if(device_no >= (DEVICE_NO)gTotalSatTuners)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend device %d does not exist. ", (int)device_no);
                return(HARDWARE_RESTRICTION);
            }

            if(XCONNECTION_INVALID != xconn)
            {
                for(xconnection_index=0;xconnection_index < gSATFE.TunerDevice[device_no].num_shares;xconnection_index++)
                {
                        if((xconn ==  gSATFE.TunerDevice[device_no].xconnection[xconnection_index]) && 
                            (XCONNECTION_HANDLE_INVALID != gSATFE.TunerDevice[device_no].xconn_handle[xconnection_index]))
                        {
                            xconn_handle = gSATFE.TunerDevice[device_no].xconn_handle[xconnection_index];
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Found xconn handle[%lu] for xconn[%lu]", xconn_handle,xconn);
                        }
                }
            }
#endif
        }
        break;

        case PDT_CABLEFRONTEND:
        case PDT_DTTVFRONTEND:
        case PDT_FILE:
        case PDT_MEMORYFRONTEND:
        case PDT_IPFRONTEND:
        case PDT_UNSPECIFIED:
        default:
            xconn_handle = XCONNECTION_HANDLE_ILLEGAL;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"device_type[%d] is not satellite hence return illegal xconn handle is not set", device_type);
            break;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDISHIMGetXconnHandle returned : %lu ",xconn_handle);
    return xconn_handle;
}

/******************************************************************************
 * Function:      HDISHIMReSetXconnHandle()
 * Inputs:        device_no       : satellite front device number.
 *                  xconn : xconn number
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function allows to set xconn request handle in gSATFE structure.
 ******************************************************************************/
HDI_STATUS HDISHIMReSetXconnHandle(PRODUCER_DEV_TYPE device_type, DEVICE_NO device_no, XCONNECTION xconn)
{
    HDI_STATUS retval = NOT_OK;
    int xconnection_index=0;

    switch(device_type)
    {
        case PDT_SATFRONTEND:
        {
#ifndef SAT_FRONTEND_SUPPORTED
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
            if(XCONNECTION_INVALID != xconn)
            {
                for(xconnection_index=0;xconnection_index < gSATFE.TunerDevice[device_no].num_shares;xconnection_index++)
                {
                        if(xconn ==  gSATFE.TunerDevice[device_no].xconnection[xconnection_index])
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ReSetting xconn handle to XCONNECTION_HANDLE_INVALID for xconn[%lu]", xconn);
                            gSATFE.TunerDevice[device_no].xconn_handle[xconnection_index] = XCONNECTION_HANDLE_INVALID;
                            retval = OK;
                        }
                }
            }
#endif
        }
        break;

        case PDT_CABLEFRONTEND:
        case PDT_DTTVFRONTEND:
        case PDT_FILE:
        case PDT_MEMORYFRONTEND:
        case PDT_IPFRONTEND:
        case PDT_UNSPECIFIED:
        default:
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"device_type[%d] is not satellite hence xconn handle is not reset", device_type);
            break;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDISHIMReSetXconnHandle returned : %d ",retval);
    return retval;
}

#ifdef SAT_FRONTEND_SUPPORTED

#ifdef ISSUE_DISEQC_ON_SIGNAL_LOSS 
/******************************************************************************
 * Function:      SHIMSendDiseqCommandOnSignalLoss()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:   This API will issue the DiseqC command incase of signal loss.
 ******************************************************************************/
void SHIMSendDiseqCommandOnSignalLoss(void)
{
    int device_no;
    HDI_STATUS Status;
    UBYTE os_err;
    
    for (device_no=0;device_no<gTotalSatTuners;device_no++)
    {
        OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
        
        if(os_err != OS_NO_ERR)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d\n",os_err);
        }

        /* After sending the DiSEqC command, we will normally send a tune request. 
        We have to wait for some time till the tuner posts an event for the same. If the tuner is in unlocked state, even
        after that duration, we need to send the DiSEqC command. Note: Currently setting the time interval as 3 secs */

        if ((gSATFE.TunerDevice[device_no].in_use) 
            && (gSATFE.TunerDevice[device_no].lock_status != SAT_FRONT_END_LOCKED)
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
            && (OSTimeGetInMilliSecs() > (gSATFE.TunerDevice[device_no].requestTimeInMSec + (3*SHIM_NUM_OF_MSECS_PER_SECOND)))
#else
            && (time(NULL) > (gSATFE.TunerDevice[device_no].requestTime + 3))
#endif
        )
        {    
            int LNBConnectionID=gSATFE.TunerDevice[device_no].lnb_connection_id;
            /* This condition will handle the cases for not sending Disceq commands for SATCR and DCSS re-programming*/
            if ((gSATFE.TunerDevice[device_no].bTunerParamsSet == TRUE)
                && (gSATFE.lnbDevice[LNBConnectionID].DiSEqC_Command_len > 0)
                && ((gSATFE.lnbDevice[LNBConnectionID].DiSEqC_Command_len  == 3)  /* Non port Group Diseq command */ 
                    || ((gSATFE.lnbDevice[LNBConnectionID].DiSEqC_Command_len  == 4)  &&  (gSATFE.lnbDevice[LNBConnectionID].DiSEqC_Command[0] == 0XE0))))  /* port Group Diseq command */
            {

#if 0 /*ADAPT_SHIM_2_HDI_4_0*/
                Status= SHIMSendDiseqcCommandXt(device_no, 
                                gSATFE.lnbDevice[LNBConnectionID].DiSEqC_Command_len, 
                                (const BYTE*) gSATFE.lnbDevice[LNBConnectionID].DiSEqC_Command,
                                gSATFE.lnbDevice[LNBConnectionID].tag);
#else
                Status= SHIMSendDiseqcCommandXt(device_no, 
                                gSATFE.lnbDevice[LNBConnectionID].DiSEqC_Command_len, 
                                (const UBYTE*) gSATFE.lnbDevice[LNBConnectionID].DiSEqC_Command,
                                gSATFE.lnbDevice[LNBConnectionID].tag);
#endif

                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ShimSendDiseqcCommandXt returned : %d ",Status);

                if (Status != OK)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sending DiSEqC Command failed ");
                    OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);

                    if(os_err != OS_NO_ERR)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d\n",os_err);
                    }
                    
                    continue;
                }
            }

        }

        OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
        if(os_err != OS_NO_ERR)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d\n",os_err);
        }
    }

    return;
}
#endif

/******************************************************************************
 * Function:      SHIMHdiToCdiFEC()
 * Inputs:        hdifec - HDI Value of FEC
 * Ouputs:        None
 * Returns:       CDI Value of FEC
 * Description:   converts hdi fec to a cdi fec
 ******************************************************************************/
uint32_t SHIMHdiToCdiFEC(FEC_RATES hdifec)
{
    switch(hdifec){
        case FEC_1_2:
            return TUNER_FEC_1_2;
        case FEC_2_3:
            return TUNER_FEC_2_3;
        case FEC_3_4:
            return TUNER_FEC_3_4;
        case FEC_5_6:
            return TUNER_FEC_5_6;
        case FEC_7_8:
            return TUNER_FEC_7_8;
        case FEC_1_3:
            return TUNER_FEC_1_3;
        case FEC_1_4:
            return TUNER_FEC_1_4;
        case FEC_2_5:
            return TUNER_FEC_2_5;
        case FEC_3_5:
            return TUNER_FEC_3_5;
        case FEC_4_5:
            return TUNER_FEC_4_5;
        case FEC_8_9:
            return TUNER_FEC_8_9;
        case FEC_9_10:
            return TUNER_FEC_9_10;
        case FEC_AUTO:
            return TUNER_FEC_AUTO;
        case FEC_NONE:
        default:
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unsupported HDI FEC Value (%d). Configuring FEC value as AUTO ",hdifec);        
            return TUNER_FEC_AUTO;
    }
}

/******************************************************************************
 * Function:      SHIMCdiToHdiFEC()
 * Inputs:        hdifec - CDI Value of FEC
 * Ouputs:        None
 * Returns:       HDI Value of FEC
 * Description:   converts cdi fec to a hdi fec
 ******************************************************************************/
FEC_RATES SHIMCdiToHdiFEC(uint32_t cdifec)
{
    switch(cdifec){
        case TUNER_FEC_1_2 :
            return FEC_1_2 ;
        case TUNER_FEC_2_3 :
            return FEC_2_3 ;
        case TUNER_FEC_3_4 :
            return FEC_3_4 ;
        case TUNER_FEC_5_6 :
            return FEC_5_6 ;
        case TUNER_FEC_7_8 :
            return FEC_7_8 ;
        case TUNER_FEC_1_3 :
            return FEC_1_3 ;
        case TUNER_FEC_1_4 :
            return FEC_1_4 ;
        case TUNER_FEC_2_5 :
            return FEC_2_5 ;
        case TUNER_FEC_3_5 :
            return FEC_3_5 ;
        case TUNER_FEC_4_5 :
            return FEC_4_5 ;
        case TUNER_FEC_8_9 :
            return FEC_8_9 ;
        case TUNER_FEC_9_10 :
            return FEC_9_10 ;
        case TUNER_FEC_AUTO :
            return FEC_AUTO ;
        default:
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"somting is wrong here on fec %d",cdifec);        
            return FEC_NONE;
    }
}


/******************************************************************************
 * Function:      SHIMHdiToCdiPolarization()
 * Inputs:        hdipolarization - HDI Value of polarization
 * Ouputs:        None
 * Returns:       CDI Value of polarization
 * Description:   converts hdi polarization to a cdi polarization
 ******************************************************************************/
uint8_t SHIMHdiToCdiPolarization(POLARISATION hdipolarization)
{ 
    switch(hdipolarization){
        case VERTICAL:
        case RHCP:
            return LNB_VOLTAGE_13V;
        case HORIZONTAL:
        case LHCP:
            return LNB_VOLTAGE_18V;
        default:
            return LNB_VOLTAGE_NONE;
    }
} 

#ifdef SHIM_NO_CODE /* function not used, refer: SHIMHDIToCDIModulation() */
/******************************************************************************
 * Function:      SHIMHdiToCdiModulation()
 * Inputs:        hdimodulation - HDI Value of modulation
 * Ouputs:        None
 * Returns:       CDI Value of modulation
 * Description:   converts hdi modulation to a cdi modulation
 ******************************************************************************/
static uint8_t SHIMHdiToCdiModulation(SAT_MODULATION hdimodulation)
{
    switch(hdimodulation){
        case QPSK_SPECT_NON_INV:
            return TUNER_INVERSION_OFF;
        case QPSK_SPECT_INV:
            return TUNER_INVERSION_ON;
        default:
            return TUNER_INVERSION_AUTO;
    }
}
#endif

/******************************************************************************
 * Function:      SHIMValidateRollOffFactor()
 * Inputs:        rolloff - roll off factor
 *                device_no - frontend device number 
 * Ouputs:        None
 * Returns:       TRUE/FALSE
 * Description:   validates if the rolloff factor is supported by the tuner
 ******************************************************************************/
bool SHIMValidateRollOffFactor(ROLLOFF_FACTORS rolloff,DEVICE_NO device_no)
{
    bool rolloffSupported = TRUE;
    int cdi_rolloff =0;

    switch(rolloff)
    {
        case ROLLOFF_0_35:
            cdi_rolloff = TUNER_ROLL_OFF_0_35;
            break;
        case ROLLOFF_0_20:
            cdi_rolloff = TUNER_ROLL_OFF_0_20;
            break;
        case ROLLOFF_0_25:
            cdi_rolloff = TUNER_ROLL_OFF_0_25;
            break;
        case ROLLOFF_AUTO:
            cdi_rolloff = TUNER_ROLL_OFF_AUTO;
            break;
        default:
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Rolloff Not supported ");
            rolloffSupported = FALSE;
    }

    if(0 == (gSATFE.TunerDevice[device_no].dvbs2_tuner_caps.u.DVBS2.rollOff & cdi_rolloff))
    {
        rolloffSupported = FALSE;
    }

    return rolloffSupported;
}

/******************************************************************************
 * Function:      SHIMCDIToHDIRolloffFactors()
 * Inputs:        rolloff_cdi - cdi value of rolloff factor
 *                rolloff_hdi - hdi value of rolloff factor
 * Ouputs:        None
 * Returns:       HDI_STATUS (OK/NOT_OK)
 * Description:   Converts cdi rolloff factor to hdi roll-off factor
 ******************************************************************************/
static HDI_STATUS SHIMCDIToHDIRolloffFactors(uint8_t rollOff_cdi ,SAT_ROLLOFF_CAPS  *rolloff_hdi )
{
    *rolloff_hdi = 0;

    if(TUNER_ROLL_OFF_0_20 & rollOff_cdi)
    {
        *rolloff_hdi|= SAT_CAPS_ROLLOFF_0_20;
    }
    if(TUNER_ROLL_OFF_0_25 & rollOff_cdi)
    {
        *rolloff_hdi|= SAT_CAPS_ROLLOFF_0_25;
    }
    if(TUNER_ROLL_OFF_0_35 & rollOff_cdi)
    {
        *rolloff_hdi|= SAT_CAPS_ROLLOFF_0_35;
    }
    if(TUNER_ROLL_OFF_AUTO& rollOff_cdi)
    {
        *rolloff_hdi|= SAT_CAPS_ROLLOFF_AUTO;
    }

    return OK;
}

/******************************************************************************
 * Function:      SHIMCDIToHDIModulations()
 * Inputs:        modulation_cdi - cdi value of modulation
 *                modulation_hdi - hdi value of modulation
 * Ouputs:        None
 * Returns:       HDI_STATUS (OK/NOT_OK)
 * Description:   Converts cdi modulation to hdi modulation
 ******************************************************************************/
static HDI_STATUS SHIMCDIToHDIModulations(TunerModulation modulation_cdi ,SAT_MODULATION_CAPS *modultaion_hdi)
{
    HDI_STATUS retVal = OK;

    *modultaion_hdi = 0;

    if(TUNER_MODULATION_QPSK & modulation_cdi.psk)
    {
        *modultaion_hdi |= SAT_CAPS_QPSK_MODULATION;
    }
    if(TUNER_MODULATION_8PSK & modulation_cdi.psk)
    {
        *modultaion_hdi |= SAT_CAPS_8PSK_MODULATION;
    }
    if(TUNER_MODULATION_16APSK & modulation_cdi.psk)
    {
        *modultaion_hdi |= SAT_CAPS_16APSK_MODULATION;
    }
    if(TUNER_MODULATION_32APSK & modulation_cdi.psk)
    {
        *modultaion_hdi |= SAT_CAPS_32APSK_MODULATION;
    }

    if(TUNER_MODULATION_NTSC_M & modulation_cdi.analogue)
    {
        /* No support in HDI for this */
    }

    if(modulation_cdi.qam)
    {
        /* No support in HDI for this */
    }

    if(modulation_cdi.vsb)
    {
        /* No support in HDI for this */
    }

    return retVal;
}

/******************************************************************************
 * Function:      SHIMHDIToCDIModulation()
 * Inputs:        hdi_modulation - hdi value of modulation
 *                cdi_modulation_p - cdi value of modulation
 * Ouputs:        None
 * Returns:       HDI_STATUS (OK/NOT_OK)
 * Description:   Converts hdi modulation to cdi modulation
 ******************************************************************************/
static HDI_STATUS SHIMHDIToCDIModulation(SAT_MODULATION hdi_modulation ,TunerModulation *cdi_modulation_p)
{
    HDI_STATUS retVal = OK;
    switch(hdi_modulation)
    {
        case QPSK_SPECT_NON_INV:
        case QPSK_SPECT_INV:
            cdi_modulation_p->psk= TUNER_MODULATION_QPSK;
            break;
            /* FIXME BPSK_TYPE_1 and BPSK_TYPE_2 not supported by cdi
               FIXME what is the inversion type for BPSK_TYPE_1 and BPSK_TYPE_2 ? */
        case BPSK_TYPE_1:
        case BPSK_TYPE_2:
            retVal = NOT_OK;
            break;
        case SAT_8PSK_SPECT_NON_INV:
        case SAT_8PSK_SPECT_INV:
            cdi_modulation_p->psk = TUNER_MODULATION_8PSK;
            break;
        case SAT_16APSK_SPECT_NON_INV:
        case SAT_16APSK_SPECT_INV:
            cdi_modulation_p->psk = TUNER_MODULATION_16APSK;
            break;
        case SAT_32APSK_SPECT_NON_INV:
        case SAT_32APSK_SPECT_INV:
            cdi_modulation_p->psk = TUNER_MODULATION_32APSK;
            break;
    }

    return retVal;
}

/***********************************************************************************
 * Function:      SHIMCheckValidModulationandFECRates()
 * Inputs:         hdi_modulation - hdi value of modulation
 *                    cdifec - cdi value of FEC
 * Ouputs:        None
 * Returns:       HDI_STATUS (OK/NOT_OK)
 * Description:  Checks if the hdifec and hdi_moulation passed is a valid combination as per CDI spec
 ***********************************************************************************/
static HDI_STATUS SHIMCheckValidModulationandFECRates(uint32_t cdifec,SAT_MODULATION hdi_modulation)
{
    HDI_STATUS retVal = NOT_OK;
    switch(hdi_modulation)
    {
        case QPSK_SPECT_NON_INV:
        case QPSK_SPECT_INV:
             if(cdifec & DVBS2_QPSK_FEC)
             {
                 retVal =  OK;
             }
           
            break;
            
        case BPSK_TYPE_1:
        case BPSK_TYPE_2:
            
            break;
            
        case SAT_8PSK_SPECT_NON_INV:
        case SAT_8PSK_SPECT_INV:
            if(cdifec & DVBS2_8PSK_FEC)
            {
                retVal =  OK;
            }

            break;
        case SAT_16APSK_SPECT_NON_INV:
        case SAT_16APSK_SPECT_INV:
            if(cdifec & DVBS2_16APSK_FEC)
            {
                retVal =  OK;
            }

            break;
            
        case SAT_32APSK_SPECT_NON_INV:
        case SAT_32APSK_SPECT_INV:
             if(cdifec & DVBS2_32APSK_FEC)
             {
                 retVal =  OK;
             }            
            break;
    }

    return retVal;
}


#ifdef SHIM_CONFIG_ABS_SUPPORT
/******************************************************************************
 * Function:      SHIMHDIToCDIModulation_ABSS()
 * Inputs:        hdi_modulation - hdi value of modulation
 *                cdi_modulation_p - cdi value of modulation
 * Ouputs:        None
 * Returns:       HDI_STATUS (OK/NOT_OK)
 * Description:   Converts hdi modulation to cdi modulation
 ******************************************************************************/
static HDI_STATUS SHIMHDIToCDIModulation_ABSS(SAT_MODULATION hdi_modulation , uint32_t *cdi_modulation_p)
{
    HDI_STATUS retVal = OK;
    switch(hdi_modulation)
    {
        case QPSK_SPECT_NON_INV:
        case QPSK_SPECT_INV:
            *cdi_modulation_p = TUNER_MODULATION_QPSK;
            break;
        case BPSK_TYPE_1:
        case BPSK_TYPE_2:
            retVal = NOT_OK;
            break;
        case SAT_8PSK_SPECT_NON_INV:
        case SAT_8PSK_SPECT_INV:
            *cdi_modulation_p = TUNER_MODULATION_8PSK;
            break;
        case SAT_16APSK_SPECT_NON_INV:
        case SAT_16APSK_SPECT_INV:
            retVal = NOT_OK;
            break;
        case SAT_32APSK_SPECT_NON_INV:
        case SAT_32APSK_SPECT_INV: 
            retVal = NOT_OK;
            break;
    }

    return retVal;
}
#endif


/******************************************************************************
 * Function:      SHIMHDIToCDIInversion()
 * Inputs:        hdi_inversion - hdi value of inversion
 *                cdi_inversion - cdi value of inversion
 * Ouputs:        None
 * Returns:       HDI_STATUS (OK/NOT_OK)
 * Description:   Converts hdi inversion to cdi inversion
 ******************************************************************************/
static HDI_STATUS SHIMHDIToCDIInversion(SAT_MODULATION  hdi_inversion,uint8_t *cdi_inversion)
{
    HDI_STATUS retVal = OK;

    switch(hdi_inversion)
    {
        case QPSK_SPECT_NON_INV:
            *cdi_inversion = TUNER_INVERSION_OFF;
            break;
        case QPSK_SPECT_INV:
            *cdi_inversion = TUNER_INVERSION_ON;
            break;
            /* FIXME BPSK_TYPE_1 and BPSK_TYPE_2 not supported by cdi
               FIXME what is the inversion type for BPSK_TYPE_1 and BPSK_TYPE_2 ? */
        case BPSK_TYPE_1:
        case BPSK_TYPE_2:
            retVal = NOT_OK;
            break;
        case SAT_8PSK_SPECT_NON_INV:
            *cdi_inversion = TUNER_INVERSION_OFF;
            break;
        case SAT_8PSK_SPECT_INV:
            *cdi_inversion = TUNER_INVERSION_ON;
            break;
        case SAT_16APSK_SPECT_NON_INV:
            *cdi_inversion = TUNER_INVERSION_OFF;
            break;
        case SAT_16APSK_SPECT_INV:
            *cdi_inversion = TUNER_INVERSION_ON;
            break;
        case SAT_32APSK_SPECT_NON_INV:
            *cdi_inversion = TUNER_INVERSION_OFF;
            break;
        case SAT_32APSK_SPECT_INV:
            *cdi_inversion = TUNER_INVERSION_ON;
            break;
        default:
            *cdi_inversion= TUNER_INVERSION_AUTO;
            break;

    }
    return retVal;
}

/******************************************************************************
 * Function:      SHIMHDIToCDIRollOffFactor()
 * Inputs:        hdi_rollOff - hdi value of rolloff factor
 *                cdi_rollOff - cdi value of rolloff factor
 * Ouputs:        None
 * Returns:       HDI_STATUS (OK/NOT_OK)
 * Description:   Converts hdi rolloff factor to cdi rolloff factor
 ******************************************************************************/
static HDI_STATUS SHIMHDIToCDIRollOffFactor(ROLLOFF_FACTORS hdi_rollOff,uint8_t *cdi_rollOff)
{
    HDI_STATUS retVal = OK;
    switch(hdi_rollOff)
    {
        case ROLLOFF_0_35:
            *cdi_rollOff = TUNER_ROLL_OFF_0_35;
            break;
        case ROLLOFF_0_25:
            *cdi_rollOff = TUNER_ROLL_OFF_0_25;
            break;
        case ROLLOFF_0_20:
            *cdi_rollOff = TUNER_ROLL_OFF_0_20;
            break;
        case ROLLOFF_AUTO:
            *cdi_rollOff = TUNER_ROLL_OFF_AUTO;
            break;
    }
    return retVal;
}

/******************************************************************************
 * Function:      SHIMGetTunerStatus()
 * Inputs:        device_no - frontend device number
 * Ouputs:        None
 * Returns:       None
 * Description:   Print the tuner params on which the lock was achieved.
 ******************************************************************************/
void SHIMGetTunerStatus(int device_no)
{
    TunerStatus    tunerStatus;
    UBYTE os_err;

    if(isgenie)
    {
          if(TUNER_MODE_SAT_DVB_S == gSATFE.TunerDevice[device_no].ConfiguredMode)
          {
                tunerStatus.mode = TUNER_MODE_SAT_DVB_S;
                OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);    
                   if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_GET_STATUS, &tunerStatus) == -1)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS failed fd = %d, errno = %d ",gSATFE.TunerDevice[device_no].fd,errno);
                }
                else
                {
                    tunerStatus.u.DVBS.frequency =0;
                    tunerStatus.u.DVBS.symbolRate=0;
                    tunerStatus.u.DVBS.berWindow=0;
                    tunerStatus.u.DVBS.berCount=0;
                    tunerStatus.u.DVBS.signalStrength=0;
                    tunerStatus.u.DVBS.signalStatus=0;
                       TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"(GENIE_SUPPORT). DVB_S parameters................................ ");
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.frequency = %u ",tunerStatus.u.DVBS.frequency);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.symbolRate = %u ",tunerStatus.u.DVBS.symbolRate);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berWindow = %u ",tunerStatus.u.DVBS.berWindow);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berCount = %u ",tunerStatus.u.DVBS.berCount);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStrength = %u ",tunerStatus.u.DVBS.signalStrength);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStatus = 0x%X ",tunerStatus.u.DVBS.signalStatus);
                 }
            OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
          }
        else  if (TUNER_MODE_SAT_DVB_S2 == gSATFE.TunerDevice[device_no].ConfiguredMode)
        {
                tunerStatus.mode = TUNER_MODE_SAT_DVB_S2;
                OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);            
                if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_GET_STATUS, &tunerStatus) == -1)
                {
                   TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS failed. fd = %d, errno = %d ",gSATFE.TunerDevice[device_no].fd,errno);
                }
                else
                {
                    tunerStatus.u.DVBS2.frequency =0;
                    tunerStatus.u.DVBS2.symbolRate=0;
                    tunerStatus.u.DVBS2.berWindow=0;
                    tunerStatus.u.DVBS2.berCount=0;
                    tunerStatus.u.DVBS2.signalStrength=0;
                    tunerStatus.u.DVBS2.signalStatus=0;
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"(GENIE_SUPPORT). DVB_S2 parameters................................ ");
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.frequency = %u ",tunerStatus.u.DVBS2.frequency);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.symbolRate = %u ",tunerStatus.u.DVBS2.symbolRate);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berWindow = %u ",tunerStatus.u.DVBS2.berWindow);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berCount = %u ",tunerStatus.u.DVBS2.berCount);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStrength = %u ",tunerStatus.u.DVBS2.signalStrength);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStatus = 0x%X ",tunerStatus.u.DVBS2.signalStatus);
                }
            OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);        
          }
     }
    else
    {
        /* This is just for debugging purpose to print the tuner params on which we have locked */  
           TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got TUNER_EVENT_SYNC_LOCKED event from the tuner for device no %d.  ",device_no);   
        
        if(TUNER_MODE_SAT_DVB_S == gSATFE.TunerDevice[device_no].ConfiguredMode)
        {
              tunerStatus.mode = TUNER_MODE_SAT_DVB_S;
              OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);    
               if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_GET_STATUS, &tunerStatus) == -1)
              {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS failed fd = %d, errno = %d ",gSATFE.TunerDevice[device_no].fd,errno);
              }
              else
              {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"(TUNER_LOCKED). DVB_S parameters................................ ");
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.frequency = %u ",tunerStatus.u.DVBS.frequency);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.symbolRate = %u ",tunerStatus.u.DVBS.symbolRate);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berWindow = %u ",tunerStatus.u.DVBS.berWindow);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berCount = %u ",tunerStatus.u.DVBS.berCount);
                      TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStrength = %u ",tunerStatus.u.DVBS.signalStrength);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStatus = 0x%X ",tunerStatus.u.DVBS.signalStatus);
               }
           OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
        }
          else  if (TUNER_MODE_SAT_DVB_S2 == gSATFE.TunerDevice[device_no].ConfiguredMode)
        {
              tunerStatus.mode = TUNER_MODE_SAT_DVB_S2;
              OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);            
              if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_GET_STATUS, &tunerStatus) == -1)
              {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS failed. fd = %d, errno = %d ",gSATFE.TunerDevice[device_no].fd,errno);
              }
              else
              {
                      TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"(TUNER_LOCKED). DVB_S2 parameters................................ ");
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.frequency = %u ",tunerStatus.u.DVBS2.frequency);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.symbolRate = %u ",tunerStatus.u.DVBS2.symbolRate);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berWindow = %u ",tunerStatus.u.DVBS2.berWindow);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berCount = %u ",tunerStatus.u.DVBS2.berCount);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStrength = %u ",tunerStatus.u.DVBS2.signalStrength);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStatus = 0x%X ",tunerStatus.u.DVBS2.signalStatus);
              }
             OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);        
        }
    }
    
}


/******************************************************************************
 * Function:      SatFrontEndHandle()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       None
 * Description:   Frontend task to monitor the state of the satellite tuner and 
 *                update the status to the core accordingly..
 ******************************************************************************/
void SatFrontEndHandle(struct pollfd *pollfds, int pollval, int *satPollTimeOut)
{
    int device_no =0;
    int tuner_events,rval;
    UBYTE os_err;
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
    UBYTE err;
#endif
    int xconnection_index =0;
    HDI_PL_SAT_FRONT_END_LOCKED_XT  pLocked;
    HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT  pNotLocked;
    TunerStatus    tunerStatus;
    HDI_PL_SAT_FRONT_END_SMATV_CARRIER_STATUS pSmatvStatus;

#ifdef SHIM_CONFIG_ABS_SUPPORT
    TunerStatusABSS tunerStatusABSS;
    tunerStatus.u.reserved = &tunerStatusABSS;
#endif /* SHIM_CONFIG_ABS_SUPPORT */

    bool           is_tuner_status_read = FALSE;
    ULONG timeDiff=0;    

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Number of satellite tuners = %d and pollval :%d",gTotalSatTuners,pollval);

#ifdef ENABLE_SATCR_SUPPORT       
    SHIMUpdateSatCRLockStatus();
#endif

#ifdef ISSUE_DISEQC_ON_SIGNAL_LOSS
    SHIMSendDiseqCommandOnSignalLoss();
#endif
    for (device_no=0;device_no<gTotalSatTuners;device_no++)
    {
    if ((pollval > 0) && (pollfds[device_no].revents & POLLPRI) != 0)
        {
            pollfds[device_no].revents = 0;
            tuner_events = 0;
            pollval--;

            is_tuner_status_read = FALSE;
            
            /* Get the tuner events from the driver */
            OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);

            rval = TUNER_IOCTL (gSATFE.TunerDevice[device_no].fd, TUNER_GET_EVENTS, &tuner_events);

            OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);

            if (rval == 0)
            {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"TUNER_GET_EVENTS %s%d returned 0x%X (CARRIER %s, DEMOD %s, SYNC %s) ",
                  TUNER_DEVICE_NAME, device_no, tuner_events,
                  ((tuner_events & TUNER_EVENT_CARRIER_LOCKED) ? "LOCKED" : "NOT LOCKED"),
                  ((tuner_events & TUNER_EVENT_DEMOD_LOCKED) ? "LOCKED" : "NOT LOCKED"),
                  ((tuner_events & TUNER_EVENT_SYNC_LOCKED) ? "LOCKED" : "NOT LOCKED"));

                  TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SMATV %s ",
                      ((tuner_events & TUNER_EVENT_SMATV_CARRIER_FOUND) ? "CARRIER FOUND" : "NO CARRIER"));

                if(HAS_UNLOCK_EVENTS(tuner_events) && HAS_LOCK_EVENTS(tuner_events))
                {
                    /* we have more than 1 event and these events are opposite */
                    if(TUNER_MODE_SAT_DVB_S == gSATFE.TunerDevice[device_no].ConfiguredMode)
                    {
                        tunerStatus.mode = TUNER_MODE_SAT_DVB_S;
                        OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
                        if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_GET_STATUS, &tunerStatus) == -1)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS failed fd = %d, errno = %d ",gSATFE.TunerDevice[device_no].fd,errno);
                        }
                        else
                        {
                            is_tuner_status_read = TRUE;
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"(TUNER_LOCKED). DVB_S parameters................................ ");
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.frequency = %u ",tunerStatus.u.DVBS.frequency);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.symbolRate = %u ",tunerStatus.u.DVBS.symbolRate);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berWindow = %u ",tunerStatus.u.DVBS.berWindow);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berCount = %u ",tunerStatus.u.DVBS.berCount);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStrength = %u ",tunerStatus.u.DVBS.signalStrength);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStatus = 0x%X ",tunerStatus.u.DVBS.signalStatus);
                            if(tunerStatus.u.DVBS.signalStatus & TUNER_SIGNAL_SYNC)
                            {
                               tuner_events = TUNER_EVENT_SYNC_LOCKED;
                            }
                            else
                            {
                               tuner_events = TUNER_EVENT_SYNC_UNLOCKED;
                            }
                        }
                        OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);                        
                    }
                    else  if (TUNER_MODE_SAT_DVB_S2 == gSATFE.TunerDevice[device_no].ConfiguredMode)
                    {
                        tunerStatus.mode = TUNER_MODE_SAT_DVB_S2;
                        OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);                        
                        if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_GET_STATUS, &tunerStatus) == -1)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS failed. fd = %d, errno = %d ",gSATFE.TunerDevice[device_no].fd,errno);
                        }
                        else
                        {
                            is_tuner_status_read = TRUE;
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"(TUNER_LOCKED). DVB_S2 parameters................................ ");
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.frequency = %u ",tunerStatus.u.DVBS2.frequency);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.symbolRate = %u ",tunerStatus.u.DVBS2.symbolRate);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berWindow = %u ",tunerStatus.u.DVBS2.berWindow);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berCount = %u ",tunerStatus.u.DVBS2.berCount);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStrength = %u ",tunerStatus.u.DVBS2.signalStrength);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStatus = 0x%X ",tunerStatus.u.DVBS2.signalStatus);
                            if(tunerStatus.u.DVBS2.signalStatus & TUNER_SIGNAL_SYNC)
                            {
                                tuner_events = TUNER_EVENT_SYNC_LOCKED;
                            }
                            else
                            {
                                tuner_events = TUNER_EVENT_SYNC_UNLOCKED;
                            }
                        }
                        OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
                    }

    #ifdef SHIM_CONFIG_ABS_SUPPORT
                    else  if (TUNER_MODE_ABS_S == gSATFE.TunerDevice[device_no].ConfiguredMode)
                    {
                        tunerStatus.mode = TUNER_MODE_ABS_S;
                        if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_GET_STATUS, &tunerStatus) == -1)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_STATUS failed. fd = %d, errno = %d ",gSATFE.TunerDevice[device_no].fd,errno);
                        }
                        else
                        {
                            is_tuner_status_read = TRUE;
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"(TUNER_LOCKED). DVB_S2 parameters................................ ");
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.frequency = %u ",((TunerStatusABSS *)tunerStatus.u.reserved)->frequency);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.symbolRate = %u ",((TunerStatusABSS *)tunerStatus.u.reserved)->symbolRate);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berWindow = %u ",((TunerStatusABSS *)tunerStatus.u.reserved)->berWindow);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.berCount = %u ",((TunerStatusABSS *)tunerStatus.u.reserved)->berCount);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStrength = %u ",((TunerStatusABSS *)tunerStatus.u.reserved)->signalStrength);
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.signalStatus = 0x%X ",((TunerStatusABSS *)tunerStatus.u.reserved)->signalStatus);
                            if(tunerStatus.u.DVBS2.signalStatus & TUNER_SIGNAL_SYNC)
                            {
                                tuner_events = TUNER_EVENT_SYNC_LOCKED;
                            }
                            else
                            {
                                tuner_events = TUNER_EVENT_SYNC_UNLOCKED;
                            }
                        }
                    }
    #endif /* SHIM_CONFIG_ABS_SUPPORT */
                    else
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid mode :- 0x%x",gSATFE.TunerDevice[device_no].ConfiguredMode);
                        is_tuner_status_read = FALSE;
                    }
                }
                  
                  
                /* If the event is a SYNC_LOCKED event */
                if (tuner_events & TUNER_EVENT_SYNC_LOCKED)
                {
                    /* Take the semaphore */
                    OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
                    if(os_err != OS_NO_ERR)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d ",os_err);
                        continue;
                    }
#ifndef STBS
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
                    if (TUNER_POLL_INFINITE_TIMEOUT == gSATFE.TunerDevice[device_no].requestTimeInMSec)
#else
                    if ((time_t)-1 == gSATFE.TunerDevice[device_no].requestTime)
#endif
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Lock request is either not valid or deactivated for tuner device no: %d\n",device_no);

                        os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
                        if(os_err != OS_NO_ERR)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost failure %d\n",os_err);
                        }
                        continue;
                    }
#endif
                    for(xconnection_index = 0; xconnection_index < gSATFE.TunerDevice[device_no].num_shares; xconnection_index++)
                    {
#ifdef HDI_TT /* HDI Test Tool */
                        rval = StartDecoders(gSATFE.TunerDevice[device_no].xconnection[xconnection_index]);
                        if(rval != OK)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"StartDecoders returned failure. retval = %d ",rval);
                        }
#endif
                        if((gSATFE.TunerDevice[device_no].in_use == TRUE) && 
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
                            (TUNER_POLL_INFINITE_TIMEOUT != (gSATFE.TunerDevice[device_no].requestTimeInMSec)) &&
#else
                            ((time_t)-1 != (gSATFE.TunerDevice[device_no].requestTime)) &&
#endif
                            ((gSATFE.TunerDevice[device_no].lock_requested == TRUE) ||
                            (gSATFE.TunerDevice[device_no].lock_status == SAT_FRONT_END_NOT_LOCKED))
                        )
                        {
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
                            timeDiff = (OSTimeGetInMilliSecs() - gSATFE.TunerDevice[device_no].requestTimeInMSec);
#else
                            timeDiff = (time(NULL) - gSATFE.TunerDevice[device_no].requestTime);
#endif
                            /* Notify LOCKED status for all the xconnections which has requested for TUNER_TUNE */
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"timeDiff[%lu] Posting FRONT_END_LOCKED for %s%d xconnection=%d to Core ", 
                            timeDiff, TUNER_DEVICE_NAME, device_no, (int)gSATFE.TunerDevice[device_no].xconnection[xconnection_index]);
#ifdef SHIM_GENIE_TOOL_SUPPORT
                            if (!isgenie_RF_CONNECT)
                            {
                                if(gSATFE.TunerDevice[device_no].lock_requested == TRUE)
                                {
                                    pNotLocked.xconnection = gSATFE.TunerDevice[device_no].xconnection[xconnection_index];
                                    pNotLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, pNotLocked.xconnection);
                                    pNotLocked.sat_lock_failure_reason = SAT_NO_SIGNAL;
                                    SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, &pNotLocked,
                                                            (USHORT)sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT)); 
                                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Tuner is locked already, but doing NOT_LOCKED core notification for Xconnection %d as genie RF not connected",
                                              pNotLocked.xconnection);
                                }
                    
    
                            }
                            else
#endif
                            {
                                pLocked.xconnection = gSATFE.TunerDevice[device_no].xconnection[xconnection_index];
                                pLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, pLocked.xconnection);
                                pLocked.locked_rate = gSATFE.TunerDevice[device_no].rate.rate_params_index;
                                SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_LOCKED_XT, &pLocked,
                                                        (USHORT)sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));
                            }
                        }
                        else
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"in_use=%d,lock request=%d,lock status=%d",
                            gSATFE.TunerDevice[device_no].in_use,
                            gSATFE.TunerDevice[device_no].lock_requested,
                            gSATFE.TunerDevice[device_no].lock_status);
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"request time=%lu",gSATFE.TunerDevice[device_no].requestTimeInMSec );
#else
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"request time=%lu",gSATFE.TunerDevice[device_no].requestTime );
#endif                            
                        }
                    }
                                    
                    
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
                    OSSemPend(irkey_sem,OS_NO_TIMEOUT,&err);
                        g_fe_locked = TRUE;
                        HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
                    OSSemPost(irkey_sem);                 
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/
                   

                    /* Set the lock_status to LOCKED */
                    gSATFE.TunerDevice[device_no].lock_status = SAT_FRONT_END_LOCKED;

                    /* As we have posted the LOCKED event to core, reset the lock_requested to FALSE */
                    gSATFE.TunerDevice[device_no].lock_requested = FALSE;

#ifdef SHIM_WORKAROUND_SAT_FE_STABLE_UNLOCK_PERIOD              
                    gSATFE.TunerDevice[device_no].sendNotLocked = FALSE;
#endif

                    /* Release the semaphore */
                    os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
                    if(os_err != OS_NO_ERR)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d ",os_err);
                    }
                    if (is_tuner_status_read == FALSE)
                    {
                        /* Print the tuner params on which the lock was acquired */
                        SHIMGetTunerStatus(device_no);
                    }
                }
            else if (tuner_events & TUNER_EVENT_SYNC_UNLOCKED)
            {
#ifdef SHIM_KAROKE_ZERO_TOLERANCE_FIX            
                if(gSATFE.TunerDevice[device_no].in_use == TRUE)
                {
                    for(xconnection_index = 0; xconnection_index < gSATFE.TunerDevice[device_no].num_shares; xconnection_index++)
                    {
#ifdef SHIM_GENIE_TOOL_SUPPORT
                        if (!isgenie_RF_CONNECT)
                        {
                            /* TO BE REVISTED */
    
                        }
                        else
#endif
                        {
                            pNotLocked.xconnection = gSATFE.TunerDevice[device_no].xconnection[xconnection_index];
                            pNotLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, pNotLocked.xconnection);
                            pNotLocked.sat_lock_failure_reason = SAT_NO_SIGNAL;
                            SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_NO_SIGNAL, &pNotLocked,
                                                    (USHORT)sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT)); 
                        }
                    }     
                }
#endif  /*SHIM_KAROKE_ZERO_TOLERANCE_FIX*/             
                /* Take the semaphore */ 
                OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d ",os_err);
                }
                
                if((gSATFE.TunerDevice[device_no].in_use == TRUE) && 
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
                        (TUNER_POLL_INFINITE_TIMEOUT != (gSATFE.TunerDevice[device_no].requestTimeInMSec))
#else               
                    ((time_t)-1 != (gSATFE.TunerDevice[device_no].requestTime))
#endif /* SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING */

                    )
                {
#ifdef  SHIM_WORKAROUND_SAT_FE_STABLE_UNLOCK_PERIOD

                    gSATFE.TunerDevice[device_no].sendNotLocked = TRUE;
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
                    gSATFE.TunerDevice[device_no].requestTimeInMSec = OSTimeGetInMilliSecs();
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTimeInMSec[%lu]", gSATFE.TunerDevice[device_no].requestTimeInMSec);
#else
                    gSATFE.TunerDevice[device_no].requestTime = time(NULL);
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTime[%lu]", gSATFE.TunerDevice[device_no].requestTime);
#endif /* SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING */

#ifdef SHIM_WORKAROUND_UPDATE_TUNER_NOTLOCKED_STATUS
                        gSATFE.TunerDevice[device_no].lock_status = SAT_FRONT_END_NOT_LOCKED;
#endif /* SHIM_WORKAROUND_UPDATE_TUNER_NOTLOCKED_STATUS */

#else /* ******* !SHIM_WORKAROUND_SAT_FE_STABLE_UNLOCK_PERIOD ***** */
                    /* Check if the time elapsed since requested is more than 2 secs.
                    As per the CDI SPEC, we have to wait for atleast 2 secs before we confirm 
                    locked/unlocked event from the driver */
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
                    if (OSTimeGetInMilliSecs() < (gSATFE.TunerDevice[device_no].requestTimeInMSec + (2 * SHIM_NUM_OF_MSECS_PER_SECOND)) )
#else
                    if (time(NULL) < (gSATFE.TunerDevice[device_no].requestTime + 2) )
#endif  /* SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING */
                    {
                        /* lock_requested is set to FALSE once we got the LOCKED event from driver.
                        but after that within few msec if we receive the NOT_LOCKED event from driver, then 
                        we should post the NOT_LOCKED tuner status to CORE. Following condition is needed to 
                        send the NOT_LOCKED status */
                        if(gSATFE.TunerDevice[device_no].lock_status == SAT_FRONT_END_LOCKED) 
                        {
                            gSATFE.TunerDevice[device_no].lock_requested = true;
                        }                
                        /* As the time elapsed is less than 2 secs. Do not post the event, just store the lock_status */
                        gSATFE.TunerDevice[device_no].lock_status = SAT_FRONT_END_NOT_LOCKED;
                    }
                    else 
                    {
                        gSATFE.TunerDevice[device_no].sendNotLocked = TRUE;
                    }
#endif /*SHIM_WORKAROUND_SAT_FE_STABLE_UNLOCK_PERIOD*/
                }
                else
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got UNLOCKED event for Tuner device %d, which is in deactivated state",device_no);
                    gSATFE.TunerDevice[device_no].lock_status = SAT_FRONT_END_NOT_LOCKED;
                }
                    
    
                /* Release the semaphore */
                os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
                if(os_err != OS_NO_ERR)
                {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d ",os_err);
                }
            }
            else if (tuner_events & TUNER_EVENT_SMATV_CARRIER_FOUND)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_EVENT_SMATV_CARRIER_FOUND req_fre=%d, status_req=%d",
                    gSATFE.TunerDevice[device_no].smatv_carrier_params.carrier_freq,
                    gSATFE.TunerDevice[device_no].smatv_carrier_params.status_requested);

                if( gSATFE.TunerDevice[device_no].smatv_carrier_params.status_requested == TRUE )
                {
                    gSATFE.TunerDevice[device_no].smatv_carrier_params.status_requested = FALSE;
                    /*post carrier status found to core*/
                    pSmatvStatus.carrier_freq = gSATFE.TunerDevice[device_no].smatv_carrier_params.carrier_freq ; // @@ smatv_event_carrier_freq; till the get status ioctl returns proper frequency;
                    pSmatvStatus.carrier_status = SMATV_CARRIER_FOUND;

                    SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_SMATV_CARRIER_STATUS, &pSmatvStatus,
                                        (USHORT)sizeof(HDI_PL_SAT_FRONT_END_SMATV_CARRIER_STATUS));
                }
            }
            else if (tuner_events & TUNER_EVENT_SMATV_NO_CARRIER)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_EVENT_SMATV_NO_CARRIER req_fre=%d, status_req=%d",
                    gSATFE.TunerDevice[device_no].smatv_carrier_params.carrier_freq,
                    gSATFE.TunerDevice[device_no].smatv_carrier_params.status_requested);

                if( gSATFE.TunerDevice[device_no].smatv_carrier_params.status_requested == TRUE )
                {
                    gSATFE.TunerDevice[device_no].smatv_carrier_params.status_requested = FALSE;

                    /*post carrier status found to core*/
                    pSmatvStatus.carrier_freq = gSATFE.TunerDevice[device_no].smatv_carrier_params.carrier_freq ; // @@ smatv_event_carrier_freq; the get status ioctl returns proper frequency
                    pSmatvStatus.carrier_status = SMATV_CARRIER_NOT_FOUND;

                    SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_SMATV_CARRIER_STATUS, &pSmatvStatus,
                                        (USHORT)sizeof(HDI_PL_SAT_FRONT_END_SMATV_CARRIER_STATUS));
                }
            }
            } /* IOCTL TUNER_GET_EVENTS */
            else
            {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TUNER_GET_EVENTS returned failure. errno = %d",errno);
            }
        } /* If (pollval > 0) */

        /* Take the semaphore */  
        OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
        if(os_err != OS_NO_ERR)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d ",os_err);
        }

    /* This is a special case, where CORE has requested for TUNER_TUNE, and
       we got a response of TUNER_EVENT_SYNC_UNLOCKED from the driver before 2 secs.
       In such a situation, we have to wait for 2 secs to confirm that event and then update
       the CORE NOT_LOCKED status */
        if ((gSATFE.TunerDevice[device_no].lock_requested == TRUE)
#ifndef STBS
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
            && (TUNER_POLL_INFINITE_TIMEOUT != (gSATFE.TunerDevice[device_no].requestTimeInMSec))
                && (OSTimeGetInMilliSecs() >= (gSATFE.TunerDevice[device_no].requestTimeInMSec + (2 * SHIM_NUM_OF_MSECS_PER_SECOND) ) )
#else
            && ((time_t)-1 != (gSATFE.TunerDevice[device_no].requestTime))
            && (time(NULL) >= (gSATFE.TunerDevice[device_no].requestTime + 2 ) )
#endif
#endif
            && (gSATFE.TunerDevice[device_no].lock_status != SAT_FRONT_END_LOCKED))
        {
            gSATFE.TunerDevice[device_no].sendNotLocked = TRUE;
        }

    if((gSATFE.TunerDevice[device_no].sendNotLocked == TRUE) 
        && (gSATFE.TunerDevice[device_no].in_use == TRUE) 
#ifdef SHIM_WORKAROUND_SAT_FE_STABLE_UNLOCK_PERIOD
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
        && (OSTimeGetInMilliSecs() >= (gSATFE.TunerDevice[device_no].requestTimeInMSec + (SHIM_WORKAROUND_SAT_FE_STABLE_UNLOCK_PERIOD * SHIM_NUM_OF_MSECS_PER_SECOND)))
#else
        && (time(NULL) >= (gSATFE.TunerDevice[device_no].requestTime + SHIM_WORKAROUND_SAT_FE_STABLE_UNLOCK_PERIOD))
#endif
#else
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
        && (OSTimeGetInMilliSecs() >= (gSATFE.TunerDevice[device_no].requestTimeInMSec + (2 * SHIM_NUM_OF_MSECS_PER_SECOND)))
#else
        && (time(NULL) >= (gSATFE.TunerDevice[device_no].requestTime + 2))
#endif  
#endif  
    )
    {
        /* For all the XConn shared by the tuner, inform NOT_LOCKED status */
        for(xconnection_index = 0; xconnection_index < gSATFE.TunerDevice[device_no].num_shares; xconnection_index++)
        {
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
            timeDiff = (OSTimeGetInMilliSecs() - gSATFE.TunerDevice[device_no].requestTimeInMSec);
#else
            timeDiff = (time(NULL) - gSATFE.TunerDevice[device_no].requestTime);
#endif
        
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"timeDiff[%lu] Posting FRONT_END_NOT_LOCKED for %s%d xconnection=%d to Core ", 
            timeDiff, TUNER_DEVICE_NAME, device_no, (int)gSATFE.TunerDevice[device_no].xconnection[xconnection_index]);

#ifdef HDI_TT /* HDI Test Tool */
            rval = StopDecoders(gSATFE.TunerDevice[device_no].xconnection[xconnection_index]);
            if(rval != OK)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Decoder stop failed%d ",rval);
            }
#endif
#ifdef SHIM_GENIE_TOOL_SUPPORT
            if (!isgenie_RF_CONNECT)
            {
                if(gSATFE.TunerDevice[device_no].lock_requested == TRUE)
                {
                    pNotLocked.xconnection = gSATFE.TunerDevice[device_no].xconnection[xconnection_index];
                    pNotLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, pNotLocked.xconnection);
                    pNotLocked.sat_lock_failure_reason = SAT_NO_SIGNAL ;
                    SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, &pNotLocked,
                                            (USHORT)sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT));
                }
            }
            else
#endif
            {
                pNotLocked.xconnection = gSATFE.TunerDevice[device_no].xconnection[xconnection_index];
                pNotLocked.xconn_handle = HDISHIMGetXconnHandle(PDT_SATFRONTEND, device_no, pNotLocked.xconnection);
                pNotLocked.sat_lock_failure_reason = SAT_NO_SIGNAL ;
                SHIM_TunerOSQPostToCore(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, &pNotLocked,
                          (USHORT)sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT));
            }       

        }

            /* As we have posted the event to the CORE, reset the lock_requested state */
            gSATFE.TunerDevice[device_no].lock_requested = FALSE;
            gSATFE.TunerDevice[device_no].lock_status = SAT_FRONT_END_NOT_LOCKED;
            gSATFE.TunerDevice[device_no].sendNotLocked = FALSE;   
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK           
            OSSemPend(irkey_sem,OS_NO_TIMEOUT,&err);
            if( g_fe_locked != FALSE)
            {
                g_fe_locked = FALSE;
                HDIActivateFrontPanelLED(COMMAND_LED, FALSE); 
            }
            OSSemPost(irkey_sem);
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/        
        }

        /* Release the semaphore */
        os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
        if(os_err != OS_NO_ERR)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d ",os_err);
        }
    }

#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    device_no = SHIM_FindMinimumTimeOutPeriodOfSameFrontEnd(SHIM_SATELLITE_FE);    
#else
    device_no = SHIM_FindMinimumTimeOutPeriodOfSameFrontEnd(FRONTEND_SATELLITE);
#endif

#ifndef SHIM_WORKAROUND_UPDATE_TUNER_NOTLOCKED_STATUS
    if (gSATFE.TunerDevice[device_no].requestTimeInMSec != -1)    
    {
        timeDiff =     (OSTimeGetInMilliSecs() - gSATFE.TunerDevice[device_no].requestTimeInMSec);
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"device_no[%lu] timeDiff[%lu] lock_status[%d]", 
                device_no, timeDiff,gSATFE.TunerDevice[device_no].lock_status);
    }
    else
    {
        timeDiff =     0;
    }

    if ( timeDiff >= TUNER_POLL_FOR_ONE_SECOND
        && gSATFE.TunerDevice[device_no].requestTimeInMSec != 0
        && gSATFE.TunerDevice[device_no].requestTimeInMSec != -1) /* only when tuner is requested.. */
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTimeInMSec[%lu]", 
            gSATFE.TunerDevice[device_no].requestTimeInMSec);    
            
        if (gSATFE.TunerDevice[device_no].lock_status != SAT_FRONT_END_LOCKED
            && timeDiff >= (2 * TUNER_POLL_FOR_ONE_SECOND))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"timeDiff[%lu] since tuner request sent diseqc cmd!! device_no[%lu] requestTimeInMSec[%lu]", 
                timeDiff, device_no, gSATFE.TunerDevice[device_no].requestTimeInMSec);        
        }

        if(gSATFE.TunerDevice[device_no].lock_status == SAT_FRONT_END_LOCKED
            || timeDiff >= (2 * TUNER_POLL_FOR_ONE_SECOND))
        {
            *satPollTimeOut = TUNER_POLL_FOR_ONE_SECOND;    
        }
        else
        {
            *satPollTimeOut = (2 * TUNER_POLL_FOR_ONE_SECOND) - timeDiff;  /* timeDiff: (timeDiff >= 1sec) && (timeDiff < 2sec) */   
        }    
    }
    else
    {
        if(gSATFE.TunerDevice[device_no].lock_status == SAT_FRONT_END_LOCKED
            || timeDiff >= TUNER_POLL_FOR_ONE_SECOND)
        {
            *satPollTimeOut = TUNER_POLL_FOR_ONE_SECOND;    
        }
        else
        {
            *satPollTimeOut = TUNER_POLL_FOR_ONE_SECOND - timeDiff;    /* timeDiff: (timeDiff >= 0) && (timeDiff < 1sec) */ 
        }          
    } 
#else
    timeDiff =     (OSTimeGetInMilliSecs() - gSATFE.TunerDevice[device_no].requestTimeInMSec);

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"device_no[%lu] timeDiff[%lu] requestTimeInMSec[%lu]", 
        device_no, timeDiff, gSATFE.TunerDevice[device_no].requestTimeInMSec);

    if ( timeDiff >= TUNER_POLL_FOR_ONE_SECOND)
    {
        if (timeDiff > (2 * TUNER_POLL_FOR_ONE_SECOND))
        {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ALERT!! time already elapsed!! device_no[%lu] timeDiff[%lu] requestTimeInMSec[%lu]", 
            device_no, timeDiff, gSATFE.TunerDevice[device_no].requestTimeInMSec);        
        }
        *satPollTimeOut = TUNER_POLL_FOR_ONE_SECOND;
    }
    else
    {
        *satPollTimeOut = TUNER_POLL_FOR_ONE_SECOND - timeDiff;    
    }
#endif

    
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"satPollTimeOut[%lu]", *satPollTimeOut);        
#else
    *satPollTimeOut = TUNER_POLL_FOR_ONE_SECOND;
#endif

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
}
#endif

/******************************************************************************
 * Function:      HDISHIM_SetSatSingleRFInletMode(BOOLEAN bSingleRFInletModeFlag)
 * Inputs:        bSingleRFInletModeFlag
 * Ouputs:        None
 * Returns:       HDI_STATUS
 * Description:   Function to change the tuner LNB attachment at runtime to support single RF inlet. 
This is to avoid using power splitter outside the box in case of SATCR which could give two RFs to connect PVR STB. 
In case of Single RF inlet mode, only one RF is connected to the Tuner but shim will short the tuner input internally. 
Core always calls HDISHIM_SetSatSingleRFInletMode with TRUE for SATCR. 
Based on the Shim configuration set by the project, shim will take care whether to short the tuner input internally or not. 
  ******************************************************************************/
HDI_STATUS HDISHIM_SetSatSingleRFInletMode(BOOLEAN bSingleRFInletModeFlag)
{
#ifndef SHIM_CONFIG_SINGLE_RF_LNB
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," bSingleRFInletModeFlag[%d]", bSingleRFInletModeFlag);
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS retval=OK;
    char buff[NOTIFY_FD_BUFFER_SIZE]={0};
    UBYTE os_err=OS_NO_ERR;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY," bSingleRFInletModeFlag[%d]", bSingleRFInletModeFlag);

    if ((bSingleRFInletModeFlag != TRUE) && (bSingleRFInletModeFlag != FALSE))
    {
     TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error");
        return PARAMETER_ERROR;
    }

    do
    {
        if (bSingleRFInletModeFlag)
        {   
            //Single inlet mode
            if (g_SHIM_IsSingleRFInletMode)
            {
               TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Already in Single RF Mode. All tuners connected to LNB %d",SHIM_CONFIG_SINGLE_RF_LNB);
               break;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Going to Single RF Mode. All tuners will be connected to LNB %d",SHIM_CONFIG_SINGLE_RF_LNB);
            
            //Remove the entry in pollfds
            memset(buff,0,sizeof(buff));
            strncpy(buff,STOP_POLLING_SAT_TUNERS,sizeof(buff));
            write(gtunerWriteFifoFd,buff,strlen(buff));

            OSSemPend(g_SHIM_tuner_sync_sem, OS_NO_TIMEOUT, &os_err);
            if( OS_NO_ERR != os_err )
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sat OSSemPend failure %d\n",os_err);
                retval=NOT_OK;
                break;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Removed the poll entries");            
            
            //restart the tuner device
            retval = SHIMRestartSatTunerDevices();
            if (retval != OK){
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMRestartSatTunerDevices failed. return value = %d",retval);
                break;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Restarted the tuners");                       
            
            //attach the tuner to the lnb device
            retval = SHIMAttachSatTunersToSingleInlet();
            if (retval != OK)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMAttachSatTunersToSingleInlet failed. return value = %d",retval);
                break;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Attached to the single inlet");            

            //Add the entries in pollfds
            memset(buff,0,sizeof(buff));
            strncpy(buff,POLL_SAT_TUNERS,sizeof(buff));
            write(gtunerWriteFifoFd,buff,strlen(buff));
            OSSemPend(g_SHIM_tuner_sync_sem, OS_NO_TIMEOUT, &os_err);
            
            if( OS_NO_ERR != os_err )
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sat OSSemPend failure %d\n",os_err);
                retval = NOT_OK;
                break;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Added the satellite tuners to the poll again");            
           
            g_SHIM_IsSingleRFInletMode = true;
        }
        else
        {
            //normal mode
            if (!g_SHIM_IsSingleRFInletMode){
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Already in Normal Mode.");            
                break;
            }

            //Remove the entry in pollfds
            memset(buff,0,sizeof(buff));
            strncpy(buff,STOP_POLLING_SAT_TUNERS,sizeof(buff));
            write(gtunerWriteFifoFd,buff,strlen(buff));

            OSSemPend(g_SHIM_tuner_sync_sem, OS_NO_TIMEOUT, &os_err);
            if( OS_NO_ERR != os_err )
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sat OSSemPend failure %d\n",os_err);
                retval = NOT_OK;
                break;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Removed the poll entries");  
            OSSemPend(g_SHIM_tuner_sem, OS_NO_TIMEOUT, &os_err);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d ",os_err);
            }
            //restart the tuner device
            retval = SHIMRestartSatTunerDevices();
            if (retval != OK)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMRestartSatTunerDevices failed. return value = %d",retval);
                break;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Restarted the tuners");            

            //attach the tuner to the lnb device
            retval = SHIMAttachLNBInNormalMode();
            if (retval != OK)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMAttachLNBInNormalMode failed. return value = %d",retval);
                break;
            }
            /* Release the semaphore */
            OSSemPost(g_SHIM_tuner_sem);

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Attached the tuners in normal mode");            

            //Add the entries in pollfds
            memset(buff,0,sizeof(buff));
            strncpy(buff,POLL_SAT_TUNERS,sizeof(buff));
            write(gtunerWriteFifoFd,buff,strlen(buff));

            OSSemPend(g_SHIM_tuner_sync_sem, OS_NO_TIMEOUT, &os_err);
            if( OS_NO_ERR != os_err )
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sat OSSemPend failure %d\n",os_err);
                retval = NOT_OK;
                break;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Added the tuners to the poll again");            

            g_SHIM_IsSingleRFInletMode = false;
        }
    }while(0);
    
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");

    return retval;
#endif
}

/******************************************************************************
 * Function:     SHIMRestartSatTunerDevices
 * Inputs:        None
 * Ouputs:       None
 * Returns:      HDI_STATUS
 * Description: Function to close all satellite tuner devices and open it to support either single RF inlet mode or normal mode. 
  ******************************************************************************/
#ifdef SAT_FRONTEND_SUPPORTED
HDI_STATUS SHIMRestartSatTunerDevices(void)
{
#ifndef SHIM_CONFIG_SINGLE_RF_LNB
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else

    HDI_STATUS retval=OK;
    int frontEndFD=0;
    int satTunerNo;
    int device_no;
    char driver_path[NDS_MAX_DEV_LENGTH];
    uint32_t modes = 0;
    uint32_t retry_count = 0;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," Total Tuners[%d]",gTotalTuners);
    
    /* Reset the LNB share count. */
    SHIMRestartLnbDevices();
    
    for(device_no = 0; device_no < gTotalTuners; device_no++) 
    {
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        if (typeMap[device_no].type == SHIM_SATELLITE_FE)
        {
            //close the front end device
            if (typeMap[device_no].fd != -1){
                
                sprintf(driver_path, "%s%u", TUNER_DEVICE_NAME, device_no);
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"before close the tuner, device path: %s, fd[%d]",driver_path,typeMap[device_no].fd);

                 if (TUNER_CLOSE(typeMap[device_no].fd) == -1)
                 {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Closing the tuner device :: %d %d\n",device_no, errno);                                        
                    return NOT_OK;
                 }

                typeMap[device_no].fd = -1;
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Closed the tuner device :: %d\n",device_no);            
            }

            /* open the front end device */
            sprintf(driver_path, "%s%u", TUNER_DEVICE_NAME, device_no);
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"before open the tuner, device path : %s",driver_path);            

            if((frontEndFD = TUNER_OPEN(driver_path, O_RDWR))== -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Tuner device no %d not present errno = %d\n", device_no, errno);
                return NOT_OK;
            }
            
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," device num %d, fd = 0x%x OPEN OK\n", device_no, frontEndFD);            

            /* determine if the front end is sat, cable etc */
            if(TUNER_IOCTL(frontEndFD, TUNER_GET_MODES, &modes ) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Can't determine Tuner mode for device no %d errno = %d\n", device_no, errno);
                TUNER_CLOSE(frontEndFD);/* Close the device and continue with the next front device open. */
                continue;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Supported Modes :: %d\n", modes);            

            switch(modes)
            {
                case TUNER_MODE_SAT_DVB_S:
                case TUNER_MODE_SAT_DVB_S2:
                case TUNER_MODE_SAT_DVB_S | TUNER_MODE_SAT_DVB_S2:
                        typeMap[device_no].fd = frontEndFD;
                        satTunerNo = (typeMap[device_no].indexWithinFEType & SHIM_BYTE_MASK_FE_INDEX);
                        
                         gSATFE.TunerDevice[satTunerNo].fd = frontEndFD;
                         gSATFE.TunerDevice[satTunerNo].lock_requested =false;                            
                         gSATFE.TunerDevice[satTunerNo].lock_status = SAT_FRONT_END_NOT_LOCKED;
                         gSATFE.TunerDevice[satTunerNo].ConfiguredMode = 0;          
                         gSATFE.TunerDevice[satTunerNo].mode =0;             
                
                if ( modes  & TUNER_MODE_SAT_DVB_S2 )
                {
                    /* DVBS-2 Support inherits DVBS. Hence when tuner supports DVB-S2 it may also support DVB-S also. */
                    gSATFE.TunerDevice[satTunerNo].mode = modes;
                                gSATFE.TunerDevice[satTunerNo].ConfiguredMode = TUNER_MODE_SAT_DVB_S2;                    
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %s%d is a DVB-S2 tuner",TUNER_DEVICE_NAME,satTunerNo);                                
                }
                else if (modes  & TUNER_MODE_SAT_DVB_S)
                {
                    gSATFE.TunerDevice[satTunerNo].mode |= TUNER_MODE_SAT_DVB_S;
                                gSATFE.TunerDevice[satTunerNo].ConfiguredMode = TUNER_MODE_SAT_DVB_S;                                        
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %s%d is a DVBS tuner",TUNER_DEVICE_NAME,satTunerNo);                                
                }
                break;

                default:
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unkown/Unsupported Tuner mode");
                   break;
            }
        }
#else
        {
            if (gTunerInfo[device_no].fd != -1){
                sprintf(driver_path, "%s%u", TUNER_DEVICE_NAME, device_no);
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"before close the tuner, device path: %s, fd[%d]",driver_path,gTunerInfo[device_no].fd);
                 if (TUNER_CLOSE(gTunerInfo[device_no].fd) == -1)
                 {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Closing the tuner device :: %d %d\n",device_no, errno);
                    return NOT_OK;
                 }
                gTunerInfo[device_no].fd = -1;
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Closed the tuner device :: %d\n",device_no);
            }
            sprintf(driver_path, "%s%u", TUNER_DEVICE_NAME, device_no);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"before open the tuner, device path : %s",driver_path);
            do
            {
                frontEndFD = TUNER_OPEN(driver_path, O_RDWR);
                if (frontEndFD == -1)
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Tuner device no %d open failed, errno = %d\n", device_no, errno);
                    if( (errno == EBUSY)  && (retry_count < TUNER_OPEN_MAX_RETRIES) )
                    {
                        retry_count++;
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Tuner device Busy, retrying open after delay of %d ticks. retry count = %u\n", TUNER_OPEN_RETRY_DELAY, retry_count);
                        OSTimeDly(TUNER_OPEN_RETRY_DELAY);
                    }
                    else
                    {
                        return NOT_OK;
                    }
                }
                else
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Tuner device no %d opened successfully, fd = 0x%x\n", device_no, frontEndFD);
                    break;
                }
            } while (retry_count < TUNER_OPEN_MAX_RETRIES);

            if(TUNER_IOCTL(frontEndFD, TUNER_GET_MODES, &modes ) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Can't determine Tuner mode for device no %d errno = %d\n", device_no, errno);
                TUNER_CLOSE(frontEndFD);/* Close the device and continue with the next front device open. */
                continue;
            }
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Supported Modes :: %d\n", modes);
            switch(modes)
            {
                case TUNER_MODE_SAT_DVB_S:
                case TUNER_MODE_SAT_DVB_S2:
                case TUNER_MODE_SAT_DVB_S | TUNER_MODE_SAT_DVB_S2:
                        gTunerInfo[device_no].fd = frontEndFD;
                        satTunerNo = gTunerInfo[device_no].satFeIndex;
                         gSATFE.TunerDevice[satTunerNo].fd = frontEndFD;
                         gSATFE.TunerDevice[satTunerNo].lock_requested =false;
                         gSATFE.TunerDevice[satTunerNo].lock_status = SAT_FRONT_END_NOT_LOCKED;
                         gSATFE.TunerDevice[satTunerNo].ConfiguredMode = 0;
                         gSATFE.TunerDevice[satTunerNo].mode =0;
                if ( modes  & TUNER_MODE_SAT_DVB_S2 )
                {
                    gSATFE.TunerDevice[satTunerNo].mode = modes;
                                gSATFE.TunerDevice[satTunerNo].ConfiguredMode = TUNER_MODE_SAT_DVB_S2;
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %s%d is a DVB-S2 tuner",TUNER_DEVICE_NAME,satTunerNo);
                }
                else if (modes  & TUNER_MODE_SAT_DVB_S)
                {
                    gSATFE.TunerDevice[satTunerNo].mode |= TUNER_MODE_SAT_DVB_S;
                                gSATFE.TunerDevice[satTunerNo].ConfiguredMode = TUNER_MODE_SAT_DVB_S;
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner device %s%d is a DVBS tuner",TUNER_DEVICE_NAME,satTunerNo);
                }
                break;
                default:
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unkown/Unsupported Tuner mode");
                   break;
            }
        }
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," retval[%d]", retval);
    return retval;
#endif     /* SHIM_CONFIG_SINGLE_RF_LNB */
}

/******************************************************************************
 * Function:    SHIMAttachSatTunersToSingleInlet
 * Inputs:        None
 * Ouputs:       None
 * Returns:      HDI_STATUS
 * Description: Function to attach all satellite tuner devices to single LNB device.
  ******************************************************************************/
HDI_STATUS SHIMAttachSatTunersToSingleInlet(void)
{
#ifndef SHIM_CONFIG_SINGLE_RF_LNB
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS retval=OK;
    int singleRFInletLNB = SHIM_CONFIG_SINGLE_RF_LNB;
    int num_devices=0;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");    

    gSATFE.lnbDevice[singleRFInletLNB].numTunersConnected = 0; /* Reset the LNB share count. */

    for(num_devices = 0; num_devices < gTotalSatTuners; num_devices++)
    {
        if(TUNER_IOCTL(gSATFE.TunerDevice[num_devices].fd, TUNER_ATTACH_LNB,singleRFInletLNB) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SFE - Cannot attach hdi tuner %d to hdi lnb %d\n", num_devices, singleRFInletLNB);
            retval = NOT_OK;
            break;
        }
        else
        {
            gSATFE.TunerDevice[num_devices].lnb_connection_id = singleRFInletLNB;
            gSATFE.lnbDevice[singleRFInletLNB].numTunersConnected++; /* Increment the LNB share count. */
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Front End Init Successfully Attached Tuner-fd[%d] to LNB-fd[%d]",gSATFE.TunerDevice[num_devices].fd,gSATFE.lnbDevice[singleRFInletLNB].fd);            
        }
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," retval[%d]", retval);

    return retval;
#endif
}
/******************************************************************************
 * Function:    HDISHIM_RequestCarrierTone
 * Inputs:      device_no,frequency,requested_range,resolution
 * Ouputs:      None
 * Returns:     HDI_STATUS
 * Description: Function to request the carrier tone as in user specified frequency range.
  ******************************************************************************/
HDI_STATUS HDISHIM_RequestCarrierTone(DEVICE_NO device_no,ULONG frequency,ULONG requested_range,ULONG resolution)
{
    TunerSMATVFindCarrier   tunerCarrier = {0};
    HDI_STATUS retval = OK;
    UBYTE os_err;

    tunerCarrier.mode =  TUNER_MODE_SAT_DVB_S2; /*Carrire is unmodulated so no difference in dvb-s/s2. Refer CDI spec.*/
    tunerCarrier.lowerFrequency = frequency - requested_range; 
    tunerCarrier.upperFrequency = frequency + requested_range; 
    tunerCarrier.resolution = resolution;

    /*@@ Add logic to check that requested frequency does go out of tuner capability limits
     i.e gSATFE.TunerDevice[num_devices].dvbs_tuner_caps.u.DVBS.frequencyMin. If it does, how to handle?*/

    OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);

    if(TUNER_IOCTL(gSATFE.TunerDevice[device_no].fd, TUNER_SMATV_FIND_CARRIER, &tunerCarrier) == -1)
    {
        retval = NOT_OK;
    }
    else
    {
        gSATFE.TunerDevice[device_no].smatv_carrier_params.carrier_freq = frequency;
        gSATFE.TunerDevice[device_no].smatv_carrier_params.status_requested = TRUE;
    }

    OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);

    return retval;
}

#endif


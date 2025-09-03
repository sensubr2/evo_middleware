/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name             :  Fusion 1 (F1)
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name                  :  hdifront_cable.c
 *  Author                      :  
 *  Originated                : 
 *
 *  Description               :  Header file for HDI sat frontend driver
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:13:56  $
 *  $Revision:   1.1  $$Author:   sridharg  $$Date:   Jul 24 2006 14:13:56  $
 ******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=> ULive00770980-[GET LIVE][ON]Signal not recovered on connecting RF back. v1.60
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00797577- CLONE of 770887: Dual mode (cable and ATSC Terrestrial) tuner Implementation v1.90
CQ=>ULive00989805- Spectrum inversion handling  on CABLE platforms v2.14
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
CQ=>ULive01491540-issue 19 changes on clockSync device  CI_332
CQ=>ULive01486621-Initial changes to support for NSR support CI_403
CQ=>ULive01919063 - Changes for nSR feature for cable and terrestrial CI_433
CQ=>ULive02084122 - Fixing the issues found for  tuner and demux caps refactoring CI_469
CQ=>ULive02244982 - Genie Tool Support: Front End Support (CABLE & TERRESTRIAL) CI_515

*/

#include<sys/time.h>
#include "shim_fe_inc.h"
#include "shim_cable_fe_inc.h"
#include "hdishim_pvr.h"
#include "hdishim_demux.h"

/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
 #ifdef CABLE_FRONTEND_SUPPORTED
extern SHIM_CABLE_FE_STATUS  gCABLEFE[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
extern unsigned long gTotalCableTuners;
extern unsigned long uiTunerStableLockPeriod;
extern unsigned long uiTunerNoLockTimeOut;
#endif
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
extern TYPE_MAP typeMap[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
#else
extern SHIM_RF_FRONTEND gTunerInfo[];
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
extern bool isgenie;
    
/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
#ifdef CABLE_FRONTEND_SUPPORTED
void CableFrontEndHandle(struct pollfd *pollfds, int pollval, int *cablePollTimeOut, int numCablePollFds);
static int SHIMHdi2cdi_mod_conversion(int modulation);
 int SHIMCdi2hdi_mod_conversion(int modulation);
static HDI_STATUS getCurrentTunerStatus(DEVICE_NO device_no, TunerStatus *pTunerStatus);
void PostCableFrontEndStatusToCore(CABLE_LOCK_STATUS NewStatus,int frontend_index,TunerStatus *pCurrentTunerParams);
#endif
int getCurrentTimeStamp(unsigned long *timeStamp);
HDI_STATUS HDIGetCableSNRXt(DEVICE_NO device_no, LONG *ratio);
extern HDI_STATUS GetTunerStableLockPeriod(unsigned long *value);
extern OS_STATUS SHIM_TunerOSQPostToCore(ULONG event, void *payload, USHORT payload_size);

#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
#include "shim_usrio_priv.h"
extern OS_EVENT *irkey_sem;
extern bool g_fe_locked ; /*used to know if satellite locked is a success or not*/ 
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/



#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
extern SHIM_RF_FRONTEND gTunerInfo[];
#endif
int getCurrentTimeStamp(unsigned long *timeStamp)
{
    struct timeval current_time;
    int rval = 0;

   *timeStamp = 0;

    rval = gettimeofday(&current_time, 0);
    if((!current_time.tv_sec) && (!current_time.tv_usec))
    {
	TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "current_time value is ZERO");
        return NOT_OK;
    }

    if (rval)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "SCHED: gettimeofday FAILED!!, errno = %d\n", errno);
        return NOT_OK;
    }
    
    *timeStamp = (current_time.tv_sec * 1000 + current_time.tv_usec/1000);

    return OK;
}

#ifdef CABLE_FRONTEND_SUPPORTED
void PostCableFrontEndStatusToCore(CABLE_LOCK_STATUS NewStatus,int frontend_index,TunerStatus *pCurrentTunerParams)
{
    int tuneshareIndex = 0;
    HDI_PL_CABLE_FRONT_END_LOCKED_XT  pLocked;
    HDI_PL_CABLE_FRONT_END_NOT_LOCKED_XT  pNotLocked;

    /* Semaphore is taken in the caller context */    
    if (NewStatus == CABLE_FRONT_END_LOCKED)
    {
        /* For all the XConn's shared by the device post the locked event */
        for(tuneshareIndex = 0; tuneshareIndex < gCABLEFE[frontend_index].num_shares; tuneshareIndex++)
        {
            pLocked.xconnection = gCABLEFE[frontend_index].xconnection[tuneshareIndex];
                              	pLocked.cable_params.frequency = pCurrentTunerParams->u.cable.frequency;
                    		pLocked.cable_params.cable_qam_mode = SHIMCdi2hdi_mod_conversion(pCurrentTunerParams->u.cable.modulation.qam);
                    	    	pLocked.cable_params.symbol_rate = (pCurrentTunerParams->u.cable.symbolRate/1000);           
                    		pLocked.cable_params.code_rate = gCABLEFE[frontend_index].code_rate;
                    		pLocked.cable_params.outer_coding = gCABLEFE[frontend_index].outer_coding;

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Posting TUNER_EVENT_SYNC_LOCKED to the core. XConn = %d \n",pLocked.xconnection);                						
            SHIM_TunerOSQPostToCore(HDI_EV_CABLE_FRONT_END_LOCKED_XT, &pLocked,
            (USHORT)sizeof(HDI_PL_CABLE_FRONT_END_LOCKED_XT));
        }
        gCABLEFE[frontend_index].lock_status = CABLE_FRONT_END_LOCKED;
    }
    else
    {
        /* For all the XConn's shared by the device post the unlocked event */                                             
        for (tuneshareIndex = 0; tuneshareIndex < gCABLEFE[frontend_index].num_shares;tuneshareIndex++)
        {
            pNotLocked.xconnection = gCABLEFE[frontend_index].xconnection[tuneshareIndex];
            		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Posting TUNER_EVENT_SYNC_UNLOCKED to the core. XConn = %d \n",pNotLocked.xconnection);                						
            SHIM_TunerOSQPostToCore(HDI_EV_CABLE_FRONT_END_NOT_LOCKED_XT, &pNotLocked,
            (USHORT)sizeof(HDI_PL_CABLE_FRONT_END_NOT_LOCKED_XT));
        }
        gCABLEFE[frontend_index].lock_status = CABLE_FRONT_END_NOT_LOCKED;
    }

}
#endif


/******************************************************************************
 * Function:      HDIRequestCableLockXt()
 * Inputs:         device no - Identifies the frontend device to be locked.
 *                    cable_p - parameters used for locking
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function allows CORE to request a cable front-end module to lock to a signal
 ******************************************************************************/
HDI_STATUS HDIRequestCableLockXt(DEVICE_NO device_no,DVB_CABLE_PARAMS *cable_p)
{
#ifndef CABLE_FRONTEND_SUPPORTED
    /* If cable front-end is not defined, return FEATURE_NOT_SUPPORTED */
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Status  : FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else 
    unsigned int tuneshareIndex=0;
    HDI_PL_CABLE_FRONT_END_LOCKED_XT  pLocked;
    int rval =0;
    TunerCaps *tunerCaps =NULL;
    TunerTune tuneParam = {0};
    UBYTE os_err = 0;
    SHIM_CABLE_FE_STATUS  *pCableDev = NULL;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No : %d, Freq : %d, Symbol Rate :%d, QAM : %d",device_no,cable_p->frequency,cable_p->symbol_rate,cable_p->cable_qam_mode);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
					device_no = gTunerInfo[device_no].cableFeIndex;
#endif

	if (FALSE == SHIM_IsDeviceInserted(device_no, CABLE))
	{
		return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
	}

    /* Verify if the input parameters are valid */
    if( ( device_no >= gTotalCableTuners ) ||( cable_p == NULL ) )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter Error. device no = %d ",device_no);
        return PARAMETER_ERROR;
    }

    /* Take semaphore to protect concurrent access to the global datastructures  */  
    OSSemPend(gCABLEFE[device_no].cable_fe_sem, OS_NO_TIMEOUT, &os_err);
    if(os_err != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d ",os_err);
        return NOT_OK;
    }

    pCableDev = &gCABLEFE[device_no];

/*
issue19 (3.3.15.13):
modulation(QAM) added newly for CABLE modes ANNEX_C & ANNEX_D.

ANNEX_A : 16,32,64,128,256 QAM(s)
ANNEX_B : 64,256 QAM(s)
ANNEX_C : 64  QAM(s)
ANNEX_D : 2,4,8,16 VSB
*/

	switch (pCableDev->mode)
       {
       	case TUNER_MODE_CAB_ANNEX_A:
              	if (cable_p->cable_qam_mode >= CABLE_QAM16
                         && cable_p->cable_qam_mode <= CABLE_QAM256) /* ANNEX_A : 16,32,64,128,256 QAM(s) */
                     {
                     	rval = 0;
                     }
                     else
                     {
        			TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"unsupported QAM mode received for CABLE ANNEX_A, qam(%d) ",cable_p->cable_qam_mode);                     	
                     }
                break;

       	case TUNER_MODE_CAB_ANNEX_B:
              	if (cable_p->cable_qam_mode != CABLE_QAM64
                         && cable_p->cable_qam_mode != CABLE_QAM256) /* ANNEX_B : 64,256 QAM(s) */
                     {
        			TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"unsupported QAM mode received for CABLE ANNEX_B, qam(%d) ",cable_p->cable_qam_mode);                     	
                     }
                break;

       	case TUNER_MODE_CAB_ANNEX_C:
              	if (cable_p->cable_qam_mode != CABLE_QAM64) /* ANNEX_C : 64  QAM(s) */
                     {
        			TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"unsupported QAM mode received for CABLE ANNEX_C, qam(%d) ",cable_p->cable_qam_mode);                     	
                     }
                break;

       	case TUNER_MODE_CAB_ANNEX_D:
              	if (cable_p->cable_qam_mode != ATSC_8VSB
                       && cable_p->cable_qam_mode != ATSC_16VSB) /* ANNEX_D : 2,4,8,16 VSB, currently 8 &16 VSB modes are available in HDI */
                     {
        			TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"unsupported QAM mode received for CABLE ANNEX_D, qam(%d) ",cable_p->cable_qam_mode);                     	
                     }
                break;
       }



    /* Check if the tuner is already locked for the requested params. If params are same and tuner is
       already locked, return HDI_EV_CABLE_FRONT_END_LOCKED_XT status to CORE */
	if(
#ifndef  SHIM_CONFIG_DEMUX_CAPS_REFACTORING    
       ( typeMap[device_no].active_frontend_type == SHIM_CABLE_FE)
#else
        (gTunerInfo[device_no].active_fe_type==FRONTEND_CABLE)
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/       
       &&
        ( pCableDev->lock_status == CABLE_FRONT_END_LOCKED ) &&
            (pCableDev->frequency == cable_p->frequency ) &&
            (pCableDev->symbol_rate == cable_p->symbol_rate) &&
            (pCableDev->modulation == cable_p->cable_qam_mode) )
    {
        /* Input params are same and tuner is already locked, post LOCKED status on all the Xconn's shared by the tuner */
        for(tuneshareIndex = 0; tuneshareIndex < pCableDev->num_shares; tuneshareIndex++)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner is locked already, doing core notification for Xconnection %d ",pCableDev->xconnection[tuneshareIndex]);
            pLocked.xconnection = pCableDev->xconnection[tuneshareIndex];
            SHIM_TunerOSQPostToCore(HDI_EV_CABLE_FRONT_END_LOCKED_XT, &pLocked,
                    (USHORT)sizeof(HDI_PL_CABLE_FRONT_END_LOCKED_XT));
        }
        /* Since cable front end is in locked state and core is notified, release semaphore and return success */
        OSSemPost(gCABLEFE[device_no].cable_fe_sem);
        return OK; 
    }
    else
    {
        /* Check whether the device is activated. If it is, then perform request lock operation. */
        if (pCableDev->in_use)
        {
            tunerCaps = &gCABLEFE[device_no].tuner_caps;

            /* Verify if the frequency is between frequencyMin and frequencyMax */   
            if ( (cable_p->frequency < tunerCaps->u.cable.frequencyMin) ||
                    (cable_p->frequency > tunerCaps->u.cable.frequencyMax))
            {
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error. device no[%d] Frequency = %d (Min = %d, Max = %d) ",
                    device_no, cable_p->frequency,tunerCaps->u.cable.frequencyMin,tunerCaps->u.cable.frequencyMax);
                
                OSSemPost(gCABLEFE[device_no].cable_fe_sem);
                return PARAMETER_ERROR;
            }

            /* Verify if the symbol rate is between the symbolRateMin and symbolRateMax values */
            if (((cable_p->symbol_rate * CABLE_SYMBOL_RATE_CONVERSION_FACTOR) < tunerCaps->u.cable.symbolRateMin) ||
                    ((cable_p->symbol_rate * CABLE_SYMBOL_RATE_CONVERSION_FACTOR) > tunerCaps->u.cable.symbolRateMax))
            {
        		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"** Parameter error. device no[%d] Symbol_rate = %d symbolRate Min=%d Max=%d \n",
                            device_no, 
                            cable_p->symbol_rate,
                            tunerCaps->u.cable.symbolRateMin,
                            tunerCaps->u.cable.symbolRateMax);
                
                OSSemPost(gCABLEFE[device_no].cable_fe_sem);                
                return PARAMETER_ERROR;
            }   

            /* Copy the input parameters to the cable structure */
            pCableDev->lock_status = CABLE_FRONT_END_NOT_LOCKED;
            pCableDev->lock_requested = TRUE;
            getCurrentTimeStamp(&pCableDev->requestTime);
            pCableDev->modulation = cable_p->cable_qam_mode;
            pCableDev->frequency = cable_p->frequency;
            pCableDev->symbol_rate = cable_p->symbol_rate;
            pCableDev->code_rate = cable_p->code_rate;
            pCableDev->outer_coding = cable_p->outer_coding;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Cable Tuning Parameters Passed  \nFrequency = %d\n \
                    symbol_rate = %d\ncable_qam_mode = %d\ncode rate=%d\nouter_coding = %d",
                    cable_p->frequency,cable_p->symbol_rate,cable_p->cable_qam_mode,cable_p->code_rate,cable_p->outer_coding);

            /* Frame a structure to pass to the driver for tuning */
            tuneParam.u.cable.frequency =  (uint32_t)cable_p->frequency;
            tuneParam.mode = gCABLEFE[device_no].mode;
            tuneParam.u.cable.modulation.qam =  SHIMHdi2cdi_mod_conversion(cable_p->cable_qam_mode);
            tuneParam.u.cable.modulation.analogue = 0;
            tuneParam.u.cable.modulation.psk = 0;
            tuneParam.u.cable.modulation.vsb = 0;
            tuneParam.u.cable.inversion = TUNER_INVERSION_AUTO;
            /*Driver expects symbol rate in symbol per bit*/
            tuneParam.u.cable.symbolRate = (uint32_t)cable_p->symbol_rate*CABLE_SYMBOL_RATE_CONVERSION_FACTOR;
			TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Cable Tuning Parameters to CDI \n device_no[%d] fd[%d] Frequency = %d\n Mode=%d QAM = %dSymbol Rate=%d\n",
					device_no, gCABLEFE[device_no].fd, tuneParam.u.cable.frequency,tuneParam.mode,tuneParam.u.cable.modulation.qam,tuneParam.u.cable.symbolRate);

            /* Now issue the TUNER_TUNE with the parameters passed */
            rval = TUNER_IOCTL(gCABLEFE[device_no].fd, TUNER_TUNE,&tuneParam);
            if ( rval == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to set tune parameters  ");
                OSSemPost(gCABLEFE[device_no].cable_fe_sem);                
                return NOT_OK;
            }

            /* Release the semaphore */
            os_err = (UBYTE)OSSemPost(gCABLEFE[device_no].cable_fe_sem);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d ",os_err);
                return NOT_OK;
            }   

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Successfully issued TUNER_TUNE request" );
            return OK;
        }
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Failed!! Frontend device %d is not Activated ",device_no);

            OSSemPost(gCABLEFE[device_no].cable_fe_sem);
            return NOT_OK;
        }
    }
#endif 
}

/******************************************************************************
 * Function:      HDIRequestCableStatusXt()
 * Inputs:         device no - Identifies the frontend device to be locked.
 *                    cable_status_p - Pointer to lock status of a cable frontend module
 *                    cable_p - Pointer to the cable parameters for which lock was achieved
 * Ouputs:        cable_status_p,cable_p
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function allows CORE to retrieve the current lock status of a cable front-end
 ******************************************************************************/
HDI_STATUS HDIRequestCableStatusXt(DEVICE_NO device_no,
        CABLE_LOCK_STATUS *cable_status_p,
        DVB_CABLE_PARAMS *cable_p)
{
#ifndef CABLE_FRONTEND_SUPPORTED
    /* If cable front-end is not defined, return FEATURE_NOT_SUPPORTED */
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"returning FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else 
    int rval = 0;
    HDI_STATUS status = OK;
    TunerStatus tunerStatus = {0};
    UBYTE os_err = {0};

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No: %d ",device_no);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
						device_no = gTunerInfo[device_no].cableFeIndex;
#endif

	if (FALSE == SHIM_IsDeviceInserted(device_no, CABLE))
	{
		return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
	}

    /* Verify if the input parameters are valid */
    if ((device_no >= gTotalCableTuners ) || ( cable_status_p == NULL ) || ( cable_p ==NULL))
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error. Device number passed = %d  ",device_no);
        return PARAMETER_ERROR;
    }

    /* Take semaphore to protect concurrent access to the global datastructures  */  
    OSSemPend(gCABLEFE[device_no].cable_fe_sem, OS_NO_TIMEOUT, &os_err);
    if(os_err != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d ",os_err);
        return NOT_OK;
    }

    /* Copy the current cable tuner lock status to the cable_status_p variable */
    *cable_status_p = gCABLEFE[device_no].lock_status;

    /* If tuner is locked. Retrieve the tuned parameters and copy them to cable_p, otherwise return null. */
    if( *cable_status_p == CABLE_FRONT_END_LOCKED)
    {
        if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_A)
        {
            tunerStatus.mode = TUNER_MODE_CAB_ANNEX_A;
        }
        else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_B)
        {
            tunerStatus.mode = TUNER_MODE_CAB_ANNEX_B;
        }
        else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_C)
        {
            tunerStatus.mode = TUNER_MODE_CAB_ANNEX_C;
        }
        else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_D)
        {
            tunerStatus.mode = TUNER_MODE_CAB_ANNEX_D;
        }

        /* Get the current TUNER status and the tuned parameters */ 
        rval = TUNER_IOCTL(gCABLEFE[device_no].fd,TUNER_GET_STATUS,&tunerStatus);
        if (rval == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Tuner Get Status Failed. errno = %d",errno);
            status = NOT_OK;
        }
        else
        {
            /* Copy the tuner parameters to the cable_p structure */
            cable_p->frequency = tunerStatus.u.cable.frequency;
            cable_p->cable_qam_mode = tunerStatus.u.cable.modulation.qam;
            cable_p->symbol_rate = tunerStatus.u.cable.symbolRate;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Cable Status Information frequency= %x,  cable_qam_mode =%x symbol_rate = %x ",
                    cable_p->frequency,cable_p->cable_qam_mode,cable_p->symbol_rate);
        }
    }
    else
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Cable front end not locked. ");
        cable_p = NULL;
    }

    /* Release the semaphore */
    os_err = (UBYTE)OSSemPost(gCABLEFE[device_no].cable_fe_sem);
    if(os_err != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d ",os_err);
        return NOT_OK;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status  :%d",status);
    return status;
#endif 
}

/******************************************************************************
 * Function:      HDIGetCableSNRXt()
 * Inputs:         device no - Identifies the frontend device to be locked.
 *                    ratio - pointer to hold the signal to noise ratio 
 * Ouputs:        ratio
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function allows CORE to retrieve Signal to noise ratio of the cable front-end
 ******************************************************************************/
HDI_STATUS HDIGetCableSNRXt(DEVICE_NO device_no, LONG *ratio)
{
	/* This feature is currently not supported */
	TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Feature not supported ");   
	return FEATURE_NOT_SUPPORTED;
}

/******************************************************************************
 * Function:      HDIGetCableCapabilityXt()
 * Inputs:         device no - Identifies the frontend device to be locked.
 *                    cable_capability_p - double pointer to hold the cable front-end capabilities 
 * Ouputs:        cable_capability_p
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function allows CORE to retrieve cable front-end cababilities
 ******************************************************************************/
HDI_STATUS HDIGetCableCapabilityXt(DEVICE_NO device_no,
        CABLE_FRONT_END_CAPS **cable_capability_p)
{
#ifndef CABLE_FRONTEND_SUPPORTED
    /* If cable front-end is not defined, return FEATURE_NOT_SUPPORTED */
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Status  : FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else 
    CABLE_FRONT_END_CAPS cableCaps = {0};

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No: %d",device_no);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
						device_no = gTunerInfo[device_no].cableFeIndex;
#endif

	if (FALSE == SHIM_IsDeviceInserted(device_no, CABLE))
	{
		return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
	}	 

    /* Verify if the input parameters are valid */
    if( ( device_no >= gTotalCableTuners ) || ( cable_capability_p == NULL ) )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error. device no = %d ",device_no);
        return PARAMETER_ERROR;
    }

    /* Copy the tuner capabilities to the cable_capability_p structure */   
    cableCaps.upper_limit = gCABLEFE[device_no].tuner_caps.u.cable.frequencyMax;
    cableCaps.lower_limit = gCABLEFE[device_no].tuner_caps.u.cable.frequencyMin;
    cableCaps.supported_qam_bitmap = SHIMCdi2hdi_mod_conversion(gCABLEFE[device_no].tuner_caps.u.cable.modulations.qam);
    *cable_capability_p = &cableCaps;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status  :OK");
    return OK;
#endif 
}

/******************************************************************************
 * Function:      HDISetCableBandPlanXt()
 * Inputs:         device no - Identifies the frontend device to be locked.
 *                    channel_mode - band plan to use
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  This function allows CORE to set the band plan for the cable front-end
 ******************************************************************************/
HDI_STATUS HDISetCableBandPlanXt(DEVICE_NO device_no,
        CHANNEL_MODE channel_mode)
{

#ifndef CABLE_FRONTEND_SUPPORTED
    /* If cable front-end is not defined, return FEATURE_NOT_SUPPORTED */
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Status  : FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else 

	if (FALSE == SHIM_IsDeviceInserted(device_no, CABLE))
	{
		return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
	}
	
    /* Verify if the input parameters are valid */
    if(device_no >= gTotalCableTuners)
        return PARAMETER_ERROR;

    switch(channel_mode){
        case EUR_UHF:
        case CHI_UHF:
        case USA_UHF:
        case JAP_UHF:
        case AUS_UHF:
        case JAP_VHF:
        case USA_VHF:
            break;
        default:
            return PARAMETER_ERROR;
    }

    /* Insert CDI stuff here */

    return FEATURE_NOT_SUPPORTED;
#endif 
}

#ifdef CABLE_FRONTEND_SUPPORTED
static HDI_STATUS getCurrentTunerStatus(DEVICE_NO device_no, TunerStatus *pTunerStatus)
{
    int rval = 0;
    HDI_STATUS status = OK;

    TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_ENTRY, "device_no  :%d",device_no);
    
    if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_A)
    {
        pTunerStatus->mode = TUNER_MODE_CAB_ANNEX_A;
    }
    else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_B)
    {
        pTunerStatus->mode = TUNER_MODE_CAB_ANNEX_B;
    }
    else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_C)
    {
        pTunerStatus->mode = TUNER_MODE_CAB_ANNEX_C;
    }
    else if(gCABLEFE[device_no].mode & TUNER_MODE_CAB_ANNEX_D)
    {
        pTunerStatus->mode = TUNER_MODE_CAB_ANNEX_D;
    }

	if(isgenie)
	{

		rval = TUNER_IOCTL(gCABLEFE[device_no].fd,TUNER_GET_STATUS,pTunerStatus);
    	if (rval == -1)
    	{
        	TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Tuner Get Status Failed (device no %d). errno = %d\n",device_no,errno);
         	status = NOT_OK;
    	}
    	else
    	{
    		pTunerStatus->u.cable.frequency=0x0;
			pTunerStatus->u.cable.symbolRate=0x0;
            pTunerStatus->u.cable.signalStatus=0x0;
            pTunerStatus->u.cable.berCount=0x0;
            pTunerStatus->u.cable.berWindow=0x0;
			
	    	TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "fd: %d Cable Status frequency= %x,  symbol_rate = %x. signalStatus = 0x%x BERcount:%d BerWindow:%d \n",
            gCABLEFE[device_no].fd, 
            pTunerStatus->u.cable.frequency,
            pTunerStatus->u.cable.symbolRate,
            pTunerStatus->u.cable.signalStatus,
            pTunerStatus->u.cable.berCount,
            pTunerStatus->u.cable.berWindow);
    	}

	}
	else
	{
    	rval = TUNER_IOCTL(gCABLEFE[device_no].fd,TUNER_GET_STATUS,pTunerStatus);
    	if (rval == -1)
    	{
        	TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Tuner Get Status Failed (device no %d). errno = %d\n",device_no,errno);
       		status = NOT_OK;
    	}
   		else		
    	{
	   		TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "fd: %d Cable Status frequency= %x,  symbol_rate = %x. signalStatus = 0x%x BERcount:%d BerWindow:%d \n",
            gCABLEFE[device_no].fd, 
            pTunerStatus->u.cable.frequency,
            pTunerStatus->u.cable.symbolRate,
            pTunerStatus->u.cable.signalStatus,
            pTunerStatus->u.cable.berCount,
            pTunerStatus->u.cable.berWindow);
    	}
	}
    
    TUNER_DBG(ALL_FEATURES, SHIM_LOG_INTERNAL_EXIT, "Status  :%d",status);
    return status;
}

/******************************************************************************
 * Function:      SHIMCableFrontEndTask()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       None
 * Description:  Frontend task to monitor the state of the cable tuner and update 
 *               the status to the core accordingly..
 ******************************************************************************/
void CableFrontEndHandle(struct pollfd *pollfds, int pollval, int *cablePollTimeOut, int numCablePollFds)
{
    int rval;
    int events;
    int pollTimeout = TUNER_POLL_FOR_ONE_SECOND;
    int frontend_index = 0;
    TunerStatus CurrentTunerStatus;    
    unsigned long curTimeStamp;

    CABLE_LOCK_STATUS CurrentCableLockStatus = CABLE_FRONT_END_NOT_LOCKED;
        
    UBYTE os_err;
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
    UBYTE err;
#endif	
    TUNER_DBG(ALL_FEATURES, LOG_FUNCTION_ENTRY, "");

    /* Poll timed out -> Implies we were waiting for the stable lock and the lock is stable now. 
       We have to post the event to the CORE */
    if (pollval == 0) 
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, 
            "timeout!polltime = %d numCablePollFds[%d] gTotalCableTuners[%d] notify: %d",
            pollTimeout,numCablePollFds, gTotalCableTuners, gCABLEFE[frontend_index].bNotifyEventToCore);
        
        for (frontend_index=(gTotalCableTuners-1);
                    frontend_index >=0 && numCablePollFds>0;
                        frontend_index--,numCablePollFds--)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "frontend_index:%d notify: %d",
                frontend_index, gCABLEFE[frontend_index].bNotifyEventToCore);

            OSSemPend(gCABLEFE[frontend_index].cable_fe_sem, OS_NO_TIMEOUT, &os_err);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "OSSemPend failure %d", os_err);
                continue;
            }

            if (gCABLEFE[frontend_index].bNotifyEventToCore)
            { 
                if (getCurrentTunerStatus(frontend_index,&CurrentTunerStatus) == OK)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "signalStatus = 0x%x",
                        CurrentTunerStatus.u.cable.signalStatus);
                    
                    if (CurrentTunerStatus.u.cable.signalStatus & TUNER_SIGNAL_SYNC)
                    {
                        CurrentCableLockStatus = CABLE_FRONT_END_LOCKED;
                    }
                    else
                    {
                        CurrentCableLockStatus = CABLE_FRONT_END_NOT_LOCKED;
                    }

                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "bNotifyEventToCore = %d, in_use = %d ",
                        gCABLEFE[frontend_index].bNotifyEventToCore,gCABLEFE[frontend_index].in_use);
                    /* Check if we have to post any pending event to the core and also make sure that the device is in use by a XConn */

                    if (gCABLEFE[frontend_index].in_use)
                    {   
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH,
                            "CurrentCableLockStatus = %d, lock_status = %d, lock_requested =%d ",
                            CurrentCableLockStatus,gCABLEFE[frontend_index].lock_status,gCABLEFE[frontend_index].lock_requested);

                        /* Make sure that we are not posting the same event to the CORE again */
                        if (CurrentCableLockStatus != gCABLEFE[frontend_index].lock_status || 
                            gCABLEFE[frontend_index].lock_requested)
                        {
     	#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
     			OSSemPend(irkey_sem,OS_NO_TIMEOUT,&err);
			if (CurrentCableLockStatus == CABLE_FRONT_END_LOCKED){
        			g_fe_locked = TRUE;
                                  
     				HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
			}else if (CurrentCableLockStatus == CABLE_FRONT_END_NOT_LOCKED)
			{
			   if( g_fe_locked != FALSE)
			   {
				g_fe_locked = FALSE;
                                
				HDIActivateFrontPanelLED(COMMAND_LED, FALSE); 
			   } 

			}
     			OSSemPost(irkey_sem);				  
     	#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/
                            /* Post event to the CORE */
                            PostCableFrontEndStatusToCore(CurrentCableLockStatus,frontend_index,&CurrentTunerStatus);
                            if (CurrentCableLockStatus == CABLE_FRONT_END_LOCKED)
                            {
                                gCABLEFE[frontend_index].lock_requested = false;
                            }
                        }
                        gCABLEFE[frontend_index].bNotifyEventToCore = FALSE;                                       
                    }
                    else
                    {
                        gCABLEFE[frontend_index].lock_status = CurrentCableLockStatus;
                        gCABLEFE[frontend_index].bNotifyEventToCore = FALSE; 
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Updated CableFeLock Status%d ",
                            CurrentCableLockStatus);
                    }
                }
                else
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "getCurrentTunerStatus returned error.");
                }
            }
            else
            {
                /* This logic is to handle situations when the driver does not post any event after TUNER_TUNE call.
                   In such situations SHIM will wait for 2 secs by default (can be configurable) and then send unlocked event to CORE */
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Cable fd[%d] FE[%d] in-use[%d] lock_req[%d]",
                gCABLEFE[frontend_index].fd, frontend_index, gCABLEFE[frontend_index].in_use, gCABLEFE[frontend_index].lock_requested);

                if ( gCABLEFE[frontend_index].in_use && gCABLEFE[frontend_index].lock_requested)
                {
                    if (getCurrentTimeStamp(&curTimeStamp) ==  NOT_OK)
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "getCurrentTimeStamp returned error.");
                    }
                    else
                    {
                        if ((curTimeStamp - gCABLEFE[frontend_index].requestTime) >= uiTunerNoLockTimeOut)
                        {
                            if (getCurrentTunerStatus(frontend_index,&CurrentTunerStatus) == OK)
                            {
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x",CurrentTunerStatus.u.cable.signalStatus);
                                if (CurrentTunerStatus.u.cable.signalStatus & TUNER_SIGNAL_SYNC)
                                {
                                    CurrentCableLockStatus = CABLE_FRONT_END_LOCKED;
                                }
                                else
                                {
                                    CurrentCableLockStatus = CABLE_FRONT_END_NOT_LOCKED;
                                }

                                /* Post event to the CORE */
                                PostCableFrontEndStatusToCore(CurrentCableLockStatus,frontend_index,&CurrentTunerStatus);
                                gCABLEFE[frontend_index].lock_requested = false;                                                       
     	#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
     			OSSemPend(irkey_sem,OS_NO_TIMEOUT,&err);
			if (CurrentCableLockStatus == CABLE_FRONT_END_LOCKED){
        			g_fe_locked = TRUE;
                                 
     				HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
			}else if (CurrentCableLockStatus == CABLE_FRONT_END_NOT_LOCKED)
			{
			   if( g_fe_locked != FALSE)
			   {
				g_fe_locked = FALSE;
                                
				HDIActivateFrontPanelLED(COMMAND_LED, FALSE); 
			   } 

			}
     			OSSemPost(irkey_sem);				  
     	#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/
                            }
                            else
                            {
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"failed to get signalStatus");                            
                            }                            
                        }                        
                    }     
                }
            }
                            
            os_err = (UBYTE)OSSemPost(gCABLEFE[frontend_index].cable_fe_sem);
            if(os_err != OS_NO_ERR)
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "OSSemPost failure %d",os_err);
            }
        }    
                     
        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Resetting the pollTimeout to POLL_FOR_ONE_SECOND");
        /* Change the poll time back to one second */        
        pollTimeout = TUNER_POLL_FOR_ONE_SECOND;
    }

    for (frontend_index=(gTotalCableTuners-1);frontend_index >=0 && numCablePollFds>0;frontend_index--,numCablePollFds--)
    {
       TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Cable fd[%d] frontend_index[%d] pollval[%d] in_use[%d] req[%d] \n pollfds[%d].revents: [%d]", 
            gCABLEFE[frontend_index].fd, frontend_index, pollval, gCABLEFE[frontend_index].in_use,
            gCABLEFE[frontend_index].lock_requested, frontend_index, pollfds[numCablePollFds-1].revents);
        
        if ((pollval > 0) && ((pollfds[numCablePollFds-1].revents & POLLPRI) != 0))
        {
            events = 0;
            /* Get the events from the driver */
            rval = TUNER_IOCTL (gCABLEFE[frontend_index].fd, TUNER_GET_EVENTS, &events);
            if (rval == 0)
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "CFE - TUNER_GET_EVENTS %s%d returned 0x%X (CARRIER %s, DEMOD %s, SYNC %s)",
                          TUNER_DEVICE_NAME, frontend_index, events,
                          ((events & TUNER_EVENT_CARRIER_LOCKED) ? "LOCKED" : "NOT LOCKED"),
                          ((events & TUNER_EVENT_DEMOD_LOCKED) ? "LOCKED" : "NOT LOCKED"),
                          ((events & TUNER_EVENT_SYNC_LOCKED) ? "LOCKED" : "NOT LOCKED"),
                          ((events & TUNER_EVENT_SCAN_LOCKED) ? "LOCKED" : "NOT LOCKED")
                    );

                OSSemPend(gCABLEFE[frontend_index].cable_fe_sem, OS_NO_TIMEOUT, &os_err);
                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "OSSemPend failure %d",os_err);
                }

                /* Check if it is a SYNC LOCKED event or SYNC_UNLOCKED event */
                if (events & TUNER_EVENT_SYNC_LOCKED )
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "TUNER_EVENT_SYNC_LOCKED event num_shares %d (%d %d)",
                              gCABLEFE[frontend_index].num_shares,
                              gCABLEFE[frontend_index].lock_requested,
                              gCABLEFE[frontend_index].lock_status);
                    
                    CurrentCableLockStatus = CABLE_FRONT_END_LOCKED;
                }
                else if (events & TUNER_EVENT_SYNC_UNLOCKED )
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "TUNER_EVENT_SYNC_UNLOCKED event num_shares %d (%d %d)",
                              gCABLEFE[frontend_index].num_shares,
                              gCABLEFE[frontend_index].lock_requested,
                              gCABLEFE[frontend_index].lock_status);
                    
                    CurrentCableLockStatus = CABLE_FRONT_END_NOT_LOCKED;
                }

                /* If the current tuner status is different to the status posted to the CORE, we have to 
                   wait for a stable lock (100ms) before we post the event. This is to handle the cases when there
                   is a marginal signal and the front end driver is posting repeated lock-unlock events. 
                   After 100 ms (stable lock period), if we do not get any event from the driver we can post that event to the CORE. */
                if(gCABLEFE[frontend_index].in_use)
                {
                    if ((CurrentCableLockStatus != gCABLEFE[frontend_index].lock_status) ||
                        (gCABLEFE[frontend_index].lock_requested == TRUE))
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, "Waiting for stable lock on tuner index %d ",frontend_index);
                        gCABLEFE[frontend_index].bNotifyEventToCore = TRUE;
                        /* Set the poll time to the stable lock time period. If poll times out, we can post the event */
                        pollTimeout = uiTunerStableLockPeriod;
                    }
                }
                else
                {
                    if (events & TUNER_EVENT_SYNC_LOCKED )
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, 
                            "TUNER_EVENT_SYNC_LOCKED :tuner index %d is not in use",frontend_index);
                        gCABLEFE[frontend_index].lock_status =CABLE_FRONT_END_LOCKED;
                    }
                    else if (events & TUNER_EVENT_SYNC_UNLOCKED )
                    {
                        TUNER_DBG(ALL_FEATURES, SHIM_LOG_DEBUG_HIGH, 
                            "TUNER_EVENT_SYNC_UNLOCKED :tuner index %d is not in use ",frontend_index);
                        gCABLEFE[frontend_index].lock_status =CABLE_FRONT_END_NOT_LOCKED;
                    }
                }

                os_err = (UBYTE)OSSemPost(gCABLEFE[frontend_index].cable_fe_sem);
                if(os_err != OS_NO_ERR)
                {
                    TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "OSSemPost returned failure %d",os_err);
                }
            }
            else
            {
                TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "TUNER_GET_EVENTS ioctl failed, rval = %d", rval);
            }
        }
    }
    *cablePollTimeOut = pollTimeout;
    TUNER_DBG(ALL_FEATURES, LOG_FUNCTION_EXIT, "");
}

/******************************************************************************
 * Function:      SHIMHdi2cdi_mod_conversion()
 * Inputs:         modulation - HDI value of modulation
 * Ouputs:        None
 * Returns:       CDI modulation value
 * Description:  This API will return the corresponding CDI modulation value for the HDI value
 ******************************************************************************/
static int SHIMHdi2cdi_mod_conversion(int modulation)
{
	int qam = 0;

	switch(modulation)
	{
		case QAM16:
			qam=TUNER_MODULATION_16_QAM;
			break;
		case QAM32:
			qam = TUNER_MODULATION_32_QAM;
			break;
		case QAM64:
			qam = TUNER_MODULATION_64_QAM;
			break;
		case QAM128:
			qam = TUNER_MODULATION_128_QAM;
			break;
		case QAM256:
			qam = TUNER_MODULATION_256_QAM;
			break;
		default :
			qam = 0;
			TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Modulation value (%d) is not supported",modulation);			
			break;

	}
	return (qam);
}

/******************************************************************************
 * Function:      SHIMCdi2hdi_mod_conversion()
 * Inputs:         modulation - CDI value of modulation
 * Ouputs:        None
 * Returns:       HDI modulation value
 * Description:  This API will return the corresponding HDI modulation value for the CDI value
 ******************************************************************************/
 int SHIMCdi2hdi_mod_conversion(int modulation)
{
	int qam = 0;

	switch(modulation)
	{
		case TUNER_MODULATION_16_QAM:
			qam=QAM16;
			break;
		case TUNER_MODULATION_32_QAM:
			qam = QAM32;
			break;
		case TUNER_MODULATION_64_QAM:
			qam = QAM64;
			break;
		case TUNER_MODULATION_128_QAM:
			qam = QAM128;
			break;
		case TUNER_MODULATION_256_QAM:
			qam = QAM256 ;
			break;
		default :
			qam = 0;
			break;
	}
	return (qam);
}
#endif

/******************************************************************************
 * Function:      HDIRequestAnalogueLock()
 * Inputs:         channel_number 
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED
 * Description:  
 ******************************************************************************/
HDI_STATUS HDIRequestAnalogueLock(USHORT channel_number)
{
#ifndef ANALOGUE_CABLE_FRONTEND_SUPPORTED
	return FEATURE_NOT_SUPPORTED;
#elif !defined ANALOGUE_CABLE_FRONTEND_ACTIVE
	return NOT_OK;
#else 

	/* do parameter checking here */
	if ((channel_number < 1) || (channel_number > 83)){
		return PARAMETER_ERROR;

		/* insert CDI stuff here */

		return OK;
#endif 
	}


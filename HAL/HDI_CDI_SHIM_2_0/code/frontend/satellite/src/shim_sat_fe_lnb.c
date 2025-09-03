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
 *  Project Name        :  Fusion 1 (F1)
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  hdifront_common.c
 *  Author              :  Vijay Chundury
 *  Originated          :  5/1/5
 *
 *  Description         :  Header file for HDI sat frontend driver
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author: sridharg    $$Date:   Sep 11 2008 12:12:00  $
 ******************************************************************************/
/*
CQ=>ULive00621527 - SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00461550 - LNB power ON/OFF functionality     
CQ=>ULive00654632 - Shim 1.0 Changes related to satellite front end needs to be ported to Shim 2.0 - v1.18
CQ=>ULive00654097 - CLONE of 652887: [CUST]No AV when tune to channel having Vertical polarization using Diseq connection - v1.31 
CQ=>ULive00646943 - LNB_VOLTAGE_CONTROL is not allowed to be set when the tone is modulated v1.40 
CQ=>ULive00688926 - CLONE of 680427: [HDDVR] Only one tuner active in Sat CR mode v1.42
CQ=>ULive00767647 - [SHIM2.0]:During SAT CR Installation signal strength and power seen for only one tuner and its NOT Locking - v1.51
CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59
CQ=>ULive00794406=>Middleware changes to support master slave functionality (Clone of ULive00774342) v1.67
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.73
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00859707- SHIM configuration for number of tuner and IP front ends v1.90
CQ=>ULive00894084-Issue with Diseq command when changed from 2LNB to 1LNB on GTSATCR switch's Legacy port v1.94
Removed inline for STBS v2.52
CQ=>ULive01283782 - SHIM 2.0 changes to support Power Management Feature - v2.94
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
CQ=>ULive01459057 - SATCR could not be used when MasterSlave feature is enabled CI_251
CQ=>Ulive01462600 - ABSS Tuner support to CHINA DTH, vCI_277
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 (warnings removal)
CQ=>ULive01506916- SatCR – ‘No signal’ on channel zap in SatCR collision CI_317
CQ=>ULive01739822 - reset LNB when switching from single inlet RF mode(loop through) to normal mode without rebooting  (clone:ULive01736500) - CI_371,CI_372,CI_376
CQ=>ULive01486621-Initial changes to support for NSR support CI_403
CQ=>ULive01942128 - CLONE of 1941912: avoid calling LNB_VOLTAGE_CONTROL IOCTL if SHIM_CONFIG_EUTELSAT_DISEQC_REFACTORING  for SatCR   CI_437
*/
#include <stdio.h>
#include "shim_fe_inc.h"
#include "shim_satellite_fe_inc.h"
#include "hdishim_pvr.h"
#include "hdishim_demux.h"

/* 
 * Increased the delay to 10 using shim config FD because for faster STB like 4K (also multi core)
 * might need an extra delay to make sure diseqc switch is ready 
 */
#ifndef SHIM_CONFIG_ULNB_WAIT_TIME_AFTER_SENDING_DISEQC_COMMAND
#define SHIM_CONFIG_ULNB_WAIT_TIME_AFTER_SENDING_DISEQC_COMMAND 7
#endif

#ifdef SAT_FRONTEND_SUPPORTED
/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
BOOLEAN g_SHIM_IsLNBInitialized = false; /* Used to control reporting of LNB Mode repeatedly */
extern SHIM_SATELLITE_FE_STATUS gSATFE;
extern unsigned long gTotalSatTuners;
#endif
/*STBS specific change to avoid compilation error */
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
extern SHIM_RF_FRONTEND gTunerInfo[];
#endif

/******************************************************************************
 *  Function Prototypes
 ******************************************************************************/
HDI_STATUS    ShimActivateLnb22KHzToneXt(RF_FRONT_ENDS front_end,
        DEVICE_NO device_no,
        BOOLEAN state);


#if 0 /*ADAPT_SHIM_2_HDI_4_0*/
HDI_STATUS    SHIMSendDiseqcCommandXt(DEVICE_NO device_no,
                    USHORT command_len,
                    const BYTE *command,
                    TAG tag);
#else
HDI_STATUS    SHIMSendDiseqcCommandXt(DEVICE_NO device_no,
                    USHORT command_len,
                    const UBYTE *command,
                    TAG tag);
#endif

HDI_STATUS ShimSetLNBPower (DEVICE_NO device_no,BOOLEAN bLNBPower);



#ifdef SAT_FRONTEND_SUPPORTED
HDI_STATUS  HDISelectLnbPolarisationControlXt(RF_FRONT_ENDS front_end,
        DEVICE_NO device_no,
        POLARISATION_MODES mode);
HDI_STATUS    HDISetLnbPolarisationXt(RF_FRONT_ENDS front_end,
        DEVICE_NO device_no,
        POLARISATION signal_polarisation);
HDI_STATUS    HDIActivateLnb22KHzToneXt(RF_FRONT_ENDS front_end,
        DEVICE_NO device_no,
        BOOLEAN state);


HDI_STATUS HDISetSatCRUserBandInfoXt(DEVICE_NO device_no, USHORT band, ULONG Frequency);
HDI_STATUS HDIRequestSatCRLockXt(DEVICE_NO            device_no,
        SHIM_SATCR_LNB_PARAMS     LNB_Parameter,
        MODULATION_PARAMS_EX Modulation_parameters,
        RATE_PARAMS           Rate_parameters);


HDI_STATUS SHIMRequestSatCRLockXt(DEVICE_NO  device_no,
                  SHIM_SATCR_LNB_PARAMS   LNB_Parameter,
                  MODULATION_PARAMS_EX Modulation_parameters,
                  RATE_PARAMS Rate_parameters);


void SHIMInitializeLNBDevices(void);
void SHIMRestartLnbDevices(void);
HDI_STATUS SHIMCloseLNBDevice(void);

HDI_STATUS SHIMLNBConfigureDefaultValues(int lnb_index, int tuner_device_no);
void SHIMUpdateSatCRLockStatus(void);

extern HDI_STATUS SHIMRequestSatLockXtEx(DEVICE_NO device_no,
                     MODULATION_PARAMS_EX *modulation_p,
                     RATE_PARAMS *rate_p);
extern uint8_t SHIMHdiToCdiPolarization(POLARISATION hdipolarization);


#define SHIM_LNB_STATE_ALTERED      (uint32_t)-1

#if defined (SHIM_LNB_USES_CDIDB)

static int shim_lnb_open(int device_nb,char *device_path);
static int shim_lnb_close(int device_nb);
static int shim_lnb_acquire(int device_nb);
static void shim_lnb_release(int device_nb);

#define SHIM_LNB_ACQUIRE_TIMEOUT    0

#define SHIM_LNB_OPEN(dev_nb,dev_name)    shim_lnb_open(dev_nb,dev_name)   
#define SHIM_LNB_ACQUIRE(dev_nb)    shim_lnb_acquire(dev_nb)
#define SHIM_LNB_RELEASE(dev_nb)    shim_lnb_release(dev_nb)
#define SHIM_LNB_CLOSE(dev_nb)    shim_lnb_close(dev_nb)


static int shim_lnb_open(int device_nb,char *device_name)
{
    CDIDB_STATUS cdi_status = CDIDB_SUCCESS;
    
    cdi_status = CDIDB_OpenDevice(device_name,&gSATFE.lnbDevice[device_nb].cdidb_session);

    if (cdi_status != CDIDB_SUCCESS)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CDIDB_OpenDevice Failed, Error : 0x%x",cdi_status);
    }
    else
    {
        cdi_status = 0x00;
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"LNB Opened, Session : %p",
            gSATFE.lnbDevice[device_nb].cdidb_session);
    }

    return cdi_status;    
}



static int shim_lnb_acquire(int device_nb)
{
    CDIDB_STATUS cdi_status = CDIDB_SUCCESS;
    uint32_t lnbstate_size = sizeof(CDIDB_LNBState);
    int retry_count = 1;
    do
    {
        cdi_status = CDIDB_AcquireDevice(gSATFE.lnbDevice[device_nb].cdidb_session,0,
                                   &gSATFE.lnbDevice[device_nb].fd,
                                   &gSATFE.lnbDevice[device_nb].cdidb_state,
                                   &lnbstate_size,
                                   SHIM_LNB_ACQUIRE_TIMEOUT);
        retry_count--;
    }while (cdi_status == CDIDB_ETIMEOUT && retry_count);

    if (cdi_status != CDIDB_SUCCESS)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CDIDB_AcquireDevice failed with error : 0x%x",cdi_status);
    }
    else
    {
        if ((gSATFE.lnbDevice[device_nb].cdidb_state.lnbVoltage != gSATFE.lnbDevice[device_nb].lnbVoltage) ||
            (gSATFE.lnbDevice[device_nb].cdidb_state.lnbTone != gSATFE.lnbDevice[device_nb].lnbTone))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Other CDIDB clients have modified the LNB device state");
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Last SHIM LNB State, Voltage : 0x%x  Tone : 0x%x",
                    gSATFE.lnbDevice[device_nb].lnbVoltage,
                    gSATFE.lnbDevice[device_nb].lnbTone);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Altered LNB State, Voltage : 0x%x  Tone : 0x%x",
                    gSATFE.lnbDevice[device_nb].cdidb_state.lnbVoltage,
                    gSATFE.lnbDevice[device_nb].cdidb_state.lnbTone);

            cdi_status = SHIM_LNB_STATE_ALTERED;
        }
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"LNB Device acquired");
            cdi_status = 0x00;
        }
    }

    return cdi_status;
}


static void shim_lnb_release(int device_nb)
{
    CDIDB_STATUS cdi_status = CDIDB_SUCCESS;
    uint32_t lnbstate_size = sizeof(CDIDB_LNBState);

    gSATFE.lnbDevice[device_nb].cdidb_state.lnbVoltage = gSATFE.lnbDevice[device_nb].lnbVoltage;
    gSATFE.lnbDevice[device_nb].cdidb_state.lnbTone = gSATFE.lnbDevice[device_nb].lnbTone;
    
    cdi_status = CDIDB_ReleaseDevice(gSATFE.lnbDevice[device_nb].cdidb_session,
                              (CDIDeviceState)&gSATFE.lnbDevice[device_nb].cdidb_state,
                               lnbstate_size);

    if (cdi_status != CDIDB_SUCCESS)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CDIDB_ReleaseDevice Failed, Error : 0x%x",cdi_status);
    }
    else
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"LNB Device Released");
    }

    gSATFE.lnbDevice[device_nb].fd = -1;
    
    return ;

}

static int shim_lnb_close(int device_nb)
{
    CDIDB_STATUS cdi_status = CDIDB_SUCCESS;
    cdi_status = CDIDB_CloseDevice (gSATFE.lnbDevice[device_nb].cdidb_session);
    
    if (cdi_status != CDIDB_SUCCESS)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CDIDB_CloseDevice Failed : 0x%x",cdi_status);
    }
    else
    {
        gSATFE.lnbDevice[device_nb].cdidb_session = NULL;
        gSATFE.lnbDevice[device_nb].fd = -1;
        cdi_status = 0x00;
    }

    return cdi_status;
}

#else

static int shim_lnb_open(int device_nb,char *device_path);
static int shim_lnb_close(int device_nb);
/*Latest Arm compilers version >=6, inline specifier allowed on function declarations only.
  inline keywoord is included in definition of PARSER_GEN_ReadChar function, so it is giving linker errors
  For resolving these linker errors added static keyword prefix to inline at function declaration.*/
static inline void shim_lnb_release(int device_nb);
static inline int shim_lnb_acquire(int device_nb);

#define SHIM_LNB_ACQUIRE(dev_nb)    shim_lnb_acquire(dev_nb)
#define SHIM_LNB_RELEASE(dev_nb)    shim_lnb_release(dev_nb)
#define SHIM_LNB_OPEN(dev_nb,dev_name)    shim_lnb_open(dev_nb,dev_name)   
#define SHIM_LNB_CLOSE(dev_nb)    shim_lnb_close(dev_nb)


inline int shim_lnb_acquire(int device_nb)
{
    return 0x0;
}

inline void shim_lnb_release(int device_nb)
{
    return;
}


static int shim_lnb_open(int device_nb,char *device_path)
{
    int status = -1;
    
    gSATFE.lnbDevice[device_nb].fd = TUNER_OPEN(device_path, O_RDWR);

    if (gSATFE.lnbDevice[device_nb].fd == -1)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to open the LNB device %s. errno = %d",device_path,errno);
        status = -1;
    } 
    else
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"LNB device %s is opened successfully",device_path);
        status = 0x00;
    }
    return status;
}

static int shim_lnb_close(int device_nb)
{
    int status;
    
    status = TUNER_CLOSE(gSATFE.lnbDevice[device_nb].fd);
    if (status != 0)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to close the LNB device %d. errno = %d",device_nb,errno);
        status = -1;
    }
    gSATFE.lnbDevice[device_nb].fd = -1;
    return status;   
}

#endif


/******************************************************************************
 * Function:      SHIMInitializeLNBDevices()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       None
 * Description:   Open the LNB Devices and get their capabilities.
 ******************************************************************************/
void SHIMInitializeLNBDevices(void)
{
    int device_no = 0;
    LNBCapsEx capsEx;    
    char driver_path[NDS_MAX_DEV_LENGTH]="";    
    int ret_val = 0;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");

    /* Initialize the numLnbDevices count to 0 */
    gSATFE.numLnbDevices =0;

    /* Now check LNB devices as CDI makes them seperate from front ends */
    for(device_no = 0; device_no < SHIM_CONFIG_NUM_LNB_DEVICES; device_no++)
    {
        /* open the lnb device */
        sprintf(driver_path, "%s%u", LNB_DEVICE_NAME, device_no);
        gSATFE.lnbDevice[device_no].numTunersConnected = 0; /* no tuner connected. */

        if (SHIM_LNB_OPEN(device_no,driver_path) != 0)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to open the LNB device %s",driver_path);
            continue;
        } 

	if ( NULL == gSATFE.lnbDevice[device_no].lnb_sem )
	{
		gSATFE.lnbDevice[device_no].lnb_sem = OSSemCreate(1);

		if(gSATFE.lnbDevice[device_no].lnb_sem ==NULL)
		{
			TUNER_DBG(ALL_FEATURES, SHIM_LOG_ERROR, "Unable to create semaphore for lnb");
			continue;
		}
	}

        ret_val = SHIM_LNB_ACQUIRE(device_no);
        if ( ret_val != 0x00 && ret_val != SHIM_LNB_STATE_ALTERED)
        {
            continue;
        }

        /* Get the LNB Capabilities version supported by the driver */
        if(TUNER_IOCTL(gSATFE.lnbDevice[device_no].fd, LNB_GET_CAPS_EX_VERSIONS, &gSATFE.lnbDevice[device_no].lnbCapsVersion) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Can't determine the LNB Caps Version(LNB_GET_CAPS_EX_VERSIONS)\
                    for device no %d errno = %d",device_no,errno);
            /* It is better to close this since there is an issue while getting the capability. */
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Closing the LNB device %d",device_no);

            SHIM_LNB_RELEASE(device_no);
            SHIM_LNB_CLOSE(device_no);
            continue;
        }

        /* Currently we are supporting LNB_CAP_V1, check if the version is matched */
        if(gSATFE.lnbDevice[device_no].lnbCapsVersion != LNB_CAP_V1){
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"We dont support CAPS version %d which less than V1",gSATFE.lnbDevice[device_no].lnbCapsVersion);
            /* It is better to close this since there is an issue while getting the capability. */
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Closing the LNB device %d",device_no);
            SHIM_LNB_RELEASE(device_no);
            SHIM_LNB_CLOSE(device_no);
            continue;
        }

        capsEx.version = LNB_CAP_V1;
        capsEx.capability = &gSATFE.lnbDevice[device_no].lnb_caps;
        capsEx.capabilitySize = sizeof(LNBCapsV1);

        /* Get the LNB Capabilities */
        if(TUNER_IOCTL(gSATFE.lnbDevice[device_no].fd, LNB_GET_CAPS_EX, &capsEx) == -1){
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"LNB_GET_CAPS_EX - Can't determine LNB extended capabilities \
                    for device no %d errno = %d",device_no,errno);
            /* It is better to close this since there is an issue while getting the capability. */
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Closing the LNB device %d",device_no);
            SHIM_LNB_RELEASE(device_no);
            SHIM_LNB_CLOSE(device_no);
            continue;
        }
        else
        {
            /* Print the capabilities returned by the driver */
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"lnb_caps.diSEqC   :  %d",   gSATFE.lnbDevice[device_no].lnb_caps.diseqc);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"lnb_caps.features :  0x%x", gSATFE.lnbDevice[device_no].lnb_caps.features);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"lnb_caps.voltages :  0x%x", gSATFE.lnbDevice[device_no].lnb_caps.voltages);
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"lnb_caps.tones    :  0x%x", gSATFE.lnbDevice[device_no].lnb_caps.tones);
        }
        /* Release the LNB device */
        SHIM_LNB_RELEASE(device_no);
        
        /* Increment the number of LNB devices opened successfully so far */
        gSATFE.numLnbDevices++; 
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :OK");    
}


/******************************************************************************
 * Function:      SHIMCloseLNBDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the LNB device.
 ******************************************************************************/

HDI_STATUS SHIMCloseLNBDevice(void)
{
   
    HDI_STATUS usRetVal=OK;
    int i;
    int retval = 0;

    for(i = 0; i < SHIM_CONFIG_NUM_LNB_DEVICES; ++i)
    {    
    
        retval = SHIM_LNB_CLOSE(i);
        if(retval == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close LNB Device ");
            usRetVal = NOT_OK;
            
        }
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED LNB Device Successfully");    
        }
    }
    return usRetVal;
}

/******************************************************************************
 * Function:      SHIMLNBConfigureDefaultValues()
 * Inputs:        lnb_index - index of the lnb device
 *                tuner_device_no - index of the tuner device 
 * Ouputs:        None
 * Returns:       On success returns OK else returns NOT_OK
 * Description:   Open the LNB Devices and get their capabilities.
 ******************************************************************************/
HDI_STATUS SHIMLNBConfigureDefaultValues(int lnb_index, int tuner_device_no)
{
    HDI_STATUS retval=OK;
    bool bVoltageSupported= FALSE;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Lnb device no [%d] Tuner device no [%d] g_SHIM_IsLNBInitialized[%d] ",lnb_index,tuner_device_no,g_SHIM_IsLNBInitialized);

    if (!g_SHIM_IsLNBInitialized)
    {
        /* Apply the default LNB Polarization (this varies based on the project */                
        /* Acquire the LNB device */
        retval = SHIM_LNB_ACQUIRE(lnb_index);
        if ( retval != 0x00)
        {
            return NOT_OK;
        }
        gSATFE.lnbDevice[lnb_index].lnbVoltage = DEFAULT_LNB_POLARISATION;
        if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd, LNB_VOLTAGE_CONTROL, &gSATFE.lnbDevice[lnb_index].lnbVoltage) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"LNB_VOLTAGE_CONTROL returned error %d for LNB device %d",errno,lnb_index);
            retval = NOT_OK;
        }

        /* As per the CDI Spec, we have to wait for the Guard Interval(15ms) between two LNB operations */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
        OSTimeDlyInMilliSeconds(15);
#else
        OSTimeDly(2);
#endif

        /* Apply the default tone to select the band (this varies based on the project) */
        gSATFE.lnbDevice[lnb_index].lnbTone = DEFAULT_LNB_BAND;

        if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd, LNB_TONE_CONTROL, &gSATFE.lnbDevice[lnb_index].lnbTone) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"LNB_TONE_CONTROL returned error %d for LNB device %d",errno,lnb_index);
            retval = NOT_OK;
        }


        SHIM_LNB_RELEASE(lnb_index);

        /* Check if the LNB supports Hortizontal/Vertical polarization */     
        if ((gSATFE.lnbDevice[lnb_index].lnb_caps.voltages & LNB_VOLTAGE_18V) || 
            (gSATFE.lnbDevice[lnb_index].lnb_caps.voltages & LNB_VOLTAGE_13V))
        {
            bVoltageSupported = TRUE;
        }
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
        /* If LNB Supports Polarization selection using Voltage, inform CORE about the same */ 
        if (CORESetLnbSupportedModesXt(SATELLITE,tuner_device_no,bVoltageSupported,0,0) != OK)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetLnbSupportedModesXt returned failure for tuner device %d",tuner_device_no);
            retval = NOT_OK;
        }
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
        /* Set the diseq command length to zero */
        gSATFE.lnbDevice[lnb_index].DiSEqC_Command_len = 0;
    }
       
    /* Increment the LNB share count. */
    gSATFE.lnbDevice[lnb_index].numTunersConnected++; 

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :OK");    
    return retval;
}

#ifdef ENABLE_SATCR_SUPPORT
/******************************************************************************
 * Function:      SHIMUpdateSatCRLockStatus()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       None
 * Description:   Check the Tuner lock status and configure the tuner if it is not locked
 *                Incase of SATCR, if the tuner is unlocked sometimes we have to send the 
 *                Diseqc command to lock the tuner
 ******************************************************************************/
void SHIMUpdateSatCRLockStatus()
{
    int device_no;
    HDI_STATUS Status;
    UBYTE os_err;
    SHIM_SATCR_LNB_PARAMS   LNB_Parameter;
    MODULATION_PARAMS_EX    Modulation_parameters;
    RATE_PARAMS             Rate_parameters;

/*  TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");*/

    for (device_no=0;device_no<gTotalSatTuners;device_no++)
    {
            /* Take semaphore to protect concurrent access to the global datastructures  */  
        OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
        if(os_err != OS_NO_ERR)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d ",os_err);
            return;
        }
        /* Makesure that HDISetSatCRUserBandInfoXt was called to set the SATCR information */ 
        if ((gSATFE.satCRDevice[device_no].isDeviceInUse)
            && (gSATFE.satCRDevice[device_no].bSATCRInfoSet == TRUE)
            && (gSATFE.TunerDevice[device_no].lock_status != SAT_FRONT_END_LOCKED)
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
            && (OSTimeGetInMilliSecs() > (gSATFE.TunerDevice[device_no].requestTimeInMSec + (3 * SHIM_NUM_OF_MSECS_PER_SECOND)))
#else
            && (time(NULL) > (gSATFE.TunerDevice[device_no].requestTime + 3))
#endif          
           )
        {
            memcpy(&LNB_Parameter,&gSATFE.satCRDevice[device_no].LNB_Parameter,sizeof(SHIM_SATCR_LNB_PARAMS));
            memcpy(&Modulation_parameters,&gSATFE.satCRDevice[device_no].Modulation_parameters,sizeof(MODULATION_PARAMS_EX));
            memcpy(&Rate_parameters,&gSATFE.satCRDevice[device_no].Rate_parameters,sizeof(RATE_PARAMS));

            Status = SHIMRequestSatCRLockXt(device_no,LNB_Parameter,Modulation_parameters,Rate_parameters);
            if (Status != OK)
            {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIRequestSatCRLockXt returned error %d ",Status);
            }
        }
        os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
        if(os_err != OS_NO_ERR)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d ",os_err);
        }

    }

/*  TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," "); */
    return;
}

/******************************************************************************
 * Function:      HDISetSatCRUserBandInfoXt()
 * Inputs:        device_no        :    Front end device number    
 *                band           :    band to be used in the SATCR
 *                frequency        :    Frequency to be used
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED/HARDWARE_RESTRICTION
 * Description:   This function stores the band and frequency to be applied on the SATCR    
 ******************************************************************************/
HDI_STATUS HDISetSatCRUserBandInfoXt(DEVICE_NO device_no, USHORT band, ULONG Frequency)
{

#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,LOG_WARNING,"Feature not supported"); 
    return FEATURE_NOT_SUPPORTED;
#else
    UBYTE  os_err = OS_NO_ERR;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"device number = %d, band = %d, Frequency = %d",device_no,band,Frequency);

    /* Validate the input parameters */
    if(device_no > (DEVICE_NO)gTotalSatTuners)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend device %d does not exist",(int)device_no);
        return PARAMETER_ERROR;
    }

    if( band > MAX_NUMBER_USER_BANDS )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid band passed. band =%d ",band);
        return PARAMETER_ERROR;
    }

    /* Check if the frequency is in the supported range of SATCR device */
    if((Frequency > MAX_USER_BAND_FREQ) || (Frequency < MIN_USER_BAND_FREQ))
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frequency is not in LIMIT. Frequency = %d",Frequency);
        return PARAMETER_ERROR;
    }

    /* Take semaphore to protect concurrent access to the global datastructures  */      
    OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
    if( OS_NO_ERR != os_err )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure. errno = %d",os_err);
        return NOT_OK;
    }

    /* Copy the parameters in the gSATFE structure, they will be used while sending Diseqc command */
    gSATFE.satCRDevice[device_no].device_no = device_no;
    gSATFE.satCRDevice[device_no].band = band;
    gSATFE.satCRDevice[device_no].BandFrequency = Frequency;
    gSATFE.satCRDevice[device_no].isDeviceInUse = TRUE;

    /* Release the semaphore */
    os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
    if(os_err != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure. errno = %d",os_err);
        return NOT_OK;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status  : OK");
    return OK;
#endif
}


/******************************************************************************
 * Function:      SHIMRequestSatCRLockXt()
 * Inputs:        device_no        :    Front end device number    
 *                LNB_Parameter    :    lnb parameters
 *                Modulation_parameters    :    modulation parameters for the tuner
 *                Rate_parameters       : Rate parameters for the tuner device
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED/HARDWARE_RESTRICTION
 * Description:   This function will send the Diseqc command and will try to lock on the 
 *                corresponding tuner device
 ******************************************************************************/
HDI_STATUS SHIMRequestSatCRLockXt(DEVICE_NO device_no,
                                  SHIM_SATCR_LNB_PARAMS LNB_Parameter,
                                  MODULATION_PARAMS_EX Modulation_parameters,
                                  RATE_PARAMS Rate_parameters)
{
#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else

    USHORT  LNB_number  = 0;
    ULONG   Frequency, Frequency_hex;
    UBYTE    DiSEQCommand[DISEQ_COMMAND_LEN];
    HDI_STATUS Status;
    int32_t   retval = 0;
    uint32_t  lnbVoltage = 0;
    uint32_t  lnbTone    = 0;
    int lnb_index;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Tuner Device No: %d",device_no);

    /* Validate the input parameters */
    if (device_no > (DEVICE_NO)gTotalSatTuners)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend device (%d) does not exist. Returning PARAMETER_ERROR",(int)device_no);
        return PARAMETER_ERROR;
    }

    /* Check if the UserBandInfo was set by calling HDISetSatCRUserBandInfoXt */
    if(!gSATFE.satCRDevice[device_no].isDeviceInUse)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"User Band info not set.");
        return PARAMETER_ERROR;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Request sat lock Ex params");
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.frequency = %u",Modulation_parameters.frequency);
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.symbolRate = %u",Rate_parameters.symbol_rate);
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.fec = %u",Rate_parameters.code_rate);

    if(LNB_Parameter.LNB_band == 0)/*0 - low band, 1 - High band*/
    {
        if(LNB_Parameter.Polarization == VERTICAL)
            LNB_number = 0;
        else
            LNB_number = 2;
    }
    else
    {
        if(LNB_Parameter.Polarization == VERTICAL)
            LNB_number = 1;
        else
            LNB_number = 3;
    }

    /*If Satellite position is 1, it is a request for the next transponder*/
    if(LNB_Parameter.Satellite_position)
    {
        LNB_number += 4;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.bank number = %u",LNB_number);
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"FeStatus.band number = %u",gSATFE.satCRDevice[device_no].band);

    memcpy(&gSATFE.satCRDevice[device_no].Modulation_parameters,&Modulation_parameters,sizeof(MODULATION_PARAMS_EX));
    memcpy(&gSATFE.satCRDevice[device_no].Rate_parameters,&Rate_parameters,sizeof(RATE_PARAMS));
    memcpy(&gSATFE.satCRDevice[device_no].LNB_Parameter,&LNB_Parameter,sizeof(SHIM_SATCR_LNB_PARAMS));
    gSATFE.satCRDevice[device_no].bSATCRInfoSet         = TRUE;

    /*compress the frequency to be sent to the SATCR*/
    Frequency = (gSATFE.satCRDevice[device_no].BandFrequency + Modulation_parameters.frequency)/1000;
    Frequency /= 4;
    Frequency -= 350;

    Frequency_hex = Frequency & 0xFFF;

    DiSEQCommand[0] = 0xE0;  /*Framing byte*/
    DiSEQCommand[1] = 0x10;  /*Address byte*/
    DiSEQCommand[2] = 0x5A;  /*Command byte*/

    /*4th and 5th are data bytes*/
    /*-----------------------------------------------*/
    /*  7  |  6  |  5  |  4  |  3  |  2  |  1  |  0  */
    /*-----------------------------------------------*/
    /*  SATCR number   |  LNB number     | Freq (9:8)*/
    /*-----------------------------------------------*/

    DiSEQCommand[3] = (((gSATFE.satCRDevice[device_no].band & 0x7) << 5) |
            ((LNB_number & 0x7) << 2) |
            ((Frequency_hex & 0x300) >> 8));

    /*Least significant 8 bits of frequency will be the 5th byte*/
    DiSEQCommand[4] = Frequency_hex & 0xFF;

    /*SATCR Diseqc command is sent at a high voltage. It needs a delay of
      15 ms after raising the voltage and before actually sending the command.
      After sending the command, the voltage should be low.
      Intermediate time to send a Diseqc command is 80 ms. And since the
      sendDiseq() is non blocking, we are giving the delay here.
      */

    lnbTone                 = LNB_TONE_NONE;
    lnb_index = gSATFE.TunerDevice[device_no].lnb_connection_id;


    do
    {
        retval = SHIM_LNB_ACQUIRE(lnb_index);
        if (retval != 0)
        {
            return NOT_OK;
        }

        if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd,
                    LNB_TONE_CONTROL,&lnbTone) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL LNB_TONE_CONTROL failed, errno = %d",errno);
            Status =  NOT_OK;
            break;
        }
#ifdef SHIM_LNB_USES_CDIDB
        gSATFE.lnbDevice[lnb_index].lnbTone = lnbTone;
#endif

#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
        OSTimeDlyInMilliSeconds(15);
#else
        OSTimeDly(2);
#endif

        lnbVoltage              = LNB_VOLTAGE_18V;
        if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd,
                    LNB_VOLTAGE_CONTROL,&lnbVoltage) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"LNB_VOLTAGE_CONTROL LNB_CONFIGURE failed, errno = %d",errno);
            Status =  NOT_OK;
            break;
        }

#ifdef SHIM_LNB_USES_CDIDB
        gSATFE.lnbDevice[lnb_index].lnbVoltage - lnbVoltage;
#endif

#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
        OSTimeDlyInMilliSeconds(15);
#else
        OSTimeDly(2);
#endif

        /* Now that high voltage has been applied, send the Diseqc command */
        Status = SHIMSendDiseqcCommandXt(device_no, DISEQ_COMMAND_LEN, DiSEQCommand, NULL);
        if(Status != OK)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Send Diseq command FAILED");
            Status =  NOT_OK;
            break;
        }

        /* We have to wait for a delay of 80 ms as per the protocol */
        OSTimeDly(8);

        lnbTone                 = LNB_TONE_NONE;
        if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd,
                    LNB_TONE_CONTROL,&lnbTone) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL LNB_TONE_CONTROL failed, errno = %d",errno);
            Status =  NOT_OK;
            break;
        }
#ifdef SHIM_LNB_USES_CDIDB
        gSATFE.lnbDevice[lnb_index].lnbTone = lnbTone;
#endif
        lnbVoltage              = LNB_VOLTAGE_13V;
        if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd,
                    LNB_VOLTAGE_CONTROL,&lnbVoltage) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL LNB_VOLTAGE_CONTROL failed, errno = %d",errno);
            Status =  NOT_OK;
            break;
        }
#ifdef SHIM_LNB_USES_CDIDB
        gSATFE.lnbDevice[lnb_index].lnbVoltage = lnbVoltage;
#endif
    }while (FALSE);
    /* TBD - */
    /* Variables are not updated in lnbdevice ... Need to find out why ??? */

    
    SHIM_LNB_RELEASE(lnb_index);

    if (Status != OK)
    {
        return NOT_OK;
    }
    
    /* As we have just sent out the DISEQC command, set the lock status to NOT_LOCKED */
    gSATFE.TunerDevice[device_no].lock_status = SAT_FRONT_END_NOT_LOCKED;
#ifndef STBS
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
    gSATFE.TunerDevice[device_no].requestTimeInMSec = OSTimeGetInMilliSecs();            
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTimeInMSec[%lu]", gSATFE.TunerDevice[device_no].requestTimeInMSec);
#else
    gSATFE.TunerDevice[device_no].requestTime = time(NULL);
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTime[%lu]", gSATFE.TunerDevice[device_no].requestTime);
#endif
#endif
    Modulation_parameters.frequency = gSATFE.satCRDevice[device_no].BandFrequency;

    /* Now tune the tuner, using the modulation and rate params given */
    Status = SHIMRequestSatLockXtEx(device_no,
            &Modulation_parameters,
            &Rate_parameters);
    if(Status != OK)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIRequestSatLockXtEx returned failure");
        return NOT_OK;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  : OK");
    return OK;

#endif
}

/******************************************************************************
 * Function:      HDIRequestSatCRLockXt()
 * Inputs:        device_no        :    Front end device number    
 *                LNB_Parameter    :    lnb parameters
 *                Modulation_parameters    :    modulation parameters for the tuner
 *                Rate_parameters       : Rate parameters for the tuner device
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED/HARDWARE_RESTRICTION
 * Description:   This function will send the Diseqc command and will try to lock on the 
 *                corresponding tuner device
 ******************************************************************************/
HDI_STATUS HDIRequestSatCRLockXt(DEVICE_NO               device_no,
        SHIM_SATCR_LNB_PARAMS     LNB_Parameter,
        MODULATION_PARAMS_EX Modulation_parameters,
        RATE_PARAMS           Rate_parameters)
{
    HDI_STATUS retval;
    UBYTE os_err;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"device_no = %d", device_no);
    /* Take semaphore to protect concurrent access to the global datastructures  */
    OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
    if( OS_NO_ERR != os_err )
    {
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure. errno = %d",os_err);
    return NOT_OK;
    }
    retval = SHIMRequestSatCRLockXt(device_no,
                    LNB_Parameter,
                    Modulation_parameters,
                    Rate_parameters);
    /* Release the semaphore */
    os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
    if(os_err != OS_NO_ERR)
    {
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost failure. errno = %d",os_err);
    return NOT_OK;
    }
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Retval = %d", retval);
    return retval;
}

#endif   /* ENABLE_SATCR_SUPPORT */

void SHIMRestartLnbDevices(void)
{
	uint8_t lnbIndex;

	for(lnbIndex = 0; lnbIndex < SHIM_CONFIG_NUM_LNB_DEVICES; lnbIndex++)
	{
		gSATFE.lnbDevice[lnbIndex].numTunersConnected = 0;
	}
	
	return;
}

#endif   /* SAT_FRONTEND_SUPPORTED */

/******************************************************************************
 * Function:      HDISelectLnbPolarisationControlXt()
 * Inputs:        front_end    :    Identification of front end module
 *                device_no    :    Front end device number    
 *                mode        :    Polarisation mode to be selected
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED/HARDWARE_RESTRICTION
 * Description:   This function allows to control the LNB polarisation
 *                used for RF front end module
 ******************************************************************************/
HDI_STATUS  HDISelectLnbPolarisationControlXt(RF_FRONT_ENDS front_end,
                                                                                                    DEVICE_NO device_no,
                                                                                                    POLARISATION_MODES mode)
{
#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,LOG_WARNING,"Status : FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    int                LNBConnectionId;   

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Frontend = %d, Tuner device no = %d, polarization mode = %d",front_end,device_no,mode);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    device_no = gTunerInfo[device_no].satFeIndex;
#endif

    /* Verify if the front-end passed is SATELLITE or not */ 
    if(front_end != SATELLITE)     
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend device (%d) does not exist. Returning HARDWARE_RESTRICTION",front_end);
        return HARDWARE_RESTRICTION;    
    }

    if (FALSE == SHIM_IsDeviceInserted(device_no, SATELLITE))
    {
        return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
    }

    /* Verify if the device_no is valid */
    if(device_no >= (DEVICE_NO)gTotalSatTuners)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device number %d passed. Returning PARAMETER_ERROR",device_no);
        return PARAMETER_ERROR;
    }

    /* Verify if the mode is within the boundaries */
    if((mode < VOLTAGE_MODE) || (mode > NO_POLARISATION_CONTROL))
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid mode %d passed. Returning PARAMETER_ERROR",mode);
        return PARAMETER_ERROR;
    }

    /* Currently we support only VOLTAGE mode, return if some other mode is passed */
    if((mode == CURRENT_MODE) || (mode == PULSE_MODE))
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Mode %d is not supported. Returning UNSUPPORTED_MODE",mode);
        return UNSUPPORTED_MODE;
    }

    /* Store the polarization mode. This will be used in HDISetLnbPolarisationXt */
        LNBConnectionId = gSATFE.TunerDevice[device_no].lnb_connection_id;
        gSATFE.lnbDevice[LNBConnectionId].polModes = mode;

    if ( mode == VOLTAGE_MODE )
    {
        ShimSetLNBPower(device_no, TRUE);
    }
    else
    {
        ShimSetLNBPower(device_no, FALSE);
    }


    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status  :OK");
    return OK;
#endif
}

/******************************************************************************
 * Function:      HDISetLnbPolarisationXt()
 * Inputs:        front_end    :    Identification of front end module
 *                device_no    :    Front end device number    
 *                signal_polarisation:    Polarisation mode to be selected
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED/HARDWARE_RESTRICTION
 * Description:   This function allows to select the LNB polarisation    
 *                used for RF front end module
 ******************************************************************************/
HDI_STATUS    HDISetLnbPolarisationXt(RF_FRONT_ENDS front_end,
        DEVICE_NO device_no,
        POLARISATION signal_polarisation)
{

#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,LOG_WARNING,"Status : FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else

    UBYTE os_err=OS_NO_ERR;
    HDI_STATUS retval = NOT_OK;
    int lnb_index;
    bool toneModified = FALSE;
#ifdef FEATURE_DAI_SDK
    uint32_t lnbVoltage = LNB_VOLTAGE_NONE;
#endif

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Frontend: %d, Tuner Device No : %d, Polarisation Mode : %d",front_end,device_no,signal_polarisation);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
	device_no = gTunerInfo[device_no].satFeIndex;
#endif

    /* Verify if the front-end passed is SATELLITE or not */ 
    if(front_end != SATELLITE)     
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend device (%d) does not exist. Returning HARDWARE_RESTRICTION",front_end);
        return HARDWARE_RESTRICTION;    
    }

    if (FALSE == SHIM_IsDeviceInserted(device_no, SATELLITE))
    {
        return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
    }

    /* Verify if the device_no is valid */
    if(device_no >= (DEVICE_NO)gTotalSatTuners)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device number %d passed. Returning PARAMETER_ERROR",device_no);
        return PARAMETER_ERROR;
    }

    /* Verify if the signal_polarization is within the supported values */   
    if((signal_polarisation < VERTICAL) || (signal_polarisation > RHCP))
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid signal_polarization %d. Returning PARAMETER_ERROR",signal_polarisation);
        return PARAMETER_ERROR;
    }

#ifndef SHIM_CONFIG_ABS_SUPPORT  /* RHCP and LHCP are supported in ABS-S Tuner */
    /* Currently we are not supporting RHCP/LHCP polarization values */
    if((signal_polarisation == RHCP) || (signal_polarisation == LHCP))
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"signal_polarization %d is not supported. Returning FEATURE_NOT_SUPPORTED",signal_polarisation);
        return FEATURE_NOT_SUPPORTED;
    }
#endif /* SHIM_CONFIG_ABS_SUPPORT */

    /* Take semaphore to protect concurrent access to the global datastructures  */  
    OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
    if( OS_NO_ERR != os_err )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
        return NOT_OK;
    }

    lnb_index = gSATFE.TunerDevice[device_no].lnb_connection_id;

    OSSemPend(gSATFE.lnbDevice[lnb_index].lnb_sem, OS_NO_TIMEOUT, &os_err);	
    if( OS_NO_ERR != os_err )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
	 OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
	return NOT_OK;
    }	

    /* Currently we are supporting only VOLTAGE mode */
    if ((gSATFE.lnbDevice[lnb_index].polModes == PULSE_MODE) ||
            (gSATFE.lnbDevice[lnb_index].polModes == CURRENT_MODE) )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Polarisation mode(Voltage) not supported by the device");
	os_err = (UBYTE) OSSemPost(gSATFE.lnbDevice[lnb_index].lnb_sem);
	if(os_err != OS_NO_ERR)
	{
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
	}		
        OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
        return UNSUPPORTED_MODE;
    }

    /* Check if the polarization is disabled */
    if (gSATFE.lnbDevice[lnb_index].polModes == NO_POLARISATION_CONTROL)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Polarisation control is disabled.");
	os_err = (UBYTE) OSSemPost(gSATFE.lnbDevice[lnb_index].lnb_sem);
	if(os_err != OS_NO_ERR)
	{
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
	}		
        OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
        return POLARISATION_CONTROL_DISABLED;
    }

    /* SGM: revisit */
#if 0
    if (gSATFE.lnbDevice[lnb_index].lnbVoltage == SHIMHdiToCdiPolarization(signal_polarisation))
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Trying to configure the same polarization, hence returning OK");
        return OK;
    }
#endif

    if(gSATFE.lnbDevice[lnb_index].lnb_caps.voltages &  SHIMHdiToCdiPolarization(signal_polarisation))
    {   

        /* Acquire the LNB Device */
        retval = SHIM_LNB_ACQUIRE(lnb_index);
        if (retval == NOT_OK)
        {
		os_err = (UBYTE) OSSemPost(gSATFE.lnbDevice[lnb_index].lnb_sem);
		if(os_err != OS_NO_ERR)
		{
			TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
		}	        
            OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
            return NOT_OK;
        }

        do
        {
            /* As per the CDI Document, if there is continous 22KHz tone applied to the LNB,
               then before we make a call to LNB_VOLTAGE_CONTROL we have to disable the TONE and 
               after we are done with LNB_VOLTAGE_CONTROL, we can re-apply the TONE */
            if (gSATFE.lnbDevice[lnb_index].lnbTone == LNB_TONE_CONTINUOUS)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Disabling the 22KHz tone now... ");
                gSATFE.lnbDevice[lnb_index].lnbTone = LNB_TONE_NONE;
                if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd, LNB_TONE_CONTROL, &gSATFE.lnbDevice[lnb_index].lnbTone) == -1)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"LNB_TONE_CONTROL returned failure. errno = %d",errno);
                    retval = NOT_OK;
                    break;
                }             
                /* As per CDI Spec we have to wait for guard interval time, which is 15 ms */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
                OSTimeDlyInMilliSeconds(15);
#else
                OSTimeDly(2);
#endif
                toneModified = TRUE;
            }

            /* Apply the polarization by calling LNB_VOLTAGE_CONTROL */
#ifdef FEATURE_DAI_SDK
            lnbVoltage = SHIMHdiToCdiPolarization(signal_polarisation);
            if (lnbVoltage != gSATFE.lnbDevice[lnb_index].lnbVoltage)
            {
#endif
                gSATFE.lnbDevice[lnb_index].lnbVoltage = SHIMHdiToCdiPolarization(signal_polarisation);
                if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd, LNB_VOLTAGE_CONTROL, &gSATFE.lnbDevice[lnb_index].lnbVoltage) == -1)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"LNB_VOLTAGE_CONTROL returned failure. errno = %d",errno);
                    retval = NOT_OK;
                }
                else
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Lnb Polarisation configured Successfully");
                    retval = OK;
                }
#ifdef FEATURE_DAI_SDK
            }
            else
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Trying to configure the same polarization");
            }
#endif
            /* If tone was present before setting polarization and was disabled, re-apply the tone */
            if (toneModified)
            {
                /* As per CDI Spec we have to wait for guard interval time, which is 15 ms */

#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
                OSTimeDlyInMilliSeconds(15);
#else
                OSTimeDly(2);
#endif

                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Re-Enabling the 22KHz tone.");
                gSATFE.lnbDevice[lnb_index].lnbTone = LNB_TONE_CONTINUOUS;
                /* Apply the 22KHz tone by calling LNB_TONE_CONTROL */
                if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd, LNB_TONE_CONTROL, &gSATFE.lnbDevice[lnb_index].lnbTone) == -1)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"LNB_TONE_CONTROL returned failure. errno = %d",errno);
                    retval = NOT_OK;
                    break;
                }                
            }
        }while (FALSE);
        SHIM_LNB_RELEASE(lnb_index);
    }
    else
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Tuner does not support the requested polarisation %d",signal_polarisation);
        retval = NOT_OK;
    }

	os_err = (UBYTE) OSSemPost(gSATFE.lnbDevice[lnb_index].lnb_sem);
	if(os_err != OS_NO_ERR)
	{
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
		retval = NOT_OK;
	}

    /* Release the semaphore */
    os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
    if(os_err != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
        return NOT_OK;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status  :%d",retval);

    return retval;
#endif
}
/******************************************************************************
 * Function:      ShimActivateLnb22KHzToneXt()
 * Inputs:        front_end    :    Identification of front end module
 *                device_no    :    Front end device number    
 *                state :    True to apply the 22KHz tone and false to disable it
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED/HARDWARE_RESTRICTION
 * Description:   This function allows to activate a tone which will    
 *                select between one of two LNB oscillators for a front-end module
 ******************************************************************************/
HDI_STATUS    ShimActivateLnb22KHzToneXt(RF_FRONT_ENDS front_end,
                                        DEVICE_NO device_no,
                                        BOOLEAN state)
{
#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else 
    HDI_STATUS retval = NOT_OK;
    int lnb_index;
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No : %d, Front End  :%d,State : %d",device_no,front_end,state);

    lnb_index = gSATFE.TunerDevice[device_no].lnb_connection_id;


    /* If state is set to true, then we have to enable 22Khz tone(High band) */
    if((TRUE == state) && (gSATFE.lnbDevice[lnb_index].lnb_caps.tones & LNB_TONE_CONTINUOUS))
    {
        gSATFE.lnbDevice[lnb_index].lnbTone = LNB_TONE_CONTINUOUS;
        /* Apply the 22KHz tone by setting LNB_TONE_CONTINUOUS */
        if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd, LNB_TONE_CONTROL, &gSATFE.lnbDevice[lnb_index].lnbTone) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL LNB_TONE_CONTROL for LNB_TONE_CONTINUOUS failed. errno = %d",errno);
            retval =  NOT_OK;
        }
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"LNB is successfully configured to High Band");
            retval= OK;
        }
    }

    else if(gSATFE.lnbDevice[lnb_index].lnb_caps.tones & LNB_TONE_NONE)
    {
        gSATFE.lnbDevice[lnb_index].lnbTone = LNB_TONE_NONE;
        /* Disable the tone by setting LNB_TONE_NONE*/
        if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd, LNB_TONE_CONTROL, &gSATFE.lnbDevice[lnb_index].lnbTone) == -1)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL LNB_TONE_CONTROL for LNB_TONE_NONE failed. errno = %d",errno);
            retval =  NOT_OK;
        }
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"LNB is successfully configured to Low Band");
            retval= OK;
        }
    }
    else
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"LNB Device does not support TONE Control");
        retval = FEATURE_NOT_SUPPORTED;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status  :%d",retval);
    return retval;

#endif
}

/******************************************************************************
 * Function:      HDIActivateLnb22KHzToneXt()
 * Inputs:        front_end    :    Identification of front end module
 *                device_no    :    Front end device number    
 *                state :    True to apply the 22KHz tone and false to disable it
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED/HARDWARE_RESTRICTION
 * Description:   This function allows to activate a tone which will    
 *                select between one of two LNB oscillators for a front-end module
 ******************************************************************************/
HDI_STATUS    HDIActivateLnb22KHzToneXt(RF_FRONT_ENDS front_end,
        DEVICE_NO device_no,
        BOOLEAN state)
{
#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else 
    int lnb_index;
    HDI_STATUS retval = NOT_OK;
    UBYTE os_err=OS_NO_ERR;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No : %d, Front End  :%d,State : %d",device_no,front_end,state);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
   device_no = gTunerInfo[device_no].satFeIndex;
#endif

    /* Verify if the front-end passed is SATELLITE or not */ 
    if(front_end != SATELLITE)     
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Frontend device (%d) does not exist. Returning HARDWARE_RESTRICTION",front_end);
        return HARDWARE_RESTRICTION;    
    }

    if (FALSE == SHIM_IsDeviceInserted(device_no, SATELLITE))
    {
        return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
    }

    /* Verify if the device number is valid */
    if(device_no >= (DEVICE_NO)gTotalSatTuners)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid device number %d passed. Returning PARAMETER_ERROR",device_no);
        return PARAMETER_ERROR;
    }

    if ((state != TRUE) && (state != FALSE))
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid parameter");
        return PARAMETER_ERROR;
    }

    /* Take semaphore to protect concurrent access to the global datastructures  */  
    OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
    if( OS_NO_ERR != os_err )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
        return NOT_OK;
    }

    lnb_index = gSATFE.TunerDevice[device_no].lnb_connection_id;

	OSSemPend(gSATFE.lnbDevice[lnb_index].lnb_sem, OS_NO_TIMEOUT, &os_err);	
	if( OS_NO_ERR != os_err )
	{
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
		retval = NOT_OK;		
	}
		
    retval = SHIM_LNB_ACQUIRE(lnb_index);
    if (retval == OK)
    {
        retval = ShimActivateLnb22KHzToneXt(front_end, device_no, state);
        SHIM_LNB_RELEASE(lnb_index);
    }
    else
    {
        retval = NOT_OK;
    }
   
	os_err = (UBYTE)OSSemPost(gSATFE.lnbDevice[lnb_index].lnb_sem);
	if(os_err != OS_NO_ERR)
	{
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
		retval = NOT_OK;
	}		
   
        /* Release the semaphore */
    os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
    if(os_err != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
        retval= NOT_OK;
    }
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status  :%d",retval);
    return retval;
#endif
}

/******************************************************************************
 * Function:      SHIMSendDiseqcCommandXt()
 * Inputs:        device_no        :    Front end device number    
 *                command_len    :    Number of bytes in the command string
 *                command        :    Diseqc command to be sent
 *                tag           : identifies the command (usually the XConn)  
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED/HARDWARE_RESTRICTION
 * Description:   This function sends Diseqc command to specified front-end    
 ******************************************************************************/
#if 0 /*ADAPT_SHIM_2_HDI_4_0*/
HDI_STATUS    SHIMSendDiseqcCommandXt(DEVICE_NO device_no,
                    USHORT command_len,
                    const BYTE *command,
                    TAG tag)
#else
HDI_STATUS    SHIMSendDiseqcCommandXt(DEVICE_NO device_no,
                    USHORT command_len,
                    const UBYTE *command,
                    TAG tag)
#endif
{
#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else 
    SHIM_SAT_TUNER_DEVICE    *pSatDev;
    HDI_STATUS retval = NOT_OK;
    BOOLEAN tone_control = FALSE;
    uint32_t lnbTone;
    int lnb_index;
    UBYTE os_err;
#ifdef SHIM_CONFIG_EUTELSAT_DISEQC_REFACTORING
    uint32_t lnbVoltage;              /* Voltage apply on LNB */ 
#endif /* SHIM_CONFIG_EUTELSAT_DISEQC_REFACTORING */

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Tuner Device No : %d, CommandLength : %d",device_no,command_len);

    if (FALSE == SHIM_IsDeviceInserted(device_no, SATELLITE))
    {
        return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
    }

    /* Validate the input parameters */
    if(device_no >= gTotalSatTuners)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid parameter");
        return PARAMETER_ERROR;
    }

    pSatDev = &gSATFE.TunerDevice[device_no];
    lnb_index = gSATFE.TunerDevice[device_no].lnb_connection_id;

	OSSemPend(gSATFE.lnbDevice[lnb_index].lnb_sem, OS_NO_TIMEOUT, &os_err);	
	if( OS_NO_ERR != os_err )
	{
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
		return NOT_OK;		
	}	

    retval = SHIM_LNB_ACQUIRE(lnb_index);
    if (retval != OK)
    {
	os_err = (UBYTE)OSSemPost(gSATFE.lnbDevice[lnb_index].lnb_sem);
	if(os_err != OS_NO_ERR)
	{
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
	}	
    
        return NOT_OK;
    }
    
       /* SGM: Check with babu, whether to use mode or ConfiguredMode here ? */
    if ((TUNER_MODE_SAT_DVB_S & gSATFE.TunerDevice[device_no].mode) || 
            (TUNER_MODE_SAT_DVB_S2 & gSATFE.TunerDevice[device_no].mode))
    {
        /* Check if the LNB controller supports diseq protocol or not */
        if (gSATFE.lnbDevice[lnb_index].lnb_caps.diseqc)
        {
            if ( NULL != command 
                        && command_len > 0)
            {
                    memcpy(gSATFE.lnbDevice[lnb_index].DiSEqC_Command,command,command_len);
                    gSATFE.lnbDevice[lnb_index].DiSEqC_Command_len = command_len;
                    gSATFE.lnbDevice[lnb_index].tag = tag;                       
            }
            else
            {
               memset(&gSATFE.lnbDevice[lnb_index].DiSEqC_Command,0x0,DISEQ_COMMAND_LEN);
                       gSATFE.lnbDevice[lnb_index].DiSEqC_Command_len = 0;
                    gSATFE.lnbDevice[lnb_index].tag = NULL;

                TUNER_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Received Null diseq command");
				
		os_err = (UBYTE)OSSemPost(gSATFE.lnbDevice[lnb_index].lnb_sem);
		if(os_err != OS_NO_ERR)
		{
			TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
		}	
				
                        SHIM_LNB_RELEASE(lnb_index);                       
                       return OK;
            }

            if(command_len < DISEQ_COMMAND_LEN)/*This fix is only for DISEQC for Universal LNBS*/
            { 
                lnbTone = gSATFE.lnbDevice[lnb_index].lnbTone;
                if (lnbTone == LNB_TONE_CONTINUOUS)
                {
                    tone_control = TRUE;
                }
                else if (lnbTone == LNB_TONE_NONE)
                {
                    tone_control = FALSE;                                                    
                }

                /* Disable the tone */
                if (tone_control == TRUE)
                {
                    ShimActivateLnb22KHzToneXt(SATELLITE, device_no, false);
                }
                /* Wait for the guard interval (15 ms) */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
                OSTimeDlyInMilliSeconds(15);
#else
                OSTimeDly(2);
#endif
            }

#ifdef SHIM_CONFIG_EUTELSAT_DISEQC_REFACTORING
	    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"lnbVoltage[%lu]", gSATFE.lnbDevice[lnb_index].lnbVoltage);
		if(command_len < DISEQ_COMMAND_LEN)/*This fix is only for DISEQC for Universal LNBS*/
		{ 

	     /* Check if the polarization is disabled */
	    if (gSATFE.lnbDevice[lnb_index].polModes != NO_POLARISATION_CONTROL)
	    {
			if (((gSATFE.lnbDevice[lnb_index].DiSEqC_Command[3] & (0x02)) >> 1) == 0x00)
			{
	    			TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"apply LNB_VOLTAGE_13V");
				lnbVoltage = LNB_VOLTAGE_13V;
			}
			else if (((gSATFE.lnbDevice[lnb_index].DiSEqC_Command[3] & (0x02)) >> 1) == 0x01)
			{
	    			TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"apply LNB_VOLTAGE_18V");
				lnbVoltage = LNB_VOLTAGE_18V;
			}

	            /* Apply the polarization by calling LNB_VOLTAGE_CONTROL */
	            if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd, LNB_VOLTAGE_CONTROL, &lnbVoltage) == -1)
	            {
	                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"LNB_VOLTAGE_CONTROL returned failure. errno = %d",errno);
	                retval = NOT_OK;
	            }
	            else
	            {
	                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Lnb Polarisation configured Successfully");
	                retval = OK;
	            }
                    /* Wait for the guard interval (15 ms) */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
                    OSTimeDlyInMilliSeconds(15);
#else
                    OSTimeDly(2);
#endif

	    }
		 }
#endif /* SHIM_CONFIG_EUTELSAT_DISEQC_REFACTORING */

#ifndef STBS
#ifdef  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
            pSatDev->requestTimeInMSec = OSTimeGetInMilliSecs();            
	    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTimeInMSec[%lu]", pSatDev->requestTimeInMSec);
#else
            pSatDev->requestTime = time(NULL);
	    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"requestTime[%lu]", pSatDev->requestTime);
#endif
#endif

            pSatDev->lock_requested = TRUE ;

            /* Send the Diseqc command using the write call */
            if(write(gSATFE.lnbDevice[lnb_index].fd,gSATFE.lnbDevice[lnb_index].DiSEqC_Command,command_len) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Diseqc Write failure. errno = %d",errno);
                retval = NOT_OK;
            }
            else
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Diseqc Command sent successfully");
                retval = OK;

                if(command_len < DISEQ_COMMAND_LEN)
                { /*This fix is only for DISEQC for Universal LNBS*/
                    OSTimeDly(SHIM_CONFIG_ULNB_WAIT_TIME_AFTER_SENDING_DISEQC_COMMAND); /* Write is not a blocking call, so we wait
                           * for the time of sending the Diseq command + the guard interval
                           */
                    /* We have to parse the DiSEqC Command to check the port selection (A/B/C/D) */
#ifndef SHIM_CONFIG_SKIP_SAT_POSITION_COMMAND
                    if (gSATFE.lnbDevice[lnb_index].DiSEqC_Command[3] & 0x00) /* Satellite posistion A */
                    {
                        lnbTone = LNB_TONE_UNMODULATED;
                        if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd,
                             LNB_TONE_CONTROL,&lnbTone) == -1)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISendDiseqcCommandXt - IOCTL LNB_TONE_CONTROL failed, errno = %d\n", errno);
                            retval = NOT_OK;
                        }
                          /* Wait for the guard interval (15 ms) */             
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
                        OSTimeDlyInMilliSeconds(15);
#else
                        OSTimeDly(2);
#endif

                  }
                    else if (gSATFE.lnbDevice[lnb_index].DiSEqC_Command[3] & 0x04) /* Satellite posistion B */
                    {
                        lnbTone = LNB_TONE_MODULATED;
                        if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd,
                         LNB_TONE_CONTROL,&lnbTone) == -1)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "HDISendDiseqcCommandXt - IOCTL LNB_TONE_CONTROL failed, errno = %d\n", errno);
                            retval = NOT_OK;
                        }
                          /* Wait for the guard interval (15 ms) */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
                        OSTimeDlyInMilliSeconds(15);
#else
                        OSTimeDly(2);
#endif

                    }
    #endif
                }


            }
#ifdef SHIM_CONFIG_EUTELSAT_DISEQC_REFACTORING
			if(command_len < DISEQ_COMMAND_LEN)/*This fix is only for DISEQC for Universal LNBS*/
			{ 
            if ( gSATFE.lnbDevice[lnb_index].polModes != NO_POLARISATION_CONTROL
			&&	gSATFE.lnbDevice[lnb_index].DiSEqC_Command[3] & 0x01 )
            {
                /* Enable the tone */
                ShimActivateLnb22KHzToneXt(SATELLITE, device_no, true);
	            }
            }
#else       
            if (tone_control == TRUE)
            {
                /* Disable the tone */
                ShimActivateLnb22KHzToneXt(SATELLITE, device_no, tone_control);
            }
#endif /* !SHIM_CONFIG_EUTELSAT_DISEQC_REFACTORING */
        }
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Sending Diseqc commands is not supported by the LNB Controller");
            retval = FEATURE_NOT_SUPPORTED;
        }
    }
    else
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Satellite mode 0x%x is not DVBS or DVBS2. Hence cannot send the Diseq command",gSATFE.TunerDevice[device_no].mode);
        retval = FEATURE_NOT_SUPPORTED;
    }

    SHIM_LNB_RELEASE(lnb_index);

	os_err = (UBYTE)OSSemPost(gSATFE.lnbDevice[lnb_index].lnb_sem);
	if(os_err != OS_NO_ERR)
	{
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
		retval = NOT_OK;
	}	

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  : %d",retval);
    return retval;
#endif 
}
/******************************************************************************
 * Function:      HDISendDiseqcCommandXt()
 * Inputs:        device_no        :    Front end device number    
 *                command_len    :    Number of bytes in the command string
 *                command        :    Diseqc command to be sent
 *                tag           : identifies the command (usually the XConn)  
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED/HARDWARE_RESTRICTION
 * Description:   This function sends Diseqc command to specified front-end    
 ******************************************************************************/
#if 0 /*ADAPT_SHIM_2_HDI_4_0*/
HDI_STATUS    HDISendDiseqcCommandXt(DEVICE_NO device_no,
                    USHORT command_len,
                    const BYTE *command,
                    TAG tag)
#else
HDI_STATUS    HDISendDiseqcCommandXt(DEVICE_NO device_no,
                    USHORT command_len,
                    const UBYTE *command,
                    TAG tag)
#endif
{

#ifndef SAT_FRONTEND_SUPPORTED
        TUNER_DBG(ALL_FEATURES,LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS retval;
    UBYTE os_err=OS_NO_ERR;
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
    device_no = gTunerInfo[device_no].satFeIndex;
#endif

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No : %d, CommandLength : %d",device_no,command_len);
    /* Take semaphore to protect concurrent access to the global datastructures  */
    OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
    if( OS_NO_ERR != os_err )
    {
           TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
       return NOT_OK;
    }
    retval = SHIMSendDiseqcCommandXt(device_no,
                     command_len,
                     command,
                     tag);

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ShimSendDiseqcCommandXt return status :%d\n",retval);
    
    /* Release the semaphore */
    os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
    if(os_err != OS_NO_ERR)
    {
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPostd returned failure %d",os_err);
    retval= NOT_OK;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status  : %d",retval);
    return retval;
#endif 
}

HDI_STATUS ShimSetLNBPower (DEVICE_NO device_no, BOOLEAN bLNBPower)
{
#ifndef SAT_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,LOG_WARNING,"Status  :FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    UBYTE os_err=OS_NO_ERR;
    bool toneModified = FALSE; 
    HDI_STATUS retval = OK;       
    int lnb_index; 


    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"LNB Boolean value : %d", bLNBPower);

    OSSemPend(gSATFE.TunerDevice[device_no].sat_fe_sem, OS_NO_TIMEOUT, &os_err);
    if( OS_NO_ERR != os_err )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISetLNBPower - Sat OSSemPend failure %d\n",os_err);
        return NOT_OK;
    }

    lnb_index = gSATFE.TunerDevice[device_no].lnb_connection_id;
	OSSemPend(gSATFE.lnbDevice[lnb_index].lnb_sem, OS_NO_TIMEOUT, &os_err);	
	if( OS_NO_ERR != os_err )
	{
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend returned failure %d",os_err);
		OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
		return NOT_OK;		
	}        
    retval = SHIM_LNB_ACQUIRE(lnb_index);
    if (retval != OK)
    {
	os_err = (UBYTE)OSSemPost(gSATFE.lnbDevice[lnb_index].lnb_sem);
	if(os_err != OS_NO_ERR)
	{
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
	}			

        OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
        return NOT_OK;
    }
    
    do
    {
        if (bLNBPower == FALSE)
        {
            if (gSATFE.lnbDevice[lnb_index].lnbTone == LNB_TONE_CONTINUOUS)
            {
                gSATFE.lnbDevice[lnb_index].lnbTone = LNB_TONE_NONE;
                if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd, 
                             LNB_TONE_CONTROL,&gSATFE.lnbDevice[lnb_index].lnbTone) == -1)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISetLNBPower - IOCTL TONE CONTROL (TONE_NONE) failed\n",os_err);
                    retval = NOT_OK;
                    break;
                }                
                /* Wait for guard interval time, which is 15 ms */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
                OSTimeDlyInMilliSeconds(15);
#else
                OSTimeDly(2);
#endif
                toneModified = TRUE;
            }

            gSATFE.lnbDevice[lnb_index].lnbVoltage = LNB_VOLTAGE_NONE;
            if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd, 
                         LNB_VOLTAGE_CONTROL, &gSATFE.lnbDevice[lnb_index].lnbVoltage) == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISetLNBPower - Failed to set the POLARIZATION value to LNB_VOLTAGE_NONE\n",os_err);
                retval = NOT_OK;
                break;
            }
            else
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDISetLNBPower: Polarisation set to LNB_VOLTAGE_NONE Successfully\n");
            }

            if (toneModified)
            {
                /* Wait for guard interval time, which is 15 ms */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
                OSTimeDlyInMilliSeconds(15);
#else
                OSTimeDly(2);
#endif

                gSATFE.lnbDevice[lnb_index].lnbTone = LNB_TONE_CONTINUOUS;
                if(TUNER_IOCTL(gSATFE.lnbDevice[lnb_index].fd, 
                             LNB_TONE_CONTROL, &gSATFE.lnbDevice[lnb_index].lnbTone) == -1)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISetLNBPower - IOCTL TONE CONTROL (TONE_NONE) failed\n",errno);
                    retval = NOT_OK;
                    break;
                }                
            }
        }
    }while (0);

    SHIM_LNB_RELEASE(lnb_index);

	os_err = (UBYTE)OSSemPost(gSATFE.lnbDevice[lnb_index].lnb_sem);
	if(os_err != OS_NO_ERR)
	{
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
		retval = NOT_OK;
	}		

    os_err = (UBYTE)OSSemPost(gSATFE.TunerDevice[device_no].sat_fe_sem);
    if(os_err != OS_NO_ERR)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISetLNBPower - Sat OSSemPend failure %d\n",os_err);
        return NOT_OK;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  : %d",retval);
    return retval;
#endif /* SAT_FRONTEND_SUPPORTED */
}



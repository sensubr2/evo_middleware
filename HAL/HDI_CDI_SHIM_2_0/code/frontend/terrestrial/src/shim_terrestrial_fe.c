/*
CQ 603601 Minor HDI API for Terrestrial Tuner status to obtain the modulation params with which the driver has locked to the stream
CQ=>ULive00654632 - Shim 1.0 Changes related to satellite front end needs to be ported to Shim 2.0 - v1.19
CQ=>ULive00770980 - [GET LIVE][ON]Signal not recovered on connecting RF back. v1.60
CQ=>ULive00857488 - Compilation warnings are observed in SHIM v1.72
CQ=>ULive00863826 - Terrestrial FE is not notifying the UNLOCK events to CORE v1.75
CQ=>ULive00865757 - Code Rate is not properly updated in the SHIM_TERRESTRIAL_FE_STATUS structure when TUNER_TUNE is done - v1.76
CQ=>ULive00874188 - Mapping of Modulation type (QAM values) from HDI to CDI values handling - v1.80
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00797577- CLONE of 770887: Dual mode (cable and ATSC Terrestrial) tuner Implementation v1.90
CQ=>ULive01113004 - Not able to perform Terrestrial FE (DVBT) FTA scan - v2.29
CQ=>ULive00999067 - Linking issue with HDIRequestDigitalLockXt() v2.30
CQ=>ULive01121654 - Implementation of DVB-T2 feature in SHIM v2.83, v2.87
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
CQ=>ULive01298806 - compilation error on enabling dvb-t2 feature on latest CI baseline v3.13_CI_242
CQ=>ULive01272178 - Implementation of ISDB-T feature in SHIM vCI_250
CQ=>ULive01467873-tuning failed for terrestrial channels in CJH v3.28_CI_260
CQ=>ULive01491540-issue 19 changes on clockSync device  CI_332 (added comment)
CQ=>ULive01729211 -  New definitions for ISDB-T Bandwidth parameters CI_348
CQ=>ULive01486621-Initial changes to support for NSR support CI_403
CQ=>ULive02084122 - Fixing the issues found for  tuner and demux caps refactoring CI_469
CQ=>ULive02237873-Compilation issue fix for demux caps refactoring changes CI_502
CQ=>ULive02244982-Genie Tool Support: Front End Support (CABLE & TERRESTRIAL)
CQ=>ULive02331417 - """Using this CQ to correct an "ifcheck" """ CI_528
CQ=>ULive02374399 - [Automation- DTT] Popup for informing the 'DTT tuner is detected' is not displaying while connection the DTT tuner. CI_553
*/

#include "swconfig.h"
#include "shim_fe_inc.h"
#include "shim_terrestrial_fe_inc.h"
#include "hdishim_pvr.h"
#include "hdishim_demux.h"

extern int gtunerWriteFifoFd; /* Write fd of the FIFO for notifying the Hybrid task */
extern int gtunerReadFifoFd; /* Read fd of the FIFO for notifying the Hybrid task */
extern unsigned long uiTunerStableLockPeriod;

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
static int hdi2cdi_bandwidth_conversion(int bandwidth);
static int hdi2cdi_guard_conversion(int guardinterval);
static int hdi2cdi_transmode_conversion(int transmode);
static int hdi2cdi_mod_conversion(int modulation);
static int hdi2cdi_hierarchy_conversion(int hierarchy);
static int hdi2cdi_coderate_conversion(int coderate);
static int cdi2hdi_coderate_conversion(uint32_t coderate);
static HDI_STATUS getCurrentTunerStatus(DEVICE_NO device_no, TunerStatus *pTunerStatus);

#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
static int hdi2cdi_DVBT2_PlpType_conversion(int plpType, uint32_t *validFlags);
static int hdi2cdi_DVBT2_PaprMode_conversion(int paprMode, uint32_t *validFlags);
static int hdi2cdi_DVBT2_PilotPattern_conversion(int pilotPattern, uint32_t *validFlags);
static int hdi2cdi_DVBT2_extCarrier_conversion(int extCarrier, uint32_t *validFlags);
static int hdi2cdi_DVBT2_rotateConstellation_conversion(int rotateConstellation, uint32_t *validFlags);
static int hdi2cdi_DVBT2_spectrumInversion_conversion(int spectrum, uint32_t *validFlags);
static int hdi2cdi_DVBT2_guard_conversion(int guardinterval, uint32_t *validFlags);
static int hdi2cdi_DVBT2_transmode_conversion(int transmode, uint32_t *validFlags);
static int hdi2cdi_DVBT2_bandwidth_conversion(int bandwidth);
#endif


#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
static int hdi2cdi_ISDBT_bandwidth_conversion(int bandwidth);
static int hdi2cdi_ISDBT_carriermode_conversion(int carrier_mode);
#endif

#ifdef SHIM_USB_TUNER_SUPPORT
static HDI_STATUS getCurrentUSBTunerStatus(DEVICE_NO device_no, XUSBTunerStatus *pTunerStatus);
#endif /* SHIM_USB_TUNER_SUPPORT */

#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
#define INVALID_DVB_T2_TUNE_PARAMETER  0x00 /* this is default invalid DVB-T2 tuning parameter */
#endif

#ifdef SHIM_USB_TUNER_SUPPORT
static int hdi2cdi_usbtuner_bandwidth_conversion(int bandwidth);
static int hdi2cdi_usbtuner_guard_conversion(int guardinterval);
static int hdi2cdi_usbtuner_transmode_conversion(int transmode);
static int hdi2cdi_usbtuner_mod_conversion(int modulation);
static int hdi2cdi_usbtuner_hierarchy_conversion(int hierarchy);
static int hdi2cdi_usbtuner_coderate_conversion(int coderate);
static int cdi2hdi_usbtuner_coderate_conversion(uint32_t coderate);
#endif /* SHIM_USB_TUNER_SUPPORT */

#define MAX_QAM_MOD_TYPE 2
#define MAX_PSK_MOD_TYPE 1
#define TERR_FE_TEMP_BUFF  10

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
extern TYPE_MAP typeMap[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
#else
extern SHIM_RF_FRONTEND gTunerInfo[];
#endif /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
static int tunerQAMModIter[MAX_QAM_MOD_TYPE] = {TUNER_MODULATION_16_QAM
                                                ,TUNER_MODULATION_64_QAM};
static int tunerPSKModIter[MAX_PSK_MOD_TYPE] = {TUNER_MODULATION_QPSK};

#ifdef SHIM_USB_TUNER_SUPPORT
static int usbtunerQAMModIter[MAX_QAM_MOD_TYPE] = {XUSB_TUNER_MODULATION_16_QAM
                                                ,XUSB_TUNER_MODULATION_64_QAM};
static int usbtunerPSKModIter[MAX_PSK_MOD_TYPE] = {XUSB_TUNER_MODULATION_QPSK};

#endif /* SHIM_USB_TUNER_SUPPORT */

extern bool isgenie;


/* static int tunerQAMModIter[MAX_QAM_MOD_TYPE] = { 556000 */
/*                                              ,557000 */
/*                                              ,559000}; */
/* static int tunerPSKModIter[MAX_PSK_MOD_TYPE] = { 553000 */
/*                                              ,558000}; */
#endif /*TERRESTRIAL_FRONTEND_SUPPORTED*/

extern int getCurrentTimeStamp(unsigned long *timeStamp);
extern OS_STATUS SHIM_TunerOSQPostToCore(ULONG event, void *payload, USHORT payload_size);


#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
void PostTerrFrontEndStatusToCore(DIGITAL_LOCK_STATUS NewStatus,int frontend_index,TunerStatus *pCurrentTunerParams);
void TerrFrontEndHandle(struct pollfd *pollfds, int pollval, int* terrPollTimeOut, bool taskWakenUp);
HDI_STATUS autoModTune(int frontend_index);
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */



/************************************************************************
 *    PROTOTYPE:  HDI_STATUS HDIGetDigitalLockCapability(DIGITAL_FRONTEND_CAPS *digital_capability_p)
 *    FUNCTION   -  This allows the NDS Core to get the Digital lock capability
 *    INPUTS       -   digital_capability_p - pinter to DIGITAL_FRONT_END_CAPS
 *    OUTPUTS    -   front_end_supported in structure pointer digital_capability_p
 ***********************************************************************/
HDI_STATUS HDIGetDigitalLockCapability(DIGITAL_FRONTEND_CAPS *digital_capability_p)
{
    int     tunerinfo_index = 0;
    HDI_STATUS hdistatus = OK;
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    uint8_t         count;
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "gTotalTerrestrialTuners:%d",gTotalTerrestrialTuners);         

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    if ( NULL != digital_capability_p )
    {
        for ( count = 0;count < gTotalTerrestrialTuners;++count )
        {
 #ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING                
            tunerinfo_index = SHIM_GetTunerIndex(count, TERRESTRIAL);
            if (tunerinfo_index < 0)
            {
                hdistatus = NOT_OK;
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid index to gTunerInfo!");
                break;
            }
 #else
            tunerinfo_index = (int)count;
 #endif        
            if ( !gTERRFE[count].bIsPluggable )
            {                
                if (gTERRFE[count].tuner_caps.mode & TUNER_MODE_TER_DVB_T)
                {
                    digital_capability_p[tunerinfo_index] .front_end_supported |=  DVB_TERRESTRIAL_SUPPORTED;
                }
                
                if (gTERRFE[count].tuner_caps.mode & TUNER_MODE_TER_ATSC)
                {
                    digital_capability_p[tunerinfo_index] .front_end_supported |=  ATSC_TERRESTRIAL_SUPPORTED;
                }            
                
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
               if (gTERRFE[count].modes & TUNER_MODE_TER_DVB_T2)
               {
                   digital_capability_p[tunerinfo_index].front_end_supported |=  DVB_T2_TERRESTRIAL_SUPPORTED;
               }
#endif

#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
            if (gTERRFE[count].modes & TUNER_MODE_TER_ISDB_T)
            {
                digital_capability_p[tunerinfo_index].front_end_supported |=  ISDB_TERRESTRIAL_SUPPORTED;
            }
#endif
               
            }
#ifdef SHIM_USB_TUNER_SUPPORT
            else
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "gTERRFE[%d].usbtuner_caps.mode:%lu",count,gTERRFE[count].usbtuner_caps.mode);                     
                if (gTERRFE[count].usbtuner_caps.mode & XUSB_TUNER_MODE_TER_DVB_T)
                {
                    digital_capability_p[tunerinfo_index] .front_end_supported |=  DVB_TERRESTRIAL_SUPPORTED;
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "digital_capability_p[%d] .front_end_supported:%lu",tunerinfo_index,digital_capability_p[tunerinfo_index] .front_end_supported);                       
                }                            
            }
#endif /* SHIM_USB_TUNER_SUPPORT */
        }
    }
    else
    {
        hdistatus = PARAMETER_ERROR;
       TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "DIGITAL_FRONTEND_CAPS is null");         
    }
#else
        hdistatus = FEATURE_NOT_SUPPORTED;
       TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "TERRESTRIAL_FRONTEND_SUPPORTED is not supported");         
#endif /* TERRESTRIAL_FRONTEND_SUPPORTED */
    
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "hdistatus:%d ",hdistatus);             

    return hdistatus;
}


 /************************************************************************
 *    PROTOTYPE:  HDI_STATUS HDIGetDigitalTuneTpsXt (DIGITAL_TUNE_MODE mode,
                                   DEVICE_NO device_no,
                                   DIGITAL_TUNE_TPS  *tps_info_p)
 *    FUNCTION   -  This allows the NDS Core to get the Transmission Parameter Signalling (TPS) of a currently tuned signal.
 *    INPUTS       -   mode - Identifies the front end device type
                            device_no - Identifies the front end device number for a give type by the parameter mode
 *    OUTPUTS    -   tps_info_p - Pointer to the TPS structure of a currently tuned signal.
 ***********************************************************************/
HDI_STATUS HDIGetDigitalTuneTpsXt (DIGITAL_TUNE_MODE mode,
                                   DEVICE_NO device_no,
                                   DIGITAL_TUNE_TPS  *tps_info_p)
{
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
    int retval = OK;
    TunerTps    tunerTps;
        
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No:%d ",device_no);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
			device_no = gTunerInfo[device_no].TerrFeIndex;
#endif

    do {
        if((device_no >= gTotalTerrestrialTuners)
            || (NULL == tps_info_p))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Parameter Error");
            retval = PARAMETER_ERROR;
            break;
        }

        if (mode != DVB_T2_TERRESTRIAL)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Parameter Error TPS mode[%d]", tps_info_p->mode);
            retval = NOT_OK;
            break;            
        }
        
        if (!gTERRFE[device_no].in_use)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Terr FE device_no %d is not Activated",(int)device_no);
            retval = NOT_OK;
            break;            
        }

        if (!(gTERRFE[device_no].modes & TUNER_MODE_TER_DVB_T2))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "DVB-T2 mode is not available in tuner device num[%d]",(int)device_no);
            retval = FEATURE_NOT_SUPPORTED;
            break;            
        }
    }while(0);

    if (retval != OK)
    {
        return retval;
    }

    tunerTps.mode   = TUNER_MODE_TER_DVB_T2;
    tunerTps.u.dvbt2.tpsType = TUNER_TPS_TYPE_DVBT2_BASIC;
    
    retval = TUNER_IOCTL(gTERRFE[device_no].fd, TUNER_GET_TPS, &tunerTps);
    if (retval == -1)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Tuner Get Status Failed (device no %d). errno = %d",device_no,errno);
        return NOT_OK;
    }

    tps_info_p->mode = mode;
	
    tps_info_p->tps.dvbt2.io_mode = (tunerTps.u.dvbt2.u.basic.validFlags & TUNER_DVBT2_VALID_SPATIAL_MUX) ? \
                                                            (tunerTps.u.dvbt2.u.basic.spatialMux) : IN_OUT_MODE_AUTO;

    tps_info_p->tps.dvbt2.guard = (tunerTps.u.dvbt2.u.basic.validFlags & TUNER_DVBT2_VALID_GUARD) ? \
                                                            (tunerTps.u.dvbt2.u.basic.guardInterval) : PACKET_AUTO;
    
    tps_info_p->tps.dvbt2.carrier_mode = (tunerTps.u.dvbt2.u.basic.validFlags & TUNER_DVBT2_VALID_TMODE) ? \
                                                            tunerTps.u.dvbt2.u.basic.transmissionMode : AUTO_OFDM;
    
    tps_info_p->tps.dvbt2.papr_mode = (tunerTps.u.dvbt2.u.basic.validFlags & TUNER_DVBT2_VALID_PAPR) ? \
                                                            tunerTps.u.dvbt2.u.basic.paprMode : PAPR_AUTO;
    
    tps_info_p->tps.dvbt2.pilot = (tunerTps.u.dvbt2.u.basic.validFlags & TUNER_DVBT2_VALID_PILOT_PATTERN) ? \
                                                            tunerTps.u.dvbt2.u.basic.pilotPattern : PILOT_AUTO;
    
    tps_info_p->tps.dvbt2.ext_carrier = (tunerTps.u.dvbt2.u.basic.validFlags & TUNER_DVBT2_VALID_EXT_CARRIER) ? \
                                                            tunerTps.u.dvbt2.u.basic.extCarrier : CARRIER_MODE_AUTO;

    tps_info_p->tps.dvbt2.cell_id = (tunerTps.u.dvbt2.u.basic.validFlags & TUNER_DVBT2_VALID_CELL_ID) ? \
                                                            tunerTps.u.dvbt2.u.basic.cellId : 0xFFFF; /* invalid cell id?? */

    tps_info_p->tps.dvbt2.const_rotation = (tunerTps.u.dvbt2.u.basic.validFlags & TUNER_DVBT2_VALID_CONSTELLATION) ? \
                                                            tunerTps.u.dvbt2.u.basic.rotatedConstellation : CONSTELLATION_AUTO;

    tps_info_p->tps.dvbt2.plp_type = (tunerTps.u.dvbt2.u.basic.validFlags & TUNER_DVBT2_VALID_PLP_TYPE) ? \
                                                            tunerTps.u.dvbt2.u.basic.plpType : TUNER_TPS_DVBT2_PLP_TYPE_AUTO;

    tps_info_p->tps.dvbt2.plp_id = (tunerTps.u.dvbt2.u.basic.validFlags & TUNER_DVBT2_VALID_PLP_ID) ? \
                                                            tunerTps.u.dvbt2.u.basic.plpId : 0x8000; /* PLP_ID_UNKNOWN is not defined in HDI */

/* Unused CDI parameters which are not mapped to HDI 
tunerTps.u.dvbt2.u.basic.plpDataRate;
tunerTps.u.dvbt2.u.basic.frameLength; ==> TUNER_DVBT2_VALID_FRAME_LENGTH
tunerTps.u.dvbt2.u.basic.fefPresent;==> TUNER_DVBT2_VALID_FEF_PRESENT
tunerTps.u.dvbt2.u.basic.fefLength;==> TUNER_DVBT2_VALID_FEF_LENGTH
tunerTps.u.dvbt2.u.basic.t2SystemId; == TUNER_DVBT2_VALID_SYSTEM_ID
TUNER_DVBT2_VALID_SPECTRUM_INVERSION
*/
    
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Status: OK");
    return OK; 
#else 
	TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning feature not supported");
    return FEATURE_NOT_SUPPORTED;
#endif /* SHIM_CONFIG_TERRESTRIAL_DVBT2 */	
}

/************************************************************************
 *    PROTOTYPE: HDI_STATUS HDIGetDigitalTunePlpListXt 
                                (DIGITAL_TUNE_MODE mode,
                                 DEVICE_NO device_no,
                                 DIGITAL_LOCK_STATUS *digital_status_p,
                                 PLP_INFO  *plp_info_p)
 *    FUNCTION   -  This function allows CORE will query the PLP list of a currently tuned signal for DVB-T2.
SHIM should pass the PLP list to CORE and return OK. 
SHIM should fill the PLP information of the current locked stream to the parameter plp_info_p.
 *    INPUTS       -   mode - Identifies the front end device type
                            device_no - Identifies the front end device number for a give type by the parameter mode
 *    OUTPUTS    -   digital_status_p - Pointer to the lock status of the front end module
                            plp_info_p - Pointer to the PLP list of a currently tuned signal.
 ***********************************************************************/
HDI_STATUS HDIGetDigitalTunePlpListXt 
                                (DIGITAL_TUNE_MODE mode,
                                 DEVICE_NO device_no,
                                 DIGITAL_LOCK_STATUS *digital_status_p,
                                 PLP_INFO  *plp_info_p)
{
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
    int retval = OK;
    uint8_t numPlps, plpIndex;
    TunerPlpList tunerPlpList;
    TunerStatus CurrentTunerStatus;    
        
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No:%d ",device_no);
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
				device_no = gTunerInfo[device_no].TerrFeIndex;
#endif

   do {
        if(device_no >= gTotalTerrestrialTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Parameter Error");
            retval = PARAMETER_ERROR;
            break;            
        }
        
        if (NULL == plp_info_p
            || NULL == digital_status_p)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Parameter Error");
            retval = PARAMETER_ERROR;
            break;            
        }

        if (!gTERRFE[device_no].in_use)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Terr FE device_no %d is not Activated",(int)device_no);
            retval = NOT_OK;
            break;            
        }

        if (!(gTERRFE[device_no].modes & TUNER_MODE_TER_DVB_T2))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "DVB-T2 mode is not available in tuner device num[%d]",(int)device_no);
            retval = FEATURE_NOT_SUPPORTED;
            break;            
        }

        if (mode != DVB_T2_TERRESTRIAL)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Parameter Error TPS mode[%d]", mode);
            retval = NOT_OK;
            break;            
        }
    }while(0);

    if (retval != OK)
    {
        return retval;
    }
    
    retval = TUNER_IOCTL(gTERRFE[device_no].fd, TUNER_GET_NUM_PLPS, &numPlps);
    if (retval == -1)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "tuner get number of plps: Failed (device no %d). errno = %d",device_no,errno);
        return NOT_OK;
    }

    tunerPlpList.listSize   = (MAX_PLP_NUM-1);
    tunerPlpList.plpList    = (uint8_t*) malloc (tunerPlpList.listSize * sizeof(uint8_t));

    if (tunerPlpList.plpList == NULL)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "malloc failed");
        return NOT_OK;
    }
    
    memset (tunerPlpList.plpList, 0, tunerPlpList.listSize);
    memset (plp_info_p->plp_ids, 0,  MAX_PLP_NUM);
    
    retval = TUNER_IOCTL(gTERRFE[device_no].fd, TUNER_GET_PLP_LIST, &tunerPlpList);
    if (retval == -1)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "tuner get number of plps: Failed (device no %d). errno = %d",device_no,errno);
        free(tunerPlpList.plpList); 
        return NOT_OK;
    }

    if (getCurrentTunerStatus(device_no,&CurrentTunerStatus) == OK)
    {
        if (CurrentTunerStatus.u.DVBT2.signalStatus & TUNER_SIGNAL_SYNC
            || (CurrentTunerStatus.u.DVBT2.signalStatus & TUNER_SIGNAL_DEMOD
                && gTERRFE[device_no].DVB_T2.tune_type == DIGITAL_TUNE_L1))
        {
            *digital_status_p = DIGITAL_FRONT_END_LOCKED; /* Core will read the plp_info_p only when digital_status_p is set to DIGITAL_FRONT_END_LOCKED.*/
        }
        else
        {
            *digital_status_p = DIGITAL_FRONT_END_NOT_LOCKED;
        }        
    }

    if ((*digital_status_p == DIGITAL_FRONT_END_LOCKED)
        && (tunerPlpList.numPlps >= 1))
    {
        plp_info_p->num_common_plp  = tunerPlpList.numCommonPlps; /* numCommonPlps - number of common PLPs present in the plpList */
        plp_info_p->num_plp = (tunerPlpList.numPlps - tunerPlpList.numCommonPlps); /* numPlps - total number of PLPs present in the currently locked transmission. including common PLPs */

        for (plpIndex = 0; plpIndex < tunerPlpList.numPlps; ++plpIndex)
        {
            plp_info_p->plp_ids[plpIndex] = tunerPlpList.plpList[plpIndex]; /* common PLP entries are first; if numCommonPlps >= 1 */
        } 
    }
    else
    {
         retval = NOT_OK;
    }

    free(tunerPlpList.plpList); 
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Return %s",(retval==OK)?"OK":"NOT_OK");
    return retval;
#else
	TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning feature not supported");
    return FEATURE_NOT_SUPPORTED;
#endif /* SHIM_CONFIG_TERRESTRIAL_DVBT2 */	
}

HDI_STATUS HDIRequestDigitalStatusXt( DIGITAL_TUNE_MODE mode,
                      DEVICE_NO device_no,
                      DIGITAL_LOCK_STATUS *digital_status_p,
                      DIGITAL_TUNE_PARAMS *locked_info_p)
{
#ifndef TERRESTRIAL_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No:%d ",device_no);
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "HDIRequestDigitalStatusXt: FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS retval = OK;
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No:%d ",device_no);
    /* do parameter checking here */
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING    
    if(device_no >= gTotalTerrestrialTuners)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Parameter Error");
        retval = PARAMETER_ERROR;
    }
#endif    
    if((digital_status_p == NULL) || (locked_info_p == NULL))// memory check
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Parameter Error");
        retval = PARAMETER_ERROR;
    }
    else{
        TunerStatus tunerStatus;
#ifdef SHIM_USB_TUNER_SUPPORT
    XUSBTunerStatus xusbtunerstatus;
#endif /* SHIM_USB_TUNER_SUPPORT */
        int rval;
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
		device_no = gTunerInfo[device_no].TerrFeIndex;

        if(device_no >= gTotalTerrestrialTuners)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Parameter Error");
            retval = PARAMETER_ERROR;
        }
#endif        
        if (FALSE == SHIM_IsDeviceInserted(device_no, TERRESTRIAL))
        {
            return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
        }

        if (!gTERRFE[device_no].in_use)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Terr FE device_no %d is not Activated",(int)device_no);
            return NOT_OK;
        }

        *digital_status_p = gTERRFE[device_no].lock_status;
	if ( !gTERRFE[device_no].bIsPluggable )
	{
        if(gTERRFE[device_no].lock_status == DIGITAL_FRONT_END_LOCKED)
        {
            rval = TUNER_IOCTL(gTERRFE[device_no].fd, TUNER_GET_STATUS, &tunerStatus);
            if (rval == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Tuner Get Status Failed (device no %d). errno = %d",device_no,errno);
                return NOT_OK;
            }

            switch(mode)
            {
                case DVB_TERRESTRIAL:
	            {
	                locked_info_p->mode = DVB_TERRESTRIAL;
	                locked_info_p->digital_type.dvb_request->frequency = tunerStatus.u.DVBT.frequency * 100;
	                locked_info_p->digital_type.dvb_request->bandwidth = gTERRFE[device_no].u.DVB_T.bandwidth;
	                locked_info_p->digital_type.dvb_request->guard = gTERRFE[device_no].u.DVB_T.guard;
	                locked_info_p->digital_type.dvb_request->spectrum_mode = gTERRFE[device_no].u.DVB_T.spectrum_mode;
	                locked_info_p->digital_type.dvb_request->carrier_mode = gTERRFE[device_no].u.DVB_T.carrier_mode;
	                locked_info_p->digital_type.dvb_request->qam_mode = gTERRFE[device_no].u.DVB_T.qam_mode;
	                locked_info_p->digital_type.dvb_request->hierarchy = gTERRFE[device_no].u.DVB_T.hierarchy;

                if (gTERRFE[device_no].u.DVB_T.hierarchy == TUNER_HIERARCHY_NONE){
                        locked_info_p->digital_type.dvb_request->stream_hierarchy = HIGH_PRIORITY_STREAM;
                        locked_info_p->digital_type.dvb_request->code_rate = cdi2hdi_coderate_conversion(tunerStatus.u.DVBT.codeRateHP);
                }
                else{
                    if (gTERRFE[device_no].u.DVB_T.stream_hierarchy == HIGH_PRIORITY_STREAM)
                    {
                        locked_info_p->digital_type.dvb_request->stream_hierarchy = HIGH_PRIORITY_STREAM;
                        locked_info_p->digital_type.dvb_request->code_rate = cdi2hdi_coderate_conversion(tunerStatus.u.DVBT.codeRateHP);						
                    }
                    else
                    {
                        locked_info_p->digital_type.dvb_request->stream_hierarchy = LOW_PRIORITY_STREAM;
                        locked_info_p->digital_type.dvb_request->code_rate = cdi2hdi_coderate_conversion(tunerStatus.u.DVBT.codeRateLP);
                    }
                }
				
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Digital Status - %d",*digital_status_p);				

	                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner Status -  Tuner Device No : %d, Mode : %d, Freq : %d, Carrier Mode :%d, bandwidth: %d"
	                         "Guard: %d, Spectrum Mode %d, QAM: %d, coderate %d, hierarchy: %d,stream_hierarchy: %d",
	                         device_no,mode,locked_info_p->digital_type.dvb_request->frequency,
	                         locked_info_p->digital_type.dvb_request->carrier_mode,
	                         locked_info_p->digital_type.dvb_request->bandwidth, locked_info_p->digital_type.dvb_request->guard,
	                         locked_info_p->digital_type.dvb_request->spectrum_mode, locked_info_p->digital_type.dvb_request->qam_mode,
	                         locked_info_p->digital_type.dvb_request->code_rate, locked_info_p->digital_type.dvb_request->hierarchy,
	                         locked_info_p->digital_type.dvb_request->stream_hierarchy);				
	            }
                    break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                	case DVB_T2_TERRESTRIAL:
	                {
	                    locked_info_p->mode = DVB_T2_TERRESTRIAL;
	                    locked_info_p->digital_type.dvb_t2_request->tune_request = gTERRFE[device_no].tag;
	                    locked_info_p->digital_type.dvb_t2_request->frequency = tunerStatus.u.DVBT2.frequency * 100; /* similar to dvb-t, it is multiplied with 100 denotes KHz*/
	                    locked_info_p->digital_type.dvb_t2_request->tune_type = gTERRFE[device_no].DVB_T2.tune_type;

	                    locked_info_p->digital_type.dvb_t2_request->bandwidth = gTERRFE[device_no].DVB_T2.bandwidth;
	                    locked_info_p->digital_type.dvb_t2_request->guard = gTERRFE[device_no].DVB_T2.guard;
	                    locked_info_p->digital_type.dvb_t2_request->io_mode = gTERRFE[device_no].DVB_T2.io_mode;
	                    locked_info_p->digital_type.dvb_t2_request->carrier_mode = gTERRFE[device_no].DVB_T2.carrier_mode;
	                    locked_info_p->digital_type.dvb_t2_request->papr_mode = gTERRFE[device_no].DVB_T2.papr_mode;
	                    locked_info_p->digital_type.dvb_t2_request->pilot = gTERRFE[device_no].DVB_T2.pilot;
	                    locked_info_p->digital_type.dvb_t2_request->ext_carrier = gTERRFE[device_no].DVB_T2.ext_carrier;
	                    locked_info_p->digital_type.dvb_t2_request->const_rotation = gTERRFE[device_no].DVB_T2.const_rotation;
	                    locked_info_p->digital_type.dvb_t2_request->spectrum = gTERRFE[device_no].DVB_T2.spectrum;
	                    locked_info_p->digital_type.dvb_t2_request->plp_type = gTERRFE[device_no].DVB_T2.plp_type;
	                    locked_info_p->digital_type.dvb_t2_request->plp_id = gTERRFE[device_no].DVB_T2.plp_id;

	                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Digital Status - %d",*digital_status_p);

	                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner Status-Device No:%d, Mode:%d, tune_type:%d  plp_type:%d plp_id:%d Freq:%d CarrierMode:%d, bandwidth:%d",
	                             device_no,mode,
	                             locked_info_p->digital_type.dvb_t2_request->tune_type,
	                             locked_info_p->digital_type.dvb_t2_request->plp_type,
	                             locked_info_p->digital_type.dvb_t2_request->plp_id,                             
	                             locked_info_p->digital_type.dvb_t2_request->frequency,
	                             locked_info_p->digital_type.dvb_t2_request->carrier_mode,
	                             locked_info_p->digital_type.dvb_t2_request->bandwidth); 

	                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"io_mode:%d Guard: %d, papr_mode:%d, pilot: %d, ext_carrier:%d, const_rotation: %d,spectrum: %d",
	                             locked_info_p->digital_type.dvb_t2_request->io_mode,
	                             locked_info_p->digital_type.dvb_t2_request->guard,
	                             locked_info_p->digital_type.dvb_t2_request->papr_mode, 
	                             locked_info_p->digital_type.dvb_t2_request->pilot,
	                             locked_info_p->digital_type.dvb_t2_request->ext_carrier, 
	                             locked_info_p->digital_type.dvb_t2_request->const_rotation,
	                             locked_info_p->digital_type.dvb_t2_request->spectrum);
	                }
                    break;
#endif
                    
                	case ATSC_TERRESTRIAL:
		            {
		                locked_info_p->mode = ATSC_TERRESTRIAL;
		                    locked_info_p->digital_type.atsc_request->frequency = tunerStatus.u.ATSC.frequency; /* Its working without multiplying with 100 which denotes KHz */
		                locked_info_p->digital_type.atsc_request->modulation = tunerStatus.u.ATSC.modulation.vsb;

		                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Digital Status - %d",*digital_status_p);

		                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner Status -  Tuner Device No : %d, Mode : %d, Freq : %d, Modulation :%d",
		                    device_no,mode,locked_info_p->digital_type.atsc_request->frequency,
		                    locked_info_p->digital_type.atsc_request->modulation);
		            }
						break;
				
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
				case ISDB_TERRESTRIAL:
				{
					locked_info_p->mode = ISDB_TERRESTRIAL;
            	    locked_info_p->digital_type.isdbt_request->tune_request = gTERRFE[device_no].tag;
            	    locked_info_p->digital_type.isdbt_request->frequency = tunerStatus.u.ISDBT.frequency * 100; /* similar to dvb-t, it is multiplied with 100 denotes KHz*/
            	    locked_info_p->digital_type.isdbt_request->tune_type = gTERRFE[device_no].ISDB_T.tune_type;

	                locked_info_p->digital_type.isdbt_request->bandwidth = gTERRFE[device_no].ISDB_T.bandwidth;
	                locked_info_p->digital_type.isdbt_request->guard = gTERRFE[device_no].ISDB_T.guard;
	                locked_info_p->digital_type.isdbt_request->carrier_mode = gTERRFE[device_no].ISDB_T.carrier_mode;
	                locked_info_p->digital_type.isdbt_request->spectrum = gTERRFE[device_no].ISDB_T.spectrum;
                
	                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Digital Status - %d",*digital_status_p);

	                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner Status-Device No:%d, Mode:%d, tune_type:%d Freq:%d CarrierMode:%d, bandwidth:%d",
	                          device_no,mode,
    	                      locked_info_p->digital_type.isdbt_request->tune_type,                            
        	                  locked_info_p->digital_type.isdbt_request->frequency,
            	              locked_info_p->digital_type.isdbt_request->carrier_mode,
                	          locked_info_p->digital_type.isdbt_request->bandwidth); 

                	TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Guard: %d, spectrum: %d tuning_data_size: %d, tuning_data: %s",                          
                	          locked_info_p->digital_type.isdbt_request->guard,
                	          locked_info_p->digital_type.isdbt_request->spectrum,
                	          locked_info_p->digital_type.isdbt_request->tuning_data_size,
                	          locked_info_p->digital_type.isdbt_request->tuning_data);
            	}
				break;
#endif
    
		
	            default:
	            {
	                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Invalid tuner mode mode = %d",mode);
	            }				

				break;
            }

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Successfully got the status");
        }
      }
#ifdef SHIM_USB_TUNER_SUPPORT
       else
       {
            XUSBTunerTps tunertps = { 0 };
            
            if(gTERRFE[device_no].lock_status == DIGITAL_FRONT_END_LOCKED)
            {
                rval = xusb_tuner_get_status(gTERRFE[device_no].fd, &xusbtunerstatus);
                if (rval == -1)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Tuner Get Status Failed (device no %d). errno = %d",device_no,errno);
                    return NOT_OK;
                }

                rval = xusb_tuner_get_tps(gTERRFE[device_no].fd,&tunertps);
                if (rval == -1)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "xusb_tuner_get_tps Failed (device no %d). errno = %d",device_no,errno);
                    return NOT_OK;
                }                

                if(mode == DVB_TERRESTRIAL)
                {
                    locked_info_p->mode = DVB_TERRESTRIAL;
                    locked_info_p->digital_type.dvb_request->frequency = xusbtunerstatus.u.dvbt.frequency * 100;
                    locked_info_p->digital_type.dvb_request->bandwidth = gTERRFE[device_no].u.DVB_T.bandwidth;
                    locked_info_p->digital_type.dvb_request->guard = gTERRFE[device_no].u.DVB_T.guard;
                    locked_info_p->digital_type.dvb_request->spectrum_mode = gTERRFE[device_no].u.DVB_T.spectrum_mode;
                    locked_info_p->digital_type.dvb_request->carrier_mode = gTERRFE[device_no].u.DVB_T.carrier_mode;
                    locked_info_p->digital_type.dvb_request->qam_mode = gTERRFE[device_no].u.DVB_T.qam_mode;
                    locked_info_p->digital_type.dvb_request->hierarchy = gTERRFE[device_no].u.DVB_T.hierarchy;

                    if (gTERRFE[device_no].u.DVB_T.hierarchy == TUNER_HIERARCHY_NONE){
                            locked_info_p->digital_type.dvb_request->stream_hierarchy = HIGH_PRIORITY_STREAM;
                            locked_info_p->digital_type.dvb_request->code_rate = cdi2hdi_usbtuner_coderate_conversion(tunertps.u.dvbt.hpCodeRate);
                    }
                    else{
                        if (gTERRFE[device_no].u.DVB_T.stream_hierarchy == HIGH_PRIORITY_STREAM)
                        {
                            locked_info_p->digital_type.dvb_request->stream_hierarchy = HIGH_PRIORITY_STREAM;
                            locked_info_p->digital_type.dvb_request->code_rate = cdi2hdi_usbtuner_coderate_conversion(tunertps.u.dvbt.hpCodeRate);						
                        }
                        else
                        {
                            locked_info_p->digital_type.dvb_request->stream_hierarchy = LOW_PRIORITY_STREAM;
                            locked_info_p->digital_type.dvb_request->code_rate = cdi2hdi_usbtuner_coderate_conversion(tunertps.u.dvbt.lpCodeRate);
                        }
                    }
    				
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Digital Status - %d",*digital_status_p);				

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner Status -  Tuner Device No : %d, Mode : %d, Freq : %d, Carrier Mode :%d, bandwidth: %d"
                             "Guard: %d, Spectrum Mode %d, QAM: %d, coderate %d, hierarchy: %d,stream_hierarchy: %d",
                             device_no,mode,locked_info_p->digital_type.dvb_request->frequency,
                             locked_info_p->digital_type.dvb_request->carrier_mode,
                             locked_info_p->digital_type.dvb_request->bandwidth, locked_info_p->digital_type.dvb_request->guard,
                             locked_info_p->digital_type.dvb_request->spectrum_mode, locked_info_p->digital_type.dvb_request->qam_mode,
                             locked_info_p->digital_type.dvb_request->code_rate, locked_info_p->digital_type.dvb_request->hierarchy,
                             locked_info_p->digital_type.dvb_request->stream_hierarchy);				
                }
                else
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Invalid tuner mode mode = %d",mode);
                }				
                retval = OK;
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Successfully got the status");
            }
       }
#endif /* SHIM_USB_TUNER_SUPPORT */

    }
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Return %s",(retval==OK)?"OK":"NOT_OK");

    return retval;	
				
#endif/*TERRESTRIAL_FRONTEND_SUPPORTED*/
}

HDI_STATUS HDIRequestDigitalLockXt(DEVICE_NO device_no, DIGITAL_TUNE_REQUEST *request_p)
{
#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
    unsigned int tuneshareIndex=0;
    HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT pLocked;
    int rval =0;
    TunerCaps *tunerCaps =NULL;
    TunerTune tuneParam = {0};
#ifdef SHIM_USB_TUNER_SUPPORT
    XUSBTunerTune   xusbtunertune = {0};       
    XUSBTunerCapsV0 *usbtuner_caps = NULL;    
#endif /* SHIM_USB_TUNER_SUPPORT */
    UBYTE os_err = 0;
    SHIM_TERRESTRIAL_FE_STATUS *pTerrDev = NULL;
    char buff [] = POLL_TERR_AUTO_MOD;
#endif

#ifndef TERRESTRIAL_FRONTEND_SUPPORTED
    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_SUPPORTED");

    return FEATURE_NOT_SUPPORTED;
#else /*real driver */
#ifdef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
				device_no = gTunerInfo[device_no].TerrFeIndex;
#endif

	if (FALSE == SHIM_IsDeviceInserted(device_no, TERRESTRIAL))
	{
		return HDISHIM_ERR_FRONTEND_NOT_AVAILABLE;
	}

    /* do parameter checking here */
    if( ( device_no >= gTotalTerrestrialTuners) ||( request_p == NULL ) )
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Parameter Error");
        return PARAMETER_ERROR;
    }

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Tuner Device No : %d, Mode : %s",
	      device_no,(request_p->mode == 0) ? "DVB_TERRESTRIAL" : "ATSC_TERRESTRIAL");

    pTerrDev = &gTERRFE[device_no];

    switch ( request_p->mode )
    {
        case DVB_TERRESTRIAL:
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[DVB_TERRESTRIAL]Tuner Device No : %d, Mode : %d, Freq : %d, Carrier Mode :%d, bandwidth: %d"
        	      "Guard: %d, Spectrum Mode %d, QAM: %d, coderate %d, hierarchy: %d,stream_hierarchy: %d",
        	      device_no,request_p->mode,request_p->digital_type.dvb_request->frequency,
        	      request_p->digital_type.dvb_request->carrier_mode,
        	      request_p->digital_type.dvb_request->bandwidth, request_p->digital_type.dvb_request->guard,
        	      request_p->digital_type.dvb_request->spectrum_mode, request_p->digital_type.dvb_request->qam_mode,
        	      request_p->digital_type.dvb_request->code_rate, request_p->digital_type.dvb_request->hierarchy,
        	      request_p->digital_type.dvb_request->stream_hierarchy);
            
            /* Check whether tuner is already locked for the requested if it is then
               return the TUNER locked notification. */
            if( (pTerrDev->lock_status == DIGITAL_FRONT_END_LOCKED) &&
            (pTerrDev->frequency == request_p->digital_type.dvb_request->frequency) &&
            (pTerrDev->u.DVB_T.carrier_mode == request_p->digital_type.dvb_request->carrier_mode) &&
            (pTerrDev->u.DVB_T.bandwidth == request_p->digital_type.dvb_request->bandwidth) &&
            (pTerrDev->u.DVB_T.guard == request_p->digital_type.dvb_request->guard) &&
            (pTerrDev->u.DVB_T.spectrum_mode == request_p->digital_type.dvb_request->spectrum_mode) &&
            (pTerrDev->u.DVB_T.qam_mode == request_p->digital_type.dvb_request->qam_mode) &&
            (pTerrDev->u.DVB_T.code_rate == request_p->digital_type.dvb_request->code_rate) &&
            (pTerrDev->u.DVB_T.hierarchy == request_p->digital_type.dvb_request->hierarchy) &&
            (pTerrDev->u.DVB_T.stream_hierarchy == request_p->digital_type.dvb_request->stream_hierarchy) &&
            (pTerrDev->tag == request_p->digital_type.dvb_request->tune_request))
            {
                for(tuneshareIndex = 0; tuneshareIndex < pTerrDev->num_shares; tuneshareIndex++)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Tuner is locked already, doing core notification for Xconnection %d",
                                        pTerrDev->xconnection[tuneshareIndex]);
                    pLocked.xconnection = pTerrDev->xconnection[tuneshareIndex];
                    pLocked.tag = pTerrDev->tag;
                    SHIM_TunerOSQPostToCore(HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT, &pLocked,
                                    (USHORT)sizeof(HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT));
                }
                return OK;/* Since terrestrail front end is in locked state and core is notified just return success */
            }
            else
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Making a new request for new parameters");
                /* Check whether the terrestrial tuner is used if it is then perform request lock operation. */
                    if(pTerrDev->in_use)
                    {
                        if (!gTERRFE[device_no].bIsPluggable)
                        {
                        tunerCaps = &gTERRFE[device_no].tuner_caps;
                        if ( (request_p->digital_type.dvb_request->frequency < (tunerCaps->u.DVBT.frequencyMin * 100)) ||
                             (request_p->digital_type.dvb_request->frequency > (tunerCaps->u.DVBT.frequencyMax * 100)))
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"parameter error (frequency)");
                            return PARAMETER_ERROR;
                        }
                        }
#ifdef SHIM_USB_TUNER_SUPPORT
                        else
                        {
                            usbtuner_caps = &gTERRFE[device_no].usbtuner_caps;

                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"req freq:%u usb tuner caps min freq:%u max freq:%u device_no:%d",request_p->digital_type.dvb_request->frequency,usbtuner_caps->u.dvbt.frequencyMin,usbtuner_caps->u.dvbt.frequencyMax,device_no);

                            if ( (request_p->digital_type.dvb_request->frequency < (usbtuner_caps->u.dvbt.frequencyMin * 100)) ||
                                 (request_p->digital_type.dvb_request->frequency > (usbtuner_caps->u.dvbt.frequencyMax * 100)))
                            {
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"parameter error (frequency)");
                                return PARAMETER_ERROR;
                            }                        
                        }
#endif /* SHIM_USB_TUNER_SUPPORT */

                        OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
                        if(os_err != OS_NO_ERR)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                            return NOT_OK;
                        }

                        pTerrDev->lock_status = DIGITAL_FRONT_END_NOT_LOCKED;
                        pTerrDev->lock_requested = true;
                        getCurrentTimeStamp(&pTerrDev->requestTime);
                        pTerrDev->frequency = request_p->digital_type.dvb_request->frequency;
                        pTerrDev->u.DVB_T.carrier_mode = request_p->digital_type.dvb_request->carrier_mode;
                        pTerrDev->u.DVB_T.bandwidth = request_p->digital_type.dvb_request->bandwidth;
                        pTerrDev->u.DVB_T.guard = request_p->digital_type.dvb_request->guard;
                        pTerrDev->u.DVB_T.spectrum_mode = request_p->digital_type.dvb_request->spectrum_mode;
                        pTerrDev->u.DVB_T.qam_mode = request_p->digital_type.dvb_request->qam_mode;
                        pTerrDev->u.DVB_T.code_rate = request_p->digital_type.dvb_request->code_rate;
                        pTerrDev->u.DVB_T.hierarchy = request_p->digital_type.dvb_request->hierarchy;
                        pTerrDev->u.DVB_T.stream_hierarchy = request_p->digital_type.dvb_request->stream_hierarchy;
                        pTerrDev->tag = request_p->digital_type.dvb_request->tune_request;


            /*             HDI_TUNER_DBG_MSG(("Terr Tuning Parameters Passed Frequency = %d\n \ */
            /*                                 symbol_rate = %dDVBT_qam_mode = %d\ncode rate=%d\nouter_coding = %d", */
            /*                                DVBT_p->frequency,DVBT_p->symbol_rate,DVBT_p->DVBT_qam_mode,DVBT_p->code_rate,DVBT_p->outer_coding)); */
                        os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);
                        if(os_err != OS_NO_ERR)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "OSSemPost failure %d",os_err);
                            return NOT_OK;
                        }
                        
                        if ( !gTERRFE[device_no].bIsPluggable )
                        {
                            gTERRFE[device_no].configuredMode = TUNER_MODE_TER_DVB_T;	/* When TerrFrontEndHandle is waken up by writing to FIFO we are checking for the mode. Hence updating it here */					
                        }
#ifdef SHIM_USB_TUNER_SUPPORT
                        else
                        {
                            gTERRFE[device_no].configuredMode = XUSB_TUNER_MODE_TER_DVB_T;
                        }
#endif /* SHIM_USB_TUNER_SUPPORT */
                        
                        if (pTerrDev->u.DVB_T.qam_mode == MOD_AUTO_QAM)
                        {
                            pTerrDev->u.DVB_T.currentQAMMod = 0;
                            pTerrDev->u.DVB_T.currentPSKMod = 0;
                            pTerrDev->u.DVB_T.auto_mod_requested = TRUE; /* auto_mod_requested will be handled in FE task context */

                            write(gtunerWriteFifoFd, POLL_TERR_AUTO_MOD, sizeof(buff)); /* writing into the FIFO to wake up the Hydrid tuner task */
                                            
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Tuning with Auto Mode so Returning Immediately");
                            /*Returning from the call without tuning to the driver*/
                            return OK;
                        }
                        else
                        {
                            pTerrDev->u.DVB_T.auto_mod_requested = FALSE;
                        }

                        
                        if (!gTERRFE[device_no].bIsPluggable)
                        {
                        tuneParam.mode = TUNER_MODE_TER_DVB_T;
                        tuneParam.u.DVBT.modulation.qam =  hdi2cdi_mod_conversion(pTerrDev->u.DVB_T.qam_mode);
                        tuneParam.u.DVBT.modulation.analogue = 0;
                        tuneParam.u.DVBT.modulation.psk = 0;
                        tuneParam.u.DVBT.modulation.vsb = 0;
                    /* Unit conversion from Hz in units of 10(HDI) to CDI (KHz)*/
                        tuneParam.u.DVBT.frequency = (uint32_t)pTerrDev->frequency/100;
                        if (pTerrDev->u.DVB_T.stream_hierarchy == LOW_PRIORITY_STREAM)
                        {
                            tuneParam.u.DVBT.codeRateLP = hdi2cdi_coderate_conversion(pTerrDev->u.DVB_T.code_rate);
                            tuneParam.u.DVBT.codeRateHP = 0;
                        }
                        else if (pTerrDev->u.DVB_T.stream_hierarchy == HIGH_PRIORITY_STREAM)
                        {
                            tuneParam.u.DVBT.codeRateHP = hdi2cdi_coderate_conversion(pTerrDev->u.DVB_T.code_rate);
                            tuneParam.u.DVBT.codeRateLP = 0;
                        }
                        else
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIRequestDigitalLockXt Invalid Stream priority %d",
                                              pTerrDev->u.DVB_T.stream_hierarchy);
                            tuneParam.u.DVBT.codeRateLP = 0;
                            tuneParam.u.DVBT.codeRateHP = 0;
                        }

                        tuneParam.u.DVBT.bandwidth = hdi2cdi_bandwidth_conversion(pTerrDev->u.DVB_T.bandwidth);
                        tuneParam.u.DVBT.hierarchy = hdi2cdi_hierarchy_conversion(pTerrDev->u.DVB_T.hierarchy); /* TUNER_HIERARCHY_NONE shall be assigned for issue_19 based drivers */
                        tuneParam.u.DVBT.guardInterval = hdi2cdi_guard_conversion(pTerrDev->u.DVB_T.guard);
                        tuneParam.u.DVBT.transmissionMode = hdi2cdi_transmode_conversion(pTerrDev->u.DVB_T.carrier_mode);
                        tuneParam.u.DVBT.inversion = TUNER_INVERSION_OFF;//needs clarification

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Terr Tuning Parameters To CDI Frequency = %d\n Mode=%d QAM =%d \n"
                                        "CodeRateLP=%d, CodeRateHP=%d, bandwidth=%d"
                                        "hierarchy=%d, guardInterval=%d, transmissionmode=%d"
                                        "inversion=%d",
                                        tuneParam.u.DVBT.frequency, tuneParam.mode,tuneParam.u.DVBT.modulation.qam,
                                        tuneParam.u.DVBT.codeRateLP, tuneParam.u.DVBT.codeRateHP,
                                        tuneParam.u.DVBT.bandwidth, tuneParam.u.DVBT.hierarchy,
                                        tuneParam.u.DVBT.guardInterval, tuneParam.u.DVBT.transmissionMode,
                                        tuneParam.u.DVBT.inversion);

                        rval = TUNER_IOCTL(gTERRFE[device_no].fd, TUNER_TUNE,&tuneParam);
                        if ( rval == -1)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to set tune parameters ");
                            return NOT_OK;
                        }
                                        
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Suuccessfully issued TUNER_TUNE request");
                        return OK;
                       }
#ifdef SHIM_USB_TUNER_SUPPORT
                       else
                        {
                            xusbtunertune.mode = XUSB_TUNER_MODE_TER_DVB_T;
                            xusbtunertune.u.dvbt.modulation.qam =  hdi2cdi_usbtuner_mod_conversion(pTerrDev->u.DVB_T.qam_mode);
                            xusbtunertune.u.dvbt.modulation.psk = 0;
                        /* Unit conversion from Hz in units of 10(HDI) to CDI (KHz)*/
                            xusbtunertune.u.dvbt.frequency = (uint32_t)pTerrDev->frequency/100;
                            if ((pTerrDev->u.DVB_T.stream_hierarchy == LOW_PRIORITY_STREAM)
                                ||(pTerrDev->u.DVB_T.stream_hierarchy == HIGH_PRIORITY_STREAM))
                            {
                                xusbtunertune.u.dvbt.codeRate = hdi2cdi_usbtuner_coderate_conversion(pTerrDev->u.DVB_T.code_rate);
                                xusbtunertune.u.dvbt.codeRate = 0;
                            }
                            else
                            {
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDIRequestDigitalLockXt Invalid Stream priority %d",
                                                  pTerrDev->u.DVB_T.stream_hierarchy);
                                xusbtunertune.u.dvbt.codeRate = 0;
                            }

                            xusbtunertune.u.dvbt.bandwidth = hdi2cdi_usbtuner_bandwidth_conversion(pTerrDev->u.DVB_T.bandwidth);
                            xusbtunertune.u.dvbt.hierarchy = hdi2cdi_usbtuner_hierarchy_conversion(pTerrDev->u.DVB_T.hierarchy);  /* XTUNER_HIERARCHY_NONE shall be assigned for issue_19 based drivers */
                            xusbtunertune.u.dvbt.guardInterval = hdi2cdi_usbtuner_guard_conversion(pTerrDev->u.DVB_T.guard);
                            xusbtunertune.u.dvbt.transmissionMode = hdi2cdi_usbtuner_transmode_conversion(pTerrDev->u.DVB_T.carrier_mode);


                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Terr Tuning Paraeters To CDI Frequency = %d\n Mode=%d QAM =%d \n"
                                            "CodeRate=%d,  bandwidth=%d"
                                            "hierarchy=%d, guardInterval=%d, transmissionmode=%d",
                                            xusbtunertune.u.dvbt.frequency, xusbtunertune.mode,xusbtunertune.u.dvbt.modulation.qam,
                                            xusbtunertune.u.dvbt.codeRate,
                                            xusbtunertune.u.dvbt.bandwidth, xusbtunertune.u.dvbt.hierarchy,
                                            xusbtunertune.u.dvbt.guardInterval, xusbtunertune.u.dvbt.transmissionMode );

                            
                            rval = xusb_tuner_tune(gTERRFE[device_no].fd,&xusbtunertune);
                            if ( rval == -1)
                            {
                                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to set tune parameters ");
                                return NOT_OK;
                            }
                           TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Suuccessfully issued TUNER_TUNE request");
                           return OK;
                       }
#endif /* SHIM_USB_TUNER_SUPPORT */




                    }
                    else
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Frontend is not Activated");
                        return NOT_OK;
                    }
                }
            }
            break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
        case DVB_T2_TERRESTRIAL:
        {
            uint32_t validFlags = 0;
            TunerTuneMandatoryDVBT2      mandatory;
            TunerTuneDiscretionaryDVBT2  discretionary;
                
            tuneParam.u.DVBT2.mandatory= &mandatory;
            tuneParam.u.DVBT2.discretionary = &discretionary;

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[DVB_T2] tune-Type[%d] PLPtype[%d] plp_id[%d] Freq[%d] bandwidth[%d] carrier-mode[%d] ",                                
                                request_p->digital_type.dvb_t2_request->tune_type,
                                request_p->digital_type.dvb_t2_request->plp_type,
                                request_p->digital_type.dvb_t2_request->plp_id,
                                request_p->digital_type.dvb_t2_request->frequency,
                                request_p->digital_type.dvb_t2_request->bandwidth,
                                request_p->digital_type.dvb_t2_request->carrier_mode);

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[DVB_T2] GI[%d] IO[%d] papr_mode[%d] pilot[%d] const_rotation[%d] spectrum[%d] ext_carrier[%d]",
                                request_p->digital_type.dvb_t2_request->guard,
                                request_p->digital_type.dvb_t2_request->io_mode,
                                request_p->digital_type.dvb_t2_request->papr_mode,
                                request_p->digital_type.dvb_t2_request->pilot,
                                request_p->digital_type.dvb_t2_request->const_rotation,
                                request_p->digital_type.dvb_t2_request->spectrum,
                                request_p->digital_type.dvb_t2_request->ext_carrier );
                                
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[DVB_T2] tune_type[%d] lock_status[%d]",
                                pTerrDev->DVB_T2.tune_type,
                                pTerrDev->lock_status );                

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[DVB_T2] [DIGITAL_TUNE_L1] Device No[%d] ", device_no );

            if (
#ifndef  SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            (typeMap[device_no].active_frontend_type == SHIM_TERRESTRIAL_FE)
#else
            (gTunerInfo[device_no].active_fe_type==FRONTEND_TERRISTRIAL)
#endif
                && (pTerrDev->DVB_T2.tune_type == DIGITAL_TUNE_ALL) /* directly tune to service */
                && (pTerrDev->lock_status == DIGITAL_FRONT_END_LOCKED) 
                && (pTerrDev->frequency == request_p->digital_type.dvb_t2_request->frequency) 
                && (pTerrDev->DVB_T2.bandwidth == request_p->digital_type.dvb_t2_request->bandwidth) 
                && (pTerrDev->tag == request_p->digital_type.dvb_t2_request->tune_request))
            {
                for(tuneshareIndex = 0; tuneshareIndex < pTerrDev->num_shares; tuneshareIndex++) 
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Tuner is locked already, doing core notification for Xconnection %d",
                                        pTerrDev->xconnection[tuneshareIndex]);
                    pLocked.xconnection = pTerrDev->xconnection[tuneshareIndex];
                    pLocked.tag = pTerrDev->tag;
                    SHIM_TunerOSQPostToCore(HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT, &pLocked,
                                    (USHORT)sizeof(HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT));
                }
                
                return OK;/* Since terrestrial front end is in locked state and core is notified just return success */                
            }
 
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Making a new request for new parameters");
                /* Check whether the terrestrial tuner is used if it is then perform request lock operation. */
                if(pTerrDev->in_use)
                {
                    if (gTERRFE[device_no].tunerVersion != TUNER_CAP_V1)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"tunerVersion not matched");
                        return NOT_OK;                        
                    }

                    if ( (request_p->digital_type.dvb_t2_request->frequency < (gTERRFE[device_no].capsDVBT2.frequencyMin * 100)) ||
                         (request_p->digital_type.dvb_t2_request->frequency > (gTERRFE[device_no].capsDVBT2.frequencyMax * 100)))
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"parameter error (frequency)");
                        return PARAMETER_ERROR;
                    }				

                    OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
                    if(os_err != OS_NO_ERR)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                        return NOT_OK;
                    }

                    pTerrDev->lock_status = DIGITAL_FRONT_END_NOT_LOCKED;
                    pTerrDev->lock_requested = true;
                    getCurrentTimeStamp(&pTerrDev->requestTime);
                    pTerrDev->frequency = request_p->digital_type.dvb_t2_request->frequency/100; /* Unit conversion from Hz in units of 10(HDI) to CDI (KHz)*/

                    pTerrDev->DVB_T2.tune_type = request_p->digital_type.dvb_t2_request->tune_type;
                    pTerrDev->DVB_T2.carrier_mode = request_p->digital_type.dvb_t2_request->carrier_mode;
                    pTerrDev->DVB_T2.bandwidth  = request_p->digital_type.dvb_t2_request->bandwidth; 
                    pTerrDev->DVB_T2.guard  = request_p->digital_type.dvb_t2_request->guard;
                    pTerrDev->DVB_T2.io_mode  = request_p->digital_type.dvb_t2_request->io_mode;
                    pTerrDev->DVB_T2.papr_mode  = request_p->digital_type.dvb_t2_request->papr_mode;
                    pTerrDev->DVB_T2.pilot  = request_p->digital_type.dvb_t2_request->pilot;
                    pTerrDev->DVB_T2.ext_carrier  = request_p->digital_type.dvb_t2_request->ext_carrier;
                    pTerrDev->DVB_T2.const_rotation  = request_p->digital_type.dvb_t2_request->const_rotation;
                    pTerrDev->DVB_T2.spectrum  = request_p->digital_type.dvb_t2_request->spectrum;
                    pTerrDev->DVB_T2.plp_type  = request_p->digital_type.dvb_t2_request->plp_type;
                    pTerrDev->DVB_T2.plp_id  = request_p->digital_type.dvb_t2_request->plp_id;
                    pTerrDev->tag = request_p->digital_type.dvb_t2_request->tune_request;

                    os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);
                    if(os_err != OS_NO_ERR)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "OSSemPost failure %d",os_err);
                        return NOT_OK;
                    }
                    
                    gTERRFE[device_no].configuredMode = TUNER_MODE_TER_DVB_T2;  /* When TerrFrontEndHandle is waken up by writing to FIFO we are checking for the mode. Hence updating it here */					
                    tuneParam.mode = TUNER_MODE_TER_DVB_T2;

                    switch(pTerrDev->DVB_T2.tune_type)
                    {
                        case DIGITAL_TUNE_L1:
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[DVB_T2] [DIGITAL_TUNE_L1] Device No[%d] ", device_no );
                            tuneParam.u.DVBT2.requestType =  TUNER_TUNE_REQUEST_L1;
                            tuneParam.u.DVBT2.plp = INVALID_DVB_T2_TUNE_PARAMETER;
                            tuneParam.u.DVBT2.discretionary->plpType = TUNER_DVBT2_PLP_TYPE_1_COMMON;/* for L1 request, PLP id and PLP type are invalid */
                            break;
                        case DIGITAL_TUNE_PLP:
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[DVB_T2] [DIGITAL_TUNE_PLP] Device No[%d] ", device_no );
                            if (pTerrDev->DVB_T2.plp_type != TUNER_TPS_DVBT2_PLP_TYPE_1_COMMON
                                && pTerrDev->DVB_T2.plp_type != TUNER_TPS_DVBT2_PLP_TYPE_2_COMMON)
                            {
                                tuneParam.u.DVBT2.requestType =  TUNER_TUNE_REQUEST_PLP;
                            }
                            break;
                        case DIGITAL_TUNE_ALL:
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[DVB_T2] [DIGITAL_TUNE_ALL] Device No[%d] ", device_no );
                            if (pTerrDev->DVB_T2.plp_type != TUNER_TPS_DVBT2_PLP_TYPE_1_COMMON
                                && pTerrDev->DVB_T2.plp_type != TUNER_TPS_DVBT2_PLP_TYPE_2_COMMON)
                            {
                                tuneParam.u.DVBT2.requestType =  TUNER_TUNE_REQUEST_FULL;
                            }
                            break;
                        default:
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Invalid tune request [%d]",pTerrDev->DVB_T2.tune_type);
                            break;
                    }                                

                    if ( tuneParam.u.DVBT2.requestType == TUNER_TUNE_REQUEST_PLP 
                        || tuneParam.u.DVBT2.requestType == TUNER_TUNE_REQUEST_FULL )
                    {
                        tuneParam.u.DVBT2.plp = pTerrDev->DVB_T2.plp_id;
                        tuneParam.u.DVBT2.discretionary->plpType = hdi2cdi_DVBT2_PlpType_conversion (pTerrDev->DVB_T2.plp_type, &validFlags);
                    }

                    tuneParam.u.DVBT2.mandatory->frequency = pTerrDev->frequency;
                    tuneParam.u.DVBT2.mandatory->bandwidth = hdi2cdi_DVBT2_bandwidth_conversion(pTerrDev->DVB_T2.bandwidth);

                    tuneParam.u.DVBT2.discretionary->plpDataRate = INVALID_DVB_T2_TUNE_PARAMETER; 
                    tuneParam.u.DVBT2.discretionary->spatialMux = INVALID_DVB_T2_TUNE_PARAMETER;
                    tuneParam.u.DVBT2.discretionary->guardInterval = hdi2cdi_DVBT2_guard_conversion(pTerrDev->DVB_T2.guard, &validFlags);
                    tuneParam.u.DVBT2.discretionary->transmissionMode = hdi2cdi_DVBT2_transmode_conversion(pTerrDev->DVB_T2.carrier_mode, &validFlags);
                    tuneParam.u.DVBT2.discretionary->paprMode = hdi2cdi_DVBT2_PaprMode_conversion (pTerrDev->DVB_T2.papr_mode, &validFlags);
                    tuneParam.u.DVBT2.discretionary->pilotPattern = hdi2cdi_DVBT2_PilotPattern_conversion (pTerrDev->DVB_T2.pilot, &validFlags);
                    tuneParam.u.DVBT2.discretionary->extCarrier = hdi2cdi_DVBT2_extCarrier_conversion(pTerrDev->DVB_T2.ext_carrier, &validFlags);
                    tuneParam.u.DVBT2.discretionary->rotatedConstellation = hdi2cdi_DVBT2_rotateConstellation_conversion (pTerrDev->DVB_T2.const_rotation, &validFlags);
                    tuneParam.u.DVBT2.discretionary->frameLength = INVALID_DVB_T2_TUNE_PARAMETER;
                    tuneParam.u.DVBT2.discretionary->fefPresent = INVALID_DVB_T2_TUNE_PARAMETER;
                    tuneParam.u.DVBT2.discretionary->fefLength = INVALID_DVB_T2_TUNE_PARAMETER;
                    tuneParam.u.DVBT2.discretionary->spectrumInversion = hdi2cdi_DVBT2_spectrumInversion_conversion (pTerrDev->DVB_T2.spectrum, &validFlags);

                    tuneParam.u.DVBT2.discretionary->validFlags = validFlags;

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Terr Tuning Parameters To CDI Freq= %d\n bandwidth=%d validFlags=%#x",
                                    tuneParam.u.DVBT2.mandatory->frequency, tuneParam.u.DVBT2.mandatory->bandwidth,
                                    tuneParam.u.DVBT2.discretionary->validFlags);

                    rval = TUNER_IOCTL(gTERRFE[device_no].fd, TUNER_TUNE,&tuneParam);
                    if ( rval == -1)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to set tune parameters ");
                        return NOT_OK;
                    }
                                    
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Suuccessfully issued TUNER_TUNE request");
                    return OK;
                }

                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Frontend is not Activated");
                return NOT_OK;
            }
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," type[%d]",(typeMap[device_no].type));
#else
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," type[%d]",(gTunerInfo[device_no].active_fe_type));
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
        }
        break;
#endif

        case ATSC_TERRESTRIAL:
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[ATSC_TERRESTRIAL] Device No[%d] Mode[%d] Freq[%d] req-Mod[%d] mod[%d] lockstatus[%d]",
                                device_no,
                                request_p->mode,
                                request_p->digital_type.atsc_request->frequency,
                                request_p->digital_type.atsc_request->modulation,
                                pTerrDev->u.ATSC_T.atsct_modulation,
                                pTerrDev->lock_status);

#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," type[%d]",(typeMap[device_no].type));
#else
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," type[%d]",(gTunerInfo[device_no].active_fe_type));

#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
            /* Check whether tuner is already locked for the requested if it is then
               return the TUNER locked notification. */
            if( 
#ifndef  SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                (typeMap[device_no].active_frontend_type == SHIM_TERRESTRIAL_FE) 
#else
                            (gTunerInfo[device_no].active_fe_type==FRONTEND_TERRISTRIAL)
#endif
               && (pTerrDev->lock_status == DIGITAL_FRONT_END_LOCKED) 
			   && (pTerrDev->frequency == request_p->digital_type.atsc_request->frequency) 
			   && (pTerrDev->tag == request_p->digital_type.atsc_request->locked_tag)) /* CJH - (ATSC_8VSB == request_p->digital_type.atsc_request->modulation)  && */
            {
                for(tuneshareIndex = 0; tuneshareIndex < pTerrDev->num_shares; tuneshareIndex++)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Tuner is locked already, doing core notification for Xconnection %d",
                                    pTerrDev->xconnection[tuneshareIndex]);

                    pLocked.xconnection = pTerrDev->xconnection[tuneshareIndex];
                    pLocked.tag = pTerrDev->tag;

                    SHIM_TunerOSQPostToCore(HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT, &pLocked,
                                (USHORT)sizeof(HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT));
                }
                
                return OK;/* Since terrestrail front end is in locked state and core is notified just return success */                
            }
            else
            {
            	TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Making a new request for new parameters");
            	/* Check whether the terrestrial tuner is used if it is then perform request lock operation. */
                if(pTerrDev->in_use)
                {
                        tunerCaps = &gTERRFE[device_no].tuner_caps;
                        if ( (request_p->digital_type.atsc_request->frequency < (tunerCaps->u.ATSC.frequencyMin * 100)) ||
                             (request_p->digital_type.atsc_request->frequency > (tunerCaps->u.ATSC.frequencyMax * 100)))
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"parameter error (frequency)");
                            /* return PARAMETER_ERROR; */  /* CJH - unit in terms of KHz is not validated for ATSC */
                        }
                    OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
                    if(os_err != OS_NO_ERR)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                        return NOT_OK;
                    }

                    pTerrDev->lock_status = DIGITAL_FRONT_END_NOT_LOCKED;
                    pTerrDev->lock_requested = true;
                    getCurrentTimeStamp(&pTerrDev->requestTime);
                    pTerrDev->frequency = request_p->digital_type.atsc_request->frequency; /* CJH - Its working without multiplying with 100 which denotes KHz */
                   
                    pTerrDev->tag = request_p->digital_type.atsc_request->locked_tag;

                    os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);
                    if(os_err != OS_NO_ERR)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "OSSemPost failure %d",os_err);
                        return NOT_OK;
                    }

                    gTERRFE[device_no].configuredMode = TUNER_MODE_TER_ATSC;
                    tuneParam.mode = TUNER_MODE_TER_ATSC;
                    tuneParam.u.ATSC.modulation.qam =  0;
                    tuneParam.u.ATSC.modulation.psk = 0;
                    tuneParam.u.ATSC.modulation.analogue = 0;                    
                    tuneParam.u.ATSC.modulation.vsb = TUNER_MODULATION_8VSB; 
                    tuneParam.u.ATSC.frequency = (uint32_t)pTerrDev->frequency; 
                    tuneParam.u.ATSC.fec  = TUNER_FEC_AUTO; 
                    tuneParam.u.ATSC.inversion = TUNER_INVERSION_AUTO;

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "ATSC-T Tuning Parameters To CDI Frequency[%d]\n Mode[%d] VSB[%d] FEC[%d] inversion[%d]\n",
        		      tuneParam.u.ATSC.frequency, tuneParam.mode,tuneParam.u.ATSC.modulation.vsb,
        		      tuneParam.u.ATSC.fec, tuneParam.u.ATSC.inversion);

                    rval = TUNER_IOCTL(gTERRFE[device_no].fd, TUNER_TUNE,&tuneParam);
                    if ( rval == -1)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to set tune parameters ");
                        return NOT_OK;
                    }
                    
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Suuccessfully issued TUNER_TUNE request");
                    return OK;
                }
                else
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Frontend is not Activated");
                    return NOT_OK;
                }
            }
        }
            break;
			
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
		case ISDB_TERRESTRIAL:
		{

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[ISDBT] tune-Type[%d] Freq[%d] bandwidth[%d] carrier-mode[%d] ",                                
                                request_p->digital_type.isdbt_request->tune_type,
                                request_p->digital_type.isdbt_request->frequency,
                                request_p->digital_type.isdbt_request->bandwidth,
                                request_p->digital_type.isdbt_request->carrier_mode);

            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[ISDBT] GI[%d] spectrum[%d]",
                                request_p->digital_type.isdbt_request->guard,
                                request_p->digital_type.isdbt_request->spectrum);

            if (
#ifndef  SHIM_CONFIG_DEMUX_CAPS_REFACTORING
                            (typeMap[device_no].active_frontend_type == SHIM_TERRESTRIAL_FE)
#else
                            (gTunerInfo[device_no].active_fe_type==FRONTEND_TERRISTRIAL)
#endif
                && (pTerrDev->ISDB_T.tune_type == ISDBT_TUNE_NORMAL) /* directly tune to service */
                && (pTerrDev->lock_status == DIGITAL_FRONT_END_LOCKED) 
                && (pTerrDev->frequency == request_p->digital_type.isdbt_request->frequency))
            {
                for(tuneshareIndex = 0; tuneshareIndex < pTerrDev->num_shares; tuneshareIndex++) 
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Tuner is locked already, doing core notification for Xconnection %d",
                                        pTerrDev->xconnection[tuneshareIndex]);
                    pLocked.xconnection = pTerrDev->xconnection[tuneshareIndex];
                    pLocked.tag = pTerrDev->tag;
                    SHIM_TunerOSQPostToCore(HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT, &pLocked,
                                    (USHORT)sizeof(HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT));
                }
                
                return OK;/* Since terrestrial front end is in locked state and core is notified just return success */                
            }

            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Making a new request for new parameters");
                /* Check whether the terrestrial tuner is used if it is then perform request lock operation. */
                if(pTerrDev->in_use)
                {
                    if (gTERRFE[device_no].tunerVersion != TUNER_CAP_V1)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"tunerVersion not matched");
                        return NOT_OK;                        
                    }

                    if ( (request_p->digital_type.isdbt_request->frequency < (gTERRFE[device_no].capsISDBT.frequencyMin * 100)) ||
                         (request_p->digital_type.isdbt_request->frequency > (gTERRFE[device_no].capsISDBT.frequencyMax * 100)))
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"parameter error (frequency)");
                        return PARAMETER_ERROR;
                    }

                    OSSemPend(gTERRFE[device_no].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
                    if(os_err != OS_NO_ERR)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failure %d",os_err);
                        return NOT_OK;
                    }

                    pTerrDev->lock_status = DIGITAL_FRONT_END_NOT_LOCKED;
                    pTerrDev->lock_requested = true;
                    getCurrentTimeStamp(&pTerrDev->requestTime);
                    pTerrDev->frequency = request_p->digital_type.isdbt_request->frequency/100; /* Unit conversion from Hz in units of 10(HDI) to CDI (KHz)*/

                    pTerrDev->ISDB_T.tune_type = request_p->digital_type.isdbt_request->tune_type;
                    pTerrDev->ISDB_T.carrier_mode = request_p->digital_type.isdbt_request->carrier_mode;
                    pTerrDev->ISDB_T.bandwidth  = request_p->digital_type.isdbt_request->bandwidth; 
                    pTerrDev->ISDB_T.guard  = request_p->digital_type.isdbt_request->guard;
                    pTerrDev->ISDB_T.spectrum  = request_p->digital_type.isdbt_request->spectrum;
                    pTerrDev->tag = request_p->digital_type.isdbt_request->tune_request;

                    os_err = (UBYTE)OSSemPost(gTERRFE[device_no].terr_fe_sem);
                    if(os_err != OS_NO_ERR)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "OSSemPost failure %d",os_err);
                        return NOT_OK;
                    }
                    
                    gTERRFE[device_no].configuredMode = TUNER_MODE_TER_ISDB_T;  /* When TerrFrontEndHandle is waken up by writing to FIFO we are checking for the mode. Hence updating it here */					
                    tuneParam.mode = TUNER_MODE_TER_ISDB_T;

					switch(pTerrDev->ISDB_T.tune_type)
					{
						case ISDBT_TUNE_NORMAL:
							TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[ISDB_T] [ISDBT_TUNE_NORMAL] Device No[%d] ", device_no );
							tuneParam.u.ISDBT.mandatory.frequency = pTerrDev->frequency;
							tuneParam.u.ISDBT.mandatory.bandwidth = hdi2cdi_ISDBT_bandwidth_conversion(pTerrDev->ISDB_T.bandwidth);
							tuneParam.u.ISDBT.mandatory.guardInterval = pTerrDev->ISDB_T.guard;
							tuneParam.u.ISDBT.mandatory.transmissionMode = (uint8_t) hdi2cdi_ISDBT_carriermode_conversion(pTerrDev->ISDB_T.carrier_mode);
							tuneParam.u.ISDBT.mandatory.inversion = TUNER_INVERSION_AUTO;
							break;

						default:
							TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Invalid tune request [%d]",pTerrDev->ISDB_T.tune_type);
							break;
					}

					tuneParam.u.ISDBT.discretionary.validFlags = gTERRFE[device_no].capsISDBT.isdbtFeatures
																	& (TUNER_ISDBT_FEATURE_AUTO_GUARD | TUNER_ISDBT_FEATURE_AUTO_TMODE); /* ISDB-T supports only two types */

                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Terr Tuning Parameters To CDI Freq= %d\n bandwidth=%d validFlags=%#x",
                                    tuneParam.u.ISDBT.mandatory.frequency, tuneParam.u.ISDBT.mandatory.bandwidth,
                                    tuneParam.u.ISDBT.discretionary.validFlags);

                    rval = TUNER_IOCTL(gTERRFE[device_no].fd, TUNER_TUNE,&tuneParam);
                    if ( rval == -1)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to set tune parameters ");
                        return NOT_OK;
                    }
                                    
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Suuccessfully issued TUNER_TUNE request");
                    return OK;
                }

                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Frontend is not Activated");
                return NOT_OK;
            }
#ifndef SHIM_CONFIG_DEMUX_CAPS_REFACTORING
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," type[%d]",(typeMap[device_no].type));
#else
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," type[%d]",(gTunerInfo[device_no].active_fe_type));
#endif  /*SHIM_CONFIG_DEMUX_CAPS_REFACTORING*/
        }
        break;
#endif

        default:
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Invalid Digital Tuner Request");
            break;
    }

    return OK;    
#endif
}

#ifdef TERRESTRIAL_FRONTEND_SUPPORTED
void PostTerrFrontEndStatusToCore(DIGITAL_LOCK_STATUS NewStatus,int frontend_index,TunerStatus *pCurrentTunerParams)
{
    int tuneshareIndex = 0;
    HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT  pLocked;
    HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT  pNotLocked;

    /* Semaphore is taken in the caller context */
    if (NewStatus == DIGITAL_FRONT_END_LOCKED)
    {
        /* For all the XConn's shared by the device post the locked event */
        for(tuneshareIndex = 0; tuneshareIndex < gTERRFE[frontend_index].num_shares; tuneshareIndex++)
        {
            pLocked.xconnection = gTERRFE[frontend_index].xconnection[tuneshareIndex];
            pLocked.tag = gTERRFE[frontend_index].tag;
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Posting TUNER_EVENT_SYNC_LOCKED to the core. XConn = %d ",pLocked.xconnection);
            
            SHIM_TunerOSQPostToCore(HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT, &pLocked,
                  (USHORT)sizeof(HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT));
        }
        gTERRFE[frontend_index].lock_status = DIGITAL_FRONT_END_LOCKED;
    }
    else
    {
        /* For all the XConn's shared by the device post the unlocked event */
        for (tuneshareIndex = 0; tuneshareIndex < gTERRFE[frontend_index].num_shares;tuneshareIndex++)
        {
            pNotLocked.xconnection = gTERRFE[frontend_index].xconnection[tuneshareIndex];
	    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Posting TUNER_EVENT_SYNC_UNLOCKED to the core. XConn = %d ",pNotLocked.xconnection);
	    pNotLocked.tag = gTERRFE[frontend_index].tag;
            SHIM_TunerOSQPostToCore(HDI_EV_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT, &pNotLocked,
            (USHORT)sizeof(HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT));
        }
        gTERRFE[frontend_index].lock_status = DIGITAL_FRONT_END_NOT_LOCKED;
    }
}

void TerrFrontEndHandle(struct pollfd *pollfds, int pollval, int
                        *terrPollTimeOut, bool taskWakenUp)
{
    int rval = OK;
    int events;
    int pollTimeout = TUNER_POLL_FOR_ONE_SECOND;
    int frontend_index = 0;
    TunerStatus CurrentTunerStatus;
#ifdef SHIM_USB_TUNER_SUPPORT
    XUSBTunerStatus xusbtunerstatus;
#endif /* SHIM_USB_TUNER_SUPPORT */
    unsigned long curTimeStamp;
    DIGITAL_LOCK_STATUS CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;

    UBYTE os_err;

    TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Terrestrial Poll timed out. - polltime = %d ,taskwakenup=%d",pollval,taskWakenUp);

/* Poll timed out -> Implies we were waiting for the stable lock and the lock is stable now.
   We have to post the event to the CORE */

    if (taskWakenUp)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Hybrid Tuner task has been waken up for Auto Tune Processing");
        for(frontend_index=0;frontend_index<gTotalTerrestrialTuners;frontend_index++)
        {
            if ( !gTERRFE[frontend_index].bIsPluggable )
            {
            switch(gTERRFE[frontend_index].configuredMode)
            {
                case TUNER_MODE_TER_DVB_T:
                {
                    OSSemPend(gTERRFE[frontend_index].terr_fe_sem, OS_NO_TIMEOUT, &os_err);                    
                    if(os_err != OS_NO_ERR)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TerrFE - OSSemPend failure %d",os_err);
                        return;
                    }
                    if (autoModTune(frontend_index) == NOT_OK)
                    {
                        gTERRFE[frontend_index].u.DVB_T.auto_mod_requested = FALSE;                    
                    }
                    OSSemPost(gTERRFE[frontend_index].terr_fe_sem);
                }
                    break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                case TUNER_MODE_TER_DVB_T2:
                {
					TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"DVB_T2: autoModTune is not needed");
                }                    
                    break;
#endif                    
                case TUNER_MODE_TER_ATSC:
                {
					TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"ATSC-T: autoModTune is not needed");
                }
                    break;

#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                case TUNER_MODE_TER_ISDB_T:
                {
					TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"ISDB_T: autoModTune is not needed");
                }
                    break;
#endif

                default:
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"autoModTune is not requested!");
                }
                    break;
            }
            }
#ifdef SHIM_USB_TUNER_SUPPORT
           else
            {
                if (gTERRFE[frontend_index].configuredMode == XUSB_TUNER_MODE_TER_DVB_T)
                {
                    OSSemPend(gTERRFE[frontend_index].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
                    
                    if(os_err != OS_NO_ERR)
                    {
                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"TerrFE - OSSemPend failure %d",os_err);
                        return;
                    }

                    if (autoModTune(frontend_index) == NOT_OK)
                    {
                        gTERRFE[frontend_index].u.DVB_T.auto_mod_requested = FALSE;                    
                    }

                    OSSemPost(gTERRFE[frontend_index].terr_fe_sem);
                }            
            }
#endif /* SHIM_USB_TUNER_SUPPORT */
        }
    }

    if (pollval == 0)
    {
	for (frontend_index=(gTotalTerrestrialTuners-1);frontend_index>=0;frontend_index--)
	{
	    OSSemPend(gTERRFE[frontend_index].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
	    if(os_err != OS_NO_ERR)
	    {
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSSemPend failure %d",os_err);
		continue;
	    }

	    if (gTERRFE[frontend_index].bNotfiyEventToCore)
	    {
	       if ( !gTERRFE[frontend_index].bIsPluggable)
             { 
		if (getCurrentTunerStatus(frontend_index,&CurrentTunerStatus) == OK)
		{
               switch(CurrentTunerStatus.mode)
                    {
                        case TUNER_MODE_TER_DVB_T:
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x ",CurrentTunerStatus.u.DVBT.signalStatus);
                            
                            if (CurrentTunerStatus.u.DVBT.signalStatus & TUNER_SIGNAL_SYNC)
                            {
                                CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
                            }
                            else
                            {
                                CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;
                            }
                        }
                            break;

#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2							
                        case TUNER_MODE_TER_DVB_T2:
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x ",CurrentTunerStatus.u.DVBT2.signalStatus);
                            
                            if (CurrentTunerStatus.u.DVBT2.signalStatus & TUNER_SIGNAL_SYNC /* (DIGITAL_TUNE_PLP or DIGITAL_TUNE_ALL) ||(DIGITAL_TUNE_L1) */
                                || (CurrentTunerStatus.u.DVBT2.signalStatus & TUNER_SIGNAL_DEMOD
                                    && gTERRFE[frontend_index].DVB_T2.tune_type == DIGITAL_TUNE_L1))
                            {
                                CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
                            }
                            else
                            {
                                CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;
                            }
                        }
                            break;
#endif
                            
                        case TUNER_MODE_TER_ATSC: 
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x ",CurrentTunerStatus.u.ATSC.signalStatus);
                            if (CurrentTunerStatus.u.ATSC.signalStatus & TUNER_SIGNAL_SYNC)
                            {
                                CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
                            }
                            else
                            {
                                CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;
                            }
                        }
                            break;
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
						case TUNER_MODE_TER_ISDB_T:
						{
							TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x ",CurrentTunerStatus.u.ISDBT.signalStatus);
        	                    
            	            if (CurrentTunerStatus.u.ISDBT.signalStatus & TUNER_SIGNAL_SYNC )
            	            {
            	            	CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
            	            }
            	            else
            	            {
            	            	CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;
            	            }
						}
						break;
#endif

                        default:
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"unsupported tuner mode: %d",CurrentTunerStatus.mode);
                            rval = NOT_OK;
                        }
                            break;
                    } 
                    }
              }
#ifdef SHIM_USB_TUNER_SUPPORT
                else
                {      
                    if (getCurrentUSBTunerStatus(frontend_index,&xusbtunerstatus) == OK)                
                    {      
                        if (xusbtunerstatus.mode == XUSB_TUNER_MODE_TER_DVB_T)
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x ",xusbtunerstatus.u.dvbt.signalStatus);
                            if (xusbtunerstatus.u.dvbt.signalStatus & XUSB_TUNER_SIGNAL_SYNC)
                            {
                                    CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
                            }
                            else
                            {
                                    CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;
                            }
                        }
                        else
                        {
                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"unsupported usb tuner mode: %d",xusbtunerstatus.mode);
                        }
                    }
        		else
        		{
        		    rval = NOT_OK;        		
		            TUNER_DBG(ALL_FEATURES,LOG_ERROR,"getCurrentTunerStatus returned error.\n");
        		}
                    
                 }
#endif /* SHIM_USB_TUNER_SUPPORT */
 
		    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Terrestrial fd[%d] FE[%d] Notfiy[%d] in_use[%d]",
                    gTERRFE[frontend_index].fd, frontend_index, gTERRFE[frontend_index].bNotfiyEventToCore,gTERRFE[frontend_index].in_use);
		    /* Check if we have to post any pending event to the core and also make sure that the device is in use by a XConn */

                  if ( OK == rval )  
                  {
		    if (gTERRFE[frontend_index].in_use)
		    {
			TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CurrentTerrLockStatus = %d, lock_status = %d, lock_requested =%d ",
				  CurrentTerrLockStatus,gTERRFE[frontend_index].lock_status,
				  gTERRFE[frontend_index].lock_requested);
            
			getCurrentTimeStamp(&curTimeStamp);
            
			/* Make sure that we are not posting the same event to the CORE again */
			if ((CurrentTerrLockStatus != gTERRFE[frontend_index].lock_status ||
			     gTERRFE[frontend_index].lock_requested) &&
			    (curTimeStamp - gTERRFE[frontend_index].requestTime) >= uiTunerStableLockPeriod)
			{
			    /* Post event to the CORE */
			    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CurrentTerrLockStatus = %d, lock_status = %d, lock_requested =%d ",
				  CurrentTerrLockStatus,gTERRFE[frontend_index].lock_status,
				  gTERRFE[frontend_index].lock_requested);                    

			    PostTerrFrontEndStatusToCore(CurrentTerrLockStatus,frontend_index,&CurrentTunerStatus);
			    if (CurrentTerrLockStatus == DIGITAL_FRONT_END_LOCKED)
			    {
				gTERRFE[frontend_index].lock_requested = false;
			    }
			}
			gTERRFE[frontend_index].bNotfiyEventToCore = FALSE;
		    }
		    else
		    {
			gTERRFE[frontend_index].lock_status = CurrentTerrLockStatus;
			gTERRFE[frontend_index].bNotfiyEventToCore = FALSE;
			TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Updated TerrFeLock Status%d ",CurrentTerrLockStatus);
		    }
		}
		else
		{
		    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"getCurrentTunerStatus returned error.");
		}
	    }
	    else
	    {
		/* This logic is to handle situations when the driver does not post any event after TUNER_TUNE call.
		   In such situations SHIM will wait for 2 secs (configurable) and then send unlocked event to CORE */
		if ( gTERRFE[frontend_index].in_use && gTERRFE[frontend_index].lock_requested)
		{
		    if (getCurrentTimeStamp(&curTimeStamp) ==  NOT_OK)
		    {
			TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"getCurrentTimeStamp returned error.");
                        OSSemPost(gTERRFE[frontend_index].terr_fe_sem);
			continue;
		    }

		    if ((curTimeStamp - gTERRFE[frontend_index].requestTime) >= uiTunerNoLockTimeOut)
		    {
		        if ( !gTERRFE[frontend_index].bIsPluggable )
                      {      
                    if (getCurrentTunerStatus(frontend_index,&CurrentTunerStatus) == OK)
			{
			    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x ",CurrentTunerStatus.u.DVBT.signalStatus);

                            switch(CurrentTunerStatus.mode)
                            {
                                case TUNER_MODE_TER_DVB_T:
                                {
        			    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x ",CurrentTunerStatus.u.DVBT.signalStatus);
        			    if (CurrentTunerStatus.u.DVBT.signalStatus & TUNER_SIGNAL_SYNC)
        			    {
        				CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
                                gTERRFE[frontend_index].u.DVB_T.auto_mod_requested = FALSE;
        			    }
        			    else
        			    {
        				CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;
                                if (autoModTune(frontend_index) == NOT_OK)
                                {
                                    gTERRFE[frontend_index].u.DVB_T.auto_mod_requested = FALSE;
                                }
                                else
                                {
                                    getCurrentTimeStamp(&gTERRFE[frontend_index].requestTime);
                                }
        			    }
                        
        			        /* Post event to the CORE */
                                if (gTERRFE[frontend_index].u.DVB_T.auto_mod_requested != TRUE)
                                {
            			        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-T: CurrentTerrLockStatus = %d, lock_status = %d, lock_requested =%d ",
                        				  CurrentTerrLockStatus,gTERRFE[frontend_index].lock_status,
                        				  gTERRFE[frontend_index].lock_requested);                    
                                
                                    PostTerrFrontEndStatusToCore(CurrentTerrLockStatus,frontend_index,&CurrentTunerStatus);
                                    gTERRFE[frontend_index].lock_requested = false;
                                }                        
                        }
                                    break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2                                    
                                case TUNER_MODE_TER_DVB_T2:
                                {
                                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x ",CurrentTunerStatus.u.DVBT2.signalStatus);
                                    if (CurrentTunerStatus.u.DVBT2.signalStatus & TUNER_SIGNAL_SYNC /* (DIGITAL_TUNE_PLP or DIGITAL_TUNE_ALL) ||(DIGITAL_TUNE_L1) */
                                        || (CurrentTunerStatus.u.DVBT2.signalStatus & TUNER_SIGNAL_DEMOD
                                             && gTERRFE[frontend_index].DVB_T2.tune_type == DIGITAL_TUNE_L1))
                                    {
                                        CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
                                    }
                                    else
                                    {
                                        CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;
                                    }

                                    /* Post event to the CORE */
                                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-T2:CurrentTerrLockStatus = %d, lock_status = %d, lock_requested =%d ",
                                                        CurrentTerrLockStatus,gTERRFE[frontend_index].lock_status,
                                                        gTERRFE[frontend_index].lock_requested);                    

                                    PostTerrFrontEndStatusToCore(CurrentTerrLockStatus,frontend_index,&CurrentTunerStatus);
                                    gTERRFE[frontend_index].lock_requested = false;                    
                                }                                       
                                    break;
#endif
                                    
                                case TUNER_MODE_TER_ATSC:
                        {
        			    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x ",CurrentTunerStatus.u.ATSC.signalStatus);
        			    if (CurrentTunerStatus.u.ATSC.signalStatus & TUNER_SIGNAL_SYNC)
        			    {
        				CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
        			    }
        			    else
        			    {
        				CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;
        			    }

    			      /* Post event to the CORE */
    			        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ATSC-T:CurrentTerrLockStatus = %d, lock_status = %d, lock_requested =%d ",
                				  CurrentTerrLockStatus,gTERRFE[frontend_index].lock_status,
                				  gTERRFE[frontend_index].lock_requested);                    
                        
                            PostTerrFrontEndStatusToCore(CurrentTerrLockStatus,frontend_index,&CurrentTunerStatus);
                            gTERRFE[frontend_index].lock_requested = false;
                        }
                                    break;
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                                case TUNER_MODE_TER_ISDB_T:
                                {
                                	TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x ",CurrentTunerStatus.u.ISDBT.signalStatus);
                                    if ((CurrentTunerStatus.u.ISDBT.signalStatus & TUNER_SIGNAL_SYNC)
                                        && (gTERRFE[frontend_index].ISDB_T.tune_type == ISDBT_TUNE_NORMAL))
                                    {
                                        CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
                                    }
                                    else
                                    {
                                        CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;
                                    }

                                    /* Post event to the CORE */
                                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ISDB-T:CurrentTerrLockStatus = %d, lock_status = %d, lock_requested =%d ",
                                                        CurrentTerrLockStatus,gTERRFE[frontend_index].lock_status,
                                                        gTERRFE[frontend_index].lock_requested);                    

                                    PostTerrFrontEndStatusToCore(CurrentTerrLockStatus,frontend_index,&CurrentTunerStatus);
                                    gTERRFE[frontend_index].lock_requested = false;                    
                                }                                       
                                break;
#endif

                                default:
                        {
    		                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"unsupported tuner mode: %d", CurrentTunerStatus.mode);
                        }
                                    break;
                            } 
			}
                    else
                    {
		            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"getCurrentTunerStatus failed");                        
                    }
                    
                    }
#ifdef SHIM_USB_TUNER_SUPPORT
                  else
                  {
                        if (getCurrentUSBTunerStatus(frontend_index,&xusbtunerstatus) == OK)
    			    {
			    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x ",xusbtunerstatus.u.dvbt.signalStatus);

                        if (xusbtunerstatus.mode == XUSB_TUNER_MODE_TER_DVB_T)
                        {
        			    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"signalStatus = 0x%x ",xusbtunerstatus.u.dvbt.signalStatus);
        			    if (xusbtunerstatus.u.dvbt.signalStatus & TUNER_SIGNAL_SYNC)
        			    {
        				CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
                                gTERRFE[frontend_index].u.DVB_T.auto_mod_requested = FALSE;
        			    }
        			    else
        			    {
        				CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;
                                if (autoModTune(frontend_index) == NOT_OK)
                                {
                                    gTERRFE[frontend_index].u.DVB_T.auto_mod_requested = FALSE;
                                }
                                else
                                {
                                    getCurrentTimeStamp(&gTERRFE[frontend_index].requestTime);
                                }
        			    }
                        
        			        /* Post event to the CORE */
                                if (gTERRFE[frontend_index].u.DVB_T.auto_mod_requested != TRUE)
                                {
            			        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-T: CurrentTerrLockStatus = %d, lock_status = %d, lock_requested =%d ",
                        				  CurrentTerrLockStatus,gTERRFE[frontend_index].lock_status,
                        				  gTERRFE[frontend_index].lock_requested);                    
                                /*siva: The third param is not needed should be removed*/
                                    PostTerrFrontEndStatusToCore(CurrentTerrLockStatus,frontend_index,&CurrentTunerStatus);
                                    gTERRFE[frontend_index].lock_requested = false;
                                }                        
                        }
                        else
                        {
    		                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"unsupported tuner mode: %d", xusbtunerstatus.mode);
                        }
			}                     
                  }
#endif /* SHIM_USB_TUNER_SUPPORT */
		    }
		}
	    }

	    os_err = (UBYTE)OSSemPost(gTERRFE[frontend_index].terr_fe_sem);
	    if(os_err != OS_NO_ERR)
	    {
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSSemPost failure %d",os_err);
	    }
	}
	/* Change the poll time back to -1 */

	TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Resetting the pollTimeout to POLL_FOR_ONE_SECOND");
	pollTimeout = TUNER_POLL_FOR_ONE_SECOND;
    }

    for (frontend_index=(gTotalTerrestrialTuners-1);frontend_index>=0;frontend_index--)
    {
	if ((pollval > 0) && ((pollfds[frontend_index].revents & POLLPRI) != 0))
	{
	    events = 0;
          if ( !gTERRFE[frontend_index].bIsPluggable )
          {
      	    /* Get the events from the driver */
      	    rval = TUNER_IOCTL (gTERRFE[frontend_index].fd, TUNER_GET_EVENTS, &events);
      	    if (rval == 0)
      	    {
                      TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"TFE - TUNER_GET_EVENTS %s%d returned 0x%X (CARRIER %s, DEMOD %s, SYNC %s)",
      			  TUNER_DEVICE_NAME, frontend_index, events,
      			  ((events & TUNER_EVENT_CARRIER_LOCKED) ? "LOCKED" : "NOT LOCKED"),
      			  ((events & TUNER_EVENT_DEMOD_LOCKED) ? "LOCKED" : "NOT LOCKED"),
      			  ((events & TUNER_EVENT_SYNC_LOCKED) ? "LOCKED" : "NOT LOCKED"),
      			  ((events & TUNER_EVENT_SCAN_LOCKED) ? "LOCKED" : "NOT LOCKED")
      		    );

      		OSSemPend(gTERRFE[frontend_index].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
      		if(os_err != OS_NO_ERR)
      		{
      		    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSSemPend failure %d",os_err);
      		}

                      /* Check if it is a SYNC LOCKED event or SYNC UNLOCKED event for all FEs (DVB-T, DVB-T2 and ATSC-T)
                      Check if it is a DEMOD LOCKED event or DEMOD UNLOCKED event for only DVB-T2 - L1 type
                      */
      		if (events & TUNER_EVENT_SYNC_LOCKED )
      		{
      		    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"TUNER_EVENT_SYNC_LOCKED event num_shares %d (%d %d)",
      			      gTERRFE[frontend_index].num_shares,
      			      gTERRFE[frontend_index].lock_requested,
      			      gTERRFE[frontend_index].lock_status);
                  
      		    CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
      		}
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                      else if ((gTERRFE[frontend_index].configuredMode == TUNER_MODE_TER_DVB_T2) 
                          && (gTERRFE[frontend_index].DVB_T2.tune_type == DIGITAL_TUNE_L1)
                          && (events & TUNER_EVENT_DEMOD_LOCKED))
                      {
                          TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"TUNER_EVENT_DEMOD_LOCKED event num_shares %d (%d %d)",
                                              gTERRFE[frontend_index].num_shares,
                                              gTERRFE[frontend_index].lock_requested,
                                              gTERRFE[frontend_index].lock_status);

                          CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
                      }

                      else if ((gTERRFE[frontend_index].configuredMode == TUNER_MODE_TER_DVB_T2) 
                          && (gTERRFE[frontend_index].DVB_T2.tune_type == DIGITAL_TUNE_L1)
                          && (events & TUNER_EVENT_DEMOD_UNLOCKED))
                      {
                          TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"TUNER_EVENT_DEMOD_UNLOCKED event num_shares %d (%d %d)",
                                              gTERRFE[frontend_index].num_shares,
                                              gTERRFE[frontend_index].lock_requested,
                                              gTERRFE[frontend_index].lock_status);

                          CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;                    
                      }
#endif
      		else if (events & TUNER_EVENT_SYNC_UNLOCKED )
      		{
      		    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"TUNER_EVENT_SYNC_UNLOCKED event num_shares %d (%d %d)",
      			      gTERRFE[frontend_index].num_shares,
      			      gTERRFE[frontend_index].lock_requested,
      			      gTERRFE[frontend_index].lock_status);
                  
      		    CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;
      		}

      		/* If the current tuner status is different to the status posted to the CORE, we have to
      		   wait for a stable lock (100ms) before we post the event. This is to handle the cases when there
      		   is a marginal signal and the front end driver is posting repeated lock-unlock events.
      		   After 100 ms (stable lock period), if we do not get any event from the driver we can post that event to the CORE. */
      		if(gTERRFE[frontend_index].in_use)
      		{
      		    if ((CurrentTerrLockStatus != gTERRFE[frontend_index].lock_status) 
                          ||(gTERRFE[frontend_index].lock_requested == TRUE))
      		    {
      			    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Waiting for stable lock on tuner index %d ",frontend_index);

                              if (gTERRFE[frontend_index].configuredMode == TUNER_MODE_TER_DVB_T
                                  && gTERRFE[frontend_index].u.DVB_T.auto_mod_requested == TRUE )
                              {
                                  if (CurrentTerrLockStatus == DIGITAL_FRONT_END_LOCKED)
                                  {
                                      TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Lock obtained for the Auto Tuner parameter");
                                      gTERRFE[frontend_index].bNotfiyEventToCore = TRUE;
                                      getCurrentTimeStamp(&gTERRFE[frontend_index].requestTime);
                                      /* Set the poll time to the stable lock time period. If poll times out, we can post the event */
                                      pollTimeout = uiTunerStableLockPeriod;
                                      gTERRFE[frontend_index].u.DVB_T.auto_mod_requested = FALSE;
                                  }
                                  else
                                  {
                                      TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Trying the next Modulation with the since no lock was obtained");
                                      if (autoModTune(frontend_index) == NOT_OK)
                                      {
                                          gTERRFE[frontend_index].bNotfiyEventToCore = TRUE;
                                          
                                          getCurrentTimeStamp(&gTERRFE[frontend_index].requestTime);

                                          TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"auto_mod_requested[%d] pollTimeout =%d",
                                              gTERRFE[frontend_index].u.DVB_T.auto_mod_requested, uiTunerStableLockPeriod);
                                          
                                          /* Set the poll time to the stable lock time period. If poll times out, we can post the event */
                                          pollTimeout = uiTunerStableLockPeriod;
                                          gTERRFE[frontend_index].u.DVB_T.auto_mod_requested = FALSE;
                                      }
                                      else
                                      {
                                          /* New Auto Mod request has issued
                                             successfully */
                                          getCurrentTimeStamp(&gTERRFE[frontend_index].requestTime);
                                      }
                                  }
                              }
                              else
                              {
                                  gTERRFE[frontend_index].bNotfiyEventToCore = TRUE;
                                  
                                  getCurrentTimeStamp(&gTERRFE[frontend_index].requestTime);
                                  
                                  /* Set the poll time to the stable lock time period. If poll times out, we can post the event */
                                  pollTimeout = uiTunerStableLockPeriod;

                                  switch(gTERRFE[frontend_index].configuredMode)
                                  {
                                      case TUNER_MODE_TER_DVB_T:
                                      {
                                          TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB_T: auto_mod_requested[%d] uiTunerStableLockPeriod =%d lock_requested[%d]",
                                              gTERRFE[frontend_index].u.DVB_T.auto_mod_requested, uiTunerStableLockPeriod, gTERRFE[frontend_index].lock_requested);
                                      }
                                          break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                                      case TUNER_MODE_TER_DVB_T2:
                                      {
                                          TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB_T2: uiTunerStableLockPeriod =%d lock_requested[%d]",
                                              uiTunerStableLockPeriod, gTERRFE[frontend_index].lock_requested);
                                      }
                                          break;
#endif

                                      case TUNER_MODE_TER_ATSC:
                                      {
                                          TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ATSC_T: uiTunerStableLockPeriod =%d lock_requested[%d]",
                                              uiTunerStableLockPeriod, gTERRFE[frontend_index].lock_requested);
                                      }
                                          break;

		
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
                            	case TUNER_MODE_TER_ISDB_T:
                            	{
	                            	TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ISDB_T: uiTunerStableLockPeriod =%d lock_requested[%d]",
	                            	uiTunerStableLockPeriod, gTERRFE[frontend_index].lock_requested);	
                            	}
                            	break;
#endif
                                default:
                                    break;
                            }
                        }
		    }
		}
		else
		{
		    if (events & TUNER_EVENT_SYNC_LOCKED )
		    {
			TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
				  "TUNER_EVENT_SYNC_LOCKED :tuner index %d is not in use ",frontend_index);
            
			gTERRFE[frontend_index].lock_status = DIGITAL_FRONT_END_LOCKED;
		    }
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
                          else if ((gTERRFE[frontend_index].configuredMode == TUNER_MODE_TER_DVB_T2) 
                                      && (gTERRFE[frontend_index].DVB_T2.tune_type == DIGITAL_TUNE_L1)
                                      && (events & TUNER_EVENT_DEMOD_LOCKED))
                          {
                              TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                              "TUNER_EVENT_DEMOD_LOCKED :tuner index %d is not in use ",frontend_index);

                              gTERRFE[frontend_index].lock_status = DIGITAL_FRONT_END_LOCKED;                        
                          }
                          else if ((gTERRFE[frontend_index].configuredMode == TUNER_MODE_TER_DVB_T2) 
                                      && (gTERRFE[frontend_index].DVB_T2.tune_type == DIGITAL_TUNE_L1)
                                      && (events & TUNER_EVENT_DEMOD_UNLOCKED))
                          {
                              TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                              "TUNER_EVENT_DEMOD_UNLOCKED :tuner index %d is not in use ",frontend_index);

                              gTERRFE[frontend_index].lock_status = DIGITAL_FRONT_END_NOT_LOCKED;
                          }
#endif                    
      		    else if (events & TUNER_EVENT_SYNC_UNLOCKED )
      		    {
      			TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
      				  "TUNER_EVENT_SYNC_UNLOCKED :tuner index %d is not in use ",frontend_index);
                  
      			gTERRFE[frontend_index].lock_status = DIGITAL_FRONT_END_NOT_LOCKED;
      		    }
      		}

      		os_err = (UBYTE)OSSemPost(gTERRFE[frontend_index].terr_fe_sem);
      		if(os_err != OS_NO_ERR)
      		{
      		    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
      		}
      	    }
      	    else
      	    {
      		TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"TUNER_GET_EVENTS ioctl failed, rval = %d", rval);
      	    }
         }
#ifdef SHIM_USB_TUNER_SUPPORT
          else
          {
        	    /* Get the events from the driver */
        	    rval = xusb_tuner_get_events (gTERRFE[frontend_index].fd, &events);
        	    if (rval == 0)
        	    {
        		TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CFE - xusb_tuner_get_events %s%d returned 0x%X (CARRIER %s, DEMOD %s, SYNC %s)",
        			  TUNER_DEVICE_NAME, frontend_index, events,
        			  ((events & XUSB_TUNER_EVENT_CARRIER_LOCKED) ? "LOCKED" : "NOT LOCKED"),
        			  ((events & XUSB_TUNER_EVENT_DEMOD_LOCKED) ? "LOCKED" : "NOT LOCKED"),
        			  ((events & XUSB_TUNER_EVENT_SYNC_LOCKED) ? "LOCKED" : "NOT LOCKED"));

        		OSSemPend(gTERRFE[frontend_index].terr_fe_sem, OS_NO_TIMEOUT, &os_err);
        		if(os_err != OS_NO_ERR)
        		{
        		    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"OSSemPend failure %d",os_err);
        		}

        		/* Check if it is a SYNC LOCKED event or SYNC_UNLOCKED event */
        		if (events & XUSB_TUNER_EVENT_SYNC_LOCKED )
        		{
        		    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"XUSB_TUNER_EVENT_SYNC_LOCKED event num_shares %d (%d %d)",
        			      gTERRFE[frontend_index].num_shares,
        			      gTERRFE[frontend_index].lock_requested,
        			      gTERRFE[frontend_index].lock_status);
                    
        		    CurrentTerrLockStatus = DIGITAL_FRONT_END_LOCKED;
        		}
        		else if (events & XUSB_TUNER_EVENT_SYNC_UNLOCKED )
        		{
        		    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"TUNER_EVENT_SYNC_UNLOCKED event num_shares %d (%d %d)",
        			      gTERRFE[frontend_index].num_shares,
        			      gTERRFE[frontend_index].lock_requested,
        			      gTERRFE[frontend_index].lock_status);
                    
        		    CurrentTerrLockStatus = DIGITAL_FRONT_END_NOT_LOCKED;
        		}

        		/* If the current tuner status is different to the status posted to the CORE, we have to
        		   wait for a stable lock (100ms) before we post the event. This is to handle the cases when there
        		   is a marginal signal and the front end driver is posting repeated lock-unlock events.
        		   After 100 ms (stable lock period), if we do not get any event from the driver we can post that event to the CORE. */
        		if(gTERRFE[frontend_index].in_use)
        		{
        		    if ((CurrentTerrLockStatus != gTERRFE[frontend_index].lock_status) 
                            ||(gTERRFE[frontend_index].lock_requested == TRUE))
        		    {
        			    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Waiting for stable lock on tuner index %d ",frontend_index);

                                if (gTERRFE[frontend_index].configuredMode == XUSB_TUNER_MODE_TER_DVB_T
                                    && gTERRFE[frontend_index].u.DVB_T.auto_mod_requested == TRUE )
                                {
                                    if (CurrentTerrLockStatus == DIGITAL_FRONT_END_LOCKED)
                                    {
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Lock obtained for the Auto Tuner parameter");
                                        gTERRFE[frontend_index].bNotfiyEventToCore = TRUE;
                                        getCurrentTimeStamp(&gTERRFE[frontend_index].requestTime);
                                        /* Set the poll time to the stable lock time period. If poll times out, we can post the event */
                                        pollTimeout = uiTunerStableLockPeriod;
                                        gTERRFE[frontend_index].u.DVB_T.auto_mod_requested = FALSE;
                                    }
                                    else
                                    {
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Trying the next Modulation with the since no lock was obtained");
                                        if (autoModTune(frontend_index) == NOT_OK)
                                        {
                                            gTERRFE[frontend_index].bNotfiyEventToCore = TRUE;
                                            
                                            getCurrentTimeStamp(&gTERRFE[frontend_index].requestTime);

                                            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"auto_mod_requested[%d] pollTimeout =%d",
                                                gTERRFE[frontend_index].u.DVB_T.auto_mod_requested, uiTunerStableLockPeriod);
                                            
                                            /* Set the poll time to the stable lock time period. If poll times out, we can post the event */
                                            pollTimeout = uiTunerStableLockPeriod;
                                            gTERRFE[frontend_index].u.DVB_T.auto_mod_requested = FALSE;
                                        }
                                        else
                                        {
                                            /* New Auto Mod request has issued
                                               successfully */
                                            getCurrentTimeStamp(&gTERRFE[frontend_index].requestTime);
                                        }
                                    }
                                }
                                else
                                {
                                    gTERRFE[frontend_index].bNotfiyEventToCore = TRUE;
                                    
                                    getCurrentTimeStamp(&gTERRFE[frontend_index].requestTime);
                                    
                                    /* Set the poll time to the stable lock time period. If poll times out, we can post the event */
                                    pollTimeout = uiTunerStableLockPeriod;

                                    if (gTERRFE[frontend_index].configuredMode == XUSB_TUNER_MODE_TER_DVB_T)
                                    {
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB_T: auto_mod_requested[%d] uiTunerStableLockPeriod =%d lock_requested[%d]",
                                            gTERRFE[frontend_index].u.DVB_T.auto_mod_requested, uiTunerStableLockPeriod, gTERRFE[frontend_index].lock_requested);
                                    }
                                    else
                                    {
                                        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ATSC_T: uiTunerStableLockPeriod =%d lock_requested[%d]",
                                            uiTunerStableLockPeriod, gTERRFE[frontend_index].lock_requested);
                                    }
                                }
        		    }
        		}
        		else
        		{
        		    if (events & XUSB_TUNER_EVENT_SYNC_LOCKED )
        		    {
        			TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
        				  "TUNER_EVENT_SYNC_LOCKED :tuner index %d is not in use ",frontend_index);
                    
        			gTERRFE[frontend_index].lock_status = DIGITAL_FRONT_END_LOCKED;
        		    }
        		    else if (events & XUSB_TUNER_EVENT_SYNC_UNLOCKED )
        		    {
        			TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
        				  "TUNER_EVENT_SYNC_UNLOCKED :tuner index %d is not in use ",frontend_index);
                    
        			gTERRFE[frontend_index].lock_status = DIGITAL_FRONT_END_NOT_LOCKED;
        		    }
        		}

        		os_err = (UBYTE)OSSemPost(gTERRFE[frontend_index].terr_fe_sem);
        		if(os_err != OS_NO_ERR)
        		{
        		    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost returned failure %d",os_err);
        		}
        	    }
        	    else
        	    {
        		TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"TUNER_GET_EVENTS ioctl failed, rval = %d", rval);
        	    }
          }
#endif /* SHIM_USB_TUNER_SUPPORT */          
	}
    }
    *terrPollTimeOut = pollTimeout;
}

#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2    
static int hdi2cdi_DVBT2_PaprMode_conversion(int paprMode, uint32_t *validFlags)
{
    int papr;
    switch(paprMode)
    {
        case PAPR_DISABLED:
            papr = TUNER_DVBT2_PAPR_DISABLED;
            break;  

        case PAPR_ACE:
            papr = TUNER_DVBT2_PAPR_ACE;
            break;  

        case PAPR_TR:
            papr = TUNER_DVBT2_PAPR_TR;
            break;  

        case PAPR_ACE_TR:
            papr = TUNER_DVBT2_PAPR_ACE_TR;
            break;  

        case PAPR_AUTO:
        default:
            papr = INVALID_DVB_T2_TUNE_PARAMETER;
            break; 
    }

    if (papr != INVALID_DVB_T2_TUNE_PARAMETER)
    {
        *validFlags = ((*validFlags) | TUNER_DVBT2_VALID_PAPR);
    }

    return papr;
}


static int hdi2cdi_DVBT2_PilotPattern_conversion(int pilotPattern, uint32_t *validFlags)
{
    int pilot;
    switch(pilotPattern)
    {
        case PILOT_PP1:
            pilot = TUNER_DVBT2_PILOT_PP1;
            break;
        case PILOT_PP2:
            pilot = TUNER_DVBT2_PILOT_PP2;
            break;
        case PILOT_PP3:
            pilot = TUNER_DVBT2_PILOT_PP3;
            break;
        case PILOT_PP4:
            pilot = TUNER_DVBT2_PILOT_PP4;
            break;
        case PILOT_PP5:
            pilot = TUNER_DVBT2_PILOT_PP5;
            break;
        case PILOT_PP6:
            pilot = TUNER_DVBT2_PILOT_PP6;
            break;
        case PILOT_PP7:
            pilot = TUNER_DVBT2_PILOT_PP7;
            break;
        case PILOT_PP8:
            pilot = TUNER_DVBT2_PILOT_PP8;
            break;            
        case PILOT_AUTO:
        default :
            pilot = INVALID_DVB_T2_TUNE_PARAMETER;
            break;
    }

    if (pilot != INVALID_DVB_T2_TUNE_PARAMETER)
    {
        *validFlags = ((*validFlags) | TUNER_DVBT2_VALID_PILOT_PATTERN);
    }
    
    return pilot;
}

static int hdi2cdi_DVBT2_extCarrier_conversion(int extCarrier, uint32_t *validFlags)
{
    int tmpExtCarrier;
    switch(extCarrier)
    {
        case CARRIER_MODE_NORMAL:
            tmpExtCarrier = TUNER_DVBT2_CARRIER_NORMAL;
            break;  

        case CARRIER_MODE_EXTENDED:
            tmpExtCarrier = TUNER_DVBT2_CARRIER_EXT;
            break;  

        case CARRIER_MODE_AUTO:
        default:
            tmpExtCarrier = INVALID_DVB_T2_TUNE_PARAMETER;
            break;
    }

    if (tmpExtCarrier != INVALID_DVB_T2_TUNE_PARAMETER)
    {
        *validFlags = ((*validFlags) | TUNER_DVBT2_VALID_EXT_CARRIER);
    }
    
    return tmpExtCarrier;
}


static int hdi2cdi_DVBT2_rotateConstellation_conversion(int rotateConstellation, uint32_t *validFlags)
{
    int constellation;
    
    switch(rotateConstellation)
    {
        case CONSTELLATION_NORMAL:
            constellation = TUNER_DVBT2_CONSTELLATION_NORMAL;
            break;  

        case CONSTELLATION_ROTATED:
            constellation = TUNER_DVBT2_CONSTELLATION_ROTATED;
            break;  

        case CONSTELLATION_AUTO:
        default:
            constellation = INVALID_DVB_T2_TUNE_PARAMETER;
            break;
    }

    if (constellation != INVALID_DVB_T2_TUNE_PARAMETER)
    {
        *validFlags = ((*validFlags) | TUNER_DVBT2_VALID_CONSTELLATION);
    }
    
    return constellation;
}


static int hdi2cdi_DVBT2_spectrumInversion_conversion(int spectrum, uint32_t *validFlags)
{
    int spectrumInversion;
    switch(spectrum)
    {
        case DTTV_SPECTRUM_NORMAL:
            spectrumInversion = spectrum; /* vedha: CDI equivalent  ??*/
            break;  

        case DTTV_SPECTRUM_INVERT:
            spectrumInversion = spectrum; /* vedha: CDI equivalent  ??*/
            break;  

        case DTTV_SPECTRUM_AUTO:
        default:
            spectrumInversion = INVALID_DVB_T2_TUNE_PARAMETER;
            break;
    }

    if (spectrumInversion != INVALID_DVB_T2_TUNE_PARAMETER)
    {
        *validFlags = ((*validFlags) | TUNER_DVBT2_VALID_SPECTRUM_INVERSION);
    }
    
    return spectrumInversion;
}
    

static int hdi2cdi_DVBT2_PlpType_conversion(int plpType, uint32_t *validFlags)
{
    int type;
    switch(plpType)
    {
        case TUNER_TPS_DVBT2_PLP_TYPE_1_ONLY:
            type = TUNER_DVBT2_PLP_TYPE_1;
            break;
        
        case TUNER_TPS_DVBT2_PLP_TYPE_2_ONLY:
            type = TUNER_DVBT2_PLP_TYPE_2;
            break;
        
        case TUNER_TPS_DVBT2_PLP_TYPE_1_COMMON:
            type = TUNER_DVBT2_PLP_TYPE_1_COMMON;
            break;

        case TUNER_TPS_DVBT2_PLP_TYPE_2_COMMON:
            type = TUNER_DVBT2_PLP_TYPE_2_COMMON;
            break;

        case TUNER_TPS_DVBT2_PLP_TYPE_AUTO:
            type = TUNER_DVBT2_PLP_MODE_A; /* vedha: clarification is needed whether Mode A PLP is Auto or not */
            break;

        default :
            type = INVALID_DVB_T2_TUNE_PARAMETER;
            break;
    }

    if (type != INVALID_DVB_T2_TUNE_PARAMETER)
    {
        *validFlags = ((*validFlags) | TUNER_DVBT2_VALID_PLP_TYPE);
    }
    
    return type;
}

static int hdi2cdi_DVBT2_bandwidth_conversion(int bandwidth)
{
    int band;
    switch(bandwidth)
    {
        case BANDWIDTH_8MHZ:
            band = TUNER_BW_DVBT2_8_MHZ;
            break;
        
        case BANDWIDTH_7MHZ:
            band = TUNER_BW_DVBT2_7_MHZ;
            break;
        
        case BANDWIDTH_6MHZ:
            band = TUNER_BW_DVBT2_6_MHZ;
            break;

        case BANDWIDTH_5MHZ:
            band = TUNER_BW_DVBT2_5_MHZ;
            break;

        case BANDWIDTH_10MHZ:
            band = TUNER_BW_DVBT2_10_MHZ;
            break;

        case BANDWIDTH_1_712MHZ:
            band = TUNER_BW_DVBT2_1_7_MHZ;
            break;

        case BANDWIDTH_AUTO:
            band = TUNER_BW_DVBT2_AUTO;
            break;

        default :
            band = INVALID_DVB_T2_TUNE_PARAMETER;
            break;
    }
    
    return band;
}

static int hdi2cdi_DVBT2_guard_conversion(int guardinterval, uint32_t *validFlags)
{
    int guard;
    switch(guardinterval)
    {
        case PACKET_1_32:
        guard = TUNER_GUARD_INTERVAL_1_32;
        break;
        case PACKET_1_16:
        guard = TUNER_GUARD_INTERVAL_1_16;
        break;
        case PACKET_1_8:
        guard = TUNER_GUARD_INTERVAL_1_8;
        break;
        case PACKET_1_4:
        guard = TUNER_GUARD_INTERVAL_1_4;
        break;
        case PACKET_AUTO:
        guard = TUNER_GUARD_INTERVAL_AUTO;
        break;

        case PACKET_1_128:
        guard = TUNER_GUARD_INTERVAL_1_128;
        break;
        case PACKET_19_128:
        guard = TUNER_GUARD_INTERVAL_19_128;
        break;
        case PACKET_19_256:
        guard = TUNER_GUARD_INTERVAL_19_256;
        break;
        default :
        guard = INVALID_DVB_T2_TUNE_PARAMETER;
        break;
    }

    if (guard != INVALID_DVB_T2_TUNE_PARAMETER)
    {
        *validFlags = ((*validFlags) | TUNER_DVBT2_VALID_GUARD);
    }
    
    return guard;
}

static int hdi2cdi_DVBT2_transmode_conversion(int transmode, uint32_t *validFlags)
{
    int mode;
    switch(transmode)
    {
        case TWO_K_OFDM:
            mode = TUNER_TRANSMISSION_MODE_2K;
            break;
        case EIGHT_K_OFDM:
            mode = TUNER_TRANSMISSION_MODE_8K;
            break;
        case AUTO_OFDM:
            mode = TUNER_TRANSMISSION_MODE_AUTO;
            break;

        case FOUR_K_OFDM:
            mode = TUNER_TRANSMISSION_MODE_4K;
            break;
        case ONE_K_OFDM:
            mode = TUNER_TRANSMISSION_MODE_1K;
            break;
        case SIXTEEN_K_OFDM:
            mode = TUNER_TRANSMISSION_MODE_16K;
            break;
        case THIRTY_TWO_K_OFDM:
            mode = TUNER_TRANSMISSION_MODE_32K;
            break; 

        default :
            mode = INVALID_DVB_T2_TUNE_PARAMETER;
            break;
    }

    if (mode != INVALID_DVB_T2_TUNE_PARAMETER)
    {
        *validFlags = ((*validFlags) | TUNER_DVBT2_VALID_TMODE);
    }
    
    return mode;
}
#endif

#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
static int hdi2cdi_ISDBT_bandwidth_conversion(int bandwidth)
{
    int band;
    switch(bandwidth)
    {
	    case BANDWIDTH_8MHZ:
		band = TUNER_BW_ISDBT_8_MHZ;
		break;
	    case BANDWIDTH_7MHZ:
		band = TUNER_BW_ISDBT_7_MHZ;
		break;
	    case BANDWIDTH_6MHZ:
		band = TUNER_BW_ISDBT_6_MHZ;
		break;
	    default :
		band = 0;
		break;
    }
    return band;
}
static int hdi2cdi_ISDBT_carriermode_conversion (int carrier_mode)
{
	int carrier;
	switch(carrier_mode)
	{
		case ISDBT_MODE_1:
			carrier = TUNER_ISDBT_TMODE_1;
		break;
		case ISDBT_MODE_2:
			carrier = TUNER_ISDBT_TMODE_2;
		break;
		case ISDBT_MODE_3:
			carrier = TUNER_ISDBT_TMODE_3;
		break;
		default:
			carrier = TUNER_ISDBT_TMODE_AUTO;
		break;
	}
	return carrier;
}
#endif

static int hdi2cdi_bandwidth_conversion(int bandwidth)
{
    int band;
    switch(bandwidth)
    {
    case BANDWIDTH_8MHZ:
	band = TUNER_BANDWIDTH_8_MHZ;
	break;
    case BANDWIDTH_7MHZ:
	band = TUNER_BANDWIDTH_7_MHZ;
	break;
    case BANDWIDTH_6MHZ:
	band = TUNER_BANDWIDTH_6_MHZ;
	break;
    default :
	band = 0;
	break;
    }
    return band;
}

static int hdi2cdi_guard_conversion(int guardinterval)
{
    int guard;
    switch(guardinterval)
    {
    case PACKET_1_32:
	guard = TUNER_GUARD_INTERVAL_1_32;
	break;
    case PACKET_1_16:
	guard = TUNER_GUARD_INTERVAL_1_16;
	break;
    case PACKET_1_8:
	guard = TUNER_GUARD_INTERVAL_1_8;
	break;
    case PACKET_1_4:
	guard = TUNER_GUARD_INTERVAL_1_4;
	break;
    case PACKET_AUTO:
	guard = TUNER_GUARD_INTERVAL_AUTO;
	break;
    default :
	guard = 0;
	break;
    }
    return guard;
}

static int hdi2cdi_transmode_conversion(int transmode)
{
    int mode;
    switch(transmode)
    {
    case TWO_K_OFDM:
	mode = TUNER_TRANSMISSION_MODE_2K;
	break;
    case EIGHT_K_OFDM:
	mode = TUNER_TRANSMISSION_MODE_8K;
	break;
    case AUTO_OFDM:
	mode = TUNER_TRANSMISSION_MODE_AUTO;
	break;
    default :
	mode = 0;
	break;
    }
    return mode;
}

#ifdef SHIM_USB_TUNER_SUPPORT
static int hdi2cdi_usbtuner_transmode_conversion(int transmode)
{
    int mode;
    switch(transmode)
    {
    case TWO_K_OFDM:
	mode = XUSB_TUNER_TRANSMISSION_MODE_2K;
	break;
    case EIGHT_K_OFDM:
	mode = XUSB_TUNER_TRANSMISSION_MODE_8K;
	break;
    case AUTO_OFDM:
	mode = XUSB_TUNER_TRANSMISSION_MODE_AUTO;
	break;
    default :
	mode = 0;
	break;
    }
    return mode;
}
#endif /* SHIM_USB_TUNER_SUPPORT */


static int hdi2cdi_coderate_conversion(int coderate)
{
    int rate;
    switch(coderate)
    {
    case CODE_RATE_1_2:
	rate = TUNER_FEC_1_2;
	break;
    case CODE_RATE_2_3:
	rate = TUNER_FEC_2_3;
	break;
    case CODE_RATE_3_4:
	rate = TUNER_FEC_3_4;
	break;
    case CODE_RATE_5_6:
	rate = TUNER_FEC_5_6;
	break;
    case CODE_RATE_7_8:
	rate = TUNER_FEC_7_8;
	break;
    case CODE_RATE_AUTO:
	rate = TUNER_FEC_AUTO;
	break;
    default :
	rate = 0;
	break;
    }
    return rate;
}

#ifdef SHIM_USB_TUNER_SUPPORT
static int hdi2cdi_usbtuner_coderate_conversion(int coderate)
{
    int rate;
    switch(coderate)
    {
    case CODE_RATE_1_2:
	rate = XUSB_TUNER_FEC_1_2;
	break;
    case CODE_RATE_2_3:
	rate = XUSB_TUNER_FEC_2_3;
	break;
    case CODE_RATE_3_4:
	rate = XUSB_TUNER_FEC_3_4;
	break;
    case CODE_RATE_5_6:
	rate = XUSB_TUNER_FEC_5_6;
	break;
    case CODE_RATE_7_8:
	rate = XUSB_TUNER_FEC_7_8;
	break;
    case CODE_RATE_AUTO:
	rate = XUSB_TUNER_FEC_AUTO;
	break;
    default :
	rate = 0;
	break;
    }
    return rate;
}
#endif /* SHIM_USB_TUNER_SUPPORT */

static int hdi2cdi_hierarchy_conversion(int hierarchy)
{
    int hi = TUNER_HIERARCHY_NONE;

    switch(hierarchy)
    {
        case NON_HIERARCHICAL:
        	hi = TUNER_HIERARCHY_NONE;
        	break;
        case HIERARCHY_ALPHA_ONE:
        	hi = TUNER_HIERARCHY_1;
        	break;
        case HIERARCHY_ALPHA_TWO:
        	hi = TUNER_HIERARCHY_2;
        	break;
        case HIERARCHY_ALPHA_FOUR:
        	hi = TUNER_HIERARCHY_4;
        	break;
        case HIERARCHY_AUTO:
        	hi = TUNER_HIERARCHY_AUTO;
        	break;            
    }

    return hi;
}


#ifdef SHIM_USB_TUNER_SUPPORT
static int hdi2cdi_usbtuner_hierarchy_conversion(int hierarchy)
{
    int hi = TUNER_HIERARCHY_NONE;

    switch(hierarchy)
    {
        case NON_HIERARCHICAL:
        	hi = XUSB_TUNER_HIERARCHY_NONE;
        	break;
        case HIERARCHY_ALPHA_ONE:
        	hi = XUSB_TUNER_HIERARCHY_1;
        	break;
        case HIERARCHY_ALPHA_TWO:
        	hi = XUSB_TUNER_HIERARCHY_2;
        	break;
        case HIERARCHY_ALPHA_FOUR:
        	hi = XUSB_TUNER_HIERARCHY_4;
        	break;
        case HIERARCHY_AUTO:
        	hi = XUSB_TUNER_HIERARCHY_AUTO;
        	break;            
    }

    return hi;
}
#endif /* SHIM_USB_TUNER_SUPPORT */

static int hdi2cdi_mod_conversion(int modulation)
{
	int qam = 0;
	switch(modulation)
	{
		case MOD_4QAM:
			qam=TUNER_MODULATION_4_QAM;
			break;
		case MOD_16QAM:
			qam=TUNER_MODULATION_16_QAM;
			break;
		case MOD_64QAM:
			qam = TUNER_MODULATION_64_QAM;
			break;
		default :
			TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Modulation Type %d", modulation);
			qam = 0;
			break;
	}
	return (qam);
}

#ifdef SHIM_USB_TUNER_SUPPORT
static int hdi2cdi_usbtuner_mod_conversion(int modulation)
{
	int qam = 0;
	switch(modulation)
	{
		case MOD_16QAM:
			qam=XUSB_TUNER_MODULATION_16_QAM;
			break;
		case MOD_64QAM:
			qam = XUSB_TUNER_MODULATION_64_QAM;
			break;
		default :
			TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Modulation Type %d", modulation);
			qam = 0;
			break;
	}
	return (qam);
}
#endif /* SHIM_USB_TUNER_SUPPORT */


static int cdi2hdi_coderate_conversion(uint32_t coderate)
{
    int rate;
    switch(coderate)
    {
        case TUNER_FEC_1_2:
            rate = CODE_RATE_1_2;
            break;
        case TUNER_FEC_2_3:
            rate = CODE_RATE_2_3;
            break;
        case TUNER_FEC_3_4:
            rate = CODE_RATE_3_4;
            break;
        case TUNER_FEC_5_6:
            rate = CODE_RATE_5_6;
            break;
        case TUNER_FEC_7_8:
            rate = CODE_RATE_7_8;
            break;
        case TUNER_FEC_AUTO:
            rate = CODE_RATE_AUTO;
            break;
        default :
            rate = 0;
            break;
    }
    return rate;
}

#ifdef SHIM_USB_TUNER_SUPPORT
static int cdi2hdi_usbtuner_coderate_conversion(uint32_t coderate)
{
    int rate;
    switch(coderate)
    {
        case XUSB_TUNER_FEC_1_2:
            rate = CODE_RATE_1_2;
            break;
        case XUSB_TUNER_FEC_2_3:
            rate = CODE_RATE_2_3;
            break;
        case XUSB_TUNER_FEC_3_4:
            rate = CODE_RATE_3_4;
            break;
        case XUSB_TUNER_FEC_5_6:
            rate = CODE_RATE_5_6;
            break;
        case XUSB_TUNER_FEC_7_8:
            rate = CODE_RATE_7_8;
            break;
        case XUSB_TUNER_FEC_AUTO:
            rate = CODE_RATE_AUTO;
            break;
        default :
            rate = 0;
            break;
    }
    return rate;
}

static int hdi2cdi_usbtuner_bandwidth_conversion(int bandwidth)
{
    int band;
    switch(bandwidth)
    {
    case BANDWIDTH_8MHZ:
	band = XUSB_TUNER_BANDWIDTH_8_MHZ;
	break;
    case BANDWIDTH_7MHZ:
	band = XUSB_TUNER_BANDWIDTH_7_MHZ;
	break;
    case BANDWIDTH_6MHZ:
	band = XUSB_TUNER_BANDWIDTH_6_MHZ;
	break;
    default :
	band = 0;
	break;
    }
    return band;
}

static int hdi2cdi_usbtuner_guard_conversion(int guardinterval)
{
    int guard;
    switch(guardinterval)
    {
    case PACKET_1_32:
	guard = XUSB_TUNER_GUARD_INTERVAL_1_32;
	break;
    case PACKET_1_16:
	guard = XUSB_TUNER_GUARD_INTERVAL_1_16;
	break;
    case PACKET_1_8:
	guard = XUSB_TUNER_GUARD_INTERVAL_1_8;
	break;
    case PACKET_1_4:
	guard = XUSB_TUNER_GUARD_INTERVAL_1_4;
	break;
    case PACKET_AUTO:
	guard = XUSB_TUNER_GUARD_INTERVAL_AUTO;
	break;
    default :
	guard = 0;
	break;
    }
    return guard;
}
#endif /* SHIM_USB_TUNER_SUPPORT */

static HDI_STATUS getCurrentTunerStatus(DEVICE_NO device_no, TunerStatus *pTunerStatus)
{
 	int rval = 0;
	HDI_STATUS status = OK;

    switch(gTERRFE[device_no].configuredMode)
    {
	case TUNER_MODE_TER_DVB_T:
	        pTunerStatus->mode = TUNER_MODE_TER_DVB_T;
		break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
	case TUNER_MODE_TER_DVB_T2:
		pTunerStatus->mode = TUNER_MODE_TER_DVB_T2;
		break;
#endif
	case TUNER_MODE_TER_ATSC:
	        pTunerStatus->mode = TUNER_MODE_TER_ATSC;
		break;
		
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT		
	case TUNER_MODE_TER_ISDB_T:
	        pTunerStatus->mode = TUNER_MODE_TER_ISDB_T;
		break;
#endif
	
	default:
		TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Unsupported Tuner mode");
		return NOT_OK;
    }

	if(isgenie)
	{
		
		rval = TUNER_IOCTL(gTERRFE[device_no].fd,TUNER_GET_STATUS,pTunerStatus);
		if (rval == -1)
		{
			TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner Get Status Failed (device no %d). errno = %d",device_no,errno);
		    status = NOT_OK;
		}
		else
		{
			switch(pTunerStatus->mode)
			{
				case TUNER_MODE_TER_DVB_T:
				{
					pTunerStatus->u.DVBT.frequency=0x0;
					pTunerStatus->u.DVBT.symbolRate=0x0;
					pTunerStatus->u.DVBT.signalStatus=0x0;
					
					TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
								"DVB-T Status frequency= %x,  symbol_rate = %x. signalStatus = 0x%x", 
								pTunerStatus->u.DVBT.frequency,(pTunerStatus->u.DVBT.symbolRate/1000),pTunerStatus->u.DVBT.signalStatus);
				}
					break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
				case TUNER_MODE_TER_DVB_T2:
				{
					pTunerStatus->u.DVBT2.frequency=0x0;
					pTunerStatus->u.DVBT2.symbolRate=0x0;
					pTunerStatus->u.DVBT2.signalStatus=0x0;
					
					TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
								"DVB-T2 Status frequency= %x,  signalStatus = 0x%x", 
								pTunerStatus->u.DVBT2.frequency,pTunerStatus->u.DVBT2.signalStatus);
				}
					break;
#endif				
		
				case TUNER_MODE_TER_ATSC:
				{
					pTunerStatus->u.ATSC.frequency=0x0;
					pTunerStatus->u.ATSC.signalStatus=0x0;
						
					TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
									"ATSC-T Status frequency= %x, signalStatus = 0x%x", 
									pTunerStatus->u.ATSC.frequency,pTunerStatus->u.ATSC.signalStatus);	 
				}
					break;
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
				case TUNER_MODE_TER_ISDB_T:
				{
					pTunerStatus->u.ISDBT.frequency=0x0;
					pTunerStatus->u.ISDBT.signalStatus=0x0;
						
					TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
					"ISDB-T Status frequency= %x, signalStatus = 0x%x", 
					pTunerStatus->u.ISDBT.frequency,pTunerStatus->u.ISDBT.signalStatus);			
				}
					break;
#endif

				default:
					TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid tuner mode");
					break;
				}
			}	
		}

	else
	{
		rval = TUNER_IOCTL(gTERRFE[device_no].fd,TUNER_GET_STATUS,pTunerStatus);
		if (rval == -1)
		{
	        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner Get Status Failed (device no %d). errno = %d",device_no,errno);
			status = NOT_OK;
		}
		else
		{
        	switch(pTunerStatus->mode)
        	{
            	case TUNER_MODE_TER_DVB_T:
            	{
                	TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                           "DVB-T Status frequency= %x,  symbol_rate = %x. signalStatus = 0x%x", 
                           pTunerStatus->u.DVBT.frequency,(pTunerStatus->u.DVBT.symbolRate/1000),pTunerStatus->u.DVBT.signalStatus);
            	}
                	break;
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
	            case TUNER_MODE_TER_DVB_T2:
    	        {
        	        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
            	               "DVB-T2 Status frequency= %x,  signalStatus = 0x%x", 
                	            pTunerStatus->u.DVBT2.frequency,pTunerStatus->u.DVBT2.signalStatus);
            	}
                	break;
#endif				

	            case TUNER_MODE_TER_ATSC:
    	        {
        	        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
            	                    "ATSC-T Status frequency= %x, signalStatus = 0x%x", 
                	                pTunerStatus->u.ATSC.frequency,pTunerStatus->u.ATSC.signalStatus);   
            	}
             	   break;
#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
	            case TUNER_MODE_TER_ISDB_T:
    	        {
        		    TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
        		    "ISDB-T Status frequency= %x, signalStatus = 0x%x", 
        	    	pTunerStatus->u.ISDBT.frequency,pTunerStatus->u.ISDBT.signalStatus);            
            	}
                	break;
#endif

            	default:
                	TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid tuner mode");
	                break;
        	}
   		}

	}

	TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :%d",status);
	return status;
}

#ifdef SHIM_USB_TUNER_SUPPORT
static HDI_STATUS getCurrentUSBTunerStatus(DEVICE_NO device_no, XUSBTunerStatus *pTunerStatus)
{
 	int rval = 0;
	HDI_STATUS status = OK;

    if(gTERRFE[device_no].modes & XUSB_TUNER_MODE_TER_DVB_T)
    {
        pTunerStatus->mode = XUSB_TUNER_MODE_TER_DVB_T;
    }
    else  
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Unsupported Tuner mode");
        return NOT_OK;
    }
    

    rval = xusb_tuner_get_status(gTERRFE[device_no].fd,pTunerStatus);
    if (rval == -1)
    {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Tuner Get Status Failed (device no %d). errno = %d",device_no,errno);
    	 status = NOT_OK;
    }
    else
   {
        if ( pTunerStatus->mode == XUSB_TUNER_MODE_TER_DVB_T)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
                "DVB-T Status frequency= %x,  symbol_rate = %x. signalStatus = 0x%x", 
                  pTunerStatus->u.dvbt.frequency,(pTunerStatus->u.dvbt.symbolRate/1000),pTunerStatus->u.dvbt.signalStatus);
        }
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"usb tuner modes is not supported %u",pTunerStatus->mode);            
        }
    }  
    
	TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status  :%d",status);
	return status;
}
#endif /* SHIM_USB_TUNER_SUPPORT */

HDI_STATUS autoModTune(int frontend_index)
{
    TunerTune tuneParam = {0};
#ifdef SHIM_USB_TUNER_SUPPORT
    XUSBTunerTune   xusbtunertune = {0};
#endif /* SHIM_USB_TUNER_SUPPORT */
    SHIM_TERRESTRIAL_FE_STATUS *pTerrDev = NULL;
    int rval;

    if ( !gTERRFE[frontend_index].bIsPluggable )
    {
    if (gTERRFE[frontend_index].configuredMode == TUNER_MODE_TER_DVB_T)
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"AutoModTune called with the index %d and now trying Mod %d %d",
    	      frontend_index,
    	      gTERRFE[frontend_index].u.DVB_T.currentQAMMod,
    	      gTERRFE[frontend_index].u.DVB_T.currentPSKMod);

        /* check for the new request with Auto modulation*/
        if ((gTERRFE[frontend_index].u.DVB_T.auto_mod_requested != TRUE)
            || ((sizeof(tunerQAMModIter)/sizeof(int) <= gTERRFE[frontend_index].u.DVB_T.currentQAMMod)
                 && (sizeof(tunerPSKModIter)/sizeof(int) <= gTERRFE[frontend_index].u.DVB_T.currentPSKMod)))
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"All modulator in the list is exhausted hence returning NOT_OK");
            return NOT_OK;
        }

        pTerrDev = &gTERRFE[frontend_index];
        if (pTerrDev->u.DVB_T.qam_mode == MOD_AUTO_QAM)
        {
            tuneParam.mode = TUNER_MODE_TER_DVB_T;
            if (sizeof(tunerQAMModIter)/sizeof(int) >
                gTERRFE[frontend_index].u.DVB_T.currentQAMMod)
            {
                tuneParam.u.DVBT.modulation.qam = tunerQAMModIter[pTerrDev->u.DVB_T.currentQAMMod++];
                tuneParam.u.DVBT.modulation.psk = 0;
            }
            else
            {
                tuneParam.u.DVBT.modulation.qam = 0;
                tuneParam.u.DVBT.modulation.psk = tunerPSKModIter[pTerrDev->u.DVB_T.currentPSKMod++];
            }
            
            tuneParam.u.DVBT.modulation.analogue = 0;
            tuneParam.u.DVBT.modulation.vsb = 0;
            /* Unit conversion from Hz in units of 10(HDI) to CDI (KHz)*/
            tuneParam.u.DVBT.frequency = (uint32_t)pTerrDev->frequency/100;
            tuneParam.u.DVBT.codeRateLP = TUNER_FEC_AUTO;
            tuneParam.u.DVBT.codeRateHP = TUNER_FEC_AUTO;
            tuneParam.u.DVBT.bandwidth = TUNER_BANDWIDTH_AUTO;
            tuneParam.u.DVBT.hierarchy =TUNER_HIERARCHY_AUTO;
            tuneParam.u.DVBT.guardInterval = hdi2cdi_guard_conversion(pTerrDev->u.DVB_T.guard);
            tuneParam.u.DVBT.transmissionMode = hdi2cdi_transmode_conversion(pTerrDev->u.DVB_T.carrier_mode);
            tuneParam.u.DVBT.inversion = TUNER_INVERSION_AUTO;//needs clarification

            rval = TUNER_IOCTL(gTERRFE[frontend_index].fd, TUNER_TUNE,&tuneParam);
            if ( rval == -1)
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"DVB-T Failed to set tune parameters ");
                return NOT_OK;
            }
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-T  Successfully issued TUNER_TUNE request");
        }
    }
    else
    {
        TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Auto mode is not supported other than DVB-T");        
    }
     }
#ifdef SHIM_USB_TUNER_SUPPORT
   else
   {
        if (gTERRFE[frontend_index].configuredMode == XUSB_TUNER_MODE_TER_DVB_T)
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"AutoModTune called with the index %d and now trying Mod %d %d",
        	      frontend_index,
        	      gTERRFE[frontend_index].u.DVB_T.currentQAMMod,
        	      gTERRFE[frontend_index].u.DVB_T.currentPSKMod);

            /* check for the new request with Auto modulation*/
            if ((gTERRFE[frontend_index].u.DVB_T.auto_mod_requested != TRUE)
                || ((sizeof(tunerQAMModIter)/sizeof(int) <= gTERRFE[frontend_index].u.DVB_T.currentQAMMod)
                     && (sizeof(tunerPSKModIter)/sizeof(int) <= gTERRFE[frontend_index].u.DVB_T.currentPSKMod)))
            {
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"All modulator in the list is exhausted hence returning NOT_OK");
                return NOT_OK;
            }

            pTerrDev = &gTERRFE[frontend_index];
            if (pTerrDev->u.DVB_T.qam_mode == MOD_AUTO_QAM)
            {
                xusbtunertune.mode = XUSB_TUNER_MODE_TER_DVB_T;
                if (sizeof(usbtunerQAMModIter)/sizeof(int) >
                    gTERRFE[frontend_index].u.DVB_T.currentQAMMod)
                {
                    xusbtunertune.u.dvbt.modulation.qam = usbtunerQAMModIter[pTerrDev->u.DVB_T.currentQAMMod++];
                    xusbtunertune.u.dvbt.modulation.psk = 0;
                }
                else
                {
                    xusbtunertune.u.dvbt.modulation.qam = 0;
                    xusbtunertune.u.dvbt.modulation.psk = usbtunerPSKModIter[pTerrDev->u.DVB_T.currentPSKMod++];
                }

                /* Unit conversion from Hz in units of 10(HDI) to CDI (KHz)*/
                xusbtunertune.u.dvbt.frequency = (uint32_t)pTerrDev->frequency/100;
                xusbtunertune.u.dvbt.codeRate = XUSB_TUNER_FEC_AUTO;
                /*TODO: Should check what is appropriate value for the below bandwidth setting*/
                xusbtunertune.u.dvbt.bandwidth = hdi2cdi_usbtuner_bandwidth_conversion(pTerrDev->u.DVB_T.bandwidth);
                xusbtunertune.u.dvbt.hierarchy =XUSB_TUNER_HIERARCHY_AUTO;
                xusbtunertune.u.dvbt.guardInterval = hdi2cdi_usbtuner_guard_conversion(pTerrDev->u.DVB_T.guard);
                xusbtunertune.u.dvbt.transmissionMode = hdi2cdi_usbtuner_transmode_conversion(pTerrDev->u.DVB_T.carrier_mode);

				TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Terr Tuning Paraeters To CDI Frequency = %d\n Mode=%d QAM =%d \n"
												"CodeRateLP=%d, CodeRateHP=%d, bandwidth=%d"
												"hierarchy=%d, guardInterval=%d, transmissionmode=%d",
												xusbtunertune.u.dvbt.frequency, xusbtunertune.mode,xusbtunertune.u.dvbt.modulation.qam,
												xusbtunertune.u.dvbt.codeRate, xusbtunertune.u.dvbt.codeRate,
												xusbtunertune.u.dvbt.bandwidth, xusbtunertune.u.dvbt.hierarchy,
												xusbtunertune.u.dvbt.guardInterval, xusbtunertune.u.dvbt.transmissionMode ); 


                rval = xusb_tuner_tune(gTERRFE[frontend_index].fd, &xusbtunertune);
                if ( rval == -1)
                {
                    TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"DVB-T Failed to set tune parameters ");
                    return NOT_OK;
                }
                TUNER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DVB-T  Successfully issued TUNER_TUNE request");
            }
        }
        else
        {
            TUNER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Auto mode is not supported other than DVB-T");        
        }   
   }
#endif /* SHIM_USB_TUNER_SUPPORT */    

    return OK;
}
#endif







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
 *  File Name           :  h2c_fe.h
 *  Author              :  Nigel Parsons
 *  Originated          :  5/1/5
 *
 *  Description         :  Public functions exported by hdi frontend drivers
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:13:52  $
 *
 ******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00875069-Enhance the FEATURE_CONFIG_SIGNAL_SYMMETRY support in SHIM2.0 v1.86
CQ=>ULive00797577- CLONE of 770887: Dual mode (cable and ATSC Terrestrial) tuner Implementation v1.90
CQ=>ULive01121654 - Implementation of DVB-T2 feature in SHIM v2.83
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
CQ=>ULive01272178 - Implementation of ISDB-T feature in SHIM vCI_250
*/

#ifndef SHIM_TER_FE_INCLUDED
#define SHIM_TER_FE_INCLUDED

#ifdef SHIM_USB_TUNER_SUPPORT
#include "nds/xusbtuner.h"
#endif /* SHIM_USB_TUNER_SUPPORT */

typedef struct _shim_terr_fe_status {
    OS_EVENT              *terr_fe_sem;
    int                         fd;
    BOOLEAN                in_use;
    XCONNECTION         xconnection[MAX_TUNER_XCONNECTIONS];
    XCONNECTION         dummy_xconnection[MAX_TUNER_XCONNECTIONS];     
    int                            vdemux_no[MAX_TUNER_XCONNECTIONS];
    /* no of xconnections currently sharing tuner */
    int                         num_shares;
    DIGITAL_LOCK_STATUS     lock_status; /* Need to change to corresponding lock status type */
    unsigned long        requestTime;

    uint32_t    tunerVersion; /* to identify Tuner version V0 or V1 */
    TunerCaps    tuner_caps; /* TunerCapsV0 */
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
    TunerCapsDVBT2  capsDVBT2; /* capabilities for DVB-T2 */
#endif

#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
    TunerCapsISDBT  capsISDBT; /* capabilities of ISDB-T tuner */
#endif

	#ifdef SHIM_USB_TUNER_SUPPORT
    /*Note: Can be changed to specific tuner caps when handling different types of USB tuners*/ 
    XUSBTunerCapsV0 usbtuner_caps;
#endif /* SHIM_USB_TUNER_SUPPORT */
#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
    TunerCnrCaps tunerCnrCaps; /* CNR capabilities */
#ifdef SHIM_USB_TUNER_SUPPORT
    XUSBTunerCnrCaps usbtunerCnrCaps; /* CNR capabilities */
#endif /* SHIM_USB_TUNER_SUPPORT */
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */  

    BOOLEAN   bNotfiyEventToCore;
    BOOLEAN   lock_requested;
    uint32_t	modes;
    uint32_t	configuredMode; /* configuredMode is used to identify whether the current tuner is DVB-T or ATSC-T */ 
    ULONG       frequency;
    char           devicename[NDS_MAX_DEV_LENGTH];   /*Added for identifying the device using device name used mainly for usb tuners*/    
    BOOLEAN   IsInserted; /*Will be always inserted for Hard wired tuner and can be not inserted also for USB tuner*/
    BOOLEAN bIsPluggable; /*To identify whether pnp device*/
#ifdef SHIM_CONFIG_TERRESTRIAL_DVBT2
    struct {
        DIGITAL_TUNE_TYPE    tune_type; /* L1/PLP/ FULL: Identify which stages of the tuner carrier and demod lock are to be performed */
        DTTV_CARRIER_MODE    carrier_mode; /* carrier_mode selection: 2k, 8k,auto,4k,1k,16k,32k */ 
        DTTV_BANDWIDTH       bandwidth; /* bandwidth selection(MHz): 8,7,6,5,10,1.712,auto */ 
        DTTV_GUARD_INTERVAL  guard; /* guard interval selection(MHz): Auto,(1/4),(1/8),(1/16),(1/32),(1/128),(19/128),(19/256) */ 
        DTTV_IN_OUT_MODE     io_mode; /* io mode selection: SISO,MISO,auto */ 
        DTTV_PAPR_MODE       papr_mode; /* Peak Average Power Reduction (PAPR): disabled,ACE only,TR only, ACE & TR, auto */  
        DTTV_PILOT_PATTERN   pilot; /*pilot pattern: 1 to 8 and auto */
        DTTV_EXT_CARRIER     ext_carrier; /*extended carrier: normal, extended and auto */
        DTTV_CONST_ROTATION  const_rotation; /*constellation rotation : normal, rotated and auto */
        DTTV_SPECTRUM_MODE   spectrum; /*spectrum rotation : normal, invert and auto */
        DTTV_PLP_TYPE        plp_type; /* PLP type: data type1 PLP, data type2 PLP, data type1 PLP and Common PLP, data type2 PLP and common PLP, auto */
        USHORT               plp_id; /* PLP identifier (range: 0~255) - 0x8000 is PLP_ID_UNKNOWN when PLP id is not available */
    } DVB_T2;  /* structure contains DVB-T2 Elements */
#endif

#ifdef SHIM_CONFIG_TERRESTRIAL_ISDBT
	struct
	{
    	ISDBT_TUNE_TYPE     	tune_type;  /* currently it supports only ISDBT_TUNE_NORMAL */
    	DTTV_CARRIER_MODE    	carrier_mode; /* carrier_mode selection: ISDBT_MODE_1, ISDBT_MODE_2, ISDBT_MODE_3 */
    	DTTV_BANDWIDTH      	bandwidth; /*  bandwidth selection(MHz): 8,7,6,auto, for ISDBT its only 6MHz */
    	DTTV_GUARD_INTERVAL  	guard; /* guard interval selection(MHz): Auto,(1/4),(1/8),(1/16),(1/32) are applicable for ISDB-T */
    	DTTV_SPECTRUM_MODE   	spectrum; /* spectrum rotation : normal, invert and auto */
    	UBYTE                	tuning_data_size; /* Indicates size of valid data in the field tuning_data. This value should not be larger than ISDB_TUNING_DATA_SIZE */
    	UBYTE                	tuning_data[ISDB_TUNING_DATA_SIZE]; /* Tuner specific data to aid in signal lock */
	}ISDB_T;	/* structure contains ISDBT Elements */
#endif
        
    union {
        struct {
            BOOLEAN   auto_mod_requested; /* if the user requested MOD_AUTO_QAM, 
                                                then this variable will be initialized to TRUE,
                                                this will be used to request the tuner by auto mode*/
            int            currentQAMMod;
            int            currentPSKMod;

            DTTV_CARRIER_MODE carrier_mode; /* OFDM selection: Auto/1k/2k/4k/8k/16k/32k */
            DTTV_BANDWIDTH bandwidth; /* Bandwidth selection: Auto/5MHz/6MHz/7MHz/8MHz/10MHz/1.712MHz */
            DTTV_GUARD_INTERVAL guard; /* Guard Interval selection: Auto,(1/4),(1/8),(1/16),(1/32),(1/128),(19/128),(19/256) */
            DTTV_SPECTRUM_MODE spectrum_mode; /* spectrum selection: Auto/interval/normal */
            DTTV_QAM_MODE qam_mode; /* QAM selection: Auto/4/16/64 */
            DTTV_CODE_RATE code_rate; /* CodeRate selection: Auto,(1/2), (2/3),(3/4),(5/6),(7/8) */
            DTTV_HIERARCHY hierarchy; /* hierarchy selection: Auto/non-heirarchy/alpha_one/alpha_two/alpha_four*/
            DTTV_HIERARCHY_STREAM stream_hierarchy; /* hierarchy stream selection: low-priority/high-priority*/
        } DVB_T;  /* structure contains DVB-T Elements */
        struct { 
            ATSC_MODULATION atsct_modulation; /* ATSC modulations: 8VSB or 16VSB will be used for terrestrial */
        }ATSC_T; /* structure contains ATSC-T Elements */
    } u;

    TAG tag;
}SHIM_TERRESTRIAL_FE_STATUS;

extern SHIM_TERRESTRIAL_FE_STATUS gTERRFE[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
extern unsigned long gTotalTerrestrialTuners;
extern unsigned long uiTunerNoLockTimeOut;
extern unsigned long uiTunerStableLockPeriod;
#endif

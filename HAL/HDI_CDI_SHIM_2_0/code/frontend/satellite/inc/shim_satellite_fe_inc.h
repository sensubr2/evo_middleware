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
CQ=>ULive00621527: SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00654978: Video Freeze when the there is Signal Loss - v1.19 
CQ=>ULive00688926-CLONE of 680427: [HDDVR] Only one tuner active in Sat CR mode v1.42
CQ=>ULive00794406=>Middleware changes to support master slave functionality (Clone of ULive00774342) v1.67
CQ=>ULive00875069-Enhance the FEATURE_CONFIG_SIGNAL_SYMMETRY support in SHIM2.0 v1.86
CQ=>ULive00797577- CLONE of 770887: Dual mode (cable and ATSC Terrestrial) tuner Implementation v1.90
CQ=>ULive00894084-Issue with Diseq command when changed from 2LNB to 1LNB on GTSATCR switch's Legacy port v1.94
CQ=>ULive01278308 - Tuner Device enhancement for CDI issue 18 v2.95
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
CQ=>Ulive01462600 - ABSS Tuner support to CHINA DTH, vCI_277
CQ=>ULive01506916- SatCR ? ?No signal? on channel zap in SatCR collision CI_317
ULive01739822 - reset LNB when switching from single inlet RF mode(loop through) to normal mode without rebooting  (clone:ULive01736500) - CI_370
*/

#ifndef SHIM_SAT_FE_INCLUDED
#define SHIM_SAT_FE_INCLUDED

#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stropts.h>
#include <pthread.h>
#include <semaphore.h>
#include <errno.h>
#include <poll.h>
#include <time.h>
#include "type.h"
#include "swconfig.h"
#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "hdifront.h"
#include "hdievent.h"
#include "drvinit.h"
#include "lnb.h"
#include "tuner.h"
#include "common.h"
#include "ucos.h"
#include "hdicore.h" /* driver_sync_sem */
#ifdef IP_FRONTEND_SUPPORTED
#include "ipfrontend.h"
#include "shim_ip.h"
#include "shim_ip_fe.h"
#endif

#ifdef SHIM_LNB_USES_CDIDB
#ifndef SHIM_INITIALIZE_CDI_DEVICE_BROKER
#error FEATURE_CDI_DEVICE_BROKER:=used is not set
#endif

#include "cdidb.h"
#endif

#include "shim_debug.h"

#ifdef SHIM_CONFIG_ABS_SUPPORT
#include "sarfttunerabss.h"
#endif


/************************** MACROS related to SATCR ***********************/
#define MAX_NUMBER_USER_BANDS     7
#define MAX_USER_BAND_FREQ        2150000
#define MIN_USER_BAND_FREQ        950000

#ifndef SHIM_CONFIG_DISEQ_COMMAND_LEN
#define DISEQ_COMMAND_LEN         5
#else
#define DISEQ_COMMAND_LEN         SHIM_CONFIG_DISEQ_COMMAND_LEN
#endif

#define MAX_DISEQC_BUF_LEN        4096

#define CDI_SYMBOL_RATE_CONVERSION_FACTOR 		10

#define NOTIFY_FD_BUFFER_SIZE 27                    /* This buffer size is used to read/write the notifyFD for polling satellite tuner or stop polling satellite tuner */
#define POLL_SAT_TUNERS "POLLSAT"                   /* polling satellite tuners */
#define STOP_POLLING_SAT_TUNERS "UNPOLLSAT" /* stop polling satellite tuners */

#ifdef SHIM_CONFIG_TUNER_OPEN_RETRY_DELAY
#define TUNER_OPEN_RETRY_DELAY        ((uint32_t)SHIM_CONFIG_TUNER_OPEN_RETRY_DELAY)
#else
#define TUNER_OPEN_RETRY_DELAY        ((uint32_t)0)
#endif

#ifdef SHIM_CONFIG_TUNER_OPEN_MAX_RETRIES
#define TUNER_OPEN_MAX_RETRIES        ((uint32_t)SHIM_CONFIG_TUNER_OPEN_MAX_RETRIES)
#else
#define TUNER_OPEN_MAX_RETRIES        ((uint32_t)0)
#endif

#ifdef SAT_FRONTEND_SUPPORTED

typedef struct _smatv_carrier_params
{
    ULONG carrier_freq; /*required frequency */
    BOOLEAN status_requested; /*Indicates if a carrier request is active*/
}SMATV_CARRIER_PARAMS;


typedef struct _shim_sat_cr_lnb_params
{
	UBYTE  LNB_band;              /* LNB_LOW_BAND, LNB_HIGH_BAND*/
	UBYTE  Polarization;          /* Polarization value (Horizontal/Vertical)*/
	USHORT Satellite_position;    /* Stores the satellite position */ 
}SHIM_SATCR_LNB_PARAMS;

typedef struct _shim_sat_cr_device
{
	DEVICE_NO              device_no;     /* Device identifier */
	USHORT                 band;          /* SATCR Band selected */  
	ULONG                  BandFrequency; /* Frequency selected on SATCR */
	BOOLEAN                isDeviceInUse; /* Flag to identify if the device is in use*/
	SHIM_SATCR_LNB_PARAMS  LNB_Parameter; /*  LNB parameters set by CORE */
	MODULATION_PARAMS_EX   Modulation_parameters; /* Tuner modulation parameters */
	RATE_PARAMS 		   Rate_parameters;  /* Tuner rate params */
	BOOLEAN 			   bSATCRInfoSet; /* Flag to store if band and freq are set */    
}SHIM_SAT_CR_DEVICE;

typedef struct _shim_sat_tuner_device {
	OS_EVENT           *sat_fe_sem;  /* Semaphore to protect the device variables */
	int                fd;           /* fd returned in open call */
	XCONNECTION        xconnection[MAX_TUNER_XCONNECTIONS];/* no of xconnections currently sharing tuner */
    XCONNECTION         dummy_xconnection[MAX_TUNER_XCONNECTIONS];    
	int                num_shares;   /* Number of XConnections using this tuner */
       char             devicename[NDS_MAX_DEV_LENGTH];   /*Added for identifying the device using device name used mainly for usb tuners*/    
       BOOLEAN IsInserted; /*Will be always inserted for Hard wired tuner and can be not inserted also for USB tuner*/
       BOOLEAN bIsPluggable; /*To identify the pluggable device*/
	uint32_t 		   mode;         /* Mode supported by the driver */ 
	uint32_t           ConfiguredMode; /* Identifies the mode of tuner (DVBS or DVBS2) */
#ifdef    SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING 
	ULONG 		requestTimeInMSec;	
#else
	time_t             requestTime;  /* time when tuner tune request is made. */
#endif
	SAT_LOCK_STATUS    lock_status;  /* Tuner lock status */ 
	int                *tuner_connections;  /* Identifies the number of different LNBS the tuner can connect to */   
	int                lnb_connection_id;   /* The lnb_id to which the tuner is connected to */
	BOOLEAN            in_use;  /* Flag to identify if device is activated and xconn is set */
	bool               lock_requested;  /* Identifies if we have made any tune request */
    uint32_t    tunerVersion; /* to identify Tuner version V0 or V1 */
    bool sendNotLocked;
#ifdef ISSUE_DISEQC_ON_SIGNAL_LOSS 
       bool               bTunerParamsSet; 
#endif
	RATE_PARAMS        rate;           /* Rate params */ 
	
	/* DVBS tuner parameters */ 
	MODULATION_PARAMS  dvbs_modulation;  /* If tuner is a dvbs then we shall store param  here */
	TunerCaps          dvbs_tuner_caps;  /* DVBS tuner capabilities */ 

	/* DVBS2 tuner parameters */
	MODULATION_PARAMS_EX dvbs2_modulation; /* If tuner is a dvbs2 then we shall store here */
	TunerCaps            dvbs2_tuner_caps; /* DVBS2 tuner capabilities */

#ifdef SHIM_CONFIG_ABS_SUPPORT
    /* ABSS tuner parameters */ 
	MODULATION_PARAMS_EX   abss_modulation;  /* If tuner is a abss then we shall store param  here */
    TunerCapsABSS       abss_tuner_caps;  /* ABSS tuner capabilities */ 
#endif /* SHIM_CONFIG_ABS_SUPPORT */

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
      TunerCnrCaps tunerCnrCaps; /* CNR capabilities */
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */    

    SMATV_CARRIER_PARAMS smatv_carrier_params; /*SMATV carrier params*/

XCONNECTION_HANDLE xconn_handle[MAX_TUNER_XCONNECTIONS];
}SHIM_SAT_TUNER_DEVICE;

typedef struct _shim_lnb_device{
	OS_EVENT           *lnb_sem;  /* Semaphore to protect the device variables */	
	int         fd;                   /* Fd returned on opening the device */
#if defined (SHIM_LNB_USES_CDIDB)
    void       *cdidb_session;        /* Session handle for CDI DB */
    CDIDB_LNBState  cdidb_state;      /* current state of the CDIDB */ 
#endif
	uint32_t lnbCapsVersion;          /* Supported Capabilities Version */  
	LNBCapsV1 lnb_caps;               /* Capabilities of LNB Device */ 
	uint32_t lnbVoltage;              /* Voltage applied on LNB */ 
	uint32_t lnbTone;                 /* Tone selected */
	POLARISATION_MODES polModes;      /* Polarization mode configured */
	unsigned char numTunersConnected; /* Number of tuners connected to this LNB */
	unsigned char DiSEqC_Command[DISEQ_COMMAND_LEN];        /* diseqc command */
	uint8_t DiSEqC_Command_len;        /* diseqc command length */
	TAG tag;                          /* Stores XConn used in DiSEqC response */    
}SHIM_LNB_DEVICE;

typedef struct _shim_sat_fe_status{
	uint32_t numLnbDevices;            /* Number of LNB devices */ 
	uint32_t numTunerDevices;          /* Number of Tuner devices */ 
	SHIM_LNB_DEVICE lnbDevice[SHIM_CONFIG_NUM_LNB_DEVICES];   
	SHIM_SAT_CR_DEVICE satCRDevice[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
	SHIM_SAT_TUNER_DEVICE TunerDevice[SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS];
}SHIM_SATELLITE_FE_STATUS;

#endif /* SAT_FRONTEND_SUPPORTED */

/************************************************************************
 *  Function prototypes
 ***********************************************************************/
extern HDI_STATUS StopDecoders(XCONNECTION xcon);
extern HDI_STATUS StartDecoders(XCONNECTION xcon);
#endif


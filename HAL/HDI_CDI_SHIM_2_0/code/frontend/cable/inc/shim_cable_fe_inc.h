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
CQ=>ULive00875069-Enhance the FEATURE_CONFIG_SIGNAL_SYMMETRY support in SHIM2.0 v1.86
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
*/
#ifndef SHIM_CABLE_FE_INCLUDED
#define SHIM_CABLE_FE_INCLUDED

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

#include "shim_debug.h"

#define CABLE_SYMBOL_RATE_CONVERSION_FACTOR       1000

#ifdef CABLE_FRONTEND_SUPPORTED
typedef struct _shim_cable_fe_status{
	OS_EVENT           *cable_fe_sem;  /* Semaphore to protect the device variables */
	int                fd;             /* Fd returned on opening the device */
	BOOLEAN            in_use;         /* Flag to identify if device is activated and xconn is set */
       char           devicename[NDS_MAX_DEV_LENGTH];   /*Added for identifying the device using device name used mainly for usb tuners*/
       BOOLEAN IsInserted; /*Will be always inserted for Hard wired tuner and can be not inserted also for USB tuner*/       
       BOOLEAN bIsPluggable; /*To identify whether pnp device*/
	XCONNECTION        xconnection[MAX_TUNER_XCONNECTIONS]; /* Max no of xconnections supported */
    XCONNECTION         dummy_xconnection[MAX_TUNER_XCONNECTIONS];    
	int                num_shares;     /* Number of XConnections using this tuner */
	CABLE_LOCK_STATUS  lock_status;    /* Tuner lock status */
	CABLE_QAM_MODE     modulation;     /* Tuner modulation parameters */
	ULONG              requestTime;    /* Time when tuner tune request is made. */
	uint32_t           mode;           /* Tuner operating mode */ 
	ULONG              frequency;      /* Frequency the tuner is tuned to */  
	ULONG              symbol_rate;    /* Symbol rate configured on the tuner */
	BOOLEAN            lock_requested; /* Identifies if we have made any tune request */
	TunerCaps          tuner_caps;     /* Tuner capabilities */
    uint32_t    tunerVersion; /* to identify Tuner version V0 or V1 */

#if defined(SHIM_CONFIG_SIGNAL_SYMMETRY_CNR)
      TunerCnrCaps tunerCnrCaps; /* CNR capabilities */
#endif /* SHIM_CONFIG_SIGNAL_SYMMETRY_CNR */      
        FEC_RATES          code_rate;      /* Forward Error Correction set for the tuner*/
        FEC_OUTERS         outer_coding;   /* Outer FEC rate for desired cable signal*/
        BOOLEAN            bNotifyEventToCore;
}SHIM_CABLE_FE_STATUS;
#endif

/************************************************************************
 *  Function prototypes
 ***********************************************************************/
extern HDI_STATUS StopDecoders(XCONNECTION xcon);
#endif


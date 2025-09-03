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
CQ=> ULive00770980-[GET LIVE][ON]Signal not recovered on connecting RF back. v1.60
CQ=>ULive00797577- CLONE of 770887: Dual mode (cable and ATSC Terrestrial) tuner Implementation v1.90
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
CQ=> ULive01506916-SatCR – ‘No signal’ on channel zap in SatCR collision CI_317

*/
#ifndef SHIM_FE_INCLUDED
#define SHIM_FE_INCLUDED

#include <stdio.h>
#include <stdlib.h>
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
#include "hdiipstr.h"
#include "shim_ip_fe.h"
#endif

#include "shim_debug.h"

/************************************************************************
 *  MACRO Definitions 
 ***********************************************************************/

/* MAX_SHARING_TUNER_XCONNECTIONS is required for the projects with more than 4 tuners */
#ifndef MAX_SHARING_TUNER_XCONNECTIONS
#define MAX_TUNER_XCONNECTIONS 					3
#else
#define MAX_TUNER_XCONNECTIONS 					MAX_SHARING_TUNER_XCONNECTIONS
#endif

#define TUNER_POLL_INFINITE_TIMEOUT 				((uint32_t)(-1)) /* infinite timeout period for polling tuner FD */
#define TUNER_POLL_FOR_ONE_SECOND                         1000 /* One second timeout period for polling tuner FD */

#define SHIM_NUM_OF_MILLI_SECONDS_PER_TICK       (10) /*  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING */
#define SHIM_NUM_OF_TICKS_PER_SECOND         	    (100) /*  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING */
#define SHIM_NUM_OF_MSECS_PER_SECOND         	    (1000) /*  SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING */

#define TUNE_LOCK_REQUEST        "REQ" /* SHIM_CONFIG_SIGNAL_STATUS_TIMER_REFACTORING for switching to cable in dual mode tuner */


#define CDI_SYMBOL_RATE_CONVERSION_FACTOR 		10
#define FE_MALLOC malloc 

#define SHIM_INVALID_FE_INDEX                               (0xFF) /* indicates invalid frontend index */
#define SHIM_BYTE_MASK_FE_INDEX                         (0xFF) /* Mask value for to identify the byte based frontend index */
#define SHIM_CABLE_FE_INDEX_POSITION                (8) /* used to set Cable frontend index */
#define SHIM_TERRESTRIAL_FE_INDEX_POSITION      (16) /* used to set Terrestrial frontend index */

#define SHIM_TUNER_MULTI_MODE_MASK_SATELLITE_CABLE 		               (SHIM_SATELLITE_FE | SHIM_CABLE_FE) /* indicates Satellite & cable are present in the same tuner */
#define SHIM_TUNER_MULTI_MODE_MASK_SATELLITE_TERRESTRIAL             (SHIM_SATELLITE_FE | SHIM_TERRESTRIAL_FE) /* indicates Satellite & Terrestrial are present in the same tuner */
#define SHIM_TUNER_MULTI_MODE_MASK_CABLE_TERRESTRIAL 		        (SHIM_CABLE_FE|SHIM_TERRESTRIAL_FE) /* indicates Terrestrial & cable are present in the same tuner */
#define SHIM_TUNER_MULTI_MODE_MASK_SATELLITE_CABLE_TERRESTRIAL  (SHIM_SATELLITE_FE | SHIM_CABLE_FE|SHIM_TERRESTRIAL_FE) /* indicates Satellite & cable & Terrestrialare present in the same tuner */

/* Value of NULL xConnection in Core 4.0 is 1 */
#define SHIM_NULL_XCONNECTION_VALUE (1)

#ifdef SHIM_USB_TUNER_SUPPORT
#ifndef SHIM_CONFIG_NUM_USB_TUNER_DEVICES
#err SHIM_CONFIG_NUM_USB_TUNER_DEVICES should be defined for usb tuner always
#endif/*!SHIM_CONFIG_NUM_USB_TUNER_DEVICES*/
#define SHIM_MAX_NUM_OF_USB_FRONTEND        (SHIM_CONFIG_NUM_USB_TUNER_DEVICES)
#else
#define SHIM_MAX_NUM_OF_USB_FRONTEND        0
#endif /* SHIM_USB_TUNER_SUPPORT */

/* here, SHIM_CONFIG_NUM_TUNER_DEVICES  should be identified from the SHIM_config.mk file, 
 and importantly, number of IP frontend is not counted in this macro. */
#if defined(SHIM_CONFIG_NUM_TUNER_DEVICES) 
#define SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS      (SHIM_CONFIG_NUM_TUNER_DEVICES + SHIM_MAX_NUM_OF_USB_FRONTEND)  
#define SHIM_MAX_NUMBER_OF_HW_TUNERS        SHIM_CONFIG_NUM_TUNER_DEVICES
#else
#define SHIM_MAX_AVAILABLE_TUNER_FRONT_ENDS      (0 + SHIM_MAX_NUM_OF_USB_FRONTEND)
#define SHIM_MAX_NUMBER_OF_HW_TUNERS        0
#endif /* SHIM_CONFIG_NUM_TUNER_DEVICES */

#define POLL_FDS_UPDATED        "POLL_FDS_UPDATED"
#define POLL_TERR_AUTO_MOD      "Auto Mod"

#define SHIM_DUMMY_XCONN_START   0xFFFFFF00        /*  Start num of dummy xconnection  */
#define SHIM_DUMMY_XCONN_END     0xFFFFFFFD        /* Last num of dummy xconnection range */

#ifdef SHIM_USB_TUNER_SUPPORT

typedef struct _shim_usbtuner_xconn
{
    XCONNECTION xconn;
    int usbtuner_fd;
}SHIM_USBTUNER_XCONN;
 
#endif /* SHIM_USB_TUNER_SUPPORT */

typedef enum
{
    SHIM_INVALID_FE=0x00, /* this invalid frontend needed when switching between one tuner to another in multi mode tuner */
    SHIM_SATELLITE_FE =0x01, /* Satellite Frontend */
    SHIM_CABLE_FE=0x02, /* Cable Frontend */
    SHIM_TERRESTRIAL_FE=0x04 /* Terrestrial Frontend */
}FRONTEND_TYPE;

typedef struct _type_Map
{
    unsigned int type;
    FRONTEND_TYPE active_frontend_type; /* to identify which tuner is active among the dual mode tuner */
    int fd;
    /* indexWithinFEType : for multi mode tuner on same FE index, this variable used by following method 
       byte:0 - contains satellite FE index value
       byte:1 - contains cable FE index value
       byte:2 - contains terrestrial FE index value
       byte:3 - reserved 
       based on the active_frontend_type we need to access the respective FE index of the XXXFE array, 
       where XXX refers satellite, cable & Terrestrial
       */
    char devicename[NDS_MAX_DEV_LENGTH];   /*Added for identifying the device using device name used mainly for usb tuners*/
    BOOLEAN IsInserted; /*Will be always inserted for Hard wired tuner and can be not inserted also for USB tuner*/
    BOOLEAN bIsPluggable; /*To identify whether this device is pnp device */
    ULONG indexWithinFEType; 
    UBYTE device_num;
    bool isMultiModeTuner; /* to identify whether it is multi mode tuner supported */    
}TYPE_MAP;


/************************************************************************
 *  Function prototypes
 ***********************************************************************/
extern HDI_STATUS StopDecoders(XCONNECTION xcon);
BOOLEAN SHIM_IsDeviceInserted ( DEVICE_NO device_no,RF_FRONT_ENDS front_end);

#ifdef ENABLE_LP64_SUPPORT
HDI_STATUS SHIM_HDIGetSignalBERXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no,
        uint32_t *error_count_p, uint32_t *count_window_p, FEC_RATES *locked_fec_rate);
#endif /*ENABLE_LP64_SUPPORT*/

#endif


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
 *  File Name           :  shim_clocksync.c
 *  Author               :
 *  Originated          :  18/11/2008
 *
 *  Description         :  Implementation of ClockSync module
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 18 2008 19:09:29  $
 *******************************************************************************/
/*
CQ=>ULive00677406 => CDI Proxy support for notifying a client when other client  performs an interested ioctl operation v1.28
CQ=>ULive00691076 - Clock primed event handling based on the configuration v1.36
CQ=>ULive00783920 - [Clone of 780438] STB hangs on initiating trick mode on one of the specific recorded content in the HDD - v1.59
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00854091 - [Customer] No Audio is heard for few BAT radio services like Number one, Show Radya, Radyo 5. v1.75
CQ=>ULive00879890 - CDI Issue 15 updates in SHIM 2.0 - v1.91
CQ=>ULive01115741 - SHIM Configuration for selecting the audio/video decoders as source for clock sync in case of invalid/no PCR pid v2.32
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01150507 - Configuration of PCR Mode to be avoided incase of IP VOD Playback[SCTV VOD solution] v2.76
CQ=>ULive01150354 - Closed caption insertion on VBI v2.76
CQ=>ULive01272731  - Compilation error in SHIM module v2.77
 Error handling in ClockSyncSubscribeEvents() is performed v2.78
CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234,v3.13_CI_242
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01491540-issue 19 changes on clockSync device CI_332
CQ=>ULive01715865-[PIP] - Audio loss is seen on catch upto live when PIP is in progress CI_344
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=> ULive01943783 - Resolve the SHIM warnings - CI_441
CQ=> ULive02378583 - Added Apis to enable/disable clock sync whichis required for Videocon in mosaic screen. - CI_549
*/

#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stropts.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <poll.h>
#include <time.h>

/* CDI Headers */
#include <common.h>
#define PTS   VIDEO_PTS /* CQ-148249 */
#include <videodecoder.h>
#undef PTS
#include <audiodecoder.h>
#include <clocksync.h>
#include <iframedecoder.h>
#include <decoderstreamformat.h>
#include <demuxcommon.h>
#ifdef CDI_ISSUE_10_SUPPORT
#include <pcmplayer.h>
#endif

/* HDI Headers */
#include "ucos.h"
#include "swconfig.h"
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdistill.h"
#include "hdidemux.h"
#include "hdievent.h"
#include "hx_vcr.h"
#include "hdicore.h"

#include "drvinit.h"
#include "drvaudioout.h"
#include "drvvideoout.h"
#include "cdi_proxy.h"
#include "ms.h"
#include "shim_ip.h"
#ifdef IP_FRONTEND_SUPPORTED
#include "ipfrontend.h"
#endif
#include "shim_mswrapper.h"
#include "shim_debug.h"
#include "shim_decoder.h"
#include "shim_videodecoder.h"
#include "shim_clocksync.h"
#include "shim_dmx_priv.h"

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /*ENABLE_LP64_SUPPORT*/

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(CLSYNC_SHIM)
XDEBUG_DEFINE_FILE("shim_clocksync.c", CLSYNC_SHIM)
static const char *shim_ver = "CLSYNC_SHIM 2.0";
SHIM_XDebugLog(clsync,CLSYNC_SHIM)
#endif

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
#define SHIM_MASTER_CLOCK_MAX_DEVICE_NAME_LENGTH 		(64)
#endif /* SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT */

/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
/******************************************************************************
*	HDI Function Prototypes
*******************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
HDI_STATUS HDIEnableClockSyncDecoderLock(DEVICE_NO decoder);
HDI_STATUS HDIDisableClockSyncDecoderLock(DEVICE_NO decoder);

#endif /*ENABLE_LP64_SUPPORT*/

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
HDI_STATUS SHIMInitialiseMasterClockDevice(void);
HDI_STATUS SHIMSetupMasterClockDevice(void);
#endif /* SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT */

HDI_STATUS SHIMInitializeClockSync(void) ;
HDI_STATUS SHIMSetupClockSyncDevice(int deviceno);
int H2CAV_GetClockValue(DEVICE_NO decoder,ClockValue *clock_value);
HDI_STATUS SHIMCloseClocksyncDevice(void);

void CDI_PROXY_SHIM_ClockSync_EventHandler(int h_device, void * p_user_data, int events);
HDI_STATUS ClockSyncSubscribeEvents(int decoder, int ClockSyncEvents);
#ifdef SHIM_VBI_SUPPORT
void SHIM_NotifyCCForDisplay(void);
#endif /* #ifdef SHIM_VBI_SUPPORT */
HDI_STATUS SHIM_SetClockSyncSetValue(int decoder, ClockValue *clock_value );

extern BOOLEAN SHIM_IsPluggableTunerDevice( DEVICE_NO device_num );

HDI_STATUS SHIM_SetUserClockSyncJitterValue( int devno, uint32_t ClockJitter);
extern DEVICE_NO SHIM_GetTypeMapIndex ( PRODUCER_DEV_TYPE prod_type,int prod_device );
#ifdef ENABLE_LP64_SUPPORT
HDI_STATUS SHIM_SetClockSyncFeedBackControl( int clkSourceIndex, intptr_t feedbackControlType,bool bSetNRT);
#else
HDI_STATUS SHIM_SetClockSyncFeedBackControl( int clkSourceIndex, int feedbackControlType,bool bSetNRT);
#endif
#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
void SHIM_VideoDecoderNotify(int h_device, unsigned int ioctl_req);
bool SHIM_IsClockSyncPrimed(DEVICE_NO clkSyncDevice);
HDI_STATUS SHIM_ClockSyncSubscribeEvents(int decoder);
#ifdef SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT
void SHIM_PostToDecoderQueue(DEVICE_NO decoder, unsigned long int timeout);
HDI_STATUS SHIM_ClockPrimedEventNotReceivedHandler (uint8_t audioDecoder, uint8_t videoDecoder, uint8_t clkSyncIndex);
extern HDI_STATUS SHIM_ClockSync_SourceReAttach(uint8_t audioDecoder, uint8_t videoDecoder, uint8_t clkSyncIndex,DEVICE_NO demux_device);
void SHIM_UpdateClockSyncParams(DEVICE_NO vdemux_id, uint8_t clockSyncIndex);

#define SHIM_TICKS_PER_MS   (10)

#endif /*SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT*/
#endif /* SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING */

#ifdef FEATURE_DAI_SDK
extern void SHIM_PostClockPrimedToCore(DEVICE_NO decoder);
#endif /* FEATURE_DAI_SDK */

SHIM_CLOCKSYNC_DEVICE     gClockSync[MAX_NUM_CLOCKSYNCS];

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
HDI_STATUS SHIMInitialiseMasterClockDevice(void)
{
	int device_no = 0, clkSyncIndex;

	gMasterClock[device_no].fd = -1;
	gMasterClock[device_no].state = MASTER_CLOCK_CLOSED;
	gMasterClock[device_no].numClockSyncConnections = 0;

   	for(clkSyncIndex = 0; clkSyncIndex < SHIM_CONFIG_NUM_CLOCK_SYNC_DEVICES; clkSyncIndex++ )
     {
     		gMasterClock[device_no].clockSyncDeviceName[clkSyncIndex].name = NULL;
     }

	return OK;
}

HDI_STATUS SHIMSetupMasterClockDevice(void)
{
    uint32_t    version;
    int retVal = OK;
    int device_no = 0, clockSyncDeviceCount; /* SHIM_CONFIG_NUM_MASTER_CLOCK_DEVICES */
    char driver_path[NDS_MAX_DEV_LENGTH]="";
    DeviceName ClockSyncDevices[SHIM_CONFIG_NUM_CLOCK_SYNC_DEVICES];
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

    do
    {
        sprintf(driver_path, "%s%u", MASTER_CLOCK_DEVICE_X, device_no);

        if((gMasterClock[device_no].fd = MASTER_CLOCK_OPEN(driver_path, flags)) == -1)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Can't open %s Device, Error message :: %s (errno = %d)", driver_path,strerror(errno),errno);
            retVal = NOT_OK;
            break;
        }
        else
        {
            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Master Clock device opened successfully");
            gMasterClock[device_no].state=MASTER_CLOCK_OPENED;
        }

        /* Retrieving the device extended capabilities version */
        if((retVal=MASTER_CLOCK_IOCTL(gMasterClock[device_no].fd,MASTER_CLOCK_GET_CAPS_EX_VERSIONS,&version))==-1)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MASTER_CLOCK_GET_CAPS_EX_VERSIONS failed, Error message :: %s (errno =%d)",strerror(errno),errno);
            retVal=NOT_OK;
            break;
        }
        else
        {
            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Extended Capabilities version  :%d is successfully retrieved ",version);
        }

        switch(version)
        {
            case MASTER_CLOCK_CAP_V0:
                /* Retriving the device  extended capabilities for V0 version*/
                 gMasterClock[device_no].caps.version   = MASTER_CLOCK_CAP_V0;
                 gMasterClock[device_no].caps.capabilitySize = sizeof(MasterClockCapsV0);
                 gMasterClock[device_no].caps.capability = malloc(sizeof(MasterClockCapsV0));
                break;

            default:
                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"MASTER_CLOCK_CAP_V0 not supported,supported version=%d",version);
                break;
        }

        if(gMasterClock[device_no].caps.capability == NULL)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Could not allocate memory, malloc failed ");
            retVal=NOT_OK;
            break;
        }

        retVal = MASTER_CLOCK_IOCTL (gMasterClock[device_no].fd , MASTER_CLOCK_GET_CAPS_EX, &gMasterClock[device_no].caps);
        if(retVal < 0)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MASTER_CLOCK_GET_CAPS_EX ioctl failed, rv = %d, Error message :: %s (errno = %d)", retVal,strerror(errno),errno);
            retVal = NOT_OK;
            break;
        }
        else
        {
            if(version & MASTER_CLOCK_CAP_V0)
            {
                gMasterClock[device_no].features = ((MasterClockCapsV0*)(gMasterClock[device_no].caps.capability))->features;
                gMasterClock[device_no].numClockSyncConnections = ((MasterClockCapsV0*)(gMasterClock[device_no].caps.capability))->numClockSyncConnections;

                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"MasterClock capabilities = {Version =%d, Feature=%u,numClockSyncConnections=%u}",
                            gMasterClock[device_no].caps.version,gMasterClock[device_no].features,gMasterClock[device_no].numClockSyncConnections);
            }

            if (gMasterClock[device_no].numClockSyncConnections > SHIM_CONFIG_NUM_CLOCK_SYNC_DEVICES)
            {
                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"[minor error] numClockSyncConnections[%d] is more than SHIM_CONFIG_NUM_CLOCK_SYNC_DEVICES[%d]",
                                gMasterClock[device_no].numClockSyncConnections,SHIM_CONFIG_NUM_CLOCK_SYNC_DEVICES);

                gMasterClock[device_no].numClockSyncConnections = SHIM_CONFIG_NUM_CLOCK_SYNC_DEVICES;
            }

            for(clockSyncDeviceCount = 0;
               (clockSyncDeviceCount < SHIM_CONFIG_NUM_CLOCK_SYNC_DEVICES);
                   clockSyncDeviceCount++)
            {
                ClockSyncDevices[clockSyncDeviceCount].name = (char*) malloc ( SHIM_MASTER_CLOCK_MAX_DEVICE_NAME_LENGTH * sizeof(char));
                ClockSyncDevices[clockSyncDeviceCount].length = 0;
            }


            retVal = MASTER_CLOCK_IOCTL (gMasterClock[device_no].fd,
                                             MASTER_CLOCK_GET_CLOCK_SYNC_DEVICES,
                                             ClockSyncDevices);
            if(retVal < 0)
            {
                 CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,
                         "MASTER_CLOCK_GET_CLOCK_SYNC_DEVICES ioctl failed, retVal = %d, Error message :: %s (errno = %d)", retVal,strerror(errno),errno);
                 retVal = NOT_OK;
                 break;
            }
            else
            {
                for(clockSyncDeviceCount = 0;
                        (clockSyncDeviceCount < gMasterClock[device_no].numClockSyncConnections); /* && (clockSyncDeviceCount < SHIM_CONFIG_NUM_CLOCK_SYNC_DEVICES) */
                            clockSyncDeviceCount++)
                {
                    gMasterClock[device_no].clockSyncDeviceName[clockSyncDeviceCount].name  = (char*) malloc (SHIM_MASTER_CLOCK_MAX_DEVICE_NAME_LENGTH * sizeof(char));

                    memset(gMasterClock[device_no].clockSyncDeviceName[clockSyncDeviceCount].name, '\0', (SHIM_MASTER_CLOCK_MAX_DEVICE_NAME_LENGTH * sizeof(char)));
                    memcpy(gMasterClock[device_no].clockSyncDeviceName[clockSyncDeviceCount].name, ClockSyncDevices[clockSyncDeviceCount].name, SHIM_MASTER_CLOCK_MAX_DEVICE_NAME_LENGTH * sizeof(char));
                    gMasterClock[device_no].clockSyncDeviceName[clockSyncDeviceCount].length = ClockSyncDevices[clockSyncDeviceCount].length;

                    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"[%d] Name: [%s], Length [%d]",
                            clockSyncDeviceCount, gMasterClock[device_no].clockSyncDeviceName[clockSyncDeviceCount].name, gMasterClock[device_no].clockSyncDeviceName[clockSyncDeviceCount].length);

                }
            }

        }
    }while(0);

    for(clockSyncDeviceCount = 0;
               (clockSyncDeviceCount < SHIM_CONFIG_NUM_CLOCK_SYNC_DEVICES);
                   clockSyncDeviceCount++)
    {
        if(ClockSyncDevices[clockSyncDeviceCount].name != NULL)
        {
            free(ClockSyncDevices[clockSyncDeviceCount].name);
            ClockSyncDevices[clockSyncDeviceCount].name  = NULL;
        }
    }

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"status: %d", retVal);
    return retVal;
}
#endif /* SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT */

/******************************************************************************
 * Function:      SHIMInitializeClockSync()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will initialize/reset the clock sync variables.
 ******************************************************************************/
HDI_STATUS SHIMInitializeClockSync(void)
{
    HDI_STATUS retval=OK;
    int i;

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"");

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Total number of ClockSync Devices = %d",MAX_NUM_CLOCKSYNCS);

    /* Use of this semaphore is not justified for the time being*/
    for (i=0;i<MAX_NUM_CLOCKSYNCS; ++i)
    {
        gClockSync[i].fd=-1;
        gClockSync[i].sem=NULL;
        gClockSync[i].userjitter = 0;
#ifdef CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL /* issue19 onwards ..*/
	gClockSync[i].bIsRePrimingModeControl = FALSE;
	gClockSync[i].bIsDecoderLockControl = FALSE;
	gClockSync[i].bIsFeedbackControl = FALSE;
	gClockSync[i].bIsDecoderLockControlEnabled = FALSE;
	gClockSync[i].bEnableDecoderLock = FALSE;
	gClockSync[i].feedbackControlType = 0; /* refers NONE */
#endif
        if (( gClockSync[i].sem=OSSemCreate(1))==NULL)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"Could not create the semaphore for ClockSync Device (%d)",i);
            retval=NOT_OK;
            break;
        }
    }

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

/******************************************************************************
 * Function:      SHIMCloseClocksyncDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the clocksync device.
 ******************************************************************************/

HDI_STATUS SHIMCloseClocksyncDevice(void)
{
    HDI_STATUS usRetVal=OK;
	int i;

    for(i = 0; i < MAX_NUM_CLOCKSYNCS; ++i)
    {
        usRetVal = CLOCKSYNC_CLOSE(gClockSync[i].fd);
        if(usRetVal != 0)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close Clocksync Device ");
    		usRetVal = NOT_OK;

        }
        else
        {
    		CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED Clocksync Device Successfully");
        }
    }
    return usRetVal;
}

/******************************************************************************
 * Function:      SHIMSetupClockSyncDevice
 * Inputs:         deviceno - Identifies the clocksync device.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will open the clocksync device.
 ******************************************************************************/
HDI_STATUS SHIMSetupClockSyncDevice(int deviceno)
{
    HDI_STATUS retval=OK;
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif
    sprintf(gClockSync[deviceno].devName, "%s%d", CLOCKSYNC_DEVICE_X, deviceno);

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Opening ClockSync Device : %s",
                                                    gClockSync[deviceno].devName);

    /* Open the clocksync device */
    if ((gClockSync[deviceno].fd = CLOCKSYNC_OPEN(gClockSync[deviceno].devName, flags)) == -1)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"Could not open %s Device. errno= %d(%s)",
                                            gClockSync[deviceno].devName, errno,strerror(errno));
        retval=NOT_OK;
    }

    if (OK == retval)
    {
        /*Get the clock sync device caps version*/
        if ( -1 != CLOCKSYNC_IOCTL(gClockSync[deviceno].fd,
                                    CLOCK_SYNC_GET_CAPS_EX_VERSIONS,
                                    &gClockSync[deviceno].ClockSyncCaps.version))
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"fd:%d  Clock Sync caps version:%d",
                                                gClockSync[deviceno].fd,gClockSync[deviceno].ClockSyncCaps.version);
            if ( CLOCK_SYNC_CAP_V0 == gClockSync[deviceno].ClockSyncCaps.version )
            {
                gClockSync[deviceno].ClockSyncCaps.capabilitySize = sizeof(ClockSyncCapsV0);
            }
#if (SHIM_CONFIG_CDI_ISSUE==15)
            else if( CLOCK_SYNC_CAP_V1 ==  gClockSync[deviceno].ClockSyncCaps.version )
            {
                gClockSync[deviceno].ClockSyncCaps.capabilitySize = sizeof(ClockSyncCapsV1);
            }
#endif
            else
            {
                CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"fd:%d Unsupported version : 0x%x", gClockSync[deviceno].fd, gClockSync[deviceno].ClockSyncCaps.version);
                return NOT_OK;
            }

            gClockSync[deviceno].ClockSyncCaps.capability = malloc(gClockSync[deviceno].ClockSyncCaps.capabilitySize);

            if ( -1 != CLOCKSYNC_IOCTL(gClockSync[deviceno].fd,CLOCK_SYNC_GET_CAPS_EX,&gClockSync[deviceno].ClockSyncCaps) )
            {
                CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"CLOCK_SYNC_GET_CAPS_EX success");
            }
            else
            {
                CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"fd:%d Failed to get capability, errno %d", gClockSync[deviceno].fd, errno);
                return NOT_OK;
            }
        }
        else
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"fd:%d Failed to get version, errno %d",
                                                gClockSync[deviceno].fd, errno);
            return NOT_OK;
        }

        if ( CLOCK_SYNC_CAP_V0 == gClockSync[deviceno].ClockSyncCaps.version)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"fd:%d  Clock Sync capsv0 features:0x%x",
                          gClockSync[deviceno].fd,
                          ((ClockSyncCapsV0 *)gClockSync[deviceno].ClockSyncCaps.capability)->features);
        }
#if (SHIM_CONFIG_CDI_ISSUE==15)
        else
    {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"fd:%d  Clock Sync capsv1 features:0x%x PCRModes:0x%x JitterTolMax:0x%x"
                                                    , gClockSync[deviceno].fd
                                                    ,((ClockSyncCapsV1 *)gClockSync[deviceno].ClockSyncCaps.capability)->features
                                                    ,((ClockSyncCapsV1 *)gClockSync[deviceno].ClockSyncCaps.capability)->PCRModes
                                                    ,((ClockSyncCapsV1 *)gClockSync[deviceno].ClockSyncCaps.capability)->jitterToleranceMax);

#ifdef CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL /* issue19 onwards ..*/
		if((((ClockSyncCapsV1 *)gClockSync[deviceno].ClockSyncCaps.capability)->features & CLOCK_SYNC_FEATURE_PRIMING_EVENTS) == 	CLOCK_SYNC_FEATURE_PRIMING_EVENTS)
		{
            		CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"fd:[%d] caps: CLOCK_SYNC_FEATURE_PRIMING_EVENTS", gClockSync[deviceno].fd);
		}

		if((((ClockSyncCapsV1 *)gClockSync[deviceno].ClockSyncCaps.capability)->features & CLOCK_SYNC_FEATURE_REPRIMING_MODE_CONTROL) == 	CLOCK_SYNC_FEATURE_REPRIMING_MODE_CONTROL)
		{
            		CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"fd:[%d] caps: CLOCK_SYNC_FEATURE_REPRIMING_MODE_CONTROL", gClockSync[deviceno].fd);
			gClockSync[deviceno].bIsRePrimingModeControl = TRUE;
		}
		if((((ClockSyncCapsV1 *)gClockSync[deviceno].ClockSyncCaps.capability)->features & CLOCK_SYNC_FEATURE_DECODER_LOCK_CONTROL) == 	CLOCK_SYNC_FEATURE_DECODER_LOCK_CONTROL)
		{
            		CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"fd:[%d] caps: CLOCK_SYNC_FEATURE_DECODER_LOCK_CONTROL", gClockSync[deviceno].fd);
			gClockSync[deviceno].bIsDecoderLockControl = TRUE;
			gClockSync[deviceno].bIsDecoderLockControlEnabled = FALSE;
			gClockSync[deviceno].bEnableDecoderLock = TRUE;
		}
		if((((ClockSyncCapsV1 *)gClockSync[deviceno].ClockSyncCaps.capability)->features & CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL) == 	CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL)
		{
            		CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"fd:[%d] caps: CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL", gClockSync[deviceno].fd);
			gClockSync[deviceno].bIsFeedbackControl = TRUE;
			gClockSync[deviceno].feedbackControlType = 0; /* refers none */
		}
		if((((ClockSyncCapsV1 *)gClockSync[deviceno].ClockSyncCaps.capability)->features & CLOCK_SYNC_FEATURE_NRT_TRANSCODE) == 	CLOCK_SYNC_FEATURE_NRT_TRANSCODE)
		{
            		CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"fd:[%d] caps: CLOCK_SYNC_FEATURE_NRT_TRANSCODE", gClockSync[deviceno].fd);
		}
#endif
        }
#endif
    }

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}
#ifdef ENABLE_LP64_SUPPORT
HDI_STATUS SHIM_SetClockSyncFeedBackControl( int clkSourceIndex, intptr_t feedbackControlType,bool bSetNRT)
#else
HDI_STATUS SHIM_SetClockSyncFeedBackControl( int clkSourceIndex, int feedbackControlType,bool bSetNRT)
#endif
{
   HDI_STATUS status = OK;
   int retval  = -1,IsFeedbackControlReq = TRUE;

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"clkSourceIndex: %d feedbackControlType:%d",
                                                    clkSourceIndex,feedbackControlType);

    if(gClockSync[clkSourceIndex].bIsFeedbackControl == TRUE)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"feedbackControlType[%d] prev-feedbackControlType[%d]",
                                 feedbackControlType,gClockSync[clkSourceIndex].feedbackControlType);

        if ((gClockSync[clkSourceIndex].feedbackControlType == CLOCK_SYNC_FEEDBACK_PUSH) || (gClockSync[clkSourceIndex].feedbackControlType == CLOCK_SYNC_FEEDBACK_PULL))
        {
            retval = CLOCKSYNC_IOCTL (gClockSync[clkSourceIndex].fd, CLOCK_SYNC_RESET,NULL);
            if(retval < 0)
            {
                CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"clkSourceIndex[%d]: clockSync[%s] RESET",
                                     clkSourceIndex, gClockSync[clkSourceIndex].devName );
                   status = NOT_OK;
            }
        }


        if( (OK == status) && (IsFeedbackControlReq == TRUE) )
        {
          retval = CLOCKSYNC_IOCTL (gClockSync[clkSourceIndex].fd, CLOCK_SYNC_FEEDBACK_CONTROL, (void*)feedbackControlType);
          if(retval < 0)
          {
              CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CLOCK_SYNC_FEEDBACK_CONTROL failed! clkSourceIndex[%d]",
                                   clkSourceIndex);
                status = NOT_OK;
          }
             else
             {
             gClockSync[clkSourceIndex].feedbackControlType = feedbackControlType;
             }
        }

    }

      if ( (status == OK) && (IsFeedbackControlReq == TRUE) )
      {
#ifdef SHIM_TRANSCODING_FEATURE
         if ( bSetNRT == TRUE )
         {
            SHIM_SetNRTTranscodeMode(clkSourceIndex);
         }
#endif /* SHIM_TRANSCODING_FEATURE */
      }

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status : %s",((status == OK)?"SUCCESS":"ERROR"));

   return status;
}


/******************************************************************************
 * Function:      H2CAV_GetClockValue
 * Inputs:        decoder - Identifies the decoder.
 *                    clock_value - pointer to store the clock value
 * Ouputs:        clock_value
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will return the clock value.
 ******************************************************************************/
int H2CAV_GetClockValue(DEVICE_NO decoder,ClockValue *clock_value)
{
    int status=-1;

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Decoder    :%d",decoder);

    /* Get the current value of the clock */
    status = CLOCKSYNC_IOCTL(gClockSync[decoder].fd, CLOCK_SYNC_GET_VALUE, clock_value);
    if (status == -1)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"ioctl CLOCK_SYNC_GET_VALUE returned error. errno = %d", errno);
    }

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status :%d",status);
    return status;
}

/******************************************************************************
 * Function:      H2CAV_AttachClockSource
 * Inputs:         decoder - Identifies the decoder.
 *                    device_name - Device identifier
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will attach the clocksync to the device passed.
 ******************************************************************************/
int H2CAV_AttachClockSource(DEVICE_NO decoder, DeviceName *device_name,SHIM_CLOCKSYNC_SOURCE clock_sync_source, BOOLEAN ConfigurePCRMode,uint32_t JitterMode,BOOLEAN UserJitter )
{
    int status=OK;

    CLOCKSYNC_DBG(ALL_FEATURES, LOG_MILESTONE,
                    "Decoder  :%d, Devicename : %s clock_sync_source:%u",
                    decoder, device_name->name, clock_sync_source);

    status = CLOCKSYNC_IOCTL(gClockSync[decoder].fd, CLOCK_SYNC_SET_SOURCE, device_name);
    if (status == -1)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"ioctl CLOCK_SYNC_SET_SOURCE returned error. errno = %d",errno);
        status=NOT_OK;
    }
#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
    else
    {
        int ClockSyncEvents=0;

#ifdef SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT
        if (SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER==clock_sync_source)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG," Setting the clockfilter Alarm ");
            gClockSync[decoder].bIsClockFilterAlarmSet = TRUE;
            SHIM_PostToDecoderQueue(decoder,SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT/SHIM_TICKS_PER_MS);
        }
#endif /* SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT */
        gClockSync[decoder].bIsPrimed =FALSE;
        ClockSyncEvents =CLOCK_SYNC_EVENT_CLOCK_PRIMED;
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG," subscribing for clock Prime events :%l",OSTimeGet());
        ClockSyncSubscribeEvents( decoder, ClockSyncEvents);
    }
#endif /* SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING */

#if (SHIM_CONFIG_CDI_ISSUE==15)
        if (CLOCK_SYNC_CAP_V1 == gClockSync[decoder].ClockSyncCaps.version)
        {
          /*Note only when PCR is set as source PCRMODE setting is valid as per CDI Spec*/
            if(ConfigurePCRMode == TRUE)
            {
                 status = SHIM_ConfigPCRMode(decoder, JitterMode,UserJitter);
                 if(status != OK)
                 {
                     CLOCKSYNC_DBG(ALL_FEATURES, LOG_ERROR,"ConfigPCRMode FAILED clock_sync_source:%u",clock_sync_source);
                 }
            }
#ifdef CLOCK_SYNC_FEATURE_DECODER_LOCK_CONTROL /* issue19 onwards ..*/
	    if(gClockSync[decoder].bIsDecoderLockControl == TRUE && gClockSync[decoder].bEnableDecoderLock == TRUE )
           {
           #ifdef ENABLE_LP64_SUPPORT
		intptr_t decoder_lock;
		   #else
               int decoder_lock;
		   #endif
                decoder_lock = CLOCK_SYNC_DECODER_LOCK_ENABLED;
   		   status = CLOCKSYNC_IOCTL(gClockSync[decoder].fd, CLOCK_SYNC_DECODER_LOCK_CONTROL, (void*)decoder_lock);
		   if (status == -1)
		   {
		        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"ioctl CLOCK_SYNC_DECODER_LOCK_CONTROL returned error. errno = %d",errno);
		        status=NOT_OK;
		   }

           	   if (status == OK)
                {
                	gClockSync[decoder].bIsDecoderLockControlEnabled    = TRUE;
                }
           }
#endif
        }
        else
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"devno:%d PCR Mode is not supported in version 0x%x ",decoder,gClockSync[decoder].ClockSyncCaps.version);
        }
#endif /* (SHIM_CONFIG_CDI_ISSUE==15) */

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status :%s",((status==OK)?"SUCCESS":"ERROR"));
    return status;
}


/******************************************************************************
 * Function:      H2CAV_GetClockValue
 * Inputs:        decoder - Identifies the decoder.
 *                    clock_value - pointer to store the clock value
 * Ouputs:        clock_value
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will return the clock value.
 ******************************************************************************/
int SHIM_SetNRTTranscodeMode(int  clocksyncindex)
{
    int status=-1;
    int temp = 0;

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"clocksyncindex    :%d",clocksyncindex);

    /* Get the current value of the clock */
    status = CLOCKSYNC_IOCTL(gClockSync[clocksyncindex].fd, CLOCK_SYNC_SET_NRT_TRANSCODE_MODE,&temp);
    if (status == -1)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"ioctl CLOCK_SYNC_SET_NRT_TRANSCODE_MODE returned error. errno = %d", errno);
    }

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status :%d",status);
    return status;
}

SHIM_CLOCKSYNC_SOURCE SHIM_GetPreferredClockSyncSource(uint8_t clkSyncIndex)
{
    SHIM_CLOCKSYNC_SOURCE prefered_clock_sync_source = SHIM_CLOCKSYNC_SOURCE_INVALID;

    do
    {
        if (gClockSync[clkSyncIndex].prefered_clocksync_source !=SHIM_CLOCKSYNC_SOURCE_INVALID)
        {
            prefered_clock_sync_source = gClockSync[clkSyncIndex].prefered_clocksync_source;
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"alternative clocksource : %u ",gClockSync[clkSyncIndex].prefered_clocksync_source);
            break;
        }
        if (strstr(SHIM_CONFIG_ALTERNATIVE_CLOCKSOURCE,"AUDIO_DECODER") != NULL)
        {
            prefered_clock_sync_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
            gClockSync[clkSyncIndex].prefered_clocksync_source = SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER;
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Audio decoder is the alternative clocksource ");
            break;
        }
        if (strstr(SHIM_CONFIG_ALTERNATIVE_CLOCKSOURCE,"VIDEO_DECODER") != NULL)
        {
            prefered_clock_sync_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
            gClockSync[clkSyncIndex].prefered_clocksync_source = SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER;
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Video decoder is the alternative clocksource ");
            break;
        }
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"No preferred clock sync source set");
    }while (0);

    return prefered_clock_sync_source;
}


#ifdef SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT
void SHIM_UpdateClockSyncParams(DEVICE_NO vdemux_id, uint8_t clockSyncIndex)
{
    CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG," Updating ClockSync Params vdemux_id = %d, clockSyncIndex = %lu", vdemux_id,clockSyncIndex);

    gClockSync[clockSyncIndex].ClockFilterAlarmTag = clockSyncIndex;
    gClockSync[clockSyncIndex].DemuxId = vdemux_id;
}

HDI_STATUS SHIM_ClockPrimedEventNotReceivedHandler (uint8_t audioDecoder, uint8_t videoDecoder, uint8_t clkSyncIndex)
{
    HDI_STATUS HdiStatus = OK;

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"clkSyncIndex  :%d",clkSyncIndex);
    gClockSync[clkSyncIndex].bIsClockFilterAlarmSet = FALSE;

    HdiStatus= SHIM_ClockSync_SourceReAttach(audioDecoder, videoDecoder, clkSyncIndex, gClockSync[clkSyncIndex].DemuxId);
    if (HdiStatus != OK  )
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_WARNING,"SHIM_ClockSync_SourceReAttach is failed ");
    }
    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status :%s",((HdiStatus==OK)?"SUCCESS":"ERROR"));
    return HdiStatus;
}
#endif /* SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT */


/******************************************************************************
 * Function:      ClockSyncSubscribeEvents
 * Inputs:         int decoder
 *                    int ClockSyncEvents
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This api is for registering for clock primed event to the driver
 ******************************************************************************/
HDI_STATUS ClockSyncSubscribeEvents(int decoder, int ClockSyncEvents)
{
    HDI_STATUS retval=OK;
    int proxy_return = CDIP_NOT_OK;
    int clock_sync_events_temp = ClockSyncEvents;
    int prev_subscribed_events = gClockSync[decoder].SubscribedEvents;
    fp_DEVICE_EVENT_HANDLER ClockSyncEventsHd = CDI_PROXY_SHIM_ClockSync_EventHandler;

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Decoder  :%d ClockSyncEvents:%d ",decoder,ClockSyncEvents);


    /* Clear the events earlier received. So the fresh activate shall not re-activate the previous events */
    iCDIP_ResetEvent(gClockSync[decoder].fd,ClockSyncEvents);
#if 0
    /* CDI_PROXY will be polling the clock sync device and SHIM will register a callback with CDI_PROXY for events from clock sync */
    if(gClockSync[decoder].SubscribedEvents)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG," calling iCDIP_DeActivateMonitor ");
        if((proxy_return=iCDIP_DeActivateMonitor(gClockSync[decoder].fd))==CDIP_NOT_OK)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR," iCDIP_DeActivateMonitor failed  returned = %d ",proxy_return);
        }

        CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG," calling iCDIP_DeActivateMonitor ");
        if((proxy_return=iCDIP_RemoveDeviceMonitor(gClockSync[decoder].fd))==CDIP_NOT_OK)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR," iCDIP_RemoveDeviceMonitor failed  returned = %d ",proxy_return);
        }
    }
#endif

    clock_sync_events_temp |= gClockSync[decoder].SubscribedEvents;

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG," calling iCDIP_AddDeviceMonitor for events : %#x ",clock_sync_events_temp);

    proxy_return = iCDIP_AddDeviceMonitor (gClockSync[decoder].fd,
                                                    clock_sync_events_temp,NULL,0,ClockSyncEventsHd);

    if (CDIP_NOT_OK  == proxy_return)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR," iCDIP_AddDeviceMonitor failed  returned = %d ",proxy_return);
        return NOT_OK;
    }
    else
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG," calling iCDIP_ActivateMonitor  ");

        gClockSync[decoder].SubscribedEvents=clock_sync_events_temp;
        proxy_return= iCDIP_ActivateMonitor(gClockSync[decoder].fd);
        if (CDIP_NOT_OK  == proxy_return)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR," iCDIP_ActivateMonitor failed  returned = %d ",proxy_return);
            gClockSync[decoder].SubscribedEvents=prev_subscribed_events;
            retval= NOT_OK;
        }
        else
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"ClockSyncSubscribeEvents:iCDIP_ActivateMonitor Success \n");
        }
    }

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status :%s",((retval==OK)?"SUCCESS":"ERROR"));

    return retval;
}

/******************************************************************************
 * Function:      CDI_PROXY_SHIM_ClockSync_EventHandler
 * Inputs:         h_device - device handle.
 *                    p_user_data - any user data which was passed during registration
 *                    events - events returned by the device
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This is a registered call back function which is called by the cdi-proxy if there are
 *                    any events from the device.
 ******************************************************************************/
void CDI_PROXY_SHIM_ClockSync_EventHandler(int h_device, void * p_user_data, int events)
{
    UBYTE err;
    uint8_t clkSyncIndex = 0xFF;

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"h_device  :%d events:%d ",h_device,events);

    SHIM_FIND_CLOCKSYNC_INDEX_BY_CLOCKSYNC_FD(h_device, clkSyncIndex);

	CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "clkSyncIndex [%d] ",  clkSyncIndex);

    if (clkSyncIndex == 0xFF)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"clkSyncIndex not found!clocksync fd:%d", h_device);
        return;
    }

    OSSemPend(gClockSync[clkSyncIndex].sem,0,&err);
    if(err!=OS_NO_ERR)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"OSSemPend FAILED ");
        return ;
    }

    if(events == CLOCK_SYNC_EVENT_CLOCK_PRIMED)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Clock SYnc Prime event received at Ticks:%d",OSTimeGet());
#ifdef SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT
        if (gClockSync[clkSyncIndex].bIsClockFilterAlarmSet == TRUE)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Cancelling the Alarm");
            gClockSync[clkSyncIndex].bIsClockFilterAlarmSet = FALSE;
            SHIM_PostToDecoderQueue(clkSyncIndex,SHIM_INFINITE_TIMEOUT);
        }
#endif

#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
        gClockSync[clkSyncIndex].bIsPrimed =TRUE;
#endif

    /* BEGIN_IRIS_LIVE */
    /* PURPOSE: To post clock prime event to MW to control decoder start */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
        SHIM_PostClockPrimedToCore(clkSyncIndex);
#endif /* FEATURE_DAI_SDK || IRIS_LIVE */
    /* END_IRIS_LIVE */

        gClockSync[clkSyncIndex].SubscribedEvents &= (~CLOCK_SYNC_EVENT_CLOCK_PRIMED);
    }
    else if (CLOCK_SYNC_EVENT_VALUE_REACHED == events)
    {
        gClockSync[clkSyncIndex].SubscribedEvents &= (~CLOCK_SYNC_EVENT_VALUE_REACHED);
#ifdef SHIM_VBI_SUPPORT
        /* Notify the VBI Task */
        SHIM_NotifyCCForDisplay();
#endif /* #ifdef SHIM_VBI_SUPPORT */
    }
    OSSemPost(gClockSync[clkSyncIndex].sem);

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status :%s",((err==OK)?"SUCCESS":"ERROR"));

    return;
}


HDI_STATUS SHIM_SetClockSyncSetValue(int decoder, ClockValue *clock_value )
{
    HDI_STATUS status = OK;

    if (CLOCKSYNC_IOCTL(gClockSync[decoder].fd, CLOCK_SYNC_SET_EVENT_VALUE, clock_value) == -1)
    {
         status = NOT_OK;
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"ioctl CLOCK_SYNC_SET_EVENT_VALUE returned error. errno = %d", errno);
    }

    return status;
}

#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
/******************************************************************************
 * Function:      SHIM_ClockSyncSubscribeEvents
 * Inputs:         int decoder
 *
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This api is for registering for clock primed event to the driver
 ******************************************************************************/
HDI_STATUS SHIM_ClockSyncSubscribeEvents(int decoder)
{
    int ClockSyncEvents=0;
    UBYTE err;
    HDI_STATUS HdiStatus=OK;

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"Decoder  :%d",decoder);

    OSSemPend(gClockSync[decoder].sem,0,&err);

    if(err!=OS_NO_ERR)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"OSSemPend FAILED ");
        return NOT_OK ;
    }
    if (((gClockSync[decoder].SubscribedEvents & CLOCK_SYNC_EVENT_CLOCK_PRIMED) != 0) &&
        (gClockSync[decoder].bIsPrimed ==FALSE))
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"Already subscribed for the clock primed events");
    }
    else
    {

        OSSemPost(gClockSync[decoder].sem);

        ClockSyncEvents = CLOCK_SYNC_EVENT_CLOCK_PRIMED;
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"subscribing for clock sync events after trick mode");
        HdiStatus = ClockSyncSubscribeEvents( decoder,  ClockSyncEvents);
        OSSemPend(gClockSync[decoder].sem,0,&err);
        if (HdiStatus  == NOT_OK)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR," ClockSyncSubscribeEvents failed  returned = %d ",HdiStatus);
        }
        else
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG," ClockSyncSubscribeEvents success ");
            gClockSync[decoder].bIsPrimed =FALSE;
        }
    }
    OSSemPost(gClockSync[decoder].sem);

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status :%s",((HdiStatus==OK)?"SUCCESS":"ERROR"));

    return HdiStatus;
}

/******************************************************************************
 * Function:      SHIM_VideoDecoderNotify
 * Inputs:         int h_device
 *                    unsigned int ioctl_req
 * Ouputs:        None
 * Returns:       void
 *
 * Description:  This api is a callback from the cdiproxy when the video flush rate is done through
 * CDI proxy
 ******************************************************************************/
void SHIM_VideoDecoderNotify(int h_device, unsigned int ioctl_req)
{
    int err = OK;
    uint8_t clkSyncIndex = 0xFF;

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"videoDecoder Fd:%d ioctl_req:%d ",h_device,ioctl_req);

    SHIM_FIND_CLOCKSYNC_INDEX_BY_VIDEODECODER_FD(h_device, clkSyncIndex);

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"clkSyncIndex:%d",clkSyncIndex);

    if (clkSyncIndex == 0xFF)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"clkSyncIndex not found!videoDecoder fd:%d", h_device);
        return;
    }

    switch (ioctl_req)
    {
        case VIDEO_DECODER_FLUSH_RATE_BUFFER:
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Received notification for VIDEO_DECODER_FLUSH_RATE_BUFFER from CDI Proxy");
            SHIM_ClockSyncSubscribeEvents(clkSyncIndex);
            break;
        default:
            err =  NOT_OK;
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"Invalid ioctl requested\n");
            break;
    }

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"Status :%s",((err==OK)?"SUCCESS":"ERROR"));

    return;
}

/******************************************************************************
 * Function:      SHIM_IsClockSyncPrimed
 * Inputs:         void
 * Ouputs:        NONE
 * Returns:       bool
 *
 * Description:  This api is for sending the flag bIsPrimed to the user to know
 * if the clock is primed
 ******************************************************************************/
bool SHIM_IsClockSyncPrimed(DEVICE_NO clkSyncDevice)
{
    UBYTE err;
    bool Isprimed;

    OSSemPend(gClockSync[clkSyncDevice].sem,0,&err);
    if(err!=OS_NO_ERR)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"OSSemPend FAILED \n");
        return NOT_OK;
    }

    Isprimed = gClockSync[clkSyncDevice].bIsPrimed;
    CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"clkSyncDevice: %d, Clock Sync primed status :%d",clkSyncDevice, Isprimed);
    OSSemPost(gClockSync[clkSyncDevice].sem);
    return Isprimed;
}
#endif /* SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING */

#if (SHIM_CONFIG_CDI_ISSUE==15)

/******************************************************************************
 * Function:      SHIM_ConfigPCRMode
 * Inputs:         int pcrmode  , int devno
 * Ouputs:        NONE
 * Returns:       HDI_STATUS
 *
 * Description:  This api is for sending the flag bIsPrimed to the user to know
 * if the clock is primed
 ******************************************************************************/
HDI_STATUS SHIM_ConfigPCRMode( int devno,int pcrmode,BOOLEAN bUserJitter)
{
    HDI_STATUS hdistatus = OK;
    ClockSyncConfigurePCRMode pcrmodearg = { 0 };

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"devno :%d ioctl_req:%d ",devno,pcrmode);
    if (CLOCK_SYNC_CAP_V1 != gClockSync[devno].ClockSyncCaps.version)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"devno:%d Unsupported version 0x%x, returning FEATURE_NOT_SUPPORTED",devno,gClockSync[devno].ClockSyncCaps.version);
        return FEATURE_NOT_SUPPORTED;
    }

/* CAUTION: attached decoders should be stopped before changing the PCR */
    if(((ClockSyncCapsV1 *)gClockSync[devno].ClockSyncCaps.capability)->PCRModes & pcrmode)
    {
        if (pcrmode == CLOCK_SYNC_PCRMODE_BROADCAST_JITTER)
        {
            pcrmodearg.PCRMode = CLOCK_SYNC_PCRMODE_BROADCAST_JITTER;
            pcrmodearg.jitterTolerance = 0;
            if ( -1 != CLOCKSYNC_IOCTL(gClockSync[devno].fd,CLOCK_SYNC_CONFIGURE_PCR_MODE,&pcrmodearg) )
            {
                CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"devno:%d CLOCK_SYNC_CONFIGURE_PCR_MODE success for Broadcast jitter",devno);
            }
            else
            {
                CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"devno:%d CLOCK_SYNC_CONFIGURE_PCR_MODE failed for Broadcast jitter errno:%d",devno,errno);
                hdistatus = NOT_OK;
            }
        }
        else if (pcrmode == CLOCK_SYNC_PCRMODE_HIGH_JITTER)
        {
            pcrmodearg.PCRMode = CLOCK_SYNC_PCRMODE_HIGH_JITTER;
            if ( FALSE == bUserJitter )
            {
#ifndef SHIM_IP_UDP_MULTICAST
            pcrmodearg.jitterTolerance = ((ClockSyncCapsV1 *)gClockSync[devno].ClockSyncCaps.capability)->jitterToleranceMax;
#else
            pcrmodearg.jitterTolerance = (((ClockSyncCapsV1 *)gClockSync[devno].ClockSyncCaps.capability)->jitterToleranceMax)/2;
#endif /* SHIM_IP_UDP_MULTICAST */
            }
            else
            {
                pcrmodearg.jitterTolerance = gClockSync[devno].userjitter;
            }

            if (-1 != CLOCKSYNC_IOCTL(gClockSync[devno].fd,CLOCK_SYNC_CONFIGURE_PCR_MODE,&pcrmodearg) )
            {
                CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"devno:%d CLOCK_SYNC_CONFIGURE_PCR_MODE success for high jitter",devno);
            }
            else
            {
                CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"devno:%d CLOCK_SYNC_CONFIGURE_PCR_MODE failed for high jitter errno:%d",devno,errno);
                hdistatus = NOT_OK;
            }
        }
#ifdef CLOCK_SYNC_PCRMODE_PRIME_ONLY /* issue19 onwards ..*/
        else if (pcrmode == CLOCK_SYNC_PCRMODE_PRIME_ONLY)
        {
            pcrmodearg.PCRMode = CLOCK_SYNC_PCRMODE_PRIME_ONLY;
            pcrmodearg.jitterTolerance = 0; /* clock device needs to be free-running */
            if ( -1 != CLOCKSYNC_IOCTL(gClockSync[devno].fd,CLOCK_SYNC_CONFIGURE_PCR_MODE,&pcrmodearg) )
            {
                CLOCKSYNC_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"devno:%d CLOCK_SYNC_CONFIGURE_PCR_MODE success for Prime only",devno);
            }
            else
            {
                CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"devno:%d CLOCK_SYNC_CONFIGURE_PCR_MODE failed for Prime only errno:%d",devno,errno);
                hdistatus = NOT_OK;
            }
        }
#endif
        else
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"devno:%d Unsupported pcrmode:%d",devno,pcrmode);
            hdistatus = NOT_OK;
        }
    }
    else
    {
        CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"This pcrmode:%d is not supported / Invalid",devno,pcrmode);
        hdistatus = NOT_OK;

    }
    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"hdistatus:%d ",hdistatus);
    return hdistatus;
}
#endif /* (SHIM_CONFIG_CDI_ISSUE==15) */

HDI_STATUS SHIM_SetUserClockSyncJitterValue( int devno, uint32_t ClockJitter)
{
    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_ENTRY,"devno :%d clocksync_devno:%d ClockJitter:%d ",devno,gSHIMDecoderContext[devno].ClockSyncDeviceNr,ClockJitter);

    devno = gSHIMDecoderContext[devno].ClockSyncDeviceNr;
    gClockSync[devno].userjitter = ClockJitter;

    CLOCKSYNC_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"");

    return OK;
}

HDI_STATUS HDIEnableClockSyncDecoderLock(DEVICE_NO decoder)
{
    HDI_STATUS status = OK;
    uint8_t clkSourceIndex = 0xFF;

#ifdef CLOCK_SYNC_FEATURE_DECODER_LOCK_CONTROL /* issue19 onwards ..*/
    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"logical Decoder  :%d",decoder);

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid decoder id passed %d",
                                                                        (int)decoder);
        return PARAMETER_ERROR;
    }

    if(gClockSync[decoder].bIsDecoderLockControl == TRUE)
    {
    #ifdef ENABLE_LP64_SUPPORT
		intptr_t decoder_lock;
	#else
        int decoder_lock;
	#endif
        decoder_lock = CLOCK_SYNC_DECODER_LOCK_ENABLED;
        gClockSync[decoder].bEnableDecoderLock = TRUE;

        status = CLOCKSYNC_IOCTL(gClockSync[decoder].fd, CLOCK_SYNC_DECODER_LOCK_CONTROL, (void*)decoder_lock);
        if (status == -1)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"ioctl CLOCK_SYNC_DECODER_LOCK_CONTROL returned error. errno = %d",errno);
            status=NOT_OK;
        }

        if (status == OK)
        {
            gClockSync[decoder].bIsDecoderLockControlEnabled    = TRUE;
        }
    }
#endif
    return status;
}

HDI_STATUS HDIDisableClockSyncDecoderLock(DEVICE_NO decoder)
{
    HDI_STATUS status = OK;
    uint8_t clkSourceIndex = 0xFF;

#ifdef CLOCK_SYNC_FEATURE_DECODER_LOCK_CONTROL /* issue19 onwards ..*/
    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"logical Decoder  :%d",decoder);

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid decoder id passed %d",
                                                                        (int)decoder);
        return PARAMETER_ERROR;
    }

    if(gClockSync[decoder].bIsDecoderLockControl == TRUE)
    {
    #ifdef ENABLE_LP64_SUPPORT
        intptr_t decoder_lock;
	#else
		 int decoder_lock;
	#endif

        decoder_lock = CLOCK_SYNC_DECODER_LOCK_DISABLED;

        status = CLOCKSYNC_IOCTL(gClockSync[decoder].fd, CLOCK_SYNC_DECODER_LOCK_CONTROL, (void*)decoder_lock);
        if (status == -1)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,LOG_ERROR,"ioctl CLOCK_SYNC_DECODER_LOCK_CONTROL returned error. errno = %d",errno);
            status=NOT_OK;
        }

        if (status == OK)
        {
            gClockSync[decoder].bIsDecoderLockControlEnabled    = FALSE;
            gClockSync[decoder].bEnableDecoderLock = FALSE;
        }
    }
#endif
    return status;
}


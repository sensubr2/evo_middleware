/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  XtvLite level interface is an adaptation layer for NDS XTV system drivers testing.
  It provides a simple complication-free interface to the play/record drivers.
  and should be implemented by the platform manufacturer.

  Created by Shlomi Rosenberg Dec 2003
  ===========================================================================
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "xtvtypes.h"
#include "xtvlite.h"
#include "porting.h"
#include "type.h"
#include "harmonizer.h"
#include "hditype.h"
#include "hdidrive.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#include "hdifront.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "xtvfsapi.h"
/* #include "types.h" commented out, unused (Yanor) */
#include "ucos.h"
#include "device.h"
/* #include "rtos.h" */
#include "meta_def.h"
#include "ms.h"
#include "xtvhd.h"
#include "xhverifier.h"

#include <unistd.h>

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MODULE_VER  "1.0.0"
#ifdef DSS_PLATFORM
#define MODULE_NAME "DSS Xtvlite"
#else
#define MODULE_NAME "DVB Xtvlite"
#endif


#define TUNER_LOCK_TIMEOUT       5
#define TEST_POLARIZATION        VERTICAL
#define FREQUENCY                1000000
#define FEC_RATE                 FEC_2_3
#define MODULATION               QPSK_SPECT_NON_INV
#define SYMBOL_RATE              2750000

//#define XTV_Harm_trace           XTV_Harm_tracer
/*#define TUNE_MODE               DIRECTV_SATELLITE*/
#define DUMMY_STACK_SIZE         (1024)
#define DUMMY_TASK1_PRIORITY      (117)
#define DUMMY_TASK2_PRIORITY      (104)





/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */
static const char *HelloString = "@(#)"MODULE_NAME":"MODULE_VER" "__DATE__" " __TIME__;
/* static TAG g_fileTag[9] = {0}; */


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Frontend parameters */
static MODULATION_PARAMS    TestModulation  = { FREQUENCY , MODULATION };
static RATE_PARAMS          TestRate        = { (TAG)0 , SYMBOL_RATE, FEC_RATE };

#if 0
static MMAC_RTOS_TASK_ID         dummy_id1;
static MMAC_RTOS_TASK_ID         dummy_id2;
#endif

static ULONG DummyStack1[DUMMY_STACK_SIZE/4];

#define AUDIO_AVAILIBLE 0x01
#define VIDEO_AVAILIBLE 0x02
static  XUCHAR PlaybackAVFlags = 0, LiveAVFlags = 0;


/*****************************************************************************\
  \Local Function prototypes
\*****************************************************************************/
void Task1(void *Dummy);
/*****************************************************************************\
  \public Function implementation
\*****************************************************************************/
extern void XTV_Harm_trace(const char *format,...);


void Task1(void *Dummy)
{
   unsigned long count=0;
   while(1)
   {
       sleep(100000);
       XTV_Harm_trace("DUMMY TASK1 running...%d\n\r",count++);
   }
}

#if 0
void Task2(void *Dummy)
{
   unsigned long count=0;
   while(1)
   {
         MMAC_RTOS_Sleep(100);
         XTV_Harm_trace("\n\rTASK(%d) running...%d",DUMMY_TASK2_PRIORITY,count++);
   }
}
#endif

OS_EVENT *driver_sync_sem;
extern void XDEBUG_Init(void);
extern void XDEBUG_Start(void);
int XTVLITE_main (void);
XSTATUS XHddLowSetPowerState(int driveno, XTV_POWER_STATE powerState);

int XTVLITE_main (void)
{
    HDI_STATUS      hdiStat;
    ULONG           self_test_result;
    OS_STATUS status;

    OSSysInit();
    OSInit();

    driver_sync_sem = OSSemCreate(1);

    XDEBUG_Init();
    XDEBUG_Start();   

#ifdef HDISHIM_USED
    /* FIXME !!! - Needs to be removed when XTVFS call this at bootup */
	if(XHddLowSetPowerState(0, E_XTV_POWER_STATE_ON) != XTVFS_SUCCEED)
	{
		XTV_Harm_trace("\n\r XHddLowSetPowerState failed\n");
	}

    /* In case of CDI drivers, which use HDISHIM & MEDIASTREAMER,
       the XTVFSInit() needs to be done before MS_Init() which is done in
       HDIInit() call in Shim. */
    if(XTVFS_Init() != XTVFS_SUCCEED)
    {
    	XTV_Harm_trace("\n\r XTVFS_Init failed\n");
    }

#endif
    hdiStat=HDIInit( &self_test_result );
    if (hdiStat != OK)
    {
        XTV_Harm_trace("\n\r...HDIInit failed (status = %d) \n\r", hdiStat);
    }

    XTV_Harm_trace("MetaInit!!!\n");
    printf("ok is %d\n", XSTATUS_OK);
    XSTATUS mystat = MetaInit(META_MESSAGE_DEBUG);
    printf("mystat is %d\n", mystat);
    if (mystat != XSTATUS_OK)
    {
	XTV_Harm_trace("MetaInit failed!!!");
	return X_ERROR;
    }
    
    if (XH_CaServiceInit() != XSTATUS_OK)
    {
        XTV_Harm_trace("XH_CaServiceInit failed!!!");
	return X_ERROR;
    }
    
#if 0
    xstatus = HARMONIZER_Init(0);
    if (xstatus != XSTATUS_OK)
    {
        XTV_Harm_trace("\n\r...HARMONIZER_Init faield(status = %d) \n\r", xstatus);
        
    }
#endif

    status = OSAddTask(Task1, 254, DummyStack1, DUMMY_STACK_SIZE);
    if (status != OK)
    {
        XTV_Harm_trace("\n\r...Failed to create DummyTask \n\r");
    }
    

    /* OSStart(); */

    return 0;
}

/*===========================================================================*/
XL_STATUS XL_Init ( void )
{
#if 0
    if(MMAC_RTOS_OK !=  MMAC_RTOS_TaskCreate ( Task1,
                                             NULL,
                                             (MMAC_RTOS_TASK_STACK) DummyStack1,
                                             DUMMY_STACK_SIZE,
                                             DUMMY_TASK1_PRIORITY,
                                             &dummy_id1,
                                             (MMAC_BOOL)FALSE ) )

   {
      XTV_Harm_tracer("\n\r...Failed to create DummyTask \n\r");
   }
#endif
#if 0   
/*    XTV_Harm_tracer("\n\r...DummyTask created \n\r");
    if(MMAC_RTOS_OK !=  MMAC_RTOS_TaskCreate ( Task2,
                                             NULL,
                                             (MMAC_RTOS_TASK_STACK) DummyStack2,
                                             DUMMY_STACK_SIZE,
                                             DUMMY_TASK2_PRIORITY,
                                             &dummy_id2,
                                             (MMAC_BOOL)FALSE ) )

   {
      XTV_Harm_tracer("\n\r...Failed to create DummyTask \n\r");
   }
    XTV_Harm_tracer("\n\r...DummyTask created \n\r");
  */  
     #endif
    return XL_OK;
}


/*===========================================================================*/
XL_STATUS XL_RecordOpen(    XCONNECTION         xCon,
                            XULONG              tuner,
                            XUCHAR              *fileName,
                            XULONG              *fileTag,
                            XULONG              demux,
							XUSHORT				numPids,
							XL_PID				*xlPidList,
							XBOOL				isAppend )
{
    SAT_LOCK_STATUS lockStat = SAT_FRONT_END_NOT_LOCKED;
    TAG             lockTag;
    ESDESC          pids[XL_MAX_PIDS];
	XUCHAR			dirName[100];
	XUCHAR			*dirEnd;
    int             pidCount = 0;
    XULONG          timeOut = 0;
	FILE_OPEN_MODE	openMode;
    XL_STREAM_CONFIG stream_config;
    RF_FRONT_ENDS front_end;    
     PRODUCER_DEV_TYPE prod_type;    
#if defined(SAT_FRONTEND_SUPPORTED)
	front_end = SATELLITE;
	prod_type = PDT_SATFRONTEND;
#elif defined(CABLE_FRONTEND_SUPPORTED)
	CABLE_LOCK_STATUS cable_lock_state = CABLE_FRONT_END_NOT_LOCKED;
	DVB_CABLE_PARAMS cable_p;
	front_end = CABLE;
	prod_type = PDT_CABLEFRONTEND;
#endif

    XTV_Harm_trace("XL_RecordOpen(xCon=%d,tuner=%d,fileName=\"%s\",demux=%d).\n", xCon, tuner, fileName, demux);
    XTV_Harm_trace("XL_RecordOpen(FREQ = %d, SR = %d, FEC = %d).\n",TestModulation.frequency,TestRate.symbol_rate,TestRate.code_rate);

	strcpy(dirName, fileName);
	dirEnd = strrchr(dirName, '\\');
	*dirEnd = '\0';

    XTV_Harm_trace("going to MkDir %s\n", dirName);
    XTVFSSTATUS res = XTVFS_MkDir(dirName);
    if (res != XTVFS_SUCCEED && res != XTVFS_E_EXIST)
	return XL_ERROR;

    /* Configure a tuner, and assosiate to the xCon */
    if( HDIActivateRfFrontEndXt( xCon, front_end, tuner ) != OK ) {
        XTV_Harm_trace("XL_RecordOpen: HDIActivateRfFrontEndXt(xCon=%d, STELLITE, tuner=%d) failed!\n", xCon, tuner );
        return XL_ERROR;
    }

    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XTV_Harm_trace("XL_RecordOpen: HARMONIZER_GetXConStreamConfig failed! %s\n");    
        return XL_ERROR;
    }
    else
    {
#if defined(SAT_FRONTEND_SUPPORTED)
        TestModulation.frequency = stream_config.tuningConfig.frequency;
        TestModulation.modulation = QPSK_SPECT_NON_INV;
        TestRate.code_rate = stream_config.tuningConfig.FEC;
        TestRate.symbol_rate = stream_config.tuningConfig.symbol_rate;
        TestRate.rate_params_index = (TAG)0;
        
        XTV_Harm_trace("XL_RecordOpen: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %d \n \
                                                                        videoCoding = %d \n \
                                                                        audioCoding = %d \n \
                                                                        Transport = %d \n", 
                                                                        xCon, 
                                                                        stream_config.tuningConfig.frequency,
                                                                        stream_config.tuningConfig.symbol_rate,
                                                                        stream_config.tuningConfig.polarity,
                                                                        stream_config.tuningConfig.FEC,
                                                                        stream_config.videoCoding,
                                                                        stream_config.audioCoding,
                                                                        stream_config.transport);    
#elif defined(CABLE_FRONTEND_SUPPORTED)
	TestCableParams.frequency = stream_config.tuningConfig.frequency;
	TestCableParams.symbol_rate = stream_config.tuningConfig.symbol_rate;
	TestCableParams.code_rate = stream_config.tuningConfig.FEC;	

#endif                                                                        
    }
#if defined(SAT_FRONTEND_SUPPORTED)

    /* Lock the tuner according to the tuning parameters */
    if( HDISetLnbPolarisationXt( front_end, tuner, TEST_POLARIZATION ) != OK ) {
        XTV_Harm_trace("XL_RecordOpen: HDISetLnbPolarisationXt(tuner=%d, pol=%s) failed! \n", tuner, TEST_POLARIZATION == HORIZONTAL ? "HOR" : "VERT");
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Lock the tuner according to the tuning parameters */
    if( HDIRequestSatLockXt( tuner, &TestModulation, &TestRate ) != OK )  {
        XTV_Harm_trace("XL_RecordOpen: HDIRequestSatLockXt(tuner=%d, freq=%d) failed! \n", tuner, TestModulation.frequency );
        HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
        return XL_ERROR;
    }

    /* Wait for a tuner Lock */
    XTV_Harm_trace("XL_RecordOpen: Locking to tuner %d...\n", tuner );
    while ((lockStat != SAT_FRONT_END_LOCKED) && (timeOut < TUNER_LOCK_TIMEOUT) ) {
        NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
        if( HDIRequestSatStatusXt ( tuner, &lockStat, &lockTag ) != OK ) {
            XTV_Harm_trace("XL_RecordOpen: HDIRequestSatStatusXt(tuner=%d) failed! %s\n", tuner );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }
        timeOut++;
    }
#elif defined(CABLE_FRONTEND_SUPPORTED)
    /* Lock the tuner according to the tuning parameters */
    if( HDIRequestCableLockXt( tuner, &TestCableParams) != OK )  {
        XTV_Harm_trace("XL_RecordOpen: HDIRequestCableLockXt(tuner=%d, freq=%d) failed!\n", tuner, TestCableParams.frequency );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Wait for a tuner Lock */
    XTV_Harm_trace("XL_RecordOpen: Locking to tuner %d...\n", tuner );
    while ((cable_lock_state != CABLE_FRONT_END_LOCKED) && (timeOut < TUNER_LOCK_TIMEOUT) ) {
        NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
        if( HDIRequestCableStatusXt ( tuner, &cable_lock_state, &cable_p ) != OK ) {
            XTV_Harm_trace("XL_RecordOpen: HDIRequestSatStatusXt(tuner=%d) failed! %s\n", tuner );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }
        timeOut++;
    }


    
#endif
    if (timeOut >= TUNER_LOCK_TIMEOUT) {
        XTV_Harm_trace("XL_RecordOpen: Tuner lock timeout !!! (tuner=%d)\n", tuner );
        XTV_Harm_trace("XL_RecordOpen: Tuner %d is NOT LOCKED\n", tuner );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }
    XTV_Harm_trace("XL_RecordOpen: Tuner %d is LOCKED\n", tuner );

    /* Normally the producer and consumer are configured before the demux is routed.
     However, when recording, the file is not opened until after the call to HDIDemuxRoutXt.
     This allows the file to be opened and closed without destroying the Xconnection
     when a loss of signal occurs. */
    if( HDIDemuxRouteXt( demux, xCon, prod_type, tuner, CDT_FILE, 0) != OK ) {
        XTV_Harm_trace("XL_RecordOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,tuner=%d,fileTag=%d) failed!\n", demux, xCon, tuner, xCon);
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );

	/* error - Filetag is not init */
        HDICloseFileXt( (TAG)xCon );
        return XL_ERROR;
    }

    /* Now we open the recording */
	openMode = (isAppend)? FILE_LINEAR_APPEND : FILE_LINEAR_NEW;
    XTV_Harm_trace("XL_RecordOpen: HDIOpenRecordXt(xCon=%d, fileName=\"%s openMode=%d\") \n", xCon, fileName, openMode);
    if( HDIOpenRecordXt( xCon, fileName, openMode, (TAG*)&xCon ) != OK ) {
        XTV_Harm_trace("XL_RecordOpen: HDIOpenRecordXt(xCon=%d, fileName=\"%s\") failed!\n", xCon, fileName );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        HDIDemuxUnrouteXt( demux );
        return XL_ERROR;
    }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)xCon;
    XTV_Harm_trace("XL_RecordOpen: Set FileTag: %d\n",*fileTag);

    /* And finally set the pids for this recording */
	for( pidCount = 0; pidCount < numPids; pidCount++) {
		/* Pid */
        pids[pidCount].es_pid = xlPidList[pidCount].pid;
		/* Pid Type */
		switch(xlPidList[pidCount].pidType) {
			case XL_PID_TYPE_VIDEO :
                if((stream_config.videoCoding == XL_ENCODING_MPEG4_HD) || 
                   (stream_config.videoCoding == XL_ENCODING_MPEG4_SD))
                {
                    pids[pidCount].type    = ESD_VIDEO_MPEG4;
                }
                else
                {
                    pids[pidCount].type    = ESD_VIDEO;
                }
				break;
			case XL_PID_TYPE_AUDIO :
                if((stream_config.audioCoding == XL_ENCODING_MPEG4_HD) || 
                   (stream_config.audioCoding == XL_ENCODING_MPEG4_SD))
                {
//                    pids[pidCount].type = ESD_AUDIO;
                     pids[pidCount].type    = ESD_AUDIO_MPEG4;
                }
                else
                {
                    pids[pidCount].type = ESD_AUDIO;
                }
				break;
			case XL_PID_TYPE_PCR :
				pids[pidCount].type = ESD_PCR;
				break;
			case XL_PID_TYPE_DATA :
				pids[pidCount].type = ESD_DSMCC_OBJ_CAROUSEL;
				break;
		}
		XTV_Harm_trace("HDISetConsumerPidsXt: pid[%d] = %d Type =%d \n", pidCount, pids[pidCount].es_pid,pids[pidCount].type);
    }

    /* All this PIDS are set in a single call to HDISetConsumerPidsXt. This is
     * different to a Live or Playback XConnection when each PID is set with
     * individual calls to HDISetConsumerPidsXt.                                 */
    if( HDISetConsumerPidsXt( demux, pidCount, pids ) != OK )  {
        XTV_Harm_trace("XL_RecordOpen: HDISetConsumerPidsXt(demux=%d, pidCount=%d) failed! %s\n", demux, pidCount );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        HDICloseFileXt( (TAG)xCon );
        HDIDemuxUnrouteXt( demux );
        return XL_ERROR;
    }

    return XSTATUS_OK;
}

/*===========================================================================*/
XL_STATUS XL_RecordClose(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    RF_FRONT_ENDS front_end;
#if defined(SAT_FRONTEND_SUPPORTED)
	front_end = SATELLITE;
#elif defined(CABLE_FRONTEND_SUPPORTED)
	front_end = CABLE;
#endif

    XTV_Harm_trace("XL_RecordClose(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_RecordClose: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return X_ERROR;
    }
    XTV_Harm_trace("XL_RecordClose: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d\n",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XTV_Harm_trace("XL_RecordClose: FileTag:%d\n",xCon);



    /* Deactivate the tuner we recorded from */
    if( HDIDeactivateRfFrontEndXt( xCon, front_end, producer ) != OK ) {
        XTV_Harm_trace("XL_RecordClose: HDIDeactivateRfFrontEndXt(xCon=%d, tuner=%d) failed!\n", xCon, producer );
        return XL_ERROR;
    }

    /* Close the recorded file */
    if( HDICloseFileXt( (TAG)xCon ) != OK ) {
        XTV_Harm_trace("XL_RecordClose: HDICloseFileXt(fileTag=%d) failed! %s\n", xCon );
        return XL_ERROR;
    }

    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XTV_Harm_trace("XL_RecordClose: HDIDemuxUnrouteXt(demux=%d) failed!\n", demux );
        return XL_ERROR;
    }

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_RecordStart(XCONNECTION xCon)
{
    HDI_STATUS          hdiStat;
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_RecordStart(xCon=%d).\n", xCon);

    hdiStat = COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer );
    if( hdiStat != OK ) {
        XTV_Harm_trace("XL_RecordStart: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    XTV_Harm_trace("XL_RecordStart: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d\n",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XTV_Harm_trace("XL_RecordStart: FileTag:%d\n",xCon);

    hdiStat = HDIStartRecordXt( (TAG)xCon );
    if( hdiStat != OK ) {
        XTV_Harm_trace("XL_RecordStart: HDIStartRecordXt(fileTag=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_RecordStop(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_RecordStop(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK )  {
        XTV_Harm_trace("XL_RecordStop: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return X_ERROR;
    }
    XTV_Harm_trace("XL_RecordStop: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d\n",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XTV_Harm_trace("XL_RecordStop: FileTag:%d\n",xCon);

    
    /* Stop the recording */
    if( HDIStopRecordXt( (TAG)xCon ) != OK ) {
        XTV_Harm_trace("XL_RecordStop: HDIRecordStopXt(fileTag=%d) failed!\n", xCon );
        return X_ERROR;
    }

    return XL_OK;
}

/*===========================================================================*/

XL_STATUS XL_PlayOpen(  XCONNECTION             xCon,
                        XUCHAR                  *fileName,
                        XULONG                  *fileTag,
                        XULONG                  decoder,
                        XULONG                  demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList)
{
    ESDESC	pids[1];
	int		i;
    XL_STREAM_CONFIG stream_config;

    //XTV_Harm_tracer("XL_PlayOpen(xCon=%d,fileName=\"%s\",decoder=%d,demux=%d).\n", xCon, fileName, decoder, demux);

    if (HDISetOperatingMode (NORMAL_MODE) != OK )
      {
      XTV_Harm_trace("\rXL_PlayOpen: HDISetOperatingMode failed!\n");
	  return XL_ERROR;
      }

    /* First we open the playback */
    if( HDIOpenPlayXt( xCon, fileName, (TAG*)&xCon ) != OK ) {
        XTV_Harm_trace("XL_PlayOpen: HDIOpenPlayXt(xCon=%d, fileName=\"%s\") failed!\n", xCon, fileName );
        return XL_ERROR;
    }

	if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XTV_Harm_trace("XL_PlayOpen: HARMONIZER_GetXConStreamConfig failed! %s\n");    
        return XL_ERROR;
    }
    else
    {
        TestModulation.frequency = stream_config.tuningConfig.frequency;
        TestModulation.modulation = QPSK_SPECT_NON_INV;
        TestRate.code_rate = stream_config.tuningConfig.FEC;
        TestRate.symbol_rate = stream_config.tuningConfig.symbol_rate;
        TestRate.rate_params_index = (TAG)0;
        
        XTV_Harm_trace("XL_PlayOpen: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %d \n \
                                                                        videoCoding = %d \n \
                                                                        audioCoding = %d \n \
                                                                        Transport = %d \n", 
                                                                        xCon, 
                                                                        stream_config.tuningConfig.frequency,
                                                                        stream_config.tuningConfig.symbol_rate,
                                                                        stream_config.tuningConfig.polarity,
                                                                        stream_config.tuningConfig.FEC,
                                                                        stream_config.videoCoding,
                                                                        stream_config.audioCoding,
                                                                        stream_config.transport);    
    } 

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)xCon;
    XTV_Harm_trace("XL_PlayOpen: Set FileTag: old=%d\n",*fileTag);
    
    /* Enable the decoder and assosiate it to the xConnection */
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XTV_Harm_trace("XL_PlayOpen: HDIEnableDecoderXt(xConn=%d, decoder=%d) failed!\n", xCon, decoder );
        HDICloseFileXt( (TAG)xCon );
        return XL_ERROR;
    }

    /* Now after both source (tuner), and destination (file) are opened
     * we route the demux */
    if( HDIDemuxRouteXt( demux, xCon, PDT_FILE, 0, CDT_DECODER, decoder) != OK ) {
        XTV_Harm_trace("XL_PlayOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,fileTag=%d,decoder=%d) failed!\n", demux, xCon, xCon, decoder );
        HDICloseFileXt( (TAG)xCon );
        HDIDisableDecoderXt( decoder );
        return XL_ERROR;
    }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)xCon;
    XTV_Harm_trace("XL_PlayOpen: Set FileTag: new=%d\n",*fileTag);
    

     /* And finally set the pids for this playback */
    PlaybackAVFlags = 0;
   /* And finally set the pids for this playback */
	for( i = 0; i < numPids; i++) {
		/* Pid */
        pids[0].es_pid = xlPidList[i].pid;
		/* Pid Type */
		switch(xlPidList[i].pidType) {
			case XL_PID_TYPE_VIDEO :
                if((stream_config.videoCoding == XL_ENCODING_MPEG4_HD) || 
                   (stream_config.videoCoding == XL_ENCODING_MPEG4_SD))
                {
                    pids[0].type    = ESD_VIDEO_MPEG4;
                }
                else
                {
                    pids[0].type    = ESD_VIDEO;
                }
                PlaybackAVFlags |= VIDEO_AVAILIBLE;
				break;
			case XL_PID_TYPE_AUDIO :
                if((stream_config.audioCoding == XL_ENCODING_MPEG4_HD) || 
                   (stream_config.audioCoding == XL_ENCODING_MPEG4_SD))
                {
                    pids[0].type    = ESD_AUDIO_MPEG4;
                }
                else
                {
                    pids[0].type = ESD_AUDIO;
                }
                PlaybackAVFlags |= AUDIO_AVAILIBLE;
				break;
			case XL_PID_TYPE_PCR :
				pids[0].type = ESD_PCR;
				break;
			case XL_PID_TYPE_DATA :
				pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
				break;
		}
		
        if( HDISetConsumerPidsXt( demux, 1, pids ) != OK ) {
            XTV_Harm_trace("XL_PlayOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d) for failed!\n", demux, pids[0].es_pid );
            return XL_ERROR;
        }
	}

    /* Set initial speed */
    if ( HDISetPlaySpeedXt( (TAG)xCon, (XLONG)1000 ) != OK) {
        XTV_Harm_trace("XL_PlayOpen: HDISetPlaySpeedXt(fileTag=%d,speed=%d) failed!\n", xCon, 1000 );
        return XL_ERROR;
    }
#ifdef PACE_ONLY    
	if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) {
	        XTV_Harm_trace("XL_PlayOpen: HDISetAVRoutingMode failed!\n" );
       	 return XL_ERROR;
	}
#endif	
    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayClose(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_PlayClose(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_PlayClose: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    XTV_Harm_trace("XL_PlayClose: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d\n",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XTV_Harm_trace("XL_PlayClose: FileTag:%d\n",xCon);

    /* Close the recorded file */
    if( HDICloseFileXt( (TAG)xCon ) != OK ) {
        XTV_Harm_trace("XL_PlayClose: HDICloseFileXt(fileTag=%d) failed!\n", xCon );
        return X_ERROR;
    }

    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XTV_Harm_trace("XL_PlayClose: HDIDemuxUnrouteXt(demux=%d) failed!\n", demux );
        return X_ERROR;
    }

    /* Disable the decoder we we used for playback */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XTV_Harm_trace("XL_PlayClose: HDIDisableDecoderXt(decoder=%d) failed!\n", consumer );
        return X_ERROR;
    }

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayStart(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_PlayStart(xCon=%d).\n", xCon);
    

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_PlayStart: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }
    XTV_Harm_trace("XL_PlayStart: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d\n",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XTV_Harm_trace("XL_PlayStart: FileTag:%d\n",xCon);

    if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
        XTV_Harm_trace("XL_PlayStart: HDISetIEC958AudioSourceXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
    }


    /* Normally the system would wait for an OK from CA point of view
     * before starting audio and video */

    /* Start streaming Video to the decoder */
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
   	 if( HDIStartVideoXt( consumer ) != OK ) {
         XTV_Harm_trace("XL_PlayStart: HDIStartVideoXt(decoder=%d) failed!\n", consumer );
         return XL_ERROR;
       }
    }

    /* Start streaming Audio to the decoder */
    /* Start streaming Audio to the decoder */
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
    if( HDIStartAudioXt( consumer ) != OK ) {
        XTV_Harm_trace("XL_PlayStart: HDIStartAudioXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
    }

	if( HDIEnableSyncs(TRUE))
	{
		XTV_Harm_trace("XL_PlayStart: XL_LiveStart: HDIEnableSyncs(decoder=%d) failed!\n", consumer );
	}

	if( HDISetAudioMute(FALSE))
	{
		XTV_Harm_trace("XL_PlayStart: HDISetAudioMute(decoder=%d) failed!\n", consumer );
	}
    }

    /* Start the playback */
    if( HDIStartPlayXt( (TAG)xCon ) != OK ) {
        XTV_Harm_trace("XL_PlayStart: HDIStartPlayXt(fileTag=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
	if( HDIEnableVideoXt(consumer, TRUE))
	{
		XTV_Harm_trace("XL_PlayStart: HDIEnableVideoXt(decoder=%d) failed!\n", consumer );
	}

	if( HDIEnableVideoPlaneXt(consumer, TRUE))
	{
		XTV_Harm_trace("XL_PlayStart: HDIEnableVideoPlaneXt(decoder=%d) failed!\n", consumer );
	}
    }

   

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayStop(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_PlayStop(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_PlayStop: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    XTV_Harm_trace("XL_PlayStop: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d\n",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XTV_Harm_trace("XL_PlayStop: FileTag:%d\n",xCon);

    /* Stop decoding video */
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
     if( HDIStopVideoXt( consumer, FZ_BLACK ) != OK ) {
        XTV_Harm_trace("XL_PlayStop: HDIStopVideoXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
     }
    }

    /* Stop decoding audio */
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
     if( HDIStopAudioXt( consumer ) != OK ) {
        XTV_Harm_trace("XL_PlayStop: HDIStopAudioXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
     }
    }

    /* Stop playback */
    if( HDIStopPlayXt( (TAG)xCon ) != OK ) {
        XTV_Harm_trace("XL_PlayStop: HDIStopPlayXt(fileTag=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlaySetPosition(   XCONNECTION     xCon,
                                XLONG          position,
                                XL_SEEK_MODE    seekMode)
{
    HDI_STATUS          hdiStat;
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    OFFSET_TYPE 	offset_type = FILE_START;

    XTV_Harm_trace("XL_PlaySetPosition(xCon=%d,position=%d,seekMode=%d).\n", xCon, position, seekMode);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_PlaySetPosition: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    switch (seekMode) {
    case XL_SEEK_START :
		offset_type = FILE_START;
		break;
    case XL_SEEK_CURRENT :
		offset_type = FILE_CURRENT;
        break;
    case XL_SEEK_END :
		offset_type = FILE_END ;
        break;
    } /* switch */

	/* costa */
    hdiStat = HDISetPlayPositionXt( (TAG)xCon, offset_type, position );

    /* seekMode should be Begin, End, or Current */
    if(hdiStat  != OK ) {
        XTV_Harm_trace("XL_PlaySetPosition: HDISetPlayPositionXt(fileTag=%d, mode=%d, position=%d) failed!\n",
                       producer, seekMode, position );
        return XL_ERROR;
    }

    return XSTATUS_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayGetPosition(   XCONNECTION     xCon,
                                XLONG          *position)
{
    HDI_STATUS          hdiStat;
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_PlayGetPosition(xCon=%d,position=%d).\n", xCon, position);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_PlaySetPosition: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

	/* costa */
    hdiStat = HDIGetPlayPositionXt( (TAG)xCon, position );

    /* seekMode should be Begin, End, or Current */
    if(hdiStat  != OK ) {
        XTV_Harm_trace("XL_PlayGetPosition: HDIGetPlayPositionXt(fileTag=%d, position=%d) failed!\n",
                       producer, position );
        return XL_ERROR;
    }

    return XSTATUS_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlaySetSpeed(  XCONNECTION     xCon,
                            XLONG          speed)
{
    HDI_STATUS          hdiStat;
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_PlaySetSpeed(xCon=%d,speed=%d).\n", xCon, speed);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_PlaySetSpeed: COREResolveXconnectionXt(xConn=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    hdiStat = HDISetPlaySpeedXt( (TAG)xCon, speed );

    if( hdiStat != OK ) {
        XTV_Harm_trace("XL_PlaySetSpeed: HDISetPlaySpeedXt(fileTag=%d, speed=%d) failed!\n", producer, speed );
        return XL_ERROR;
    }

    return XL_OK;
}

XL_STATUS XL_LiveOpen(  XCONNECTION     xCon,
                        XULONG          tuner,
                        XULONG          decoder,
                        XULONG          demux,
					    XUSHORT			numPids,
                        XL_PID			*xlPidList)
{
    ESDESC          pids[XL_MAX_PIDS];
    int             pidCount;
    XULONG          timeOut = 0;
    SAT_LOCK_STATUS lockStat = SAT_FRONT_END_NOT_LOCKED;
    TAG             lockTag;
    XL_STREAM_CONFIG stream_config;
    RF_FRONT_ENDS front_end;
    PRODUCER_DEV_TYPE prod_type;    
#if defined(SAT_FRONTEND_SUPPORTED)
	front_end = SATELLITE;
	prod_type = PDT_SATFRONTEND;
#elif defined(CABLE_FRONTEND_SUPPORTED)
	CABLE_LOCK_STATUS cable_lock_state = CABLE_FRONT_END_NOT_LOCKED;
	DVB_CABLE_PARAMS cable_p;
	front_end = CABLE;
	prod_type = PDT_CABLEFRONTEND;
#endif
    
    XTV_Harm_trace("XL_LiveOpen(xCon=%d,tuner=%d,decoder=%d,demux=%d).\n", xCon, tuner, decoder, demux);

    /* Operating Mode needs to be set for LIVE as well - 
       Otherwise, No Audio */
    if (HDISetOperatingMode (NORMAL_MODE) != OK )
    {
      XTV_Harm_trace("\rXL_LiveOpen: HDISetOperatingMode failed!\n");
      return XL_ERROR;
    }

    /* Configure a tuner, and assosiate to the xCon */
    if( HDIActivateRfFrontEndXt( xCon, front_end, tuner ) != OK ) {
        XTV_Harm_trace("XL_LiveOpen: HDIActivateRfFrontEndXt(xCon=%d, tuner=%d) failed!\n", xCon, tuner );
        return XL_ERROR;
    }

    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XTV_Harm_trace("XL_LiveOpen: HARMONIZER_GetXConStreamConfig failed! %s\n");    
        return XL_ERROR;
    }
    else
    {
#if defined(SAT_FRONTEND_SUPPORTED)
        TestModulation.frequency = stream_config.tuningConfig.frequency;
        TestModulation.modulation = QPSK_SPECT_NON_INV;
        TestRate.code_rate = stream_config.tuningConfig.FEC;
        TestRate.symbol_rate = stream_config.tuningConfig.symbol_rate;
        TestRate.rate_params_index = (TAG)0;
        
        XTV_Harm_trace("XL_LiveOpen: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %u \n \
                                                                        videoCoding = %u \n \
                                                                        audioCoding = %u \n \
                                                                        Transport = %u \n", 
                                                                        xCon, 
                                                                        stream_config.tuningConfig.frequency,
                                                                        stream_config.tuningConfig.symbol_rate,
                                                                        stream_config.tuningConfig.polarity,
                                                                        stream_config.tuningConfig.FEC,
                                                                        stream_config.videoCoding,
                                                                        stream_config.audioCoding,
                                                                        stream_config.transport);    
#elif defined(CABLE_FRONTEND_SUPPORTED)
	TestCableParams.frequency = stream_config.tuningConfig.frequency;
	TestCableParams.symbol_rate = stream_config.tuningConfig.symbol_rate;
	TestCableParams.code_rate = stream_config.tuningConfig.FEC;	

#endif
    } 
  #if defined(SAT_FRONTEND_SUPPORTED)

    /* Lock the tuner according to the tuning parameters */
    if( HDISetLnbPolarisationXt( front_end, tuner, TEST_POLARIZATION ) != OK ) {
        XTV_Harm_trace("XL_LiveOpen: HDISetLnbPolarisationXt(tuner=%d, pol=%s) failed! \n", tuner, TEST_POLARIZATION == HORIZONTAL ? "HOR" : "VERT");
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }
    
    /* Lock the tuner according to the tuning parameters */
    if( HDIRequestSatLockXt( tuner, &TestModulation, &TestRate ) != OK )  {
        XTV_Harm_trace("XL_LiveOpen: HDIRequestSatLockXt(tuner=%d, freq=%d) failed!\n", tuner, TestModulation.frequency );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Wait for a tuner Lock */
    XTV_Harm_trace("XL_LiveOpen: Locking to tuner %d...\n", tuner );
    while ((lockStat != SAT_FRONT_END_LOCKED) && (timeOut < TUNER_LOCK_TIMEOUT) ) {
        NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
        if( HDIRequestSatStatusXt ( tuner, &lockStat, &lockTag ) != OK ) {
            XTV_Harm_trace("XL_LiveOpen: HDIRequestSatStatusXt(tuner=%d) failed! %s\n", tuner );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }
        timeOut++;
    }
#elif defined(CABLE_FRONTEND_SUPPORTED)
    /* Lock the tuner according to the tuning parameters */
    if( HDIRequestCableLockXt( tuner, &TestCableParams) != OK )  {
        XTV_Harm_trace("XL_LiveOpen: HDIRequestCableLockXt(tuner=%d, freq=%d) failed!\n", tuner, TestCableParams.frequency );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Wait for a tuner Lock */
    XTV_Harm_trace("XL_LiveOpen: Locking to tuner %d...\n", tuner );
    while ((cable_lock_state != CABLE_FRONT_END_LOCKED) && (timeOut < TUNER_LOCK_TIMEOUT) ) {
        NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
        if( HDIRequestCableStatusXt ( tuner, &cable_lock_state, &cable_p ) != OK ) {
            XTV_Harm_trace("XL_LiveOpen: HDIRequestSatStatusXt(tuner=%d) failed! %s\n", tuner );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }
        timeOut++;
    }


    
#endif
	if (timeOut >= TUNER_LOCK_TIMEOUT) {
        XTV_Harm_trace("XL_LiveOpen: Tuner lock timeout !!! (tuner=%d)\n", tuner );
        XTV_Harm_trace("XL_LiveOpen: Tuner %d is NOT LOCKED\n", tuner );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }
    XTV_Harm_trace("XL_LiveOpen: Tuner %d is LOCKED\n", tuner );

    /* Enable the decoder and assosiate it to the xConnection */
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XTV_Harm_trace("XL_LiveOpen: HDIEnableDecoderXt(xConn=%d, decoder=%d) failed!\n", xCon, decoder );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Now after both source (tuner), and destination (decoder) are opened
     * we route the demux */
    if( HDIDemuxRouteXt( demux, xCon, prod_type, tuner, CDT_DECODER, decoder) != OK ) {
        XTV_Harm_trace("XL_LiveOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,tuner=%d,decoder=%d) failed!\n", demux, xCon, tuner, decoder );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        HDIDisableDecoderXt( decoder );
        return XL_ERROR;
    }

    /* And finally set the pids for this playback */
	for( pidCount = 0; pidCount < numPids; pidCount++) {
		/* Pid */
        pids[0].es_pid = xlPidList[pidCount].pid;
		/* Pid Type */
		switch(xlPidList[pidCount].pidType) {
			case XL_PID_TYPE_VIDEO :
                if((stream_config.videoCoding == XL_ENCODING_MPEG4_HD) || 
                   (stream_config.videoCoding == XL_ENCODING_MPEG4_SD))
                {
                    pids[0].type    = ESD_VIDEO_MPEG4;
                }
                else
                {
                    pids[0].type    = ESD_VIDEO;
                }
                LiveAVFlags |= VIDEO_AVAILIBLE;
				break;
			case XL_PID_TYPE_AUDIO :
                if((stream_config.audioCoding == XL_ENCODING_MPEG4_HD) || 
                   (stream_config.audioCoding == XL_ENCODING_MPEG4_SD))
                {
                    pids[0].type    = ESD_AUDIO_MPEG4;
                }
                else
                {
                    pids[0].type = ESD_AUDIO;
                }
                LiveAVFlags |= AUDIO_AVAILIBLE;
				break;
			case XL_PID_TYPE_PCR :
				pids[0].type = ESD_PCR;
				break;
			case XL_PID_TYPE_DATA :
				pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
				break;
        }

        XTV_Harm_trace("XL_LiveOpen: HDISetConsumerPidsXt - Type = %d ES PID = %d \n", pids[0].type, pids[0].es_pid);

        if( HDISetConsumerPidsXt( demux, 1, pids ) != OK ) {
            XTV_Harm_trace("XL_LiveOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d) for failed!\n", demux, pids[0].es_pid );
            HDIDemuxUnrouteXt( demux );
            HDIDisableDecoderXt( decoder );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }
    }
#ifdef PACE_ONLY    
	if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) {
	        XTV_Harm_trace("XL_PlayOpen: HDISetAVRoutingMode failed!\n" );
       	 return XL_ERROR;
	}
#endif
    return XSTATUS_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveClose(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    RF_FRONT_ENDS front_end;
#if defined(SAT_FRONTEND_SUPPORTED)
	front_end = SATELLITE;
#elif defined(CABLE_FRONTEND_SUPPORTED)
	front_end = CABLE;
#endif

    XTV_Harm_trace("XL_LiveClose(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_LiveClose: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    XTV_Harm_trace("XL_LiveClose: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d\n",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XTV_Harm_trace("XL_LiveClose: FileTag:%d\n",xCon);
 
    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XTV_Harm_trace("XL_LiveClose: HDIDemuxUnrouteXt(demux=%d) failed!\n", demux );
        return X_ERROR;
    }

    /* Deactivate the tuner providing the Live stream */
    if( HDIDeactivateRfFrontEndXt( xCon, front_end, producer ) != OK ) {
        XTV_Harm_trace("XL_LiveClose: HDIDeactivateRfFrontEndXt(xCon=%d, tuner=%d) failed!\n", xCon, producer );
        return XL_ERROR;
    }

    /* Disable the decoder use for Live viewing */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XTV_Harm_trace("XL_LiveClose: HDIDisableDecoderXt(decoder=%d) failed!\n", consumer );
        return X_ERROR;
    }

    /* FELIXJ - Reset the flag */ 
    LiveAVFlags = 0;

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveStart(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    UBYTE signalStregth=0;
    
    XTV_Harm_trace("XL_LiveStart(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_LiveStart: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    XTV_Harm_trace("XL_LiveStart: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d\n",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XTV_Harm_trace("XL_LiveStart: FileTag:%d\n",xCon);

    if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
        XTV_Harm_trace("XL_LiveStart: HDISetIEC958AudioSourceXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
    }

    /* Normally the system would wait for an OK from CA point of view
     * before starting audio and video */

    /* Start streaming Video to the decoder */
    /* FELIXJ - Start Video only when it is available */
    if(LiveAVFlags & VIDEO_AVAILIBLE)
    {
        if( HDIStartVideoXt( consumer ) != OK ) {
            XTV_Harm_trace("XL_LiveStart: HDIStartVideoXt(decoder=%d) failed!\n", consumer );
            return XL_ERROR;
        }
    }

    /* FELIXJ - Start Audio only when it is available */
    if(LiveAVFlags & AUDIO_AVAILIBLE)
    {
        /* Start streaming Audio to the decoder */
        if( HDIStartAudioXt( consumer ) != OK ) {
            XTV_Harm_trace("XL_LiveStart: HDIStartAudioXt() failed!\n", consumer );
            return XL_ERROR;
        }
    }

	if( HDIEnableSyncs(TRUE))
	{
		XTV_Harm_trace("XL_LiveStart: HDIEnableSyncs() failed!\n", consumer );
	}

	if( HDIEnableVideoXt(consumer, TRUE))
	{
		XTV_Harm_trace("XL_LiveStart: HDIEnableVideoXt() failed!\n", consumer );
	}

	if( HDIEnableVideoPlaneXt(consumer, TRUE))
	{
		XTV_Harm_trace("XL_LiveStart: HDIEnableVideoPlaneXt() failed!\n", consumer );
	}

    if( HDISetAudioMute(FALSE))
	{
		XTV_Harm_trace("XL_LiveStart: HDISetAudioMute() failed!\n", consumer );
	}
    
	/* This is just to get the signal strength. */
	if(HDIGetRfSignalStrengthXt(CABLE,producer,&signalStregth) == OK)
	{
		printf("HDIGetRfSignalStrengthXt Signal Strength = %d\n",signalStregth);
	}
	else
	{
		printf("HDIGetRfSignalStrengthXt: Error in getting RF signal Strength\n");
	}
    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveStop(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_LiveStop(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_LiveStop: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    XTV_Harm_trace("XL_LiveStop: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d\n",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XTV_Harm_trace("XL_LiveStop: FileTag:%d\n",xCon);

    /* FELIXJ - Start Video only when it is available */
    if(LiveAVFlags & VIDEO_AVAILIBLE)
    {    
        /* Stop decoding video */
        if( HDIStopVideoXt( consumer, FZ_BLACK ) != OK ) {
            XTV_Harm_trace("XL_LiveStop: HDIStopVideoXt(decoder=%d) failed!\n", consumer );
            return XL_ERROR;
        }
    }

    /* FELIXJ - Start Audio only when it is available */
    if(LiveAVFlags & AUDIO_AVAILIBLE)
    {
        /* Stop decoding audio */
        if( HDIStopAudioXt( consumer ) != OK ) {
            XTV_Harm_trace("XL_LiveStop: HDIStopAudioXt(decoder=%d) failed!\n", consumer );
            return XL_ERROR;
        }
    }

    return XL_OK;
}

/*===========================================================================*/
void XL_PrintVersion(void);

void XL_PrintVersion()
{
    XTV_Harm_trace("%s\n", HelloString );
}



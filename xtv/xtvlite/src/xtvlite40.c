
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
#include "type.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <unistd.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"
//#include "xtvlite.h"
#include "porting.h"
#include "xporting.h"
//#include "type.h"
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
#include "shimmessageparser.h"
#include "shim_ip.h"
#include "hdishim_av.h"
#include "ms.h"
#include "FLM.h"
#include "xtvlite.h"
/* #include "rtos.h" */
#ifdef XTVSER_FEATURE_XADS
#include "plo_api.h"
#include "ple_config.h"
#include "xtvliteh.h"
#include "playrecord.h" // for PlayStop & LiveStart shortcut
#include "meta_def.h"
#include "meta_ext_rasp.h"
//#include "meta_ext_rasp_int.h"
#include "sig_dummy.h"
#include "xlTask.h"
#endif
#if defined MS_CUNIT_CLIENT
#include "mscunit.h" 
#endif
#ifdef LLT_DRM_OTT
#include "hdishim_common.h"
#include "llt-streaming_GW.h"
#include "vg_cadrm_api.h"
#include "vgc_drm.h"
#include "llt_vgc.h"
VG_STATUS LLT_VG_SESSION_NOTIFICATION(
					VG_ULONG    		client_id, 
					VG_ULONG 	    	session_handle,                      
					VG_ULONG    		notification_type, 
					VG_ULONG 	    	desc_list_length,
					VG_UBYTE 	    	*desc_list);

OS_EVENT            *llt_vg_session_sem;
OS_EVENT            *llt_vg_session_close_sem;


//hack
//VG_UBYTE *license_identifier="0007";
unsigned char       os_err;

XL_STATUS common_status=XL_OK;
XL_STATUS received_status_descriptor=XL_ERROR;
VG_ULONG LLT_VG_CLIENT_ID=0;
VG_ULONG LLT_VG_SESSION_HANDLE=0;
VG_ULONG RECEVIED_ACK=0;
VG_UBYTE *license_identifier=NULL;
VG_ULONG E=0;
char * ascii_license_identifier=NULL;
//license_sub_licesne_info_record_transcode_to_disk
uint8_t sublicense_index[VGC_DRM_SUBLICENSE_INDEX_LEN];
uint32_t sublicense_index_length=VGC_DRM_SUBLICENSE_INDEX_LEN;
uint8_t *license=NULL;
uint32_t license_length=0;

#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
// #define MODULE_VER  "1.0.0"
// #ifdef DSS_PLATFORM
// #define MODULE_NAME "DSS Xtvlite"
// #else
// #define MODULE_NAME "DVB Xtvlite"
// #endif

XDEBUG_DEFINE_FILE(__FILE__,LLT);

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
#define STREAM_STATE_LOCKED              0
#define STREAM_STATE_UNLOCKED            1
#define STREAM_STATE_UNDERFLOW           2
#define STREAM_STATE_UNDERFLOW_RECOVERED 3
#define FLM_TASK_PRIORITY	(131)
#define FLM_STACK_SIZE      (2048 * 3)
#ifdef  INDEPENDENT_FLM
// typedef USHORT STATUS;

//#include "apiofs.h"
 // typedef void (*OFSFNCLBK)(ULONG event,
                        // void *payload,
                           // UBYTE payload_size);
   void 	 OfsConfigUserAgentEx_CLBK(ULONG event,
                           void *payload,
                           UBYTE payload_size);
//typedef USHORT STATUS;
void XL_NETMulticast(ACTION_TYPE action_type,UBYTE multicast_ip_addr[],unsigned char ip_add_num);
 void LLT_Ofs_Client_Callback(ULONG event, void *payload, UBYTE payload_size);
 STATUS APIOfsConfigUserAgent(const UBYTE *user_agent);
 STATUS APIOfsSelectNwDevAndPort(NW_DEV_TYPE dev_type, USHORT port_index);
 STATUS APIOfsConfigReturnPathEx (IP_NETWK_IFACE *netwk_if_config, OFSFNCLBK OFSSendClientEvent);
 void LLT_Ofs_Client_Callback(ULONG event, void *payload, UBYTE payload_size)
 {
 }
#define OK     0
#define NOT_OK 1
//extern STATUS APIOfsConfigUserAgentEx(const UBYTE *user_agent, OFSFNCLBK OFSSendClientEvent);
void OfsConfigUserAgentEx_CLBK(ULONG event,
                          void *payload,
                          UBYTE payload_size)
{
    XDEBUG_DEFINE_FUNC(OfsConfigUserAgentEx_CLBK);
	XDEBUG_MILESTONE_0(0u,"OfsConfigUserAgentEx_CLBK was called");
}
#endif
XSTATUS XHddLowSetPowerState(int diskno, XTV_POWER_STATE powerState);
int get_PMT_called(void);					  
int get_setCompStatus_called(void);
HDI_STATUS HDISHIM_OpenPlayXt(XCONNECTION xconnection, SHIM_OPEN_PARAMS *params , TAG *tag_p);
HDI_STATUS HDISHIM_PMTProcessingComplete( XCONNECTION xconnection );
void XL_PrintVersion(void);
unsigned char CORENotifyPnPDeviceInfo_arrive=0;

unsigned char multicast_ip_num=0;
int got_ott_drm_pmt;
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */
//static const char *HelloString = "@(#)"MODULE_NAME":"MODULE_VER" "__DATE__" " __TIME__;
static TAG g_fileTag[9] = {0};
 ULONG non_Ts_Duation;
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Frontend parameters */
static MODULATION_PARAMS    TestModulation  = { FREQUENCY , MODULATION };
static RATE_PARAMS          TestRate        = { (TAG)0 , SYMBOL_RATE, FEC_RATE };
#if defined(CABLE_FRONTEND_SUPPORTED)
static DVB_CABLE_PARAMS TestCableParams = {444000,6875, CABLE_QAM64,FEC_NONE,OUTERS_REED_SOLOMON};
#endif
#if 0
static MMAC_RTOS_TASK_ID         dummy_id1;
static MMAC_RTOS_TASK_ID         dummy_id2;
#endif


#define AUDIO_AVAILIBLE 0x01
#define VIDEO_AVAILIBLE 0x02
static  XUCHAR PlaybackAVFlags = 0, LiveAVFlags = 0;

void IP_CALL_BACK(XCONNECTION xconnection, SHIM_IP_EVENT_TYPE event, void *payload, UBYTE payload_size);
#ifdef XTVSER_FEATURE_XADS
extern unsigned int XADSDemux;
//static TAG g_fileTag[9] = {0};
static PL_ID playlist_handle = ILLEGAL_PL_ID;
//extern PL_ID *pGlobalCurrentHandle;
static XCONNECTION LiveXcon = 0;
static XCONNECTION PlayInLiveXcon = 0;
#define PLAY_IN_LIVE_DEMUX 3
#define PLAY_IN_LIVE_DECODER 0
extern META_EXT_RASP_HANDLE				gRaspHandle;
#endif

OS_EVENT *task_sync_sem;

OS_EVENT *driver_sync_sem;
char single_Test_Name[100];
int single_Test_Mode=0;//False

#ifdef XTVSER_FEATURE_XADS
static    int play_in_live_handle = 0;
#endif
/*****************************************************************************\
  \Local Function prototypes
\*****************************************************************************/

HDI_STATUS XL_FreePlayInLive(XCONNECTION play_in_live_xcon);
static int XLAudioToESDAudio(XL_AUDIO_TYPE xl_audio_type);
static int XLVideoToESDVideo(XL_ENCODING_TYPE xl_video_type);
char *XLAudioToString(XL_AUDIO_TYPE xl_audio_type);
char *XLVideoToString(XL_ENCODING_TYPE xl_video_type);
void XL_ParsePmtComponent(const char *pmt_str, UBYTE req_stream_type, ESDESC *p_pid);
XL_AUDIO_TYPE StringToEsdAudio(const char *audio_enc_string);
XL_ENCODING_TYPE StringToEsdVideo(const char *video_enc_string);
static int CreatePmtString(XL_PID 		*p_pids,
			   int 	 	 	 num_pids,
			   XL_STREAM_CONFIG 	*p_stream_config,
			   char 		*pmt_string);
#ifdef XTVSER_FEATURE_XADS
void Task1(void *Dummy);
#endif
/*****************************************************************************\
  \public Function implementation
\*****************************************************************************/
extern void XTV_Harm_trace(const char *format,...);

#ifdef XTVSER_FEATURE_XADS
void Task1(void *Dummy)
{  
   XDEBUG_DEFINE_FUNC(Task1); 
   unsigned long count=0;
   while(1)
   {
       OSTimeDly(5000);
       XDEBUG_MILESTONE_1(0u,"DUMMY TASK1 running...%d",count++);
   }
}

#if 0
void Task2(void *Dummy)
{  
   XDEBUG_DEFINE_FUNC(Task2); 
   unsigned long count=0;
   while(1)
   {
         MMAC_RTOS_Sleep(100);
         XDEBUG_MILESTONE_2(0u,"TASK(%d) running...%d",DUMMY_TASK2_PRIORITY,count++);
   }
}
#endif
#endif

extern void XDEBUG_Init(void);
extern void XDEBUG_Start(void);
extern void InitOSQueues(void);
extern void InitOSSems(void);
extern void InitRTC(void);
extern void InitOSTasks(void);
OSW_STATUS CORENotifyPnPDeviceInfo(OSW_PNP_DEV_EVENT pnp_event, UBYTE device_no, const OSW_PNP_DEV_INFO *pnp_device_info);
#ifndef MGW_CLIENT
PRVFUNC XSTATUS XTVFS_EXT2_Init_Ashish(void)
{
   XDEBUG_DEFINE_FUNC(XTVFS_EXT2_Init)

XSTATUS stat = XSTATUS_OK;
int PpartInfoBagHandle = 0;

stat = XTVFS_InitOnly();
   XERR_OK_GO (stat);
stat = XTVFS_CreatePpartInfoBag("A:",&PpartInfoBagHandle);
   XERR_OK_GO (stat);
stat = XTVFS_BindInfoSetManageVolumeAsPartition(PpartInfoBagHandle);
   XERR_OK_GO (stat);
stat = XTVFS_Bind("/dev/sda2","/dev/sda2","A:",PpartInfoBagHandle);
   XERR_OK_GO (stat);
stat = XTVFS_DestroyPpartInfoBag(PpartInfoBagHandle);
   XERR_OK_GO (stat);
stat = XTVFS_Mount("A:");
   XERR_OK_GO (stat);

XDEBUG_EXIT_POINT;
XDEBUG_APIEXIT_1(0u,": finished. stat = 0x%x", stat );
return stat;
}
#endif

int main (int argc, char **argv)

{   
    XDEBUG_DEFINE_FUNC(main); 
    HDI_STATUS      hdiStat;
    ULONG           self_test_result;
    XSTATUS         xstatus;
    UBYTE os_err;
    
    
    if (argc==2)
    {
        strcpy (single_Test_Name,argv[1]);
	single_Test_Mode=1;
    }

    OSSysInit();
    OSInit();
   #ifdef  INDEPENDENT_FLM
    InitOSQueues();
    InitOSSems();
     InitRTC();
	 #endif
if(X_NDS_OS_Init() != XSTATUS_OK)
	{
		exit(1);
	}
    driver_sync_sem = OSSemCreate(1);
    task_sync_sem = OSSemCreate(1);
    XDEBUG_Init();
    XDEBUG_Start();

#ifdef HDISHIM_USED

    if(XTVFS_Init() != XTVFS_SUCCEED)
    {
    	XDEBUG_ERROR_0(0u,"XTVFS_Init failed");
    }

    /* FIXME !!! - Needs to be removed when XTVFS call this at bootup */
	if(XHddLowSetPowerState(0, E_XTV_POWER_STATE_ON) != XTVFS_SUCCEED)
	{
		XDEBUG_ERROR_0(0u,"XHddLowSetPowerState failed");
	}

    /* In case of CDI drivers, which use HDISHIM & MEDIASTREAMER,
       the XTVFSInit() needs to be done before MS_Init() which is done in
       HDIInit() call in Shim. */

#endif

   XDEBUG_MILESTONE_0(0u,"main : Calling HDIInit");

    hdiStat=HDIInit( &self_test_result );
    if (hdiStat != OK)
    {
        XDEBUG_ERROR_1(0u,"HDIInit failed (status = %d)", hdiStat);
    }
	
   XDEBUG_MILESTONE_0(0u,"main : HDIInit Passed");
   
    OSSemPost(driver_sync_sem);
    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    
    OSSemPost(task_sync_sem);
    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &os_err);	
    
    xstatus = HARMONIZER_Init(0);
    if (xstatus != XSTATUS_OK)
    {
        XDEBUG_ERROR_1(0u,"HARMONIZER_Init failed(status = %d)", xstatus);
        
    }

/*     status = OSAddTask(Task1, 254, DummyStack1, DUMMY_STACK_SIZE); */
/*     if (status != OK) */
/*     { */
/*         XDEBUG_MILESTONE_0(0u,"\n\r...Failed to create DummyTask \n\r"); */
/*     } */
     #ifdef  INDEPENDENT_FLM
    InitOSTasks();
	NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
	
	APIOfsSelectNwDevAndPort(ETHERNET_DEV, 0);
    IP_NETWK_IFACE network_iface;
	network_iface.ifType=IP_IF_ETHERNET;
    APIOfsConfigReturnPathEx(&network_iface, LLT_Ofs_Client_Callback);
	
	FLM_Run (FLM_TASK_PRIORITY, FLM_STACK_SIZE);
	// APIOfsSelectNwDevAndPort(ETHERNET_DEV, 0);
    // IP_NETWK_IFACE network_iface;
	// network_iface.ifType=IP_IF_ETHERNET;
    // APIOfsConfigReturnPathEx(&network_iface, FLM_Callback);

	//if (OK==APIOfsConfigUserAgentEx("NDS-Fusion-OS /2.4,UPnP/1.0 Yes MediaShare - NDS /2.8 , 199A33891 , STBMSI/7", OfsConfigUserAgentEx_CLBK))
	APIOfsConfigUserAgent((UBYTE *)"NDS-Fusion-OS /2.4,UPnP/1.0 Yes MediaShare - NDS /2.8 , 199A33891 , STBMSI/7");
	#endif
    
	#if defined MS_CUNIT_CLIENT
	  MSCUNIT_InitWithThread();
      exit(1);	
	#endif
	
	
	
    OSStart();
	return 1;
}

/*===========================================================================*/
XL_STATUS XL_Init ( void )
{            
    XL_STATUS status = XL_OK;
#ifdef XTVSER_FEATURE_XADS
    XDEBUG_DEFINE_FUNC(XL_Init);
	META_STATUS meta_stat = 0;
#endif
#if 0
    if(MMAC_RTOS_OK !=  MMAC_RTOS_TaskCreate ( Task1,
                                             NULL,
                                             (MMAC_RTOS_TASK_STACK) DummyStack1,
                                             DUMMY_STACK_SIZE,
                                             DUMMY_TASK1_PRIORITY,
                                             &dummy_id1,
                                             (MMAC_BOOL)FALSE ) )

   {
      XDEBUG_ERROR_0(0u,"Failed to create DummyTask");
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

#ifdef XTVSER_FEATURE_XADS
    PLO_Init();
	PLE_TEST_Init();
    PLE_Init();
	XLTimerInitOsResources();
	meta_stat = META_EXT_RASP_RegisterConfigListener(XLIndexPortRaspRegisterCb);
	if (meta_stat != META_SUCCESS) {
				XDEBUG_ERROR_1(0u,"XL_Init: META_EXT_RASP_RegisterConfigListener failed with code %d!", meta_stat);    
				//return XL_ERROR;
	}
    status=XLInitOsResources();
#endif
    return status;
}

/*===========================================================================*/
XL_STATUS XL_RecordOpen(    XCONNECTION         xCon,
                            XULONG              tuner,
                            XUCHAR              *fileName,
                            XULONG              *fileTag,
                            XULONG              demux,
			    XUSHORT		numPids,
			    XL_PID		*xlPidList,
			    XBOOL		isAppend )
{
    XDEBUG_DEFINE_FUNC(XL_RecordOpen);
    SAT_LOCK_STATUS lockStat = SAT_FRONT_END_NOT_LOCKED;
    TAG             lockTag;
    ESDESC          pids[XL_MAX_PIDS];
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

    XDEBUG_MILESTONE_4(0u,"XL_RecordOpen(xCon=%d,tuner=%d,fileName=\"%s\",demux=%d).", xCon, tuner, fileName, demux);
    XDEBUG_MILESTONE_3(0u,"XL_RecordOpen(FREQ = %d, SR = %d, FEC = %d).",TestModulation.frequency,TestRate.symbol_rate,TestRate.code_rate);

    /* Configure a tuner, and assosiate to the xCon */
    if( HDIActivateRfFrontEndXt( xCon, front_end, tuner ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_RecordOpen: HDIActivateRfFrontEndXt(xCon=%d, STELLITE, tuner=%d) failed!", xCon, tuner );
        return XL_ERROR;
    }

    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XDEBUG_ERROR_0(0u,"XL_RecordOpen: HARMONIZER_GetXConStreamConfig failed!");    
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
        
        XDEBUG_MILESTONE_7(0u,"XL_RecordOpen: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %d \n \
                                                                        Coding = %d \n \
                                                                        Transport = %d ", 
                                                                        xCon, 
                                                                        stream_config.tuningConfig.frequency,
                                                                        stream_config.tuningConfig.symbol_rate,
                                                                        stream_config.tuningConfig.polarity,
                                                                        stream_config.tuningConfig.FEC,
                                                                        stream_config.coding,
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
        XDEBUG_ERROR_2(0u,"XL_RecordOpen: HDISetLnbPolarisationXt(tuner=%d, pol=%s) failed! ", tuner, TEST_POLARIZATION == HORIZONTAL ? "HOR" : "VERT");
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Lock the tuner according to the tuning parameters */
    if( HDIRequestSatLockXt( tuner, &TestModulation, &TestRate ) != OK )  {
        XDEBUG_ERROR_2(0u,"XL_RecordOpen: HDIRequestSatLockXt(tuner=%d, freq=%d) failed! ", tuner, TestModulation.frequency );
        HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
        return XL_ERROR;
    }

    /* Wait for a tuner Lock */
    XDEBUG_MILESTONE_1(0u,"XL_RecordOpen: Locking to tuner %d...", tuner );
    while ((lockStat != SAT_FRONT_END_LOCKED) && (timeOut < TUNER_LOCK_TIMEOUT) ) {
        NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
        if( HDIRequestSatStatusXt ( tuner, &lockStat, &lockTag ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_RecordOpen: HDIRequestSatStatusXt(tuner=%d) failed! %s", tuner );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }
        timeOut++;
    }
#elif defined(CABLE_FRONTEND_SUPPORTED)
    /* Lock the tuner according to the tuning parameters */
    if( HDIRequestCableLockXt( tuner, &TestCableParams) != OK )  {
        XDEBUG_ERROR_2(0u,"XL_RecordOpen: HDIRequestCableLockXt(tuner=%d, freq=%d) failed!", tuner, TestCableParams.frequency );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Wait for a tuner Lock */
    XDEBUG_MILESTONE_1(0u,"XL_RecordOpen: Locking to tuner %d...", tuner );
    while ((cable_lock_state != CABLE_FRONT_END_LOCKED) && (timeOut < TUNER_LOCK_TIMEOUT) ) {
        NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
        if( HDIRequestCableStatusXt ( tuner, &cable_lock_state, &cable_p ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveOpen: HDIRequestSatStatusXt(tuner=%d) failed! %s", tuner );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }
        timeOut++;
    }


    
#endif
    if (timeOut >= TUNER_LOCK_TIMEOUT) {
        XDEBUG_ERROR_1(0u,"XL_RecordOpen: Tuner lock timeout !!! (tuner=%d)", tuner );
        XDEBUG_ERROR_1(0u,"XL_RecordOpen: Tuner %d is NOT LOCKED", tuner );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }
    XDEBUG_MILESTONE_1(0u,"XL_RecordOpen: Tuner %d is LOCKED", tuner );

    /* Normally the producer and consumer are configured before the demux is routed.
     However, when recording, the file is not opened until after the call to HDIDemuxRoutXt.
     This allows the file to be opened and closed without destroying the Xconnection
     when a loss of signal occurs. */
    if( HDIDemuxRouteXt( demux, xCon, prod_type, tuner, CDT_FILE, 0) != OK ) {
        XDEBUG_ERROR_4(0u,"XL_RecordOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,tuner=%d,fileTag=%d) failed!", demux, xCon, tuner, g_fileTag[xCon]);
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );

	/* error - Filetag is not init */
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
    }

    /* Now we open the recording */
	openMode = (isAppend)? FILE_LINEAR_APPEND : FILE_LINEAR_NEW;
    if( HDIOpenRecordXt( xCon, fileName, openMode, (TAG*)&g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_RecordOpen: HDIOpenRecordXt(xCon=%d, fileName=\"%s\") failed!", xCon, fileName );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        HDIDemuxUnrouteXt( demux );
        return XL_ERROR;
    }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"XL_RecordOpen: Set FileTag: %d",*fileTag);

    /* And finally set the pids for this recording */
	for( pidCount = 0; pidCount < numPids; pidCount++) {
		/* Pid */
        pids[pidCount].es_pid = xlPidList[pidCount].pid;
		/* Pid Type */
	switch(xlPidList[pidCount].pidType) {
	    case XL_PID_TYPE_VIDEO :
		pids[pidCount].type    = XLVideoToESDVideo(stream_config.coding);
		break;
		    case XL_PID_TYPE_AUDIO :
			pids[pidCount].type = XLAudioToESDAudio(stream_config.audioType);
			break;
		    case XL_PID_TYPE_PCR :
			pids[pidCount].type = ESD_PCR;
			break;
		    case XL_PID_TYPE_DATA :
				pids[pidCount].type = ESD_DSMCC_OBJ_CAROUSEL;
				break;
		}
		XDEBUG_MILESTONE_3(0u,"HDISetConsumerPidsXt: pid[%d] = %d Type =%d ", pidCount, pids[pidCount].es_pid,pids[pidCount].type);
    }

    /* All this PIDS are set in a single call to HDISetConsumerPidsXt. This is
     * different to a Live or Playback XConnection when each PID is set with
     * individual calls to HDISetConsumerPidsXt.                                 */
    if( HDISetConsumerPidsXt( demux, pidCount, pids ) != OK )  {
        XDEBUG_ERROR_2(0u,"XL_RecordOpen: HDISetConsumerPidsXt(demux=%d, pidCount=%d) failed! ", demux, pidCount );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        HDIDemuxUnrouteXt( demux );
        return XL_ERROR;
    }

    {
	#define MAX_PMT_STRING (512)
	char   	pmt_string[MAX_PMT_STRING];
	int 	pmt_size;
	
	/* create the pmt string */
	pmt_size = CreatePmtString(xlPidList, numPids, &stream_config, (char *)&pmt_string);
	
	/* store the PMT so we can playback with harm */    
	if (HDISavePmtDataXt(xCon, pmt_size, (UBYTE *)pmt_string) != OK)
	{
	    XDEBUG_ERROR_3(0u,"XL_RecordOpen: HDISavePmtDataXtp(xcon=%d, length=%d, p_pmt = %p) failed! %s",
			   xCon, pmt_size, pmt_string);
	    HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
	    HDICloseFileXt( (TAG)fileTag );
	    HDIDemuxUnrouteXt( demux );
	    return XL_ERROR;
	}
    }
    return XSTATUS_OK;
}//XL_STATUS XL_RecordOpen

static int CreatePmtString(XL_PID 		*p_pids,
			   int 	 	 	 num_pids,
			   XL_STREAM_CONFIG 	*p_stream_config,
			   char 		*pmt_string)
{
    XDEBUG_DEFINE_FUNC(CreatePmtString);
	int i;
    int pmt_size;
    
    strcpy(pmt_string, HARM_TEST_CHAIN_PMT_STRING);
    
    for (i=0; i<num_pids; ++i)
    {
	switch (p_pids[i].pidType)
	{
	    case XL_PID_TYPE_VIDEO:
		sprintf(&pmt_string[strlen(pmt_string)], "v_tpid=(%d) v_enc=(%s) ",
			p_pids[i].pid, XLVideoToString(p_stream_config->coding));
		break;
		
	    case XL_PID_TYPE_AUDIO:
		sprintf(&pmt_string[strlen(pmt_string)], "a_tpid=(%d) a_enc=(%s) ",
			p_pids[i].pid, XLAudioToString(p_stream_config->audioType));
		break;		
		
	    default:
		XDEBUG_WARNING_0(0u,"CreatePmtString: ignoring pid that is neither video nor audio");
		break;
	}
    }
    
    pmt_size = strlen(pmt_string) + 1;
    
    XDEBUG_MILESTONE_2(0u,"CreatePmtString pmt is: \"%s\", pmt_size = %d", pmt_string, pmt_size);
    
    return pmt_size;
}

static char *SkipWhitespace(_in_ char *string_begin)
{
    while (*string_begin != '\0'
	   && isspace(*string_begin))
    {
	string_begin++;
    }

    return string_begin;
}

static int GetVal(_in_  const char *str,
			_in_  char *var,
			_out_ char **p_val,
			_out_ int  *p_val_len)
{
    XDEBUG_DEFINE_FUNC(GetVal);
	char *temp;
    char assign_char = '=';
    char val_open_quote = '(';
    char val_close_quote = ')';

    
    temp = strstr(str, var); /* search for var in string */
    if (temp != NULL)
    {
	*p_val = temp+strlen(var);
	*p_val = SkipWhitespace(*p_val); /* get to assignment operator */
	if (**p_val != assign_char)
	{
	    XDEBUG_ERROR_2(0u,"missing assignment char `%c' after variable %s",
		   assign_char, var);
	    return -1;
	}
    
	*p_val = SkipWhitespace(*p_val+1);  /* get to quote character */
	if (**p_val != val_open_quote)
	{
	    XDEBUG_ERROR_2(0u,"missing opening quote `%c' before value of %s",
		   val_open_quote, var);
	    return -1;
	}
	(*p_val)++;   /* advance to first char of value (after quote)*/
	temp = strchr(*p_val, val_close_quote);
	if (temp == NULL)
	{
	    XDEBUG_ERROR_2(0u,"missing closing quote `%c' after value of %s",
		   val_close_quote, var);
	    return -1;
	}
	*p_val_len = temp - *p_val;   /* length of variable */	    
    }
    else
    {    
	*p_val = XNULL;
    }
    
    return 0;
}

void XL_ParsePmtComponent(const char *pmt_str, UBYTE req_stream_type, ESDESC *p_pid)
{
    XDEBUG_DEFINE_FUNC(XL_ParsePmtComponent);
	char  *val;
    int   val_len;  
    char  *p_temp;   

    switch (req_stream_type)
    {

	case ESD_VIDEO:
	    /* get video pid */
	    assert((GetVal(pmt_str, "v_tpid", &val, &val_len) == 0)
		&& (val != NULL));
	    p_pid->es_pid = (int)strtol(val, &p_temp, 10);
	    assert(p_temp == val + val_len); /* assert that it was a number */
	    /* get video encoding */
	    assert((GetVal(pmt_str, "v_enc", &val, &val_len) == 0)
			       && (val != NULL));
	    p_pid->type = StringToEsdVideo(val);
	    break;
	    
	case ESD_AUDIO:	    	    
	    /* get video pid */
	    assert((GetVal(pmt_str, "a_tpid", &val, &val_len) == 0)
			       && (val != NULL));
	    p_pid->es_pid = (int)strtol(val, &p_temp, 10);
	    assert(p_temp == val + val_len); /* assert that it was a number */
	    /* get video encoding */
	    assert((GetVal(pmt_str, "a_enc", &val, &val_len) == 0)
			       && (val != NULL));
	    p_pid->type = StringToEsdAudio(val);
	    break;

	default:
	    XDEBUG_WARNING_0(0u,"XL_ParsePmtComponent: unsupported component type");
	    break;
    }
}

/*===========================================================================*/
XL_STATUS XL_RecordClose(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_RecordClose);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    RF_FRONT_ENDS front_end;
#if defined(SAT_FRONTEND_SUPPORTED)
	front_end = SATELLITE;
#elif defined(CABLE_FRONTEND_SUPPORTED)
	front_end = CABLE;
#endif

    XDEBUG_MILESTONE_1(0u,"XL_RecordClose(xCon=%d).", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_RecordClose: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
        return X_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"XL_RecordClose: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_RecordClose: FileTag:%d",g_fileTag[xCon]);



    /* Deactivate the tuner we recorded from */
    if( HDIDeactivateRfFrontEndXt( xCon, front_end, producer ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_RecordClose: HDIDeactivateRfFrontEndXt(xCon=%d, tuner=%d) failed!", xCon, producer );
        return XL_ERROR;
    }

    /* Close the recorded file */
    if( HDICloseFileXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_RecordClose: HDICloseFileXt(fileTag=%d) failed! %s", g_fileTag[xCon] );
        return XL_ERROR;
    }

    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_RecordClose: HDIDemuxUnrouteXt(demux=%d) failed!", demux );
        return XL_ERROR;
    }

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_RecordStart(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_RecordStart);
	HDI_STATUS          hdiStat;
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_RecordStart(xCon=%d).", xCon);

    hdiStat = COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer );
    if( hdiStat != OK ) {
        XDEBUG_ERROR_1(0u,"XL_RecordStart: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_RecordStart: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_RecordStart: FileTag:%d",g_fileTag[xCon]);

    hdiStat = HDIStartRecordXt( (TAG)g_fileTag[xCon] );
    if( hdiStat != OK ) {
        XDEBUG_ERROR_1(0u,"XL_RecordStart: HDIStartRecordXt(fileTag=%d) failed!", g_fileTag[xCon] );
        return XL_ERROR;
    }

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_RecordStop(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_RecordStop);
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type; 
  XDEBUG_MILESTONE_1(0u,"XL_RecordStop(xCon=%d).", xCon);
#ifdef XTVSER_FEATURE_XADS
		META_STATUS meta_stat = 0;
  
		meta_stat = META_EXT_RASP_UnRegisterRaspListeners(gRaspHandle);
		if (meta_stat != META_SUCCESS) {
					XDEBUG_ERROR_1(0u, "XL_RecordOpen: META_EXT_RASP_UnRegisterRaspListeners failed with code %d! ", meta_stat);    
					//return XL_ERROR;
		}
#endif

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK )  {
        XDEBUG_ERROR_1(0u,"XL_RecordStop: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
        return X_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"XL_RecordStop: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_RecordStop: FileTag:%d",g_fileTag[xCon]);

    
    /* Stop the recording */
    if( HDIStopRecordXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_RecordStop: HDIRecordStopXt(fileTag=%d) failed!", g_fileTag[xCon] );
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
                       	XL_PID			*xlPidList )
{
    XDEBUG_DEFINE_FUNC(XL_PlayOpen);
	ESDESC	pids[1];
	int		i;
#ifdef XTVSER_FEATURE_XADS
	SO_ENTRY item;
	SO_ENTRY *pitem;
#endif
    XL_STREAM_CONFIG stream_config;
#ifdef XTVSER_FEATURE_XADS    
    XLONG          speed = 1000;
    XL_SEEK_MODE    seekMode = XL_SEEK_START;
	PLE_TEST_GetPLID(xCon, &playlist_handle);
	if (ILLEGAL_PL_ID==playlist_handle) {
		PLE_TEST_GetInitialPlaylist(&playlist_handle, E_PL_PLAY, fileName);
		PLE_TEST_Store(xCon, playlist_handle);

	}
	XDEBUG_MILESTONE_5(0u,"XL_PlayOpen(xCon=%d,fileName=\"%s\",decoder=%d,demux=%d) playlist_handle=%d", 
				xCon, fileName, decoder, demux, playlist_handle); 

	XDEBUG_ASSERT(playlist_handle!=ILLEGAL_PL_ID);
	//if (strncmp(fileName, "PL", 2)==0) //it's not the real file, let's find out
	{ 
		pitem = PLO_GetFirstEntry(playlist_handle);  // i know you know he knows this is ugly thay changed the api datway
		XDEBUG_ASSERT(pitem);
		while (pitem && (pitem->item_type != E_SO_ITEM_TYPE_PLAYBACK))
		{
				pitem = PLO_GetNextEntry(playlist_handle, pitem->entry_id); // i know you know
		}
	}
	/*quick hack for RB file PB*/
	if (strstr(pitem->p_filename, RB_FILENAME)!=0)
	{	
		speed = 0; //should be unnecessary now as it is passed by gui in startplay message
		seekMode = XL_SEEK_END;
	}
#else
	XDEBUG_MILESTONE_4(0u,"XL_PlayOpen(xCon=%d,fileName=\"%s\",decoder=%d,demux=%d) playlist_handle=%d", 
				xCon, fileName, decoder, demux);
#endif //XTVSER_FEATURE_XADS
    if (HDISetOperatingMode (NORMAL_MODE) != OK )
      {
      XDEBUG_ERROR_0(0u,"\rXL_PlayOpen: HDISetOperatingMode failed!");
	  return XL_ERROR;
      }

    /* First we open the playback */
#ifdef XTVSER_FEATURE_XADS
    if( HDIOpenPlayXt( xCon, pitem->p_filename, (TAG*)&g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_PlayOpen: HDIOpenPlayXt(xCon=%d, fileName=\"%s\") failed!", xCon, pitem->p_filename );
        return XL_ERROR;
    }
#else
 if( HDIOpenPlayXt( xCon, fileName, (TAG*)&g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_PlayOpen: HDIOpenPlayXt(xCon=%d, fileName=\"%s\") failed!", xCon, fileName );
        return XL_ERROR;
    }
#endif


    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XDEBUG_ERROR_0(0u,"XL_PlayOpen: HARMONIZER_GetXConStreamConfig failed!");    
        return XL_ERROR;
    }
    else
    {
        TestModulation.frequency = stream_config.tuningConfig.frequency;
        TestModulation.modulation = QPSK_SPECT_NON_INV;
        TestRate.code_rate = stream_config.tuningConfig.FEC;
        TestRate.symbol_rate = stream_config.tuningConfig.symbol_rate;
        TestRate.rate_params_index = (TAG)0;
        
        XDEBUG_MILESTONE_7(0u,"XL_PlayOpen: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %d \n \
                                                                        Coding = %d \n \
                                                                        Transport = %d ", 
                                                                        xCon, 
                                                                        stream_config.tuningConfig.frequency,
                                                                        stream_config.tuningConfig.symbol_rate,
                                                                        stream_config.tuningConfig.polarity,
                                                                        stream_config.tuningConfig.FEC,
                                                                        stream_config.coding,
                                                                        stream_config.transport);    
    } 

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"XL_PlayOpen: Set FileTag: old=%d",*fileTag);
    
    /* Enable the decoder and assosiate it to the xConnection */
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_PlayOpen: HDIEnableDecoderXt(xConn=%d, decoder=%d) failed!", xCon, decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
    }

    /* Now after both source (tuner), and destination (file) are opened
     * we route the demux */
    if( HDIDemuxRouteXt( demux, xCon, PDT_FILE, 0, CDT_DECODER, decoder) != OK ) {
        XDEBUG_ERROR_4(0u,"XL_PlayOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,fileTag=%d,decoder=%d) failed!", demux, xCon, g_fileTag[xCon], decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        HDIDisableDecoderXt( decoder );
        return XL_ERROR;
    }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"XL_PlayOpen: Set FileTag: new=%d",*fileTag);
#ifdef XTVSER_FEATURE_XADS
		PLE_PlaylistCreate(xCon, playlist_handle);
#endif	

     /* And finally set the pids for this playback */
    PlaybackAVFlags = 0;
   /* And finally set the pids for this playback */
	for( i = 0; i < numPids; i++) {
		/* Pid */
        pids[0].es_pid = xlPidList[i].pid;
		/* Pid Type */
		switch(xlPidList[i].pidType) {
			case XL_PID_TYPE_VIDEO :
			    pids[0].type    = XLVideoToESDVideo(stream_config.coding);
			    PlaybackAVFlags |= VIDEO_AVAILIBLE;
				break;
			case XL_PID_TYPE_AUDIO :
			    pids[0].type = XLAudioToESDAudio(stream_config.audioType);
			    if (pids[0].type != 0)
			    {
				PlaybackAVFlags |= AUDIO_AVAILIBLE;
			    }
				break;
			case XL_PID_TYPE_PCR :
				pids[0].type = ESD_PCR;
				break;
			case XL_PID_TYPE_DATA :
				pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
				break;
		}
		
        if( HDISetConsumerPidsXt( demux, 1, pids ) != OK ) {
            XDEBUG_ERROR_2(0u,"XL_PlayOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d) for failed!", demux, pids[0].es_pid );
            return XL_ERROR;
        }
	}

    /* Set initial speed */
    if ( HDISetPlaySpeedXt( (TAG)g_fileTag[xCon], (XLONG)1000 ) != OK) {
        XDEBUG_ERROR_2(0u,"XL_PlayOpen: HDISetPlaySpeedXt(fileTag=%d,speed=%d) failed!", g_fileTag[xCon], 1000 );
        return XL_ERROR;
    }
    /* set initial position */
    if (HDISetPlayPositionXt( (TAG)g_fileTag[xCon], FILE_START, 0 ) != OK) {
        XDEBUG_ERROR_2(0u,"XL_PlayOpen: HDISetPlayPositionXt(fileTag=%d,position=%d) failed!", g_fileTag[xCon], 0 );
        return XL_ERROR;
    }
    
#ifdef PACE_ONLY    
	if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) {
	        XDEBUG_ERROR_0(0u,"XL_PlayOpen: HDISetAVRoutingMode failed!" );
       	 return XL_ERROR;
	}
#endif	
    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayClose(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_PlayClose);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_PlayClose(xCon=%d).", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlayClose: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_PlayClose: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_PlayClose: FileTag:%d",g_fileTag[xCon]);

    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlayClose: HDIDemuxUnrouteXt(demux=%d) failed!", demux );
        return X_ERROR;
    }

    /* Close the recorded file */
    if( HDICloseFileXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlayClose: HDICloseFileXt(fileTag=%d) failed!", g_fileTag[xCon] );
        return X_ERROR;
    }

    /* Disable the decoder we we used for playback */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlayClose: HDIDisableDecoderXt(decoder=%d) failed!", consumer );
        return X_ERROR;
    }

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayStart(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_PlayStart);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_PlayStart(xCon=%d).", xCon);
    

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlayStart: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
        return XL_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"XL_PlayStart: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_PlayStart: FileTag:%d",g_fileTag[xCon]);

//    if (HDISetAudioFormatXt(consumer, HDMI, HDI_MPEG_PCM_FORMAT) == FEATURE_NOT_SUPPORTED)
    {
//	XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDISetAudioFormatXt(decoder=%d, HDI_SPDIF, HDI_MPEG_PCM_FORMAT) = FEATURE_NOT_SUPPORTED !\n", consumer );
	if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
        XDEBUG_ERROR_1(0u,"XL_PlayStart: HDISetIEC958AudioSourceXt(decoder=%d) failed!", consumer );
        return XL_ERROR;
	}
    }


    /* Normally the system would wait for an OK from CA point of view
     * before starting audio and video */

    /* Start streaming Video to the decoder */
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
   	 if( HDIStartVideoXt( consumer ) != OK ) {
         XDEBUG_ERROR_1(0u,"XL_PlayStart: HDIStartVideoXt(decoder=%d) failed!", consumer );
         return XL_ERROR;
       }
    }

    /* Start streaming Audio to the decoder */
    /* Start streaming Audio to the decoder */
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
    if( HDIStartAudioXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlayStart: HDIStartAudioXt(decoder=%d) failed!", consumer );
        return XL_ERROR;
    }

	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_WARNING_1(0u,"XL_PlayStart: HDIEnableSyncs(decoder=%d) failed!", consumer );
	}

	if( HDISetAudioMute(FALSE))
	{
		XDEBUG_ERROR_1(0u,"XL_PlayStart: HDISetAudioMute(decoder=%d) failed!", consumer );
	}
    }

    /* Start the playback */
    if( HDIStartPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlayStart: HDIStartPlayXt(fileTag=%d) failed!", g_fileTag[xCon] );
        return XL_ERROR;
    }

    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
	if( HDIEnableVideoXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_PlayStart: HDIEnableVideoXt(decoder=%d) failed!", consumer );
	}

	if( HDIEnableVideoPlaneXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_PlayStart: HDIEnableVideoPlaneXt(decoder=%d) failed!", consumer );
	}
    }

   

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayStop(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_PlayStop);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_PlayStop(xCon=%d).", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlayStop: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_PlayStop: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_PlayStop: FileTag:%d",g_fileTag[xCon]);

    /* Stop decoding video */
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
     if( HDIStopVideoXt( consumer, FZ_BLACK ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlayStop: HDIStopVideoXt(decoder=%d) failed!", consumer );
        return XL_ERROR;
     }
    }

    /* Stop decoding audio */
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
     if( HDIStopAudioXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlayStop: HDIStopAudioXt(decoder=%d) failed!", consumer );
        return XL_ERROR;
     }
    }

    /* Stop playback */
    if( HDIStopPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlayStop: HDIStopPlayXt(fileTag=%d) failed!", g_fileTag[xCon] );
        return XL_ERROR;
    }

    return XL_OK;
}
/*===========================================================================*/
XL_STATUS XL_PlayGetPosition(XCONNECTION    xCon,
			     XULONG          *position)
{
    XDEBUG_DEFINE_FUNC(XL_PlayGetPosition);
	HDI_STATUS          hdiStat;
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_PlayGetPosition(xCon=%d).", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlayGetPosition: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
        return XL_ERROR;
    }

    /* Get Poistion from driver */
    hdiStat = HDIGetPlayPositionXt( (TAG)g_fileTag[xCon], (XULONG*)position);

    if(hdiStat  != OK ) {
        XDEBUG_ERROR_2(0u,"XL_PlayGetPosition: HDIGetPlayPositionXt(fileTag=%d, position=%d) failed!", producer, *(position) );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_2(0u,"XL_PlayGetPosition: HDIGetPlayPositionXt on fileTag=%d return with position=%d ", producer, *(position) );
    return X_OK;
}
/*===========================================================================*/
//XL_STATUS     XL_SetPosition_OTT(XCONNECTION    xCon, XLONG          position, XBOOL bstartDecoders)
XL_STATUS     XL_SetPosition_OTT(XCONNECTION    xCon, OFFSET_TYPE offset_type, XLONG          position)
{
    XDEBUG_DEFINE_FUNC(XL_SetPosition_OTT);
	HDI_STATUS          hdiStat;
	XDEBUG_MILESTONE_1(0u,"XL_SetPosition_OTT(xCon=%d).", xCon);

    /* Get all the device detailes for this xConnection */
    //hdiStat = HDISetPlayPositionXt( xCon, position , bstartDecoders);//avi test set position
	hdiStat = HDISetPlayPositionXt( (TAG)g_fileTag[xCon], FILE_CURRENT, position );//avi test set position (position in milliseconds)
    
    if(hdiStat  != OK ) {
        XDEBUG_ERROR_0(0u,"XL_SetPosition_OTT: HDISetPlayPositionXt failed!");//avi test set position
        return XL_ERROR;
    }

	XDEBUG_MILESTONE_0(0u,"XL_SetPosition_OTT succeeded ! ");
    return X_OK;
}
/*===========================================================================*/
XL_STATUS XL_PlaySetPosition(   XCONNECTION     xCon,
                                XLONG          position,
                                XL_SEEK_MODE    seekMode)
{
    XDEBUG_DEFINE_FUNC(XL_PlaySetPosition);
    HDI_STATUS          hdiStat;
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    OFFSET_TYPE offset_type;

    XDEBUG_MILESTONE_3(0u,"XL_PlaySetPosition(xCon=%d,position=%d,seekMode=%d).", xCon, position, seekMode);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlaySetPosition: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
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
    hdiStat = HDISetPlayPositionXt( (TAG)g_fileTag[xCon], offset_type, position );

    /* seekMode should be Begin, End, or Current */
    // if(hdiStat  != OK ) {
        // XDEBUG_MILESTONE_3(0u,"XL_PlaySetPosition: HDISetPlayPositionXt(fileTag=%d, mode=%d, position=%d) failed!\n",
                       // producer, seekMode, position );
        // return XL_ERROR;
    // }

    // return XSTATUS_OK;
	 if(( hdiStat == OK )||(hdiStat == ASYNCHRONOUS)) 
	 {
	   return XSTATUS_OK;
	 }
	 else
	 {
	 XDEBUG_ERROR_3(0u,"XL_PlaySetPosition: HDISetPlayPositionXt(fileTag=%d, mode=%d, position=%d) failed!",
                        producer, seekMode, position );
         return XL_ERROR;
	 }
}

/*===========================================================================*/
XL_STATUS XL_PlaySetSpeed(  XCONNECTION     xCon,
                            XLONG          speed)
{
    XDEBUG_DEFINE_FUNC(XL_PlaySetSpeed);
	HDI_STATUS          hdiStat;
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_2(0u,"XL_PlaySetSpeed(xCon=%d,speed=%d).", xCon, speed);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_PlaySetSpeed: COREResolveXconnectionXt(xConn=%d) failed!", xCon );
        return XL_ERROR;
    }

    hdiStat = HDISetPlaySpeedXt( (TAG)g_fileTag[xCon], speed );

    if(( hdiStat == OK )||(hdiStat == ASYNCHRONOUS)) {
		return XL_OK;
    }
    else{
       XDEBUG_ERROR_2(0u,"XL_PlaySetSpeed: HDISetPlaySpeedXt(fileTag=%d, speed=%d) failed!", producer, speed );
        return XL_ERROR;
		}
}
/*===========================================================================*/
	DIGITAL_TUNE_REQUEST digital_tune_request;
	DIGITAL_TUNE_REQUEST *request_p=NULL;
	
XL_STATUS XL_LiveDTTOpen(  XCONNECTION     xCon,
                        XULONG          tuner,
                        XULONG          decoder,
                        XULONG          demux,
						XUSHORT			numPids,
                        XL_PID			*xlPidList,
						DTTV_MODULATION_PARAMS *DTT_streamConfig
						)
{
    XDEBUG_DEFINE_FUNC(XL_LiveDTTOpen);
	ESDESC          pids[XL_MAX_PIDS];
    int             pidCount;
    XL_STREAM_CONFIG stream_config;
    RF_FRONT_ENDS front_end;
    PRODUCER_DEV_TYPE prod_type;  

    XDEBUG_MILESTONE_0(0u,"fuction XL_LiveDTTOpen");

//#if defined(TERRESTRIAL_FRONTEND_SUPPORTED)
	XDEBUG_MILESTONE_0(0u,"XL_LiveDTTOpen: TERRESTRIAL_FRONTEND_SUPPORTED");
	front_end = TERRESTRIAL;//4;//
	prod_type = PDT_DTTVFRONTEND;//4;//
//#endif

DTTV_MODULATION_PARAMS           dvb_request;
digital_tune_request.digital_type.dvb_request=&dvb_request;

if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
{
        XDEBUG_ERROR_0(0u,"XL_LiveDTTOpen: HARMONIZER_GetXConStreamConfig failed! ");    
        return XL_ERROR;
}

XDEBUG_MILESTONE_1(0u," AVI: stream_config.tuningConfig.frequency=%d",stream_config.tuningConfig.frequency);
XDEBUG_MILESTONE_1(0u," AVI: stream_config.tuningConfig.symbol_rate=%d",stream_config.tuningConfig.symbol_rate);
XDEBUG_MILESTONE_1(0u," AVI: stream_config.tuningConfig.polarity=%d",stream_config.tuningConfig.polarity);
XDEBUG_MILESTONE_1(0u," AVI: stream_config.tuningConfig.FEC=%d",stream_config.tuningConfig.FEC);

digital_tune_request.digital_type.dvb_request->frequency=(stream_config.tuningConfig.frequency*100);

/////////////////////////////////////////////////////////////////////////////////////////////
XDEBUG_MILESTONE_0(0u," AVI: DTT_streamConfig from XL_LiveDTTOpen");	
XDEBUG_MILESTONE_1(0u," AVI: DTT_streamConfig->carrier_mode=%d (1)",DTT_streamConfig->carrier_mode);	
XDEBUG_MILESTONE_1(0u," AVI: DTT_streamConfig->bandwidth=%d (0)",DTT_streamConfig->bandwidth);	
XDEBUG_MILESTONE_1(0u," AVI: DTT_streamConfig->guard=%d (4)",DTT_streamConfig->guard);	
XDEBUG_MILESTONE_1(0u," AVI: DTT_streamConfig->spectrum_mode=%d (2)",DTT_streamConfig->spectrum_mode);	
XDEBUG_MILESTONE_1(0u," AVI: DTT_streamConfig->qam_mode=%d (2)",DTT_streamConfig->qam_mode);	
XDEBUG_MILESTONE_1(0u," AVI: DTT_streamConfig->code_rate=%d (5)",DTT_streamConfig->code_rate);	
XDEBUG_MILESTONE_1(0u," AVI: DTT_streamConfig->hierarchy=%d (0)",DTT_streamConfig->hierarchy);	
XDEBUG_MILESTONE_1(0u," AVI: DTT_streamConfig->stream_hierarchy=%d (2)",DTT_streamConfig->stream_hierarchy);	
/////////////////////////////////////////////////////////////////////////////////////////////

			
digital_tune_request.digital_type.dvb_request->carrier_mode     = DTT_streamConfig->carrier_mode;
digital_tune_request.digital_type.dvb_request->bandwidth        = DTT_streamConfig->bandwidth; 
digital_tune_request.digital_type.dvb_request->guard            = DTT_streamConfig->guard;
digital_tune_request.digital_type.dvb_request->spectrum_mode    = DTT_streamConfig->spectrum_mode;
digital_tune_request.digital_type.dvb_request->qam_mode         = DTT_streamConfig->qam_mode;
digital_tune_request.digital_type.dvb_request->code_rate        = DTT_streamConfig->code_rate;
digital_tune_request.digital_type.dvb_request->hierarchy        = DTT_streamConfig->hierarchy;
digital_tune_request.digital_type.dvb_request->stream_hierarchy = DTT_streamConfig->stream_hierarchy;


/*
digital_tune_request.digital_type.dvb_request->carrier_mode=1; //8KHz
digital_tune_request.digital_type.dvb_request->bandwidth=0;//8MHZ    //255;// BANDWIDTH_AUTO   
digital_tune_request.digital_type.dvb_request->guard=4; // PACKET_AUTO
digital_tune_request.digital_type.dvb_request->spectrum_mode=2;//DTTV_SPECTRUM_AUTO
digital_tune_request.digital_type.dvb_request->qam_mode=2;//MOD_64QAM
digital_tune_request.digital_type.dvb_request->code_rate=5;//CODE_RATE_AUTO
digital_tune_request.digital_type.dvb_request->hierarchy=0;//NON_HIERARCHICAL
digital_tune_request.digital_type.dvb_request->stream_hierarchy=2;//HIGH_PRIORITY_STREAM
*/
digital_tune_request.mode=DVB_TERRESTRIAL;


	while(CORENotifyPnPDeviceInfo_arrive==0)
	{
		XDEBUG_MILESTONE_0(0u,"wait for CORENotifyPnPDeviceInfo() from shim ");
		NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
	}
	
    if( HDIActivateRfFrontEndXt( xCon, front_end, tuner ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_LiveDTTOpen: HDIActivateRfFrontEndXt(xCon=%d, tuner=%d) failed!", xCon, tuner );
        return XL_ERROR;
    }
	XDEBUG_MILESTONE_2(0u,"XL_LiveDTTOpen: HDIActivateRfFrontEndXt(xCon=%d, tuner=%d) succeed!", xCon, tuner );


    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XDEBUG_ERROR_0(0u,"XL_LiveDTTOpen: HARMONIZER_GetXConStreamConfig failed!");   
		//printf("XL_LiveDTTOpen: HARMONIZER_GetXConStreamConfig failed! ");		
        return XL_ERROR;
    }
    else
    {
		XDEBUG_MILESTONE_0(0u,"XL_LiveDTTOpen: HARMONIZER_GetXConStreamConfig Passed!"); 
		//printf("XL_LiveDTTOpen: HARMONIZER_GetXConStreamConfig Passed! ");
	}
      
        XDEBUG_MILESTONE_7(0u,"XL_LiveDTTOpen: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %u \n \
                                                                        Coding = %u \n \
                                                                        Transport = %u ", 
		       xCon, 
		       stream_config.tuningConfig.frequency,
		       stream_config.tuningConfig.symbol_rate,
		       stream_config.tuningConfig.polarity,
		       stream_config.tuningConfig.FEC,
		       stream_config.coding,
		       stream_config.transport);   

   



    /* Enable the decoder and assosiate it to the xConnection */
	
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_LiveDTTOpen: HDIEnableDecoderXt(xConn=%d, decoder=%d) failed!", xCon, decoder );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Now after both source (tuner), and destination (decoder) are opened
     * we route the demux */
    if( HDIDemuxRouteXt( demux, xCon, prod_type, tuner, CDT_DECODER, decoder) != OK ) {
        XDEBUG_ERROR_4(0u,"XL_LiveDTTOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,tuner=%d,decoder=%d) failed!", demux, xCon, tuner, decoder );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        HDIDisableDecoderXt( decoder );
        return XL_ERROR;
    }
	else 
		 XDEBUG_MILESTONE_4(0u,"XL_LiveDTTOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,tuner=%d,decoder=%d) succeed!", demux, xCon, tuner, decoder );
	

XDEBUG_MILESTONE_1(0u,"AVI LLT qam_mode = %d",digital_tune_request.digital_type.dvb_request->qam_mode);

if( HDIRequestDigitalLockXt ( tuner,&digital_tune_request ) != OK ) 
{
            XDEBUG_ERROR_1(0u,"XL_LiveDTTOpen: HDIRequestDigitalLockXt(tuner=%d) failed!", tuner );
			//printf("XL_LiveDTTOpen: HDIRequestDigitalLockXt(tuner=%d) failed! %s", tuner );
}
else
			XDEBUG_MILESTONE_1(0u,"XL_LiveDTTOpen: HDIRequestDigitalLockXt(tuner=%d) succeed!", tuner );
			//printf("XL_LiveDTTOpen: HDIRequestDigitalLockXt(tuner=%d) succeed! %s", tuner );
			
NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());

#ifdef XTVSER_FEATURE_XADS
	PLE_TEST_GetPLID(xCon, &playlist_handle);
	if (ILLEGAL_PL_ID==playlist_handle) {
		PLE_TEST_GetInitialPlaylist(&playlist_handle, E_PL_LIVE, "LIVE");
		PLE_TEST_Store(xCon, playlist_handle);
	}
	PLE_PlaylistCreate(xCon, playlist_handle);
#endif				
	
    /* And finally set the pids for this playback */
	
	XDEBUG_MILESTONE_1(0u,"AVI XL_LiveDTTOpen: numPids=%d",numPids);
	
    for( pidCount = 0; pidCount < numPids; pidCount++) {
		/* Pid */
        pids[0].es_pid = xlPidList[pidCount].pid;
		/* Pid Type */
		
		switch(xlPidList[pidCount].pidType) {
			case XL_PID_TYPE_VIDEO :
					pids[0].type    = XLVideoToESDVideo(stream_config.coding);
					LiveAVFlags |= VIDEO_AVAILIBLE;
					XDEBUG_MILESTONE_0(0u,"AVI XL_LiveDTTOpen: XL_PID_TYPE_VIDEO");
				break;
			case XL_PID_TYPE_AUDIO :
					pids[0].type = XLAudioToESDAudio(stream_config.audioType);
					if (pids[0].type != 0)
					{
						LiveAVFlags |= AUDIO_AVAILIBLE;
					}
					XDEBUG_MILESTONE_0(0u,"AVI XL_LiveDTTOpen: XL_PID_TYPE_AUDIO");
				break;
			case XL_PID_TYPE_PCR :
					pids[0].type = ESD_PCR;
					XDEBUG_MILESTONE_0(0u,"AVI XL_LiveDTTOpen: XL_PID_TYPE_PCR");
				break;
			case XL_PID_TYPE_DATA :
					pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
					XDEBUG_MILESTONE_0(0u,"AVI XL_LiveDTTOpen: ESD_DSMCC_OBJ_CAROUSEL");
				break;
			default:
					 XDEBUG_WARNING_2(0u,"AVI XL_LiveDTTOpen: Unknown pidtype xlPidList[%d].pidType = %d !!!", pidCount, xlPidList[pidCount].pidType);
				break;

        }//switch(xlPidList[pidCount].pidType)
				
        XDEBUG_MILESTONE_2(0u,"XL_LiveDTTOpen: HDISetConsumerPidsXt - Type = %d ES PID = %d ", pids[0].type, pids[0].es_pid);
        if( HDISetConsumerPidsXt( demux, 1, pids ) != OK ) {
            XDEBUG_ERROR_2(0u,"XL_LiveDTTOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d) for failed!", demux, pids[0].es_pid );
            HDIDemuxUnrouteXt( demux );
            HDIDisableDecoderXt( decoder );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }//if( HDISetConsumerPidsXt( demux, 1, pids ) != OK )
		
    }//for( pidCount = 0; pidCount < numPids; pidCount++) 
	
#ifdef PACE_ONLY  
	XDEBUG_MILESTONE_0(0u,"XL_LiveDTTOpen: PACE_ONLY");  
    if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) {
	XDEBUG_ERROR_0(0u,"XL_PlayOpen: HDISetAVRoutingMode failed!" );
	return XL_ERROR;
    }
#endif
    return XSTATUS_OK;
}//XL_LiveDTTOpen

/*===========================================================================*/
XL_STATUS XL_LiveOpen(  XCONNECTION     xCon,
                        XULONG          tuner,
                        XULONG          decoder,
                        XULONG          demux,
			XUSHORT			numPids,
                        XL_PID			*xlPidList)
{
    XDEBUG_DEFINE_FUNC(XL_LiveOpen);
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
    
    XDEBUG_MILESTONE_4(0u,"XL_LiveOpen(xCon=%d,tuner=%d,decoder=%d,demux=%d).", xCon, tuner, decoder, demux);
    /* Operating Mode needs to be set for LIVE as well - 
       Otherwise, No Audio */
    if (HDISetOperatingMode (NORMAL_MODE) != OK )
    {
	XDEBUG_ERROR_0(0u,"\rXL_LiveOpen: HDISetOperatingMode failed!");
	return XL_ERROR;
    }

    /* Configure a tuner, and assosiate to the xCon */
    if( HDIActivateRfFrontEndXt( xCon, front_end, tuner ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_LiveOpen: HDIActivateRfFrontEndXt(xCon=%d, tuner=%d) failed!", xCon, tuner );
        return XL_ERROR;
    }

    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XDEBUG_ERROR_0(0u,"XL_LiveOpen: HARMONIZER_GetXConStreamConfig failed!");    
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
        
        XDEBUG_MILESTONE_7(0u,"XL_LiveOpen: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %u \n \
                                                                        Coding = %u \n \
                                                                        Transport = %u ", 
		       xCon, 
		       stream_config.tuningConfig.frequency,
		       stream_config.tuningConfig.symbol_rate,
		       stream_config.tuningConfig.polarity,
		       stream_config.tuningConfig.FEC,
		       stream_config.coding,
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
        XDEBUG_ERROR_2(0u,"XL_RecordOpen: HDISetLnbPolarisationXt(tuner=%d, pol=%s) failed! ", tuner, TEST_POLARIZATION == HORIZONTAL ? "HOR" : "VERT");
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }
    
    /* Lock the tuner according to the tuning parameters */
    if( HDIRequestSatLockXt( tuner, &TestModulation, &TestRate ) != OK )  {
        XDEBUG_ERROR_2(0u,"XL_LiveOpen: HDIRequestSatLockXt(tuner=%d, freq=%d) failed!", tuner, TestModulation.frequency );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Wait for a tuner Lock */
    XDEBUG_MILESTONE_1(0u,"XL_LiveOpen: Locking to tuner %d...", tuner );
    while ((lockStat != SAT_FRONT_END_LOCKED) && (timeOut < TUNER_LOCK_TIMEOUT) ) {
        NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
        if( HDIRequestSatStatusXt ( tuner, &lockStat, &lockTag ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveOpen: HDIRequestSatStatusXt(tuner=%d) failed! %s", tuner );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }
        timeOut++;
    }
#elif defined(CABLE_FRONTEND_SUPPORTED)
    /* Lock the tuner according to the tuning parameters */
    if( HDIRequestCableLockXt( tuner, &TestCableParams) != OK )  {
        XDEBUG_ERROR_2(0u,"XL_LiveOpen: HDIRequestCableLockXt(tuner=%d, freq=%d) failed!", tuner, TestCableParams.frequency );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Wait for a tuner Lock */
    XDEBUG_MILESTONE_1(0u,"XL_LiveOpen: Locking to tuner %d...", tuner );
    while ((cable_lock_state != CABLE_FRONT_END_LOCKED) && (timeOut < TUNER_LOCK_TIMEOUT) ) {
        NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
        if( HDIRequestCableStatusXt ( tuner, &cable_lock_state, &cable_p ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveOpen: HDIRequestSatStatusXt(tuner=%d) failed! %s", tuner );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }
        timeOut++;
    }


    
#endif
    if (timeOut >= TUNER_LOCK_TIMEOUT) {
        XDEBUG_ERROR_1(0u,"XL_LiveOpen: Tuner lock timeout !!! (tuner=%d)", tuner );
        XDEBUG_ERROR_1(0u,"XL_LiveOpen: Tuner %d is NOT LOCKED", tuner );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }
    XDEBUG_MILESTONE_1(0u,"XL_LiveOpen: Tuner %d is LOCKED", tuner );
			HDI_DECODER_CONTEXT vid_ctx;
			vid_ctx.isPrimary = 1;
			vid_ctx.VideoDecoderNr[0] = 0;
			vid_ctx.no_video_decoders = 1;
			vid_ctx.no_audio_decoders = 1;
			vid_ctx.AudioDecoderNr[0] = 0;

		HDISetDecoderContext( decoder, &vid_ctx);	


    /* Enable the decoder and assosiate it to the xConnection */
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_LiveOpen: HDIEnableDecoderXt(xConn=%d, decoder=%d) failed!", xCon, decoder );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Now after both source (tuner), and destination (decoder) are opened
     * we route the demux */
    if( HDIDemuxRouteXt( demux, xCon, prod_type, tuner, CDT_DECODER, decoder) != OK ) {
        XDEBUG_ERROR_4(0u,"XL_LiveOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,tuner=%d,decoder=%d) failed!", demux, xCon, tuner, decoder );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        HDIDisableDecoderXt( decoder );
        return XL_ERROR;
    }

#ifdef XTVSER_FEATURE_XADS
	PLE_TEST_GetPLID(xCon, &playlist_handle);
	if (ILLEGAL_PL_ID==playlist_handle) {
		PLE_TEST_GetInitialPlaylist(&playlist_handle, E_PL_LIVE, "LIVE");
		PLE_TEST_Store(xCon, playlist_handle);
	}
	PLE_PlaylistCreate(xCon, playlist_handle);
#endif				
	
    /* And finally set the pids for this playback */
    for( pidCount = 0; pidCount < numPids; pidCount++) {
	/* Pid */
        pids[pidCount].es_pid = xlPidList[pidCount].pid;
	/* Pid Type */
	switch(xlPidList[pidCount].pidType) {
	    case XL_PID_TYPE_VIDEO :
		pids[pidCount].type    = XLVideoToESDVideo(stream_config.coding);
                LiveAVFlags |= VIDEO_AVAILIBLE;
			if( HDISHIM_SetConsumerPidsXt(demux,xCon, 1, &pids[pidCount] ) != OK ) {
			   XDEBUG_ERROR_2(0u,"XL_LiveOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d) for failed!", demux, pids[0].es_pid );
			   HDIDemuxUnrouteXt( demux );
			   HDIDisableDecoderXt( decoder );
			   HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
			   return XL_ERROR;
	}
		break;
	    case XL_PID_TYPE_AUDIO :
		pids[pidCount].type = XLAudioToESDAudio(stream_config.audioType);
		if (pids[pidCount].type != 0)
		{
		    LiveAVFlags |= AUDIO_AVAILIBLE;
		}
		if(HDISHIM_SetConsumerPidsXt(demux,xCon, 1, &pids[pidCount] ) != OK ) {
			   XDEBUG_ERROR_2(0u,"XL_LiveOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d) for failed!", demux, pids[0].es_pid );
			   HDIDemuxUnrouteXt( demux );
			   HDIDisableDecoderXt( decoder );
			   HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
			   return XL_ERROR;
	}
		break;
	    case XL_PID_TYPE_PCR :
		pids[0].type = ESD_PCR;
		break;
	    case XL_PID_TYPE_DATA :
		pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
		break;
        }
				
        XDEBUG_MILESTONE_2(0u,"XL_LiveOpen: HDISetConsumerPidsXt - Type = %d ES PID = %d ", pids[0].type, pids[0].es_pid);
       
    }
   
#ifdef PACE_ONLY    
    if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) {
	XDEBUG_ERROR_0(0u,"XL_PlayOpen: HDISetAVRoutingMode failed!" );
	return XL_ERROR;
    }
#endif
    return XSTATUS_OK;
}

/*===========================================================================*/
static int XLAudioToESDAudio(XL_AUDIO_TYPE xl_audio_type)
{
    XDEBUG_DEFINE_FUNC(XLAudioToESDAudio);
	switch (xl_audio_type)
    {
	case XL_AUDIO_MPEG1_2:
	    return ESD_AUDIO;
	    break;
	case XL_AUDIO_MPEG2:
	    return ESD_AUDIO_MPEG2_AAC; /* ? */
	    break;
	case XL_AUDIO_MPEG4_AAC:
	    return ESD_AUDIO_MPEG4_HE_AAC; /* ? */
	    break;
	case XL_AUDIO_AC3_DD:
	    return ESD_AUDIO_AC3;
	    break;
	case XL_AUDIO_AC3_DD_PLUS:
	    return ESD_AUDIO_DOLBY_PLUS;
	    break;
	case XL_AUDIO_LAST:
	default:
	    XDEBUG_ERROR_0(0u,"XLAudioToESDAudio failed, unsupported audio type!!!");
	    return 0;
	    break;
    }
}

char *XLVideoToString(XL_ENCODING_TYPE xl_video_type)
{
    switch (xl_video_type)
    {
	case XL_ENCODING_MPEG2_SD:
	    return "mp2sd";
	    break;
	case XL_ENCODING_MPEG2_HD:
	    return "mp2hd";
	    break;
	case XL_ENCODING_AVC_SD:
	    return "mp4sd";
	    break;
	case XL_ENCODING_AVC_HD:
	    return "mp4hd";
	    break;
	default:
	    return "invalid video encoding";
	    break;
    }
}

XL_ENCODING_TYPE StringToEsdVideo(const char *video_enc_string)
{
    if (strstr(video_enc_string, "mp2sd"))
	return ESD_VIDEO;
    else if (strstr(video_enc_string, "mp2hd"))
	return ESD_VIDEO_HD;
    else if (strstr(video_enc_string, "mp4sd"))
	return ESD_VIDEO_MPEG4;
    else if (strstr(video_enc_string, "mp4hd"))
	return ESD_VIDEO_MPEG4_HD;
    else
	return -1;
}

char *XLAudioToString(XL_AUDIO_TYPE xl_audio_type)
{
    switch (xl_audio_type)
    {
	case XL_AUDIO_MPEG1_2:
	    return "mp1";
	    break;
	case XL_AUDIO_MPEG2:
	    return "mp2";
	    break;
	case XL_AUDIO_MPEG4_AAC:
	    return "aac";
	    break;
	case XL_AUDIO_AC3_DD:
	    return "ac3";
	    break;
	case XL_AUDIO_AC3_DD_PLUS:
	    return "ac+";
	    break;
	case XL_AUDIO_LAST:
	default:
	    return "invalid audio encoding";
	    break;
    }
}

XL_AUDIO_TYPE StringToEsdAudio(const char *audio_enc_string)
{
    if (strstr(audio_enc_string, "mp1"))
	return ESD_AUDIO;
    else if (strstr(audio_enc_string, "mp2"))
	return ESD_AUDIO_MPEG2_AAC;
    else if (strstr(audio_enc_string, "aac"))
	return ESD_AUDIO_MPEG4_HE_AAC;
    else if (strstr(audio_enc_string, "ac3"))
	return ESD_AUDIO_AC3;
    else if (strstr(audio_enc_string, "ac+"))
	return ESD_AUDIO_DOLBY_PLUS;
    else
	return -1;
}

static int XLVideoToESDVideo(XL_ENCODING_TYPE xl_video_type)
{
    XDEBUG_DEFINE_FUNC(XLVideoToESDVideo);
	switch (xl_video_type)
    {
	case XL_ENCODING_MPEG2_SD:
	    return ESD_VIDEO;
	    break;
	case XL_ENCODING_MPEG2_HD:
	    return ESD_VIDEO_HD;
	    break;
	case XL_ENCODING_AVC_SD:
	    return ESD_VIDEO_MPEG4;
	    break;
	case XL_ENCODING_AVC_HD:
	    return ESD_VIDEO_MPEG4_HD;
	    break;
	default:
	    XDEBUG_ERROR_1(0u,"XLVideoToESDVideo failed, unsupported video type (video type = %d)!!! ", xl_video_type);
	    return 0;
	    break;
    }
}

/*===========================================================================*/
XL_STATUS XL_LiveClose(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_LiveClose);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    RF_FRONT_ENDS front_end;
#if defined(SAT_FRONTEND_SUPPORTED)
	front_end = SATELLITE;
#elif defined(CABLE_FRONTEND_SUPPORTED)
	front_end = CABLE;
#endif

    XDEBUG_MILESTONE_1(0u,"XL_LiveClose(xCon=%d).", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveClose: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_LiveClose: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_LiveClose: FileTag:%d",g_fileTag[xCon]);
     
    /* close also playback in live */
/*    if (PlayInLiveXcon != 0)
      {
      XL_FreePlayInLive(PlayInLiveXcon);
      
      }*/
    

    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveClose: HDIDemuxUnrouteXt(demux=%d) failed!", demux );
        return X_ERROR;
    }

 
    /* Deactivate the tuner providing the Live stream */
    if( HDIDeactivateRfFrontEndXt( xCon, front_end, producer ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_LiveClose: HDIDeactivateRfFrontEndXt(xCon=%d, tuner=%d) failed!", xCon, producer );
        return XL_ERROR;
    }

    /* Disable the decoder use for Live viewing */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveClose: HDIDisableDecoderXt(decoder=%d) failed! ", consumer );
        return X_ERROR;
    }

    /* FELIXJ - Reset the flag */ 
    LiveAVFlags = 0;

    /* re-initalize playlist_handle */
/*   if (playlist_handle != ILLEGAL_PL_ID)
    {
	PLO_DeletePlaylist(playlist_handle);
	playlist_handle = ILLEGAL_PL_ID;
	PLE_TEST_SetGlobalHandle(ILLEGAL_PL_ID);
	}*/
    
    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveStart(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_LiveStart);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    UBYTE signalStregth=0;
    
    XDEBUG_MILESTONE_1(0u,"XL_LiveStart(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveStart: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_LiveStart: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_LiveStart: FileTag:%d ",g_fileTag[xCon]);
//    if (HDISetAudioFormatXt(consumer, HDMI, HDI_MPEG_PCM_FORMAT) == FEATURE_NOT_SUPPORTED)
    {
//	XDEBUG_MILESTONE_1(0u,"XL_LiveStart: HDISetAudioFormatXt(decoder=%d, HDI_SPDIF, HDI_MPEG_PCM_FORMAT) = FEATURE_NOT_SUPPORTED !\n", consumer );
	if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
//	if (HDISetDigitalAudioSourceXt(consumer, IEC958_OUTPUT, DECODED_PCM) != OK) {
	    XDEBUG_ERROR_1(0u,"XL_LiveStart: HDISetIEC958AudioSourceXt(decoder=%d) failed! ", consumer );
	    return XL_ERROR;
	}
    }

    /* Normally the system would wait for an OK from CA point of view
     * before starting audio and video */

    /* Start streaming Video to the decoder */
    /* FELIXJ - Start Video only when it is available */
    if(LiveAVFlags & VIDEO_AVAILIBLE)
    {
        if( HDIStartVideoXt( consumer ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveStart: HDIStartVideoXt(decoder=%d) failed! ", consumer );
            return XL_ERROR;
        }
    }

    /* FELIXJ - Start Audio only when it is available */
    if(LiveAVFlags & AUDIO_AVAILIBLE)
    {
        /* Start streaming Audio to the decoder */
        if( HDIStartAudioXt( consumer ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveStart: HDIStartAudioXt() failed! ", consumer );
            return XL_ERROR;
        }
    }

	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_WARNING_1(0u,"XL_LiveStart: HDIEnableSyncs() failed! ", consumer );
	}

	if( HDIEnableVideoXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_LiveStart: HDIEnableVideoXt() failed! ", consumer );
	}

	if( HDIEnableVideoPlaneXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_LiveStart: HDIEnableVideoPlaneXt() failed! ", consumer );
	}

    if( HDISetAudioMute(FALSE))
	{
		XDEBUG_ERROR_1(0u,"XL_LiveStart: HDISetAudioMute() failed! ", consumer );
	}
    
	/* This is just to get the signal strength. */
	if(HDIGetRfSignalStrengthXt(CABLE,producer,&signalStregth) == OK)
	{
		XDEBUG_MILESTONE_1(0u,"HDIGetRfSignalStrengthXt Signal Strength = %d ",signalStregth);
	}
	else
	{
		XDEBUG_ERROR_0(0u,"HDIGetRfSignalStrengthXt: Error in getting RF signal Strength ");
	}
    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveStop(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_LiveStop);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_LiveStop(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveStop: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_LiveStop: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_LiveStop: FileTag:%d ",g_fileTag[xCon]);

    /* FELIXJ - Start Video only when it is available */
    if(LiveAVFlags & VIDEO_AVAILIBLE)
    {    
        /* Stop decoding video */
        if( HDIStopVideoXt( consumer, FZ_BLACK ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveStop: HDIStopVideoXt(decoder=%d) failed! ", consumer );
            return XL_ERROR;
        }
    }

    /* FELIXJ - Start Audio only when it is available */
    if(LiveAVFlags & AUDIO_AVAILIBLE)
    {
        /* Stop decoding audio */
        if( HDIStopAudioXt( consumer ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveStop: HDIStopAudioXt(decoder=%d) failed! ", consumer );
            return XL_ERROR;
        }
    }

    return XL_OK;
}

/*===========================================================================*/

// void XL_PrintVersion()
// {
    // XDEBUG_DEFINE_FUNC(XL_PrintVersion);
	// XDEBUG_MILESTONE_1(0u,"%s ", HelloString );
// }

#ifdef XTVSER_FEATURE_XADS
XSTATUS XM_C2L(XCONNECTION xCon)
{
	XDEBUG_DEFINE_FUNC(XM_C2L);
	XDEBUG_MILESTONE_1(0u,"C2L !!! %u", xCon);
	PlayStop(xCon);
	//TODO TODO
	//XDEBUG_MILESTONE_1(0u,"resetting handle to %d for Live", playlist_handle);
	LiveStart(NULL);
	return XSTATUS_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlaylistLoad(XUCHAR *filename)
{
	XDEBUG_DEFINE_FUNC(XL_PlaylistLoad);
	XL_STATUS xl_status = XL_OK;
	XBOOL create_playlist;
 	PL_ID pl_id = ILLEGAL_PL_ID; 
 	PLE_TEST_GetGlobalHandle(&pl_id); 
/* 	assert( (pGlobalCurrentHandle==NULL) || (pGlobalCurrentHandle==&GlobalRunHandle) ); */
//	assert(playlist_handle != ILLEGAL_PL_ID);

	if (pl_id == ILLEGAL_PL_ID)
	{
	    create_playlist= XTRUE;
	}
	else
	{
	    create_playlist = XFALSE;
	}

	xl_status = PLO_CreateFromFile(filename, &pl_id, create_playlist);
	{
	    if (xl_status!=XL_OK) {
		XDEBUG_MILESTONE_3(0u,"PLO_CreateFromFile (filename = %s, handle = %d, create_new = %d)", 
			       filename, pl_id, XFALSE);
		pl_id = ILLEGAL_PL_ID;
	    }
	    playlist_handle = pl_id;
	}
	return xl_status;
}


/* HDI_STATUS COREConfigureAdPlaybackConn(XCONNECTION live_xconnection, PL_ID pl_id, XCONNECTION *ppb_xconnection) */
XSTATUS AdPlay_CONN_Configure (_in_ XCONNECTION     live_xconnection, 
			       _in_ const XLOCATOR  *p_src_cfg, 
			       _out_ XCONNECTION    *ppb_xconnection)
{
	XDEBUG_DEFINE_FUNC(AdPlay_CONN_Configure);
    //assert playlist_handle = pl_id ?
    LiveXcon = live_xconnection; // store for deallocate
    PlayInLiveXcon = LiveXcon + PLAYBACK_XCON_OFFSET;
    *ppb_xconnection = PlayInLiveXcon;

    OSQEasyPost(&PlayInLiveXcon, sizeof(PlayInLiveXcon), XL_EV_QUEUE,XL_API, XL_TASK, (ULONG)XL_MESSAGE_OPEN_PLAY_IN_LIVE);

    XDEBUG_MILESTONE_3(0u,"XL_COREConfigureAdPlaybackConn live_xcon = %d, pl_id = %d ",
		   live_xconnection, p_src_cfg->type.playlist.playlist_id,
		   *ppb_xconnection);
    
    return XSTATUS_OK;
}

XL_OpenPlayInLive(XCONNECTION play_in_live_xcon)
{
    XDEBUG_DEFINE_FUNC(XL_OpenPlayInLive);
    char *file_name = "play_in_live_file";
    
    XDEBUG_MILESTONE_1(0u,"XL_OpenPlayInLive play_in_live_xcon = %u", play_in_live_xcon);
    
    /* First we open the playback */
    if( HDIOpenPlayXt(play_in_live_xcon, file_name, (TAG*)&play_in_live_handle ) != OK ) {
	XDEBUG_ERROR_2(0u,"COREConfigureAdPlaybackConn: HDIOpenPlayXt(play_in_live_xcon=%d, fileName=\"%s\") failed! ",
		       play_in_live_xcon, file_name );
    }
    
    /* Now after both source (tuner), and destination (file) are opened
     * we route the demux */
    if( HDIDemuxRouteXt( PLAY_IN_LIVE_DEMUX, play_in_live_xcon, PDT_FILE, 0, CDT_DECODER, PLAY_IN_LIVE_DECODER) != OK ) {
	XDEBUG_ERROR_4(0u,"XL_PlayOpen: HDIDemuxRouteXt(demux=%d,play_in_live_xcon=%d,fileTag=%d,decoder=%d) failed! ",
		       PLAY_IN_LIVE_DEMUX, play_in_live_xcon, play_in_live_handle, PLAY_IN_LIVE_DECODER );
	HDICloseFileXt( (TAG)play_in_live_handle );
	
/*         HDIDisableDecoderXt( decoder ); */
	return XL_ERROR;
    }
    
    PLE_AdPlaybackConfigured(play_in_live_xcon, 0); //2nd param - status ?
    
}


XSTATUS AdPlay_CONN_Free (_in_ XCONNECTION     xconnection)
{
	
    XDEBUG_DEFINE_FUNC(AdPlay_CONN_Free);
    OSQEasyPost(&xconnection, sizeof(xconnection), XL_EV_QUEUE,XL_API, XL_TASK, (ULONG)XL_MESSAGE_FREE_PLAY_IN_LIVE);

    XDEBUG_MILESTONE_1(0u,"AdPlay_CONN_FREE xcon = %d, pl_id = %d ",
		   xconnection);

    
    return XSTATUS_OK;
}

HDI_STATUS XL_FreePlayInLive(XCONNECTION play_in_live_xcon)
{
    XDEBUG_DEFINE_FUNC(XL_FreePlayInLive);
    XDEBUG_MILESTONE_1(0u,"XL_FreePlayInLive play_in_live_xcon = %u", play_in_live_xcon);
        
    /* Now after both source (tuner), and destination (file) are opened
     * we route the demux */
    HDICloseFileXt( (TAG)play_in_live_xcon );


    if( HDIDemuxUnrouteXt(PLAY_IN_LIVE_DEMUX) != OK ) {
	XDEBUG_ERROR_1(0u,"XL_FreePlayInLive: HDIDemuxUnRouteXt(play_in_live_xcon=%d) failed! ",
		       play_in_live_xcon);
	return XL_ERROR;
    }
    
    PLE_AdPlaybackConnFreed(play_in_live_xcon, 0); //2nd param - status ?
    
}


HDI_STATUS COREDeallocateAdPlaybackConn(PL_ID pl_id)
{
	HDI_STATUS hdi_status = 0;
	//if playback -close file
	//hdi_status = HDIDemuxUnRoute(pbdemux, pbxcon=LiveXcon+PLAYBACK_XCON_OFFSET);
	PLE_AdPlaybackConnFreed(PlayInLiveXcon, 0);
}

#endif //XTVSER_FEATURE_XADS



void IP_CALL_BACK(XCONNECTION xconnection, SHIM_IP_EVENT_TYPE event, void *payload, UBYTE payload_size)
{ 

    XDEBUG_DEFINE_FUNC(IP_CALL_BACK);
    XBOOL send=XTRUE;
	EOF_BOF_MESSAGE aMessage;
	aMessage.xconnection = xconnection;
   
	switch (event)
	{
		case SHIM_IP_VOD_EV_EOF:	
			aMessage.fileStatus = LLT_FILE_EOF;
		break;
		case SHIM_IP_VOD_EV_BOF:
			aMessage.fileStatus = LLT_FILE_START_OF_FILE;
	    break;
		case SHIM_IP_EVENT_TYPE_SET_SPEED:
			aMessage.fileStatus = LLT_SPEED_SET;
	    break;
		case SHIM_IP_ITEM_EVENT_UNDERFLOW:
			aMessage.fileStatus = LLT_UNDERFLOW;
	    break;
		case SHIM_IP_ITEM_EVENT_UNDERFLOW_RECOVERED:
			send = XFALSE;
			aMessage.fileStatus = LLT_UNDERFLOW_RECOVERED;
	    break;
		case SHIM_IP_EVENT_TYPE_SET_POSITION:
			aMessage.fileStatus = LLT_SET_POSITION;
			XDEBUG_MILESTONE_0(0u,"got SHIM_IP_EVENT_TYPE_SET_POSITION ");
	    break;
		#ifdef LLT_NON_TS
		case SHIM_IP_EVENT_TYPE_DURATION:
			aMessage.fileStatus = LLT_DURATION;
			non_Ts_Duation=((SHIM_IP_NW_DURATION*)payload)->duration;
			
			XDEBUG_MILESTONE_3(0u,"got SHIM_IP_EVENT_TYPE_DURATION duration %d xcon %d duration_status %d",non_Ts_Duation,xconnection,((SHIM_IP_NW_DURATION*)payload)->duration_status);
			
	    break;
		#endif
		case SHIM_IP_EVENT_TYPE_ROUTE_COMPLETED:
			XDEBUG_MILESTONE_0(0u,"MS_Prepare Item completed");
			break;
        default:
			send=XFALSE; 
		break;
	}
	if (send){
		X_NDS_OS_Send_MessageEx(ShimMessageParserHandle,(void *)&aMessage,sizeof( EOF_BOF_MESSAGE));
		XDEBUG_MILESTONE_2(0u,"IP_CALL_BACK: xconnection : %d fileStatus %d ",aMessage.xconnection,aMessage.fileStatus);}
}
/*===========================================================================*/

XL_STATUS XL_StreamOpen_OTT(XCONNECTION             xCon,
                        XUCHAR                  *url,
                        XULONG                  *fileTag,
                        XULONG                  decoder,
                        XULONG                  demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList )
{ 
	XDEBUG_DEFINE_FUNC(XL_StreamOpen_OTT);
	XDEBUG_MILESTONE_0(0u,"start XL_StreamOpen_OTT ");
	ESDESC	pids[1];
	int		i;
    XL_STREAM_CONFIG stream_config;
    SHIM_OPEN_PARAMS params;
	//params.type=XCON_TYPE_OTT;
	params.type=XCON_TYPE_HTTP;
/*	if (xlPidList[0].pid==0x2e)   
	{
		strcpy(params.open_params.http_params.url_path,"http://10.62.6.195/2");		
		printf("zahi: using http://10.62.6.195/2 url");
	}
	else
	if (xlPidList[0].pid==0x245)
	{
		strcpy(params.open_params.http_params.url_path,"http://10.62.6.195/2");
		printf("zahi: using http://10.62.6.195/2 url");			
		//strcpy(params.open_params.http_params.url_path,"http://10.62.6.195/vod");
		//printf("zahi: using http://10.62.6.195/vod url");
		//strcpy(params.open_params.http_params.url_path,"http://10.62.6.195/1");
		//printf("zahi: using http://10.62.6.195/1 url");		
	}
	else
	if (xlPidList[0].pid==0x2d)
	{
		strcpy(params.open_params.http_params.url_path,"http://10.43.35.64/5");		
		printf("zahi: using http://10.43.35.64/5 url");
		//strcpy(params.open_params.http_params.url_path,"http://10.43.35.64/2");		
		//printf("zahi: using http://10.43.35.64/2 url");
	}*/
	  strcpy((char *)params.open_params.http_params.params,"src_offset=\"0\"");
	  strcpy((char *)params.open_params.http_params.url_path,(char *)url);
    XDEBUG_MILESTONE_4(0u,"XL_StreamOpen(xCon=%d,url=\"%s\",decoder=%d,demux=%d). ", xCon, url, decoder, demux);

    if (HDISetOperatingMode (NORMAL_MODE) != OK )
      {
      XDEBUG_ERROR_0(0u,"XL_StreamOpen: HDISetOperatingMode failed! ");
	  return XL_ERROR;
      }
    
    /* First we open the playback */
	/*
    if( HDIOpenPlayXt( xCon, fileName, (TAG*)&g_fileTag[xCon] ) != OK ) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDIOpenPlayXt(xCon=%d, fileName=\"%s\") failed!\n", xCon, fileName );
        return XL_ERROR;
    }
    */
	if( HDISHIM_OpenPlayXt(xCon,&params,(TAG*)&g_fileTag[xCon])!= OK ) 
	{
		XDEBUG_ERROR_0(0u,"error XL_StreamOpen:HDISHIM_OpenPlayXt failed");
		//XDEBUG_MILESTONE_4(0u,"error parameters are:xCon=%d,url=\"%s\",url=\"%s\"",xCon,params.open_params.http_params.url_path,params.open_params.http_params.params,(TAG*)&g_fileTag[xCon]);
		return XL_ERROR;
	}
    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XDEBUG_ERROR_0(0u,"XL_StreamOpen: HARMONIZER_GetXConStreamConfig failed! ");    
        return XL_ERROR;
    }
    else
    {
        TestModulation.frequency = stream_config.tuningConfig.frequency;
        TestModulation.modulation = QPSK_SPECT_NON_INV;
        TestRate.code_rate = stream_config.tuningConfig.FEC;
        TestRate.symbol_rate = stream_config.tuningConfig.symbol_rate;
        TestRate.rate_params_index = (TAG)0;

        XDEBUG_MILESTONE_7(0u,"XL_StreamOpen: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %d \n \
                                                                        Coding = %d \n \
                                                                        Transport = %d ",
                                                                        xCon,
                                                                        stream_config.tuningConfig.frequency,
                                                                        stream_config.tuningConfig.symbol_rate,
                                                                        stream_config.tuningConfig.polarity,
                                                                        stream_config.tuningConfig.FEC,
                                                                        stream_config.coding,
                                                                        stream_config.transport);
    }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"XL_StreamOpen: Set FileTag: old=%d ",*fileTag);

    /* Enable the decoder and assosiate it to the xConnection */
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_StreamOpen: HDIEnableDecoderXt(xConn=%d, decoder=%d) failed! ", xCon, decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
    }

    /* Now after both source (tuner), and destination (file) are opened
     * we route the demux */
     if( HDIDemuxRouteXt( demux, xCon, PDT_MEMORYFRONTEND, 1, CDT_DECODER, decoder) != OK ) 
     { 
	
       XDEBUG_ERROR_4(0u,"XL_StreamOpen_OTT: HDIDemuxRouteXt(demux=%d,xCon=%d,fileTag=%d,decoder=%d) failed! ", demux, xCon, g_fileTag[xCon], decoder );
       HDICloseFileXt( (TAG)g_fileTag[xCon] );
       HDIDisableDecoderXt( decoder );
       return XL_ERROR;
     }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"XL_StreamOpen: Set FileTag: new=%d ",*fileTag);
	// OTT : first check that pmt proccessing call has been arrived 
	if (get_PMT_called() == 0)
	{
		do
		{
			X_NDS_OS_Time_Delay(100);
			XDEBUG_MILESTONE_0(0u,"Wait 1 sec then check if PMT was called");
		}
		while (get_PMT_called() == 0);
	}
	/* OTT : check that setCompStatus call has been arrived */
	if ((get_setCompStatus_called() == 0) && ((char *)url==((char *)(&"http://10.62.6.195/2"))))//what does this mean avi ?????
	{
		do
		{
			X_NDS_OS_Time_Delay(100);
			XDEBUG_MILESTONE_0(0u,"Wait 1 sec then check if setCompStatus was called");
		}
		while (get_setCompStatus_called() == 0);
	}		
     /* And finally set the pids for this playback */
    PlaybackAVFlags = 0;
   /* And finally set the pids for this playback */
	for( i = 0; i < numPids; i++) {
		/* Pid */
        pids[0].es_pid = xlPidList[i].pid;
		/* Pid Type */
		switch(xlPidList[i].pidType) {
			case XL_PID_TYPE_VIDEO :
                if((stream_config.coding == XL_ENCODING_AVC_HD) ||
                   (stream_config.coding == XL_ENCODING_AVC_SD))
                {
                    pids[0].type    = ESD_VIDEO_MPEG4;
                }
                else
                {
                    //pids[0].type    = ESD_VIDEO;
					pids[0].type    = ESD_VIDEO_MPEG4;
                }
                PlaybackAVFlags |= VIDEO_AVAILIBLE;
				break;
			case XL_PID_TYPE_AUDIO :
				if((stream_config.coding == XL_ENCODING_AVC_HD) ||
                   (stream_config.coding == XL_ENCODING_AVC_SD))
                {
                    //pids[0].type    = ESD_AUDIO_MPEG4;
					pids[0].type    = ESD_AUDIO_MPEG2_AAC;
                }
                else
                {
                    //pids[0].type = ESD_AUDIO;
					pids[0].type    = ESD_AUDIO_MPEG2_AAC;
                }
                PlaybackAVFlags |= AUDIO_AVAILIBLE;
				break;
			// case XL_PID_TYPE_PCR :
				// pids[0].type = ESD_PCR;
				// break;
			// case XL_PID_TYPE_DATA :
				// pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
				// break;
		}
		if( HDISetConsumerPidsXt(demux, 1, pids)!= OK ) 
		{
            XDEBUG_ERROR_2(0u,"XL_StreamOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed! ", demux, pids[0].es_pid );
            return XL_ERROR;
        }
	}	

		//hdi_status = HDISetConsumerPidsXt(DEVICE_NO vdemux_id, UBYTE no_components, ESDESC *pid_list); hardoded meanwhile;
		// sending first pid (we were asked to separate the sendign of the pids
		/*pid_list[0].type = ESD_VIDEO_MPEG4;
		pid_list[0].es_pid = 0x2e;
	    if( HDISetConsumerPidsXt(2, 1, &pid_list)!= OK ) //HDISetConsumerPidsXt( demux, 1, pids ) != OK ) 
		{
            XDEBUG_MILESTONE_2(0u,"XL_StreamOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed!\n", demux, pids[0].es_pid );
            return XL_ERROR;
        }
		// sending the second pid		
		pid_list[0].type = ESD_AUDIO_MPEG2_AAC;
		pid_list[0].es_pid = 0x2f;	
		if( HDISetConsumerPidsXt(2, 1, &pid_list)!= OK ) 
		{
            XDEBUG_MILESTONE_2(0u,"XL_StreamOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed!\n", demux, pids[0].es_pid );
            return XL_ERROR;
        }
		*/
		
      if(  HDISHIM_RegisterIPEventCb(xCon,IP_CALL_BACK)!=OK){
	       XDEBUG_ERROR_1(0u,"XL_StreamOpen: HDISHIM_RegisterIPEventCb(xCon=%d)  failed! ", xCon );
            return XL_ERROR;
	   }
    /* Set initial speed */
	/*
    if ( HDISetPlaySpeedXt( (TAG)g_fileTag[xCon], (XLONG)1000 ) != OK) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDISetPlaySpeedXt(fileTag=%d,speed=%d) failed!\n", g_fileTag[xCon], 1000 );
        return XL_ERROR;
    }*/
    /* set initial position */
	/*
    if (HDISetPlayPositionXt( (TAG)g_fileTag[xCon], FILE_START, 0 ) != OK) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDISetPlayPositionXt(fileTag=%d,position=%d) failed!\n", g_fileTag[xCon], 0 );
        return XL_ERROR;
    }
    */
#ifdef PACE_ONLY
	if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) 
	{
	     XDEBUG_ERROR_0(0u,"XL_StreamOpen: HDISetAVRoutingMode failed! " );
       	 return XL_ERROR;
	}
#endif
    return XL_OK;
}

/*===========================================================================*/     
XL_STATUS XL_StreamStart_OTT(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_StreamStart_OTT);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_StreamStart_OTT(xCon=%d). ", xCon);


    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamStart_OTT: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"XL_StreamStart_OTT: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_StreamStart_OTT: FileTag:%d ",g_fileTag[xCon]);

    if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
        XDEBUG_ERROR_1(0u,"XL_StreamStart_OTT: HDISetIEC958AudioSourceXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
    }


    /* Normally the system would wait for an OK from CA point of view
     * before starting audio and video */

    /* Start streaming Video to the decoder */ 
	/*
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
   	 if( HDIStartVideoXt( consumer ) != OK ) {
         XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDIStartVideoXt(decoder=%d) failed!\n", consumer );
         return XL_ERROR;
       }
    }
*/
    /* Start streaming Audio to the decoder */
    /* Start streaming Audio to the decoder */
	/*
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
    if( HDIStartAudioXt( consumer ) != OK ) {
        XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDIStartAudioXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
    }
*/
/*
	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_MILESTONE_1(0u,"XL_PlayStart: XL_LiveStart: HDIEnableSyncs(decoder=%d) failed!\n", consumer );
	}

	if( HDISetAudioMute(FALSE))
	{
		XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDISetAudioMute(decoder=%d) failed!\n", consumer );
	}
    }
*/
    /* Start the playback */
    if( HDIStartPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamStart_OTT: HDIStartPlayXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return XL_ERROR;
    }
	// not relevant for OTT only for media share
    //if (HDISHIM_PMTProcessingComplete(xCon) != OK){XDEBUG_MILESTONE_1(0u,"XL_StreamStart: HDISHIM_PMTProcessingComplete(xcon=%d) failed!\n", xCon );
        //return XL_ERROR;}
		
	if(PlaybackAVFlags & VIDEO_AVAILIBLE) {  
   	 if( HDIStartVideoXt( consumer ) != OK ) {
         XDEBUG_ERROR_1(0u,"XL_StreamStart_OTT: HDIStartVideoXt(decoder=%d) failed! ", consumer );
         return XL_ERROR;
       }
    }
	if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
    if( HDIStartAudioXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamStart_OTT: HDIStartAudioXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
    }
	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_WARNING_1(0u,"XL_StreamStart_OTT: HDIEnableSyncs(decoder=%d) failed! ", consumer );
	}

	if( HDISetAudioMute(FALSE))
	{
		XDEBUG_ERROR_1(0u,"XL_StreamStart_OTT: HDISetAudioMute(decoder=%d) failed! ", consumer );
	}
    }
	
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
	if( HDIEnableVideoXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_StreamStart_OTT: HDIEnableVideoXt(decoder=%d) failed! ", consumer );
	}

	if( HDIEnableVideoPlaneXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_StreamStart_OTT: HDIEnableVideoPlaneXt(decoder=%d) failed! ", consumer );
	}
    }

    return XL_OK;
}

/*===========================================================================*/   
XL_STATUS XL_StreamClose_OTT(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_StreamClose_OTT);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    XDEBUG_MILESTONE_1(0u,"XL_StreamClose_OTT(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamClose_OTT: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"XL_StreamClose_OTT: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_StreamClose_OTT: FileTag:%d ",g_fileTag[xCon]);

    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamClose_OTT: HDIDemuxUnrouteXt(demux=%d) failed! ", demux );
        return X_ERROR;
    }
    XDEBUG_MILESTONE_1(0u,"XL_StreamClose_OTT: HDIDemuxUnrouteXt(demux=%d) passed ", demux );
    /* Close the recorded file */
    if( HDICloseFileXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamClose_OTT: HDICloseFileXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return X_ERROR;
    }
    XDEBUG_MILESTONE_1(0u,"XL_StreamClose_OTT: HDICloseFileXt(fileTag=%d) passed ", g_fileTag[xCon] );
		
    /* Disable the decoder we we used for playback */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamClose_OTT: HDIDisableDecoderXt(decoder=%d) failed! ", consumer );
        return X_ERROR;
    }
    XDEBUG_MILESTONE_1(0u,"XL_StreamClose_OTT: HDIDisableDecoderXt(decoder=%d) passed ", consumer );
	set_PMT_called(0);
    return XL_OK;
}

/*===========================================================================*/


XL_STATUS XL_StreamStop_OTT(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_StreamStop_OTT);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_StreamStop_OTT(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamStop_OTT: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }
 	
    XDEBUG_MILESTONE_6(0u,"XL_StreamStop_OTT: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_StreamStop_OTT: FileTag:%d ",g_fileTag[xCon]);

    /* Stop decoding video */
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
     if( HDIStopVideoXt( consumer, FZ_BLACK ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamStop_OTT: HDIStopVideoXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
     }
    }

    /* Stop decoding audio */
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
     if( HDIStopAudioXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamStop_OTT: HDIStopAudioXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
     }
    }
     XDEBUG_MILESTONE_1(0u,"XL_StreamStop_OTT: HDIStopAudioXt(decoder=%d) passed ", consumer ); 	
    /* Stop playback */
    if( HDIStopPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamStop_OTT: HDIStopPlayXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return XL_ERROR;
    }
    return XL_OK;
}
/*===========================================================================*/
XL_STATUS XL_Play_NETOpen(  XCONNECTION             xCon,
                        XUCHAR                  *url,
                        XULONG                  *fileTag,
                        XULONG                  decoder,
                        XULONG                  demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList, 
                        XLONG       	position         )
{
    XDEBUG_DEFINE_FUNC(XL_Play_NETOpen);
	ESDESC	pids[1];
	int		i;
    XL_STREAM_CONFIG stream_config;
    SHIM_OPEN_PARAMS params;
	params.type=XCON_TYPE_HTTP;
	char last_viewed_time_position[11]={'\0','\0','\0','\0','\0','\0','\0','\0','\0','\0','\0'};
	//strcpy(params.open_params.http_params.url_path,"http://10.63.25.12:41952/getres/1421/_file_.ts");
	strcpy((char *)params.open_params.http_params.url_path,(char *)url);
	//27 dresses 5304320
	//8185856 s202_5
	sprintf (last_viewed_time_position, "%ld", position);
	strcpy((char *)params.open_params.http_params.params,"last_viewed_time_position=\"");//last_viewed_byte_position=\"757C00\" ") average_bitrate_in_bps=\"3825787\";
	strcat((char *)params.open_params.http_params.params,last_viewed_time_position);
	strcat((char *)params.open_params.http_params.params,"\"");
    XDEBUG_MILESTONE_4(0u,"XL_Play_NETOpen(xCon=%d,url=\"%s\",decoder=%d,demux=%d). ", xCon, url, decoder, demux);

    if (HDISetOperatingMode (NORMAL_MODE) != OK )
      {
      XDEBUG_ERROR_0(0u,"XL_Play_NETOpen: HDISetOperatingMode failed!");
	  return XL_ERROR;
      }
    
    /* First we open the playback */
	/*
    if( HDIOpenPlayXt( xCon, fileName, (TAG*)&g_fileTag[xCon] ) != OK ) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDIOpenPlayXt(xCon=%d, fileName=\"%s\") failed!\n", xCon, fileName );
        return XL_ERROR;
    }
    */
	if( HDISHIM_OpenPlayXt(xCon,&params,(TAG*)&g_fileTag[xCon])!= OK ) 
	{
		XDEBUG_ERROR_0(0u,"XL_Play_NETOpen:HDISHIM_OpenPlayXt failed");
		return XL_ERROR;
	}
    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XDEBUG_ERROR_0(0u,"XL_Play_NETOpen: HARMONIZER_GetXConStreamConfig failed!");    
        return XL_ERROR;
    }
    else
    {
        TestModulation.frequency = stream_config.tuningConfig.frequency;
        TestModulation.modulation = QPSK_SPECT_NON_INV;
        TestRate.code_rate = stream_config.tuningConfig.FEC;
        TestRate.symbol_rate = stream_config.tuningConfig.symbol_rate;
        TestRate.rate_params_index = (TAG)0;

        XDEBUG_MILESTONE_7(0u,"XL_Play_NETOpen: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %d \n \
                                                                        Coding = %d \n \
                                                                        Transport = %d \n",
                                                                        xCon,
                                                                        stream_config.tuningConfig.frequency,
                                                                        stream_config.tuningConfig.symbol_rate,
                                                                        stream_config.tuningConfig.polarity,
                                                                        stream_config.tuningConfig.FEC,
                                                                        stream_config.coding,
                                                                        stream_config.transport);
    }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"XL_Play_NETOpen: Set FileTag: old=%d ",*fileTag);

    /* Enable the decoder and assosiate it to the xConnection */
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_Play_NETOpen: HDIEnableDecoderXt(xConn=%d, decoder=%d) failed! ", xCon, decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
    }

    /* Now after both source (tuner), and destination (file) are opened
     * we route the demux */
    if( HDIDemuxRouteXt( demux, xCon, PDT_FILE, 0, CDT_DECODER, decoder) != OK ) {
        XDEBUG_ERROR_4(0u,"XL_Play_NETOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,fileTag=%d,decoder=%d) failed! ", demux, xCon, g_fileTag[xCon], decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        HDIDisableDecoderXt( decoder );
        return XL_ERROR;
    }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"XL_Play_NETOpen: Set FileTag: new=%d ",*fileTag);
// #ifdef XTVSER_FEATURE_XADS
    // PLE_TEST_GetPLID(xCon, &playlist_handle);
	// if (ILLEGAL_PL_ID==playlist_handle) {
		// PLE_TEST_GetInitialPlaylist(&playlist_handle, E_PL_PLAY, fileName);
		// PLE_TEST_Store(xCon, playlist_handle);
		// PLE_PlaylistCreated(xCon, playlist_handle);
	// }
	// XDEBUG_MILESTONE_5(0u,"XL_PlayOpen(xCon=%d,fileName=\"%s\",decoder=%d,demux=%d) playlist_handle=%d\n", 
				// xCon, fileName, decoder, demux, playlist_handle);
				
// #endif	    

     /* And finally set the pids for this playback */
    PlaybackAVFlags = 0;
   /* And finally set the pids for this playback */
	for( i = 0; i < numPids; i++) {
		/* Pid */
        pids[0].es_pid = xlPidList[i].pid;
		/* Pid Type */
		switch(xlPidList[i].pidType) {
			case XL_PID_TYPE_VIDEO :
			    pids[0].type    = XLVideoToESDVideo(stream_config.coding);
			    PlaybackAVFlags |= VIDEO_AVAILIBLE;
				break;
			case XL_PID_TYPE_AUDIO :
			    pids[0].type = XLAudioToESDAudio(stream_config.audioType);
			    if (pids[0].type != 0)
			    {
				PlaybackAVFlags |= AUDIO_AVAILIBLE;
			    }
				break;
			case XL_PID_TYPE_PCR :
				pids[0].type = ESD_PCR;
				break;
			//case XL_PID_TYPE_DATA :
			//	pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
			//	break;
		}

        if( HDISetConsumerPidsXt( demux, 1, pids ) != OK ) 
		{
            XDEBUG_ERROR_2(0u,"XL_Play_NETOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed! ", demux, pids[0].es_pid );
            return XL_ERROR;
        }
	}
      if(  HDISHIM_RegisterIPEventCb(xCon,IP_CALL_BACK)!=OK){
	       XDEBUG_ERROR_1(0u,"XL_Play_NETOpen: HDISHIM_RegisterIPEventCb(xCon=%d)  failed! ", xCon );
            return XL_ERROR;
	   }
    /* Set initial speed */
	/*
    if ( HDISetPlaySpeedXt( (TAG)g_fileTag[xCon], (XLONG)1000 ) != OK) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDISetPlaySpeedXt(fileTag=%d,speed=%d) failed!\n", g_fileTag[xCon], 1000 );
        return XL_ERROR;
    }*/
    /* set initial position */
	/*
    if (HDISetPlayPositionXt( (TAG)g_fileTag[xCon], FILE_START, 0 ) != OK) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDISetPlayPositionXt(fileTag=%d,position=%d) failed!\n", g_fileTag[xCon], 0 );
        return XL_ERROR;
    }
    */
#ifdef PACE_ONLY
	if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) 
	{
	     XDEBUG_ERROR_0(0u,"XL_Play_NETOpen: HDISetAVRoutingMode failed! " );
       	 return XL_ERROR;
	}
#endif
    return XL_OK;
}

/*===========================================================================*/     
XL_STATUS XL_Play_NETStart(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_Play_NETStart);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_Play_NETStart(xCon=%d). ", xCon);


    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_Play_NETStart: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"XL_Play_NETStart: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_Play_NETStart: FileTag:%d ",g_fileTag[xCon]);

    if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
        XDEBUG_ERROR_1(0u,"XL_Play_NETStart: HDISetIEC958AudioSourceXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
    }


    /* Normally the system would wait for an OK from CA point of view
     * before starting audio and video */

    /* Start streaming Video to the decoder */ 
	/*
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
   	 if( HDIStartVideoXt( consumer ) != OK ) {
         XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDIStartVideoXt(decoder=%d) failed!\n", consumer );
         return XL_ERROR;
       }
    }
*/
    /* Start streaming Audio to the decoder */
    /* Start streaming Audio to the decoder */
	/*
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
    if( HDIStartAudioXt( consumer ) != OK ) {
        XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDIStartAudioXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
    }
*/
/*
	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_MILESTONE_1(0u,"XL_PlayStart: XL_LiveStart: HDIEnableSyncs(decoder=%d) failed!\n", consumer );
	}

	if( HDISetAudioMute(FALSE))
	{
		XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDISetAudioMute(decoder=%d) failed!\n", consumer );
	}
    }
*/
    /* Start the playback */
    if( HDIStartPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_Play_NETStart: HDIStartPlayXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return XL_ERROR;
    }
    if (HDISHIM_PMTProcessingComplete(xCon) != OK){XDEBUG_ERROR_1(0u,"XL_StreamStart: HDISHIM_PMTProcessingComplete(xcon=%d) failed! ", xCon );
        return XL_ERROR;}
		
		if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
   	 if( HDIStartVideoXt( consumer ) != OK ) {
         XDEBUG_ERROR_1(0u,"XL_Play_NETStart: HDIStartVideoXt(decoder=%d) failed! ", consumer );
         return XL_ERROR;
       }
    }
	if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
    if( HDIStartAudioXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_Play_NETStart: HDIStartAudioXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
    }
	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_WARNING_1(0u,"XL_Play_NETStart: HDIEnableSyncs(decoder=%d) failed! ", consumer );
	}

	if( HDISetAudioMute(FALSE))
	{
		XDEBUG_ERROR_1(0u,"XL_Play_NETStart: HDISetAudioMute(decoder=%d) failed! ", consumer );
	}
    }
	
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
	if( HDIEnableVideoXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_Play_NETStart: HDIEnableVideoXt(decoder=%d) failed! ", consumer );
	}

	if( HDIEnableVideoPlaneXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_Play_NETStart: HDIEnableVideoPlaneXt(decoder=%d) failed! ", consumer );
	}
    }



    return XL_OK;
}

/*===========================================================================*/   
XL_STATUS XL_Play_NETClose(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_Play_NETClose);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_Play_NETClose(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_Play_NETClose: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_Play_NETClose: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_Play_NETClose: FileTag:%d ",g_fileTag[xCon]);

    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_Play_NETClose: HDIDemuxUnrouteXt(demux=%d) failed! ", demux );
        return X_ERROR;
    }
    /* Close the recorded file */
    if( HDICloseFileXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_Play_NETClose: HDICloseFileXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return X_ERROR;
    }

		
    /* Disable the decoder we we used for playback */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_Play_NETClose: HDIDisableDecoderXt(decoder=%d) failed! ", consumer );
        return X_ERROR;
    }

    return XL_OK;
}

/*==========================================================================================*/


XL_STATUS XL_Play_NETStop(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_Play_NETStop);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_Play_NETStop(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_Play_NETStop: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_Play_NETStop: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_Play_NETStop: FileTag:%d ",g_fileTag[xCon]);

    /* Stop decoding video */
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
     if( HDIStopVideoXt( consumer, FZ_BLACK ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_Play_NETStop: HDIStopVideoXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
     }
    }

    /* Stop decoding audio */
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
     if( HDIStopAudioXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_Play_NETStop: HDIStopAudioXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
     }
    }

    /* Stop playback */
    if( HDIStopPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_Play_NETStop: HDIStopPlayXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return XL_ERROR;
    }

    return XL_OK;
}
/*============================================================================*/
XL_STATUS XL_NON_TS_Open(  XCONNECTION             xCon,
                        XUCHAR                  *url,
                        XULONG                  *fileTag,
                        XULONG                  decoder,
                        XULONG                  demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList, 
                        XLONG       	position         )
{
    XDEBUG_DEFINE_FUNC(XL_NON_TS_Open);
	ESDESC	pids[1];
	int		i;
    XL_STREAM_CONFIG stream_config;
    SHIM_OPEN_PARAMS params;
	params.type=XCON_TYPE_HTTP;
	//strcpy(params.open_params.http_params.url_path,"http://10.63.25.12:41952/getres/1421/_file_.ts");
	strcpy((char *)params.open_params.http_params.url_path,(char *)url);
	strcpy((char *)params.open_params.http_params.params,"src_offset=\"0\"");
    XDEBUG_MILESTONE_4(0u,"XL_NON_TS_Open(xCon=%d,url=\"%s\",decoder=%d,demux=%d). ", xCon, url, decoder, demux);

    if (HDISetOperatingMode (NORMAL_MODE) != OK )
      {
      XDEBUG_ERROR_0(0u,"XL_NON_TS_Open: HDISetOperatingMode failed!");
	  return XL_ERROR;
      }
    
    /* First we open the playback */
	/*
    if( HDIOpenPlayXt( xCon, fileName, (TAG*)&g_fileTag[xCon] ) != OK ) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDIOpenPlayXt(xCon=%d, fileName=\"%s\") failed!\n", xCon, fileName );
        return XL_ERROR;
    }
    */
	if( HDISHIM_OpenPlayXt(xCon,&params,(TAG*)&g_fileTag[xCon])!= OK ) 
	{
		XDEBUG_ERROR_0(0u,"error XL_NON_TS_Open:HDISHIM_OpenPlayXt failed");
		return XL_ERROR;
	}
    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XDEBUG_ERROR_0(0u,"XL_NON_TS_Open: HARMONIZER_GetXConStreamConfig failed! ");    
        return XL_ERROR;
    }
    else
    {
        TestModulation.frequency = stream_config.tuningConfig.frequency;
        TestModulation.modulation = QPSK_SPECT_NON_INV;
        TestRate.code_rate = stream_config.tuningConfig.FEC;
        TestRate.symbol_rate = stream_config.tuningConfig.symbol_rate;
        TestRate.rate_params_index = (TAG)0;

        XDEBUG_MILESTONE_7(0u,"XL_NON_TS_Open: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %d \n \
                                                                        Coding = %d \n \
                                                                        Transport = %d ",
                                                                        xCon,
                                                                        stream_config.tuningConfig.frequency,
                                                                        stream_config.tuningConfig.symbol_rate,
                                                                        stream_config.tuningConfig.polarity,
                                                                        stream_config.tuningConfig.FEC,
                                                                        stream_config.coding,
                                                                        stream_config.transport);
    }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"XL_NON_TS_Open: Set FileTag: old=%d ",*fileTag);
 
    /* Enable the decoder and assosiate it to the xConnection */
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_NON_TS_Open: HDIEnableDecoderXt(xConn=%d, decoder=%d) failed! ", xCon, decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
    }
     
    /* Now after both source (tuner), and destination (file) are opened
     * we route the demux */
    if( HDIDemuxRouteXt( demux, xCon, PDT_MEMORYFRONTEND, 0, CDT_DECODER, decoder) != OK ) {
        XDEBUG_ERROR_4(0u,"XL_NON_TS_Open: HDIDemuxRouteXt(demux=%d,xCon=%d,fileTag=%d,decoder=%d) failed! ", demux, xCon, g_fileTag[xCon], decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        HDIDisableDecoderXt( decoder );
        return XL_ERROR;
    }
	 NDS_OS_Time_Delay (10 * NDS_OS_Time_Tick_Per_Sec());
	// if (HDISetPlayPositionXt( (TAG)g_fileTag[xCon], FILE_START, 0 ) != OK) {
        // XDEBUG_MILESTONE_2(0u,"XL_NON_TS_Open: HDISetPlayPositionXt(fileTag=%d,position=%d) failed!\n", g_fileTag[xCon], 0 );
        // return XL_ERROR;
    // }
	//searchforthis - added call here ....
	// if (HDISetPlaySpeedXt( (TAG)g_fileTag[xCon], (LONG) 1000) != OK) {
	    // XDEBUG_MILESTONE_2(0u,"XL_NON_TS_Open: HDISetSpeedXt(fileTag=%d,position=%d) failed!\n", g_fileTag[xCon], 1000 );
        // return XL_ERROR;
    // }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"XL_NON_TS_Open: Set FileTag: new=%d ",*fileTag);
// #ifdef XTVSER_FEATURE_XADS
    // PLE_TEST_GetPLID(xCon, &playlist_handle);
	// if (ILLEGAL_PL_ID==playlist_handle) {
		// PLE_TEST_GetInitialPlaylist(&playlist_handle, E_PL_PLAY, fileName);
		// PLE_TEST_Store(xCon, playlist_handle);
		// PLE_PlaylistCreated(xCon, playlist_handle);
	// }
	// XDEBUG_MILESTONE_5(0u,"XL_PlayOpen(xCon=%d,fileName=\"%s\",decoder=%d,demux=%d) playlist_handle=%d\n", 
				// xCon, fileName, decoder, demux, playlist_handle);
				
// #endif	    

     /* And finally set the pids for this playback */
    PlaybackAVFlags = 0;
	
	for( i = 0; i < numPids; i++) {
		/* Pid */
        pids[0].es_pid = xlPidList[i].pid;
		/* Pid Type */
		switch(xlPidList[i].pidType) {
			case XL_PID_TYPE_VIDEO :
			    pids[0].type    = XLVideoToESDVideo(stream_config.coding);
			    PlaybackAVFlags |= VIDEO_AVAILIBLE;
				break;
			case XL_PID_TYPE_AUDIO :
			    pids[0].type = XLAudioToESDAudio(stream_config.audioType);
			    if (pids[0].type != 0)
			    {
				PlaybackAVFlags |= AUDIO_AVAILIBLE;
			    }
				break;
			case XL_PID_TYPE_PCR :
				pids[0].type = ESD_PCR;
				break;
			//case XL_PID_TYPE_DATA :
			//	pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
			//	break;
		}

        if( HDISetConsumerPidsXt( demux, 1, pids ) != OK ) 
		{
            XDEBUG_ERROR_2(0u,"XL_NON_TS_Open: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed! ", demux, pids[0].es_pid );
            return XL_ERROR;
        }
	}
	
	
	
   /* And finally set the pids for this playback */
	// for( i = 0; i < numPids; i++) {
		// /* Pid */
        // pids[0].es_pid = xlPidList[i].pid;
		// /* Pid Type */
		// switch(xlPidList[i].pidType) {
			// case XL_PID_TYPE_VIDEO :
                // if((stream_config.coding == XL_ENCODING_AVC_HD) ||
                   // (stream_config.coding == XL_ENCODING_AVC_SD))
                // {
                    // pids[0].type    = ESD_VIDEO_MPEG4;
                // }
                // else
                // {
                    // pids[0].type    = ESD_VIDEO;
                // }
                // PlaybackAVFlags |= VIDEO_AVAILIBLE;
				// break;
			// case XL_PID_TYPE_AUDIO :
                // if((stream_config.coding == XL_ENCODING_AVC_HD) ||
                   // (stream_config.coding == XL_ENCODING_AVC_SD))
                // {
                    // pids[0].type    = ESD_AUDIO_MPEG2_AAC;
                // }
                // else
                // {
                    // pids[0].type = ESD_AUDIO;
                // }
                // PlaybackAVFlags |= AUDIO_AVAILIBLE;
				// break;
		//	case XL_PID_TYPE_PCR :
			//	pids[0].type = ESD_PCR;
			//	break;
			//case XL_PID_TYPE_DATA :
			//	pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
			//	break;
		// }

        // if( HDISetConsumerPidsXt( demux, 1, pids ) != OK ) 
		// {
            // XDEBUG_MILESTONE_2(0u,"XL_StreamOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed!\n", demux, pids[0].es_pid );
            // return XL_ERROR;
        // }
	// }
      if(  HDISHIM_RegisterIPEventCb(xCon,IP_CALL_BACK)!=OK){
	       XDEBUG_ERROR_1(0u,"XL_NON_TS_Open: HDISHIM_RegisterIPEventCb(xCon=%d)  failed! ", xCon );
            return XL_ERROR;
	   }
    /* Set initial speed */
	/*
    if ( HDISetPlaySpeedXt( (TAG)g_fileTag[xCon], (XLONG)1000 ) != OK) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDISetPlaySpeedXt(fileTag=%d,speed=%d) failed!\n", g_fileTag[xCon], 1000 );
        return XL_ERROR;
    }*/
    /* set initial position */
	/*
    if (HDISetPlayPositionXt( (TAG)g_fileTag[xCon], FILE_START, 0 ) != OK) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDISetPlayPositionXt(fileTag=%d,position=%d) failed!\n", g_fileTag[xCon], 0 );
        return XL_ERROR;
    }
    */
#ifdef PACE_ONLY
	if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) 
	{
	     XDEBUG_ERROR_0(0u,"XL_NON_TS_Open: HDISetAVRoutingMode failed! " );
       	 return XL_ERROR;
	}
#endif
    return XL_OK;

}

/*===========================================================================*/     
XL_STATUS XL_NON_TS_Start(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_NON_TS_Start);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_NON_TS_Start(xCon=%d). ", xCon);


    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Start: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"XL_NON_TS_Start: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_NON_TS_Start: FileTag:%d ",g_fileTag[xCon]);

    if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Start: HDISetIEC958AudioSourceXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
    }


    /* Normally the system would wait for an OK from CA point of view
     * before starting audio and video */

    /* Start streaming Video to the decoder */ 
	/*
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
   	 if( HDIStartVideoXt( consumer ) != OK ) {
         XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDIStartVideoXt(decoder=%d) failed!\n", consumer );
         return XL_ERROR;
       }
    }
*/
    /* Start streaming Audio to the decoder */
    /* Start streaming Audio to the decoder */
	/*
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
    if( HDIStartAudioXt( consumer ) != OK ) {
        XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDIStartAudioXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
    }
*/
/*
	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_MILESTONE_1(0u,"XL_PlayStart: XL_LiveStart: HDIEnableSyncs(decoder=%d) failed!\n", consumer );
	}

	if( HDISetAudioMute(FALSE))
	{
		XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDISetAudioMute(decoder=%d) failed!\n", consumer );
	}
    }
*/
    
    
		
		if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
   	 if( HDIStartVideoXt( consumer ) != OK ) {
         XDEBUG_ERROR_1(0u,"XL_NON_TS_Start: HDIStartVideoXt(decoder=%d) failed! ", consumer );
         return XL_ERROR;
       }
    }
	if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
    if( HDIStartAudioXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Start: HDIStartAudioXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
    }
	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_WARNING_1(0u,"XL_NON_TS_Start: HDIEnableSyncs(decoder=%d) failed! ", consumer );
	}
	/* Start the playback */
    if( HDIStartPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Start: HDIStartPlayXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return XL_ERROR;
    }

	if( HDISetAudioMute(FALSE))
	{
		XDEBUG_ERROR_1(0u,"XL_NON_TS_Start: HDISetAudioMute(decoder=%d) failed! ", consumer );
	}
    }
	
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
	if( HDIEnableVideoXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_NON_TS_Start: HDIEnableVideoXt(decoder=%d) failed! ", consumer );
	}

	if( HDIEnableVideoPlaneXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_NON_TS_Start: HDIEnableVideoPlaneXt(decoder=%d) failed! ", consumer );
	}
    }



    return XL_OK;
}

/*===========================================================================*/   
XL_STATUS XL_NON_TS_Close(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_NON_TS_Close);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_NON_TS_Close(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Close: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_NON_TS_Close: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_NON_TS_Close: FileTag:%d ",g_fileTag[xCon]);

    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Close: HDIDemuxUnrouteXt(demux=%d) failed! ", demux );
        return X_ERROR;
    }
    /* Close the recorded file */
    if( HDICloseFileXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Close: HDICloseFileXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return X_ERROR;
    }

		
    /* Disable the decoder we we used for playback */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Close: HDIDisableDecoderXt(decoder=%d) failed! ", consumer );
        return X_ERROR;
    }

    return XL_OK;
}

/*==========================================================================================*/


XL_STATUS XL_NON_TS_Stop(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_NON_TS_Stop);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_NON_TS_Stop(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Stop: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_NON_TS_Stop: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_NON_TS_Stop: FileTag:%d ",g_fileTag[xCon]);

    /* Stop decoding video */
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
     if( HDIStopVideoXt( consumer, FZ_BLACK ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Stop: HDIStopVideoXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
     }
    }

    /* Stop decoding audio */
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
     if( HDIStopAudioXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Stop: HDIStopAudioXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
     }
    }

    /* Stop playback */
    if( HDIStopPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Stop: HDIStopPlayXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return XL_ERROR;
    }

    return XL_OK;
}
/*============================================================================*/

XL_STATUS XL_NON_TS_Get_Duration(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_NON_TS_Get_Duration);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_NON_TS_Get_Duration(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_NON_TS_Get_Duration: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_NON_TS_Get_Duration: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_NON_TS_Get_Duration: FileTag:%d ",g_fileTag[xCon]);
    #ifdef LLT_NON_TS
    if (HDISHIMGetDurationXt(g_fileTag[xCon])!=OK)
	{
		XDEBUG_ERROR_1(0u,"XL_NON_TS_Get_Duration: HDISHIMGetDurationXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
	}
	#else
	XDEBUG_WARNING_0(0u,"XL_NON_TS_Get_Duration: HDISHIMGetDurationXt is  supported only for NON_TS! " );
    return XL_ERROR;
    #endif

    return XL_OK;
}

/*===========================================================================*/
OSW_STATUS CORENotifyPnPDeviceInfo(OSW_PNP_DEV_EVENT pnp_event, UBYTE device_no, const OSW_PNP_DEV_INFO *pnp_device_info)//DTT from SHIM
{
	
	XDEBUG_DEFINE_FUNC(CORENotifyPnPDeviceInfo);
	OSW_STATUS LLT_OSW_STATUS;
	#define LLT_USB_UNPLUGGED 0
	#define LLT_USB_PLUGGED 1
	
	if( !(device_no| 
		pnp_device_info->bus.usb.dev.tuner_info.usb_fe_dev_no | 
		pnp_device_info->bus.usb.dev.tuner_info.min_freq | 
		pnp_device_info->bus.usb.dev.tuner_info.max_freq |
		pnp_device_info->bus.usb.dev.tuner_info.usb_fe_type ))
	{
		XDEBUG_ERROR_0(0u,"CORENotifyPnPDeviceInfo : Ignore invalid parameters from shim ");
		LLT_OSW_STATUS = OSW_NOT_OK;
		return LLT_OSW_STATUS;
	}
	
	XDEBUG_MILESTONE_0(0u,"***********************************************************************************  ");
	XDEBUG_MILESTONE_0(0u,"CORENotifyPnPDeviceInfo: LLT (CORE) Notify - DTT Plug and Play Device Info  ");
	
	if(pnp_event==OSW_PNP_DEV_PLUGGED)
	{
		CORENotifyPnPDeviceInfo_arrive=1;//LLT_USB_PLUGGED;
		XDEBUG_MILESTONE_0(0u,"CORENotifyPnPDeviceInfo: LLT (CORE) Notify - OSW DTT Plug and Play Device plugged  ");
	}
	else
	if(pnp_event==OSW_PNP_DEV_UNPLUGGED)
	{
		CORENotifyPnPDeviceInfo_arrive=0;//LLT_USB_UNPLUGGED;
		XDEBUG_MILESTONE_0(0u,"CORENotifyPnPDeviceInfo: LLT (CORE) Notify - OSW DTT Plug and Play Device unplugged  ");
	}
	XDEBUG_MILESTONE_1(0u,"CORENotifyPnPDeviceInfo: LLT (CORE) Notify - OSW DTT Plug and Play Device no = %d  ",device_no);
	
	XDEBUG_MILESTONE_1(0u,"CORENotifyPnPDeviceInfo: LLT (CORE) Notify - OSW DTT Plug and Play usb frontend Device no = %d  ",pnp_device_info->bus.usb.dev.tuner_info.usb_fe_dev_no);
	XDEBUG_MILESTONE_1(0u,"CORENotifyPnPDeviceInfo: LLT (CORE) Notify - OSW DTT Plug and Play Device min_freq = %d  ",pnp_device_info->bus.usb.dev.tuner_info.min_freq);
	XDEBUG_MILESTONE_1(0u,"CORENotifyPnPDeviceInfo: LLT (CORE) Notify - OSW DTT Plug and Play Device max_freq = %d  ",pnp_device_info->bus.usb.dev.tuner_info.max_freq);
		
	XDEBUG_MILESTONE_1(0u,"CORENotifyPnPDeviceInfo: LLT (CORE) Notify - OSW DTT Plug and Play usb frontend type = %d (1-Satellite 2-Cable 4-Terrestrial)  ",pnp_device_info->bus.usb.dev.tuner_info.usb_fe_type);
	
	XDEBUG_MILESTONE_1(0u,"CORENotifyPnPDeviceInfo: LLT (CORE) Notify - OSW DTT Plug and Play usb frontend Device type = %d (1-MSD 2-NW 4-TUNER)  ",pnp_device_info->bus.usb.usb_devtype);
	XDEBUG_MILESTONE_0(0u,"***********************************************************************************  ");
	
	
	LLT_OSW_STATUS=OSW_OK;
	return LLT_OSW_STATUS;
	  
}//OSW_STATUS CORENotifyPnPDeviceInfo(OSW_PNP_DEV_EVENT pnp_event, UBYTE device_no, const OSW_PNP_DEV_INFO *pnp_device_info)

/*===========================================================================*/

XL_STATUS XL_LiveStart_DTT(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_LiveStart_DTT);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    UBYTE signalStregth=0;
	
    
    XDEBUG_MILESTONE_1(0u,"XL_LiveStart_DTT(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveStart_DTT: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }
	else 
		XDEBUG_MILESTONE_1(0u,"XL_LiveStart_DTT: COREResolveXconnectionXt(xCon=%d) returning OK  ", xCon );

    XDEBUG_MILESTONE_6(0u,"XL_LiveStart_DTT: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_LiveStart_DTT: FileTag:%d ",g_fileTag[xCon]);
//    if (HDISetAudioFormatXt(consumer, HDMI, HDI_MPEG_PCM_FORMAT) == FEATURE_NOT_SUPPORTED)
    {
//	XDEBUG_MILESTONE_1(0u,"XL_LiveStart: HDISetAudioFormatXt(decoder=%d, HDI_SPDIF, HDI_MPEG_PCM_FORMAT) = FEATURE_NOT_SUPPORTED !\n", consumer );
	if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
//	if (HDISetDigitalAudioSourceXt(consumer, IEC958_OUTPUT, DECODED_PCM) != OK) {
	    XDEBUG_ERROR_1(0u,"XL_LiveStart_DTT: HDISetIEC958AudioSourceXt(decoder=%d) failed! ", consumer );
	    return XL_ERROR;
	}
    }

    /* Normally the system would wait for an OK from CA point of view
     * before starting audio and video */

    /* Start streaming Video to the decoder */
    /* FELIXJ - Start Video only when it is available */
    if(LiveAVFlags & VIDEO_AVAILIBLE)
    {
        if( HDIStartVideoXt( consumer ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveStart_DTT: HDIStartVideoXt(decoder=%d) failed! ", consumer );
            return XL_ERROR;
        }
		else
			XDEBUG_MILESTONE_1(0u,"XL_LiveStart_DTT: HDIStartVideoXt(decoder=%d) passed! ", consumer );
		
    }

    /* FELIXJ - Start Audio only when it is available */
    if(LiveAVFlags & AUDIO_AVAILIBLE)
    {
        /* Start streaming Audio to the decoder */
        if( HDIStartAudioXt( consumer ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveStart_DTT: HDIStartAudioXt() failed! ", consumer );
            return XL_ERROR;
        }
		else
			XDEBUG_MILESTONE_1(0u,"XL_LiveStart_DTT: HDIStartAudioXt() passed! ", consumer );
    }

	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_WARNING_1(0u,"XL_LiveStart_DTT: HDIEnableSyncs() failed! ", consumer );
	}

	if( HDIEnableVideoXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_LiveStart_DTT: HDIEnableVideoXt() failed! ", consumer );
	}

	if( HDIEnableVideoPlaneXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_LiveStart_DTT: HDIEnableVideoPlaneXt() failed! ", consumer );
	}

    if( HDISetAudioMute(FALSE))
	{
		XDEBUG_ERROR_1(0u,"XL_LiveStart_DTT: HDISetAudioMute() failed! ", consumer );
	}
    
	/* This is just to get the signal strength. */
	if(HDIGetRfSignalStrengthXt(TERRESTRIAL,producer,&signalStregth) == OK)
	{
		XDEBUG_MILESTONE_1(0u,"HDIGetRfSignalStrengthXt Signal Strength = %d ",signalStregth);
	}
	else
	{
		XDEBUG_ERROR_0(0u,"HDIGetRfSignalStrengthXt: Error in getting RF signal Strength ");
	}
    return XL_OK;
}//XL_STATUS XL_LiveStart_DTT(XCONNECTION xCon)

/*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_LiveStop_DTT(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_LiveStop_DTT);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_LiveStop_DTT(xCon=%d). ", xCon);
	

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveStop_DTT: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_LiveStop_DTT: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_LiveStop_DTT: FileTag:%d ",g_fileTag[xCon]);

    /* FELIXJ - Start Video only when it is available */
    if(LiveAVFlags & VIDEO_AVAILIBLE)
    {    
        /* Stop decoding video */
        if( HDIStopVideoXt( consumer, FZ_BLACK ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveStop_DTT: HDIStopVideoXt(decoder=%d) failed! ", consumer );
            return XL_ERROR;
        }
		else
			XDEBUG_MILESTONE_1(0u,"XL_LiveStop_DTT: HDIStopVideoXt(decoder=%d) passed! ", consumer );
    }

    /* FELIXJ - Start Audio only when it is available */
    if(LiveAVFlags & AUDIO_AVAILIBLE)
    {
        /* Stop decoding audio */
        if( HDIStopAudioXt( consumer ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveStop_DTT: HDIStopAudioXt(decoder=%d) failed! ", consumer );
            return XL_ERROR;
        }
		else
			XDEBUG_MILESTONE_1(0u,"XL_LiveStop_DTT: HDIStopAudioXt(decoder=%d) passed! ", consumer );
    }

    return XL_OK;
}//XL_STATUS XL_LiveStop_DTT(XCONNECTION xCon)

/*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_LiveClose_DTT(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_LiveClose_DTT);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    RF_FRONT_ENDS front_end;
	
	
	front_end = TERRESTRIAL;

	
	XDEBUG_MILESTONE_1(0u,"XL_LiveClose_DTT(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveClose_DTT: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_LiveClose_DTT: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_LiveClose_DTT: FileTag:%d ",g_fileTag[xCon]);
     
    /* close also playback in live */
/*    if (PlayInLiveXcon != 0)
      {
      XL_FreePlayInLive(PlayInLiveXcon);
      
      }*/
    

    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveClose_DTT: HDIDemuxUnrouteXt(demux=%d) failed! ", demux );
        return X_ERROR;
    }

 
    /* Deactivate the tuner providing the Live stream */
    if( HDIDeactivateRfFrontEndXt( xCon, front_end, producer ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_LiveClose_DTT: HDIDeactivateRfFrontEndXt(xCon=%d, tuner=%d) failed! ", xCon, producer );
        return XL_ERROR;
    }

    /* Disable the decoder use for Live viewing */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveClose_DTT: HDIDisableDecoderXt(decoder=%d) failed! ", consumer );
        return X_ERROR;
    }

    /* FELIXJ - Reset the flag */ 
    LiveAVFlags = 0;

    
    return XL_OK;
}//XL_STATUS XL_LiveClose_DTT(XCONNECTION xCon)

/*===========================================================================*/

XL_STATUS XL_RecordOpen_DTT(    XCONNECTION         xCon,
								XULONG              tuner,
								XUCHAR              *fileName,
								XULONG              *fileTag,
								XULONG              demux,
								XUSHORT		numPids,
								XL_PID		*xlPidList,
								XBOOL		isAppend,
								DTTV_MODULATION_PARAMS *DTT_streamConfig				
							)
{
    XDEBUG_DEFINE_FUNC(XL_RecordOpen_DTT);
	ESDESC          pids[XL_MAX_PIDS];
    int             pidCount = 0;
	FILE_OPEN_MODE	openMode;
    XL_STREAM_CONFIG stream_config;
    RF_FRONT_ENDS front_end;    
     PRODUCER_DEV_TYPE prod_type; 


DTTV_MODULATION_PARAMS           dvb_request;
digital_tune_request.digital_type.dvb_request=&dvb_request;

	//#if defined(TERRESTRIAL_FRONTEND_SUPPORTED)
	XDEBUG_MILESTONE_0(0u,"XL_RecordOpen_DTT: TERRESTRIAL_FRONTEND_SUPPORTED ");

	front_end = TERRESTRIAL;//4;//
	prod_type = PDT_DTTVFRONTEND;//4;//
	//#endif
	 

    XDEBUG_MILESTONE_4(0u,"XL_RecordOpen_DTT(xCon=%d,tuner=%d,fileName=\"%s\",demux=%d). ", xCon, tuner, fileName, demux);
    

    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XDEBUG_ERROR_0(0u,"XL_RecordOpen_DTT: HARMONIZER_GetXConStreamConfig failed!");    
        return XL_ERROR;
    }

		XDEBUG_MILESTONE_1(0u,"stream_config.tuningConfig.frequency=%d ",stream_config.tuningConfig.frequency);
		XDEBUG_MILESTONE_1(0u,"stream_config.tuningConfig.symbol_rate=%d ",stream_config.tuningConfig.symbol_rate);
		XDEBUG_MILESTONE_1(0u,"stream_config.tuningConfig.polarity=%d ",stream_config.tuningConfig.polarity);
		XDEBUG_MILESTONE_1(0u,"stream_config.tuningConfig.FEC=%d ",stream_config.tuningConfig.FEC);
		
		
		
		digital_tune_request.digital_type.dvb_request->frequency=(stream_config.tuningConfig.frequency*100);
		//XDEBUG_MILESTONE_1(0u," AVI: digital_tune_request.digital_type.dvb_request->frequency=%d\n",digital_tune_request.digital_type.dvb_request->frequency);
		
		
		
		/////////////////////////////////////////////////////////////////////////////////////////////
		XDEBUG_MILESTONE_0(0u,"DTT_streamConfig from XL_RecordOpen_DTT ");	
		XDEBUG_MILESTONE_1(0u,"DTT_streamConfig->carrier_mode=%d (1) ",DTT_streamConfig->carrier_mode);	
		XDEBUG_MILESTONE_1(0u,"DTT_streamConfig->bandwidth=%d (0) ",DTT_streamConfig->bandwidth);	
		XDEBUG_MILESTONE_1(0u,"DTT_streamConfig->guard=%d (4) ",DTT_streamConfig->guard);	
		XDEBUG_MILESTONE_1(0u,"DTT_streamConfig->spectrum_mode=%d (2) ",DTT_streamConfig->spectrum_mode);	
		XDEBUG_MILESTONE_1(0u,"DTT_streamConfig->qam_mode=%d (2) ",DTT_streamConfig->qam_mode);	
		XDEBUG_MILESTONE_1(0u,"DTT_streamConfig->code_rate=%d (5) ",DTT_streamConfig->code_rate);	
		XDEBUG_MILESTONE_1(0u,"DTT_streamConfig->hierarchy=%d (0) ",DTT_streamConfig->hierarchy);	
		XDEBUG_MILESTONE_1(0u,"DTT_streamConfig->stream_hierarchy=%d (2) ",DTT_streamConfig->stream_hierarchy);	
		/////////////////////////////////////////////////////////////////////////////////////////////
	
		digital_tune_request.digital_type.dvb_request->carrier_mode     = DTT_streamConfig->carrier_mode;
		digital_tune_request.digital_type.dvb_request->bandwidth        = DTT_streamConfig->bandwidth; 
		digital_tune_request.digital_type.dvb_request->guard            = DTT_streamConfig->guard;
		digital_tune_request.digital_type.dvb_request->spectrum_mode    = DTT_streamConfig->spectrum_mode;
		digital_tune_request.digital_type.dvb_request->qam_mode         = DTT_streamConfig->qam_mode;
		digital_tune_request.digital_type.dvb_request->code_rate        = DTT_streamConfig->code_rate;
		digital_tune_request.digital_type.dvb_request->hierarchy        = DTT_streamConfig->hierarchy;
		digital_tune_request.digital_type.dvb_request->stream_hierarchy = DTT_streamConfig->stream_hierarchy;

/*		
		digital_tune_request.digital_type.dvb_request->carrier_mode=1; //8KHz
		//printf(" AVI: digital_tune_request.digital_type.dvb_request->carrier_mode=%d\n",digital_tune_request.digital_type.dvb_request->carrier_mode);
		digital_tune_request.digital_type.dvb_request->bandwidth=0;//8MHZ    //255;// BANDWIDTH_AUTO  
		//printf(" AVI: digital_tune_request.digital_type.dvb_request->bandwidth=%d\n",digital_tune_request.digital_type.dvb_request->bandwidth);		
		digital_tune_request.digital_type.dvb_request->guard=4; // PACKET_AUTO
		//printf(" AVI: digital_tune_request.digital_type.dvb_request->guard=%d\n",digital_tune_request.digital_type.dvb_request->guard);
		digital_tune_request.digital_type.dvb_request->spectrum_mode=2;//DTTV_SPECTRUM_AUTO
		//printf(" AVI: digital_tune_request.digital_type.dvb_request->spectrum_mode=%d\n",digital_tune_request.digital_type.dvb_request->spectrum_mode);
		digital_tune_request.digital_type.dvb_request->qam_mode=2;//MOD_64QAM
		//printf(" AVI: digital_tune_request.digital_type.dvb_request->qam_mode=%d\n",digital_tune_request.digital_type.dvb_request->qam_mode);
		digital_tune_request.digital_type.dvb_request->code_rate=5;//CODE_RATE_AUTO
		//printf(" AVI: digital_tune_request.digital_type.dvb_request->code_rate=%d\n",digital_tune_request.digital_type.dvb_request->code_rate);
		digital_tune_request.digital_type.dvb_request->hierarchy=0;//NON_HIERARCHICAL
		//printf(" AVI: digital_tune_request.digital_type.dvb_request->hierarchy=%d\n",digital_tune_request.digital_type.dvb_request->hierarchy);
		digital_tune_request.digital_type.dvb_request->stream_hierarchy=2;//HIGH_PRIORITY_STREAM
		//printf(" AVI: digital_tune_request.digital_type.dvb_request->stream_hierarchy=%d\n",digital_tune_request.digital_type.dvb_request->stream_hierarchy);
		
		*/
		digital_tune_request.mode=DVB_TERRESTRIAL;
		XDEBUG_MILESTONE_1(0u,"digital_tune_request.mode=%d ",digital_tune_request.mode);
		
		//XDEBUG_MILESTONE_3(0u,"XL_RecordOpen_DTT(FREQ = %d, SR = %d, FEC = %d).\n",TestModulation.frequency,TestRate.symbol_rate,TestRate.code_rate);
		
		while(CORENotifyPnPDeviceInfo_arrive==0)
		{
			XDEBUG_MILESTONE_0(0u,"wait for CORENotifyPnPDeviceInfo() from shim ");
			NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
		}
	
		// Configure a tuner, and assosiate to the xCon 
		if( HDIActivateRfFrontEndXt( xCon, front_end, tuner ) != OK ) 
		{
			XDEBUG_ERROR_2(0u,"XL_RecordOpen_DTT: HDIActivateRfFrontEndXt(xCon=%d, TERRESTRIAL, tuner=%d) failed! ", xCon, tuner );
			return XL_ERROR;
		}
		else
			XDEBUG_MILESTONE_2(0u,"XL_RecordOpen_DTT: HDIActivateRfFrontEndXt(xCon=%d, TERRESTRIAL, tuner=%d) Passed! ", xCon, tuner );
		
		if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
		{
			XDEBUG_ERROR_0(0u,"XL_RecordOpen_DTT: HARMONIZER_GetXConStreamConfig failed! ");    
			return XL_ERROR;
		}
		else
		{
			XDEBUG_MILESTONE_0(0u,"XL_RecordOpen_DTT: HARMONIZER_GetXConStreamConfig Passed! "); 
		}
	
		XDEBUG_MILESTONE_7(0u,"XL_RecordOpen_DTT: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %d \n \
                                                                        Coding = %d \n \
                                                                        Transport = %d  ", 
                                                                        xCon, 
                                                                        stream_config.tuningConfig.frequency,
                                                                        stream_config.tuningConfig.symbol_rate,
                                                                        stream_config.tuningConfig.polarity,
                                                                        stream_config.tuningConfig.FEC,
                                                                        stream_config.coding,
                                                                        stream_config.transport);   
	
		if( HDIDemuxRouteXt( demux, xCon, prod_type, tuner, CDT_FILE, 0) != OK ) 
		{
			XDEBUG_ERROR_4(0u,"XL_RecordOpen_DTT: HDIDemuxRouteXt(demux=%d,xCon=%d,tuner=%d,fileTag=%d) failed! ", demux, xCon, tuner, g_fileTag[xCon]);
			HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
		}
	
		if( HDIRequestDigitalLockXt ( tuner,&digital_tune_request ) != OK ) 
		{
            XDEBUG_ERROR_1(0u,"XL_RecordOpen_DTT: HDIRequestDigitalLockXt(tuner=%d) failed! %s ", tuner );
		}
		else
			XDEBUG_MILESTONE_1(0u,"XL_RecordOpen_DTT: HDIRequestDigitalLockXt(tuner=%d) succeed! %s ", tuner );
			
		NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
		

    // Now we open the recording 
	openMode = (isAppend)? FILE_LINEAR_APPEND : FILE_LINEAR_NEW;
    if( HDIOpenRecordXt( xCon, fileName, openMode, (TAG*)&g_fileTag[xCon] ) != OK ) 
	{
        XDEBUG_ERROR_2(0u,"XL_RecordOpen_DTT: HDIOpenRecordXt(xCon=%d, fileName=\"%s\") failed! ", xCon, fileName );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        HDIDemuxUnrouteXt( demux );
        return XL_ERROR;
    }

    // update outputparameter 'fileTag'//
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"XL_RecordOpen_DTT: Set FileTag: %d ",*fileTag);

    // And finally set the pids for this recording //
	for( pidCount = 0; pidCount < numPids; pidCount++) 
	{
		// Pid //
        pids[pidCount].es_pid = xlPidList[pidCount].pid;
		// Pid Type //
		switch(xlPidList[pidCount].pidType) {
			case XL_PID_TYPE_VIDEO :
					pids[pidCount].type    = XLVideoToESDVideo(stream_config.coding);
				break;
		    case XL_PID_TYPE_AUDIO :
					pids[pidCount].type = XLAudioToESDAudio(stream_config.audioType);
				break;
		    case XL_PID_TYPE_PCR :
					pids[pidCount].type = ESD_PCR;
				break;
		    case XL_PID_TYPE_DATA :
					pids[pidCount].type = ESD_DSMCC_OBJ_CAROUSEL;
				break;
		}
		XDEBUG_MILESTONE_3(0u,"HDISetConsumerPidsXt: pid[%d] = %d Type =%d  ", pidCount, pids[pidCount].es_pid,pids[pidCount].type);
    }

    //  All this PIDS are set in a single call to HDISetConsumerPidsXt. This is
    //  different to a Live or Playback XConnection when each PID is set with
    //  individual calls to HDISetConsumerPidsXt.                                 
    if( HDISetConsumerPidsXt( demux, pidCount, pids ) != OK )  
	{
        XDEBUG_ERROR_2(0u,"XL_RecordOpen_DTT: HDISetConsumerPidsXt(demux=%d, pidCount=%d) failed! %s ", demux, pidCount );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        HDIDemuxUnrouteXt( demux );
        return XL_ERROR;
    }

    
	#define MAX_PMT_STRING (512)
	char   	pmt_string[MAX_PMT_STRING];
	int 	pmt_size;
	
	// create the pmt string 
	pmt_size = CreatePmtString(xlPidList, numPids, &stream_config, (char *)&pmt_string);
	
	// store the PMT so we can playback with harm     
	if (HDISavePmtDataXt(xCon, pmt_size, (UBYTE *)pmt_string) != OK)
	{
	    XDEBUG_ERROR_3(0u,"XL_RecordOpen_DTT: HDISavePmtDataXtp(xcon=%d, length=%d, p_pmt = %p) failed! %s ",
			   xCon, pmt_size, pmt_string);
	    HDIDeactivateRfFrontEndXt( xCon, TERRESTRIAL, tuner );
	    HDICloseFileXt( (TAG)fileTag );
	    HDIDemuxUnrouteXt( demux );
	    return XL_ERROR;
	}
    
    return XSTATUS_OK;
}//XL_STATUS XL_RecordOpen_DTT


/*===========================================================================*/
XL_STATUS XL_RecordClose_DTT(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_RecordClose_DTT);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    RF_FRONT_ENDS front_end;

	front_end = TERRESTRIAL;
	
    XDEBUG_MILESTONE_1(0u,"XL_RecordClose_DTT(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_RecordClose_DTT: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return X_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"XL_RecordClose_DTT: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_RecordClose_DTT: FileTag:%d ",g_fileTag[xCon]);
	
	/* Close the recorded file */ 
	//In DTT  should  be called before Demuxunroute
    if( HDICloseFileXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_RecordClose_DTT: HDICloseFileXt(fileTag=%d) failed! %s ", g_fileTag[xCon] );
        return XL_ERROR;
    }

	
	/* Unrout the demux we used for this recording */ 
	//In DTT The Demuxunroute should  be called before deactivating the front end. 
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_RecordClose_DTT: HDIDemuxUnrouteXt(demux=%d) failed! ", demux );
        return XL_ERROR;
    }

    /* Deactivate the tuner we recorded from */
    if( HDIDeactivateRfFrontEndXt( xCon, front_end, producer ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_RecordClose_DTT: HDIDeactivateRfFrontEndXt(xCon=%d, tuner=%d) failed! ", xCon, producer );
        return XL_ERROR;
    }

    return XL_OK;
}//XL_STATUS XL_RecordClose_DTT(XCONNECTION xCon)

/*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_RecordStop_DTT(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_RecordStop_DTT);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type; 
  XDEBUG_MILESTONE_1(0u,"XL_RecordStop_DTT(xCon=%d). ", xCon);
#ifdef XTVSER_FEATURE_XADS
		META_STATUS meta_stat = 0;
  
		meta_stat = META_EXT_RASP_UnRegisterRaspListeners(gRaspHandle);
		if (meta_stat != META_SUCCESS) {
					XDEBUG_ERROR_1(0u, "XL_RecordOpen_DTT: META_EXT_RASP_UnRegisterRaspListeners failed with code %d!  ", meta_stat);    
					//return XL_ERROR;
		}
#endif

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK )  {
        XDEBUG_ERROR_1(0u,"XL_RecordStop_DTT: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return X_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"XL_RecordStop_DTT: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_RecordStop_DTT: FileTag:%d ",g_fileTag[xCon]);

    
    /* Stop the recording */
    if( HDIStopRecordXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_RecordStop_DTT: HDIRecordStopXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return X_ERROR;
    }

    return XL_OK;
}//XL_STATUS XL_RecordStop_DTT(XCONNECTION xCon)

/*===========================================================================*/

/*===========================================================================*/
XL_STATUS XL_RecordStart_DTT(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_RecordStart_DTT);
	HDI_STATUS          hdiStat;
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_RecordStart_DTT(xCon=%d). ", xCon);

    hdiStat = COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer );
    if( hdiStat != OK ) {
        XDEBUG_ERROR_1(0u,"XL_RecordStart_DTT: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_RecordStart_DTT: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_RecordStart_DTT: FileTag:%d ",g_fileTag[xCon]);

    hdiStat = HDIStartRecordXt( (TAG)g_fileTag[xCon] );
    if( hdiStat != OK ) {
        XDEBUG_ERROR_1(0u,"XL_RecordStart_DTT: HDIStartRecordXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return XL_ERROR;
    }

    return XL_OK;
}//XL_STATUS XL_RecordStart_DTT(XCONNECTION xCon)

/*===========================================================================*/

/*============================================================================*/
void XL_NETMulticast(ACTION_TYPE action_type,UBYTE multicast_ip_addr[],unsigned char ip_add_num)
{

		int i;
		IP_VERSION ip_varsion;
		IP_FILTER_MASK ip_filter_mask;;
		IPV4_ADDRESS_FILTER ipv4_address_filter;
		IP_ADDRESS_FILTER_LIST ip_address_list;
		IP_ADDRESS_FILTER_LIST * addr_filter_list_p;
		IP_ADDRESS_FILTER_LIST addr_filter_list;
		addr_filter_list_p=&addr_filter_list;
		//#define Port_Num 8080
		USHORT Port_Num=8080;
		char action[3][11]={"ADD","REMOVE","REMOVE ALL"};
		printf("XL_NETMulticast - action_type = %s\n",action[action_type]);
		
		addr_filter_list.version=IP_VERSION_4;
		addr_filter_list.list_num=1;     // number of list element 
		//addr_filter_list.list_num=ip_add_num+1;     // number of list element ////////////////////////////////////////////////
		
		//Multicast IP
		addr_filter_list.ip_address.ipv4_list[ip_add_num].mask=IP_FILTER_MASK_SRC_DST;//0x02;
		for(i=0;i<4;i++)
		{
			addr_filter_list.ip_address.ipv4_list[ip_add_num].src_ip_addr [i]=multicast_ip_addr [i]; //Multicast IP
			addr_filter_list.ip_address.ipv4_list[ip_add_num].dst_ip_addr [i]=0; //The STB IP
			printf("XL_NETMulticast - multicast_ip_addr[%d]=%d\n",i,multicast_ip_addr [i]) ;
		}//for(i=0;i<4;i++)
			
		addr_filter_list.ip_address.ipv4_list[ip_add_num].src_port_num=Port_Num;  
		addr_filter_list.ip_address.ipv4_list[ip_add_num].dst_port_num=Port_Num;
		 
		HDIRequestIPLockXt (0, action_type, &addr_filter_list);// HDIRequestIPLockXt (DEVICE_NO ipfe_no, ACTION_TYPE action, IP_ADDRESS_FILTER_LIST * addr_filter_list_p)
		printf("XL_NETMulticast - calling HDIRequestIPLockXt (DEVICE_NO = 0, ACTION_TYPE = %d, IP_ADDRESS_FILTER_LIST = %h)\n",action_type,&addr_filter_list_p) ;
		
}//void XL_NETMulticast()
/*===========================================================================*/
/*===========================================================================*/
XL_STATUS XL_Play_UDPOpen(  XCONNECTION             xCon,
                        XUCHAR                  *url,
                        XULONG                  *fileTag,
                        XULONG                  decoder,
                        XULONG                  demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList )
{


 ESDESC	pids[1];
	int		i;
    XL_STREAM_CONFIG stream_config;
    SHIM_OPEN_PARAMS params;
	
	printf("function XL_Play_UDPOpen\n");
	
	params.type=XCON_TYPE_UDP;
	//strcpy(params.open_params.http_params.url_path,"http://10.63.25.12:41952/getres/1421/_file_.ts");
	//strcpy(params.open_params.udp_params.url_path," udp_bind_port=\"8080\" average_bitrate_in_bps=\"1048576\" ");//avi udp_bind_address=\"10.45.5.160\"
	strcpy(params.open_params.udp_params.url_path,"udp_bind_address=\"0.0.0.0\" udp_bind_port=\"8080\" average_bitrate_in_bps=\"1048576\" ");//avi for get multicast (MS don't use the average_bitrate_in_bps in this project)
	strcpy(params.open_params.udp_params.params,"");
    XTV_Harm_trace("XL_Play_UDPOpen(xCon=%d,url=\"%s\",decoder=%d,demux=%d).\n", xCon, url, decoder, demux);

    if (HDISetOperatingMode (NORMAL_MODE) != OK )
      {
      XTV_Harm_trace("\rXL_StreamOpen: HDISetOperatingMode failed!\n");
	  return XL_ERROR;
      }
    
    /* First we open the playback */
	/*
    if( HDIOpenPlayXt( xCon, fileName, (TAG*)&g_fileTag[xCon] ) != OK ) {
        XTV_Harm_trace("XL_PlayOpen: HDIOpenPlayXt(xCon=%d, fileName=\"%s\") failed!\n", xCon, fileName );
        return XL_ERROR;
    }
    */
	
	
	
	//AVI~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	//#if defined(LLT_GET_MULTICAST)

	printf("defined(LLT_GET_MULTICAST)\n");
	RF_FRONT_ENDS front_end;    
    PRODUCER_DEV_TYPE prod_type;    
	
	front_end = MEMORY;
	prod_type = PDT_MEMORYFRONTEND;
	
	printf("Avi: front_end is %d\n",front_end);
	HDIActivateRfFrontEndXt( xCon, front_end, 0 );
	//#else
	//printf("undefined LLT_GET_MULTICAST !!!!!!!!!!\n");
	//#endif
	//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	
	if( HDISHIM_OpenPlayXt(xCon,&params,(TAG*)&g_fileTag[xCon])!= OK ) 
	{
		XTV_Harm_trace("error XL_Play_UDPOpen:HDISHIM_OpenPlayXt failed");
		return XL_ERROR;
	}
	
	
	//AVI ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	//#if defined(LLT_GET_MULTICAST) //LLT_GET_MULTICAST

	 /* Now after both source (tuner), and destination (file) are opened
     * we route the demux */
    if( HDIDemuxRouteXt( demux, xCon, PDT_MEMORYFRONTEND, 0, CDT_DECODER, decoder) != OK ) {
        XTV_Harm_trace("XL_Play_UDPOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,fileTag=%d,decoder=%d) failed!\n", demux, xCon, g_fileTag[xCon], decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        HDIDisableDecoderXt( decoder );
        return XL_ERROR;
    }
	else
		XTV_Harm_trace("XL_Play_UDPOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,fileTag=%d,decoder=%d) sucsses!\n", demux, xCon, g_fileTag[xCon], decoder );
	
	
	ACTION_TYPE action_type;
	action_type = ADD;
	unsigned char ip_add_num=0;
	UBYTE multicast_ip_addr[4];
	if(multicast_ip_num==0)
	{
		//Multicast IP
		multicast_ip_addr [0]=239;    
		multicast_ip_addr [1]=255;    
		multicast_ip_addr [2]=252;    
		multicast_ip_addr [3]=142;
		//multicast_ip_num++; ///////////////////////////////
		//XL_NETMulticast(action_type,multicast_ip_addr,ip_add_num);/////////////////////////////////
		
	}
	 else
	{
		//action_type = REMOVE;
		//XL_NETMulticast(action_type,multicast_ip_addr,ip_add_num);
		//ip_add_num++;///////////////////////////////
		//Multicast IP
		multicast_ip_addr [0]=239;    
		multicast_ip_addr [1]=254;    
		multicast_ip_addr [2]=253;    
		multicast_ip_addr [3]=80; 
	}
	
	XL_NETMulticast(action_type,multicast_ip_addr,ip_add_num);
	
	
//	#endif
	 //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XTV_Harm_trace("XL_Play_UDPOpen: HARMONIZER_GetXConStreamConfig failed! %s\n");    
        return XL_ERROR;
    }
    else
    {
        TestModulation.frequency = stream_config.tuningConfig.frequency;
        TestModulation.modulation = QPSK_SPECT_NON_INV;
        TestRate.code_rate = stream_config.tuningConfig.FEC;
        TestRate.symbol_rate = stream_config.tuningConfig.symbol_rate;
        TestRate.rate_params_index = (TAG)0;

        XTV_Harm_trace("XL_Play_UDPOpen: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %d \n \
                                                                        Coding = %d \n \
                                                                        Transport = %d \n",
                                                                        xCon,
                                                                        stream_config.tuningConfig.frequency,
                                                                        stream_config.tuningConfig.symbol_rate,
                                                                        stream_config.tuningConfig.polarity,
                                                                        stream_config.tuningConfig.FEC,
                                                                        stream_config.coding,
                                                                        stream_config.transport);
    }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XTV_Harm_trace("XL_Play_UDPOpen: Set FileTag: old=%d\n",*fileTag);

    /* Enable the decoder and assosiate it to the xConnection */
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XTV_Harm_trace("XL_Play_UDPOpen: HDIEnableDecoderXt(xConn=%d, decoder=%d) failed!\n", xCon, decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
    }
	// #ifndef LLT_GET_MULTICAST
		// /* Now after both source (tuner), and destination (file) are opened
		 // * we route the demux */
		// if( HDIDemuxRouteXt( demux, xCon, PDT_FILE, 0, CDT_DECODER, decoder) != OK ) {
			// XTV_Harm_trace("XL_Play_UDPOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,fileTag=%d,decoder=%d) failed!\n", demux, xCon, g_fileTag[xCon], decoder );
			// HDICloseFileXt( (TAG)g_fileTag[xCon] );
			// HDIDisableDecoderXt( decoder );
			// return XL_ERROR;
		// }
	// #endif
    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XTV_Harm_trace("XL_Play_UDPOpen: Set FileTag: new=%d\n",*fileTag);
// #ifdef XTVSER_FEATURE_XADS
    // PLE_TEST_GetPLID(xCon, &playlist_handle);
	// if (ILLEGAL_PL_ID==playlist_handle) {
		// PLE_TEST_GetInitialPlaylist(&playlist_handle, E_PL_PLAY, fileName);
		// PLE_TEST_Store(xCon, playlist_handle);
		// PLE_PlaylistCreated(xCon, playlist_handle);
	// }
	// XTV_Harm_trace("XL_PlayOpen(xCon=%d,fileName=\"%s\",decoder=%d,demux=%d) playlist_handle=%d\n", 
				// xCon, fileName, decoder, demux, playlist_handle);
				
// #endif	    

      /* And finally set the pids for this playback */
    PlaybackAVFlags = 0;
   /* And finally set the pids for this playback */
	for( i = 0; i < numPids; i++) {
		/* Pid */
        pids[0].es_pid = xlPidList[i].pid;
		/* Pid Type */
		switch(xlPidList[i].pidType) {
			case XL_PID_TYPE_VIDEO :
			    pids[0].type    = XLVideoToESDVideo(stream_config.coding);
			    PlaybackAVFlags |= VIDEO_AVAILIBLE;
				break;
			case XL_PID_TYPE_AUDIO :
			    pids[0].type = XLAudioToESDAudio(stream_config.audioType);
			    if (pids[0].type != 0)
			    {
				PlaybackAVFlags |= AUDIO_AVAILIBLE;
			    }
				break;
			case XL_PID_TYPE_PCR :
				pids[0].type = ESD_PCR;
				break;
			//case XL_PID_TYPE_DATA :
			//	pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
			//	break;
		}

        if( HDISetConsumerPidsXt( demux, 1, pids ) != OK ) 
		{
            XTV_Harm_trace("XL_Play_UDPOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed!\n", demux, pids[0].es_pid );
            return XL_ERROR;
        }
	}
      if(  HDISHIM_RegisterIPEventCb(xCon,IP_CALL_BACK)!=OK){
	       XTV_Harm_trace("XL_Play_UDPOpen: HDISHIM_RegisterIPEventCb(xCon=%d)  failed!\n", xCon );
            return XL_ERROR;
	   }
    /* Set initial speed */
	/*
    if ( HDISetPlaySpeedXt( (TAG)g_fileTag[xCon], (XLONG)1000 ) != OK) {
        XTV_Harm_trace("XL_PlayOpen: HDISetPlaySpeedXt(fileTag=%d,speed=%d) failed!\n", g_fileTag[xCon], 1000 );
        return XL_ERROR;
    }*/
    /* set initial position */
	/*
    if (HDISetPlayPositionXt( (TAG)g_fileTag[xCon], FILE_START, 0 ) != OK) {
        XTV_Harm_trace("XL_PlayOpen: HDISetPlayPositionXt(fileTag=%d,position=%d) failed!\n", g_fileTag[xCon], 0 );
        return XL_ERROR;
    }
    */
#ifdef PACE_ONLY
	if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) 
	{
	     XTV_Harm_trace("XL_Play_UDPOpen: HDISetAVRoutingMode failed!\n" );
       	 return XL_ERROR;
	}
#endif
    return XL_OK;
}

/*===========================================================================*/     
XL_STATUS XL_Play_UDPStart(XCONNECTION xCon)
{
        DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    
	printf("XL_Play_UDPStart");
	
	XTV_Harm_trace("XL_Play_UDPStart(xCon=%d).\n", xCon);


    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_Play_UDPStart: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }
    XTV_Harm_trace("XL_Play_UDPStart: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d\n",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XTV_Harm_trace("XL_Play_UDPStart: FileTag:%d\n",g_fileTag[xCon]);

    if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
        XTV_Harm_trace("XL_Play_UDPStart: HDISetIEC958AudioSourceXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
    }
/* Start the playback */
    if( HDIStartPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XTV_Harm_trace("XL_Play_UDPStart: HDIStartPlayXt(fileTag=%d) failed!\n", g_fileTag[xCon] );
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

/*
	if( HDIEnableSyncs(TRUE))
	{
		XTV_Harm_trace("XL_PlayStart: XL_LiveStart: HDIEnableSyncs(decoder=%d) failed!\n", consumer );
	}

	if( HDISetAudioMute(FALSE))
	{
		XTV_Harm_trace("XL_PlayStart: HDISetAudioMute(decoder=%d) failed!\n", consumer );
	}
    }
*/
    
   // if (HDISHIM_PMTProcessingComplete(xCon) != OK){XTV_Harm_trace("XL_Play_UDPStart: HDISHIM_PMTProcessingComplete(xcon=%d) failed!\n", xCon );
     //   return XL_ERROR;}
		
		// if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
   	 // if( HDIStartVideoXt( consumer ) != OK ) {
         // XTV_Harm_trace("XL_Play_UDPStart: HDIStartVideoXt(decoder=%d) failed!\n", consumer );
         // return XL_ERROR;
       // }
    // }
	// if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
    // if( HDIStartAudioXt( consumer ) != OK ) {
        // XTV_Harm_trace("XL_Play_UDPStart: HDIStartAudioXt(decoder=%d) failed!\n", consumer );
        // return XL_ERROR;
    // }
	if( HDIEnableSyncs(TRUE))
	{
		XTV_Harm_trace("XL_Play_UDPStart: HDIEnableSyncs(decoder=%d) failed!\n", consumer );
	}

	if( HDISetAudioMute(FALSE))
	{
		XTV_Harm_trace("XL_Play_UDPStart: HDISetAudioMute(decoder=%d) failed!\n", consumer );
	}
    }
	
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
	if( HDIEnableVideoXt(consumer, TRUE))
	{
		XTV_Harm_trace("XL_Play_UDPStart: HDIEnableVideoXt(decoder=%d) failed!\n", consumer );
	}

	if( HDIEnableVideoPlaneXt(consumer, TRUE))
	{
		XTV_Harm_trace("XL_Play_UDPStart: HDIEnableVideoPlaneXt(decoder=%d) failed!\n", consumer );
	}
    }



    return XL_OK;
}

/*===========================================================================*/   
XL_STATUS XL_Play_UDPClose(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
	int		i;

    
	printf("XL_Play_UDPClose");
	
	XTV_Harm_trace("XL_Play_UDPClose(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_Play_UDPClose: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }
	
	//AVI ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	//#if defined(LLT_GET_MULTICAST) //LLT_GET_MULTICAST
	ACTION_TYPE action_type;
	action_type = REMOVE;
	unsigned char ip_add_num=0;
	UBYTE multicast_ip_addr[4];
	if(multicast_ip_num==0)
	{
		//Multicast IP
		multicast_ip_addr [0]=239;    
		multicast_ip_addr [1]=255;    
		multicast_ip_addr [2]=252;    
		multicast_ip_addr [3]=142;
		multicast_ip_num++;
	}
	 else
	 {
		//Multicast IP
		multicast_ip_addr [0]=239;    
		multicast_ip_addr [1]=254;    
		multicast_ip_addr [2]=253;    
		multicast_ip_addr [3]=80; 
	}  
	
	XL_NETMulticast(action_type,multicast_ip_addr,ip_add_num);
	
	//#endif
	 //~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	
	
	
	
	
    XTV_Harm_trace("XL_Play_UDPClose: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d\n",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XTV_Harm_trace("XL_Play_UDPClose: FileTag:%d\n",g_fileTag[xCon]);

    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XTV_Harm_trace("XL_Play_UDPClose: HDIDemuxUnrouteXt(demux=%d) failed!\n", demux );
        return X_ERROR;
    }
    /* Close the recorded file */
    if( HDICloseFileXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XTV_Harm_trace("XL_Play_UDPClose: HDICloseFileXt(fileTag=%d) failed!\n", g_fileTag[xCon] );
        return X_ERROR;
    }

		
    /* Disable the decoder we we used for playback */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XTV_Harm_trace("XL_Play_UDPClose: HDIDisableDecoderXt(decoder=%d) failed!\n", consumer );
        return X_ERROR;
    }

    return XL_OK;
}

/*===========================================================================*/


XL_STATUS XL_Play_UDPStop(XCONNECTION xCon)
{
    printf("XL_Play_UDPStop");
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_Play_UDPStop(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_Play_UDPStop: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    XTV_Harm_trace("XL_Play_UDPStop: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d\n",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XTV_Harm_trace("XL_Play_UDPStop: FileTag:%d\n",g_fileTag[xCon]);

    /* Stop decoding video */
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
     if( HDIStopVideoXt( consumer, FZ_BLACK ) != OK ) {
        XTV_Harm_trace("XL_Play_UDPStop: HDIStopVideoXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
     }
    }

    /* Stop decoding audio */
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
     if( HDIStopAudioXt( consumer ) != OK ) {
        XTV_Harm_trace("XL_Play_UDPStop: HDIStopAudioXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
     }
    }

    /* Stop playback */
    if( HDIStopPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XTV_Harm_trace("XL_Play_UDPStop: HDIStopPlayXt(fileTag=%d) failed!\n", g_fileTag[xCon] );
        return XL_ERROR;
    }

    return XL_OK;
}
/*===========================================================================*/

#ifdef LLT_DRM_OTT
const char *byte_to_binary(unsigned int x)
{
    static char b[9];
    b[0] = '\0';

    unsigned int z;
    for (z = 128; z > 0; z >>= 1)
    {
        strcat(b, ((x & z) == z) ? "1" : "0");
    }

    return b;
}

char *ascii_license_identifier;
int license_identifier_length;

VG_STATUS LLT_VG_SESSION_NOTIFICATION(
                                                                                VG_ULONG                        client_id,
                                                                                VG_ULONG                        session_handle,
                                                                                VG_ULONG                        notification_type,
                                                                                VG_ULONG                        desc_list_length,
                                                                                VG_UBYTE                          *desc_list)

{
   XDEBUG_DEFINE_FUNC(LLT_VG_SESSION_NOTIFICATION);

   if ((client_id==LLT_VG_CLIENT_ID)&&(session_handle==LLT_VG_SESSION_HANDLE))
   {
      XDEBUG_MILESTONE_2(0u,"LLT_VG_SESSION_NOTIFICATION was called for active session of  client LLT.session handle:%d,client id:%d",session_handle,client_id);

                  // if (notification_type==VG_SESSION_NOTIFICATION_OPEN_ACK)
                  // {
          // XDEBUG_MILESTONE_0(0u,"received VG_SESSION_NOTIFICATION_OPEN_ACK");
                                  // RECEVIED_ACK=1;
                                  // return VG_STATUS_OK;

      // }

                  // if (notification_type==VG_SESSION_NOTIFICATION_PMT_ACK)
                  // {
          // XDEBUG_MILESTONE_0(0u,"received VG_SESSION_NOTIFICATION_PMT_ACK");
                                  // RECEVIED_ACK=1;
                                  // return VG_STATUS_OK;

      // }
                  if (notification_type==VG_SESSION_NOTIFICATION_CLOSE_ACK)
                  {
                   XDEBUG_MILESTONE_0(0u,"received VG_SESSION_NOTIFICATION_CLOSE_ACK");
                   OSSemPost(llt_vg_session_close_sem);

                  }
                  if (notification_type== VG_SESSION_NOTIFICATION_COMMON)//&&(RECEVIED_ACK==1))
                  {
          VG_ULONG i=0;

                                  free(license_identifier);
                                  license_identifier=NULL;

                                  //char * common=NULL;
                                  //common=malloc(desc_list_length*4);
                                  //if (commmon)

                                  //{
            unsigned int j=0,k=0;
                                                XDEBUG_HIGH_REPORT_0(0u,"printing common descriptors list byte by byte");
                                    for(j=0;j<desc_list_length;j++)
                                                   XDEBUG_HIGH_REPORT_3(0u,"Byte number %u: in decimal:%u, in bits %s",j+1,(unsigned int)desc_list[j],byte_to_binary((unsigned int)desc_list[j]));







                                  for(i=0;i<desc_list_length;i++)
                                  {   if (common_status==XL_OK)
              {
                                      switch (desc_list[i])
                                                  {
                                                                case VG_SESSION_OPERATION_STATUS_DESC_TAG:
                                                                received_status_descriptor=XL_OK;
                                                                XDEBUG_MILESTONE_0(0u,"Parsing VG_SESSION_OPERATION_STATUS_DESC_TAG");
                                                                i++;
                                                                if (desc_list[i]==6)//old icd
                                                                {
                                                                i=i+4;
                                                                if (desc_list[i]==VG_SESSION_OPERATION_STATUS_OK)
                                                                   {
                                                                     XDEBUG_MILESTONE_0(0u,"received VG_SESSION_OPERATION_STATUS_OK");
                                                                     i++;
                                                                                if (desc_list[i]&VG_SESSION_CA_OPERATION_STATUS_FAILURE)
                                                                                {
                                                                                    XDEBUG_ERROR_0(0u,"received VG_SESSION_CA_OPERATION_STATUS_FAILURE");
                                                                                                common_status=XL_ERROR;
                                                                                }
                                                                                else
                                                                                {
                                                                                   XDEBUG_MILESTONE_0(0u,"VG_SESSION_CA_OPERATION_STATUS is OK");
                                                                                }
                                                                                i++;
                                                                                #if 1
                                                                                if (desc_list[i]&VG_SESSION_DRM_OPERATION_STATUS_FAILURE)
                                                                                {
                                                                                    XDEBUG_ERROR_0(0u,"received VG_SESSION_DRM_OPERATION_STATUS_FAILURE");
                                                                                                common_status=XL_ERROR;
                                                                                }
                                                                                else
                                                                                {
                                                                                   XDEBUG_MILESTONE_0(0u,"VG_SESSION_DRM_OPERATION_STATUS is OK");
                                                                                }
                                                                                #endif
                                                                                  #if 0
                                                                                if (desc_list[i]&VG_SESSION_DRM_OPERATION_STATUS_UNDEFINED)
                                                                                {
                                                                                    XDEBUG_MILESTONE_0(0u,"VG_SESSION_DRM_OPERATION_STATUS is undefined =OK");

                                                                                }
                                                                                else
                                                                                {
                                                                                   XDEBUG_ERROR_0(0u,"VG_SESSION_DRM_OPERATION_STATUS is UPDATED/FAIULRE =NOT OK");
                                                                                   common_status=XL_ERROR;
                                                                                }
                                                                                #endif

                                                                   }
                                                                else if (desc_list[i]==VG_SESSION_OPERATION_STATUS_FAILURE)
                                                                {
                   XDEBUG_ERROR_0(0u,"received VG_SESSION_OPERATION_STATUS_FAILURE");
                                                                   common_status=XL_ERROR;


                 }
                                                                else
                                                                {
                                                                XDEBUG_ERROR_1(0u,"received unknown VG_SESSION_OPERATION_STATUS: %d -trating this as failure",desc_list[i]);
                                                                   common_status=XL_ERROR;
                                                                }
                }
                                                                else if (desc_list[i]==12)//old icd
                                                                {
                                                                i=i+4;
                                                                if (desc_list[i]==VG_SESSION_OPERATION_STATUS_OK)
                                                                   {
                                                                     XDEBUG_MILESTONE_0(0u,"received VG_SESSION_OPERATION_STATUS_OK");
                                                                      i=i+4;
                                                                                if (desc_list[i]&VG_SESSION_CA_OPERATION_STATUS_FAILURE)
                                                                                {
                                                                                    XDEBUG_ERROR_0(0u,"received VG_SESSION_CA_OPERATION_STATUS_FAILURE");
                                                                                                common_status=XL_ERROR;
                                                                                }
                                                                                else
                                                                                {
                                                                                   XDEBUG_MILESTONE_0(0u,"VG_SESSION_CA_OPERATION_STATUS is OK");
                                                                                }
                                                                                  i=i+4;
                                                                                #if 1
                                                                                if (desc_list[i]&VG_SESSION_DRM_OPERATION_STATUS_FAILURE)
                                                                                {
                                                                                    XDEBUG_ERROR_0(0u,"received VG_SESSION_DRM_OPERATION_STATUS_FAILURE");
                                                                                                common_status=XL_ERROR;
                                                                                }
                                                                                else
                                                                                {
                                                                                   XDEBUG_MILESTONE_0(0u,"VG_SESSION_DRM_OPERATION_STATUS is OK");
                                                                                }
                                                                                #endif
                                                                                  #if 0
                                                                                if (desc_list[i]&VG_SESSION_DRM_OPERATION_STATUS_UNDEFINED)
                                                                                {
                                                                                    XDEBUG_MILESTONE_0(0u,"VG_SESSION_DRM_OPERATION_STATUS is undefined =OK");

                                                                                }
                                                                                else
                                                                                {
                                                                                   XDEBUG_ERROR_0(0u,"VG_SESSION_DRM_OPERATION_STATUS is UPDATED/FAIULRE =NOT OK");
                                                                                   common_status=XL_ERROR;
                                                                                }
                                                                                #endif

                                                                   }
                                                                else if (desc_list[i]==VG_SESSION_OPERATION_STATUS_FAILURE)
                                                                {
                   XDEBUG_ERROR_0(0u,"received VG_SESSION_OPERATION_STATUS_FAILURE");
                                                                   i=i+8;
                                                                   common_status=XL_ERROR;


                 }
                                                                else
                                                                {
                                                                XDEBUG_ERROR_1(0u,"received unknown VG_SESSION_OPERATION_STATUS: %d -trating this as failure",desc_list[i]);
                                                                   common_status=XL_ERROR;
                                                                }
                }
                                                                else
                {
                   XDEBUG_ERROR_0(0u,"descriptor length is not 12(or 6 in old icd)  as it should be");
                                                                   common_status=XL_ERROR;


                }





                                                                break;
                                                                // case VG_SESSION_DRM_RESPONSE_BLOB_DESC_TAG:
                                                                // i++;
                                                                // if (desc_list[i]>0)
                // {
                  // i++;


                // }
                                                    // break;

                                                                case VG_SESSION_LICENSE_IDENTIFIER_DESC_TAG:

                                                                                XDEBUG_MILESTONE_0(0u,"Parsing VG_SESSION_LICENSE_IDENTIFIER_DESC_TAG");

                                                                                i++;
                                                                                if (desc_list[i]==0)
                                                                                {
                                                                                                i++;
                                                                                                VG_ULONG extended_descriptor_length=0;
                                                                                                memcpy(&extended_descriptor_length,&desc_list[i],4);
                                                                                                XDEBUG_HIGH_REPORT_1(0u,"jumping Descriptor Size of %lu ",extended_descriptor_length);
                                                                                                j=i+4;
                                                                                                i=i+3+extended_descriptor_length;


                                                                                }
                                                                                else
                                                                                {
                                                                                                XDEBUG_HIGH_REPORT_1(0u,"jumping Descriptor Size of %u ",desc_list[i]);
                                                                                                j=i+1;
                                                                                                i=i+desc_list[i];
                                                                                }
                                                                                license_identifier_length=0;
                                                                                XDEBUG_HIGH_REPORT_1(0u,"desc_list[j] %d",desc_list[j]);
                                                                                XDEBUG_HIGH_REPORT_1(0u,"desc_list[j+1] %d",desc_list[j+1]);
                                                                                XDEBUG_HIGH_REPORT_1(0u,"size od long %d",sizeof(VG_ULONG));
                                                                                //memcpy(((VG_UBYTE*)(((VG_ULONG)(&license_identifier_length))+2)),&desc_list[j],2);
                                                                                VG_ULONG help=&license_identifier_length;
                                                                                *((VG_UBYTE*)(help+1))=desc_list[j];
                                                                                *((VG_UBYTE*)(help))=desc_list[j+1];

                                                                                XDEBUG_HIGH_REPORT_1(0u,"help 0 %d",(int)*((VG_UBYTE*)(help+0)));
                                                                                XDEBUG_HIGH_REPORT_1(0u,"help 1 %d",(int)*((VG_UBYTE*)(help+1)));
                                                                    XDEBUG_HIGH_REPORT_1(0u,"help 2 %d",(int)*((VG_UBYTE*)(help+2)));
                                                                                XDEBUG_HIGH_REPORT_1(0u,"help 3 %d",(int)*((VG_UBYTE*)(help+3)));

                                                                                XDEBUG_HIGH_REPORT_1(0u,"license identifier length is %lu ",license_identifier_length);
                                                                                license_identifier=(VG_UBYTE*)malloc(license_identifier_length);

                                                                                if (license_identifier==NULL)
                                                                                {
                        XDEBUG_ERROR_1(0u,"malloc %lu bytes for license identifier failed",license_identifier_length);
                                                                                                common_status=XL_ERROR;

                    }
                    else
                    {
                                                                                   memset(license_identifier,0,license_identifier_length);
                                                                                   j=j+2;
                       memcpy(license_identifier,&desc_list[j],license_identifier_length);

                                                                                   ascii_license_identifier=(char *)malloc(license_identifier_length*2+1);

                                                                                                if (ascii_license_identifier==NULL)
                                                                                                {
                                                                                                                XDEBUG_ERROR_1(0u,"malloc %lu bytes for ascii license identifier failed",license_identifier_length*2+1);
                                                                                                                common_status=XL_ERROR;

                                                                                                }
                                                                                   else
                                                                                                {  int res_size=MSUTILS_HexToAscii(license_identifier,(int)license_identifier_length,ascii_license_identifier,(int)(license_identifier_length*2+1));
                                                                                      if ((license_identifier_length*2+1)== res_size)
                                                  {
                                                                                                   XDEBUG_HIGH_REPORT_0(0u,"license identifier conversion to Ascii via MSUTILS_HexToAscii succeeded");

                                                                                   for(k=0;k<license_identifier_length;k++)
                                                           XDEBUG_HIGH_REPORT_3(0u,"license identifier before  coversion - Byte number %u: in decimal:%u, in bits %s",k+1,(unsigned int)license_identifier[k],byte_to_binary((unsigned int)license_identifier[k]));

                                                                                    // for(k=0;k<license_identifier_length;k++)
                                                            // license_identifier[k]=(unsigned int)license_identifier[k]+48;

                                                                                                  for(k=0;k<(license_identifier_length*2+1);k++)
                                                            XDEBUG_HIGH_REPORT_3(0u,"after license identifier coversion - Byte number %u: in decimal:%u, in bits %s",k+1,(unsigned int)ascii_license_identifier[k],byte_to_binary((unsigned int)ascii_license_identifier[k]));
                                                                                                XDEBUG_HIGH_REPORT_1(0u,"After completion of license identifier conversion to Ascii - license identifier string is %s",ascii_license_identifier);
                                                                                   }
                                                                                   else
                                                                                   {
                                                                                   XDEBUG_ERROR_2(0u,"MSUTILS_HexToAscii failed.actual value returned is %d . returned value should be %lu ",res_size,license_identifier_length*2+1);
                                                                                                                common_status=XL_ERROR;
                                                                                   }
                                                                                                }
                                                                                }

                                                                                //hack

                                                                                //hack

                                                                break;

                                                                default:
                                                                  XDEBUG_MILESTONE_0(0u,"Parsing unhandled descriptor");
                                                                  XDEBUG_MILESTONE_3(0u,"Byte number %u: in decimal:%u, in bits %s",i+1,(unsigned int)desc_list[i],byte_to_binary((unsigned int)desc_list[i]));
                                                                  i++;
                                                                  if (desc_list[i]==0)
                                                                  {
                                                                    i++;
                                                                                VG_ULONG extended_descriptor_length=0;
                                                                                memcpy(&extended_descriptor_length,&desc_list[i],4);
                                                                                XDEBUG_HIGH_REPORT_1(0u,"jumping Descriptor Size of %lu ",extended_descriptor_length);
                                                                    i=i+3+extended_descriptor_length;


                                                                  }
                                                                  else
                                                                  {
                                                                    XDEBUG_HIGH_REPORT_1(0u,"jumping Descriptor Size of %u ",desc_list[i]);
                                                                    i=i+desc_list[i];
                                                                  }

                                                                break;





                                    }
                                                }
                                                else
                                                {
                                                  //break;
                                                }

      }

                  OSSemPost(llt_vg_session_sem);
                  return VG_STATUS_OK;

   }
   else
   {
                return VG_STATUS_OK;
   }
   }
   else
   {
    XDEBUG_WARNING_2(0u,"LLT_VG_SESSION_NOTIFICATION was called not for active session or/and not for client LLT.received session handle:%d,client id:%d.Disregarding data!!! ",session_handle,client_id);
                return VG_STATUS_OK;
   }

}
	//int xx=0;			
/*===========================================================================*/
XL_STATUS XL_StreamOpen_LIVE_OTT_DRM(XCONNECTION             xCon,
                        XUCHAR                  *url,
						char                    *asset_id,
                        XULONG                  *fileTag,
                        XULONG                  decoder,
                        XULONG                  demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList
                        )
{ 
	XDEBUG_DEFINE_FUNC(XL_StreamOpen_LIVE_OTT_DRM);
	XDEBUG_MILESTONE_0(0u,"start XL_StreamOpen_LIVE_OTT_DRM ");
	ESDESC	pids[1];
	int		i,j,k;
        XL_STREAM_CONFIG stream_config;
        SHIM_OPEN_PARAMS params;
        HDI_DECODER_CONTEXT decoder_ctx;
	//params.type=XCON_TYPE_OTT;
	params.type=XCON_TYPE_HTTP;
	got_ott_drm_pmt=0;
/*	if (xlPidList[0].pid==0x2e)   
	{
		strcpy(params.open_params.http_params.url_path,"http://10.62.6.195/2");		
		printf("zahi: using http://10.62.6.195/2 url");
	}
	else
	if (xlPidList[0].pid==0x245)
	{
		strcpy(params.open_params.http_params.url_path,"http://10.62.6.195/2");
		printf("zahi: using http://10.62.6.195/2 url");			
		//strcpy(params.open_params.http_params.url_path,"http://10.62.6.195/vod");
		//printf("zahi: using http://10.62.6.195/vod url");
		//strcpy(params.open_params.http_params.url_path,"http://10.62.6.195/1");
		//printf("zahi: using http://10.62.6.195/1 url");		
	}
	else
	if (xlPidList[0].pid==0x2d)
	{
		strcpy(params.open_params.http_params.url_path,"http://10.43.35.64/5");		
		printf("zahi: using http://10.43.35.64/5 url");
		//strcpy(params.open_params.http_params.url_path,"http://10.43.35.64/2");		
		//printf("zahi: using http://10.43.35.64/2 url");
	}*/
	
	  //VG SESSION 
	  
	  llt_vg_session_sem=OSSemCreate(0);
	  
	  if  (VG_SESSION_RegisterClient (LLT_VG_SESSION_NOTIFICATION,&LLT_VG_CLIENT_ID)!=VG_STATUS_OK  )
	  {
	  
	  XDEBUG_ERROR_0(0u,"VG_SESSION_RegisterClient failed! ");
	  return XL_ERROR;
	  
	  }
	  XDEBUG_MILESTONE_1(0u,"VG_SESSION_RegisterClient passed,LLT client id is:%d",LLT_VG_CLIENT_ID);
	  // while (1)
	  // {
	  // NDS_OS_Time_Delay ( NDS_OS_Time_Tick_Per_Sec());
	  // }
	  
	  VG_UBYTE OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED[]={VG_SESSION_OPERATION_DESC_TAG,0x05,VG_SESSION_OPERATION_LIVE,VG_SESSION_CONTENT_SOURCE_LINEAR,VG_SESSION_DRM_PROTECTION,VG_SESSION_CONTENT_TARGET_VIEWING,VG_SESSION_NO_PROTECTION};
	  VG_UBYTE Media_Connection_Descriptor[]={VG_SESSION_MEDIA_CONNECTION_DESC_TAG,0x04,0x00,0x00,0x00,xCon};//(VG_UBYTE)xCon};
          VG_UBYTE Content_Descriptor[]={VG_SESSION_CONTENT_TYPE_DESC_TAG,0x01,VG_SESSION_CONTENT_OTT_FLAG}; 
	  #if 1 //regular
	  int asset_id_length=strlen(asset_id);
	  if (asset_id_length==0)
	  {
	      XDEBUG_ERROR_0(0u,"asset_id passed is not valid length 0");
		  return XL_ERROR;
	  }
	  
	  
	  VG_UBYTE 	*Asset_Descriptor=(VG_UBYTE 	*)malloc(asset_id_length+3);
	  if (Asset_Descriptor==NULL)
	  {
		  XDEBUG_ERROR_1(0u,"malloc %lu bytes for Asset_Descriptor failed",asset_id_length+3);
		  return XL_ERROR;
		  
	  }
	  Asset_Descriptor[0]=VG_SESSION_ASSET_DESC_TAG;
	  Asset_Descriptor[1]=asset_id_length+1;
	  for(k=0;k<asset_id_length;k++)
	  {
	  Asset_Descriptor[k+2]=(VG_UBYTE)asset_id[k];
	  }
	  Asset_Descriptor[k+2]=0x00;
	  
	  //VG_UBYTE Asset_Descriptor[]={VG_SESSION_ASSET_DESC_TAG,0x04,0x31,0x30,0x30,0x00};//0x01,0x64};
	  #endif
	  #if 0 //polarity
	  VG_UBYTE Asset_Descriptor[]={VG_SESSION_ASSET_DESC_TAG,0x04,0x32,0x30,0x31,0x00};//0x01,0x64};
	  #endif
	  #if 0
	  VG_UBYTE SSID_Descriptor[]={VG_SESSION_SSID_DESC_TAG,0x02,0x01,0x01};//0x02,/*VG_SESSION_SSID_TYPE*/100,/*VG_SESSION_TYPE_DEFAULT*/111};
	  #endif
	  #if 1
	  VG_UBYTE SSID_Descriptor[]={VG_SESSION_SSID_DESC_TAG,0x02,0x02,0x01};//0x02,/*VG_SESSION_SSID_TYPE*/100,/*VG_SESSION_TYPE_DEFAULT*/111};
	  VG_UBYTE HFECM_Descriptor[]={VG_SESSION_HFECM_DESC_TAG, 0x02, 0x00, 0x00};
	  #endif
	  #if 0
	  VG_UBYTE PMT_Descriptor[]={0x21,0x09,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x03,0x01};//DUMMY -NEED TO BE REMOVED                  
	  #endif
	  //21 09 00 00 00 01 00 00 00 00 01

 #if 1
	  VG_UBYTE PMT_Descriptor[]={0x21,0x09,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0x01};//DUMMY -NEED TO BE REMOVED                  
	  #endif      
	  
	  int OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED_size=sizeof(OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED);
	  int Media_Connection_Descriptor_size=sizeof(Media_Connection_Descriptor);
	  int Content_Descriptor_size=sizeof(Content_Descriptor);
	  int Asset_Descriptor_size=k+3;
	  int SSID_Descriptor_size=sizeof(SSID_Descriptor);
	  int HFECM_Descriptor_size=sizeof(HFECM_Descriptor);
          int PMT_Descriptor_size=sizeof(PMT_Descriptor);
	  VG_ULONG 	desc_list_length=OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED_size+Media_Connection_Descriptor_size+Content_Descriptor_size+Asset_Descriptor_size+SSID_Descriptor_size+HFECM_Descriptor_size;//+PMT_Descriptor_size;
	    VG_UBYTE 	*desc_list=(VG_UBYTE 	*)malloc(desc_list_length);
		if (desc_list==NULL)
		{
		  XDEBUG_ERROR_1(0u,"malloc %lu bytes for desc list failed",desc_list_length);
		  return XL_ERROR;
		  
		}
		memcpy(desc_list,OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED,OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED_size);
		j=OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED_size;
		memcpy(desc_list+j,Media_Connection_Descriptor,Media_Connection_Descriptor_size);
		j=j+Media_Connection_Descriptor_size;
		memcpy(desc_list+j,Content_Descriptor,Content_Descriptor_size);
		j=j+Content_Descriptor_size;
		memcpy(desc_list+j,Asset_Descriptor,Asset_Descriptor_size);
		j=j+Asset_Descriptor_size;
		memcpy(desc_list+j,SSID_Descriptor,SSID_Descriptor_size);
		
		 j=j+SSID_Descriptor_size;
		 memcpy(desc_list+j,HFECM_Descriptor,HFECM_Descriptor_size);
		
			
		if  (VG_SESSION_Open (LLT_VG_CLIENT_ID,desc_list_length,desc_list,&LLT_VG_SESSION_HANDLE)!=VG_STATUS_OK) 
		{
		   XDEBUG_ERROR_0(0u,"VG_SESSION_Open failed immediately");
		   return XL_ERROR;
		
		}
		else
		{
		  XDEBUG_MILESTONE_1(0u,"VG_SESSION_Open sync return was VG_STATUS_OK, returned session handle is %lu ",LLT_VG_SESSION_HANDLE);
		}
		
		// if  (VG_SESSION_PMTRequest(LLT_VG_SESSION_HANDLE,PMT_Descriptor_size,PMT_Descriptor,0,NULL)!=VG_STATUS_OK) 
		// {
		   // XDEBUG_ERROR_0(0u,"VG_SESSION_PMTRequest failed immediately");
		   // return XL_ERROR;
		
		// }
		// else
		// {
		  // XDEBUG_MILESTONE_0(0u,"VG_SESSION_PMTRequest sync return was VG_STATUS_OK -waiting for async notifications to LLT_VG_SESSION_NOTIFICATION");
		// }
		
		
		XDEBUG_MILESTONE_0(0u,"Blocking till callback of type VG_SESSION_NOTIFICATION_COMMON is received and parsed");					
		OSSemPend(llt_vg_session_sem,0,&os_err);					
		XDEBUG_MILESTONE_0(0u,"UnBlocking after  callback of type VG_SESSION_NOTIFICATION_COMMON was received and parsed");	
        if 	((common_status==XL_OK)&&(received_status_descriptor==XL_OK)&&(ascii_license_identifier!=NULL))
        {
            XDEBUG_MILESTONE_0(0u,"VG_SESSION_Open succueeded and we received a License!!!");	
		}
        else
        {
           XDEBUG_ERROR_0(0u,"VG_SESSION_Open did not succueeded!!!");
		   return XL_ERROR;
		   
        }		
			// typedef VG_STATUS VG_SESSION_NOTIFICATION (
					// VG_ULONG    		client_id, 
					// VG_ULONG 	    	session_handle,                      
					// VG_ULONG    		notification_type, 
					// VG_ULONG 	    	desc_list_length,
					// VG_UBYTE 	    	*desc_list);   
	  
	
	
	
	
	  //VG SESSION
	
	  strcpy((char *)params.open_params.http_params.params,"src_offset=\"0\"");
	  strcpy((char *)params.open_params.http_params.url_path,(char *)url);
    XDEBUG_MILESTONE_4(0u,"XL_StreamOpen_LIVE_OTT_DRM(xCon=%d,url=\"%s\",decoder=%d,demux=%d). ", xCon, url, decoder, demux);

      if (HDISetOperatingMode (NORMAL_MODE) != OK )
      {
      XDEBUG_ERROR_0(0u,"HDISetOperatingMode failed! ");
	  return XL_ERROR;
      }
    
    /* First we open the playback */
	/*
    if( HDIOpenPlayXt( xCon, fileName, (TAG*)&g_fileTag[xCon] ) != OK ) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDIOpenPlayXt(xCon=%d, fileName=\"%s\") failed!\n", xCon, fileName );
        return XL_ERROR;
    }
    */
	if( HDISHIM_OpenPlayXt(xCon,&params,(TAG*)&g_fileTag[xCon])!= OK ) 
	{
		XDEBUG_ERROR_0(0u,"HDISHIM_OpenPlayXt failed");
		//XDEBUG_MILESTONE_4(0u,"error parameters are:xCon=%d,url=\"%s\",url=\"%s\"",xCon,params.open_params.http_params.url_path,params.open_params.http_params.params,(TAG*)&g_fileTag[xCon]);
		return XL_ERROR;
	}

	if(Shim2MS_RegisterIPEventCallback(xCon,IP_CALL_BACK)!=OK){
                XDEBUG_ERROR_1(0u,"XL_StreamOpen_OTT_DRM_LIVE: Shim2MS_RegisterIPEventCallback(xCon=%d)  failed! ", xCon );
             return XL_ERROR;
            }

    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XDEBUG_ERROR_0(0u,"HARMONIZER_GetXConStreamConfig failed! %s ");    
        return XL_ERROR;
    }
    else
    {
        TestModulation.frequency = stream_config.tuningConfig.frequency;
        TestModulation.modulation = QPSK_SPECT_NON_INV;
        TestRate.code_rate = stream_config.tuningConfig.FEC;
        TestRate.symbol_rate = stream_config.tuningConfig.symbol_rate;
        TestRate.rate_params_index = (TAG)0;

        XDEBUG_MILESTONE_7(0u,"INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %d \n \
                                                                        Coding = %d \n \
                                                                        Transport = %d ",
                                                                        xCon,
                                                                        stream_config.tuningConfig.frequency,
                                                                        stream_config.tuningConfig.symbol_rate,
                                                                        stream_config.tuningConfig.polarity,
                                                                        stream_config.tuningConfig.FEC,
                                                                        stream_config.coding,
                                                                        stream_config.transport);
    }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"Set FileTag: old=%d ",*fileTag);

    decoder_ctx.isPrimary = 1;
    decoder_ctx.VideoDecoderNr[0] = 0;
    decoder_ctx.no_video_decoders = 1;
    decoder_ctx.no_audio_decoders = 1;
    decoder_ctx.AudioDecoderNr[0] = 0;

    
    /* Set the decoder context  */
    if(HDISetDecoderContext( decoder, &decoder_ctx)!= OK ) {
        XDEBUG_ERROR_2(0u,"HDIEnableDecoderXt(xConn=%d, decoder=%d) failed! ", xCon, decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
    }

    /* Enable the decoder and assosiate it to the xConnection */
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XDEBUG_ERROR_2(0u,"HDIEnableDecoderXt(xConn=%d, decoder=%d) failed! ", xCon, decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
    }
	
    /* Now after both source (tuner), and destination (file) are opened
     * we route the demux */
     if( HDIDemuxRouteXt( demux, xCon, PDT_MEMORYFRONTEND, 1, CDT_DECODER, decoder) != OK ) 
     { 
	
       XDEBUG_ERROR_4(0u,"HDIDemuxRouteXt(demux=%d,xCon=%d,fileTag=%d,decoder=%d) failed! ", demux, xCon, g_fileTag[xCon], decoder );
       HDICloseFileXt( (TAG)g_fileTag[xCon] );
       HDIDisableDecoderXt( decoder );
       return XL_ERROR;
     }

	 //if (xx==0)
	 //{xx=1;
	 //XDEBUG_MILESTONE_0(0u,"license gidon 7");
     if (HDISHIM_SetXconnParam(xCon , PARAM_DRM_LICENSE_IDENTIFIER, (char *)ascii_license_identifier)!=OK)
     {  
         XDEBUG_ERROR_2(0u,"HDISHIM_SetXconnParam(xConn=%d,PARAM_DRM_LICENSE_IDENTIFIER,param_info=%s) failed! ", xCon, license_identifier );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
     
     }
	 
	 //}
	 /*
	 else
	 {
	   XDEBUG_MILESTONE_0(0u,"license gidon ;");
     if (HDISHIM_SetXconnParam(xCon , PARAM_DRM_LICENSE_IDENTIFIER, "000;")!=OK)
     {  
         XDEBUG_ERROR_2(0u,"HDISHIM_SetXconnParam(xConn=%d,PARAM_DRM_LICENSE_IDENTIFIER,param_info=%s) failed! ", xCon, license_identifier );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
     
     }
	 }
	 */
	 
    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"Set FileTag: new=%d ",*fileTag);
	// OTT : first check that pmt proccessing call has been arrived 
	while (got_ott_drm_pmt== 0)
	{
		
			X_NDS_OS_Time_Delay(100);
			XDEBUG_MILESTONE_0(0u,"Wait 1 sec then check if PMT was called");
		
		
	}
	XDEBUG_MILESTONE_0(0u,"Got PMT notification from Shim");

		
     /* And finally set the pids for this playback */
    PlaybackAVFlags = 0;
   /* And finally set the pids for this playback */
	for( i = 0; i < numPids; i++) {
		/* Pid */
        pids[0].es_pid = xlPidList[i].pid;
		/* Pid Type */
		switch(xlPidList[i].pidType) {
			case XL_PID_TYPE_VIDEO :
                if((stream_config.coding == XL_ENCODING_AVC_HD) ||
                   (stream_config.coding == XL_ENCODING_AVC_SD))
                {
                    pids[0].type    = ESD_VIDEO_MPEG4;
                }
                else
                {
                    //pids[0].type    = ESD_VIDEO;
					pids[0].type    = ESD_VIDEO_MPEG4;
                }
                PlaybackAVFlags |= VIDEO_AVAILIBLE;
				break;
			case XL_PID_TYPE_AUDIO :
				if((stream_config.coding == XL_ENCODING_AVC_HD) ||
                   (stream_config.coding == XL_ENCODING_AVC_SD))
                {
                    //pids[0].type    = ESD_AUDIO_MPEG4;
					pids[0].type    = ESD_AUDIO_MPEG2_AAC;
                }
                else
                {
                    //pids[0].type = ESD_AUDIO;
					pids[0].type    = ESD_AUDIO_MPEG2_AAC;
                }
                PlaybackAVFlags |= AUDIO_AVAILIBLE;
				break;
			// case XL_PID_TYPE_PCR :
				// pids[0].type = ESD_PCR;
				// break;
			// case XL_PID_TYPE_DATA :
				// pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
				// break;
		}
		if( HDISetConsumerPidsXt(demux, 1, pids)!= OK ) 
		{
            XDEBUG_ERROR_2(0u,"XL_StreamOpen_LIVE_OTT_DRM: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed! ", demux, pids[0].es_pid );
            return XL_ERROR;
        }
	}	

		//hdi_status = HDISetConsumerPidsXt(DEVICE_NO vdemux_id, UBYTE no_components, ESDESC *pid_list); hardoded meanwhile;
		// sending first pid (we were asked to separate the sendign of the pids
		/*pid_list[0].type = ESD_VIDEO_MPEG4;
		pid_list[0].es_pid = 0x2e;
	    if( HDISetConsumerPidsXt(2, 1, &pid_list)!= OK ) //HDISetConsumerPidsXt( demux, 1, pids ) != OK ) 
		{
            XDEBUG_MILESTONE_2(0u,"XL_StreamOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed!\n", demux, pids[0].es_pid );
            return XL_ERROR;
        }
		// sending the second pid		
		pid_list[0].type = ESD_AUDIO_MPEG2_AAC;
		pid_list[0].es_pid = 0x2f;	
		if( HDISetConsumerPidsXt(2, 1, &pid_list)!= OK ) 
		{
            XDEBUG_MILESTONE_2(0u,"XL_StreamOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed!\n", demux, pids[0].es_pid );
            return XL_ERROR;
        }
		*/
		
      if(  HDISHIM_RegisterIPEventCb(xCon,IP_CALL_BACK)!=OK){
	       XDEBUG_ERROR_1(0u,"XL_StreamOpen_LIVE_OTT_DRM: HDISHIM_RegisterIPEventCb(xCon=%d)  failed! ", xCon );
            return XL_ERROR;
	   }
    /* Set initial speed */
	/*
    if ( HDISetPlaySpeedXt( (TAG)g_fileTag[xCon], (XLONG)1000 ) != OK) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDISetPlaySpeedXt(fileTag=%d,speed=%d) failed!\n", g_fileTag[xCon], 1000 );
        return XL_ERROR;
    }*/
    /* set initial position */
	/*
    if (HDISetPlayPositionXt( (TAG)g_fileTag[xCon], FILE_START, 0 ) != OK) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDISetPlayPositionXt(fileTag=%d,position=%d) failed!\n", g_fileTag[xCon], 0 );
        return XL_ERROR;
    }
    */
#ifdef PACE_ONLY
	if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) 
	{
	     XDEBUG_ERROR_0(0u,"XL_StreamOpen_LIVE_OTT_DRM: HDISetAVRoutingMode failed! " );
       	 return XL_ERROR;
	}
#endif
    return XL_OK;
}

XL_STATUS XL_StreamOpen_OTT_DRM_VOD(XCONNECTION             xCon,
                        XUCHAR                  *url,
                        XULONG                  *fileTag,
                        XULONG                  decoder,
                        XULONG                  demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList )
{ 
	XDEBUG_DEFINE_FUNC(XL_StreamOpen_OTT_DRM_VOD);
	XDEBUG_MILESTONE_0(0u,"start XL_StreamOpen_OTT_DRM_VOD");
	ESDESC	pids[1];
	int		i,j;
        XL_STREAM_CONFIG stream_config;
        SHIM_OPEN_PARAMS params;
        HDI_DECODER_CONTEXT decoder_ctx;
	//params.type=XCON_TYPE_OTT;
	params.type=XCON_TYPE_HTTP;
	got_ott_drm_pmt=0;
	printf("Vikash has set the param type back to %d\n",params.type);
	  
	llt_vg_session_sem=OSSemCreate(0);

	XDEBUG_MILESTONE_0(0u,"XL_StreamOpen_OTT_DRM_VOD: Calling  VG_SESSION_RegisterClient");	
	
	if  (VG_SESSION_RegisterClient (LLT_VG_SESSION_NOTIFICATION,&LLT_VG_CLIENT_ID)!=VG_STATUS_OK  )  {
		  XDEBUG_ERROR_0(0u,"VG_SESSION_RegisterClient failed! ");
		  return XL_ERROR;
    }
	  XDEBUG_MILESTONE_1(0u,"VG_SESSION_RegisterClient passed,LLT client id is:%d",LLT_VG_CLIENT_ID);

#ifdef LLT_DRM_PLAYREADY	

	XDEBUG_MILESTONE_0(0u,"XL_StreamOpen_OTT_DRM_VOD: Inside PLAYREADY DRM");

	VG_UBYTE OPERATION_DESCRIPTOR_PLAYREADY_SCRAMBLED[]={VG_SESSION_OPERATION_DESC_TAG,0x05,VG_SESSION_OPERATION_LIVE,VG_SESSION_CONTENT_SOURCE_LINEAR,VG_SESSION_PLAYREADY_PROTECTION,VG_SESSION_CONTENT_TARGET_VIEWING,VG_SESSION_NO_PROTECTION};
	VG_UBYTE Media_Connection_Descriptor[]={VG_SESSION_MEDIA_CONNECTION_DESC_TAG,0x04,0x00,0x00,0x00,0x06};
        // REVIIST CONTENT DESCRIPTOR FOR SMOOTH STREAMING
        VG_UBYTE Content_Descriptor[]={VG_SESSION_CONTENT_TYPE_DESC_TAG,0x01,VG_SESSION_CONTENT_VOD_FLAG | VG_SESSION_CONTENT_OTT_FLAG};
	VG_UBYTE Asset_Descriptor[]={VG_SESSION_ASSET_DESC_TAG,0x19,0x30,0x30,0x30,0x30,0x2D,0x30,0x30,0x30,0x30,0x2D,0x32,0x30,0x30,0x36,0x31,0x32,0x33,0x31,0x31,0x32,0x30,0x30,0x35,0x39,0x00};

//	VG_UBYTE SSID_Descriptor[]={VG_SESSION_SSID_DESC_TAG,0x023,0x02,0x01,0x00};
	VG_UBYTE PMT_Descriptor[]={0x21,0x09,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0x01};//DUMMY -NEED TO BE REMOVED

	int OPERATION_DESCRIPTOR_PLAYREADY_SCRAMBLED_size = sizeof(OPERATION_DESCRIPTOR_PLAYREADY_SCRAMBLED);
	int Media_Connection_Descriptor_size = sizeof(Media_Connection_Descriptor);
	int Asset_Descriptor_size = sizeof(Asset_Descriptor);
//	int SSID_Descriptor_size=sizeof(SSID_Descriptor);
	int PMT_Descriptor_size=sizeof(PMT_Descriptor);

	VG_ULONG  desc_list_length= OPERATION_DESCRIPTOR_PLAYREADY_SCRAMBLED_size + Media_Connection_Descriptor_size + Asset_Descriptor_size;// + SSID_Descriptor_size;

	VG_UBYTE    *desc_list=(VG_UBYTE    *)malloc(desc_list_length);
	if(NULL == desc_list)
	{
		XDEBUG_ERROR_1(0u,"malloc %lu bytes for desc list failed",desc_list_length);
		return XL_ERROR;
	}
	memcpy(desc_list,OPERATION_DESCRIPTOR_PLAYREADY_SCRAMBLED,OPERATION_DESCRIPTOR_PLAYREADY_SCRAMBLED_size);
	j = OPERATION_DESCRIPTOR_PLAYREADY_SCRAMBLED_size;
	memcpy(desc_list+j,Media_Connection_Descriptor,Media_Connection_Descriptor_size);
	j=j+Media_Connection_Descriptor_size;
	memcpy(desc_list+j,Asset_Descriptor,Asset_Descriptor_size);
//	j=j+Asset_Descriptor_size;
//	memcpy(desc_list+j,SSID_Descriptor,SSID_Descriptor_size);

#else

	  XDEBUG_MILESTONE_0(0u,"XL_StreamOpen_OTT_DRM_VOD: Inside OTT DRM");

	  VG_UBYTE OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED[]={VG_SESSION_OPERATION_DESC_TAG,0x05,VG_SESSION_OPERATION_LIVE,VG_SESSION_CONTENT_SOURCE_LINEAR,VG_SESSION_DRM_PROTECTION,VG_SESSION_CONTENT_TARGET_VIEWING,VG_SESSION_NO_PROTECTION};
	  VG_UBYTE Media_Connection_Descriptor[]={VG_SESSION_MEDIA_CONNECTION_DESC_TAG,0x04,0x00,0x00,0x00,0x06};
         VG_UBYTE Content_Descriptor[]={VG_SESSION_CONTENT_TYPE_DESC_TAG,0x01,VG_SESSION_CONTENT_VOD_FLAG | VG_SESSION_CONTENT_OTT_FLAG}; 

  #if 1 //regular
	//  VG_UBYTE Asset_Descriptor[]={VG_SESSION_ASSET_DESC_TAG,0x11,0x42,0x30,0x30,0x30,0x32,0x32,0x33,0x38,0x39,0x32,0x55,0x30,0x2D,0x41,0x45,0x53,0x00};
/*        "http://10.201.196.78/ottdrm/home/MOVIE/home-SVOD3000000000921175-201310041319190000/home-SVOD3000000000921175-201310041319190000.m3u8", */
	  VG_UBYTE Asset_Descriptor[]={VG_SESSION_ASSET_DESC_TAG,0x2E,0x68,0x6F,0x6D,0x65,0x2D,0x53,0x56,0x4F,0x44,0x33,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x39,0x32,0x31,0x31,0x37,0x35,0x2D,0x32,0x30,0x31,0x33,0x31,0x30,0x30,0x34,0x31,0x33,0x31,0x39,0x31,0x39,0x30,0x30,0x30,0x30,0x00,0x00};
//	"http://10.201.196.78/ottdrm/home/MOVIE/home-SVOD3000000000920141-201307111858140000/home-SVOD3000000000920141-201307111858140000.ptr",
//	VG_UBYTE Asset_Descriptor[]={VG_SESSION_ASSET_DESC_TAG,0x2D,0x68,0x6F,0x6D,0x65,0x2D,0x53,0x56,0x4F,0x44,0x33,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x39,0x32,0x30,0x31,0x034,0x039,0x2D,0x32,0x30,0x31,0x33,0x30,0x38,0x30,0x31,0x30,0x36,0x32,0x38,0x31,0x37,0x30,0x30,0x30,0x30,0x00};
  #endif

  #if 0 //polarity
	  VG_UBYTE Asset_Descriptor[]={VG_SESSION_ASSET_DESC_TAG,0x04,0x32,0x30,0x31,0x00};
  #endif
  
  #if 0
	  VG_UBYTE SSID_Descriptor[]={VG_SESSION_SSID_DESC_TAG,0x02,0x01,0x01};
  #endif
	  #if 1
	  //VG_UBYTE SSID_Descriptor[]={VG_SESSION_SSID_DESC_TAG,0x02,0x02,0x01,VG_SESSION_HFECM_DESC_TAG,0x41,0x05,0x3E,0x01,0x04,0x00,0x00,0x00,0x01,0x02,0x10,0x42,0x30,0x30,0x30,0x32,0x32,0x33,0x38,0x39,0x32,0x55,0x30,0x2D,0x41,0x45,0x53,0x04,0x02,0x00,0x14,0x03,0x20,0xE3,0x37,0xF4,0x50,0x56,0x86,0x14,0x27,0x91,0xE3,0x36,0xAC,0x47,0x2C,0x06,0xBD,0x64,0x21,0x41,0x33,0x52,0x02,0xA4,0x9F,0xFB,0xEF,0x18,0x54,0x1B,0xE8,0x4C,0xEA,0x00};

/* HereSSID and  HFECM data from the full stack logs
14 05 01 04 03 02 01 16 04 00 00 00 03 19 2E 68 6F 6D 65 2D 53 56 4F 44 33 30 30 30 30 30 30 30 30 30 39 32 31 31 37 35 2D 32 30 31 33 31 30 30 34 31 33 31 39 31 39 30 30 30 30 00 00 18 02 02 00 29 59 05 56 01 04 00 00 00 0E 02 2C 68 6F 6D 65 2D 53 56 4F 44 33 30 30 30 30 30 30 30 30 30 39 32 31 31 37 35 2D 32 30 31 33 31 30 30 34 31 33 31 39 31 39 30 30 30 30 03 20 4C 3D 85 DC CC 66 32 EA AA 03 23 39 20 26 D1 AA CA 7B BA BE 34 C9 95 F0 DF 61 5D 0B 09 44 F3 92 00
*/
	VG_UBYTE SSID_Descriptor[]={VG_SESSION_SSID_DESC_TAG,0x02,0x02,0x00,VG_SESSION_HFECM_DESC_TAG,0x59,0x05,0x56,0x01,0x04,0x00,0x00,0x00,0x0E,0x02,0x2C,0x68,0x6F,0x6D,0x65,0x2D,0x53,0x56,0x4F,0x44,0x33,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x39,0x32,0x31,0x31,0x37,0x35,0x2D,0x32,0x30,0x31,0x33,0x31,0x30,0x30,0x34,0x31,0x33,0x31,0x39,0x31,0x39,0x30,0x30,0x30,0x30,0x03,0x20,0x4C,0x3D,0x85,0xDC,0xCC,0x66,0x32,0xEA,0xAA,0x03,0x23,0x39,0x20,0x26,0xD1,0xAA,0xCA,0x7B,0xBA,0xBE,0x34,0xC9,0x95,0xF0,0xDF,0x61,0x5D,0x0B,0x09,0x44,0xF3,0x92,0x00};


//	VG_UBYTE SSID_Descriptor[]={VG_SESSION_SSID_DESC_TAG,0x02,0x02,0x01,VG_SESSION_HFECM_DESC_TAG,0x59,0x05,0x56,0x01,0x04,0x00,0x00,0x00,0x0A,0x02,0x2C,0x68,0x6F,0x6D,0x65,0x2D,0x53,0x56,0x4F,0x44,0x33,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x39,0x32,0x30,0x31,0x34,0x39,0x2D,0x32,0x30,0x31,0x33,0x30,0x38,0x30,0x31,0x30,0x36,0x32,0x38,0x31,0x37,0x30,0x30,0x30,0x30,0x03,0x20,0x64,0x76,0x5A,0xAA,0xE9,0x59,0x1A,0x86,0x81,0x4D,0xE4,0x08,0xDF,0xC3,0x70,0x03,0x1B,0x2D,0x8B,0xEC,0xAB,0x29,0xA2,0x95,0xE1,0xB0,0xA1,0x8A,0x95,0xC5,0x34,0xCC,0x00};
  
  #endif

  #if 0
	  VG_UBYTE PMT_Descriptor[]={0x21,0x09,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x03,0x01};//DUMMY -NEED TO BE REMOVED                  
  #endif

  #if 1
	  VG_UBYTE PMT_Descriptor[]={0x21,0x09,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0x01};//DUMMY -NEED TO BE REMOVED                  
  #endif      
	  
	  int OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED_size=sizeof(OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED);
	  int Media_Connection_Descriptor_size=sizeof(Media_Connection_Descriptor);
	  int Content_Descriptor_size=sizeof(Content_Descriptor);
	  int Asset_Descriptor_size=sizeof(Asset_Descriptor);
	  int SSID_Descriptor_size=sizeof(SSID_Descriptor);
	  int PMT_Descriptor_size=sizeof(PMT_Descriptor);
	   VG_ULONG 	desc_list_length=OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED_size+Media_Connection_Descriptor_size+Content_Descriptor_size+Asset_Descriptor_size+SSID_Descriptor_size;//+PMT_Descriptor_size;
	    VG_UBYTE 	*desc_list=(VG_UBYTE 	*)malloc(desc_list_length);
		if (desc_list==NULL)
		{
		  XDEBUG_ERROR_1(0u,"malloc %lu bytes for desc list failed",desc_list_length);
		  return XL_ERROR;
		  
		}
		memcpy(desc_list,OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED,OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED_size);
		j=OPERATION_DESCRIPTOR_DRM_LIVE_SCRAMBLED_size;
		memcpy(desc_list+j,Media_Connection_Descriptor,Media_Connection_Descriptor_size);
		j=j+Media_Connection_Descriptor_size;
		memcpy(desc_list+j,Content_Descriptor,Content_Descriptor_size);
		j=j+Content_Descriptor_size;
		memcpy(desc_list+j,Asset_Descriptor,Asset_Descriptor_size);
		j=j+Asset_Descriptor_size;
		memcpy(desc_list+j,SSID_Descriptor,SSID_Descriptor_size);
		
		// j=j+SSID_Descriptor_size;
		// memcpy(desc_list+j,PMT_Descriptor,PMT_Descriptor_size);
#endif
		


		XDEBUG_MILESTONE_0(0u,"Calling  VG_SESSION_Open");		
		if  (VG_SESSION_Open (LLT_VG_CLIENT_ID,desc_list_length,desc_list,&LLT_VG_SESSION_HANDLE)!=VG_STATUS_OK) 
		{
		   XDEBUG_ERROR_0(0u,"VG_SESSION_Open failed immediately");
		   return XL_ERROR;
		
		}
		else
		{
		  XDEBUG_MILESTONE_1(0u,"VG_SESSION_Open sync return was VG_STATUS_OK, returned session handle is %lu ",LLT_VG_SESSION_HANDLE);
		}
		/*
		if  (VG_SESSION_PMTRequest(LLT_VG_SESSION_HANDLE,PMT_Descriptor_size,PMT_Descriptor,0,NULL)!=VG_STATUS_OK) 
		{
		   XDEBUG_ERROR_0(0u,"VG_SESSION_PMTRequest failed immediately");
		   return XL_ERROR;
		
		}
		else
		{
		  XDEBUG_MILESTONE_0(0u,"VG_SESSION_PMTRequest sync return was VG_STATUS_OK -waiting for async notifications to LLT_VG_SESSION_NOTIFICATION");
		}
		*/
		
		XDEBUG_MILESTONE_0(0u,"Blocking till callback of type VG_SESSION_NOTIFICATION_COMMON is received and parsed");				
		OSSemPend(llt_vg_session_sem,0,&os_err);					
		XDEBUG_MILESTONE_0(0u,"UnBlocking after  callback of type VG_SESSION_NOTIFICATION_COMMON was received and parsed");	
        if 	((common_status==XL_OK)&&(received_status_descriptor==XL_OK)&&(ascii_license_identifier!=NULL))
        {
	         XDEBUG_MILESTONE_0(0u,"VG_SESSION_Open succueeded and we received a License!!!");	
		}
        else
        {
		XDEBUG_ERROR_0(0u,"VG_SESSION_Open did not succueeded!!!");
		return XL_ERROR;
	    }
		
	
	  strcpy((char *)params.open_params.http_params.params,"src_offset=\"0\"");
	  strcpy((char *)params.open_params.http_params.url_path,(char *)url);
      XDEBUG_MILESTONE_4(0u,"XL_StreamOpen_OTT_DRM_LIVE(xCon=%d,url=\"%s\",decoder=%d,demux=%d). ", xCon, url, decoder, demux);

	  XDEBUG_MILESTONE_0(0u,"Calling  HDISetOperatingMode");
      if (HDISetOperatingMode (NORMAL_MODE) != OK )       {
              XDEBUG_ERROR_0(0u,"HDISetOperatingMode failed! ");
	           return XL_ERROR;
      }
    
    /* First we open the playback */
	/*
    if( HDIOpenPlayXt( xCon, fileName, (TAG*)&g_fileTag[xCon] ) != OK ) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDIOpenPlayXt(xCon=%d, fileName=\"%s\") failed!\n", xCon, fileName );
        return XL_ERROR;
    }
    */

	XDEBUG_MILESTONE_0(0u,"Calling  HDISHIM_OpenPlayXt");
	if( HDISHIM_OpenPlayXt(xCon,&params,(TAG*)&g_fileTag[xCon])!= OK ) 
	{
		XDEBUG_ERROR_0(0u,"HDISHIM_OpenPlayXt failed");
		//XDEBUG_MILESTONE_4(0u,"error parameters are:xCon=%d,url=\"%s\",url=\"%s\"",xCon,params.open_params.http_params.url_path,params.open_params.http_params.params,(TAG*)&g_fileTag[xCon]);
		return XL_ERROR;
	}

	XDEBUG_MILESTONE_0(0u,"Calling  Shim2MS_RegisterIPEventCallback");
	if(Shim2MS_RegisterIPEventCallback(xCon,IP_CALL_BACK)!=OK){
        XDEBUG_ERROR_1(0u,"XL_StreamOpen_OTT_DRM_VOD: Shim2MS_RegisterIPEventCallback(xCon=%d)  failed! ", xCon );
        return XL_ERROR;
    }

	XDEBUG_MILESTONE_0(0u,"Shim2MS_RegisterIPEventCallback Succeeded");

	XDEBUG_MILESTONE_0(0u,"Calling HARMONIZER_GetXConStreamConfig");	
    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XDEBUG_ERROR_0(0u,"HARMONIZER_GetXConStreamConfig failed! %s ");    
        return XL_ERROR;
    }
    else
    {
        TestModulation.frequency = stream_config.tuningConfig.frequency;
        TestModulation.modulation = QPSK_SPECT_NON_INV;
        TestRate.code_rate = stream_config.tuningConfig.FEC;
        TestRate.symbol_rate = stream_config.tuningConfig.symbol_rate;
        TestRate.rate_params_index = (TAG)0;

        XDEBUG_MILESTONE_7(0u,"INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %d \n \
                                                                        Coding = %d \n \
                                                                        Transport = %d ",
                                                                        xCon,
                                                                        stream_config.tuningConfig.frequency,
                                                                        stream_config.tuningConfig.symbol_rate,
                                                                        stream_config.tuningConfig.polarity,
                                                                        stream_config.tuningConfig.FEC,
                                                                        stream_config.coding,
                                                                        stream_config.transport);
    }

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"Set FileTag: old=%d ",*fileTag);

    decoder_ctx.isPrimary = 1;
    decoder_ctx.VideoDecoderNr[0] = 0;
    decoder_ctx.no_video_decoders = 1;
    decoder_ctx.no_audio_decoders = 1;
    decoder_ctx.AudioDecoderNr[0] = 0;

	XDEBUG_MILESTONE_0(0u,"Calling HDISetDecoderContext");	    
    /* Set the decoder context  */
    if(HDISetDecoderContext( decoder, &decoder_ctx)!= OK ) {
        XDEBUG_ERROR_2(0u,"HDIEnableDecoderXt(xConn=%d, decoder=%d) failed! ", xCon, decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
    }

	XDEBUG_MILESTONE_0(0u,"Calling HDIEnableDecoderXt");
    /* Enable the decoder and assosiate it to the xConnection */
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XDEBUG_ERROR_2(0u,"HDIEnableDecoderXt(xConn=%d, decoder=%d) failed! ", xCon, decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
    }


	XDEBUG_MILESTONE_0(0u,"Calling HDIDemuxRouteXt");	 
    /* Now after both source (tuner), and destination (file) are opened
     * we route the demux */
	if( HDIDemuxRouteXt( demux, xCon, PDT_MEMORYFRONTEND, 1, CDT_DECODER, decoder) != OK ) { 
       XDEBUG_ERROR_4(0u,"HDIDemuxRouteXt(demux=%d,xCon=%d,fileTag=%d,decoder=%d) failed! ", demux, xCon, g_fileTag[xCon], decoder );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        HDIDisableDecoderXt( decoder );
        return XL_ERROR;
     }
	
	 //if (xx==0)
	 //{xx=1;
	 //XDEBUG_MILESTONE_0(0u,"license gidon 7");
	XDEBUG_MILESTONE_0(0u,"Calling HDISHIM_SetXconnParam");	 	 
     if (HDISHIM_SetXconnParam(xCon , PARAM_DRM_LICENSE_IDENTIFIER, (char *)ascii_license_identifier)!=OK)
     {  
         XDEBUG_ERROR_2(0u,"HDISHIM_SetXconnParam(xConn=%d,PARAM_DRM_LICENSE_IDENTIFIER,param_info=%s) failed! ", xCon, license_identifier );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;

     }

	 //}
	 /*
	 else
	 {
	   XDEBUG_MILESTONE_0(0u,"license gidon ;");
     if (HDISHIM_SetXconnParam(xCon , PARAM_DRM_LICENSE_IDENTIFIER, "000;")!=OK)
     {  
         XDEBUG_ERROR_2(0u,"HDISHIM_SetXconnParam(xConn=%d,PARAM_DRM_LICENSE_IDENTIFIER,param_info=%s) failed! ", xCon, license_identifier );
        HDICloseFileXt( (TAG)g_fileTag[xCon] );
        return XL_ERROR;
	 
     }
	 }
	 */
  

    /* update outputparameter 'fileTag'*/
    *fileTag = (XULONG)g_fileTag[xCon];
    XDEBUG_MILESTONE_1(0u,"Set FileTag: new=%d ",*fileTag);
	// OTT : first check that pmt proccessing call has been arrived 
/*
	while (got_ott_drm_pmt== 0)
	{
		
			X_NDS_OS_Time_Delay(100);
			XDEBUG_MILESTONE_0(0u,"Wait 1 sec then check if PMT was called");
		
		
	}
	XDEBUG_MILESTONE_0(0u,"Got PMT notification from Shim");
*/
		
     /* And finally set the pids for this playback */
    PlaybackAVFlags = 0;
   /* And finally set the pids for this playback */
	for( i = 0; i < numPids; i++) {
		/* Pid */
        pids[0].es_pid = xlPidList[i].pid;
		/* Pid Type */
		switch(xlPidList[i].pidType) {
			case XL_PID_TYPE_VIDEO :
                if((stream_config.coding == XL_ENCODING_AVC_HD) ||
                   (stream_config.coding == XL_ENCODING_AVC_SD))
                {
                    pids[0].type    = ESD_VIDEO_MPEG4;
                } 
                else
                {
                    //pids[0].type    = ESD_VIDEO;
					pids[0].type    = ESD_VIDEO_MPEG4;
                }
                PlaybackAVFlags |= VIDEO_AVAILIBLE;
				break;
			case XL_PID_TYPE_AUDIO :
				if((stream_config.coding == XL_ENCODING_AVC_HD) ||
                   (stream_config.coding == XL_ENCODING_AVC_SD))
                {
                    //pids[0].type    = ESD_AUDIO_MPEG4;
					pids[0].type    = ESD_AUDIO_MPEG2_AAC;
                }
                else
                {
                    //pids[0].type = ESD_AUDIO;
					pids[0].type    = ESD_AUDIO_MPEG2_AAC;
                }
                PlaybackAVFlags |= AUDIO_AVAILIBLE;
				break;
			// case XL_PID_TYPE_PCR :
				// pids[0].type = ESD_PCR;
				// break;
			// case XL_PID_TYPE_DATA :
				// pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
				// break;
		}
		XDEBUG_MILESTONE_0(0u,"Calling HDIDemuxRouteXt");	 		
		if( HDISetConsumerPidsXt(demux, 1, pids)!= OK ) 
		{
            XDEBUG_ERROR_2(0u,"XL_StreamOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed! ", demux, pids[0].es_pid );
            return XL_ERROR;
        }
	}	

		//hdi_status = HDISetConsumerPidsXt(DEVICE_NO vdemux_id, UBYTE no_components, ESDESC *pid_list); hardoded meanwhile;
		// sending first pid (we were asked to separate the sendign of the pids
		/*pid_list[0].type = ESD_VIDEO_MPEG4;
		pid_list[0].es_pid = 0x2e;
	    if( HDISetConsumerPidsXt(2, 1, &pid_list)!= OK ) //HDISetConsumerPidsXt( demux, 1, pids ) != OK ) 
		{
            XDEBUG_MILESTONE_2(0u,"XL_StreamOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed!\n", demux, pids[0].es_pid );
            return XL_ERROR;
        }
		// sending the second pid		
		pid_list[0].type = ESD_AUDIO_MPEG2_AAC;
		pid_list[0].es_pid = 0x2f;	
		if( HDISetConsumerPidsXt(2, 1, &pid_list)!= OK ) 
		{
            XDEBUG_MILESTONE_2(0u,"XL_StreamOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d)  failed!\n", demux, pids[0].es_pid );
            return XL_ERROR;
        }
		*/

	  XDEBUG_MILESTONE_0(0u,"Calling HDISHIM_RegisterIPEventCb");	 				
      if(  HDISHIM_RegisterIPEventCb(xCon,IP_CALL_BACK)!=OK){
	       XDEBUG_ERROR_1(0u,"XL_StreamOpen: HDISHIM_RegisterIPEventCb(xCon=%d)  failed! ", xCon );
            return XL_ERROR;
	   }
    /* Set initial speed */
	/*
    if ( HDISetPlaySpeedXt( (TAG)g_fileTag[xCon], (XLONG)1000 ) != OK) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDISetPlaySpeedXt(fileTag=%d,speed=%d) failed!\n", g_fileTag[xCon], 1000 );
        return XL_ERROR;
    }*/
    /* set initial position */
	/*
    if (HDISetPlayPositionXt( (TAG)g_fileTag[xCon], FILE_START, 0 ) != OK) {
        XDEBUG_MILESTONE_2(0u,"XL_PlayOpen: HDISetPlayPositionXt(fileTag=%d,position=%d) failed!\n", g_fileTag[xCon], 0 );
        return XL_ERROR;
    }
    */
#ifdef PACE_ONLY
	XDEBUG_MILESTONE_0(0u,"Calling HDISetAVRoutingMode");	 				
	if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) 
	{
	     XDEBUG_ERROR_0(0u,"XL_StreamOpen: HDISetAVRoutingMode failed! " );
       	 return XL_ERROR;
	}
#endif
    return XL_OK;
}



/*===========================================================================*/     
XL_STATUS XL_StreamStart_LIVE_OTT_DRM(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_StreamStart_LIVE_OTT_DRM);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_StreamStart_LIVE_OTT_DRM(xCon=%d). ", xCon);


    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"FileTag:%d ",g_fileTag[xCon]);

    if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
        XDEBUG_ERROR_1(0u,"HDISetIEC958AudioSourceXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
    }


    /* Normally the system would wait for an OK from CA point of view
     * before starting audio and video */

    /* Start streaming Video to the decoder */ 
	/*
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
   	 if( HDIStartVideoXt( consumer ) != OK ) {
         XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDIStartVideoXt(decoder=%d) failed!\n", consumer );
         return XL_ERROR;
       }
    }
*/
    /* Start streaming Audio to the decoder */
    /* Start streaming Audio to the decoder */
	/*
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
    if( HDIStartAudioXt( consumer ) != OK ) {
        XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDIStartAudioXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
    }
*/
/*
	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_MILESTONE_1(0u,"XL_PlayStart: XL_LiveStart: HDIEnableSyncs(decoder=%d) failed!\n", consumer );
	}

	if( HDISetAudioMute(FALSE))
	{
		XDEBUG_MILESTONE_1(0u,"XL_PlayStart: HDISetAudioMute(decoder=%d) failed!\n", consumer );
	}
    }
*/
    /* Start the playback */
    if( HDIStartPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"HDIStartPlayXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return XL_ERROR;
    }
	// not relevant for OTT only for media share
    //if (HDISHIM_PMTProcessingComplete(xCon) != OK){XDEBUG_MILESTONE_1(0u,"XL_StreamStart: HDISHIM_PMTProcessingComplete(xcon=%d) failed!\n", xCon );
        //return XL_ERROR;}
		
	if(PlaybackAVFlags & VIDEO_AVAILIBLE) {  
   	 if( HDIStartVideoXt( consumer ) != OK ) {
         XDEBUG_ERROR_1(0u,"HDIStartVideoXt(decoder=%d) failed! ", consumer );
         return XL_ERROR;
       }
    }
	if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
    if( HDIStartAudioXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"HDIStartAudioXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
    }
	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_WARNING_1(0u,"HDIEnableSyncs(decoder=%d) failed! ", consumer );
	}

	if( HDISetAudioMute(FALSE))
	{
		XDEBUG_ERROR_1(0u,"HDISetAudioMute(decoder=%d) failed! ", consumer );
	}
    }
	
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
	if( HDIEnableVideoXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"HDIEnableVideoXt(decoder=%d) failed! ", consumer );
	}

	if( HDIEnableVideoPlaneXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"HDIEnableVideoPlaneXt(decoder=%d) failed! ", consumer );
	}
	
    }

    return XL_OK;
}

XL_STATUS XL_StreamStop_LIVE_OTT_DRM(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_StreamStop_LIVE_OTT_DRM);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_StreamStop_LIVE_OTT_DRM(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamStop_LIVE_OTT_DRM: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }
 	
    XDEBUG_MILESTONE_6(0u,"XL_StreamStop_LIVE_OTT_DRM: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_StreamStop_LIVE_OTT_DRM: FileTag:%d ",g_fileTag[xCon]);

    /* Stop decoding video */
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
     if( HDIStopVideoXt( consumer, FZ_BLACK ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamStop_LIVE_OTT_DRM: HDIStopVideoXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
     }
    }

    /* Stop decoding audio */
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
     if( HDIStopAudioXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamStop_LIVE_OTT_DRM: HDIStopAudioXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
     }
    }
     XDEBUG_MILESTONE_1(0u,"XL_StreamStop_LIVE_OTT_DRM: HDIStopAudioXt(decoder=%d) passed ", consumer ); 	
    /* Stop playback */
    if( HDIStopPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamStop_LIVE_OTT_DRM: HDIStopPlayXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return XL_ERROR;
    }
    return XL_OK;
}

/*===========================================================================*/   
XL_STATUS XL_StreamClose_LIVE_OTT_DRM(XCONNECTION xCon)
{
    
	XDEBUG_DEFINE_FUNC(XL_StreamClose_LIVE_OTT_DRM);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
	
	XDEBUG_MILESTONE_1(0u,"XL_StreamClose_LIVE_OTT_DRM(xCon=%d). ", xCon);
	llt_vg_session_close_sem=OSSemCreate(0);
	
    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamClose_LIVE_OTT_DRM: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"XL_StreamClose_LIVE_OTT_DRM: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_StreamClose_LIVE_OTT_DRM: FileTag:%d ",g_fileTag[xCon]);

    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamClose_LIVE_OTT_DRM: HDIDemuxUnrouteXt(demux=%d) failed! ", demux );
        return X_ERROR;
    }
    XDEBUG_MILESTONE_1(0u,"XL_StreamClose_LIVE_OTT_DRM: HDIDemuxUnrouteXt(demux=%d) passed ", demux );
    /* Close the recorded file */
    if( HDICloseFileXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamClose_LIVE_OTT_DRM: HDICloseFileXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return X_ERROR;
    }
    XDEBUG_MILESTONE_1(0u,"XL_StreamClose_LIVE_OTT_DRM: HDICloseFileXt(fileTag=%d) passed ", g_fileTag[xCon] );
		
    /* Disable the decoder we we used for playback */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_StreamClose_LIVE_OTT_DRM: HDIDisableDecoderXt(decoder=%d) failed! ", consumer );
        return X_ERROR;
    }
    XDEBUG_MILESTONE_1(0u,"XL_StreamClose_LIVE_OTT_DRM: HDIDisableDecoderXt(decoder=%d) passed ", consumer );
	

	XDEBUG_MILESTONE_1(0u,"calling VG_SESSION_Close(%d)",LLT_VG_SESSION_HANDLE);
	if (VG_SESSION_Close(LLT_VG_SESSION_HANDLE)!=VG_STATUS_OK)
	{
	  XDEBUG_ERROR_1(0u,"VG_SESSION_Close(%d) failed",LLT_VG_SESSION_HANDLE);
	  return X_ERROR;
	} 
	else
	{
	  XDEBUG_MILESTONE_1(0u,"VG_SESSION_Close(%d) sync return was OK -Blocking until async notification of type  VG_SESSION_NOTIFICATION_CLOSE_ACK is received",LLT_VG_SESSION_HANDLE);
	  OSSemPend(llt_vg_session_close_sem,0,&os_err);
	  XDEBUG_MILESTONE_0(0u,"Unblocking -received VG_SESSION_NOTIFICATION_CLOSE_ACK");
	}
	
		
    return XL_OK;
}

/*===========================================================================*/

XL_STATUS XL_LiveOpen_Using_VG_SESSION(  XCONNECTION     xCon,
                        XULONG          tuner,
                        XULONG          decoder,
                        XULONG          demux,
			XUSHORT			numPids,
                        XL_PID			*xlPidList,
						unsigned short network_id,
						unsigned short service_id,
						unsigned short CAS_ID
						)
{
    XDEBUG_DEFINE_FUNC(XL_LiveOpen_Using_VG_SESSION);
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
    
    XDEBUG_MILESTONE_4(0u,"XL_LiveOpen_Using_VG_SESSION(xCon=%d,tuner=%d,decoder=%d,demux=%d).", xCon, tuner, decoder, demux);
    /* Operating Mode needs to be set for LIVE as well - 
       Otherwise, No Audio */
    if (HDISetOperatingMode (NORMAL_MODE) != OK )
    {
	XDEBUG_ERROR_0(0u,"\rXL_LiveOpen_Using_VG_SESSION: HDISetOperatingMode failed!");
	return XL_ERROR;
    }

    /* Configure a tuner, and assosiate to the xCon */
    if( HDIActivateRfFrontEndXt( xCon, front_end, tuner ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_LiveOpen_Using_VG_SESSION: HDIActivateRfFrontEndXt(xCon=%d, tuner=%d) failed!", xCon, tuner );
        return XL_ERROR;
    }

    if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XDEBUG_ERROR_0(0u,"XL_LiveOpen_Using_VG_SESSION: HARMONIZER_GetXConStreamConfig failed! %s");    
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
        
        XDEBUG_MILESTONE_7(0u,"XL_LiveOpen_Using_VG_SESSION: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
                                                                        SymRate = %u \n \
                                                                        Polarity = %u \n \
                                                                        FEC = %u \n \
                                                                        Coding = %u \n \
                                                                        Transport = %u ", 
		       xCon, 
		       stream_config.tuningConfig.frequency,
		       stream_config.tuningConfig.symbol_rate,
		       stream_config.tuningConfig.polarity,
		       stream_config.tuningConfig.FEC,
		       stream_config.coding,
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
        XDEBUG_ERROR_2(0u,"XL_LiveOpen_Using_VG_SESSION: HDISetLnbPolarisationXt(tuner=%d, pol=%s) failed! ", tuner, TEST_POLARIZATION == HORIZONTAL ? "HOR" : "VERT");
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }
    
    /* Lock the tuner according to the tuning parameters */
    if( HDIRequestSatLockXt( tuner, &TestModulation, &TestRate ) != OK )  {
        XDEBUG_ERROR_2(0u,"XL_LiveOpen_Using_VG_SESSION: HDIRequestSatLockXt(tuner=%d, freq=%d) failed!", tuner, TestModulation.frequency );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Wait for a tuner Lock */
    XDEBUG_MILESTONE_1(0u,"XL_LiveOpen_Using_VG_SESSION: Locking to tuner %d...", tuner );
    while ((lockStat != SAT_FRONT_END_LOCKED) && (timeOut < TUNER_LOCK_TIMEOUT) ) {
        NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
        if( HDIRequestSatStatusXt ( tuner, &lockStat, &lockTag ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveOpen: HDIRequestSatStatusXt(tuner=%d) failed! %s", tuner );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }
        timeOut++;
    }
#elif defined(CABLE_FRONTEND_SUPPORTED)
    /* Lock the tuner according to the tuning parameters */
    if( HDIRequestCableLockXt( tuner, &TestCableParams) != OK )  {
        XDEBUG_ERROR_2(0u,"XL_LiveOpen_Using_VG_SESSION: HDIRequestCableLockXt(tuner=%d, freq=%d) failed!", tuner, TestCableParams.frequency );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Wait for a tuner Lock */
    XDEBUG_MILESTONE_1(0u,"XL_LiveOpen_Using_VG_SESSION: Locking to tuner %d...", tuner );
    while ((cable_lock_state != CABLE_FRONT_END_LOCKED) && (timeOut < TUNER_LOCK_TIMEOUT) ) {
        NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
        if( HDIRequestCableStatusXt ( tuner, &cable_lock_state, &cable_p ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveOpen: HDIRequestSatStatusXt(tuner=%d) failed! %s", tuner );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }
        timeOut++;
    }


    
#endif
    if (timeOut >= TUNER_LOCK_TIMEOUT) {
        XDEBUG_ERROR_1(0u,"XL_LiveOpen_Using_VG_SESSION: Tuner lock timeout !!! (tuner=%d)", tuner );
        XDEBUG_ERROR_1(0u,"XL_LiveOpen_Using_VG_SESSION: Tuner %d is NOT LOCKED", tuner );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }
    XDEBUG_MILESTONE_1(0u,"XL_LiveOpen_Using_VG_SESSION: Tuner %d is LOCKED", tuner );
	HDI_DECODER_CONTEXT vid_ctx;
			vid_ctx.isPrimary = 1;
			vid_ctx.VideoDecoderNr[0] = 0;
			vid_ctx.no_video_decoders = 1;
			vid_ctx.no_audio_decoders = 1;
			vid_ctx.AudioDecoderNr[0] = 0;
	HDISetDecoderContext( decoder, &vid_ctx);	

    /* Enable the decoder and assosiate it to the xConnection */
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_LiveOpen_Using_VG_SESSION: HDIEnableDecoderXt(xConn=%d, decoder=%d) failed!", xCon, decoder );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        return XL_ERROR;
    }

    /* Now after both source (tuner), and destination (decoder) are opened
     * we route the demux */
    if( HDIDemuxRouteXt( demux, xCon, prod_type, tuner, CDT_DECODER, decoder) != OK ) {
        XDEBUG_ERROR_4(0u,"XL_LiveOpen_Using_VG_SESSION: HDIDemuxRouteXt(demux=%d,xCon=%d,tuner=%d,decoder=%d) failed!", demux, xCon, tuner, decoder );
        HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
        HDIDisableDecoderXt( decoder );
        return XL_ERROR;
    }

#ifdef XTVSER_FEATURE_XADS
	PLE_TEST_GetPLID(xCon, &playlist_handle);
	if (ILLEGAL_PL_ID==playlist_handle) {
		PLE_TEST_GetInitialPlaylist(&playlist_handle, E_PL_LIVE, "LIVE");
		PLE_TEST_Store(xCon, playlist_handle);
	}
	PLE_PlaylistCreate(xCon, playlist_handle);
#endif				
	
    /* And finally set the pids for this playback */
    for( pidCount = 0; pidCount < numPids; pidCount++) {
	/* Pid */
        pids[0].es_pid = xlPidList[pidCount].pid;
	/* Pid Type */
	switch(xlPidList[pidCount].pidType) {
	    case XL_PID_TYPE_VIDEO :
		pids[0].type    = XLVideoToESDVideo(stream_config.coding);
                LiveAVFlags |= VIDEO_AVAILIBLE;
		break;
	    case XL_PID_TYPE_AUDIO :
		pids[0].type = XLAudioToESDAudio(stream_config.audioType);
		if (pids[0].type != 0)
		{
		    LiveAVFlags |= AUDIO_AVAILIBLE;
		}
		break;
	    case XL_PID_TYPE_PCR :
		pids[0].type = ESD_PCR;
		break;
	    case XL_PID_TYPE_DATA :
		pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
		break;
        }
				
        XDEBUG_MILESTONE_2(0u,"XL_LiveOpen_Using_VG_SESSION: HDISetConsumerPidsXt - Type = %d ES PID = %d ", pids[0].type, pids[0].es_pid);
        if( HDISetConsumerPidsXt( demux, 1, pids ) != OK ) {
            XDEBUG_ERROR_2(0u,"XL_LiveOpen_Using_VG_SESSION: HDISetConsumerPidsXt(demux=%d, Vpid=%d) for failed!", demux, pids[0].es_pid );
            HDIDemuxUnrouteXt( demux );
            HDIDisableDecoderXt( decoder );
            HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
            return XL_ERROR;
        }
    }
#ifdef PACE_ONLY    
    if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) {
	XDEBUG_ERROR_0(0u,"XL_LiveOpen_Using_VG_SESSION: HDISetAVRoutingMode failed!" );
	return XL_ERROR;
    }
#endif


  int j=0;
 llt_vg_session_sem=OSSemCreate(0);
	  
	  if  (VG_SESSION_RegisterClient (LLT_VG_SESSION_NOTIFICATION,&LLT_VG_CLIENT_ID)!=VG_STATUS_OK  )
	  {
	  
	  XDEBUG_ERROR_0(0u,"VG_SESSION_RegisterClient failed! ");
	  return XL_ERROR;
	  
	  }
	  XDEBUG_MILESTONE_1(0u,"VG_SESSION_RegisterClient passed,LLT client id is:%d",LLT_VG_CLIENT_ID);
	  // while (1)
	  // {
	  // NDS_OS_Time_Delay ( NDS_OS_Time_Tick_Per_Sec());
	  // }
	  //14 05 01 01 02  02 01
	  VG_UBYTE OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED[]={VG_SESSION_OPERATION_DESC_TAG,0x05,VG_SESSION_OPERATION_LIVE,VG_SESSION_CONTENT_SOURCE_LINEAR,VG_SESSION_CA_PROTECTION,VG_SESSION_CONTENT_TARGET_VIEWING,VG_SESSION_NO_PROTECTION};
	  VG_UBYTE Media_Connection_Descriptor[]={VG_SESSION_MEDIA_CONNECTION_DESC_TAG,0x04,0x00,0x00,0x00,xCon};//(VG_UBYTE)xCon};
	  // #if 0
	  // VG_UBYTE Asset_Descriptor[]={VG_SESSION_ASSET_DESC_TAG,0x04,0x31,0x30,0x30,0x00};//0x01,0x64};
	  // #endif
	  // #if 1
	  // VG_UBYTE Asset_Descriptor[]={VG_SESSION_ASSET_DESC_TAG,0x04,0x32,0x30,0x31,0x00};//0x01,0x64};
	  // #endif
	  // #if 0
	  // VG_UBYTE SSID_Descriptor[]={VG_SESSION_SSID_DESC_TAG,0x02,0x01,0x01};//0x02,/*VG_SESSION_SSID_TYPE*/100,/*VG_SESSION_TYPE_DEFAULT*/111};
	  // #endif
	  // #if 1
	  // VG_UBYTE SSID_Descriptor[]={VG_SESSION_SSID_DESC_TAG,0x02,0x02,0x01};//0x02,/*VG_SESSION_SSID_TYPE*/100,/*VG_SESSION_TYPE_DEFAULT*/111};
	  // #endif
	  
	  
       XL_PID* my_xl_pid_list[2];
	  int audio_video_scarmbled_pids=0;
	  for( pidCount = 0; pidCount < numPids; pidCount++) {
	/* Pid */
   if ((xlPidList[pidCount].pidType==XL_PID_TYPE_VIDEO)||(xlPidList[pidCount].pidType==XL_PID_TYPE_AUDIO))
    if (xlPidList[pidCount].ecmPid>0)
	{  
	 if (audio_video_scarmbled_pids==2)
	 {
	   XDEBUG_ERROR_0(0u,"Can't have more than 2 video/audio pids");
	  return XL_ERROR;
	 }
	my_xl_pid_list[audio_video_scarmbled_pids]=&(xlPidList[pidCount]);
	   audio_video_scarmbled_pids=audio_video_scarmbled_pids+1;
	 }  
	   }
        
		

	  
	  
	  
	  
	 // unsigned short  network_id=0xA603;
	  //unsigned short  service_id=0x0002;
	 // unsigned short  CAS_ID=0x0944;
	  //unsigned short ecm_pid=0x050E;
	  //unsigned short  vid_pid=0x0920;
	  //unsigned short  aud_pid=0x0921;
	  printf("gigi size of short %d\n",sizeof(unsigned short));
	  
          /* REVIST PMT Descriptor data */
	  VG_UBYTE PMT_Descriptor[15];
	  PMT_Descriptor[0]=VG_SESSION_REQUEST_ID_DESC_TAG;
	  PMT_Descriptor[1]=0x04;
	  PMT_Descriptor[2]=0x00;
	  PMT_Descriptor[3]=0x00;
	  PMT_Descriptor[4]=0x00;
	  PMT_Descriptor[5]=0x01;
	  
	  PMT_Descriptor[6]=VG_SESSION_SERVICE_INFO_DESC_TAG;
	  PMT_Descriptor[7]=0x07;
      PMT_Descriptor[8]=(network_id&0xFF00)>>8;
	  PMT_Descriptor[9]=network_id&0x00FF;
	  PMT_Descriptor[10]=(service_id&0xFF00)>>8;
	  PMT_Descriptor[11]=service_id&0x00FF;
	  PMT_Descriptor[12]=VG_SESSION_SOURCE_TRANSPORT_DVB;
	  PMT_Descriptor[13]=0x00;
	  PMT_Descriptor[14]=0x0c;
	  //gidon new VG_UBYTE PMT_Descriptor[]={0x21,0x09,0x00,0x00,0x00,0x00,0xA6,0x03,0x00,0x02,0x01};//DUMMY -NEED TO BE REMOVED                  
	  
	  //21 09 00 00 00 01 00 00 00 00 01 
     //cas id //network id //service id ecm pid video pid 
	 VG_UBYTE *PMT_STREAM_Descriptor;
	 int PMT_STREAM_Descriptor_size;
	 if (audio_video_scarmbled_pids==2)
	 {
	 PMT_STREAM_Descriptor=(VG_UBYTE 	*)malloc(26);
	 if (PMT_STREAM_Descriptor==NULL)
	 {
	 XDEBUG_ERROR_0(0u,"Can't Allocate 26 bytes via malloc ");
	  return XL_ERROR;
	 }
	 PMT_STREAM_Descriptor[0]=VG_SESSION_GROUP_DESC_TAG;
     PMT_STREAM_Descriptor[1]=0x0C;
	 PMT_STREAM_Descriptor[2]=VG_SESSION_MPEG_CA_DESC_TAG;
	 PMT_STREAM_Descriptor[3]=0x04;
	 PMT_STREAM_Descriptor[4]=(CAS_ID&0xFF00)>>8;
	 PMT_STREAM_Descriptor[5]=CAS_ID&0x00FF;
	 PMT_STREAM_Descriptor[6]=(((*my_xl_pid_list[0]).ecmPid)&0xFF00)>>8;//(ecm_pid&0xFF00)>>8;
	 PMT_STREAM_Descriptor[7]=((*my_xl_pid_list[0]).ecmPid)&0x00FF;//ecm_pid&0x00FF;
	 
	 PMT_STREAM_Descriptor[8]=VG_SESSION_STREAM_DESC_TAG;
	 PMT_STREAM_Descriptor[9]=0x04;
	 PMT_STREAM_Descriptor[10]=(((*my_xl_pid_list[0]).pid)&0xFF00)>>8;//(vid_pid&0xFF00)>>8;
	 PMT_STREAM_Descriptor[11]=((*my_xl_pid_list[0]).pid)&0x00FF;//vid_pid&0x00FF;
	 PMT_STREAM_Descriptor[12]=VG_SESSION_STREAM_ACTION_ADD;
	 PMT_STREAM_Descriptor[13]=0;
	 PMT_STREAM_Descriptor[14]=VG_SESSION_GROUP_DESC_TAG;
	 PMT_STREAM_Descriptor[15]=0x0C;
	 PMT_STREAM_Descriptor[16]=VG_SESSION_MPEG_CA_DESC_TAG;
	 PMT_STREAM_Descriptor[17]=0X04;
	 PMT_STREAM_Descriptor[18]=(CAS_ID&0xFF00)>>8;
	 PMT_STREAM_Descriptor[19]=CAS_ID&0x00FF;
	 PMT_STREAM_Descriptor[20]=(((*my_xl_pid_list[1]).ecmPid)&0xFF00)>>8;//(ecm_pid&0xFF00)>>8;
	 PMT_STREAM_Descriptor[21]=((*my_xl_pid_list[1]).ecmPid)&0x00FF;//ecm_pid&0x00FF;
	 PMT_STREAM_Descriptor[22]=VG_SESSION_STREAM_DESC_TAG;
	 PMT_STREAM_Descriptor[23]=0x04;
	 PMT_STREAM_Descriptor[24]=(((*my_xl_pid_list[1]).pid)&0xFF00)>>8;//(aud_pid&0xFF00)>>8;
	 PMT_STREAM_Descriptor[25]=((*my_xl_pid_list[1]).pid)&0x00FF;//aud_pid&0x00FF;
	 PMT_STREAM_Descriptor[26]=VG_SESSION_STREAM_ACTION_ADD;
	 PMT_STREAM_Descriptor[27]=0x01;
	 
	 PMT_STREAM_Descriptor_size=28;
	 }
	 else if (audio_video_scarmbled_pids==1)
	 {
	  PMT_STREAM_Descriptor=(VG_UBYTE 	*)malloc(13);
	 if (PMT_STREAM_Descriptor==NULL)
	 {
	 XDEBUG_ERROR_0(0u,"Can't Allocate 13 bytes via malloc ");
	  return XL_ERROR;
	 }
	 
	 PMT_STREAM_Descriptor[0]=VG_SESSION_GROUP_DESC_TAG;
     PMT_STREAM_Descriptor[1]=0x0C;
	 PMT_STREAM_Descriptor[2]=VG_SESSION_MPEG_CA_DESC_TAG;
	 PMT_STREAM_Descriptor[3]=0x04;
	 PMT_STREAM_Descriptor[4]=(CAS_ID&0xFF00)>>8;
	 PMT_STREAM_Descriptor[5]=CAS_ID&0x00FF;
	 PMT_STREAM_Descriptor[6]=(((*my_xl_pid_list[0]).ecmPid)&0xFF00)>>8;//(ecm_pid&0xFF00)>>8;
	 PMT_STREAM_Descriptor[7]=((*my_xl_pid_list[0]).ecmPid)&0x00FF;//ecm_pid&0x00FF;
	 
	 PMT_STREAM_Descriptor[8]=VG_SESSION_STREAM_DESC_TAG;
	 PMT_STREAM_Descriptor[9]=0x03;
	 PMT_STREAM_Descriptor[10]=(((*my_xl_pid_list[0]).pid)&0xFF00)>>8;//(vid_pid&0xFF00)>>8;
	 PMT_STREAM_Descriptor[11]=((*my_xl_pid_list[0]).pid)&0x00FF;//vid_pid&0x00FF;
	 PMT_STREAM_Descriptor[12]=VG_SESSION_STREAM_ACTION_ADD;
	 PMT_STREAM_Descriptor[13]=0x01;
	 
	  PMT_STREAM_Descriptor_size=14;
	 }
	 else if (audio_video_scarmbled_pids==0)
	 {
	 PMT_STREAM_Descriptor=NULL;
	 PMT_STREAM_Descriptor_size=0;
	 }
	 
	  //gidon new VG_UBYTE PMT_STREAM_Descriptor[]={VG_SESSION_GROUP_DESC_TAG,0x0B,VG_SESSION_MPEG_CA_DESC_TAG,0x04,0x09,0x44,0x05,0x0E,VG_SESSION_STREAM_DESC_TAG,0x03,0x09,0x20,VG_SESSION_STREAM_ACTION_ADD,VG_SESSION_GROUP_DESC_TAG,0x0B,VG_SESSION_MPEG_CA_DESC_TAG,0x04,0x09,0x44,0x05,0x0E,VG_SESSION_STREAM_DESC_TAG,0x03,0x09,0x21,VG_SESSION_STREAM_ACTION_ADD};//DUMMY -NEED TO BE REMOVED                  
	      

      		  
	  
	  //printf("gidon ********************gidon");
	  int OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED_size=sizeof(OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED);
	  int Media_Connection_Descriptor_size=sizeof(Media_Connection_Descriptor);
	  // int Asset_Descriptor_size=sizeof(Asset_Descriptor);
	  // int SSID_Descriptor_size=sizeof(SSID_Descriptor);
      int PMT_Descriptor_size=sizeof(PMT_Descriptor);
	  //gidon new int PMT_STREAM_Descriptor_size=sizeof(PMT_STREAM_Descriptor);
	  //printf("gidon2 ********************gidon2");
      VG_ULONG 	desc_list_length=OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED_size+Media_Connection_Descriptor_size;//+Asset_Descriptor_size+SSID_Descriptor_size;//+PMT_Descriptor_size;
	    VG_UBYTE 	*desc_list=(VG_UBYTE 	*)malloc(desc_list_length);
		//printf("gidon3 ********************gidon3");
		if (desc_list==NULL)
		{
		  XDEBUG_ERROR_1(0u,"malloc %lu bytes for desc list failed",desc_list_length);
		  return XL_ERROR;
		  
		}
		//printf("gidon4 ********************gidon4");
		memcpy(desc_list,OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED,OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED_size);
		j=OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED_size;
		memcpy(desc_list+j,Media_Connection_Descriptor,Media_Connection_Descriptor_size);
		j=j+Media_Connection_Descriptor_size;
		// memcpy(desc_list+j,Asset_Descriptor,Asset_Descriptor_size);
		// j=j+Asset_Descriptor_size;
		// memcpy(desc_list+j,SSID_Descriptor,SSID_Descriptor_size);
		
		// j=j+SSID_Descriptor_size;
		// memcpy(desc_list+j,PMT_Descriptor,PMT_Descriptor_size);
		
		//printf("gidon5 ********************gidon5");
		
		
		if  (VG_SESSION_Open (LLT_VG_CLIENT_ID,desc_list_length,desc_list,&LLT_VG_SESSION_HANDLE)!=VG_STATUS_OK) 
		{
		   XDEBUG_ERROR_0(0u,"VG_SESSION_Open failed immediately");
		   return XL_ERROR;
		
		}
		else
		{
		  XDEBUG_MILESTONE_1(0u,"VG_SESSION_Open sync return was VG_STATUS_OK, returned session handle is %lu ",LLT_VG_SESSION_HANDLE);
		}
		
		if  (VG_SESSION_PMTRequest(LLT_VG_SESSION_HANDLE,PMT_Descriptor_size,PMT_Descriptor,PMT_STREAM_Descriptor_size,PMT_STREAM_Descriptor)!=VG_STATUS_OK) 
		{
		   XDEBUG_ERROR_0(0u,"VG_SESSION_PMTRequest failed immediately");
		   return XL_ERROR;
		
		}
		else
		{
		  XDEBUG_MILESTONE_0(0u,"VG_SESSION_PMTRequest sync return was VG_STATUS_OK -waiting for async notifications to LLT_VG_SESSION_NOTIFICATION");
		}
		
		
		// printf("gidon6 ********************gidon6");
		XDEBUG_MILESTONE_0(0u,"Blocking till callback of type VG_SESSION_NOTIFICATION_COMMON is received and parsed");					
		OSSemPend(llt_vg_session_sem,0,&os_err);					
		XDEBUG_MILESTONE_0(0u,"UnBlocking after  callback of type VG_SESSION_NOTIFICATION_COMMON was received and parsed");	
        if 	(common_status==XL_OK)
        {
            XDEBUG_MILESTONE_0(0u,"VG_SESSION_Open&VG_SESSION_PMTRequest succueeded ");	
		}
        else
        {
           XDEBUG_ERROR_0(0u,"VG_SESSION_Open did not succueeded!!!");
		   return XL_ERROR;
		   
        }		
		 


    return XSTATUS_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveStart_Using_VG_SESSION(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_LiveStart_Using_VG_SESSION);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    UBYTE signalStregth=0;
    
    XDEBUG_MILESTONE_1(0u,"XL_LiveStart_Using_VG_SESSION(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveStart_Using_VG_SESSION: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_LiveStart_Using_VG_SESSION: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_LiveStart_Using_VG_SESSION: FileTag:%d ",g_fileTag[xCon]);
//    if (HDISetAudioFormatXt(consumer, HDMI, HDI_MPEG_PCM_FORMAT) == FEATURE_NOT_SUPPORTED)
    {
//	XDEBUG_MILESTONE_1(0u,"XL_LiveStart: HDISetAudioFormatXt(decoder=%d, HDI_SPDIF, HDI_MPEG_PCM_FORMAT) = FEATURE_NOT_SUPPORTED !\n", consumer );
	if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
//	if (HDISetDigitalAudioSourceXt(consumer, IEC958_OUTPUT, DECODED_PCM) != OK) {
	    XDEBUG_ERROR_1(0u,"XL_LiveStart_Using_VG_SESSION: HDISetIEC958AudioSourceXt(decoder=%d) failed! ", consumer );
	    return XL_ERROR;
	}
    }

    /* Normally the system would wait for an OK from CA point of view
     * before starting audio and video */

    /* Start streaming Video to the decoder */
    /* FELIXJ - Start Video only when it is available */
    if(LiveAVFlags & VIDEO_AVAILIBLE)
    {
        if( HDIStartVideoXt( consumer ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveStart_Using_VG_SESSION: HDIStartVideoXt(decoder=%d) failed! ", consumer );
            return XL_ERROR;
        }
    }

    /* FELIXJ - Start Audio only when it is available */
    if(LiveAVFlags & AUDIO_AVAILIBLE)
    {
        /* Start streaming Audio to the decoder */
        if( HDIStartAudioXt( consumer ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveStart_Using_VG_SESSION: HDIStartAudioXt() failed! ", consumer );
            return XL_ERROR;
        }
    }

	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_WARNING_1(0u,"XL_LiveStart_Using_VG_SESSION: HDIEnableSyncs() failed! ", consumer );
	}

	if( HDIEnableVideoXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_LiveStart_Using_VG_SESSION: HDIEnableVideoXt() failed! ", consumer );
	}

	if( HDIEnableVideoPlaneXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"XL_LiveStart_Using_VG_SESSION: HDIEnableVideoPlaneXt() failed! ", consumer );
	}

    if( HDISetAudioMute(FALSE))
	{
		XDEBUG_ERROR_1(0u,"XL_LiveStart_Using_VG_SESSION: HDISetAudioMute() failed! ", consumer );
	}
    
	/* This is just to get the signal strength. */
	if(HDIGetRfSignalStrengthXt(CABLE,producer,&signalStregth) == OK)
	{
		XDEBUG_MILESTONE_1(0u,"HDIGetRfSignalStrengthXt Signal Strength = %d ",signalStregth);
	}
	else
	{
		XDEBUG_ERROR_0(0u,"HDIGetRfSignalStrengthXt: Error in getting RF signal Strength ");
	}
    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveStop_Using_VG_SESSION(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_LiveStop_Using_VG_SESSION);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_LiveStop_Using_VG_SESSION(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveStop_Using_VG_SESSION: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_LiveStop_Using_VG_SESSION: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_LiveStop_Using_VG_SESSION: FileTag:%d ",g_fileTag[xCon]);

    /* FELIXJ - Start Video only when it is available */
    if(LiveAVFlags & VIDEO_AVAILIBLE)
    {    
        /* Stop decoding video */
        if( HDIStopVideoXt( consumer, FZ_BLACK ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveStop_Using_VG_SESSION: HDIStopVideoXt(decoder=%d) failed! ", consumer );
            return XL_ERROR;
        }
    }

    /* FELIXJ - Start Audio only when it is available */
    if(LiveAVFlags & AUDIO_AVAILIBLE)
    {
        /* Stop decoding audio */
        if( HDIStopAudioXt( consumer ) != OK ) {
            XDEBUG_ERROR_1(0u,"XL_LiveStop_Using_VG_SESSION: HDIStopAudioXt(decoder=%d) failed! ", consumer );
            return XL_ERROR;
        }
    }

    return XL_OK;
}
/*===========================================================================*/
XL_STATUS XL_LiveClose_Using_VG_SESSION(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_LiveClose_Using_VG_SESSION);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
    RF_FRONT_ENDS front_end;
#if defined(SAT_FRONTEND_SUPPORTED)
	front_end = SATELLITE;
#elif defined(CABLE_FRONTEND_SUPPORTED)
	front_end = CABLE;
#endif

    XDEBUG_MILESTONE_1(0u,"XL_LiveClose_Using_VG_SESSION(xCon=%d).", xCon);
    
	
	
	llt_vg_session_close_sem=OSSemCreate(0);
	XDEBUG_MILESTONE_1(0u,"calling VG_SESSION_Close(%d)",LLT_VG_SESSION_HANDLE);
	if (VG_SESSION_Close(LLT_VG_SESSION_HANDLE)!=VG_STATUS_OK)
	{
	  XDEBUG_ERROR_1(0u,"VG_SESSION_Close(%d) failed",LLT_VG_SESSION_HANDLE);
	  return X_ERROR;
	} 
	else
	{
	  XDEBUG_MILESTONE_1(0u,"VG_SESSION_Close(%d) sync return was OK -Blocking until async notification of type  VG_SESSION_NOTIFICATION_CLOSE_ACK is received",LLT_VG_SESSION_HANDLE);
	  OSSemPend(llt_vg_session_close_sem,0,&os_err);
	  XDEBUG_MILESTONE_0(0u,"Unblocking -received VG_SESSION_NOTIFICATION_CLOSE_ACK");
	}
	
	
	
    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveClose_Using_VG_SESSION: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
        return XL_ERROR;
    }

    XDEBUG_MILESTONE_6(0u,"XL_LiveClose_Using_VG_SESSION: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_LiveClose_Using_VG_SESSION: FileTag:%d",g_fileTag[xCon]);
     
    /* close also playback in live */
/*    if (PlayInLiveXcon != 0)
      {
      XL_FreePlayInLive(PlayInLiveXcon);
      
      }*/
    

    /* Unrout the demux we used for this recording */
    if( HDIDemuxUnrouteXt( demux ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveClose_Using_VG_SESSION: HDIDemuxUnrouteXt(demux=%d) failed!", demux );
        return X_ERROR;
    }

 
    /* Deactivate the tuner providing the Live stream */
    if( HDIDeactivateRfFrontEndXt( xCon, front_end, producer ) != OK ) {
        XDEBUG_ERROR_2(0u,"XL_LiveClose_Using_VG_SESSION: HDIDeactivateRfFrontEndXt(xCon=%d, tuner=%d) failed!", xCon, producer );
        return XL_ERROR;
    }

    /* Disable the decoder use for Live viewing */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_LiveClose_Using_VG_SESSION: HDIDisableDecoderXt(decoder=%d) failed! ", consumer );
        return X_ERROR;
    }

    /* FELIXJ - Reset the flag */ 
    LiveAVFlags = 0;

    /* re-initalize playlist_handle */
/*   if (playlist_handle != ILLEGAL_PL_ID)
    {
	PLO_DeletePlaylist(playlist_handle);
	playlist_handle = ILLEGAL_PL_ID;
	PLE_TEST_SetGlobalHandle(ILLEGAL_PL_ID);
	}*/
    
    return XL_OK;
}

/*===========================================================================*/



#endif
#ifdef LLT_MGW

LLT_DRM_LicenseData DrmLicense;

							/*Need cm_id, dest_UDN and HTTP_REQ_Identifier*/
XL_STATUS XL_GW_StreamLiveOpen(	XCONNECTION 	xCon,
							XULONG			tuner,
							XUCHAR			*fileName,
							XULONG			*fileTag,
							XULONG			demux,
							XUSHORT 		numPids,
							XL_PID			*xlPidList,
							XBOOL			isAppend,
							int socdesc,
							unsigned int SessionId)
{
		XDEBUG_DEFINE_FUNC(XL_GW_LiveOpen);
		SAT_LOCK_STATUS lockStat = SAT_FRONT_END_NOT_LOCKED;
		TAG 			lockTag;
		ESDESC			pids[XL_MAX_PIDS];
		int 			pidCount = 0;
		XULONG			timeOut = 0;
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
		SHIM_OPEN_PARAMS params;
		PARAM_INFO_TYPE drm_id;
		
		uint32_t gwStatus;

	
		XDEBUG_MILESTONE_4(0u,"XL_GW_LiveOpen(xCon=%d,tuner=%d,fileName=\"%s\",demux=%d).", xCon, tuner, fileName, demux);
		XDEBUG_MILESTONE_3(0u,"XL_GW_LiveOpen(FREQ = %d, SR = %d, FEC = %d).",TestModulation.frequency,TestRate.symbol_rate,TestRate.code_rate);
	
		/* Configure a tuner, and assosiate to the xCon */
		if( HDIActivateRfFrontEndXt( xCon, front_end, tuner ) != OK ) {
			XDEBUG_ERROR_2(0u,"XL_GW_LiveOpen: HDIActivateRfFrontEndXt(xCon=%d, STELLITE, tuner=%d) failed!", xCon, tuner );
			return XL_ERROR;
		}
	
		if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
		{
			XDEBUG_ERROR_0(0u,"XL_GW_LiveOpen: HARMONIZER_GetXConStreamConfig failed!");    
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
			
			XDEBUG_MILESTONE_7(0u,"XL_GW_LiveOpen: INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
																			SymRate = %u \n \
																			Polarity = %u \n \
																			FEC = %d \n \
																			Coding = %d \n \
																			Transport = %d ", 
																			xCon, 
																			stream_config.tuningConfig.frequency,
																			stream_config.tuningConfig.symbol_rate,
																			stream_config.tuningConfig.polarity,
																			stream_config.tuningConfig.FEC,
																			stream_config.coding,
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
			XDEBUG_ERROR_2(0u,"XL_GW_LiveOpen: HDISetLnbPolarisationXt(tuner=%d, pol=%s) failed! ", tuner, TEST_POLARIZATION == HORIZONTAL ? "HOR" : "VERT");
			HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
			return XL_ERROR;
		}
	
		/* Lock the tuner according to the tuning parameters */
		if( HDIRequestSatLockXt( tuner, &TestModulation, &TestRate ) != OK )  {
			XDEBUG_ERROR_2(0u,"XL_GW_LiveOpen: HDIRequestSatLockXt(tuner=%d, freq=%d) failed! ", tuner, TestModulation.frequency );
			HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
			return XL_ERROR;
		}
	
		/* Wait for a tuner Lock */
		XDEBUG_MILESTONE_1(0u,"XL_GW_LiveOpen: Locking to tuner %d...", tuner );
		while ((lockStat != SAT_FRONT_END_LOCKED) && (timeOut < TUNER_LOCK_TIMEOUT) ) {
			printf("sleep \n\r");
			sleep(2);
			printf("after sleep \n\r");

			if( HDIRequestSatStatusXt ( tuner, &lockStat, &lockTag ) != OK ) {
				XDEBUG_ERROR_1(0u,"XL_GW_LiveOpen: HDIRequestSatStatusXt(tuner=%d) failed! %s", tuner );
				HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
				return XL_ERROR;
			}
			timeOut++;
		}
					printf("sat status returned\n\r");
#elif defined(CABLE_FRONTEND_SUPPORTED)
		/* Lock the tuner according to the tuning parameters */
		if( HDIRequestCableLockXt( tuner, &TestCableParams) != OK )  {
			XDEBUG_ERROR_2(0u,"XL_GW_LiveOpen: HDIRequestCableLockXt(tuner=%d, freq=%d) failed!", tuner, TestCableParams.frequency );
			HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
			return XL_ERROR;
		}
	
		/* Wait for a tuner Lock */
		XDEBUG_MILESTONE_1(0u,"XL_GW_LiveOpen: Locking to tuner %d...", tuner );

		while ((cable_lock_state != CABLE_FRONT_END_LOCKED) && (timeOut < TUNER_LOCK_TIMEOUT) ) {
			NDS_OS_Time_Delay (2 * NDS_OS_Time_Tick_Per_Sec());
			if( HDIRequestCableStatusXt ( tuner, &cable_lock_state, &cable_p ) != OK ) {
				XDEBUG_ERROR_1(0u,"XL_LiveOpen: HDIRequestSatStatusXt(tuner=%d) failed! %s", tuner );
				HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
				return XL_ERROR;
			}
			timeOut++;
		}
	
	
		
#endif
		printf("tuner locked\n\r");

		if (timeOut >= TUNER_LOCK_TIMEOUT) {
			XDEBUG_ERROR_1(0u,"XL_GW_LiveOpen: Tuner lock timeout !!! (tuner=%d)", tuner );
			XDEBUG_ERROR_1(0u,"XL_GW_LiveOpen: Tuner %d is NOT LOCKED", tuner );
			HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
			return XL_ERROR;
		}
		XDEBUG_MILESTONE_1(0u,"XL_GW_LiveOpen: Tuner %d is LOCKED", tuner );
if( HDIDemuxRouteXt( demux, xCon, prod_type, tuner, CDT_DRM_TO_NETWORK, 0) != OK ) {
		XDEBUG_ERROR_4(0u,"XL_GW_LiveOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,tuner=%d,fileTag=%d) failed!", demux, xCon, tuner, g_fileTag[xCon]);
		HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );

	/* error - Filetag is not init */
		HDICloseFileXt( (TAG)g_fileTag[xCon] );
		return XL_ERROR;
	}

unsigned char uniquedevName[] = "MGW_1";
params.type = SHIM_PLAYER_TYPE_LIVE_TO_NETWORK;
params.open_params.live2net_params.connection_manager_id = 123456;
params.open_params.live2net_params.http_request_id = 2;
params.open_params.live2net_params.unique_device_name=uniquedevName;

		/*The params has to come from gateway and has to be communicated to client.*/
		if(HDISHIM_OpenPlayXt(xCon,&params,(TAG*)&g_fileTag[xCon])){
				XDEBUG_ERROR_4(0u,"XL_GW_LiveOpen: HDISHIM_OpenPlayXt(demux=%d,xCon=%d,tuner=%d,fileTag=%d) failed!", demux, xCon, tuner, g_fileTag[xCon]);
				
			/* error - Filetag is not init */
				HDICloseFileXt( (TAG)g_fileTag[xCon] );
				return XL_ERROR;
			}
		/* Normally the producer and consumer are configured before the demux is routed.
		 However, when recording, the file is not opened until after the call to HDIDemuxRoutXt.
		 This allows the file to be opened and closed without destroying the Xconnection
		 when a loss of signal occurs. */
	
	PMT_DATA pmtToClient;
		/* And finally set the pids for this recording */
		for( pidCount = 0; pidCount < numPids; pidCount++) {
			/* Pid */
			pids[pidCount].es_pid = xlPidList[pidCount].pid;
			/* Pid Type */
		switch(xlPidList[pidCount].pidType) {
			case XL_PID_TYPE_VIDEO :
			pids[0].type    = XLVideoToESDVideo(stream_config.coding);
			pmtToClient.video_pid = xlPidList[pidCount].pid; 
			pmtToClient.pcr_pid = xlPidList[pidCount].pid; 
			pmtToClient.video_enc_type = pids[0].type ;
				/*if( HDISHIM_SetConsumerPidsXt( demux,xCon, 1, &pids[pidCount] ) != OK )  {
					XDEBUG_ERROR_2(0u,"XL_GW_LiveOpen: HDISHIM_SetConsumerPidsXt(demux=%d, pidCount=%d) failed! ", demux, pidCount );
					HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
					HDICloseFileXt( (TAG)g_fileTag[xCon] );
					HDIDemuxUnrouteXt( demux );
					return XL_ERROR;
				}*/
				XDEBUG_MILESTONE_2(0u,"XL_GW_LiveOpen: HDISHIM_SetConsumerPidsXt(demux=%d, pidCount=%d)", demux, pidCount );
			pids[2].type = ESD_PCR;
			pids[2].es_pid = xlPidList[pidCount].pid;;
				XDEBUG_MILESTONE_2(0u,"XL_GW_LiveOpen: HDISHIM_SetConsumerPidsXt(demux=%d, pidCount=%d)", demux, pidCount );
				
			break;
				case XL_PID_TYPE_AUDIO :
				pids[1].type = XLAudioToESDAudio(stream_config.audioType);
				pmtToClient.audio_pid = xlPidList[pidCount].pid; 
			pmtToClient.audio_enc_type = pids[0].type ;
					/*if( HDISHIM_SetConsumerPidsXt( demux,xCon, 1, &pids[pidCount] ) != OK )  {
					XDEBUG_ERROR_2(0u,"XL_GW_LiveOpen: HDISHIM_SetConsumerPidsXt(demux=%d, pidCount=%d) failed! ", demux, pidCount );
					HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
					HDICloseFileXt( (TAG)g_fileTag[xCon] );
					HDIDemuxUnrouteXt( demux );
					return XL_ERROR;
				}*/
				XDEBUG_MILESTONE_2(0u,"XL_GW_LiveOpen: HDISHIM_SetConsumerPidsXt(demux=%d, pidCount=%d)", demux, pidCount );
				break;
				case XL_PID_TYPE_PCR :
				break;
				case XL_PID_TYPE_DATA :
					pids[pidCount].type = ESD_DSMCC_OBJ_CAROUSEL;
					break;
			}
		
			
			XDEBUG_MILESTONE_3(0u,"HDISetConsumerPidsXt: pid[%d] = %d Type =%d ", pidCount, pids[pidCount].es_pid,pids[pidCount].type);
		}
		if( HDISHIM_SetConsumerPidsXt(demux,xCon, 2, &pids)!= OK ) 
			XDEBUG_ERROR_2(0u,"XL_GW_LiveOpen: HDISHIM_SetConsumerPidsXt(demux=%d, pidCount=%d) failed! ", demux, pidCount );

		/*Here we need to first get drm licnece identifier and then call set xonn with it
		param_info is NULL in case of unencrypted stream out*/

		
		
		int j=0;
		 llt_vg_session_sem=OSSemCreate(0);
			  
			  if  (VG_SESSION_RegisterClient (LLT_VG_SESSION_NOTIFICATION,&LLT_VG_CLIENT_ID)!=VG_STATUS_OK	)
			  {
			  
			  XDEBUG_ERROR_0(0u,"VG_SESSION_RegisterClient failed! ");
			  return XL_ERROR;
			  
			  }
			  XDEBUG_MILESTONE_1(0u,"VG_SESSION_RegisterClient passed,LLT client id is:%d",LLT_VG_CLIENT_ID);
			  VG_UBYTE OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED[]={VG_SESSION_OPERATION_DESC_TAG,
			  0x05,
			  VG_SESSION_OPERATION_LIVE,
			  VG_SESSION_CONTENT_SOURCE_LINEAR,
			  VG_SESSION_CA_PROTECTION,
			  VG_SESSION_CONTENT_TARGET_NETWORK,
			  VG_SESSION_DRM_PROTECTION};
			  VG_UBYTE Media_Connection_Descriptor[]={VG_SESSION_MEDIA_CONNECTION_DESC_TAG,0x04,0x00,0x00,0x00,xCon};//(VG_UBYTE)xCon};
			 VG_UBYTE Secure_session_descriptor[7];  
			 	
				Secure_session_descriptor[0]=VG_SESSION_SSID_DESC_TAG;
				Secure_session_descriptor[1]=0x5 ;
				Secure_session_descriptor[2]=VG_SESSION_SSID_ID,
				Secure_session_descriptor[3]= (SessionId&0xFF000000)>>24;
				Secure_session_descriptor[4]= (SessionId&0x00FF0000)>>16;
				Secure_session_descriptor[5]= (SessionId&0x0000FF00)>>8;				
				Secure_session_descriptor[6]= SessionId&0x000000FF;
	
			  
			   XL_PID* my_xl_pid_list[2];
			  int audio_video_scarmbled_pids=0;
			  for( pidCount = 0; pidCount < numPids; pidCount++) {
			/* Pid */
		   if ((xlPidList[pidCount].pidType==XL_PID_TYPE_VIDEO)||(xlPidList[pidCount].pidType==XL_PID_TYPE_AUDIO))
			if (xlPidList[pidCount].ecmPid>0)
			{  
			 if (audio_video_scarmbled_pids==2)
			 {
			   XDEBUG_ERROR_0(0u,"Can't have more than 2 video/audio pids");
			  return XL_ERROR;
			 }
			my_xl_pid_list[audio_video_scarmbled_pids]=&(xlPidList[pidCount]);
			   audio_video_scarmbled_pids=audio_video_scarmbled_pids+1;
			 }	
			   }
				
				
		
			  
			  
			  
			  int network_id = 0x2C;
			  int service_id = 0x65;
			  int CAS_ID = 0x1708;
	  VG_UBYTE PMT_Descriptor[15];
	  PMT_Descriptor[0]=VG_SESSION_REQUEST_ID_DESC_TAG;
	  PMT_Descriptor[1]=0x04;
	  PMT_Descriptor[2]=0x00;
	  PMT_Descriptor[3]=0x00;
	  PMT_Descriptor[4]=0x00;
	  PMT_Descriptor[5]=0x01;

	  PMT_Descriptor[6]=VG_SESSION_SERVICE_INFO_DESC_TAG;
	  PMT_Descriptor[7]=0x07;
      PMT_Descriptor[8]=(network_id&0xFF00)>>8;
	  PMT_Descriptor[9]=network_id&0x00FF;
	  PMT_Descriptor[10]=(service_id&0xFF00)>>8;
	  PMT_Descriptor[11]=service_id&0x00FF;
	  PMT_Descriptor[12]=VG_SESSION_SOURCE_TRANSPORT_DVB;
	  PMT_Descriptor[13]=0x00;
	  PMT_Descriptor[14]=0x0c;

	 VG_UBYTE *PMT_STREAM_Descriptor;
	 int PMT_STREAM_Descriptor_size;
	 if (audio_video_scarmbled_pids==2)
	 {
	 PMT_STREAM_Descriptor=(VG_UBYTE 	*)malloc(28);
	 if (PMT_STREAM_Descriptor==NULL)
	 {
	 XDEBUG_ERROR_0(0u,"Can't Allocate 26 bytes via malloc ");
	  return XL_ERROR;
	 }
	 PMT_STREAM_Descriptor[0]=VG_SESSION_GROUP_DESC_TAG;
     PMT_STREAM_Descriptor[1]=0x0C;
	 PMT_STREAM_Descriptor[2]=VG_SESSION_MPEG_CA_DESC_TAG;
	 PMT_STREAM_Descriptor[3]=0x04;
	 PMT_STREAM_Descriptor[4]=(CAS_ID&0xFF00)>>8;
	 PMT_STREAM_Descriptor[5]=CAS_ID&0x00FF;
	 PMT_STREAM_Descriptor[6]=(((*my_xl_pid_list[0]).ecmPid)&0xFF00)>>8;//(ecm_pid&0xFF00)>>8;
	 PMT_STREAM_Descriptor[7]=((*my_xl_pid_list[0]).ecmPid)&0x00FF;//ecm_pid&0x00FF;
	 
	 PMT_STREAM_Descriptor[8]=VG_SESSION_STREAM_DESC_TAG;
	 PMT_STREAM_Descriptor[9]=0x04;
	 PMT_STREAM_Descriptor[10]=(((*my_xl_pid_list[0]).pid)&0xFF00)>>8;//(vid_pid&0xFF00)>>8;
	 PMT_STREAM_Descriptor[11]=((*my_xl_pid_list[0]).pid)&0x00FF;//vid_pid&0x00FF;
	 PMT_STREAM_Descriptor[12]=VG_SESSION_STREAM_ACTION_ADD;
	 PMT_STREAM_Descriptor[13]=0x01;
	 PMT_STREAM_Descriptor[14]=VG_SESSION_GROUP_DESC_TAG;
	 PMT_STREAM_Descriptor[15]=0x0C;
	 PMT_STREAM_Descriptor[16]=VG_SESSION_MPEG_CA_DESC_TAG;
	 PMT_STREAM_Descriptor[17]=0X04;
	 PMT_STREAM_Descriptor[18]=(CAS_ID&0xFF00)>>8;
	 PMT_STREAM_Descriptor[19]=CAS_ID&0x00FF;
	 PMT_STREAM_Descriptor[20]=(((*my_xl_pid_list[1]).ecmPid)&0xFF00)>>8;//(ecm_pid&0xFF00)>>8;
	 PMT_STREAM_Descriptor[21]=((*my_xl_pid_list[1]).ecmPid)&0x00FF;//ecm_pid&0x00FF;
	 PMT_STREAM_Descriptor[22]=VG_SESSION_STREAM_DESC_TAG;
	 PMT_STREAM_Descriptor[23]=0x04;
	 PMT_STREAM_Descriptor[24]=(((*my_xl_pid_list[1]).pid)&0xFF00)>>8;//(aud_pid&0xFF00)>>8;
	 PMT_STREAM_Descriptor[25]=((*my_xl_pid_list[1]).pid)&0x00FF;//aud_pid&0x00FF;
	 PMT_STREAM_Descriptor[26]=VG_SESSION_STREAM_ACTION_ADD;
	 PMT_STREAM_Descriptor[27]=0x02;
	 
	 PMT_STREAM_Descriptor_size=28;
	 }
	 else if (audio_video_scarmbled_pids==1)
	 {
	  PMT_STREAM_Descriptor=(VG_UBYTE 	*)malloc(14);
	 if (PMT_STREAM_Descriptor==NULL)
	 {
	 XDEBUG_ERROR_0(0u,"Can't Allocate 13 bytes via malloc ");
	  return XL_ERROR;
	 }
	 
	 PMT_STREAM_Descriptor[0]=VG_SESSION_GROUP_DESC_TAG;
     PMT_STREAM_Descriptor[1]=0x0C;
	 PMT_STREAM_Descriptor[2]=VG_SESSION_MPEG_CA_DESC_TAG;
	 PMT_STREAM_Descriptor[3]=0x04;
	 PMT_STREAM_Descriptor[4]=(CAS_ID&0xFF00)>>8;
	 PMT_STREAM_Descriptor[5]=CAS_ID&0x00FF;
	 PMT_STREAM_Descriptor[6]=(((*my_xl_pid_list[0]).ecmPid)&0xFF00)>>8;//(ecm_pid&0xFF00)>>8;
	 PMT_STREAM_Descriptor[7]=((*my_xl_pid_list[0]).ecmPid)&0x00FF;//ecm_pid&0x00FF;
	 
	 PMT_STREAM_Descriptor[8]=VG_SESSION_STREAM_DESC_TAG;
	 PMT_STREAM_Descriptor[9]=0x03;
	 PMT_STREAM_Descriptor[10]=(((*my_xl_pid_list[0]).pid)&0xFF00)>>8;//(vid_pid&0xFF00)>>8;
	 PMT_STREAM_Descriptor[11]=((*my_xl_pid_list[0]).pid)&0x00FF;//vid_pid&0x00FF;
	 PMT_STREAM_Descriptor[12]=VG_SESSION_STREAM_ACTION_ADD;
	 PMT_STREAM_Descriptor[13]=0x01;
	 
	  PMT_STREAM_Descriptor_size=14;
	 }
	 else if (audio_video_scarmbled_pids==0)
	 {
	 PMT_STREAM_Descriptor=NULL;
	 PMT_STREAM_Descriptor_size=0;
	 }
			 
			  int OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED_size=sizeof(OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED);
			  int Media_Connection_Descriptor_size=sizeof(Media_Connection_Descriptor);
			  int Secure_session_descriptor_size=sizeof(Secure_session_descriptor);

			  int PMT_Descriptor_size=sizeof(PMT_Descriptor);
			  VG_ULONG	desc_list_length=OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED_size+
			  							Media_Connection_Descriptor_size
			  							+Secure_session_descriptor_size;
				VG_UBYTE	*desc_list=(VG_UBYTE	*)malloc(desc_list_length);
			
				if (desc_list==NULL)
				{
				  XDEBUG_ERROR_1(0u,"malloc %lu bytes for desc list failed",desc_list_length);
				  return XL_ERROR;
				  
				}

				memcpy(desc_list,OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED,OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED_size);
				j=OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED_size;

				memcpy(desc_list+j,Media_Connection_Descriptor,Media_Connection_Descriptor_size);
				j=j+Media_Connection_Descriptor_size;
				
				memcpy(desc_list+j,Secure_session_descriptor,Secure_session_descriptor_size);
				j=j+Secure_session_descriptor_size;
				
				if	(VG_SESSION_Open (LLT_VG_CLIENT_ID,desc_list_length,desc_list,&LLT_VG_SESSION_HANDLE)!=VG_STATUS_OK) 
				{
				   XDEBUG_ERROR_0(0u,"VG_SESSION_Open failed immediately");
				   return XL_ERROR;
				
				}
				else
				{
				  XDEBUG_MILESTONE_1(0u,"VG_SESSION_Open sync return was VG_STATUS_OK, returned session handle is %lu ",LLT_VG_SESSION_HANDLE);
				}
				
				if	(VG_SESSION_PMTRequest(LLT_VG_SESSION_HANDLE,PMT_Descriptor_size,PMT_Descriptor,PMT_STREAM_Descriptor_size,PMT_STREAM_Descriptor)!=VG_STATUS_OK) 
				{
				   XDEBUG_ERROR_0(0u,"VG_SESSION_PMTRequest failed immediately");
				   return XL_ERROR;
				
				}
				else
				{
				  XDEBUG_MILESTONE_0(0u,"VG_SESSION_PMTRequest sync return was VG_STATUS_OK -waiting for async notifications to LLT_VG_SESSION_NOTIFICATION");
				}
				
				
				
				XDEBUG_MILESTONE_0(0u,"Blocking till callback of type VG_SESSION_NOTIFICATION_COMMON is received and parsed");					
				OSSemPend(llt_vg_session_sem,0,&os_err);					
				XDEBUG_MILESTONE_0(0u,"UnBlocking after  callback of type VG_SESSION_NOTIFICATION_COMMON was received and parsed"); 

//		if(HDISHIM_SetXconnParam(xCon , PARAM_DRM_LICENSE_IDENTIFIER, 0/*ascii_license_identifier*/) != OK)
				if(HDISHIM_SetXconnParam(xCon , PARAM_DRM_LICENSE_IDENTIFIER, ascii_license_identifier) != OK)
				{
						XDEBUG_ERROR_2(0u,"XL_GW_LiveOpen: HDISHIM_SetXconnParam(demux=%d, pidCount=%d) failed! ", demux, pidCount );
						HDIDeactivateRfFrontEndXt( xCon, front_end, tuner );
						HDICloseFileXt( (TAG)g_fileTag[xCon] );
						HDIDemuxUnrouteXt( demux );
						return XL_ERROR;
				}
				sendPMTData (socdesc,pmtToClient);
				{
					memcpy(DrmLicense.License_identifier, license_identifier,license_identifier_length);
					DrmLicense.IdentifierLength = license_identifier_length;
					gwStatus = LLT_DRM_LicenseOperation(LLT_DRM_LICENSE_GET_LICENSE,&DrmLicense);
					if(gwStatus!=VGC_DRM_STATUS_OK)
					{
						XDEBUG_ERROR_1(0u,"LLT_DRM_LicenseOperation failed with error = %d ", gwStatus);
					}
					sendLicenseData(socdesc,&DrmLicense);
					
					for(j=0;j<license_identifier_length;j++)
					XDEBUG_HIGH_REPORT_3(0u,"license identifier before  coversion - Byte number %u: in decimal:%u, in bits %s",j+1,
					(unsigned int)DrmLicense.License_identifier[j],
					byte_to_binary((unsigned int)DrmLicense.License_identifier[j]));
				}
						

				if	(common_status==XL_OK)
				{
					XDEBUG_MILESTONE_0(0u,"VG_SESSION_Open&VG_SESSION_PMTRequest succueeded "); 
				}
				else
				{
				   XDEBUG_ERROR_0(0u,"VG_SESSION_Open did not succueeded!!!");
				  // return XL_ERROR;
				   
				}		
		return XSTATUS_OK;
	}//XL_STATUS XL_RecordO
/*===========================================================================*/
XL_STATUS XL_GW_StreamLiveClose(XCONNECTION xCon)
	{
		XDEBUG_DEFINE_FUNC(XL_GW_LiveClose);
		DEVICE_NO			demux, producer, consumer;
		PRODUCER_DEV_TYPE	prod_dev_type;
		CONSUMER_DEV_TYPE	cons_dev_type;
		RF_FRONT_ENDS front_end;
#if defined(SAT_FRONTEND_SUPPORTED)
		front_end = SATELLITE;
#elif defined(CABLE_FRONTEND_SUPPORTED)
		front_end = CABLE;
#endif
	XSTATUS gwStatus;

	llt_vg_session_close_sem=OSSemCreate(0);
	
		XDEBUG_MILESTONE_1(0u,"XL_GW_LiveClose(xCon=%d).", xCon);
	
		/* Get all the device detailes for this xConnection */
		if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
			XDEBUG_ERROR_1(0u,"XL_GW_LiveClose: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
			return X_ERROR;
		}
		XDEBUG_MILESTONE_6(0u,"XL_GW_LiveClose: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
		XDEBUG_MILESTONE_1(0u,"XL_GW_LiveClose: FileTag:%d",g_fileTag[xCon]);
	
	
	
		/* Deactivate the tuner we played live from from */
		if( HDIDeactivateRfFrontEndXt( xCon, front_end, producer ) != OK ) {
			XDEBUG_ERROR_2(0u,"XL_GW_LiveClose: HDIDeactivateRfFrontEndXt(xCon=%d, tuner=%d) failed!", xCon, producer );
			return XL_ERROR;
		}

		if( HDICloseFileXt( (TAG)g_fileTag[xCon] ) != OK ) {
				XDEBUG_ERROR_1(0u,"XL_GW_LiveClose: HDICloseFileXt(fileTag=%d) failed! %s", g_fileTag[xCon] );
				return XL_ERROR;
			}

	
		/* Unrout the demux we used for this recording */
		if(HDISHIM_DemuxUnrouteXt(demux,xCon) != OK ) {
			XDEBUG_ERROR_1(0u,"XL_GW_LiveClose: HDIDemuxUnrouteXt(demux=%d) failed!", demux );
			return XL_ERROR;
		}

	gwStatus = LLT_DRM_LicenseOperation(LLT_DRM_LICENSE_DESTROY_OBJECT,&DrmLicense);
	if(gwStatus!=VGC_DRM_STATUS_OK)
	{
		XDEBUG_ERROR_1(0u,"LLT_DRM_LicenseOperation failed with error = %d ", gwStatus);
	}
	XDEBUG_MILESTONE_1(0u,"calling VG_SESSION_Close(%d)",LLT_VG_SESSION_HANDLE);
	if (VG_SESSION_Close(LLT_VG_SESSION_HANDLE)!=VG_STATUS_OK)
	{
		XDEBUG_ERROR_1(0u,"VG_SESSION_Close(%d) failed",LLT_VG_SESSION_HANDLE);
		return X_ERROR;
	} 
	else
	{
	  XDEBUG_MILESTONE_1(0u,"VG_SESSION_Close(%d) sync return was OK -Blocking until async notification of type  VG_SESSION_NOTIFICATION_CLOSE_ACK is received",LLT_VG_SESSION_HANDLE);
	  OSSemPend(llt_vg_session_close_sem,0,&os_err);
	  XDEBUG_MILESTONE_0(0u,"Unblocking -received VG_SESSION_NOTIFICATION_CLOSE_ACK");
	}
	
		return XL_OK;
	}


/*===========================================================================*/
XL_STATUS XL_GW_StreamLiveStart(XCONNECTION xCon)
	{
		XDEBUG_DEFINE_FUNC(XL_GW_LiveStart);
		HDI_STATUS			hdiStat;
		DEVICE_NO			demux, producer, consumer;
		PRODUCER_DEV_TYPE	prod_dev_type;
		CONSUMER_DEV_TYPE	cons_dev_type;
	
		XDEBUG_MILESTONE_1(0u,"XL_GW_LiveStart(xCon=%d).", xCon);
	
		hdiStat = COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer );
		if( hdiStat != OK ) {
			XDEBUG_ERROR_1(0u,"XL_GW_LiveStart: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
			return XL_ERROR;
		}
	
		XDEBUG_MILESTONE_6(0u,"XL_GW_LiveStart: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
		XDEBUG_MILESTONE_1(0u,"XL_GW_LiveStart: FileTag:%d",g_fileTag[xCon]);
	
		hdiStat = HDIStartPlayXt( (TAG)g_fileTag[xCon] );
		if( hdiStat != OK ) {
			XDEBUG_ERROR_1(0u,"XL_GW_LiveStart: HDIStartPlayXt(fileTag=%d) failed!", g_fileTag[xCon] );
			return XL_ERROR;
		}
	
		return XL_OK;
	}

/*===========================================================================*/
XL_STATUS XL_GW_StreamLiveStop(XCONNECTION xCon)
	{
		XDEBUG_DEFINE_FUNC(XL_GW_LiveStop);
		DEVICE_NO			demux, producer, consumer;
		PRODUCER_DEV_TYPE	prod_dev_type;
		CONSUMER_DEV_TYPE	cons_dev_type; 
	  XDEBUG_MILESTONE_1(0u,"XL_GW_LiveStop(xCon=%d).", xCon);
	
		/* Get all the device detailes for this xConnection */
		if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK )  {
			XDEBUG_ERROR_1(0u,"XL_GW_LiveStop: COREResolveXconnectionXt(xCon=%d) failed!", xCon );
			return X_ERROR;
		}
		XDEBUG_MILESTONE_6(0u,"XL_GW_LiveStop: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
		XDEBUG_MILESTONE_1(0u,"XL_GW_LiveStop: FileTag:%d",g_fileTag[xCon]);
	
		
		/* Stop the recording */
		if( HDIStopPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
			XDEBUG_ERROR_1(0u,"XL_GW_LiveStop: HDIRecordStopXt(fileTag=%d) failed!", g_fileTag[xCon] );
			return X_ERROR;
		}
	
		return XL_OK;
	}
LLT_DRM_LicenseData Ldata;

/*===========================================================================*/

	XL_STATUS XL_GW_CL_LiveOpen(XCONNECTION 			xCon,
	 						XULONG          tuner,
							XULONG					decoder,
							XULONG					demux,
							XULONG			*fileTag,
							XUSHORT 		numPids,
							XL_PID			*xlPidList,
							int socdesc)
	{ 
		XDEBUG_DEFINE_FUNC(XL_GW_CL_LiveOpen);
		XDEBUG_MILESTONE_0(0u,"start XL_GW_CL_LiveOpen");
		ESDESC	pids[3];
		int 	i;
		int j=0;
		XL_STREAM_CONFIG stream_config;
		SHIM_OPEN_PARAMS params;
		//params.type=XCON_TYPE_OTT;
		params.type=SHIM_PLAYER_TYPE_STREAM_FROM_NETWORK;
		got_ott_drm_pmt=0;
		char asciiIdentifier[(VGC_DRM_LICENSE_IDENTIFIER_LEN*2)+1];
		RF_FRONT_ENDS front_end;	
			front_end = MEMORY;
			PMT_DATA pmt;

		 uint32_t drm_status;

		XDEBUG_MILESTONE_3(0u,"XL_StreamOpen_OTT_DRM_LIVE(xCon=%d,decoder=%d,demux=%d). ", xCon, decoder, demux);
	
		  if (HDISetOperatingMode (NORMAL_MODE) != OK )
		  {
		  XDEBUG_ERROR_0(0u,"HDISetOperatingMode failed! ");
		  return XL_ERROR;
		  }
		
			if( HDIActivateRfFrontEndXt( xCon, front_end, tuner ) != OK ) {
				XDEBUG_ERROR_2(0u,"XL_GW_LiveOpen: HDIActivateRfFrontEndXt(xCon=%d, MEMORY, tuner=%d) failed!", xCon, tuner );
				return XL_ERROR;
			}



	if(getPMTData(socdesc,&pmt)!= XSTATUS_OK){
		XDEBUG_ERROR_0(0u,"Get PMT failed");
		return XL_ERROR;
	}
	
	if(getLicenseData(socdesc,&Ldata)!= X_OK)
	{
		XDEBUG_ERROR_0(0u,"Get License from gateway failed");
	}else
	{
		XDEBUG_MILESTONE_3(0u,"Identifier length = %d, License lengeth = %d, Sublicense length = %d",
						Ldata.IdentifierLength,
						Ldata.License_length,
						Ldata.subLicenseIndexLength);
		for(j=0;j<Ldata.IdentifierLength;j++)
			XDEBUG_HIGH_REPORT_3(0u,"license identifier before  coversion - Byte number %u: in decimal:%u, in bits %s",j+1,
					(unsigned int)Ldata.License_identifier[j],
					byte_to_binary((unsigned int)Ldata.License_identifier[j]));
	}

		unsigned char uniquedevName[] = "http://10.197.43.235:80/stream/one.ts"; 
		params.type = SHIM_PLAYER_TYPE_STREAM_FROM_NETWORK;
		params.open_params.streamFromNet_params.connection_manager_id = 123456;
		params.open_params.streamFromNet_params.http_request_id = 2;
		params.open_params.streamFromNet_params.gw_service_locator=uniquedevName;
		if( HDISHIM_OpenPlayXt(xCon,&params,(TAG*)&g_fileTag[xCon])!= OK ) 
		{
			XDEBUG_ERROR_0(0u,"HDISHIM_OpenPlayXt failed");
			
			return XL_ERROR;
		}
		if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
		{
			XDEBUG_ERROR_0(0u,"HARMONIZER_GetXConStreamConfig failed! %s ");	
			return XL_ERROR;
		}
		else
		{
			TestModulation.frequency = stream_config.tuningConfig.frequency;
			TestModulation.modulation = QPSK_SPECT_NON_INV;
			TestRate.code_rate = stream_config.tuningConfig.FEC;
			TestRate.symbol_rate = stream_config.tuningConfig.symbol_rate;
			TestRate.rate_params_index = (TAG)0;
	
			XDEBUG_MILESTONE_7(0u,"INFORMATION !!! HARMONIZER_GetXConStreamConfig(xcon=%d)! \n Frequency = %u\n \
																			SymRate = %u \n \
																			Polarity = %u \n \
																			FEC = %d \n \
																			Coding = %d \n \
																			Transport = %d ",
																			xCon,
																			stream_config.tuningConfig.frequency,
																			stream_config.tuningConfig.symbol_rate,
																			stream_config.tuningConfig.polarity,
																			stream_config.tuningConfig.FEC,
																			stream_config.coding,
																			stream_config.transport);
		}
	
		/* update outputparameter 'fileTag'*/
	{
			HDI_DECODER_CONTEXT vid_ctx;
			vid_ctx.isPrimary = 1;
			vid_ctx.VideoDecoderNr[0] = 0;
			vid_ctx.no_video_decoders = 1;
			vid_ctx.no_audio_decoders = 1;
			vid_ctx.AudioDecoderNr[0] = 0;

		HDISetDecoderContext( decoder, &vid_ctx);	

	}
		/* Enable the decoder and assosiate it to the xConnection */
		if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
			XDEBUG_ERROR_2(0u,"HDIEnableDecoderXt(xConn=%d, decoder=%d) failed! ", xCon, decoder );
			HDICloseFileXt( (TAG)g_fileTag[xCon] );
			return XL_ERROR;
		}
		 if( HDISHIM_DemuxRouteXt(demux,xCon,PDT_MEMORYFRONTEND,1,CDT_DECODER,decoder) != OK ) 
		 { 
		
		   XDEBUG_ERROR_4(0u,"HDIDemuxRouteXt(demux=%d,xCon=%d,fileTag=%d,decoder=%d) failed! ", demux, xCon, g_fileTag[xCon], decoder );
		
		   HDIDisableDecoderXt( decoder );
		   return XL_ERROR;
		 }else
		 	{
			 XDEBUG_ERROR_0(0u,"HDISHIM_DemuxRouteXt returned OK");
		 	}

		PlaybackAVFlags = 0;
	   /* And finally set the pids for this playback */
		for( i = 0; i < numPids; i++) {
			/* Pid */
			pids[i].es_pid = xlPidList[i].pid;
			/* Pid Type */
			switch(xlPidList[i].pidType) {
							case XL_PID_TYPE_VIDEO :
							pids[i].type    = XLVideoToESDVideo(stream_config.coding);
							if( HDISHIM_SetConsumerPidsXt(demux,xCon, 1, &pids[i])!= OK ) 
							{
								XDEBUG_ERROR_2(0u,"XL_GW_CL_StreamOpen: HDISHIM_SetConsumerPidsXt(demux=%d, Vpid=%d)  failed! ", demux, pids[0].es_pid );
								return XL_ERROR;
							}
							  PlaybackAVFlags |= VIDEO_AVAILIBLE;
							break;
								case XL_PID_TYPE_AUDIO :
								pids[i].type = XLAudioToESDAudio(stream_config.audioType);
								if( HDISHIM_SetConsumerPidsXt(demux,xCon, 1,&pids[i])!= OK ) 
								{
									XDEBUG_ERROR_2(0u,"XL_GW_CL_StreamOpen: HDISHIM_SetConsumerPidsXt(demux=%d, Vpid=%d)  failed! ", demux, pids[0].es_pid );
									return XL_ERROR;
								}
								 PlaybackAVFlags |= AUDIO_AVAILIBLE;
								break;
							case XL_PID_TYPE_PCR :
								pids[i].type = ESD_PCR;
								break;
							case XL_PID_TYPE_DATA :
									pids[i].type = ESD_DSMCC_OBJ_CAROUSEL;
									break;
				}
			}

		drm_status = LLT_DRM_LicenseOperation(LLT_DRM_LICENSE_GET_IDENTIFIER, &Ldata);

			llt_vg_session_sem=OSSemCreate(0);
				 
				 if  (VG_SESSION_RegisterClient (LLT_VG_SESSION_NOTIFICATION,&LLT_VG_CLIENT_ID)!=VG_STATUS_OK  )
				 {
				 
				 XDEBUG_ERROR_0(0u,"VG_SESSION_RegisterClient failed! ");
				 return XL_ERROR;
				 
				 }
				 XDEBUG_MILESTONE_1(0u,"VG_SESSION_RegisterClient passed,LLT client id is:%d",LLT_VG_CLIENT_ID);
				 VG_UBYTE OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED[]={VG_SESSION_OPERATION_DESC_TAG,
				 0x05,
				 VG_SESSION_OPERATION_LIVE,
				 VG_SESSION_CONTENT_SOURCE_NETWORK,
				 VG_SESSION_DRM_PROTECTION,
				 VG_SESSION_CONTENT_TARGET_VIEWING,
				 VG_SESSION_NO_PROTECTION};
				 VG_UBYTE Media_Connection_Descriptor[]=
				 	{VG_SESSION_MEDIA_CONNECTION_DESC_TAG,
				 	0x04,
				 	0x00,
				 	0x00,
				 	0x00,
				 	xCon};
				
				VG_UBYTE License_identifier_descriptor[VGC_DRM_LICENSE_IDENTIFIER_LEN+3];	
				   
				   License_identifier_descriptor[0]=VG_SESSION_LICENSE_IDENTIFIER_DESC_TAG;
				   License_identifier_descriptor[1]= 2+Ldata.IdentifierLength;
				   License_identifier_descriptor[2]=(Ldata.IdentifierLength & 0x0000FF00)>>8;
				   License_identifier_descriptor[3]=(Ldata.IdentifierLength & 0x000000FF);
				for(j=0;j<Ldata.IdentifierLength;j++)
					{
						 License_identifier_descriptor[4+j]=Ldata.License_identifier[j];
					}
		
				 
				  XL_PID* my_xl_pid_list[2];
				 int audio_video_scarmbled_pids=0;
				 for( i = 0; i < numPids; i++) {
			   /* Pid */
			  if ((xlPidList[i].pidType==XL_PID_TYPE_VIDEO)||(xlPidList[i].pidType==XL_PID_TYPE_AUDIO))
			   if (xlPidList[i].ecmPid>0)
			   {  
				if (audio_video_scarmbled_pids==2)
				{
				  XDEBUG_ERROR_0(0u,"Can't have more than 2 video/audio pids");
				 return XL_ERROR;
				}
			   my_xl_pid_list[audio_video_scarmbled_pids]=&(xlPidList[i]);
				  audio_video_scarmbled_pids=audio_video_scarmbled_pids+1;
				}  
				  }
				   
				   
		   
				 
				 
				 
				 int network_id = 0x2C;
				 int service_id = 0x65;
				 int CAS_ID = 0x1708;
		 VG_UBYTE PMT_Descriptor[15];
		 PMT_Descriptor[0]=VG_SESSION_REQUEST_ID_DESC_TAG;
		 PMT_Descriptor[1]=0x04;
		 PMT_Descriptor[2]=0x00;
		 PMT_Descriptor[3]=0x00;
		 PMT_Descriptor[4]=0x00;
		 PMT_Descriptor[5]=0x01;
		
		 PMT_Descriptor[6]=VG_SESSION_SERVICE_INFO_DESC_TAG;
		 PMT_Descriptor[7]=0x07;
		 PMT_Descriptor[8]=(network_id&0xFF00)>>8;
		 PMT_Descriptor[9]=network_id&0x00FF;
		 PMT_Descriptor[10]=(service_id&0xFF00)>>8;
		 PMT_Descriptor[11]=service_id&0x00FF;
		 PMT_Descriptor[12]=VG_SESSION_SOURCE_TRANSPORT_DVB;
		 PMT_Descriptor[13]=0x00;
		 PMT_Descriptor[14]=0x0c;
		
		VG_UBYTE *PMT_STREAM_Descriptor;
		int PMT_STREAM_Descriptor_size;
		if (audio_video_scarmbled_pids==2)
		{
		PMT_STREAM_Descriptor=(VG_UBYTE    *)malloc(28);
		if (PMT_STREAM_Descriptor==NULL)
		{
		XDEBUG_ERROR_0(0u,"Can't Allocate 26 bytes via malloc ");
		 return XL_ERROR;
		}
		PMT_STREAM_Descriptor[0]=VG_SESSION_GROUP_DESC_TAG;
		PMT_STREAM_Descriptor[1]=0x0C;
		PMT_STREAM_Descriptor[2]=VG_SESSION_MPEG_CA_DESC_TAG;
		PMT_STREAM_Descriptor[3]=0x04;
		PMT_STREAM_Descriptor[4]=(CAS_ID&0xFF00)>>8;
		PMT_STREAM_Descriptor[5]=CAS_ID&0x00FF;
		PMT_STREAM_Descriptor[6]=(((*my_xl_pid_list[0]).ecmPid)&0xFF00)>>8;//(ecm_pid&0xFF00)>>8;
		PMT_STREAM_Descriptor[7]=((*my_xl_pid_list[0]).ecmPid)&0x00FF;//ecm_pid&0x00FF;
		
		PMT_STREAM_Descriptor[8]=VG_SESSION_STREAM_DESC_TAG;
		PMT_STREAM_Descriptor[9]=0x04;
		PMT_STREAM_Descriptor[10]=(((*my_xl_pid_list[0]).pid)&0xFF00)>>8;//(vid_pid&0xFF00)>>8;
		PMT_STREAM_Descriptor[11]=((*my_xl_pid_list[0]).pid)&0x00FF;//vid_pid&0x00FF;
		PMT_STREAM_Descriptor[12]=VG_SESSION_STREAM_ACTION_ADD;
		PMT_STREAM_Descriptor[13]=0;
		PMT_STREAM_Descriptor[14]=VG_SESSION_GROUP_DESC_TAG;
		PMT_STREAM_Descriptor[15]=0x0C;
		PMT_STREAM_Descriptor[16]=VG_SESSION_MPEG_CA_DESC_TAG;
		PMT_STREAM_Descriptor[17]=0X04;
		PMT_STREAM_Descriptor[18]=(CAS_ID&0xFF00)>>8;
		PMT_STREAM_Descriptor[19]=CAS_ID&0x00FF;
		PMT_STREAM_Descriptor[20]=(((*my_xl_pid_list[1]).ecmPid)&0xFF00)>>8;//(ecm_pid&0xFF00)>>8;
		PMT_STREAM_Descriptor[21]=((*my_xl_pid_list[1]).ecmPid)&0x00FF;//ecm_pid&0x00FF;
		PMT_STREAM_Descriptor[22]=VG_SESSION_STREAM_DESC_TAG;
		PMT_STREAM_Descriptor[23]=0x04;
		PMT_STREAM_Descriptor[24]=(((*my_xl_pid_list[1]).pid)&0xFF00)>>8;//(aud_pid&0xFF00)>>8;
		PMT_STREAM_Descriptor[25]=((*my_xl_pid_list[1]).pid)&0x00FF;//aud_pid&0x00FF;
		PMT_STREAM_Descriptor[26]=VG_SESSION_STREAM_ACTION_ADD;
		PMT_STREAM_Descriptor[27]=0x01;
		
		PMT_STREAM_Descriptor_size=28;
		}
		else if (audio_video_scarmbled_pids==1)
		{
		 PMT_STREAM_Descriptor=(VG_UBYTE   *)malloc(14);
		if (PMT_STREAM_Descriptor==NULL)
		{
		XDEBUG_ERROR_0(0u,"Can't Allocate 13 bytes via malloc ");
		 return XL_ERROR;
		}
		
		PMT_STREAM_Descriptor[0]=VG_SESSION_GROUP_DESC_TAG;
		PMT_STREAM_Descriptor[1]=0x0C;
		PMT_STREAM_Descriptor[2]=VG_SESSION_MPEG_CA_DESC_TAG;
		PMT_STREAM_Descriptor[3]=0x04;
		PMT_STREAM_Descriptor[4]=(CAS_ID&0xFF00)>>8;
		PMT_STREAM_Descriptor[5]=CAS_ID&0x00FF;
		PMT_STREAM_Descriptor[6]=(((*my_xl_pid_list[0]).ecmPid)&0xFF00)>>8;//(ecm_pid&0xFF00)>>8;
		PMT_STREAM_Descriptor[7]=((*my_xl_pid_list[0]).ecmPid)&0x00FF;//ecm_pid&0x00FF;
		
		PMT_STREAM_Descriptor[8]=VG_SESSION_STREAM_DESC_TAG;
		PMT_STREAM_Descriptor[9]=0x03;
		PMT_STREAM_Descriptor[10]=(((*my_xl_pid_list[0]).pid)&0xFF00)>>8;//(vid_pid&0xFF00)>>8;
		PMT_STREAM_Descriptor[11]=((*my_xl_pid_list[0]).pid)&0x00FF;//vid_pid&0x00FF;
		PMT_STREAM_Descriptor[12]=VG_SESSION_STREAM_ACTION_ADD;
		PMT_STREAM_Descriptor[13]=0x01;
		
		 PMT_STREAM_Descriptor_size=14;
		}
		else if (audio_video_scarmbled_pids==0)
		{
		PMT_STREAM_Descriptor=NULL;
		PMT_STREAM_Descriptor_size=0;
		}
				
				 int OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED_size=sizeof(OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED);
				 int Media_Connection_Descriptor_size=sizeof(Media_Connection_Descriptor);
				 int License_identifier_descriptor_size=4+Ldata.IdentifierLength;
		
				 int PMT_Descriptor_size=sizeof(PMT_Descriptor);
				 VG_ULONG  desc_list_length=OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED_size+
										   Media_Connection_Descriptor_size
										   +License_identifier_descriptor_size;
				   VG_UBYTE    *desc_list=(VG_UBYTE    *)malloc(desc_list_length);
			   
				   if (desc_list==NULL)
				   {
					 XDEBUG_ERROR_1(0u,"malloc %lu bytes for desc list failed",desc_list_length);
					 return XL_ERROR;
					 
				   }
		
				   memcpy(desc_list,OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED,OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED_size);
				   j=OPERATION_DESCRIPTOR_CA_LIVE_SCRAMBLED_size;
		
				   memcpy(desc_list+j,Media_Connection_Descriptor,Media_Connection_Descriptor_size);
				   j=j+Media_Connection_Descriptor_size;
				   
				   memcpy(desc_list+j,License_identifier_descriptor,License_identifier_descriptor_size);
				   j=j+License_identifier_descriptor_size;
				   
				   if  (VG_SESSION_Open (LLT_VG_CLIENT_ID,desc_list_length,desc_list,&LLT_VG_SESSION_HANDLE)!=VG_STATUS_OK) 
				   {
					  XDEBUG_ERROR_0(0u,"VG_SESSION_Open failed immediately");
					  return XL_ERROR;
				   
				   }
				   else
				   {
					 XDEBUG_MILESTONE_1(0u,"VG_SESSION_Open sync return was VG_STATUS_OK, returned session handle is %lu ",LLT_VG_SESSION_HANDLE);
				   }
				   
				   if  (0)//VG_SESSION_PMTRequest(LLT_VG_SESSION_HANDLE,PMT_Descriptor_size,PMT_Descriptor,PMT_STREAM_Descriptor_size,PMT_STREAM_Descriptor)!=VG_STATUS_OK) 
				   {
					  XDEBUG_ERROR_0(0u,"VG_SESSION_PMTRequest failed immediately");
					  return XL_ERROR;
				   
				   }
				   else
				   {
					 XDEBUG_MILESTONE_0(0u,"VG_SESSION_PMTRequest sync return was VG_STATUS_OK -waiting for async notifications to LLT_VG_SESSION_NOTIFICATION");
				   }
				   
				   
				   // printf("gidon6 ********************gidon6");
				   XDEBUG_MILESTONE_0(0u,"Blocking till callback of type VG_SESSION_NOTIFICATION_COMMON is received and parsed");				   
				   OSSemPend(llt_vg_session_sem,0,&os_err); 				   
				   XDEBUG_MILESTONE_0(0u,"UnBlocking after	callback of type VG_SESSION_NOTIFICATION_COMMON was received and parsed"); 

	if(drm_status != VGC_DRM_STATUS_OK)
	{
		XDEBUG_ERROR_1(0u,"LLT_DRM_LicenseOperation Failed. Status = %d",drm_status);
	}

	
	j=MSUTILS_HexToAscii(Ldata.License_identifier,
		Ldata.IdentifierLength,
		asciiIdentifier,
		(int)(Ldata.IdentifierLength*2+1));
	
//	 if (HDISHIM_SetXconnParam(xCon , PARAM_DRM_LICENSE_IDENTIFIER,NULL/*(char *)asciiIdentifier*/)!=OK)

              XDEBUG_MILESTONE_2(0u,"JP asciiIdentifier is %s, Ldata.IdentifierLength=%d",asciiIdentifier, Ldata.IdentifierLength);

	     if (HDISHIM_SetXconnParam(xCon , PARAM_DRM_LICENSE_IDENTIFIER, (char *)asciiIdentifier)!=OK)
		 {	
			 XDEBUG_ERROR_2(0u,"HDISHIM_SetXconnParam(xConn=%d,PARAM_DRM_LICENSE_IDENTIFIER,param_info=%s) failed! ", xCon, asciiIdentifier );
			
			return XL_ERROR;
		 
		 }
		  if(  HDISHIM_RegisterIPEventCb(xCon,IP_CALL_BACK)!=OK){
			   XDEBUG_ERROR_1(0u,"XL_StreamOpen: HDISHIM_RegisterIPEventCb(xCon=%d)  failed! ", xCon );
				return XL_ERROR;
		   }
#ifdef PACE_ONLY
		if (HDISetAVRoutingMode (AV_SOURCE_MODE,AV_SOURCE_MODE) != OK) 
		{
			 XDEBUG_ERROR_0(0u,"XL_StreamOpen: HDISetAVRoutingMode failed! " );
			 return XL_ERROR;
		}
#endif
		return XL_OK;
	}
/*===========================================================================*/
XL_STATUS XL_GW_CL_LiveStart(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_GW_CL_LiveStart);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_GW_CL_LiveStart(xCon=%d). ", xCon);


    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"FileTag:%d ",g_fileTag[xCon]);
/*Tarun: do we need below call*/
    if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
        XDEBUG_ERROR_1(0u,"HDISetIEC958AudioSourceXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
    }

    /* Start the playback 
    if( HDIStartPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"HDIStartPlayXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return XL_ERROR;
    }*/
	// not relevant for OTT only for media share
    //if (HDISHIM_PMTProcessingComplete(xCon) != OK){XDEBUG_MILESTONE_1(0u,"XL_StreamStart: HDISHIM_PMTProcessingComplete(xcon=%d) failed!\n", xCon );
        //return XL_ERROR;}
		
	if(PlaybackAVFlags & VIDEO_AVAILIBLE) {  
   	 if( HDIStartVideoXt( consumer ) != OK ) {
         XDEBUG_ERROR_1(0u,"HDIStartVideoXt(decoder=%d) failed! ", consumer );
         return XL_ERROR;
       }
    }
	if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
    if( HDIStartAudioXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"HDIStartAudioXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
    }
	if( HDIEnableSyncs(TRUE))
	{
		XDEBUG_WARNING_1(0u,"HDIEnableSyncs(decoder=%d) failed! ", consumer );
	}

	if( HDISetAudioMute(FALSE))
	{
		XDEBUG_ERROR_1(0u,"HDISetAudioMute(decoder=%d) failed! ", consumer );
	}
    }
	
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
	if( HDIEnableVideoXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"HDIEnableVideoXt(decoder=%d) failed! ", consumer );
	}

	if( HDIEnableVideoPlaneXt(consumer, TRUE))
	{
		XDEBUG_ERROR_1(0u,"HDIEnableVideoPlaneXt(decoder=%d) failed! ", consumer );
	}
    }

    return XL_OK;
}
/*===========================================================================*/

XL_STATUS XL_GW_CL_LiveStop(XCONNECTION xCon)
{
    XDEBUG_DEFINE_FUNC(XL_GW_CL_LiveStop);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XDEBUG_MILESTONE_1(0u,"XL_GW_CL_LiveStop(xCon=%d). ", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_GW_CL_LiveStop: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }
 	
    XDEBUG_MILESTONE_6(0u,"XL_GW_CL_LiveStop: COREResolveXconnectionXt - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_GW_CL_LiveStop: FileTag:%d ",g_fileTag[xCon]);

    /* Stop decoding video */
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
     if( HDIStopVideoXt( consumer, FZ_BLACK ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_GW_CL_LiveStop: HDIStopVideoXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
     }
    }

    /* Stop decoding audio */
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {
     if( HDIStopAudioXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_GW_CL_LiveStop: HDIStopAudioXt(decoder=%d) failed! ", consumer );
        return XL_ERROR;
     }
    }
     XDEBUG_MILESTONE_1(0u,"XL_GW_CL_LiveStop: HDIStopAudioXt(decoder=%d) passed ", consumer ); 	
    /* Stop playback */
    if( HDIStopPlayXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_GW_CL_LiveStop: HDIStopPlayXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return XL_ERROR;
    }
    return XL_OK;
}

/*===========================================================================*/   
XL_STATUS XL_GW_CL_LiveClose(XCONNECTION xCon)
{
    
	XDEBUG_DEFINE_FUNC(XL_GW_CL_LiveClose);
	DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
	uint32_t gwStatus;
	XDEBUG_MILESTONE_1(0u,"XL_GW_CL_LiveClose(xCon=%d). ", xCon);
	llt_vg_session_close_sem=OSSemCreate(0);
	
    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_GW_CL_LiveClose: COREResolveXconnectionXt(xCon=%d) failed! ", xCon );
        return XL_ERROR;
    }
    XDEBUG_MILESTONE_6(0u,"XL_GW_CL_LiveClose: COREResolveXconnectionXt got - XCon:%d, Dmx:%d, prod_type:%d, prod:%d, cons_type:%d, cons:%d ",xCon,demux,prod_dev_type,producer,cons_dev_type,consumer );
    XDEBUG_MILESTONE_1(0u,"XL_GW_CL_LiveClose: FileTag:%d ",g_fileTag[xCon]);
    /* Close the recorded file */
    if( HDICloseFileXt( (TAG)g_fileTag[xCon] ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_GW_CL_LiveClose: HDICloseFileXt(fileTag=%d) failed! ", g_fileTag[xCon] );
        return X_ERROR;
    }
    /* Unrout the demux we used for this recording */
    if( HDISHIM_DemuxUnrouteXt( demux,xCon ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_GW_CL_LiveClose: HDIDemuxUnrouteXt(demux=%d) failed! ", demux );
        return X_ERROR;
    }
    XDEBUG_MILESTONE_1(0u,"XL_GW_CL_LiveClose: HDIDemuxUnrouteXt(demux=%d) passed ", demux );



	
    XDEBUG_MILESTONE_1(0u,"XL_GW_CL_LiveClose: HDICloseFileXt(fileTag=%d) passed ", g_fileTag[xCon] );
		
    /* Disable the decoder we we used for playback */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XDEBUG_ERROR_1(0u,"XL_GW_CL_LiveClose: HDIDisableDecoderXt(decoder=%d) failed! ", consumer );
        return X_ERROR;
    }
    XDEBUG_MILESTONE_1(0u,"XL_GW_CL_LiveClose: HDIDisableDecoderXt(decoder=%d) passed ", consumer );
	gwStatus = LLT_DRM_LicenseOperation(LLT_DRM_LICENSE_DESTROY_OBJECT,&Ldata);
	if(gwStatus!=VGC_DRM_STATUS_OK)
	{
		XDEBUG_ERROR_1(0u,"LLT_DRM_LicenseOperation failed with error = %d ", gwStatus);
	}

	XDEBUG_MILESTONE_1(0u,"calling VG_SESSION_Close(%d)",LLT_VG_SESSION_HANDLE);
	if (VG_SESSION_Close(LLT_VG_SESSION_HANDLE)!=VG_STATUS_OK)
	{
		XDEBUG_ERROR_1(0u,"VG_SESSION_Close(%d) failed",LLT_VG_SESSION_HANDLE);
		return X_ERROR;
	} 
	else
	{
	  XDEBUG_MILESTONE_1(0u,"VG_SESSION_Close(%d) sync return was OK -Blocking until async notification of type  VG_SESSION_NOTIFICATION_CLOSE_ACK is received",LLT_VG_SESSION_HANDLE);
	  OSSemPend(llt_vg_session_close_sem,0,&os_err);
	  XDEBUG_MILESTONE_0(0u,"Unblocking -received VG_SESSION_NOTIFICATION_CLOSE_ACK");
	}
	
		
    return XL_OK;
}

/*===========================================================================*/


#endif

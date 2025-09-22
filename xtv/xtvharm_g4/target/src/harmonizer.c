/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  	This file is the main Harmonizer entry point module implementation.

 	Created by Shlomi Rosenberg Oct 2003
  ===========================================================================
  VSS file:    $Workfile: harmonizer.c $    $Revision: 2 $
  VSS last change:    $Author: Obental $    $Date: 7/10/05 8:17p $    $Modtime: 7/10/05 7:30p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "ucos.h"

#include "xtvtypes.h"
#include "xporting.h"
#include "harmonizer.h"
#include "xcom.h"
#include "xdebug_ng.h"
#include "xhdebug.h"
#include "harmutil.h"
#include "harmver.h"
#include "priorities.h"
#include "meta_def.h"
#include "xtvfsapi.h"
#include "xtvliteh.h"
#include "fsbastests.h"
#include "filetransfer.h"
//#include "new_drm_interface.h"


#define VGV_INIT_TIME_OUT 		  6000 /* value in ticks. waiting for 60sec  */


#ifdef PDL
#include "harm_pdl.h"
#endif

#ifdef LLT_VGV_DRM
#include "vg_cadrm_api.h"
#elif LLT_VERIFIER_DRM   
#include "vgdrm.h"
#endif

const char *harm_ver_version_str = "2.0.2.0";
XDEBUG_DEFINE_VAR(HARM)

XDEBUG_DEFINE_FILE(__FILE__, HARM)
#ifdef PLAYRECORD_TEST_LIB
	#include "playrecord.h"
	#ifdef PRA
		#include "pra.h"
	#endif
#endif
#ifdef RASPTEST_LIB
#include "rasp.h"
#endif
#ifdef INC_VERIFIER
#include "xhverifier.h"
#endif
#ifdef HARMONIZER_CONFIG_LLT_ON
#include "lowleveltests.h"
#undef FALSE
#undef TRUE
#undef MPEG
#ifdef EOF_NOTIFICATION_IS_SUPPORTED       
#include "shimmessageparser.h"
#endif 
#endif

#if defined(HARMONIZER_CONFIG_LLT_ON) && !defined(HARMONIZER_CONFIG_NO_COMMUNICATION)
#error Currently, LLT needs communication disabled
#endif

void    FS_PrintVer(void);
XSTATUS FSTestsMessageParser(HARM_MSG *item);
XSTATUS FileTransferMessageParser(HARM_MSG *item);
extern  XSTATUS DESTESTMessageParser(HARM_MSG *item);
XSTATUS ALARM_Init(void);
XSTATUS Vod_Task(void);

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: harmonizer.c $"
#define FILE_REVISION  		"$Revision: 2 $"
#define FILE_DATE			"$Date: 7/10/05 8:17p $"

#define	_GROUP_ID_            XDEBUG_G_HARM
#define	_FILE_NAME_           "harmonizer.c"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#ifndef HARMONIZER_CONFIG_NO_COMMUNICATION
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;
#endif

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
#ifndef HARMONIZER_CONFIG_NO_COMMUNICATION
static void 	PrintModules			( void );

static XSTATUS 	MessageParserTask		( void );

static XSTATUS 	HarmonizerGenericRequest( HARM_MSG harmMsg );

static void     ConvertBufferToHarmMsg  ( XUCHAR *comMsg, HARM_MSG *harmMsg );
#endif
static XSTATUS  Print10Init        ( int initFlags );
/* folowing is moved to harmonizer.h */
/* static XSTATUS  XtvfsInit               ( int initFlags ); */

static XSTATUS  XtvliteInit             ( int initFlags );

static XSTATUS  MdiInit                 ( int initFlags );

static XSTATUS  CaInit                  ( int initFlags );



/*****************************************************************************\
  \Global Variables
\*****************************************************************************/
static XULONG		MessageParserHandle;
static XULONG		OneSec;
static void			*FireUpSem;
#ifdef USE_XDEBUG_LOG
static XULONG is_debug_inited = 0; /* to make init only once */
#endif



#if defined(LLT_VGV_DRM)  || defined(LLT_VERIFIER_DRM) 
	uint32_t  stage=VG_INIT_STAGE;
	OS_EVENT *LLT_VGDRM_sem=NULL;    /* VG DRM Initialization SYNC Semaphore */
#endif


#ifdef LLT_VGV_DRM

	VG_STATUS LLT_Init_VG_STAGE_COMPLETION_CallBack (VG_ULONG  vg_stage, VG_ULONG stage_status);

	VG_STATUS LLT_Init_VG_STAGE_COMPLETION_CallBack (VG_ULONG  vg_stage, VG_ULONG stage_status) 	{
         if (vg_stage==stage)
		OSSemPost(LLT_VGDRM_sem);
	         return VG_STATUS_OK; 
	}
	
#elif LLT_VERIFIER_DRM   

	VGDRM_STATUS LLT_Init_VG_CallBack(uint32_t handle, VGDRM_STATE newRunLevel, uint32_t status);

	VGDRM_STATUS LLT_Init_VG_CallBack(uint32_t handle, VGDRM_STATE newRunLevel, uint32_t status) {
	    if (newRunLevel==stage) 	
		OSSemPost(LLT_VGDRM_sem);
         	 return VG_STATUS_OK; 
	    }
#endif



/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS HARMONIZER_Init(int initFlags)
{
	XSTATUS 	status;
	int			prtStatus;
        /* So the drivers wount call init twice */
	static int init=0;		
	unsigned char		 os_err;		


	XDEBUG_DEFINE_FUNC(HARMONIZER_Init)	
	if (init==0)
		init=1;
	else
		return X_OK;
	
	/* First we initialize the harmonizer debug module */
        XH_DebugInit();
	
#ifdef USE_XDEBUG_LOG
    if(!is_debug_inited) 	{
	XDEBUG_Init();
	XDEBUG_Start(); 
         is_debug_inited = 1;
    }
#endif

	XDEBUG_REGISTER(HARM, XTRUE, EXTRA_DEBUG,harm_ver_version_str, XDEBUG_UNIT_TEST_NONE);
         XDEBUG_HIGH_REPORT_1(0u,"HARMONIZER_Init(initFlags=0x%08X).", initFlags);
    
#ifndef HARMONIZER_CONFIG_NO_COMMUNICATION
    /* Now we initialize the communication module */
	if(X_OK != XCOM_Init(sizeof(HARM_MSG))) 	{
                  XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: XCOM_Init failed!!!");
		return X_ERROR;
	}
#endif /* HARMONIZER_CONFIG_NO_COMMUNICATION */

	/* Now we initialize X_NDS_OS_Print10 */
	if(X_OK != Print10Init( initFlags )) 	{
                  XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: Print10Init failed!!!");
		return X_ERROR;
	}
	OneSec = X_NDS_OS_Time_Tick_Per_Sec();

#ifndef MOR_PLATFORM 
        /* In MOR platform the XTVInit should not called here. */
	/* Initialize the file system */
        status = XtvfsInit( initFlags );
	if(status != X_OK)
	{
              XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: XtvfsInit failed!!!");
              XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: Assuming problem could be solved from GUI");
	}
 #ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
		status = XMW_CONMGR_Init();
		if(status != X_OK)
		{
              XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: XMW_CONMGR_Init failed!!!");
              XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: Assuming problem could be solved from GUI");
		}
 #endif

#endif

#ifdef USE_XDEBUG_LOG
	XDEBUG_Start();
#endif

//To delete this line FLM_Run(XTVHARMONIZER_PRIORITY_7/*131*/FLM_TASK_PRIORITY,/*FLM_STACK_SIZE*/(2048 * 3));	
#ifdef PDL
	//FLM_Run(131/*131=FLM_TASK_PRIORITY*/,/*0FLM_STACK_SIZE*/(2048 * 3));	

	if(X_OK != ALARM_Init()) 	
                   XDEBUG_HIGH_REPORT_0(0u, "ALARM_Init failed!!!");         
	else 	
		XDEBUG_HIGH_REPORT_0(0u, "ALARM_Init succeeded!!!");
	
	//MS_Init();
	if(X_OK != InitPdlTestTask())
	          XDEBUG_HIGH_REPORT_0(0u, "InitPdlTestTask failed!!!");
	else
		XDEBUG_HIGH_REPORT_0(0u, "InitPdlTestTask succeeded!!!");
	
	
	//INDEX_CONVERTER_Init();
	if(X_OK != Vod_Task())	
	          XDEBUG_HIGH_REPORT_0(0u, "Vod_Task failed!!!");
	else
		XDEBUG_HIGH_REPORT_0(0u, "Vod_Task succeeded!!!");
	
#endif

    /* Initialize the Metadata */
	if(X_OK != MdiInit( initFlags )) 	{
                  XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: MdiInit failed!!!");
		return X_ERROR;
	}

    /* Initialize the CA (Verifier) */
#ifndef LLT_VGV_DRM
	if(X_OK  !=  CaInit( initFlags ) 	{
        		XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: CaInit failed!!!");
		return X_ERROR;
	}
#endif


	
#if defined(LLT_VGV_DRM)  || defined(LLT_VERIFIER_DRM) 

	XDEBUG_HIGH_REPORT_0(0u,"Initializion to Sets up memory area needed for DSAM");
	Initialise(); // revisit for any dependecies
	XDEBUG_HIGH_REPORT_0(0u,"NUIPStatusInit to initialize the network module resources");
	NUIPStatusInit(); // check n/w monitoing

        LLT_VGDRM_sem=OSSemCreate(0);
	if(NULL == LLT_VGDRM_sem) {
		XDEBUG_ERROR_0(0u," HARMONIZER_Init : OSSemCreate for LLT_VGDRM_sem failed");	
		return X_ERROR;
	}	

         while (stage <= VG_RUN_STAGE ) {
	 
		 #ifdef LLT_VGV_DRM
			 if (VG_Init(stage, &LLT_Init_VG_STAGE_COMPLETION_CallBack)!=VG_STATUS_OK) 	  {
				 XDEBUG_ERROR_1(0u, "HARMONIZER_Init : VG_Init(Stage 0x%x) failed", stage);
			          return X_ERROR;
			 }
		 #elif LLT_VERIFIER_DRM
		 	if (VGDRM_RunLevelRequest(stage, 0, &LLT_Init_VG_CallBack)!=VG_STATUS_OK) {
				XDEBUG_ERROR_1(0u, "HARMONIZER_Init : VGDRM_RunLevelRequest(stage 0x%x) failed",stage);
		                  return X_ERROR;
			 }
		 #endif
	    
		XDEBUG_MILESTONE_1(0u,"HARMONIZER_Init : Blocking on Semaphore for stage 0x%0x ", stage);
		OSSemPend(LLT_VGDRM_sem,VGV_INIT_TIME_OUT,&os_err); 
		XDEBUG_MILESTONE_1(0u,"HARMONIZER_Init : UnBlocking on Semaphore for stage 0x%0x ", stage);
	 
		if (os_err == OS_TIMEOUT) {
			XDEBUG_MILESTONE_1(0u,"HARMONIZER_Init : Semaphore Timed Out  for stage 0x%0x ", stage);
			return X_ERROR;
		}

		if (stage == VG_INIT_STAGE) 
			stage += 2;  //VG_ACTIVE_STAGE = 0x3; 
	   else
			stage +=1;   //VG_RUN_STAGE = 0x4;
	 
	 }

	//TBD delete the semaphore later. LLT_VGDRM_sem. Couldnt find the API to delete the Semaphore

	/* call the call back to make the network UP*/
	XDEBUG_HIGH_REPORT_0(0u, "Send the Notification to DSAM about Network status");
	NUUpdateIFIpStatus(1,0);
#endif


    /* Initialize Xtvlite */

	if(X_OK != XtvliteInit(initFlags))  {
		XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: XH_Init failed!!!");
		return X_ERROR;
	}

	/* and the Harmonizer entry point task (MessageParserTask) */
	XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: Creating \"MessageParser\" Process.");
	X_NDS_OS_CreateSemaphore (&FireUpSem, 0);
	
#ifdef PRA
	if(X_OK != PRA_Init()){
		XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: PRA_Init failed!!!");
		return X_ERROR;
	}
#endif

#ifndef HARMONIZER_CONFIG_NO_COMMUNICATION
	prtStatus = X_NDS_OS_CreateProcess(	"MessageParser",
                                        (X_NDS_OS_MAIN_FUNCTION*)MessageParserTask,
										XTVHARMONIZER_PRIORITY_2,
										HARM_TASK_STACK_SIZE,
										HARM_TASK_QUEUE_SIZE,
										sizeof(unsigned long),
										&MessageParserHandle);

	if(prtStatus != X_NDS_OS_STATUS_OK) 	{
                  XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: X_NDS_OS_CreateProcess failed!!!");
                  X_NDS_OS_ReleaseSemaphore(FireUpSem);
		return X_ERROR;
	}
#endif /* HARMONIZER_CONFIG_NO_COMMUNICATION */

#ifdef HARMONIZER_CONFIG_LLT_ON
	/* Cheat, and use the Message Parser task parameters */
	prtStatus = X_NDS_OS_CreateProcess("LLT", (X_NDS_OS_MAIN_FUNCTION*)LLT_Task, XTVHARMONIZER_PRIORITY_2, HARM_TASK_STACK_SIZE, HARM_TASK_QUEUE_SIZE, sizeof(unsigned long), &MessageParserHandle);

	if(prtStatus != X_NDS_OS_STATUS_OK)
	{
	    XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: X_NDS_OS_CreateProcess LLT_Task failed!!!");
	    X_NDS_OS_ReleaseSemaphore(FireUpSem);
	    return X_ERROR;
	}	

#ifdef EOF_NOTIFICATION_IS_SUPPORTED
  	   
	prtStatus = X_NDS_OS_CreateProcess("ShimMessageParser", (X_NDS_OS_MAIN_FUNCTION*)ShimMessageParser_Task, X_NDS_OS_PRIORITY_80 , HARM_TASK_STACK_SIZE, HARM_TASK_QUEUE_SIZE, sizeof(EOF_BOF_MESSAGE), &ShimMessageParserHandle);

	if(prtStatus != X_NDS_OS_STATUS_OK)																	
	{
	    XDEBUG_HIGH_REPORT_0(0u, "HARMONIZER_Init: X_NDS_OS_CreateProcess ShimMessageParser_Task failed!!!");
	    X_NDS_OS_ReleaseSemaphore(FireUpSem);
	    return X_ERROR;
	}

#endif 
#endif

	X_NDS_OS_ReleaseSemaphore(FireUpSem);

	return X_OK;
	
}

#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
/*---------------------------------------------------------------------------*/
XSTATUS X48_CONMGR_NotifyEvent(XCONMGR_MESSAGE *msg)
{
	XDEBUG_DEFINE_FUNC(X48_CONMGR_NotifyEvent)
	XDEBUG_HIGH_REPORT_1(0u, "FUNC = %s","X48_CONMGR_NotifyEvent");	
	XDEBUG_HIGH_REPORT_1(0u, "event = %d",msg->event);	
	XDEBUG_HIGH_REPORT_1(0u, "extra_len = %d",msg->extra_len);	
	XDEBUG_HIGH_REPORT_1(0u, "dev_desc = %d",msg->dev_desc);
	XDEBUG_HIGH_REPORT_1(0u, "dev_name = %s",msg->device_name);	
	XDEBUG_HIGH_REPORT_1(0u, "dev_name = %lu",msg->num_sect_lo);
	//Dump_Flash("A:\\B4Bind");
	XTVFS_Bind("msddev:1","msddev:1","B:",-1); 
	//Dump_Flash("A:\\AfBind");
	//Dump_Flash("A:\\B4Format");
	//XTVFS_Format("B:");
	//Dump_Flash("A:\\AfFormat");
	//Dump_Flash("A:\\B4Mount");
	XTVFS_Mount("B:");
	//Dump_Flash("A:\\AfMount");
	return X_OK ; 

}
#endif
/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/

#ifndef HARMONIZER_CONFIG_NO_COMMUNICATION
/*---------------------------------------------------------------------------*/
static XSTATUS MessageParserTask(void)
/*!<
  \Description: main message parser of the Harmonizer
  \Parameters:
		None.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XSTATUS		status = X_OK;
	HARM_MSG	harmMsg;
    XUCHAR      comMsg[sizeof(HARM_MSG)];

	XDEBUG_DEFINE_FUNC(MessageParserTask)
	/* Waiting for FireUp semaphore */
	X_NDS_OS_RequestSemaphore(FireUpSem);
	X_NDS_OS_ReleaseSemaphore(FireUpSem);

    XDEBUG_HIGH_REPORT_0(0u, "Harmonizer starting...");
    X_NDS_OS_Time_Delay (OneSec/2);

    PrintModules();

    XDEBUG_HIGH_REPORT_0(0u,   "Harmonizer Ready !");
    XDEBUG_HIGH_REPORT_0(0u, "");
    XDEBUG_HIGH_REPORT_0(0u, "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX");
    XDEBUG_HIGH_REPORT_0(0u, "=========================================================");
    XDEBUG_HIGH_REPORT_0(0u, "            XXX XXX   XXXXXXX   XXX XXX");
    XDEBUG_HIGH_REPORT_0(0u, "             XXXXX    XXXXXXX   XXX XXX");
    XDEBUG_HIGH_REPORT_0(0u, "              XXX       XXX     XXX XXX");
    XDEBUG_HIGH_REPORT_0(0u, "              XXX       XXX     XXX XXX");
    XDEBUG_HIGH_REPORT_0(0u, "             XXXXX      XXX     XXXXXXX");
    XDEBUG_HIGH_REPORT_0(0u, "            XXX XXX     XXX      XXXXX ");
    XDEBUG_HIGH_REPORT_0(0u, "XX  XX ");
    XDEBUG_HIGH_REPORT_0(0u, "XX  XX   XXXX XX XXX XXXX  XXXX  XXXX  XXXXX  XX XXXXX XXXXX XX XXX");
    XDEBUG_HIGH_REPORT_0(0u, "XXXXXX  XX XX XXXX   XX  XX  XX XX  XX XX  XX XX   XX  XX    XXXX");
    XDEBUG_HIGH_REPORT_0(0u, "XX  XX XX  XX XX     XX  XX  XX XX  XX XX  XX XX  XX   XXX   XX");
    XDEBUG_HIGH_REPORT_0(0u, "XX  XX XX  XX XX     XX  XX  XX XX  XX XX  XX XX XX    XX    XX");
    XDEBUG_HIGH_REPORT_0(0u, "XX  XX XXXXXX XX     XX  XX  XX  XXXX  XX  XX XX XXXXX XXXXX XX");
    XDEBUG_HIGH_REPORT_0(0u, "=========================================================");
    XDEBUG_HIGH_REPORT_1(0u, " %s", HarmWhatString);
    XDEBUG_HIGH_REPORT_0(0u, "=========================================================");
    XDEBUG_HIGH_REPORT_0(0u, "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX");
    XDEBUG_HIGH_REPORT_0(0u, "");

	/* Main harmonizer task loop waits for a meesage and processes it */
	while( XCOM_Receive( comMsg ) == X_OK )
	{
	        /* Now we break the communication message to a HARM_MSG structure */
		ConvertBufferToHarmMsg(comMsg, &harmMsg);

		/* Check what application the message is for (see Harmonizer.h for values) */
		switch (harmMsg.app_id) {
				
			case HARM_MSG_PRA_TESTS: 
				#if defined(PLAYRECORD_TEST_LIB) && defined(PRA)
				PRA_Parser(&harmMsg);
				#else
				XDEBUG_HIGH_REPORT_0(0u, "MessageParserTask: PRA Tests not supported in this library!!!");
				#endif
				break;		

/* 1 */		case HARM_MSG_FS_TESTS :
				#ifdef FSTEST_LIB
				status = FSTestsMessageParser(&harmMsg);  /* TODO: change to pointer !!! */
				#else
                XDEBUG_HIGH_REPORT_0(0u, "MessageParserTask: FS Tests not supported in this library!!!");
				#endif
				break;

/* 2 */		case HARM_MSG_RASP_TESTS:
				#ifdef RASPTEST_LIB
				status = RaspParser(&harmMsg);
				#else
                                XDEBUG_HIGH_REPORT_0(0u, "MessageParserTask: RASP Tests not supported in this library!!!");
				#endif
				break;

/* 4 */		case HARM_MSG_FILETRANSFER:
				#ifdef FILETRANSFER_LIB
				status = FileTransferMessageParser(&harmMsg); /* TODO: change to pointer !!! */
				#else
                                XDEBUG_HIGH_REPORT_0(0u, "MessageParserTask: File Transfer not supported in this library!!!");
				#endif
				break;

/* 5 */		case HARM_MSG_PLAYREC_TESTS:
				#ifdef PLAYRECORD_TEST_LIB
				status = PlayRecordMessageParser(&harmMsg); /* TODO: change to pointer !!! */
				#else
                                XDEBUG_HIGH_REPORT_0(0u, "MessageParserTask: PlayRecord Tests not supported in this library!!!");
				#endif
				break;

/* 150 */	case HARM_MSG_DES_TESTS:
				#ifdef PLAYRECORD_TEST_LIB
				#ifdef DES_TEST_LIB
				status = DESTESTMessageParser(&harmMsg); /* TODO: change to pointer !!! */
				#else
                XDEBUG_HIGH_REPORT_0(0u, "MessageParserTask: DES Tests not supported in this library!!!");
				#endif
				#endif
				break;

/* 10 */	case HARM_MSG_XANALYZER_TESTS:
				#ifdef XANALYZER_LIB
				status = XAnalyzerParser(harmMsg); /* TODO: change to pointer !!! */
				#else
                                XDEBUG_HIGH_REPORT_0(0u, "MessageParserTask: XAnalyzer Tests not supported in this library!!!");
				#endif
				break;

/* 50 */	case HARM_MSG_FSLOW_TESTS:
				#ifdef LOW_FS_TEST_LIB
				XtvHD_LowTestIRD(harmMsg.data);
				#else
                                XDEBUG_HIGH_REPORT_0(0u, "MessageParserTask: FS Low Tests not supported in this library!!!");
				#endif
				break;

/* 100 */	case HARM_MSG_DB_TESTS:
				#ifdef DB_TEST
				DBTestAppParser(harmMsg); /* TODO: change to pointer !!! */
				#else
                                XDEBUG_HIGH_REPORT_0(0u, "MessageParserTask: DB Tests not supported in this library!!!");
				#endif
				break;

			case 103:
				exit(1);
				break;


/* 200 */	case HARM_MSG_DEBUG_SETTING:
				/*ilya xads-hack: toggle FH, add1(component) should be 0 and add2 <level> either 0 or 1 currently */
				if ((long)harmMsg.add1==-1)
					XH_DebugSpecialAction(harmMsg.add1, harmMsg.add2);
				else
				XH_DebugSetLevel(harmMsg.add1, harmMsg.add2);
				break;


/* 1000 */	case HARM_MSG_GENERIC:
				HarmonizerGenericRequest(harmMsg); /* TODO: change to pointer !!! */
				break;

			default:
                                XDEBUG_HIGH_REPORT_1(0u, "MessageParserTask: Default app_id - %d", harmMsg.app_id);
				break;
		}

		if(status != X_OK)
		{
                        XDEBUG_HIGH_REPORT_1(0u, "MessageParserTask: Operation failed!!! app_id=%d", harmMsg.app_id);
		}

	}

    XDEBUG_HIGH_REPORT_0(0u, "MessageParserTask: !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");
    XDEBUG_HIGH_REPORT_0(0u, "MessageParserTask: !! HARMONIZER TARGET IS DEAD due to communication error !!");
    XDEBUG_HIGH_REPORT_0(0u, "MessageParserTask: !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");

	return X_ERROR;
}
#endif
/*---------------------------------------------------------------------------*/
XSTATUS XtvfsInit ( int initFlags )
/*!<
  \Description: Initialize the FS modules.
  \Parameters:
        initFlags - init flags
  \Returns:
		None.
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XtvfsInit)
    XTVFSSTATUS fsStat = XTVFS_SUCCEED;

     /* Check if we want to initialize XTVFS */
    if(initFlags & HARM_INIT_FLAG_NO_XTVFS_INIT)
    {
        XDEBUG_HIGH_REPORT_0(0u, "XtvfsInit: According to initFlags, not initializing XTVFS.");
        return X_OK;
    }
#ifdef USE_XDEBUG_LOG
    if(!is_debug_inited){
	XDEBUG_Init();
/*	XDEBUG_Start(); */
        is_debug_inited = 1;
    }
#endif
    /* Init XTVFS */
    XDEBUG_HIGH_REPORT_0(0u, "XtvfsInit: Calling XTVFS_Init()...");
    fsStat = XTVFS_Init();
    if(fsStat != XTVFS_SUCCEED)
    {
        if(fsStat == XTVFS_E_PARTITION)
        {
            XDEBUG_HIGH_REPORT_0(0u, "XtvfsInit: XTVFS_Init() failed! status=XTVFS_E_PARTITION");
        }   
        else
        {
            XDEBUG_HIGH_REPORT_1(0u, "XtvfsInit: XTVFS_Init() failed! fsStat=%d.", fsStat);
        }
	
		return X_ERROR;
    }

    return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS MdiInit( int initFlags )
/*!<
  \Description: Initializes the metadata.
  \Parameters:
        initFlags - init flags
  \Returns:
		None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MdiInit)
    META_STATUS metaStat = (META_STATUS)X_OK;

    
	
	/* Check if we want to initialize MDI */
    if(initFlags & HARM_INIT_FLAG_NO_MDI_INIT)
    {
        XDEBUG_HIGH_REPORT_0(0u, "MetadataInit: According to initFlags, not initializing MDI.");
        return X_OK;
    }

#ifdef INC_METADATA  
    /* Initialize MDI */
    XDEBUG_HIGH_REPORT_0(0u, "MetadataInit: INC_METADATA defined.");
    if(initFlags & HARM_INIT_FLAG_NO_MDI_DEBUG)
	{
                XDEBUG_HIGH_REPORT_0(0u, "MetadataInit: Calling MetaInit(META_MESSAGE_NONE)...");
		metaStat = MetaInit(META_MESSAGE_NONE);
	}
	else
	{
                XDEBUG_HIGH_REPORT_0(0u, "MetadataInit: Calling MetaInit(META_MESSAGE_DEBUG)...");
		metaStat = MetaInit(META_MESSAGE_DEBUG);
	}
#else
    XDEBUG_HIGH_REPORT_0(0u, "MetadataInit: INC_METADATA not defined.");
#endif /* INC_METADATA */

    return (XSTATUS)metaStat;
}

/*---------------------------------------------------------------------------*/
static XSTATUS CaInit ( int initFlags )
/*!<
  \Description: Initialize the CA modules.
  \Parameters:
        initFlags - init flags
  \Returns:
		None.
\*---------------------------------------------------------------------------*/
{
    XH_STATUS   xhStat = (XH_STATUS)X_OK;

	XDEBUG_DEFINE_FUNC(CaInit)
    /* Check if we want to initialize the CA system */
    if(initFlags & HARM_INIT_FLAG_NO_CA_INIT)
    {
        XDEBUG_HIGH_REPORT_0(0u, "XtvfsInit: According to initFlags, not initializing CA system.");
        return X_OK;
    }

#ifdef INC_VERIFIER
    XDEBUG_HIGH_REPORT_0(0u, "CaInit: Calling XH_CaServiceInit()...");
    xhStat = XH_CaServiceInit();
#else
    XDEBUG_HIGH_REPORT_0(0u, "CaInit: INC_VERIFIER not defined.");
#endif /* INC_VERIFIER */

    return (XSTATUS)xhStat;
}

/*---------------------------------------------------------------------------*/
static XSTATUS XtvliteInit ( int initFlags )
/*!<
  \Description: Initialize the Xtvlite/h modules.
  \Parameters:
		None.
  \Returns:
		None.
\*---------------------------------------------------------------------------*/
{
	XH_STATUS xhStat = (XH_STATUS)X_OK;
	
	XDEBUG_DEFINE_FUNC(XtvliteInit)
#ifdef WIN32 
    DUMMY_USE(((void*)initFlags));
#endif

#ifndef HARM_FS
    XDEBUG_HIGH_REPORT_0(0u, "XtvliteInit: Calling XH_Init()...");
    xhStat = XH_Init();
#else
	XDEBUG_HIGH_REPORT_0(0u, "XtvliteInit: FS Test Library, do not call XL_Init()...");
#endif

    return (XSTATUS)xhStat;
}

/*---------------------------------------------------------------------------*/
static XSTATUS Print10Init(int initFlags)
/*!<
  \Description: Initializes NDS_OS_Print10
  \Parameters:
		mode - Mode to initialize with.
  \Returns:
		None.
\*---------------------------------------------------------------------------*/
{
 
	XDEBUG_DEFINE_FUNC(Print10Init)
#ifdef WIN32 
    DUMMY_USE(((void*)initFlags));
#endif

#ifdef SET_NDS_OS_PRINT10
    XDEBUG_HIGH_REPORT_0(0u, "Print10Init: SET_NDS_OS_PRINT10 defined.");
    if(initFlags & NDS_OS_PRINT10_NONE)
	{
		setNDS_OS_Print10DebugLevel(PRINT_NONE);
                XDEBUG_HIGH_REPORT_0(0u, "Print10Init: Initialized NDS_OS_Print10 to PRINT_NONE.");
	}
    else if(initFlags & NDS_OS_PRINT10_FIRST)
	{
		setNDS_OS_Print10DebugLevel(PRINT_FIRST_PARAM);
                XDEBUG_HIGH_REPORT_0(0u, "Print10Init: Initialized NDS_OS_Print10 to PRINT_FIRST_PARAM.");
	}
	else
	{
		setNDS_OS_Print10DebugLevel(PRINT_ALL_PARAMS);
                XDEBUG_HIGH_REPORT_0(0u, "Print10Init: Initialized NDS_OS_Print10 to PRINT_ALL_PARAMS.");
	}
#else
    XDEBUG_HIGH_REPORT_0(0u, "Print10Init: SET_NDS_OS_PRINT10 not defined.");
#endif /* SET_NDS_OS_PRINT10 */

    return X_OK;
}

#ifndef HARMONIZER_CONFIG_NO_COMMUNICATION
/*---------------------------------------------------------------------------*/
static void PrintModules(void)
/*!<
  \Description: Prints all active module version strings
  \Parameters:
		None.
  \Returns:
		None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PrintModules)
    XDEBUG_HIGH_REPORT_0(0u, "\n");
    XDEBUG_HIGH_REPORT_0(0u, "PrintModules().");
    XDEBUG_HIGH_REPORT_0(0u, "###################   Harmonizer Modules Start   ########################");
    XDEBUG_HIGH_REPORT_1(0u, "%s", HarmWhatString);
    XDEBUG_HIGH_REPORT_0(0u, "-------------------------------------------------------------------------");
    XDEBUG_HIGH_REPORT_1(0u, "%s", HelloString);
#ifdef FILETRANSFER_LIB
    FTPrintVer();
#endif /* FILETRANSFER_LIB */
#ifdef FSTEST_LIB
	FS_PrintVer();
#endif
#ifdef RASPTEST_LIB
	RaspPrintVer();
#endif /* RASPTEST_LIB */
#ifdef PLAYRECORD_TEST_LIB
	PlayRecordPrintVer();
#endif /* PLAYRECORD_TEST_LIB */
    XDEBUG_HIGH_REPORT_0(0u, "###################   Harmonizer Modules End   ##########################\n");
}

/*---------------------------------------------------------------------------*/
static XSTATUS HarmonizerGenericRequest(HARM_MSG harmMsg)
/*!<
  \Description:
  \Parameters:
		None.
  \Returns:
		None.
\*---------------------------------------------------------------------------*/
{
#ifdef WIN32 
    DUMMY_USE(((void*)(harmMsg.add1)));
#endif

	return X_OK;
}

/*---------------------------------------------------------------------------*/
static void ConvertBufferToHarmMsg(XUCHAR *comMsg, HARM_MSG *harmMsg)
/*!<
  \Description: convert a buffer received into a HARM_MSG
  \Parameters:
		comMsg - the input buffer.
		harmMsg- the output.
  \Returns:
		None.
\*---------------------------------------------------------------------------*/
{
		harmMsg->app_id 	= cutol(&comMsg[ 0], 4);
		harmMsg->length 	= cutol(&comMsg[ 4], 4);
		harmMsg->add1 		= cutol(&comMsg[ 8], 4);
		harmMsg->add2 		= cutol(&comMsg[12], 4);
		harmMsg->counter	= cutol(&comMsg[16], 4);
		memcpy((void*)&harmMsg->data[0], (void*)&comMsg[20], harmMsg->length);
}
#endif
#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
void Dump_Flash(char* fileName)
{
	xtvfsFile handle ; 
	int idx ; 
	int bytesWritten ; 
	static char s_buffer[512];
	XTVFS_Open(fileName, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR,NULL, &handle) ;
	for (idx =0; idx <10240;idx++)
	{
		MSD_HIGH_Read(1,idx,s_buffer,1);
		XTVFS_WriteEx(handle,s_buffer, 512, &bytesWritten);
	}
	XTVFS_Close(handle); 
}
#endif


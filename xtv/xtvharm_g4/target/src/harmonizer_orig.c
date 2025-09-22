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
#include "xtvtypes.h"
#include "xporting.h"
#include "harmonizer.h"
#include "xcom.h"
#include "xhdebug.h"
#include "harmutil.h"
#include "harmver.h"
#include "priorities.h"
#include "meta_def.h"
#include "xtvfsapi.h"
#include "xtvliteh.h"
#include "fsbastests.h"
#include "filetransfer.h"

#ifdef PLAYRECORD_TEST_LIB
#include "playrecord.h"
#endif
#ifdef RASPTEST_LIB
#include "rasp.h"
#endif
#ifdef INC_VERIFIER
#include "xhverifier.h"
#endif

void    FS_PrintVer(void);
XSTATUS FSTestsMessageParser(HARM_MSG *item);
XSTATUS FileTransferMessageParser(HARM_MSG *item);
extern  XSTATUS DESTESTMessageParser(HARM_MSG *item);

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
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;


/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
static void 	PrintModules			( void );

static XSTATUS 	MessageParserTask		( void );

static XSTATUS 	HarmonizerGenericRequest( HARM_MSG harmMsg );

static XSTATUS  Print10Init        ( int initFlags );

static XSTATUS  XtvfsInit               ( int initFlags );

static XSTATUS  XtvliteInit             ( int initFlags );

static XSTATUS  MdiInit                 ( int initFlags );

static XSTATUS  CaInit                  ( int initFlags );

static void     ConvertBufferToHarmMsg  ( XUCHAR *comMsg, HARM_MSG *harmMsg );

/*****************************************************************************\
  \Global Variables
\*****************************************************************************/
static XULONG		MessageParserHandle;
static XULONG		OneSec;
static void			*FireUpSem;


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS HARMONIZER_Init(int initFlags)
{
	XSTATUS 	status;
	int			prtStatus;

	/* First we initialize the harmonizer debug module */
#ifndef USE_XDEBUG_LOG	
        XH_DebugInit();
#else
        XDEBUG_Init();
	XDEBUG_Start();
#endif
    
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMONIZER_Init(initFlags=0x%08X).", initFlags);

	/* Now we initialize the communication module */
	status = XCOM_Init(sizeof(HARM_MSG));
	if(status != X_OK)
	{
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "HARMONIZER_Init: XCOM_Init failed!!!");
		return X_ERROR;
	}

	/* Now we initialize X_NDS_OS_Print10 */
        status = Print10Init( initFlags );
	if(status != X_OK)
	{
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "HARMONIZER_Init: Print10Init failed!!!");
		return X_ERROR;
	}
	OneSec = X_NDS_OS_Time_Tick_Per_Sec();

	/* Initialize the file system */
        status = XtvfsInit( initFlags );
	if(status != X_OK)
	{
              XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "HARMONIZER_Init: XtvfsInit failed!!!");
              XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "HARMONIZER_Init: Assuming problem could be solved from GUI");
	}

    /* Initialize the Metadata */
    status = MdiInit( initFlags );
	if(status != X_OK)
	{
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "HARMONIZER_Init: MdiInit failed!!!");
		return X_ERROR;
	}

    /* Initialize the CA (Verifier) */
    status = CaInit( initFlags );
	if(status != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "HARMONIZER_Init: CaInit failed!!!");
		return X_ERROR;
	}
 
    /* Initialize Xtvlite */
    status = XtvliteInit(initFlags);
	if(status != X_OK)
	{
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "HARMONIZER_Init: XH_Init failed!!!");
		return X_ERROR;
	}

	/* and the Harmonizer entry point task (MessageParserTask) */
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMONIZER_Init: Creating \"MessageParser\" Process.");
	X_NDS_OS_CreateSemaphore (&FireUpSem, 0);

	prtStatus = X_NDS_OS_CreateProcess(	"MessageParser",
                                        (X_NDS_OS_MAIN_FUNCTION*)MessageParserTask,
										XTVHARMONIZER_PRIORITY_2,
										HARM_TASK_STACK_SIZE,
										HARM_TASK_QUEUE_SIZE,
										sizeof(unsigned long),
										&MessageParserHandle);

	if(prtStatus != X_NDS_OS_STATUS_OK)
	{
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "HARMONIZER_Init: X_NDS_OS_CreateProcess failed!!!");
		return X_ERROR;
	}

	X_NDS_OS_ReleaseSemaphore(FireUpSem);

	return X_OK;
}

/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/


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

	/* Waiting for FireUp semaphore */
	X_NDS_OS_RequestSemaphore(FireUpSem);
	X_NDS_OS_ReleaseSemaphore(FireUpSem);

    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Harmonizer starting...");
    X_NDS_OS_Time_Delay (OneSec/2);

    PrintModules();

    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,   "Harmonizer Ready !");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "=========================================================");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "            XXX XXX   XXXXXXX   XXX XXX");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "             XXXXX    XXXXXXX   XXX XXX");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "              XXX       XXX     XXX XXX");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "              XXX       XXX     XXX XXX");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "             XXXXX      XXX     XXXXXXX");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "            XXX XXX     XXX      XXXXX ");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XX  XX ");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XX  XX   XXXX XX XXX XXXX  XXXX  XXXX  XXXXX  XX XXXXX XXXXX XX XXX");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XXXXXX  XX XX XXXX   XX  XX  XX XX  XX XX  XX XX   XX  XX    XXXX");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XX  XX XX  XX XX     XX  XX  XX XX  XX XX  XX XX  XX   XXX   XX");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XX  XX XX  XX XX     XX  XX  XX XX  XX XX  XX XX XX    XX    XX");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XX  XX XXXXXX XX     XX  XX  XX  XXXX  XX  XX XX XXXXX XXXXX XX");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "=========================================================");
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, " %s", HarmWhatString);
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "=========================================================");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "");

	/* Main harmonizer task loop waits for a meesage and processes it */
	while( XCOM_Receive( comMsg ) == X_OK )
	{
	        /* Now we break the communication message to a HARM_MSG structure */
		ConvertBufferToHarmMsg(comMsg, &harmMsg);

		/* Check what application the message is for (see Harmonizer.h for values) */
		switch (harmMsg.app_id) {

/* 1 */		case HARM_MSG_FS_TESTS :
				#ifdef FSTEST_LIB
				status = FSTestsMessageParser(&harmMsg);  /* TODO: change to pointer !!! */
				#else
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: FS Tests not supported in this library!!!");
				#endif
				break;

/* 2 */		case HARM_MSG_RASP_TESTS:
				#ifdef RASPTEST_LIB
				status = RaspParser(&harmMsg);
				#else
                                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: RASP Tests not supported in this library!!!");
				#endif
				break;

/* 4 */		case HARM_MSG_FILETRANSFER:
				#ifdef FILETRANSFER_LIB
				status = FileTransferMessageParser(&harmMsg); /* TODO: change to pointer !!! */
				#else
                                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: File Transfer not supported in this library!!!");
				#endif
				break;

/* 5 */		case HARM_MSG_PLAYREC_TESTS:
				#ifdef PLAYRECORD_TEST_LIB
				status = PlayRecordMessageParser(&harmMsg); /* TODO: change to pointer !!! */
				#else
                                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: PlayRecord Tests not supported in this library!!!");
				#endif
				break;

/* 150 */	case HARM_MSG_DES_TESTS:
				#ifdef PLAYRECORD_TEST_LIB
				#ifdef DES_TEST_LIB
				status = DESTESTMessageParser(&harmMsg); /* TODO: change to pointer !!! */
				#else
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: DES Tests not supported in this library!!!");
				#endif
				#endif
				break;

/* 10 */	case HARM_MSG_XANALYZER_TESTS:
				#ifdef XANALYZER_LIB
				status = XAnalyzerParser(harmMsg); /* TODO: change to pointer !!! */
				#else
                                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: XAnalyzer Tests not supported in this library!!!");
				#endif
				break;

/* 50 */	case HARM_MSG_FSLOW_TESTS:
				#ifdef LOW_FS_TEST_LIB
				XtvHD_LowTestIRD(harmMsg.data);
				#else
                                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: FS Low Tests not supported in this library!!!");
				#endif
				break;

/* 100 */	case HARM_MSG_DB_TESTS:
				#ifdef DB_TEST
				DBTestAppParser(harmMsg); /* TODO: change to pointer !!! */
				#else
                                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: DB Tests not supported in this library!!!");
				#endif
				break;

			case 103:
				exit(1);
				break;

#ifndef USE_XDEBUG_LOG

/* 200 */	case HARM_MSG_DEBUG_SETTING:
				XH_DebugSetLevel(harmMsg.add1);
				break;

#endif

/* 1000 */	case HARM_MSG_GENERIC:
				HarmonizerGenericRequest(harmMsg); /* TODO: change to pointer !!! */
				break;

			default:
                                XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: Default app_id - %d", harmMsg.app_id);
				break;
		}

		if(status != X_OK)
		{
                        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: Operation failed!!! app_id=%d", harmMsg.app_id);
		}

	}

    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: !! HARMONIZER TARGET IS DEAD due to communication error !!");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "MessageParserTask: !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");

	return X_ERROR;
}

/*---------------------------------------------------------------------------*/
static XSTATUS XtvfsInit ( int initFlags )
/*!<
  \Description: Initialize the FS modules.
  \Parameters:
        initFlags - init flags
  \Returns:
		None.
\*---------------------------------------------------------------------------*/
{
    XTVFSSTATUS fsStat = XTVFS_SUCCEED;

     /* Check if we want to initialize XTVFS */
    if(initFlags & HARM_INIT_FLAG_NO_XTVFS_INIT)
    {
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "XtvfsInit: According to initFlags, not initializing XTVFS.");
        return X_OK;
    }

    /* Init XTVFS */
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XtvfsInit: Calling XTVFS_Init()...");
    fsStat = XTVFS_Init();
    if(fsStat != XTVFS_SUCCEED)
    {
        if(fsStat == XTVFS_E_PARTITION)
        {
            XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "XtvfsInit: XTVFS_Init() failed! status=XTVFS_E_PARTITION");
        }   
        else
        {
            XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XtvfsInit: XTVFS_Init() failed! fsStat=%d.", fsStat);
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
    META_STATUS metaStat = (META_STATUS)X_OK;

    
	
	/* Check if we want to initialize MDI */
    if(initFlags & HARM_INIT_FLAG_NO_MDI_INIT)
    {
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "MetadataInit: According to initFlags, not initializing MDI.");
        return X_OK;
    }

#ifdef INC_METADATA  
    /* Initialize MDI */
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "MetadataInit: INC_METADATA defined.");
    if(initFlags & HARM_INIT_FLAG_NO_MDI_DEBUG)
	{
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "MetadataInit: Calling MetaInit(META_MESSAGE_NONE)...");
		metaStat = MetaInit(META_MESSAGE_NONE);
	}
	else
	{
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "MetadataInit: Calling MetaInit(META_MESSAGE_DEBUG)...");
		metaStat = MetaInit(META_MESSAGE_DEBUG);
	}
#else
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "MetadataInit: INC_METADATA not defined.");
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

    /* Check if we want to initialize the CA system */
    if(initFlags & HARM_INIT_FLAG_NO_CA_INIT)
    {
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "XtvfsInit: According to initFlags, not initializing CA system.");
        return X_OK;
    }

#ifdef INC_VERIFIER
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "CaInit: Calling XH_CaServiceInit()...");
    xhStat = XH_CaServiceInit();
#else
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "CaInit: INC_VERIFIER not defined.");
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

#ifdef WIN32 
    DUMMY_USE(((void*)initFlags));
#endif

#ifndef HARM_FS
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XtvliteInit: Calling XH_Init()...");
    xhStat = XH_Init();
#else
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "XtvliteInit: FS Test Library, do not call XL_Init()...");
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
 
#ifdef WIN32 
    DUMMY_USE(((void*)initFlags));
#endif

#ifdef SET_NDS_OS_PRINT10
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Print10Init: SET_NDS_OS_PRINT10 defined.");
    if(initFlags & NDS_OS_PRINT10_NONE)
	{
		setNDS_OS_Print10DebugLevel(PRINT_NONE);
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Print10Init: Initialized NDS_OS_Print10 to PRINT_NONE.");
	}
    else if(initFlags & NDS_OS_PRINT10_FIRST)
	{
		setNDS_OS_Print10DebugLevel(PRINT_FIRST_PARAM);
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Print10Init: Initialized NDS_OS_Print10 to PRINT_FIRST_PARAM.");
	}
	else
	{
		setNDS_OS_Print10DebugLevel(PRINT_ALL_PARAMS);
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Print10Init: Initialized NDS_OS_Print10 to PRINT_ALL_PARAMS.");
	}
#else
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "Print10Init: SET_NDS_OS_PRINT10 not defined.");
#endif /* SET_NDS_OS_PRINT10 */

    return X_OK;
}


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
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "\n");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PrintModules().");
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "###################   Harmonizer Modules Start   ########################");
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%s", HarmWhatString);
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "-------------------------------------------------------------------------");
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%s", HelloString);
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
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "###################   Harmonizer Modules End   ##########################\n");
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

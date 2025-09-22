/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

	Created by Alexander Kruman 10, Dec 2008
	PRA - PlayRecordAutomation

\*****************************************************************************/

#ifdef PRA

#ifndef _PRA_H_
#define _PRA_H_

#ifndef SCRIPT_APPLICATION
#define SCRIPT_APPLICATION
#endif

#ifndef NO_DATAMGR_SQL
#define NO_DATAMGR_SQL
#endif

/*includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "xtvtypes.h"
#include "xporting.h"
#include "harmonizer.h"
#include "harmutil.h"
#include "priorities.h"
#include "xhdebug.h"


#include "devmgr.h" // this part is for DM 
#include "HFL_DataMgr.h"
#include "HFL_DataMgr_Utils.h"
#include "HFL_DebugMgr.h" /* to be able to turn off printouts of DebgMngr*/
#include "HFL_DataMgrScriptLoader.h"
#include "xtvfsapi.h"

#include "fsatacmd.h"

#ifdef PLAYRECORD_TEST_LIB
#include "playrecord.h"
#endif

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

/* HARM_MSG_PRA defined in harmonizer.h */

#ifndef TRUE
#define TRUE (1)
#endif
#ifndef FALSE
#define FALSE (0)
#endif

#define PRA_app_id (HARM_MSG_PRA_TESTS)		// appid of messages sent by the PRA between the host and the GUI

#define PRA_START_MSG (4)	// this message is sent from the host, requesting to start a new test
#define PRA_ABORT_MSG (5)	// this message is sent from host to target to abort current test execution
#define PRA_HOST_RESPONCE_MSG (6) // host sends this message when this is responce to request by the target
#define PRA_XCON_STAT_MSG (7) // this msg is sent from the host, to request current open xcons
#define PRA_SET_PRA_DEBUG_MSG (8) // this message is sent when we want to disable or enable STB's PRA debug sent to the GUI & logtool

#define VARBAG_size (100) // how much variables can be allocated at maximum

#define PRA_TASK_PRIORITY	XTVHARMONIZER_PRIORITY_5
#define	PRA_TASK_STACK_SIZE HARM_TASK_STACK_SIZE
#define	PRA_TASK_QUEUE_SIZE HARM_TASK_QUEUE_SIZE
#define	PRA_TASK_QUEUE_ITEM_SIZE 8

#define PRAResultsPathLENGTH (40)
#define PRA_TEST_SET_TABLE_MAXSIZE (1024)

/* structure of data in RASP_AUTO_START_TEST_MESSAGE sent from the GUI, used to start rasp test and/or validation*/
typedef struct PRA_START_TEST_MESSAGE_struct_{
	XUCHAR c; //temp for testing on rasp gui
	XUCHAR path[PRAResultsPathLENGTH]; /*where to put test results*/
	HFL_DataMgr_TblNameT 	testSetTableName; /*which test table to execute*/
	XUCHAR mask[PRA_TEST_SET_TABLE_MAXSIZE/8]; /*mask describes which tests to process*/
}PRA_START_TEST_MESSAGE_struct; // sizeof = 40+64+128=232

// these functions ids, that can be called using the PRA_AskHost command
typedef enum PRA_HostFuncId_{ 
	PRA_Host_PromptUser, 
	PRA_Host_PromptUserOK,
	PRA_Host_SetStream, 
	PRA_Host_ReportInit, 
	PRA_Host_ReportSet,
	PRA_Host_NextTargetOp,
	PRA_Host_CurTargetOp,
	PRA_ReportXConInfo,
	PRA_Host_CheckSpeed
}PRA_HostFuncId;

// these are the codes of all steps that should be dealt at Host, in when executing PRA_Host_NextTargetOp
typedef enum PRA_StepIds4Host_{
	PRA_Step_4Host_StartLive,
	PRA_Step_4Host_StopLive,
	PRA_Step_4Host_StartRec,
	PRA_Step_4Host_StopRec,
	PRA_Step_4Host_StartPb,
	PRA_Step_4Host_StopPb,
	PRA_Step_4Host_SetPos,
	PRA_Step_4Host_SetSpeed,
	PRA_Step_4Host_Divide,
	PRA_Step_4Host_WaitEofBof,
	PRA_Step_4Host_Wait,
	PRA_Step_4Host_SetStream,
	PRA_Step_4Host_PromptUser,
	PRA_Step_4Host_For,
	PRA_Step_4Host_BadSectorInFile,
	PRA_Step_4Host_Cut,
	PRA_Step_4Host_Rename,
	PRA_Step_4Host_WaitDiskFull,
	PRA_Step_4Host_CheckSpeed,
	PRA_Step_4Host_Invalid
}PRA_StepIds4Host;

/* interface functions */
XSTATUS PRA_Init(void);	/* starts the executing thread of the PRA, rets X_OK, called during the init phase of the harmonizer */
XSTATUS PRA_Parser(HARM_MSG	*harmMsg);	/* this command is called from the harmonizer parser each time a command arrives for PRA*/
XSTATUS PRA_AskHost(XULONG func_id, XUCHAR *data2host, XUCHAR *dataFromHost, XULONG timeOut); /* externally only allowed to execute with dataFromHost=0*/

#define PRA_Xcon2typeSize (10)
#define PRA_XconType_LIVE (0)
#define PRA_XconType_PB (1)
#define PRA_XconType_REC (2) 
XSTATUS PRA_InitTestXcons();
XSTATUS PRA_SetTestXcons(XULONG Xcon, XLONG type, XUCHAR* infoStr);
XSTATUS PRA_UnSetTestXcons(XULONG Xcon);

#ifdef __cplusplus
}

#endif /* __cplusplus */
#endif /* _PRA_H_ */

#endif /*PRA*/


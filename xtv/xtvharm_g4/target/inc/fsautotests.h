/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : fsautotests.h
*  Author              : Yoram Sabban
*  Originated          : 18/09/05 
*
*  Description         : This h file contains definitions for the automatic 
*                        File-System tests procedure that include prototype proc
*						 and required definitions.
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 3 $$Author: Ysabban $$Date: 9/05/05 3:05p $
*
******************************************************************************/
#ifndef _FSAUTOTESTS_H_
#define _FSAUTOTESTS_H_

/****************************************************************
*							VSS									*
*****************************************************************

********************************************************************\
\ INCLUDE FILES
\********************************************************************/
/* Project include files */
#include "fsautotst_cmn.h"

/********************************************************************\
\ FUNCTION PROTOTYPES
\********************************************************************/

/*========================================================================*/
#define HARM_FS_MAX_AUTO_MSG_TESTS  100

XTVFSSTATUS FSTests_AutoTests(char *Auto_Msg);
/*
\Description : # 37. Parses all the required File-System tests that should be 
\              automatically tested by the SW. For each test it call the
\              appropriate test function that contains 2 parts :
\                  1) DO_TEST_XXX     - Performs the test XXX.
\                  2) CHECK_TEST_XXX  - Checks the result of the test XXX.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/********************************************************************\
\ DEFINITIONS
\********************************************************************/
#ifdef FSAUTOTEST_C   

/* Define the type of message to be printed in the FS Automatic test parser. */
typedef enum
{
	AUTO_START_MSG,
	AUTO_RUN_MSG,
	AUTO_PRE_RUN_MSG,
	AUTO_CHECK_MSG,
	AUTO_FINISH_MSG,
	AUTO_ERROR_MSG,
	AUTO_CANCEL_MSG
} Auto_FS_MSG_TYPE;

typedef struct
{
	int		test_num;		/* The test number. */
	XBOOL	do_test;		/* The flag if test should be executed. */
	XBOOL	test_status;	/* The status of the test FALSE=FAILED, TRUE=SUCCESS. */
	XBOOL   test_done;		/* The status that indicates if the test was already done. */
} test_num_type;

/* This table structure contains all the File-System number */
test_num_type HARM_FS_AUTO_TEST_NUMBERS[] =
{
	{test_200,	XFALSE, XFALSE, XFALSE},     
	{test_201,	XFALSE, XFALSE, XFALSE},                  
	{test_212,  XFALSE, XFALSE, XFALSE},                  
	{test_300,	XFALSE, XFALSE, XFALSE},                  
	{test_301,	XFALSE, XFALSE, XFALSE},                  
	{test_302,	XFALSE, XFALSE, XFALSE},                  
	{test_305,	XFALSE, XFALSE, XFALSE},                  
	{test_600,	XFALSE, XFALSE, XFALSE},                  
	{test_601,	XFALSE, XFALSE, XFALSE},                  
	{test_602,	XFALSE, XFALSE, XFALSE},                  
	{test_603,	XFALSE, XFALSE, XFALSE},                  
	{test_604,	XFALSE, XFALSE, XFALSE},                  
	{test_605,	XFALSE, XFALSE, XFALSE},                  
	{test_606,	XFALSE, XFALSE, XFALSE},                  
	{test_700,	XFALSE, XFALSE, XFALSE},
	{test_701,	XFALSE, XFALSE, XFALSE},
	{test_702,	XFALSE, XFALSE, XFALSE},
	{test_703,	XFALSE, XFALSE, XFALSE},
	{test_999,	XFALSE, XFALSE, XFALSE}			/* This is the End-Of-Table */                  
};

static int Current_Auto_Test_Table_Pointer;

#define NO_EXECUTE "Not Executed"
#define PASS	   "Pass"
#define FAIL	   "Fail"

#endif  /* FSAUTOTEST_C */

#endif

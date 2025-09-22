/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
* \IMPLEMENTATION DETAILS : This file is created to support the Automatic File-System
*							tests. The main function (FSTests_AutoTests) parses all the
*							required File-System to be tested by the SW, and for each 
*							test it call an appropriate function in a format of :
*							    Gen_Test_XXX (where XXX is the test #).
*							Each test function will contain 2 parts :
*								1) Do_Test_XXX     - Performs the test XXX.
*								2) Check_Test_XXX  - Checks the result of test XXX.
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : fsautotests.c
*  Author              : Yoram Sababn
*  Originated          : 18/09/05
*
*  Following is the Harmonizer functions list included in this file : 
*	General File-System tests :
*	---------------------------
*					FSTests_AutoTests
*	Internal Function List:
*	-----------------------
*					
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 4 $$Author: Ysabban $$Date: 9/05/05 3:03p $
*
* \CHANGE HISTORY 
*
******************************************************************************/

/*****************************************************************************
\INCLUDE FILES
\*****************************************************************************/
/* System include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FSAUTOTEST_C

/* Project include files */
#include "fsbastests.h"
#include "fsadvtests.h"
#include "xhdebug.h"
#include "fsautotests.h"
#include "harmonizer.h"
#include "fstestdef.h"
#include "harmctrl.h"
#include "harmutil.h"
#include "xporting.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

#ifdef DSS_PLATFORM 
#ifdef ST5528
#define ALLOCATION_UNIT 2162688U
#else
#define ALLOCATION_UNIT 2129920U
#endif
#else
#define ALLOCATION_UNIT	1540096U	/*47*0x20*0x400 * ~1.5Mb for LBA request.*/
#endif

#define MB1				0x100000U
#define	MB500			(((0x200U*MB1)/ALLOCATION_UNIT)*ALLOCATION_UNIT)  /* ~500Mb */
#define	GB1				(MB500*2U) /*(((0x400U*MB1)/ALLOCATION_UNIT)*ALLOCATION_UNIT)   ~1Gb */
#define	GB2				(MB500*4U) /*(((0x800U*MB1)/ALLOCATION_UNIT)*ALLOCATION_UNIT)   ~2Gb */

#define MAX_SCRIPT_TEST 4

#define DATA_FILE		0x0001
#define MPEG_FILE		0x0002

#define ADATASIZE		0x2000U			/*8 Kb cluster size*/

#define MAX_VALID_TIME  30*60

/*****************************************************************************\
\Constants
\*****************************************************************************/

#define	_GROUP_ID_            XDEBUG_G_HARM
#define	_FILE_NAME_           "fsautotests.c"

/*****************************************************************************\
\Variables
\*****************************************************************************/
/* File names ! */
/* Data files.  */
static char filename1[] = "FILE1";
static char filename12[] = "FILE12";
static char filename13[] = "FILE13";

/* MPEG files. */
static char file_mpeg[] = "MPEG_1.STR";

static XBOOL Stop_Tests = XFALSE;


/*****************************************************************************\
\Functions Prototypes
\*****************************************************************************/

/* All the Generate test functions. 
   Format : Gen_Test_XXX. */
XTVFSSTATUS	Gen_Test_200(void);
XTVFSSTATUS	Gen_Test_201(void);
XTVFSSTATUS	Gen_Test_212(void);
XTVFSSTATUS	Gen_Test_300(void);
XTVFSSTATUS	Gen_Test_301(void);
XTVFSSTATUS	Gen_Test_302(void);
XTVFSSTATUS	Gen_Test_305(void);
XTVFSSTATUS	Gen_Test_600(void);
XTVFSSTATUS	Gen_Test_601(void);
XTVFSSTATUS	Gen_Test_602(void);
XTVFSSTATUS	Gen_Test_603(void);
XTVFSSTATUS	Gen_Test_604(void);
XTVFSSTATUS	Gen_Test_605(void);
XTVFSSTATUS	Gen_Test_606(void);
XTVFSSTATUS	Gen_Test_700(void);
XTVFSSTATUS	Gen_Test_701(void);
XTVFSSTATUS	Gen_Test_702(void);
XTVFSSTATUS	Gen_Test_703(void);
//hello
/* All the perform test functions. 
   Format : Do_Test_XXX. */
XTVFSSTATUS	Do_Test_200(void);   
XTVFSSTATUS	Do_Test_201(void);   
XTVFSSTATUS	Do_Test_212(int test_proc);   
XTVFSSTATUS	Do_Test_300(void);   
XTVFSSTATUS	Do_Test_301(void);   
XTVFSSTATUS	Do_Test_302(void);   
XTVFSSTATUS	Do_Test_305(int test_proc);   
XTVFSSTATUS	Do_Test_600(void);   
XTVFSSTATUS	Do_Test_601(void);   
XTVFSSTATUS	Do_Test_602(void);   
XTVFSSTATUS	Do_Test_603(void);   
XTVFSSTATUS	Do_Test_604(void);   
XTVFSSTATUS	Do_Test_605(void);   
XTVFSSTATUS	Do_Test_606(void);   
XTVFSSTATUS	Do_Test_700(void);
XTVFSSTATUS	Do_Test_701(void);   
XTVFSSTATUS	Do_Test_702(void);   
XTVFSSTATUS	Do_Test_703(void);


/* All the checking test functions. 
   Format : Check_Test_XXX. */
XTVFSSTATUS Check_Test_200(void);
XTVFSSTATUS Check_Test_201(void);
XTVFSSTATUS Check_Test_212(int test_step);
XTVFSSTATUS Check_Test_300(void);
XTVFSSTATUS Check_Test_301(void);
XTVFSSTATUS Check_Test_302(long diff_time);
XTVFSSTATUS Check_Test_305(int test_step);
XTVFSSTATUS Check_Test_600(void);
XTVFSSTATUS Check_Test_601(void);
XTVFSSTATUS Check_Test_602(void);
XTVFSSTATUS Check_Test_603(void);
XTVFSSTATUS Check_Test_604(void);
XTVFSSTATUS Check_Test_605(void);
XTVFSSTATUS Check_Test_606(void);
//XTVFSSTATUS Check_Test_700(void);
//XTVFSSTATUS Check_Test_701(void);
//XTVFSSTATUS Check_Test_702(void);

/* All the general functions. */
XTVFSSTATUS Check_Struct_B1(void);
XTVFSSTATUS Check_Struct_B2(void);
XTVFSSTATUS Check_Struct_B3(void);
XTVFSSTATUS Check_Struct_B4(void);
XTVFSSTATUS Check_Struct_B5(void);

XTVFSSTATUS Check_Struct_Style2(void);

XTVFSSTATUS Check_Test_305_1(void);
XTVFSSTATUS Check_Test_305_2(void);
XTVFSSTATUS Check_Test_305_3(void);
XTVFSSTATUS Check_Test_305_4(void);

XBOOL Is_Test_Num_In_Auto_Msg (int test_num, char *Auto_Msg);
void fill_test_num_table(char *Auto_Msg, XBOOL *Stop_In_First_Error);
XBOOL Read_Next_Test (int *test_num);
void AutoMsgHandler(Auto_FS_MSG_TYPE kind_of_msg, int test_num);
void Upd_Stat_In_Auto_Test_Table(int test_num, XBOOL stat);
void Print_Auto_Test_Report(void);
XBOOL Is_Test_Was_Done(int test_num);
/*============================================================================*\
  \Function FSTests_AutoTests
  \Description: #49 . Parses all the required File-System tests that should be 
  \             automatically tested by the SW. For each test it call the
  \             appropriate test function that contains 2 parts :
  \                 1) DO_TEST_XXX     - Performs the test XXX.
  \                 2) CHECK_TEST_XXX  - Checks the result of the test XXX.
  \
  \ Following is the message protocol from the PC to the IRD, for the Filw-System
  \ Automatic message :
  \
  \    byte    byte   byte    . . .   byte    byte 
  \    num #0  num #2 num #4        num n*2  n*2+2            
  \   -----------------------------------------------
  \   | stop  | test | test | . . . | test | 0xFFFF |
  \   |in err |  #1  |  #2  | . . . |  #n  |end-msg |   
  \   -----------------------------------------------
  \
  \ NOTE : If in the first test we put 0xABCD, it means we are making 
  \        auto-test on all the File-System tests.
  \
  \Parameters: 
    _in_ Auto_msg - Contains the list of all tests to be done.
  \Returns: XTVFSSTATUS. XTVFS_SUCCEED if ok, other if error.
\*============================================================================*/
XTVFSSTATUS FSTests_AutoTests(char *Auto_Msg)
{
	XTVFSSTATUS fs_rc;
	int test_num;
	XBOOL Not_End_Of_Tests, Stop_In_First_Error;
    int delay = X_NDS_OS_Time_Tick_Per_Sec() / 20;

	/* First, fill the FS test number table with the required 
	   tests received from the GUI, in the Aut_Msg param.    */
	fill_test_num_table(Auto_Msg, &Stop_In_First_Error);

	/* Init the flags and read the first test number. */
	Not_End_Of_Tests = Read_Next_Test (&test_num);

	Stop_Tests = XFALSE;				/* This flag is to control the STOP operation during the Auto tests. */
	fs_rc = XTVFS_SUCCEED;			/* Initialize this return-code. */

	/* Clear the FS Auto STOP flag before running the Auto tests. */
	clear_FS_Auto_STOP_flag(); 

	/* Do the loop while :
	   - There is more tests to be performed.
	   - There is no interrupt from the user to stop the tests.
	   - There is no XTVFS error AND should be stoped in the first error. */
	while ( Not_End_Of_Tests && !Stop_Tests && ((fs_rc == XTVFS_SUCCEED) || !Stop_In_First_Error))
	{
		/* Detect the START message for the current test number. */
		AutoMsgHandler(AUTO_START_MSG, test_num);

		switch(test_num)
		{
			/* Test #200 - Manage of the FAT when data of 2 cluster length is written to new files.*/
			case test_200:   
 				fs_rc = Gen_Test_200();
 				break;

			/* Test #201 - Reading the content of 2 cluster file.*/
			case test_201:   
				fs_rc = Gen_Test_201();
				break;

			/* Test #212 - Creating, Renaming and Removing files in more complex dir struct.*/
			case test_212:   
				fs_rc = Gen_Test_212();
				break;

			/* Test #300 - Manage of the FAT when a new MPEG file is created.*/
			case test_300:   
				fs_rc = Gen_Test_300();
				break;

			/* Test #301 - Manage of the FAT when a new MPEG file is written.*/
			case test_301:
				fs_rc = Gen_Test_301();
				break;

			/* Test #302 - Manage of the FAT when an MPEG file is read.*/
			case test_302:
				fs_rc = Gen_Test_302();
				break;

			/* Test #305 - Performing manage of multiple data and MPEG files.*/
			case test_305:   
				fs_rc = Gen_Test_305();
				break;

			/* Test #600 - Creating or writing a data file during the recording of MPEG file.*/
			case test_600:
				fs_rc = Gen_Test_600();
				break;

			/* Test #601 - Starting record of an MPEG file during the recording of other MPEG file.*/
			case test_601:
				fs_rc = Gen_Test_601();
				break;

			/* Test #602 - Different tasks attempting to write to different data files simultanuosly.*/
			case test_602:
				fs_rc = Gen_Test_602();
				break;

			/* Test #603 - Attempt to sumult record 2 different streams and read a data file.*/
			case test_603:
				fs_rc = Gen_Test_603();
				break;

			/* Test #604 - Attemp to read an MPEG file during the record of 2 other streams.*/
			case test_604:
				fs_rc = Gen_Test_604();
				break;

			/* Test #605 - Attempt to perform the entire range of FS feature during an MPEG record.*/
			case test_605:
				fs_rc = Gen_Test_605();
				break;

			/* Test #606 - Attempt to perform the entire range of FS features during playback.*/
			case test_606:
				fs_rc = Gen_Test_606();
				break;
			case test_700:
				fs_rc = Gen_Test_700();
				break;
			case test_701:
				fs_rc = Gen_Test_701();
				break;
			case test_702:
				fs_rc = Gen_Test_702();
				break;
			case test_703:
				fs_rc = Gen_Test_703();
				break;
			default:
				break;

		} /* End Of Switch */

		/* Check the FS Auto STOP flag status. */
		Stop_Tests = get_FS_Auto_STOP_flag(); 

		/* If CANCEL message was received by the user, fail this test and */
		/* send an appropriate message to the logtool.                    */
		if (Stop_Tests)
		{
			Upd_Stat_In_Auto_Test_Table(test_num, XFALSE);
			AutoMsgHandler(AUTO_CANCEL_MSG, test_num);
			continue;
		}

		/* Detect the terminating message to the Log-Tool. The success message
		   or the ERROR mesage of the last test number.       */
		if (fs_rc == XTVFS_SUCCEED)
		{
			Upd_Stat_In_Auto_Test_Table(test_num, XTRUE);
			AutoMsgHandler(AUTO_FINISH_MSG, test_num);
		}
		else
		{
			Upd_Stat_In_Auto_Test_Table(test_num, XFALSE);
			AutoMsgHandler(AUTO_ERROR_MSG, test_num);
		}

                /* Wait 50 ms for solving problems of messaging. */
                X_NDS_OS_Time_Delay (delay);

		/* Read the next test number to be tested. */
		Not_End_Of_Tests = Read_Next_Test (&test_num);

	} /* End Of While */

	/* Print out the Automatic test report for all the tests. */
	Print_Auto_Test_Report();

	return (fs_rc);
}

/*----------------------------------------------------------------------------*\
  \Function Print_Auto_Test_Report
  \Description: Detects a report of the status for all the tests done in the
  \				Automatic test. This done by scanning the Auto-Test table and
  \				for each test number it display if it is SUCCESS or FAIL.
  \Parameters: None.
  \Returns: None.
\*----------------------------------------------------------------------------*/
void Print_Auto_Test_Report(void)
{
	char err_msg_str[HARM_MSG_DATA_LEN], stat_str[30];
	XUCHAR test_str[HARM_MSG_DATA_LEN];
	int i;
    int delay;

	delay = X_NDS_OS_Time_Tick_Per_Sec() / 10;

	if (Stop_Tests == XTRUE)
	{
		sprintf (err_msg_str, "The File-System Automation tests was CANCELED by the user !!!");
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);

		/* Clear the FS Auto STOP flag before running the Auto tests. */
		clear_FS_Auto_STOP_flag(); 
	}
	sprintf (err_msg_str, "Following is the report of all the tests results during the Automatic test !!!");
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);

	sprintf (err_msg_str, "    Test Number             Status");
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);

	sprintf (err_msg_str, "    -----------             ------");
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);

	/* For each test numbet it detects its status (Pass, Fail ot Not_Executed). */
	for (i=0; HARM_FS_AUTO_TEST_NUMBERS[i].test_num != test_999; i++)
	{
		if ((HARM_FS_AUTO_TEST_NUMBERS[i].do_test == XFALSE) || 
		    (HARM_FS_AUTO_TEST_NUMBERS[i].test_done == XFALSE))
			strcpy(stat_str,"Not Executed");
		else
			if (HARM_FS_AUTO_TEST_NUMBERS[i].test_status)
				strcpy(stat_str,"Pass");
			else
				strcpy(stat_str,"Fail");

		sprintf (err_msg_str, "       %d                %s",HARM_FS_AUTO_TEST_NUMBERS[i].test_num, stat_str);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);
		
		sprintf (err_msg_str, " delay = %d",delay);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);
                /* Wait 100 ms for solving problems of messaging. */
                X_NDS_OS_Time_Delay (delay*5);
	}

	sprintf (err_msg_str, " Exit the for loop");
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);
	/* In  the end of the tests, send a fictitious number = 999 to indicates */
	/* the HOST that tests were terminated. */
	stoc(test_999, &test_str[0]);
	SendMsg2PC(1/*FSTesting*/, HARM_MSG_DATA_LEN, 500/*add1*/,0/*add2*/,(XUCHAR*)test_str);
}

/*----------------------------------------------------------------------------*\
  \Function Is_Test_Num_In_Auto_Msg
  \Description: Checks in the Auto_Msg table structure (received from the 
  \				GUI) if the test_num appear to be tested.
  \Parameters: 
  \	_in_	int test_num - The test_num to be reached
  \	_in_	int Auto_Msg - The msg received from GUI, that contains all 
  \						   the necessary test numbers to be run.
  \Returns: XBOOL.
\*----------------------------------------------------------------------------*/
XBOOL Is_Test_Num_In_Auto_Msg (int test_num, char *Auto_Msg)
{
	XBOOL test_num_exist;
	int j, tmp_test;

	test_num_exist = XFALSE;

	/* Skeep on the first entry. The test numbers are starting from byte #2. */
	for (j=2 ; j < HARM_FS_MAX_AUTO_MSG_TESTS ; j+=2)
	{
		/* If the sign of End_Of_Test is reached, STOP ! */
		tmp_test = (int)ctol(&Auto_Msg[j], 2);

		/* If reaching the End-Of-Tests sign, STOP !!! */
		if (tmp_test == HARM_FS_END_OF_TESTS)
			break;

		if (tmp_test == test_num)
		{
			test_num_exist = XTRUE;
			break;
		}
	} /* for (..) */

	return test_num_exist;
}

/*----------------------------------------------------------------------------*\
  \Function fill_test_num_table
  \Description: Fill the internal test_num table with the correspinding 
  \				value to the "do_test" field. For each entry, it checks
  \				if this field should be TRUE or FALSE. That is, if should 
  \				be tested or not.
  \Parameters: 
  \	_in_	Auto_Msg - The Auto message received from the GUI that contains 
  \					   all the required test number to be tested.
  \Returns: None.
\*----------------------------------------------------------------------------*/
void fill_test_num_table(char *Auto_Msg, XBOOL *Stop_In_First_Error)
{
	XBOOL Do_All_Tests;
	int i, test_num;

	Do_All_Tests = XFALSE;
	Current_Auto_Test_Table_Pointer = -1;

	/* Check the first entry in the Auto-Msg array. This is, the 
	   "Stop_In_First_Error" indicator. */
	*Stop_In_First_Error = (XBOOL)ctol(&Auto_Msg[0], 2);

	/* If the first test value (the second entry) is the ALL sign value (0xABCD)
	   then fill all the FS test numbers.    */
	test_num = (int)ctol(&Auto_Msg[2], 2);
	if (test_num == 0xABCD)
		Do_All_Tests = XTRUE;

	i = 0;
	while (HARM_FS_AUTO_TEST_NUMBERS[i].test_num != test_999)
	{
		/* Intializing fields in the table. */
		HARM_FS_AUTO_TEST_NUMBERS[i].test_status = XFALSE;
		HARM_FS_AUTO_TEST_NUMBERS[i].test_done = XFALSE;

		/* According to the msg received by the GUI, set the "do_test" ON and OFF
		   for all the test numbers in the table.      */
		test_num = HARM_FS_AUTO_TEST_NUMBERS[i].test_num;

		/* If (should do all tests) OR (the test_num exists in the Auto_Msg from GUI)
		   THEN      set to ON
		   OTHERWISE set to OFF*/
		if (Do_All_Tests || (Is_Test_Num_In_Auto_Msg (test_num, Auto_Msg) == XTRUE))
			HARM_FS_AUTO_TEST_NUMBERS[i].do_test = XTRUE;
		else
			HARM_FS_AUTO_TEST_NUMBERS[i].do_test = XFALSE;
		i++;
	} /* while (...) */
}

/*----------------------------------------------------------------------------*\
  \Function Read_Next_Test
  \Description: Read the next required test number in the test_num table
  \				that should be tested. Also, return the test number to 
  \				the calling function.
  \Parameters: 
  \	_out_		test_num - The test number that should be next tested. 
  \Returns: XBOOL - If reached the End-Of-Table.
\*----------------------------------------------------------------------------*/
XBOOL Read_Next_Test (int *test_num)
{
	XBOOL Do_Test;
	int i;

	/* Increase the current pointer to next entry ! */
	++Current_Auto_Test_Table_Pointer;
	Do_Test = XFALSE;

	for (i=Current_Auto_Test_Table_Pointer; HARM_FS_AUTO_TEST_NUMBERS[i].test_num != test_999; i++)
	{
		if (HARM_FS_AUTO_TEST_NUMBERS[i].do_test == XTRUE)
		{
			Do_Test = XTRUE;
			*test_num = HARM_FS_AUTO_TEST_NUMBERS[i].test_num;
			Current_Auto_Test_Table_Pointer = i;
			break;
		}
		else
			Current_Auto_Test_Table_Pointer++;
	}

	return Do_Test;
}

/*----------------------------------------------------------------------------*\
  \Function Upd_Stat_In_Auto_Test_Table
  \Description: Updates the Status field in the Auto-Test table for a  
  \				particular test_num. The values can be XTRUE or XFALSE.
  \Parameters: 
  \	_in_		test_num - The test number that should be next tested. 
  \ _in_		stat	 - The status value.
  \Returns: None.
\*----------------------------------------------------------------------------*/
void Upd_Stat_In_Auto_Test_Table(int test_num, XBOOL stat)
{
	int i;

	i = Current_Auto_Test_Table_Pointer;
	if (HARM_FS_AUTO_TEST_NUMBERS[i].test_num == test_num)
	{
		HARM_FS_AUTO_TEST_NUMBERS[i].test_done = XTRUE;
		HARM_FS_AUTO_TEST_NUMBERS[i].test_status = stat;
	}
}

/*----------------------------------------------------------------------------*\
  \Function Is_Test_Was_Done
  \Description: Check for the required test number if it was already running.
  \Parameters: 
  \	_in_		test_num - The test number that should be next tested. 
  \Returns: XTRUE - If the test was running already.
			XFALSE - If the test was not running yet.
\*----------------------------------------------------------------------------*/
XBOOL Is_Test_Was_Done(int test_num)
{
	int i;
	XBOOL Test_Done;

	i = 0;
	Test_Done = XFALSE;

	// Look for the required test in the table, and check if it was
	// done already.
	while (HARM_FS_AUTO_TEST_NUMBERS[i].test_num != test_999)
	{
		/* Is it the required test number ? 
		   if (YES) is the test already DONE ?   */
		if (HARM_FS_AUTO_TEST_NUMBERS[i].test_num == test_num) 
		{
			if (HARM_FS_AUTO_TEST_NUMBERS[i].test_done == XTRUE)
				Test_Done = XTRUE;
			break;
		}

		i++;
	} /* while (...) */

	return Test_Done;
}

/*----------------------------------------------------------------------------*\
  \Function AutoMsgHandler
  \Description: Detects corresponding messages to the Log-Tool for starting,
  \				finishing or failing during execution of one of the automatic
  \				tests.
  \Parameters: 
  \	_in_		kind_of_msg - Indicates if it is START, FINISH or ERROR msg.
  \ _in_		test_num	- The test number to be displayed.
  \Returns: XBOOL - If reached the End-Of-Table.
\*----------------------------------------------------------------------------*/
void AutoMsgHandler(Auto_FS_MSG_TYPE kind_of_msg, int test_num)
{
	char err_msg_str[HARM_MSG_DATA_LEN];
	XUCHAR test_str[HARM_MSG_DATA_LEN];

	/* Getting the right array index ! */
	switch(kind_of_msg)
	{
  	   case AUTO_START_MSG:   /* Handling the STARTING Auto message */
		  sprintf (err_msg_str, "**** Starting to execute Test number # %d !!! **** \n", test_num);
          XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);

		  /* When starting to execute a new test, send the number to the HOST */
		  /* in order to get an appropriate message about which test is currently */
		  /* running. */
		  stoc((XUSHORT) test_num, &test_str[0]);
		  SendMsg2PC(1/*FSTesting*/, HARM_MSG_DATA_LEN, 500/*add1*/,0/*add2*/,(XUCHAR*)test_str);
		  break;

  	   case AUTO_RUN_MSG:   /* Handling the STARTING Auto message */
		  sprintf (err_msg_str, "**** Running Test number # %d ! **** \n", test_num);
          XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);
		  break;

	   case AUTO_PRE_RUN_MSG: /* Handling the PRE-Run Auto message */
		  sprintf (err_msg_str, "**** Running PRE-REQUIRED Test number # %d ! **** \n", test_num);
          XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);
		  break;

  	   case AUTO_CHECK_MSG:   /* Handling the STARTING Auto message */
		  sprintf (err_msg_str, "**** Checking Test number # %d ! **** \n", test_num);
          XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);
		  break;

	   case AUTO_FINISH_MSG:   /* Handling the FINISHING Auto message */
		  sprintf (err_msg_str, "**** Finished to execute Test number # %d - Successfully ! ****\n", test_num);
          XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);
		  break;

	   case AUTO_ERROR_MSG:   /* Handling the ERROR Auto message */
		  sprintf (err_msg_str, "**** ERROR during test number # %d ! ****\n", test_num);
          XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, err_msg_str);
		  break;

	   case AUTO_CANCEL_MSG:
	      sprintf (err_msg_str, "**** CANCEL message was received during test number # %d ! ****\n", test_num);
          XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, err_msg_str);
		  break;

	   default:
          XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "AutoMsgHandler - Error in default value = %d\n", kind_of_msg);
		  break;
	}
}



/****************************************************************************************
								Internal Functions

							Format : Gen_Test_XXX

						  List of all the Generate Tests. Each function
						  contains the perform test and check test.
  ***************************************************************************************/

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_200
  \Description: Generates the test 200 from the FS ATP. This test checks the
  \				management of the FAT when data of 2 cluster length is written
  \				to the new files. The function contains 2 parts : First part
  \				perform the test and the second part checks the result of the 
  \				test.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_200(void)
{
	XTVFSSTATUS fs_rc;

	/* Performs the test #200. */
	AutoMsgHandler(AUTO_RUN_MSG, test_200);
	fs_rc = Do_Test_200();

	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Check the FS Auto STOP flag. Return back if should be stopped. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* Checks the result of the test. */
	AutoMsgHandler(AUTO_CHECK_MSG, test_200);
 	fs_rc = Check_Test_200();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_201
  \Description: Reading the content of a 2 cluster file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_201(void)
{
	XTVFSSTATUS fs_rc;

	/* Performs the test #201. */
	AutoMsgHandler(AUTO_RUN_MSG, test_201);
	fs_rc = Do_Test_201();   

	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Check the FS Auto STOP flag. Return back if should be stopped. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* Checks the result of the test. */
	AutoMsgHandler(AUTO_CHECK_MSG, test_201);
	fs_rc = Check_Test_201();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_212
  \Description: Creating, renaming and removing files in a complex directory
  \				structure.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_212(void)
{
	XTVFSSTATUS fs_rc = XTVFS_SUCCEED;
	int i_test;
        int delay = X_NDS_OS_Time_Tick_Per_Sec() / 10;

	/* Loop on all the possible script procedures. */
	for(i_test=1; i_test <= MAX_SCRIPT_TEST; i_test++)
	{
                /* Wait 100 ms for solving problems of messaging. */
                X_NDS_OS_Time_Delay (delay);

		/* Performs the test #212 (+ i_test). */
		AutoMsgHandler(AUTO_RUN_MSG, (test_212*10)+i_test);
		fs_rc = Do_Test_212(i_test);

		if (fs_rc != XTVFS_SUCCEED)
			return fs_rc;

		/* Check the FS Auto STOP flag. Return back if should be stopped. */
		if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
			return fs_rc;

		/* Checks the result of the test. */
		AutoMsgHandler(AUTO_CHECK_MSG, (test_212*10) + i_test);
		fs_rc = Check_Test_212(i_test);

	
		if (fs_rc != XTVFS_SUCCEED)
			return fs_rc;
	} /* for ... */

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_300
  \Description: Checks the management of the FAT when a new MPEG file 
  \				is created.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_300(void)
{
	XTVFSSTATUS fs_rc;

	/* Performs the test #300. */
	AutoMsgHandler(AUTO_RUN_MSG, test_300);
	fs_rc = Do_Test_300();   

	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* Checks the result of the test. */
	AutoMsgHandler(AUTO_CHECK_MSG, test_300);
	fs_rc = Check_Test_300();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_301
  \Description: Checks the management of the FAT when a new MPEG file is 
  \				written.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_301(void)
{
	XTVFSSTATUS fs_rc;

	/* Performs the test #301. */
	AutoMsgHandler(AUTO_RUN_MSG, test_301);
	fs_rc = Do_Test_301();   

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_301);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Checks the result of the test. */
	fs_rc = Check_Test_301();

	return fs_rc;
}
/*----------------------------------------------------------------------------*\
  \Function Gen_Test_302
  \Description: Checks the management of the FAT when an MPEG file is 
  \				read.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_302(void)
{
	XTVFSSTATUS fs_rc;
    unsigned long befor_read_time, after_read_time;
	long diff_time;

	/* Get the current time (in ticks) before reading. */
	befor_read_time = X_NDS_OS_Get_Time_In_Ticks();

	/* Performs the test #302. */
	AutoMsgHandler(AUTO_RUN_MSG, test_302);
	fs_rc = Do_Test_302();

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_302);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Get the current time (in ticks) after reading. */
	after_read_time = X_NDS_OS_Get_Time_In_Ticks();

	/* Checks the result of the test. */
	diff_time = after_read_time - befor_read_time;
	fs_rc = Check_Test_302(diff_time);

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_305
  \Description: Performing management of multiple data and MPEG files.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_305(void)
{
	XTVFSSTATUS fs_rc = XTVFS_SUCCEED;
	int i_test;
        int delay = X_NDS_OS_Time_Tick_Per_Sec() / 20;

	/* Loop on all the possible script procedures. */
	for(i_test=1; i_test <= MAX_SCRIPT_TEST; i_test++)
	{
                /* Wait 50 ms for solving problems of messaging. */
                X_NDS_OS_Time_Delay (delay);

		/* Performs the test #305. */
		AutoMsgHandler(AUTO_RUN_MSG, (test_305*10) + i_test);
		fs_rc = Do_Test_305(i_test);

		/* Check the FS Auto STOP flag. Return back if stopped by the user. */
		if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
			return fs_rc;

		/* As part of this test, the execution of operation should
		   be succeeded. If not return with error, the test FAILED !!! */
		if (fs_rc != XTVFS_SUCCEED)
			return fs_rc;

		/* Checks the result of the test. */
		AutoMsgHandler(AUTO_CHECK_MSG, (test_305*10) + i_test);
		fs_rc = Check_Test_305(i_test);

		if (fs_rc != XTVFS_SUCCEED)
			return fs_rc;
	} /* for ... */

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_600
  \Description: Creating and writing data file during recording of MPEG file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_600(void)
{
	XTVFSSTATUS fs_rc;

	/* Performs the test #600. */
	AutoMsgHandler(AUTO_RUN_MSG, test_600);
	fs_rc = Do_Test_600();

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_600);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Checks the result of the test. */
	fs_rc = Check_Test_600();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_601
  \Description: Starting recording of an MPEG file during the recording 
  \				of another MPEG file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_601(void)
{
	XTVFSSTATUS fs_rc;

	/* Performs the test #601. */
	AutoMsgHandler(AUTO_RUN_MSG, test_601);
	fs_rc = Do_Test_601();

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_601);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Checks the result of the test. */
	fs_rc = Check_Test_601();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_602
  \Description: Writting to different DATA files by different tasks.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_602(void)
{
	XTVFSSTATUS fs_rc;

	/* Performs the test #602. */
	AutoMsgHandler(AUTO_RUN_MSG, test_602);
	fs_rc = Do_Test_602();

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_602);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Checks the result of the test. */
	fs_rc = Check_Test_602();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_603
  \Description: Record (write) 2 MPEG files and read a DATA file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_603(void)
{
	XTVFSSTATUS fs_rc;

	/* Performs the test #603. */
	AutoMsgHandler(AUTO_RUN_MSG, test_603);
	fs_rc = Do_Test_603();

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_603);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Checks the result of the test. */
	fs_rc = Check_Test_603();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_604
  \Description: Read an MPEG file, during recording 2 other MPEG files.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_604(void)
{
	XTVFSSTATUS fs_rc;

	/* Performs the test #604. */
	AutoMsgHandler(AUTO_RUN_MSG, test_604);
	fs_rc = Do_Test_604();

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_604);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Checks the result of the test. */
	fs_rc = Check_Test_604();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_605
  \Description: Performs several File-System operations during recording 
  \				an MPEG file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_605(void)
{
	XTVFSSTATUS fs_rc;

	/* Performs the test #605. */
	AutoMsgHandler(AUTO_RUN_MSG, test_605);
	fs_rc = Do_Test_605();

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_605);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Checks the result of the test. */
	fs_rc = Check_Test_605();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Gen_Test_606
  \Description: Performs several File-System operations during playback 
  \				of an MPEG file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_606(void)
{
	XTVFSSTATUS fs_rc;

	/* Performs the test #606. */
	AutoMsgHandler(AUTO_RUN_MSG, test_606);
	fs_rc = Do_Test_606();

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_606);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Checks the result of the test. */
	fs_rc = Check_Test_606();

	return fs_rc;
}
/*----------------------------------------------------------------------------*\
  \Function Gen_Test_700
  \Description: Performs  File-System API multi task one on the disk second on the FLash
  \				of an MPEG file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_700(void)
{
	XTVFSSTATUS fs_rc;

	AutoMsgHandler(AUTO_RUN_MSG, test_700);
	fs_rc = Do_Test_700();

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_700);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Checks the result of the test. */
	//fs_rc = Check_Test_700();

	return fs_rc;
}
/*----------------------------------------------------------------------------*\
  \Function Gen_Test_701
  \Description: Performs 2 simultaneity tasks  one write to Disk/Flash second read
  \				of an MPEG file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_701(void)
{
	XTVFSSTATUS fs_rc;
	
	AutoMsgHandler(AUTO_RUN_MSG, test_701);
	fs_rc = Do_Test_701();

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_701);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Checks the result of the test. */
	//fs_rc = Check_Test_700();

	return fs_rc;
}
/*----------------------------------------------------------------------------*\
  \Function Gen_Test_702
  \Description: Performs 2 simultaneity tasks  one write to Flash second read
  \				of an MPEG file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_702(void)
{
	XTVFSSTATUS fs_rc;
	
	AutoMsgHandler(AUTO_RUN_MSG, test_702);
	fs_rc = Do_Test_702();

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_702);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Checks the result of the test. */
	//fs_rc = Check_Test_700();

	return fs_rc;
}
/*----------------------------------------------------------------------------*\
  \Function Gen_Test_703
  \Description: Performs 2 simultaneity tasks  one write to Flash second read
  \				of an MPEG file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Gen_Test_703(void)
{
	XTVFSSTATUS fs_rc;
	
	AutoMsgHandler(AUTO_RUN_MSG, test_703);
	fs_rc = Do_Test_703();

	/* Check the FS Auto STOP flag. Return back if stopped by the user. */
	if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		return fs_rc;

	/* As part of this test, the execution of operation should
	   be succeeded. If not return with error, the test FAILED !!! */
	AutoMsgHandler(AUTO_CHECK_MSG, test_703);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Checks the result of the test. */
	//fs_rc = Check_Test_700();

	return fs_rc;
}
/****************************************************************************************
								Internal Functions

							Format : Do_Test_XXX

						  List of all the Do Tests. Each function
						  contains execution of the test number as
						  described in the File-System ATP.
  ***************************************************************************************/
/*----------------------------------------------------------------------------*\
  \Function Do_Test_200
  \Description: Management of the FAT when data of 2 cluster length is written
				to new files.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_200(void)
{
	XTVFSSTATUS fs_rc;
	char path[] = "A:\\L1_B\\L2_B_A";
	xtvfsFile handle;
	long ret_long;

	/* Format the disk. */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Formatting the disk !\n");
	fs_rc = FSTests_CleanDisk();
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);

	/* Style the disk as style = 1. */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Styling the disk as 1 !\n!");
	fs_rc = FSTests_Style(1);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);

	/* Set dir to A:\L1_B\L2_B_A. */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Setting directory to A:\\L1_B\\L2_B_A !\n");
	fs_rc = FSTests_SetDirectory(path);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Create file FILE12. */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Creating file FILE12 !\n");
	fs_rc = FSTests_CreateFile(filename12, DATA_FILE, &handle);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Create file FILE13. */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Creating file FILE13 !\n");
	fs_rc = FSTests_CreateFile(filename13, DATA_FILE, &handle);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Open the FILE1 file.  */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Opening file FILE1 !\n");
	fs_rc=FSTests_OpenFile(filename1,&handle,1155);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Write to files : FILE1, FILE12 & FILE13, in different size config.  */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Writting to file FILE1 !\n");
	ret_long = FSTests_OpenAndWrite(filename1, 65536, 1, NULL);
	if (ret_long < 0)       /* ERROR ! */
		return XTVFS_ERROR;

    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Writting to file FILE12 !\n");
	ret_long = FSTests_OpenAndWrite(filename12, 1024, 64, NULL);
	if (ret_long < 0)       /* ERROR ! */
		return XTVFS_ERROR;

    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Writting to file FILE13 !\n");
	ret_long = FSTests_OpenAndWrite(filename13, 2048, 32, NULL);
	if (ret_long < 0)       /* ERROR ! */
		return XTVFS_ERROR;

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_201
  \Description: Creates several directories.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_201(void)
{
	XTVFSSTATUS fs_rc;
	char path[] = "A:\\L1_B\\L2_B_A";
	xtvfsFile handle;
	XI64 offset,result;
	int origin;
	unsigned long result_rc;

	// The pre-request of this test is that TEST-200 was running.
	// If test 200 was not running yet, we have to run it first.
	if (!Is_Test_Was_Done(test_200))
	{
		AutoMsgHandler(AUTO_PRE_RUN_MSG, test_200);
		fs_rc = Do_Test_200();
		if (fs_rc != XTVFS_SUCCEED)
			return fs_rc;
	}

	/* Set dir to A:\L1_B\L2_B_A. */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Setting directory to A:\\L1_B\\L2_B_A !\n");
	fs_rc = FSTests_SetDirectory(path);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Opening file FIL13 !\n");
	fs_rc=FSTests_OpenFile(filename13, &handle, 1025);
	if (fs_rc != XTVFS_SUCCEED)
		return XTVFS_ERROR;

	origin = 0;
	XI64SetLong(&offset, 0, 0);
     XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Seeking file FIL13 !\n");
	fs_rc = FSTests_OpenAndSeek(filename13, &offset, origin, &result);
	if(fs_rc!=XTVFS_SUCCEED)
		return fs_rc;

    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Reading file FIL13 !\n");
	result_rc = FSTests_OpenAndRead(filename13, 32768, 2, 1, NULL);
	if (result_rc < 0)			/* ERROR !!! */
		return XTVFS_ERROR;

    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Closing file FIL13 !\n");
	fs_rc=FSTests_CloseFile(filename13, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
		return fs_rc;

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_212
  \Description: Creating, renaming and removing some complex directory
  \				structure.
  \Parameters: 
	_in_	: test_proc - The script step to be tested, with range of {1..4}.
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_212(int test_proc)
{
	XTVFSSTATUS fs_rc;
	char test_str[80];

	if (test_proc == 1)
	{
		/* In the beginning, format the disk. */
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Formatting the disk !\n");
		fs_rc = FSTests_CleanDisk();
		if (fs_rc != XTVFS_SUCCEED)
			return (fs_rc);
	}

	sprintf (test_str, "Running multiple/create/rename/remove DATA file test procedure # %d !\n", test_proc);
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, test_str);
	fs_rc = FSTests_MulCreRenaRem(DATA_FILE, test_proc);

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_300
  \Description: Checks the management of the FAT when a new MPEG file is
  \				created.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_300(void)
{
	XTVFSSTATUS fs_rc;
	char path[] = "A:\\DIR2";
	xtvfsFile handle;

	/* Format the disk. */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Formatting the disk !\n");
	fs_rc = FSTests_CleanDisk();
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);

	/* Style the disk as style = 2. */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Styling the disk to 2 !\n");
	fs_rc = FSTests_Style(2);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);

	/* Set dir to A:\DIR2. */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Setting the directory to A:\\DIR2 !\n");
	fs_rc = FSTests_SetDirectory(path);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Creating file MPEG_1.STR !\n");
	fs_rc = FSTests_CreateFile(file_mpeg, MPEG_FILE, &handle);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Closing file MPEG_1.STR !\n");
	fs_rc = FSTests_CloseFile(file_mpeg, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
		return fs_rc;

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_301
  \Description: Write a 1/2 GB MPEG stream file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_301(void)
{
	XTVFSSTATUS fs_rc;
 	char path[] = "A:\\DIR2";
	xtvfsFile handle;
	xtvfsMode mode;

	// The pre-request of this test is that TEST-301 was running.
	// If test 301 was not running yet, we have to run it first.
	if (!Is_Test_Was_Done(test_300))
	{
		AutoMsgHandler(AUTO_PRE_RUN_MSG, test_300);
		fs_rc = Do_Test_300();
		if (fs_rc != XTVFS_SUCCEED)
			return fs_rc;
	}

	/* Set dir to A:\DIR2. */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Setting directory to A:\\DIR2 !\n");
	fs_rc = FSTests_SetDirectory(path);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	mode = XFS_MODE_RDWR + XFS_MODE_WRITE + XFS_MODE_TRUNCATE + XFS_MODE_VFS;
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Opening file MPEG_1.STR !\n");
	fs_rc = FSTests_OpenFile(file_mpeg, &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Write the MPEG stream file with 1/2 GB size. */
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Writting to file MPEG_1.STR !\n");
	fs_rc=FSTests_MPEGStreamWrite(file_mpeg, MB500, 0, 1, NULL);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Closing file MPEG_1.STR !\n");
	fs_rc = FSTests_CloseFile(file_mpeg,&handle);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_302
  \Description: Read an MPEG file, that was written before.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_302(void)
{
	XTVFSSTATUS fs_rc;
	char *filename = "A:\\DIR2\\MPEG_1.STR";
	xtvfsMode mode;
	xtvfsFile handle;
	XI64 offset;

	// The pre-request of this test is that TEST-301 was running.
	// If test 301 was not running yet, we have to run it first.
	if (!Is_Test_Was_Done(test_301))
	{
		AutoMsgHandler(AUTO_PRE_RUN_MSG, test_301);
		fs_rc = Do_Test_301();
		if (fs_rc != XTVFS_SUCCEED)
			return fs_rc;
	}

	/*  Read the MPEG_1.STR file in the dir2 as an MPEG file. */
	mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;

    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Opening file MPEG_1.STR !\n");
	fs_rc = FSTests_OpenFile(filename, &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	XI64SetLong(&offset, 0, 0);
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Reading file MPEG_1.STR !\n");
	fs_rc = FSTests_MPEGStreamRead(filename, &offset, MB500, NULL);
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_305
  \Description: Performing management of multiple data & MPEG files.
  \Parameters: 
	_in_   test_proc : The test number to be tested {1 .. 4}.
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_305(int test_proc)
{
	XTVFSSTATUS fs_rc;
	char test_str[100];

	if (test_proc == 1)
	{
		/* In the beginning, format the disk and style it to 2. */
	    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Formatting the disk !\n");
		fs_rc = FSTests_CleanDisk();
		if (fs_rc != XTVFS_SUCCEED)
			return (fs_rc);

	    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Styling the disk to 2 !\n");
		fs_rc = FSTests_Style(2);
		if (fs_rc != XTVFS_SUCCEED)
			return (fs_rc);
	}

	sprintf (test_str, "Running multiple/create/rename/remove MPEG file test procedure # %d !\n", test_proc);
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, test_str);
	fs_rc = FSTests_MulCreRenaRem(MPEG_FILE, test_proc);

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_600
  \Description: Creating and writing to data file while recording an 
  \				MPEG file. This is done by running 2 tasks. One is 
  \				recording the MPEG file, and the other is writing to 
  \				the DATA file.
  \				Running function : FSTests_MultipleThreads
  \				Step # : 0
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_600(void)
{
	XTVFSSTATUS fs_rc;
 
	/* In the beginning, format the disk and style it to 2. */
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Formatting the disk !\n");
	fs_rc = FSTests_CleanDisk();
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);

    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Styling the disk to 2 !\n");
	fs_rc = FSTests_Style(2);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);

	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Running multi-task #0 !\n");
	fs_rc = FSTests_MultipleThreads(0);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_601
  \Description: Starting recording an MPEG file during the recording of
  \				another MPEG file. This is done by running 2 tasks. One 
  \				task is writing on one MPEG file and the other task 
  \				write to the second one.
  \				Running function : FSTests_MultipleThreads
  \				Step # : 1
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_601(void)
{
	XTVFSSTATUS fs_rc;

	// The pre-request of this test is that TEST-600 was running.
	// If test 600 was not running yet, we have to run it first.
	if (!Is_Test_Was_Done(test_600))
	{
		AutoMsgHandler(AUTO_PRE_RUN_MSG, test_600);
		fs_rc = Do_Test_600();
		if (fs_rc != XTVFS_SUCCEED)
			return fs_rc;
	}

	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Running multi-task #1 !\n");
	fs_rc = FSTests_MultipleThreads(1);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);
 
	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_602
  \Description: Writteing to different DATA files by different tasks. One
  \				task write to one DATA file and the other task writes to 
  \				the other DATA file.
  \				Running function : FSTests_MultipleThreads
  \				Step # : 2
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_602(void)
{
	XTVFSSTATUS fs_rc;

	// The pre-request of this test is that TEST-600 was running.
	// If test 600 was not running yet, we have to run it first.
	if (!Is_Test_Was_Done(test_600) && !Is_Test_Was_Done(test_601))
	{
		AutoMsgHandler(AUTO_PRE_RUN_MSG, test_600);
		fs_rc = Do_Test_600();
		if (fs_rc != XTVFS_SUCCEED)
			return fs_rc;
	}

	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Running multi-task #2 !\n");
	fs_rc = FSTests_MultipleThreads(2);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_603
  \Description: Record (write) 2 MPEG files and read a DATA file. This is 
  \				done by 3 tasks. One task write to an MPEG file, the second
  \				task writes to the second MPEG file and the third task
  \				read 2 DATA files.
  \				Running function : FSTests_MultipleThreads
  \				Step # : 3
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_603(void)
{
	XTVFSSTATUS fs_rc;
 
	// The pre-request of this test is that TEST-602 was running.
	// If test 602 was not running yet, we have to run it first.
	if (!Is_Test_Was_Done(test_602))
	{
		AutoMsgHandler(AUTO_PRE_RUN_MSG, test_602);
		fs_rc = Do_Test_602();
		if (fs_rc != XTVFS_SUCCEED)
			return fs_rc;
	}

	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Running multi-task #3 !\n");
	fs_rc = FSTests_MultipleThreads(3);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_604
  \Description: Read an MPEG file during recording 2 MPEG files. This is 
  \				done by 3 tasks. One task write to an MPEG file, the second
  \				task writes to the other MPEG file. The third task read an
  \				MPEG file. All these operations are working simultanuosly.
  \				Running function : FSTests_MultipleThreads
  \				Step # : 4
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_604(void)
{
	XTVFSSTATUS fs_rc;
 
	// The pre-request of this test is that TEST-603 was running.
	// If test 603 was not running yet, we have to run it first.
	if (!Is_Test_Was_Done(test_603))
	{
		AutoMsgHandler(AUTO_PRE_RUN_MSG, test_603);
		fs_rc = Do_Test_603();
		if (fs_rc != XTVFS_SUCCEED)
			return fs_rc;
	}

	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Running multi-task #4 !\n");
	fs_rc = FSTests_MultipleThreads(4);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);
 
	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_605
  \Description: Performs several File-System operations during recording 
  \				an MPEG file. This is done by 2 tasks. One task creates
  \				and write to an MPEG file, while the other task performs 
  \				several File-System operations :
  \				- Create MPEG & DATA files.
  \				- Write to MPEG & DATA files.
  \				- Read from MPEG & DATA files.
  \				- Rename files.
  \				- Delete file.
  \				NOTE : In the begining the disk should be formated and 
  \					   to type #2.
  \				Running function : FSTests_MultipleThreads
  \				Step # : 5
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_605(void)
{
	XTVFSSTATUS fs_rc;

	/* In the beginning, format the disk and style it to 2. */
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Formatting the disk !\n");
	fs_rc = FSTests_CleanDisk();
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);

	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Styling the disk to 2 !\n");
	fs_rc = FSTests_Style(2);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);
  
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Running multi-task #5 !\n");
	fs_rc = FSTests_MultipleThreads(5);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Do_Test_606
  \Description: Performs several File-System operations during playback of
  \				an MPEG file. This is done by 2 tasks. One task playback
  \				(read) an MPEG file, while the other task performs 
  \				several File-System operations :
  \				- Create MPEG & DATA files.
  \				- Write to MPEG & DATA files.
  \				- Read from MPEG & DATA files.
  \				- Rename files.
  \				- Delete file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_606(void)
{
	XTVFSSTATUS fs_rc;
  
	// The pre-request of this test is that TEST-605 was running.
	// If test 605 was not running yet, we have to run it first.
	if (!Is_Test_Was_Done(test_605))
	{
		AutoMsgHandler(AUTO_PRE_RUN_MSG, test_605);
		fs_rc = Do_Test_605();
		if (fs_rc != XTVFS_SUCCEED)
			return fs_rc;
	}

	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Running multi-task #6 !\n");
	fs_rc = FSTests_MultipleThreads(6);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);
 
	return fs_rc;
}
/*----------------------------------------------------------------------------*\
  \Function Do_Test_700
  \Description: Performs several File-System API with data file and folders
  \				several File-System operations :
  \				- Create  DATA files.
  \				- Write to MPEG & DATA files.
  \				- Read from MPEG & DATA files.
  \				- Rename files.
  \				- Delete file.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_700(void)
{
	XTVFSSTATUS fs_rc;
  
	
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Running multi-task #7 !\n");
	fs_rc = FSTests_MultipleThreads(20);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);
 
	return fs_rc;
}
/*----------------------------------------------------------------------------*\
  \Function Do_Test_701
  \Description: Performs 2 tasts one the write to the same device secind read from the device
  \the device can be FLASH memory, disk, external disk.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_701(void)
{
	XTVFSSTATUS fs_rc;
  
	
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Running multi-task #7 !\n");
	fs_rc = FSTests_MultipleThreads(21);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);
 
	return fs_rc;
}
/*----------------------------------------------------------------------------*\
  \Function Do_Test_702
  \Description: Performs 2 tasts one the write to the same device secind read from the device
  \the device can be FLASH memory, disk, external disk.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_702(void)
{
	XTVFSSTATUS fs_rc;
  
	
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Running multi-task #7 !\n");
	fs_rc = FSTests_MultipleThreads(22);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);
 
	return fs_rc;
}
/*----------------------------------------------------------------------------*\
  \Function Do_Test_703
  \Description: Performs 3 tasts one the write to the same device secind read from the device
  \the device can be FLASH memory, disk, external disk.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Do_Test_703(void)
{
	XTVFSSTATUS fs_rc;
  
	
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Running multi-task #7 !\n");
	fs_rc = FSTests_MultipleThreads(23);
	if (fs_rc != XTVFS_SUCCEED)
		return (fs_rc);
 
	return fs_rc;
}
/****************************************************************************************
								Internal Functions

							Format : Check_Test_XXX

						  List of all the Checks Tests. Each function
						  contains the check of result of the test.
  ***************************************************************************************/

/*----------------------------------------------------------------------------*\
  \Function Check_Test_200
  \Description: Creates several directories.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_200(void)
{
	XTVFSSTATUS fs_rc;
	XI64 offset,result;
	xtvfsFile handle;
	int origin;
	unsigned long result_rc;
	XTVFSFileStatus info;


	/* Step #1 :*/
	/*    Check the validity of structure as described in B1 ATP Appendix. */
	fs_rc = Check_Struct_B1();
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	/* Step #2 :*/
	/*    Check the appearance of files : FILE12 & FILE13 in right place. */
	fs_rc = FSTests_Stat("A:\\L1_B\\L2_B_A\\FILE12", &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK,"FILE12" ); /* 13702 - File not found */ 
		return XTVFS_ERROR;
	}

	fs_rc = FSTests_Stat("A:\\L1_B\\L2_B_A\\FILE13", &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK,"FILE13" ); /* 13702 - File not found */ 
		return XTVFS_ERROR;
	}

	/* Step #3 :*/
	/*    Check that the content of the files : FILE1, FILE12 & FILE13 is valid. */
	XI64SetLong(&offset, 0, 0);
	origin = 0;

	fs_rc = FSTests_SetDirectory("A:\\L1_B\\L2_B_A");
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK,"L2_B_A" ); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	/* Handle FILE1 !!! */
	fs_rc = FSTests_OpenAndSeek(filename1, &offset, origin, &result);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_02_IN_ERROR_BLOCK,"FILE1" ); /* 13703 - err seek file */ 
		return fs_rc;
	}

	result_rc = FSTests_OpenAndRead(filename1, 65536, 1, 1, NULL);
	if (result_rc < 0)			/* ERROR !!! */
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK,"FILE1" ); /* 13704 - err read file */ 
		return XTVFS_ERROR;
	}

	fs_rc=FSTests_CloseFile(filename1,&handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK,"FILE1" ); /* 13705 - err close file */ 
		return fs_rc;
	}

	/* Handle FILE12 !!! */
	fs_rc = FSTests_OpenAndSeek(filename12, &offset, origin, &result);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_02_IN_ERROR_BLOCK,"FILE12" ); /* 13703 - err seek file */ 
		return fs_rc;
	}

	result_rc = FSTests_OpenAndRead(filename12, 65536, 1, 1, NULL);
	if (result_rc < 0)			/* ERROR !!! */
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK,"FILE12" ); /* 13704 - err read file */ 
		return XTVFS_ERROR;
	}

	fs_rc=FSTests_CloseFile(filename12,&handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK,"FILE12" ); /* 13705 - err close file */ 
		return fs_rc;
	}

	/* Handle FILE13 !!! */
	fs_rc = FSTests_OpenAndSeek(filename13, &offset, origin, &result);
	if(fs_rc != XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_02_IN_ERROR_BLOCK,"FILE13" ); /* 13703 - err seek file */ 
		return fs_rc;
	}

	result_rc = FSTests_OpenAndRead(filename13, 65536, 1, 1, NULL);
	if (result_rc < 0)			/* ERROR !!! */
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK,"FILE13" ); /* 13704 - err read file */ 
		return XTVFS_ERROR;
	}

	fs_rc=FSTests_CloseFile(filename13,&handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK,"FILE13" ); /* 13705 - err close file */ 
		return fs_rc;
	}


	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_201
  \Description: Check the result of test 201 with following steps :
  \				- Checks the validity & existance of A:\L1_B\L2_B_A directory
  \				- Checks that the structure of the dir above is valid and all
  \				  expected files exist under this directory.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_201(void)
{
	char path1[] = "A:\\L1_B\\L2_B_A";
	XTVFSSTATUS fs_rc;
	XTVFSFileStatus info;

	/* Set dir to A:\L1_B\L2_B_A. */
	fs_rc = FSTests_SetDirectory(path1);
	if (fs_rc != XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, path1); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	/*  Check the appearance of files : FILE1, FILE12 & FILE13 in the dir. */

	fs_rc = FSTests_Stat(filename1, &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK,"FILE1" ); /* 13702 - File not found */ 
		return fs_rc;
	}

	fs_rc = FSTests_Stat(filename12, &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK,"FILE12" ); /* 13702 - File not found */ 
		return fs_rc;
	}

	fs_rc = FSTests_Stat(filename13, &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK,"FILE13" ); /* 13702 - File not found */ 
		return fs_rc;
	}

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_212
  \Description: Checks the result of each of the 4 steps run in the test-212.
  \Parameters: 
	_in_	: test_step - The number of test that should be checked.
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_212(int test_step)
{
	XTVFSSTATUS fs_rc = XTVFS_SUCCEED;

	switch (test_step)
	{
		case 1:
			/* Check the validity of structure as described in B2 ATP Appendix. */
			fs_rc = Check_Struct_B2();
			break;

		case 2:
			/* Check the validity of structure as described in B3 ATP Appendix. */
			fs_rc = Check_Struct_B3();
			break;

		case 3:
			/* Check the validity of structure as described in B4 ATP Appendix. */
			fs_rc = Check_Struct_B4();
			break;

		case 4:
			/* Check the validity of structure as described in B5 ATP Appendix. */
			fs_rc = Check_Struct_B5();
			break;

	} /* Switch !!! */

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_300
  \Description: Checks the management of the FAT when a new MPEG file
  \				is created.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_300(void)
{
	XTVFSSTATUS fs_rc;
	xtvfsStatusObject statobj;
	xtvfsMode mode;
	xtvfsFile handle;

	/* Check validity of the B2 structure. */
	fs_rc = Check_Struct_B2();
	if(fs_rc!=XTVFS_SUCCEED)
		return fs_rc;

	/*  Check the validity of MPEG_1.STR in the dir2 as an MPEG file. */
	mode = XFS_MODE_RDWR + XFS_MODE_VFS;

	fs_rc=FSTests_OpenFile("A:\\DIR2\\MPEG_1.STR", &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, "MPEG_1.STR"); /* 13709 - err during open */ 
		return fs_rc;
	}

	/*  Check the appearance of file : MPEG_1 in the dir2. Also,
		it checks that there is no more files in this dir.        */
	/* Should get the '.' dir. */
	fs_rc = FSTests_GFirst(&statobj ,"A:\\DIR2\\*.*");
	if(fs_rc!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_05_IN_ERROR_BLOCK, "A:\\DIR2\\*.*"); /* 13706 - err GFirst func */ 
		return fs_rc;
	}

	/* Should get the '..' dir. */
	fs_rc = FSTests_GNext(&statobj);
	if(fs_rc!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_06_IN_ERROR_BLOCK, statobj.filename); /* 13707 - err GNext func */ 
		return fs_rc;
	}

	/* Should get the MPEG_1.STR file. */
	fs_rc = FSTests_GNext(&statobj);
	if(fs_rc!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_06_IN_ERROR_BLOCK, statobj.filename); /* 13707 - err GNext func */ 
		return fs_rc;
	}
	else
	{
		/* If the filename is not the expected, ERROR ! */
		if(strcmp(statobj.filename, "MPEG_1.STR"))
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_07_IN_ERROR_BLOCK, statobj.filename); /* 13708 - err unexpected file */ 
			return XTVFS_ERROR;
		}
	}

	/* Should get the MPEG_1.EXT file. */
	fs_rc = FSTests_GNext(&statobj);
	if(fs_rc!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_06_IN_ERROR_BLOCK, statobj.filename); /* 13707 - err GNext func */ 
		return fs_rc;
	}
	else
	{
		/* If the filename is not the expected, ERROR ! */
		if(strcmp(statobj.filename, "MPEG_1.EXT"))
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_07_IN_ERROR_BLOCK, statobj.filename); /* 13708 - err unexpected file */ 
			return XTVFS_ERROR;
		}
	}

	/* The next call to FSTests_GNext should return ERROR. If it 
	   succeed, there is more files in the dir. ERROR !!! */
	fs_rc = FSTests_GNext(&statobj);
	if(fs_rc == XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_07_IN_ERROR_BLOCK, statobj.filename); /* 13708 - err unexpected file */ 
		return XTVFS_ERROR;
	}

	fs_rc = FSTests_CloseFile("A:\\DIR2\\MPEG_1.STR",&handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK,"MPEG_1.STR" ); /* 13705 - err close file */ 
		return fs_rc;
	}

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_301
  \Description: Checks the management of the FAT when a new MPEG file 
  \				is written.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_301(void)
{
	XTVFSSTATUS fs_rc;
	char *filename = "A:\\DIR2\\MPEG_1.STR";
	char size_c[20];
	long size1;
	unsigned long size2;
	xtvfsMode mode;
	xtvfsFile handle;
	XTVFSFileStatus info;
	XI64 offset;

	/* Check that the root dir A:\ exist. */
	fs_rc = FSTests_SetDirectory("A:\\");
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, "A:\\"); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	/* Check validity of the B2 structure : A:\DIR1, A:\DIR2, ... */
	fs_rc = Check_Struct_B2();
	if(fs_rc!=XTVFS_SUCCEED)
		return fs_rc;

	/*  Check the validity of MPEG_1.STR in the dir2 as an MPEG file. */
	mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;

	fs_rc = FSTests_OpenFile(filename, &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, filename); /* 13709 - err during open */ 
		return fs_rc;
	}

	XI64SetLong(&offset, 0, 0);
	fs_rc = FSTests_MPEGStreamRead(filename, &offset, MB500, NULL);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, filename); /* 13704 - err read file */ 
		return fs_rc;
	}

	fs_rc=FSTests_Stat(filename, &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, filename); /* 13702 - File not found */ 
		return fs_rc;
	}

	/* If the file size is not 1/2 GB, ERROR !!!*/
	XI64GetLong(&info.st_size,&size1,&size2);
	if (size2 != MB500)
	{
		sprintf(size_c, "%ld", size2);
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, size_c); /* 13710 - File size invalid */ 
		return XTVFS_ERROR;
	}

	fs_rc = FSTests_CloseFile(filename, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, filename); /* 13705 - err close file */ 
		return fs_rc;
	}

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_302
  \Description: Checks that the time of the read was less than 30 minutes.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_302(long diff_time)
{
	long diff_seconds;
	char diff_c[20];

	/* If the difference time is negative, ERROR !!! */
	if (diff_time < 0)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_10_IN_ERROR_BLOCK, ""); /* 13711 - Invalid time read */ 
		return XTVFS_ERROR;
	}
		
	/* If the time of the read operation is greater than 30 seconds, ERROR !!! */
	/* The time differences is the diff_time divided to ticks per 1 second.    */
	if ((diff_time / X_NDS_OS_Time_Tick_Per_Sec()) > MAX_VALID_TIME)
	{
		diff_seconds = diff_time / X_NDS_OS_Time_Tick_Per_Sec();
		sprintf (diff_c, "%ld", diff_seconds);
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_10_IN_ERROR_BLOCK, diff_c); /* 13711 - Invalid time read */ 
		return XTVFS_ERROR;
	}

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_305
  \Description: Creates several directories.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_305(int test_step)
{
	XTVFSSTATUS fs_rc = XTVFS_SUCCEED;

	switch (test_step)
	{
		case 1:
			/* Check the validity of test 305 / Step #1. */
			fs_rc = Check_Test_305_1();
			break;

		case 2:
			/* Check the validity of test 305 / Step #2. */
			fs_rc = Check_Test_305_2();
			break;

		case 3:
			/* Check the validity of test 305 / Step #3. */
			fs_rc = Check_Test_305_3();
			break;

		case 4:
			/* Check the validity of test 305 / Step #4. */
			fs_rc = Check_Test_305_4();
			break;

	} /* Switch !!! */

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_600
  \Description: Checks the following :
  \				- Existance of MPEG & DATA files.
  \				- The validity of the their size.
  \				- The validity of directory structure.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_600(void)
{
	XTVFSSTATUS fs_rc;
    char MPEG_Name[ ] = "VF1.STR";
    char DATA_Name[ ] = "DF1";
	char path[50];
	long size1;
	unsigned long size2;
 	XTVFSFileStatus info;

   /* The MPEG file !!! */
	fs_rc = FSTests_SetDirectory("A:\\DIR1");
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, "DIR1"); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	fs_rc=FSTests_Stat(MPEG_Name, &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, MPEG_Name); /* 13702 - File not found */ 
		return fs_rc;
	}

	/* If the file size is not 1 GB, ERROR !!!*/
	XI64GetLong(&info.st_size, &size1, &size2);
	if (size2 != GB1)
	{
		sprintf(path, "%ld", size2);
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 13710 - File size invalid */ 
		return XTVFS_ERROR;
	}


   /* The DATA file !!! */
	fs_rc = FSTests_SetDirectory("A:\\DIR2");
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, "DIR2"); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	fs_rc=FSTests_Stat(DATA_Name, &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, DATA_Name); /* 13702 - File not found */ 
		return fs_rc;
	}

	/* If the file size is not 800 KB (8 * 100), ERROR !!!*/
	XI64GetLong(&info.st_size, &size1, &size2);
	if (size2 != (ADATASIZE*100))
	{
		sprintf(path, "%ld", size2);
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 13710 - File size invalid */ 
		return XTVFS_ERROR;
	}

	/* Check validity of directory structure !!! */
	fs_rc = Check_Struct_Style2();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_601
  \Description: Checks the following:
  \				- The existance of 2 MPEG files.
  \				- The validity of content of the 2 MPEG files.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_601(void)
{
	XTVFSSTATUS fs_rc;
    char MPEG_Name1[ ] = "VF2.STR";
    char MPEG_Name2[ ] = "VF3.STR";
	xtvfsMode mode;
	xtvfsFile handle;
	XI64 offset;

	fs_rc = FSTests_SetDirectory("A:\\DIR1");
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK,"DIR1" ); /* 13701 - err set CWD */ 
		return fs_rc;
	}

   /* The first MPEG file !!! */
	/*  Check the validity of VF2.STR in the dir1 as an MPEG file. */
	mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;

	fs_rc = FSTests_OpenFile(MPEG_Name1, &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, MPEG_Name1); /* 13709 - err during open */ 
		return fs_rc;
	}

	XI64SetLong(&offset, 0, 0);
	fs_rc = FSTests_MPEGStreamRead(MPEG_Name1, &offset, GB1, NULL);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, MPEG_Name1); /* 13704 - err read file */ 
		return fs_rc;
	}

    fs_rc = FSTests_CloseFile(MPEG_Name1, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, MPEG_Name1); /* 13705 - err close file */ 
		return fs_rc;
	}

   /* The second MPEG file !!! */
	/*  Check the validity of VF3.STR in the dir1 as an MPEG file. */
	fs_rc = FSTests_OpenFile(MPEG_Name2, &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, MPEG_Name2); /* 13709 - err during open */ 
		return fs_rc;
	}

	XI64SetLong(&offset, 0, 0);
	fs_rc = FSTests_MPEGStreamRead(MPEG_Name2, &offset, GB1, NULL);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, MPEG_Name2); /* 13704 - err read file */ 
		return fs_rc;
	}


    fs_rc = FSTests_CloseFile(MPEG_Name2, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, MPEG_Name2); /* 13705 - err close file */ 
		return fs_rc;
	}

	/* Check validity of directory structure !!! */
	fs_rc = Check_Struct_Style2();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_602
  \Description: Checks the following :
  \				- The existance of the 2 DATA files.
  \				- The validity of the content the 2 DATA files.
  \				- The validity of the directory structure.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_602(void)
{
	XTVFSSTATUS fs_rc;
	int i;
	XI64 offset,result;
	xtvfsFile handle;
    char DATA_Name1[ ] = "DF2";
    char DATA_Name2[ ] = "DF3";
	unsigned long result_rc;
	int origin;
	int i_rec = 0;

	fs_rc = FSTests_SetDirectory("A:\\DIR2");
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, "DIR2"); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	/* Handle first DATA file, "DF2" !!! */
	origin = 0;
	XI64SetLong(&offset, 0, 0);
	fs_rc = FSTests_OpenAndSeek(DATA_Name1, &offset, origin, &result);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_02_IN_ERROR_BLOCK, DATA_Name1); /* 13703 - err seek file */ 
		return fs_rc;
	}

	for(i=0; i<10000; i++)
	{
		if (++i_rec >= 500) 
		{
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "*** Reading file DF2 ***");
			i_rec = 0;
		}
		result_rc = FSTests_OpenAndRead(DATA_Name1, ADATASIZE, 1, 1, NULL);
		if (result_rc < 0)			/* ERROR !!! */
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK,DATA_Name1 ); /* 13704 - err read file */ 
			return XTVFS_ERROR;
		}

		/* Check the FS Auto STOP flag. Return back if stopped by the user. */
		if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		{
			fs_rc=FSTests_CloseFile(DATA_Name1, &handle);
			return fs_rc;
		}

	}

	fs_rc=FSTests_CloseFile(DATA_Name1, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, DATA_Name1); /* 13705 - err close file */ 
		return fs_rc;
	}

	/* Handle second DATA file, "DF3" !!! */
	origin = 0;
	XI64SetLong(&offset, 0, 0);
	fs_rc = FSTests_OpenAndSeek(DATA_Name2, &offset, origin, &result);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_02_IN_ERROR_BLOCK, DATA_Name2); /* 13703 - err seek file */ 
		return fs_rc;
	}

	for(i=0; i<10000; i++)
	{
		if (++i_rec >= 500) 
		{
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "*** Reading file DF3 ***");
			i_rec = 0;
		}
		result_rc = FSTests_OpenAndRead(DATA_Name2, ADATASIZE, 1, 1, NULL);
		if (result_rc < 0)			/* ERROR !!! */
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, DATA_Name2); /* 13704 - err read file */ 
			return XTVFS_ERROR;
		}

		/* Check the FS Auto STOP flag. Return back if stopped by the user. */
		if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
		{
			fs_rc=FSTests_CloseFile(DATA_Name2, &handle);
			return fs_rc;
		}

	}

	fs_rc=FSTests_CloseFile(DATA_Name2, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, DATA_Name2); /* 13705 - err close file */ 
		return fs_rc;
	}

	/* Check validity of directory structure !!! */
	fs_rc = Check_Struct_Style2();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_603
  \Description: Checks the following :
  \				- The existance of the 2 MPEG files.
  \				- The validity of the content the 2 MPEG files.
  \				- The existance of the 2 DATA files.
  \				- The validity of the content the 2 DATA files.
  \				- The validity of the directory structure.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_603(void)
{
	XTVFSSTATUS fs_rc;
    char MPEG_Name1[ ] = "VF4.STR";
    char MPEG_Name2[ ] = "VF5.STR";
	xtvfsMode mode;
	xtvfsFile handle;
	XI64 offset;

	fs_rc = FSTests_SetDirectory("A:\\DIR3");
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, "DIR3"); /* 13701 - err set CWD */ 
		return fs_rc;
	}

   /* The first MPEG file !!! */
	/*  Check the validity of VF4.STR in the dir3 as an MPEG file. */
	mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;

	fs_rc = FSTests_OpenFile(MPEG_Name1, &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, MPEG_Name1); /* 13709 - err during open */ 
		return fs_rc;
	}

	XI64SetLong(&offset, 0, 0);
	fs_rc = FSTests_MPEGStreamRead(MPEG_Name1, &offset, GB1, NULL);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, MPEG_Name1); /* 13704 - err read file */ 
		return fs_rc;
	}


    fs_rc = FSTests_CloseFile(MPEG_Name1, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, MPEG_Name1); /* 13705 - err close file */ 
		return fs_rc;
	}

   /* The second MPEG file !!! */
	/*  Check the validity of VF5.STR in the dir3 as an MPEG file. */
	fs_rc = FSTests_OpenFile(MPEG_Name2, &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, MPEG_Name2); /* 13709 - err during open */ 
		return fs_rc;
	}

	XI64SetLong(&offset, 0, 0);
	fs_rc = FSTests_MPEGStreamRead(MPEG_Name2, &offset, GB1, NULL);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, MPEG_Name2); /* 13704 - err read file */ 
		return fs_rc;
	}


    fs_rc = FSTests_CloseFile(MPEG_Name2, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, MPEG_Name2); /* 13705 - err close file */ 
		return fs_rc;
	}

	/* The last check of this tests is similar to the check of test-602. */
	fs_rc = Check_Test_602();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_604
  \Description: Checks the following :
  \				- The existance of the 2 MPEG files.
  \				- The validity of the content the 3 MPEG files.
  \				- The validity of the directory structure.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_604(void)
{
	XTVFSSTATUS fs_rc;
    char MPEG_Name1[ ] = "VF4.STR";
    char MPEG_Name2[ ] = "VF6.STR";
    char MPEG_Name3[ ] = "VF7.STR";
	xtvfsMode mode;
	xtvfsFile handle;
	XI64 offset;

	fs_rc = FSTests_SetDirectory("A:\\DIR3");
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, "DIR3"); /* 13701 - err set CWD */ 
		return fs_rc;
	}

   /* The first MPEG file !!! */
	/*  Check the validity of VF4.STR in the dir3 as an MPEG file. */
	mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;

	fs_rc = FSTests_OpenFile(MPEG_Name1, &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, MPEG_Name1); /* 13709 - err during open */ 
		return fs_rc;
	}

	XI64SetLong(&offset, 0, 0);
	fs_rc = FSTests_MPEGStreamRead(MPEG_Name1, &offset, GB1, NULL);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, MPEG_Name1); /* 13704 - err read file */ 
		return fs_rc;
	}


    fs_rc = FSTests_CloseFile(MPEG_Name1, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, MPEG_Name1); /* 13705 - err close file */ 
		return fs_rc;
	}

   /* The second MPEG file !!! */
	/*  Check the validity of VF6.STR in the dir3 as an MPEG file. */
	fs_rc = FSTests_OpenFile(MPEG_Name2, &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, MPEG_Name2); /* 13709 - err during open */ 
		return fs_rc;
	}

	XI64SetLong(&offset, 0, 0);
	fs_rc = FSTests_MPEGStreamRead(MPEG_Name2, &offset, GB1, NULL);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, MPEG_Name2); /* 13704 - err read file */ 
		return fs_rc;
	}


    fs_rc = FSTests_CloseFile(MPEG_Name2, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, MPEG_Name2); /* 13705 - err close file */ 
		return fs_rc;
	}

   /* The third MPEG file !!! */
	/*  Check the validity of VF7.STR in the dir3 as an MPEG file. */
	fs_rc = FSTests_OpenFile(MPEG_Name3, &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, MPEG_Name3); /* 13709 - err during open */ 
		return fs_rc;
	}

	XI64SetLong(&offset, 0, 0);
	fs_rc = FSTests_MPEGStreamRead(MPEG_Name3, &offset, GB1, NULL);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, MPEG_Name3); /* 13704 - err read file */ 
		return fs_rc;
	}


    fs_rc = FSTests_CloseFile(MPEG_Name3, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, MPEG_Name3); /* 13705 - err close file */ 
		return fs_rc;
	}

	/* Check validity of directory structure !!! */
	fs_rc = Check_Struct_Style2();

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_605
  \Description: Checks the following :
  \				- The existance of the MPEG & DATA files in each directory
  \					(except VF11.STR in DIR1).
  \				- The validity of content of all MPEG & DATA files.
  \				- The validity of size of all MPEG & DATA files.
  \				- The validity of directory structure.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_605(void)
{
	XTVFSSTATUS fs_rc;
	char path[50];
	int i,j;
	xtvfsMode mode;
	xtvfsFile handle;
	XI64 offset,result;
	unsigned long result_rc;
	long size1;
	unsigned long size2;
	XTVFSFileStatus info;
	char pr_out[80];

	/* Check validity of directory structure !!! */
	fs_rc = Check_Struct_Style2();
	if (fs_rc != XTVFS_SUCCEED)
		return fs_rc;

	for (j=1; j<6; j=j+1)
	{
		/* Check the FS Auto STOP flag. Return back if stopped by the user. */
		if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
			return fs_rc;

		sprintf(path,"A:\\DIR%c",(char)(48+j));
		fs_rc = FSTests_SetDirectory(path);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 13701 - err set CWD */ 
			return fs_rc;
		}

	    /* The MPEG file !!! */
		/*  Check the validity of VF1*.STR in the dir* as an MPEG file. */
		mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;

		/* Don't check the VF11.STR it was deleted by second task. */
		if (j != 1)
		{
			sprintf(path, "VF1%c.STR", (char)(48+j));
			fs_rc = FSTests_OpenFile(path, &handle, mode);
			if (fs_rc != XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, path); /* 13709 - err during open */ 
				return fs_rc;
			}

			XI64SetLong(&offset, 0, 0);
			fs_rc = FSTests_MPEGStreamRead(path, &offset, ALLOCATION_UNIT/*MB1*/, NULL);
			if (fs_rc != XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, path); /* 13704 - err read file */ 
				return fs_rc;
			}


			fs_rc = FSTests_CloseFile(path, &handle);
			if(fs_rc!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, path); /* 13705 - err close file */ 
				return fs_rc;
			}

			/* Check that the size of MPEG file is correct. */
			fs_rc = FSTests_Stat(path, &info);
			if (fs_rc != XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
				return fs_rc;
			}

			/* If the file size is not 1 MB, ERROR !!!*/
			XI64GetLong(&info.st_size, &size1, &size2);
			if (size2 != ALLOCATION_UNIT)
			{
				sprintf(path, "%ld", size2);
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 13710 - File size invalid */ 
				return XTVFS_ERROR;
			}
		} /* if(j != 1) */

		/* Check the FS Auto STOP flag. Return back if stopped by the user. */
		if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
			return fs_rc;

	    /* The first DATA file !!! */
		/*  Check the validity of DF* in the dir* as a DATA file. */
		mode = XFS_MODE_RDWR | XFS_MODE_READ;

		sprintf(path, "DF%c", (char)(48+j));
		fs_rc = FSTests_OpenFile(path, &handle, mode);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, path); /* 13709 - err during open */ 
			return fs_rc;
		}

		XI64SetLong(&offset, 0, 0);
		fs_rc = FSTests_OpenAndSeek(path,&offset,0,&result);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_02_IN_ERROR_BLOCK, path); /* 13703 - err seek file */ 
			return fs_rc;
		}

		sprintf(pr_out, "*** Reading DATA file %s ***", path);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, pr_out);

		for(i=0; i<100; i++)
		{
			result_rc = FSTests_OpenAndRead(path, ADATASIZE, 1, 1, NULL);
			if (result_rc < 0)			/* ERROR !!! */
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, path); /* 13704 - err read file */ 
				return XTVFS_ERROR;
			}
		}

		fs_rc = FSTests_CloseFile(path, &handle);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, path); /* 13705 - err close file */ 
			return fs_rc;
		}

		/* Check that the size of first DATA file is correct. */
		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
			return fs_rc;
		}

		/* If the file size is not 800 KB, ERROR !!!*/
		XI64GetLong(&info.st_size, &size1, &size2);
		if (size2 != (100*ADATASIZE))
		{
			sprintf(path, "%ld", size2);
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 13710 - File size invalid */ 
			return XTVFS_ERROR;
		}

	    /* The second DATA file !!! */
		/*  Check the validity of DF1* in the dir* as an DATA file. */
		mode = XFS_MODE_RDWR | XFS_MODE_READ;

		sprintf(path, "DF1%c", (char)(48+j));
		fs_rc = FSTests_OpenFile(path, &handle, mode);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, path); /* 13709 - err during open */ 
			return fs_rc;
		}

		XI64SetLong(&offset, 0, 0);
		fs_rc = FSTests_OpenAndSeek(path,&offset,0,&result);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_02_IN_ERROR_BLOCK, path); /* 13703 - err seek file */ 
			return fs_rc;
		}

		sprintf(pr_out, "*** Reading DATA file %s ***", path);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, pr_out);

		for(i=0; i<100; i++)
		{
			result_rc = FSTests_OpenAndRead(path, ADATASIZE, 1, 1, NULL);
			if (result_rc < 0)			/* ERROR !!! */
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, path); /* 13704 - err read file */ 
				return XTVFS_ERROR;
			}
		}

		fs_rc = FSTests_CloseFile(path, &handle);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, path); /* 13705 - err close file */ 
			return fs_rc;
		}

		/* Check that the size of second DATA file is correct. */
		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
			return fs_rc;
		}

		/* If the file size is not 800 KB, ERROR !!!*/
		XI64GetLong(&info.st_size, &size1, &size2);
		if (size2 != (100*ADATASIZE))
		{
			sprintf(path, "%ld", size2);
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 13710 - File size invalid */ 
			return XTVFS_ERROR;
		}
	} /* for (j=1, ...) */

	/* Check the VF2K.STR MPEG file. */
	fs_rc = FSTests_SetDirectory("A:\\DIR2000");
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, "DIR2000"); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;

	sprintf(path, "VF2K.STR");
	fs_rc = FSTests_OpenFile(path, &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, path); /* 13709 - err during open */ 
		return fs_rc;
	}

	XI64SetLong(&offset, 0, 0);
	fs_rc = FSTests_MPEGStreamRead(path, &offset, GB2, NULL);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, path); /* 13704 - err read file */ 
		return fs_rc;
	}


	fs_rc = FSTests_CloseFile(path, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, path); /* 13705 - err close file */ 
		return fs_rc;
	}

	/* Check that the size of MPEG file is correct. */
	fs_rc = FSTests_Stat(path, &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
		return fs_rc;
	}

	/* If the file size is not GB2, ERROR !!!*/
	XI64GetLong(&info.st_size, &size1, &size2);
	if (size2 != GB2)
	{
		sprintf(path, "%ld", size2);
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 13710 - File size invalid */ 
		return XTVFS_ERROR;
	}

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_606
  \Description: Checks the following :
  \				- The directories A:\DIRi don't exist.
  \				- The directories A:\DIR5i exist.
  \				- . . .
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_606(void)
{
	XTVFSSTATUS fs_rc;
	char path[50];
	int j,i;
	xtvfsMode mode;
	xtvfsFile handle;
	XI64 offset,result;
	unsigned long result_rc;
	long size1;
	unsigned long size2;
 	XTVFSFileStatus info;
	char pr_out[80];

	for (j=1; j<6; j=j+1)
	{
		/* Check the FS Auto STOP flag. Return back if stopped by the user. */
		if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
			return XTVFS_SUCCEED;

		/* If the DIRi directories exist, ERROR !!! */
		/* These directories have been deleted !!!  */
		sprintf(path,"A:\\DIR%c",(char)(48+j));
		fs_rc = FSTests_SetDirectory(path);
		if(fs_rc==XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_07_IN_ERROR_BLOCK, path); /* 13708 - err unexpected dir */ 
			return XTVFS_ERROR;
		}

		/* Set dirctory to DIR5i !!! */
		sprintf(path,"A:\\DIR5%c",(char)(48+j));
		fs_rc = FSTests_SetDirectory(path);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 13701 - err set CWD */ 
			return fs_rc;
		}

	    /* The MPEG file !!! */
		/*  Check the validity of VF1*.STR in the dir* as an MPEG file. */
		mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;

		/* Check that VF61.STR it deleted. */
        if (j == 1)
		{
			/* If VF61 exists , ERROR !!! */
			sprintf(path, "VF6%c.STR", (char)(48+j));

			fs_rc = FSTests_Stat(path, &info);
			if (fs_rc == XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_07_IN_ERROR_BLOCK, path); /* 13708 - err unexpected file */ 
				return XTVFS_ERROR;
			}
		}
		else /* j != 1 */
		{
			sprintf(path, "VF6%c.STR", (char)(48+j));
			fs_rc = FSTests_OpenFile(path, &handle, mode);
			if (fs_rc != XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, path); /* 13709 - err during open */ 
				return fs_rc;
			}

			XI64SetLong(&offset, 0, 0);
			fs_rc = FSTests_MPEGStreamRead(path, &offset, ALLOCATION_UNIT/*MB1*/, NULL);
			if (fs_rc != XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, path); /* 13704 - err read file */ 
				return fs_rc;
			}

			fs_rc = FSTests_CloseFile(path, &handle);
			if(fs_rc!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, path); /* 13705 - err close file */ 
				return fs_rc;
			}

			/* Check that the size of MPEG file is correct. */
			fs_rc = FSTests_Stat(path, &info);
			if (fs_rc != XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
				return fs_rc;
			}

			/* If the file size is not 1 MB, ERROR !!!*/
			XI64GetLong(&info.st_size, &size1, &size2);
			if (size2 != ALLOCATION_UNIT)
			{
				sprintf(path, "%ld", size2);
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 13710 - File size invalid */ 
				return XTVFS_ERROR;
			}
		} /* if(j == 1) */

		/* Check the FS Auto STOP flag. Return back if stopped by the user. */
		if ((Stop_Tests = get_FS_Auto_STOP_flag()) == XTRUE) 
			return XTVFS_SUCCEED;

	    /* The first DATA file !!! */
		/*  Check the validity of DF5* in the dir* as a DATA file. */
		mode = XFS_MODE_RDWR | XFS_MODE_READ;

		sprintf(path, "DF5%c", (char)(48+j));
		fs_rc = FSTests_OpenFile(path, &handle, mode);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, path); /* 13709 - err during open */ 
			return fs_rc;
		}

		XI64SetLong(&offset, 0, 0);
		fs_rc = FSTests_OpenAndSeek(path,&offset,0,&result);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_02_IN_ERROR_BLOCK, path); /* 13703 - err seek file */ 
			return fs_rc;
		}

		sprintf(pr_out, "*** Reading DATA file %s ***", path);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, pr_out);

		for(i=0; i<100; i++)
		{
			result_rc = FSTests_OpenAndRead(path, ADATASIZE, 1, 1, NULL);
			if (result_rc < 0)			/* ERROR !!! */
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, path); /* 13704 - err read file */ 
				return XTVFS_ERROR;
			}
		} /* for (...) */

		fs_rc = FSTests_CloseFile(path, &handle);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, path); /* 13705 - err close file */ 
			return fs_rc;
		}

		/* Check that the size of first DATA file is correct. */
		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
			return fs_rc;
		}

		/* If the file size is not 800 KB, ERROR !!!*/
		XI64GetLong(&info.st_size, &size1, &size2);
		if (size2 != (100*ADATASIZE))
		{
			sprintf(path, "%ld", size2);
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 13710 - File size invalid */ 
			return XTVFS_ERROR;
		}

		/* The second DATA file !!! */
		/*  Check the validity of DF6* in the dir* as a DATA file. */
		mode = XFS_MODE_RDWR | XFS_MODE_READ;

		sprintf(path, "DF6%c", (char)(48+j));
		fs_rc = FSTests_OpenFile(path, &handle, mode);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, path); /* 13709 - err during open */ 
			return fs_rc;
		}

		XI64SetLong(&offset, 0, 0);
		fs_rc = FSTests_OpenAndSeek(path,&offset,0,&result);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_02_IN_ERROR_BLOCK, path); /* 13703 - err seek file */ 
			return fs_rc;
		}

		sprintf(pr_out, "*** Reading DATA file %s ***", path);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, pr_out);

		for(i=0; i<100; i++)
		{
			result_rc = FSTests_OpenAndRead(path, ADATASIZE, 1, 1, NULL);
			if (result_rc < 0)			/* ERROR !!! */
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, path); /* 13704 - err read file */ 
				return XTVFS_ERROR;
			}
		} /* for (...) */

		fs_rc = FSTests_CloseFile(path, &handle);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, path); /* 13705 - err close file */ 
			return fs_rc;
		}

		/* Check that the size of second DATA file is correct. */
		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
			return fs_rc;
		}

		/* If the file size is not 800 KB, ERROR !!!*/
		XI64GetLong(&info.st_size, &size1, &size2);
		if (size2 != (100*ADATASIZE))
		{
			sprintf(path, "%ld", size2);
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 13710 - File size invalid */ 
			return XTVFS_ERROR;
		}
	} /* for j=1, ... */

	/* Check the VF2K.STR MPEG file. */
	fs_rc = FSTests_SetDirectory("A:\\DIR2000");
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, "DIR2000"); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;

	sprintf(path, "VF2K.STR");
	fs_rc = FSTests_OpenFile(path, &handle, mode);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, path); /* 13709 - err during open */ 
		return fs_rc;
	}

	XI64SetLong(&offset, 0, 0);
	fs_rc = FSTests_MPEGStreamRead(path, &offset, GB2, NULL);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, path); /* 13704 - err read file */ 
		return fs_rc;
	}

	fs_rc = FSTests_CloseFile(path, &handle);
	if(fs_rc!=XTVFS_SUCCEED)
	{
        FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, path); /* 13705 - err close file */ 
		return fs_rc;
	}

	/* Check that the size of MPEG file is correct. */
	fs_rc = FSTests_Stat(path, &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
		return fs_rc;
	}

	/* If the file size is not GB2, ERROR !!!*/
	XI64GetLong(&info.st_size, &size1, &size2);
	if (size2 != GB2)
	{
		sprintf(path, "%ld", size2);
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 13710 - File size invalid */ 
		return XTVFS_ERROR;
	}

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Struct_B1
  \Description: Checks the validity of structure B1 from ATP appen B.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Struct_B1(void)
{
	XTVFSSTATUS fs_rc;
	XTVFSFileStatus info;


	/* Check the existance of all the tree directories as described in B1. */
	fs_rc=FSTests_SetDirectory("A:\\L1_A\\L2_A_A\\L3_A_A_A");
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK,"L3_A_A_A" ); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	fs_rc=FSTests_SetDirectory("A:\\L1_A\\L2_A_A\\L3_A_A_B");
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK,"L3_A_A_B" ); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	fs_rc=FSTests_SetDirectory("A:\\L1_B\\L2_B_A\\L3_B_A_A");
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK,"L3_B_A_A" ); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	fs_rc=FSTests_SetDirectory("A:\\L1_B\\L2_B_B\\L3_B_B_A");
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK,"L3_B_B_A" ); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	fs_rc=FSTests_SetDirectory("A:\\L1_B\\L2_B_B\\L3_B_B_B");
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK,"L3_B_B_B" ); /* 13701 - err set CWD */ 
		return fs_rc;
	}

	/* Check the existance of the files in the tree. This is done by 
	   trying to get the file status of file name as in B1. 
	   If not getting EXIST, then the files are not existing. 
	   There is a problem !!! */

	fs_rc = FSTests_Stat("A:\\L1_B\\L2_B_A\\FILE1", &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK,"FILE1" ); /* 13702 - File not found */ 
		return XTVFS_ERROR;
	}

	fs_rc = FSTests_Stat("A:\\L1_B\\L2_B_A\\L3_B_A_A\\FILE2", &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK,"FILE2" ); /* 13702 - File not found */ 
		return XTVFS_ERROR;
	}

	fs_rc = FSTests_Stat("A:\\L1_B\\L2_B_B\\L3_B_B_A\\FILE3", &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK,"FILE3" ); /* 13702 - File not found */ 
		return XTVFS_ERROR;
	}

	fs_rc = FSTests_Stat("A:\\L1_A\\L2_A_A\\FILE4", &info);
	if (fs_rc != XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK,"FILE4" ); /* 13702 - File not found */ 
		return XTVFS_ERROR;
	}

	return fs_rc;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Struct_B2
  \Description: Checks the validity of structure B2 from ATP appendix B.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Struct_B2(void)
{
	XTVFSSTATUS fs_rc;
	char root_dir [] = "A:\\*.*";
	char xtvfs_str1 [] = "XTV_STR_DSK";
	char xtvfs_str2 [] = "ROOT_DIR.CP0";
	int i;
	char path[50];
	xtvfsStatusObject statobj;

	for (i=1;i<6;i=i+1)
	{
		if (i == 1)
		{
			/* Check the existance of all the tree directories as described in B2. */
			/* Get the first file on the ROOT dir (A:\*.*). This is done
			   to check that there is only 5 dirs in the ROOT. */
			fs_rc=FSTests_GFirst(&statobj ,root_dir);
			if(fs_rc!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_05_IN_ERROR_BLOCK, "A:\\*.*"); /* 13706 - err GFirst func */ 
				return fs_rc;
			}

			/* Jump over the first XTV_STR_DSK drive in order to get the first 
			   DIR1 directory. !  */ 

			XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Filename1 = %s\n", statobj.filename);

			fs_rc = FSTests_GNext(&statobj);
			if(fs_rc!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_06_IN_ERROR_BLOCK, statobj.filename); /* 13707 - err GNext func */ 
				return fs_rc;
			}

			XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"Filename2 = %s\n", statobj.filename);
			/* Check the next file name if it is one of : XTV_STR_DSK or ROOT_DIR.CP0 */
			if((!strncmp(statobj.filename, xtvfs_str1, 11)) || (!strncmp(statobj.filename, xtvfs_str2, 12)))
			{
				fs_rc = FSTests_GNext(&statobj);
				if(fs_rc!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_06_IN_ERROR_BLOCK, statobj.filename); /* 13707 - err GNext func */ 
					return fs_rc;
				}
			}
		}
		else
		{
			/* Scans all the directories on the root (DIR1, DIR2, ...), 
			   to check that there is 5 dirs ONLY !  */ 
			fs_rc = FSTests_GNext(&statobj);
			if(fs_rc!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_06_IN_ERROR_BLOCK, statobj.filename); /* 13707 - err GNext func */ 
				return fs_rc;
			}
		}
		
		sprintf(path,"A:\\DIR%c",(char)(48+i));

		fs_rc=FSTests_SetDirectory(path);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 13701 - err set CWD */ 
			return fs_rc;
		}

		// Compare the name of directories of DIR1, DIR2,... with the ones
		// we gor from the File-System tree.
		if(strncmp(statobj.filename, &path[3], 4))
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_07_IN_ERROR_BLOCK, statobj.filename); /* 13708 - err unexpected dir */ 
			return XTVFS_ERROR;
		}

	}

	/* If this Get-Next dir succeed, there is more than 5 dirs in the ROOT, ERROR ! */
	fs_rc = FSTests_GNext(&statobj);
	if(fs_rc == XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_07_IN_ERROR_BLOCK, statobj.filename); /* 13708 - err unexpected dir */ 
		return XTVFS_ERROR;
	}

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Struct_B3
  \Description: Checks the validity of structure B3 from ATP appendix B.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Struct_B3(void)
{
	XTVFSSTATUS fs_rc;
	int i;
	char path[50];

	/* Check the existance of all the tree directories as described in B3. */
	for (i=1; i<6; i++)
	{
		sprintf(path,"A:\\DIR1%c\\SUBDIR%c",(char)(48+i),(char)(48+i));

		fs_rc=FSTests_SetDirectory(path);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 13701 - err set CWD */ 
			return fs_rc;
		}
	}

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Struct_B4
  \Description: Checks the validity of structure B4 from ATP appendix B.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Struct_B4(void)
{
	XTVFSSTATUS fs_rc;
	int i;
	char path[50];
	XTVFSFileStatus info;

	/* Check the existance of all the tree directories as described in B4. */
	for (i=1; i<6; i++)
	{
		/* Check existance of required directories. */
		sprintf(path,"A:\\DIR1%c\\SUBDIR%c",(char)(48+i),(char)(48+i));

		fs_rc=FSTests_SetDirectory(path);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 13701 - err set CWD */ 
			return fs_rc;
		}

		/* Check existance of required files. */

		sprintf(path,"A:\\DIR1%c\\FILE%c",(char)(48+i),(char)(48+i));
		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
			return XTVFS_ERROR;
		}

		sprintf(path,"A:\\DIR1%c\\SUBDIR%c\\FILE1%c",(char)(48+i),(char)(48+i),(char)(48+i));
		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
			return XTVFS_ERROR;
		}
	}

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Struct_B5
  \Description: Checks the validity of structure B5 from ATP appendix B.
  \				Also, it checks the validity of files content.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Struct_B5(void)
{
	XTVFSSTATUS fs_rc;
	int i;
	unsigned long ret_code;
	char path[50];
	xtvfsMode mode;
	xtvfsFile handle;
	XI64 offset,result;
	XTVFSFileStatus info;

	/* Check the existance of all the tree directories as described in B5. */
	for (i=1; i<6; i++)
	{
		/* Check existance of required directories. */
		sprintf(path,"A:\\DIR1%c\\SUBDIR%c",(char)(48+i),(char)(48+i));

		fs_rc=FSTests_SetDirectory(path);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 13701 - err set CWD */ 
			return fs_rc;
		}

		/* Check existance of required files. */

		/* Check that these files DOESN'T exist ! */
		/*                        -------         */
		sprintf(path,"A:\\DIR1%c\\FILE%c",(char)(48+i),(char)(48+i));

		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc == XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_07_IN_ERROR_BLOCK, path); /* 13708 - err unexpected file */ 
			return XTVFS_ERROR;
		}
		
		/* Check the existance of files and that its content is valid ! */
		mode = XFS_MODE_RDWR | XFS_MODE_READ | XFS_MODE_WRITE;

		sprintf(path,"A:\\DIR1%c\\SUBDIR%c\\FILE1%c",(char)(48+i),(char)(48+i),(char)(48+i));
		fs_rc = FSTests_OpenFile(path, &handle, mode);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_08_IN_ERROR_BLOCK, path); /* 13709 - err during open */ 
			return fs_rc;
		}

		XI64SetLong(&offset, 0, 0);
		fs_rc = FSTests_OpenAndSeek(path, &offset, XFS_SEEK_MODE_SET, &result);
		if(fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_02_IN_ERROR_BLOCK, path); /* 13703 - err during seek */ 
			return fs_rc;
		}

		ret_code = FSTests_OpenAndRead(path, ADATASIZE, 1, 1, NULL);
		if ((ret_code < 0) || (ret_code != ADATASIZE))
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_03_IN_ERROR_BLOCK, path); /* 13704 - err read file */ 
			return XTVFS_ERROR;
		}

		fs_rc = FSTests_CloseFile(path, &handle);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_04_IN_ERROR_BLOCK, path); /* 13705 - err close file */ 
			return fs_rc;
		}
	}

	return XTVFS_SUCCEED;
}


/*----------------------------------------------------------------------------*\
  \Function Check_Struct_Style2
  \Description: Checks the validity of directory structure as style #2.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Struct_Style2(void)
{
	XTVFSSTATUS fs_rc = XTVFS_SUCCEED;
	char path[50];
	int i;

	/* Check validity of the directory structure !!! */
	for (i=1; i<6; i=i+1)
	{
		sprintf(path,"A:\\DIR%c",(char)(48+i));

		fs_rc = FSTests_SetDirectory(path);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 13701 - err set CWD */ 
			return fs_rc;
		}
	}

	return fs_rc;
}


/*----------------------------------------------------------------------------*\
  \Function Check_Test_305_1
  \Description: Checks the validity of structure B2 and the existance of 
  \				DATA & MPEG files in each directory.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_305_1(void)
{
	XTVFSSTATUS fs_rc;
	int i;
	char path[50];
	XTVFSFileStatus info;

	for (i=1; i<6; i=i+1)
	{
		sprintf(path,"A:\\DIR%c",(char)(48+i));

		fs_rc=FSTests_SetDirectory(path);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 13701 - err set CWD */ 
			return fs_rc;
		}

		/* Check the existance of files VF* ! */
		sprintf(path, "VF%c.STR", (char)(48+i));
		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
			return XTVFS_ERROR;
		}

		/* Check the existance of files DF* ! */
		sprintf(path,"DF%c",(char)(48+i));
		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
			return XTVFS_ERROR;
		}
	
	}

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_305_2
  \Description: Checks the validity of write to DATA & MPEG files.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_305_2(void)
{
	XTVFSSTATUS fs_rc;
	int i;
	char filename[25];
	char size_c[20];
	long size1;
	unsigned long size2;
	XTVFSFileStatus info;

	for (i=1; i<6; i=i+1)
	{
		/* Check the MPEG file validity ! */
		sprintf(filename,"A:\\DIR%c\\VF%c.STR",(char)(48+i),(char)(48+i));
		fs_rc=FSTests_Stat(filename, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, filename); /* 13702 - File not found */ 
			return fs_rc;
		}

		/* If the file size is not 1/2 GB, ERROR !!!*/
		XI64GetLong(&info.st_size,&size1,&size2);
		if (size2 != MB500)
		{
			sprintf(size_c, "%ld", size2);
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, size_c); /* 13710 - File size invalid */ 
			return XTVFS_ERROR;
		}

		/* Check the DATA file validity ! */
		sprintf(filename,"A:\\DIR%c\\DF%c",(char)(48+i),(char)(48+i));
		fs_rc=FSTests_Stat(filename, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, filename); /* 13702 - File not found */ 
			return fs_rc;
		}

		/* If the file size is not 8 KB, ERROR !!!*/
		XI64GetLong(&info.st_size,&size1,&size2);
		if (size2 != ADATASIZE)
		{
			sprintf(size_c, "%ld", size2);
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_09_IN_ERROR_BLOCK, size_c); /* 13710 - File size invalid */ 
			return XTVFS_ERROR;
		}

	}

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_305_3
  \Description: Checks the validity of reading MPEG & DATA files.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_305_3(void)
{
	/* As the result of this test was to check the return-code of
	   the read operation, it was done already in the end of operation. 
	   Return SUCCESS code !!! */
	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Test_305_4
  \Description: Checks the validity of the following operations done in this 
  \				step :
  \				- Rename of VFI.STR files to VF1I.STR.
  \				- Creation of DF1I data files.
  \				- Deletion of VF11.STR MPEG file in DIR1 dir.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Test_305_4(void)
{
	XTVFSSTATUS fs_rc;
	int i;
	char path[50];
	XBOOL vf11_exist;
	XTVFSFileStatus info;

	/* This flag indicates if the VF11.STR file exists. */
	vf11_exist = XTRUE;

	for (i=1; i<6; i=i+1)
	{
		sprintf(path,"A:\\DIR%c",(char)(48+i));

		fs_rc=FSTests_SetDirectory(path);
		if(fs_rc!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 13701 - err set CWD */ 
			return fs_rc;
		}

		/* Check the existance of VF1I.STR files and non-existance 
		   of VFI.STR files ! */

		sprintf(path, "VF1%c.STR", (char)(48+i));
		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			/* If VF11.STR doesn't exist, it's O.K. */
			if (i == 1)
				vf11_exist = XFALSE;
			else
			{
				FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
				return XTVFS_ERROR;
			}
		}
	
		/* If the old VFI.STR files exists, it is an ERROR !!! */
		sprintf(path, "VF%c.STR", (char)(48+i));
		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc == XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_07_IN_ERROR_BLOCK, path); /* 13708 - err unexpected file */ 
			return XTVFS_ERROR;
		}

		/* Check the existance of all DATA files DF% and DF1% ! */
		sprintf(path,"DF%c",(char)(48+i));
		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
			return XTVFS_ERROR;
		}
	
		sprintf(path,"DF1%c",(char)(48+i));
		fs_rc = FSTests_Stat(path, &info);
		if (fs_rc != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 13702 - File not found */ 
			return XTVFS_ERROR;
		}
	

	} /* for (...) */

	/* If the VF11.STR file exist, ERROR !!! It should be deleted. */
	if (vf11_exist == XTRUE)
	{
		FSSecErrmsgHandler(INDX_15_FS_AUTO_TESTS_ERR, OFFSET_07_IN_ERROR_BLOCK, "VF11.STR"); /* 13708 - Unexpected file */ 
		return XTVFS_ERROR;
	}

	return XTVFS_SUCCEED;
}

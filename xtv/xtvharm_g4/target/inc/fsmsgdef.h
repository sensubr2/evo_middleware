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
*  File Name           : fsmsgdef.h
*  Author              : Yoram Sabban
*  Originated          : 07/08/05 
*
*  Description         : This h file contains definitions of File-System messages and
*                        constants for the fsmessageparser c file. This contains the
*			 the Start/Finish/Main Error messages and constants.
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 3 $$Author: Ysabban $$Date: 9/05/05 3:05p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc/fsmsgdef.h $Author: SWaksman
*$Date: 9/05/05 3:05p $Modtime:
*$Revision: 3 $Workfile:
*$History: fsmsgdef.h $ 	File history, VSS format
 * 
 * *****************  Version 3  *****************
 * User: Ysabban      Date: 9/05/05    Time: 3:05p
 * Updated in $/XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc
 * Change of printout.
 * 
 * *****************  Version 2  *****************
 * User: Ysabban      Date: 8/29/05    Time: 5:34p
 * Updated in $/XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc
 * 
 * *****************  Version 1  *****************
 * User: Ysabban      Date: 8/11/05    Time: 3:33p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc
 * 
 * *****************  Version 1  *****************
 * User: Ysabban      Date: 6/21/05    Time: 10:06a
 * Created in $/XTV/XTVHarmonizer/HarmG4/Target/HARMONIZER/inc
 * Addition of the Harmonizer G4 to the VSS.
 * 
 ******************************************************************************/

/********************************************************************\
\ INCLUDE FILES
\********************************************************************/
/* Project include files */


/********************************************************************\
\ DEFINITIONS
\********************************************************************/

/* Define the type of message to be printed in the FS test parser. */
typedef enum
{
	START_MSG,
	FINISH_MSG,
	ERROR_MSG
} DBG_MSG_TYPE;

typedef struct
{
	unsigned long error_code;
	char		 *error_msg;
} error_dbg_msg;

/* The File-System test codes that received from the PC. For each of these
   test codes there is a corresponding starting, finishing and error message.
   If adding/deleting/changing any of these test code you should change the
   corresponding message arrays.                                             */

typedef enum
{
 HARM_FS_FORMAT_DISK_TEST  = 1,		/* Format the disk */
 HARM_FS_STYLE_DISK_TEST   = 2,		/* Styling the disk */
 HARM_FS_CREATE_DIR_TEST   = 3,		/* Create directory */
 HARM_FS_CREATE_FILE_TEST  = 4,		/* Create file */
 HARM_FS_SEEK_FILE_TEST    = 5,		/* Seek file */
 HARM_FS_WRITE_FILE_TEST   = 6,		/* Write file */
 HARM_FS_READ_FILE_TEST    = 7,		/* Read file */
 HARM_FS_CLOSE_FILE_TEST   = 8,		/* Close file */
 HARM_FS_REMOVE_DIR_TEST   = 9,		/* Remove directory */
 HARM_FS_DELETE_FILE_TEST  = 10,	/* Delete file */
 HARM_FS_RENAME_FILE_TEST  = 11,	/* Rename file */
 HARM_FS_SET_CWD_TEST      = 12,	/* Set Current Working Directory */
 HARM_FS_MUL_CRE_REN_TEST  = 13,	/* Multiple file creation, renaming and removing */
 HARM_FS_GET_DIR_TEST      = 14,	/* Get directory */
 HARM_FS_REWRITE_DISK_TEST  = 15,   /* Rewrite disk test */
 HARM_FS_READ_MPEG_FILE_TEST = 16,  /* Read MPEG file */
 HARM_FS_OPEN_EXIST_FILE_TEST = 17, /* Open existing file */
 HARM_FS_CREATE_FILES_TEST  = 18,   /* Create many files */
 HARM_FS_INVLD_HANDL_TEST   = 19,   /* Invalid handle */
 HARM_FS_GET_FIRST_ENT_TEST = 20,   /* Get first entry in directory */
 HARM_FS_GET_NEXT_ENT_TEST  = 21,   /* Get next entry in directory */
 HARM_FS_GET_DONE_TEST      = 22,   /* Free resources of directory status object */
 HARM_FS_MUL_FILE_MANAG_TEST = 23,  /* Multiple file managing */
 HARM_FS_IS_DIR_TEST        = 24,   /* Is the file is a directory */
 HARM_FS_GET_STATUS_TEST    = 25,   /* Get file attribute status */
 HARM_FS_GET_FREE_BLOCK_TEST = 26,  /* Get LBA of free contiguous blocks */
 HARM_FS_GET_ALOC_BLOCK_TEST = 27,  /* Get LBA allocated blocks */
 HARM_FS_ALOC_SPACE_TEST    = 28,   /* Allocate space for MPEG recording */
 HARM_FS_REC_MPEG_TEST      = 29,   /* Get MPEG file stream */
 HARM_FS_PLAY_MPEG_TEST     = 30,   /* Check the recording MPEG stream by playing it */
 HARM_FS_DISK_INFO_TEST     = 32,   /* Disk information */
 HARM_FS_PCREAD_TEST        = 33,   /* PcRead */
 HARM_FS_AUT_DATA_TEST      = 34,   /* AutoData2Stream */
 HARM_FS_GET_LAST_ERR_TEST  = 35,   /* Get last error */
 HARM_FS_FILE_DIV_TEST      = 36,   /* File divide */
 HARM_FS_AUTOMATIC_TEST     = 37,   /* Automatic File-System tests */
 HARM_FS_CUT_MULTI_TEST     = 42,   /* Cut multi task */
 HARM_FS_PHASE_3_1_TEST     = 43,   /* Phase 3.1 Hard-Coded tested */
 HARM_FS_SET_PRE_SIZE_TEST  = 44,   /* Phase 3.1 Set Pre-Order size */
 HARM_FS_GET_PRE_SIZE_TEST  = 45,   /* Phase 3.1 Get Pre-Order size */
 HARM_FS_GET_MAX_OPEN_TEST  = 46,   /* Phase 3.1 Get max opened streams */
 HARM_FS_COMP_EXT_FILE_TEST = 47,   /* Phase 3.1 Compare ext file with FAT */
 HARM_FS_CHK_FREE_SPACE_TEST = 48,   /* Phase 3.1 Check free space lis vs FAT */
 HARM_FS_XHDD_LOW_INIT      = 50,   /* XHDD Low Init API function */
 HARM_FS_XHDD_LOW_OPEN      = 51,   /* XHDD Low Open API function */
 HARM_FS_XHDD_LOW_CLOSE     = 52,   /* XHDD Low Close API function */
 HARM_FS_XHDD_LOW_GETMAXDRVCOUNT = 53,   /* XHDD Low Get Max Drive Count API function */
 HARM_FS_XHDD_LOW_READ      = 54,   /* XHDD Low Read API function */
 HARM_FS_XHDD_LOW_WRITE     = 55,   /* XHDD Low Write API function */
 HARM_FS_XHDD_LOW_FLUSH      = 56,   /* XHDD Low Flush API function */
 HARM_FS_XHDD_LOW_GETSERIALNUM = 57,   /* XHDD Low Get Serial Number API function */
 HARM_FS_XHDD_LOW_GETSTATUS = 58,   /* XHDD Low Get Status API function */
 HARM_FS_XHDD_LOW_CHKMEDIACHNG = 59,   /* XHDD Low Check Media Check API function */
 HARM_FS_XHDD_LOW_ABORT     = 60,   /* XHDD Low Abort API function */
 HARM_FS_XHDD_LOW_DMA_READ  = 61,   /* XHDD Low DMA Read API function */
 HARM_FS_XHDD_LOW_DMA_WRITE = 62,   /* XHDD Low DMA Write API function */
 HARM_FS_REWRITE_DISK_TEST_BY_PERCENT  = 63,   /* Rewrite disk test by percentage */
 HARM_FS_BAD_SECTOR_IN_FILE = 64,	/* Cause a Bad-Sector in a File */
 HARM_FS_BAD_SECTOR_IN_LBA = 65,	/* Cause a Bad-Sector in LBA */
 HARM_FS_BAD_SECTOR_IN_REGION = 66,	/* Cause a Bad-Sector in a Region */
 HARM_FS_DUMMY_CLOSE_TEST  = 101,   /* Dummy close test. */
 HARM_FS_DUMMY_CREATE_TEST = 102,   /* Dummy create test. */
 HARM_FS_INIT_PWR_STAT_TEST = 200,  /* Initialize the Power-State callback function */
 HARM_FS_SET_PWR_STAT_TEST  = 201,  /* Set the Power-State to one of available states */
 HARM_FS_GET_PWR_STAT_TEST  = 202,  /* Get the current Power-State */
 HARM_FS_GET_AVAIL_PS_TEST  = 203,  /* Get available Power-State currently supported */
 HARM_FS_READY_PWR_STAT_TEST = 204, /* Checks if Power-State is Ready */
 HARM_FS_PWR_STAT_SCRPT_TEST = 205,  /* Runs a user script of set & get Power-State */
 HARM_FS_HEALTH_TESTS_SUPPORTED_TEST	= 300,  /* Print Bitmask of supported tests */
 HARM_FS_HEALTH_TESTS_SHORT_TEST	= 301,  /* run HDD Health Test - Short Test */
 HARM_FS_HEALTH_TESTS_EXTENED_TEST	= 302,  /* run HDD Health Test - Extended Test */
 HARM_FS_HEALTH_TESTS_SELECTIVE_TEST	= 303,  /* run HDD Health Test - Selective Test */
 HARM_FS_HEALTH_TESTS_LOW_LEVEL_FORMAT_TEST	= 304,  /* run HDD Health Test - Low Level Format */
 HARM_FS_HEALTH_TESTS_SUPPORTED_INFO	= 305,  /* Print Bitmask of supported Info */
 HARM_FS_HEALTH_TESTS_SMART_ATTRIBUTE_INFO	= 306,  /* Get SMART Attributes Info */ 
 HARM_FS_HEALTH_TESTS_TEMPERATURE_INFO	= 307,  /* Get Temperature Info */
 HARM_FS_HEALTH_TESTS_DISK_ID_INFO	= 308,  /* Get Disk ID Info */
 HARM_FS_HEALTH_TESTS_ABORT		= 309,  /* Abort test (if running) */

 HARM_FS_END_OF_ARRAY = 0xFFFF		/*** Fictitious test-code to indicates the End-Of-Array ***/
} TEST_ID_TYPE;
/* =====================================================================================*/

typedef struct FS_Message_Def
{
	TEST_ID_TYPE Test_Id;
	char *Start_Msg; 
	char *Finish_Msg; 
	error_dbg_msg Main_Error;
} FS_Main_Message_Def_t ;

/* The following data structure contains the following fields :
   - File-System test code.
   - The starting message.
   - The finishing message.
   - The error-code and main error message.
   For each test-code an appropriate starting and finishing (successfully) messages
   are detected. If the test failed a corresponding error-code and error message
   is detected. The test code is part of each entry, in order to match between the
   test-code currently running and the message (start, finish or error).
   Following is en explanation about the format of the main error structure :
   The format of the main error is :
         {err_code,"ERROR MESSAGE")
	Where the err_code is the following template : err_code = XYYZZ.
	-  X : Indicates the kind of test error {1 -FS, 2-Play&Record, 3-RASP}.
	- YY : The File-System test code {1-format, 2-style, etc.}
	- ZZ : The secondary ERROR. {00-main error, else-internal error (if any)}
*/

FS_Main_Message_Def_t HARM_FS_MAIN_PRINT_MSG[] =
{
	{HARM_FS_FORMAT_DISK_TEST,	"Starting format of the disk",					/* 1 - Format of disk */
								"Finished formatting disk %s - successfully",
								{10100, "Format of disk FAILED, due to return-code"}},                  
	{HARM_FS_STYLE_DISK_TEST,	"Starting to style the disk",					/* 2 - Style the disk */
								"Finished styling disk as %s - successfully",
								{10200, "Style disk FAILED, due to return-code"}},					
	{HARM_FS_CREATE_DIR_TEST,	"Starting to create directory",					/* 3 - Create the dir */
								"Finished creating directory %s - successfully",
								{10300, "Creating directory FAILED, due to return-code"}},					
	{HARM_FS_CREATE_FILE_TEST,	"Starting to create file",						/* 4 - Create the file */
								"Finished creating file %s - successfully",
								{10400, "Creating file FAILED, due to return-code"}},					
	{HARM_FS_SEEK_FILE_TEST,	"Starting to seek file",						/* 5 - Seek the file */
								"Finished seeking file %s - successfully",
								{10500, "Seeking file FAILED, due to return-code"}},					
	{HARM_FS_WRITE_FILE_TEST,	"Starting to write to file",					/* 6 - Write to the file */
								"Finished writing to file %s - successfully",
								{10600, "Writing to file FAILED, due to return-code"}},					
	{HARM_FS_READ_FILE_TEST,	"Starting to read file",						/* 7 - Read the file */
								"Finished reading from file %s - successfully",
								{10700, "Reading the file FAILED, due to return-code"}},					
	{HARM_FS_CLOSE_FILE_TEST,	"Starting to close file",						/* 8 - Close the file */
								"Finished closing file %s - successfully",
								{10800, "Closing the file FAILED, due to return-code"}},					
	{HARM_FS_REMOVE_DIR_TEST,	"Starting to remove directory",					/* 9 - Remove the dir */
								"Finished removing directory %s - successfully",
								{10900, "Removing directory FAILED, due to return-code"}},					
	{HARM_FS_DELETE_FILE_TEST,	"Starting to delete file",						/*10 - Delete the file */
								"Finished deleting file %s - successfully",
								{11000, "Deleting file FAILED, due to return-code"}},					
	{HARM_FS_RENAME_FILE_TEST,	"Starting to rename file",						/*11 - Rename the file */
								"Finished renaming file %s - successfully",
								{11100, "Renaming file FAILED, due to return-code"}},					
	{HARM_FS_SET_CWD_TEST,		"Starting to set the Current Working Directory",  /*12 - Set the CWD */
								"Finished setting the Current Working Dir as %s - successfully",
								{11200, "Setting Current Working Directory FAILED, due to return-code"}},
	{HARM_FS_MUL_CRE_REN_TEST,	"Starting the Multiple/Cre/Ren/Rem test",		/*13 - Multiple file cre/ren/rem test */
								"Finished the Mul/Cre/Ren/Rem test, %s - successfully",
								{11300, "The test Multiple/Cre/Ren/Rem FAILED, due to return-code"}},		
	{HARM_FS_GET_DIR_TEST,		"Starting to get the directory tree",			/*14 - Get directory */
								"Finished getting directory, %s, - successfully",
								{11400, "Getting directory FAILED, due to return-code"}},			
	{HARM_FS_REWRITE_DISK_TEST, "Starting to fill the disk by size",					/*15 - Rewrite to the disk many times by size */
								"Finished filling the disk by size %s - successfully",
								{11500, "Filling the disk FAILED, due to return-code"}},				
	{HARM_FS_READ_MPEG_FILE_TEST, "Starting to flush the MPEG file",			/*16 - Read MPEG file */
								"Finished flushing the MPEG file %s - successfully",
								{11600, "Reading MPEG file FAILED, due to return-code"}},				
	{HARM_FS_OPEN_EXIST_FILE_TEST, "Starting to open file",						/*17 - Open file */
								"Finished opening the file %s - successfully",
								{11700, "Opening file FAILED, due to return-code"}},						
	{HARM_FS_CREATE_FILES_TEST,	"Starting to create many files",				/*18 - Create many files */
								"Finished creating %s - successfully",
								{11800, "Creating many files FAILED, due to return-code"}},				
	{HARM_FS_INVLD_HANDL_TEST,	"Starting the Invalid Handle test",				/*19 - Invalid handle test */
								"Finished the handle %s test - successfully",
								{11900, "The Invalid Handle test FAILED, due to return-code"}},				
	{HARM_FS_GET_FIRST_ENT_TEST, "Starting to get the first entry in directory",  /*20 - Get the first entry in dir */
								"Finished getting the first entry in directory. %s - successfully",
								{12000, "Getting first entry in directory FAILED, due to return-code"}},	
	{HARM_FS_GET_NEXT_ENT_TEST, "Starting to get the next entry in directory",	/*21 - Get the next entry in dir */
								"Finished getting the next entry in directory. %s - successfully",
								{12100, "Getting next entry in directory FAILED, due to return-code"}},	
	{HARM_FS_GET_DONE_TEST,		"Starting to get dir done (free resources)",	/*22 - Free resources of dir stat object */
								"Finished getting dir done, %s - successfully",
								{12200, "Getting dir done (free resources) FAILED, due to return-code"}},	
	{HARM_FS_MUL_FILE_MANAG_TEST, "Starting the multiple file managing test",	/*23 - Multiple file managing */
								"Finished the multiple file managing test, %s - successfully",
								{12300, "The multiple file managing test  FAILED, due to return-code"}},		
	{HARM_FS_IS_DIR_TEST,		"Starting to check if file is a directory",		/*24 - Check if the file is a directory */
								"Finished checking if file is directory - successfully. %s ",
								{12400, "Checking if file is a directory FAILED, due to return-code"}},		
	{HARM_FS_GET_STATUS_TEST,	"Starting to get the file attribute status",	/*25 - Get file attribute status */
								"Finished getting the file attribute status of %s - successfully",
								{12500, "Getting file attribute status FAILED, due to return-code"}},	
	{HARM_FS_GET_FREE_BLOCK_TEST, "Starting to get free contiguous blocks",		/*26 - Get free contiguous blocks */
								"Finished getting free contiguous blocks : %s - successfully",
								{12600, "Getting free contiguous blocks FAILED, due to return-code"}},		
	{HARM_FS_GET_ALOC_BLOCK_TEST, "Starting to get LBA allocated blocks",		/*27 - Get allocated blocks */
								"Finished getting LBA block - successfully. %s",
								{12700, "Allocating blocks FAILED, due to return-code"}},			
	{HARM_FS_ALOC_SPACE_TEST,	"Starting to allocates space for MPEG file",	/*28 - Allocate space for MPEG recording */
								"Finished allocating space for MPEG file, %s - successfully",
								{12800, "Allocating space for MPEG file FAILED, due to return-code"}},	
	{HARM_FS_REC_MPEG_TEST,		"Starting to record MPEG stream file",			/*29 - Record MPEG file stream */
								"Finished recording MPEG stream file %s - successfully",
								{12900, "Recording MPEG stream file FAILED, due to return-code"}},			
	{HARM_FS_PLAY_MPEG_TEST,	"Starting to play MPEG stream file",			/*30 - Play a MPEG file stream */
								"Finished playing MPEG stream file %s - successfully",
								{13000, "Playing MPEG stream file FAILED, due to return-code"}},			
	{HARM_FS_DISK_INFO_TEST,	"Starting to get disk information",				/*32 - Disk information */
								"Finished getting disk %s information - successfully",
								{13200, "Getting disk information FAILED, due to return-code"}},				
	{HARM_FS_PCREAD_TEST,		"Starting to make PcRead test",					/*33 - PcRead */
								"Finished running PcRead test %s - successfully",
								{13300, "PcRead test FAILED, due to return-code"}},					
	{HARM_FS_AUT_DATA_TEST,		"Starting to make AutoData2Stream test",		/*34 - AutoData2Stream */
								"Finished running AutoData2Stream test %s - successfully",
								{13400, "AutoData2Stream test FAILED, due to return-code"}},			
	{HARM_FS_GET_LAST_ERR_TEST, "Starting to get last error",					/*35 - Get last error */
								"Finished getting last error %s - successfully",
								{13500, "Getting last error FAILED, due to return-code"}},					
	{HARM_FS_FILE_DIV_TEST,		"Starting to file divide",						/*36 - File divide */
								"Finished dividing file %s - successfully",
								{13600, "Dividing file test FAILED, due to return-code"}},						
	{HARM_FS_AUTOMATIC_TEST,	"Starting the Automatic FS tests",				/*37 - Automatic File-System tests */
								"Finished Automatic tests %s - successfully",
								{13700, "Automatic FS tests FAILED, due to return-code"}},	
	{HARM_FS_CUT_MULTI_TEST,	"Starting the Cut_Multi_Task test",				/*42 - Cut Multi task test */
								"Finished Cut_Multi_Task test %s - successfully",
								{14200, "Cut_Multi_Task test FAILED, due to return-code"}},				
	{HARM_FS_PHASE_3_1_TEST,	"Starting the Phase 3.1 Hard-Coded test",		/*43 - Phase 3.1 Hard-Coded test */
								"Finished Phase 3.1 Hard-Coded test %s - successfully",
								{14300, "P. 3.1 Hard-Coded test FAILED, due to return-code"}},		
	{HARM_FS_SET_PRE_SIZE_TEST, "Starting Phase 3.1 set pre-order size test",	/*44 - Phase 3.1 Set pre-order size */
								"Finished Phase 3.1 set pre-order size test %s - successfully",
								{14400, "P. 3.1 set pre-order size test FAILED, due to return-code"}},	
	{HARM_FS_GET_PRE_SIZE_TEST, "Starting Phase 3.1 get pre-order size test",	/*45 - Phase 3.1 get pre-order size */
								"Finished Phase 3.1 get pre-order size test %s - successfully",
								{14500, "P. 3.1 get pre-order size test FAILED, due to return-code"}},	
	{HARM_FS_GET_MAX_OPEN_TEST, "Starting Phase 3.1 get max opened streams",	/*46 - Phase 3.1 get max opened streams */
								"Finished Phase 3.1 get max opened streams %s - successfully",
								{14600, "P. 3.1 get max opened streams FAILED, due to return-code"}},	
	{HARM_FS_COMP_EXT_FILE_TEST, "Starting Phase 3.1 compare ext file with FAT",  /*47 - Phase 3.1 compare ext file with FAT */
								"Finished Phase 3.1 compare ext file with FAT %s - successfully",
								{14700, "P. 3.1 compare ext file with FAT FAILED, due to return-code"}}, 
	{HARM_FS_CHK_FREE_SPACE_TEST, "Starting Phase 3.1 check free space list FAT", /*48 - Phase 3.1 check free space list vs FAT */
								"Finished Phase 3.1 check free space list FAT %s - successfully",
								{14800, "P. 3.1 check free space list FAT FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_INIT, "Starting XHDD Low Init API function", /* 50 - XHDD Low Init API function */
								"Finished XHDD Low Init API function %s - successfully",
								{15000, "XHDD Low Init API function FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_OPEN, "Starting XHDD Low Open API function", /* 51 - XHDD Low Open API function */
								"Finished XHDD Low Open API function, %s - successfully",
								{15100, "XHDD Low Open API function FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_CLOSE, "Starting XHDD Low Close API function", /* 52 - XHDD Low Close API function */
								"Finished XHDD Low Close API function %s - successfully",
								{15200, "XHDD Low Close API function FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_GETMAXDRVCOUNT, "Starting XHDD Low Get Max Drive Count API function",   /* 53 - XHDD Low Get Max Drive Count API function */
								"Finished XHDD Low Get Max Drive Count API function %s - successfully",
								{15300, "XHDD Low Get Max Drive Count API function FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_READ, "Starting XHDD Low Read API function",   /* 54 - XHDD Low Read API function */
								"Finished XHDD Low Read API function %s - successfully",
								{15400, "XHDD Low Read API function FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_WRITE, "Starting XHDD Low Write API function",   /* 55 - XHDD Low Write API function */
								"Finished XHDD Low Write API function %s - successfully",
								{15500, "XHDD Low Write API function FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_FLUSH , "Starting XHDD Low Flush API function",   /* 56 - XHDD Low Flush API function */
								"Finished XHDD Low Flush API function %s - successfully",
								{15600, "XHDD Low Flush API function FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_GETSERIALNUM, "Starting XHDD Low GEt Serial Num API function",   /* 57 - XHDD Low Get Serial Number API function */
								"Finished XHDD Low Get Serial Num API function %s - successfully",
								{15700, "XHDD Low Get Serial Num API function FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_GETSTATUS, "Starting XHDD Low Get Status API function",  /* 58 - XHDD Low Get Status API function */
								"Finished XHDD Low Get Status API function %s - successfully",
								{15800, "XHDD Low Get Status API function FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_CHKMEDIACHNG, "Starting XHDD Low Check Media Change Status API function",  /* 59 - XHDD Low Check Media Check API function */
								"Finished XHDD Low Check Media Change API function %s - successfully",
								{15900, "XHDD Low Check Media Change API function FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_ABORT, "Starting XHDD Low Abort API function",  /* 60 - XHDD Low Abort API function */
								"Finished XHDD Low Abort API function %s - successfully",
								{16000, "XHDD Low Abort API function FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_DMA_READ, "Starting XHDD Low DMA Read API function",  /* 61 - XHDD Low DMA Read API function */
								"Finished XHDD Low DMA Read API function %s - successfully",
								{16100, "XHDD Low DMA Read API function FAILED, due to return-code"}}, 
	{HARM_FS_XHDD_LOW_DMA_WRITE, "Starting XHDD Low DMA Write API function",  /* 62 - XHDD Low DMA Write API function */
								"Finished XHDD Low DMA Write API function %s - successfully",
								{16200, "XHDD Low DMA Write API function FAILED, due to return-code"}}, 
	{HARM_FS_REWRITE_DISK_TEST_BY_PERCENT, "Starting to fill the disk by percentage",		/*63 - Rewrite to the disk by percent */
								"Finished filling the disk by percent %s - successfully",
								{16300, "Filling the disk FAILED, due to return-code"}},				
	{HARM_FS_BAD_SECTOR_IN_FILE, "Starting to do Bad Sector in a File ",		/*64 - Cause a Bad-Sector in a File */
								"Finished doing Bad Sector in File %s - successfully",
								{16400, "Doing Bad-Sector in A File FAILED, due to return-code"}},				
	{HARM_FS_BAD_SECTOR_IN_LBA, "Starting to do Bad-Sector in an LBA",		/*65 - Cause a Bad-Sector in LBA */
								"Finished doing Bad-Sector in LBA %s - successfully",
								{16500, "Doing Bad-Sector in LBA FAILED, due to return-code"}},				
	{HARM_FS_BAD_SECTOR_IN_REGION, "Starting to do Bad-Sector in a REGION",		/*66 - Cause a Bad-Sector in a Region */
								"Finished doing Bad-Sector in REGION %s - successfully",
								{16600, "Doing Bad-Sector in LBA FAILED, due to return-code"}},				
	{HARM_FS_DUMMY_CLOSE_TEST,	"Starting the DUMMY close test.",				/*101(Err=70) - DUMMY close test */
								"Finished the DUMMY close test %s - successfully.",
								{17000, "DUMMY close test FAILED, due to return-code"}}, 
	{HARM_FS_DUMMY_CREATE_TEST,	"Starting the DUMMY create test.",				/*102(Err=71) - DUMMY create test */
								"Finished the DUMMY create test %s - successfully.",
								{17100, "DUMMY create test FAILED, due to return-code"}}, 
	{HARM_FS_INIT_PWR_STAT_TEST, "Starting initialization of Pwr-Stat callback",  /*200(Err=80) - Init the Power-State callback func*/
								"Finished init of Pwr-Stat callback %s - successfully",
								{18000, "Initialization of Pwr-Stat callback FAILED, due to return-code"}},	
	{HARM_FS_SET_PWR_STAT_TEST, "Starting setting the state of Pwr-Stat",		/*201(Err=81) - Set the Power-State to one of the states */
								"Finished setting the Pwr-Stat to %s - successfully",
								{18100, "Setting the Power State FAILED, due to return-code"}},		
	{HARM_FS_GET_PWR_STAT_TEST, "Starting getting the state of Pwr-Stat",		/*202(Err=82) - Get the current Power-State */
								"Finished getting the Pwr-Stat, %s - successfully",	
								{18200, "Getting the Power State FAILED, due to return-code"}},		
	{HARM_FS_GET_AVAIL_PS_TEST, "Starting to get the supported Pwr-Stat",		/*203(Err=83) - Get the available supported Power-State */
								"Finished getting the supported Pwr-Stat, %s - successfully",
								{18300, "Getting the available Power State FAILED, due to return-code"}},		
	{HARM_FS_READY_PWR_STAT_TEST, "Starting to check if Pwr-Stat is Ready",		/*204(Err=84) - Checks if the Power-State is Ready */
								"Finished checking if the Pwr-State is Ready - successfully.\n %s",
								{18400, "Checking if Pwr-Stat is Ready FAILED, due to return-code"}},		
	{HARM_FS_PWR_STAT_SCRPT_TEST, "Starting to run the Pwr-Stat scripts",		/*205(Err=85) - Runs the user script of set & get Power-State */
								"Finished running the Pwr-Stat scripts %s - successfully",
								{18500, "Running the Power State scripts FAILED, due to return-code"}},	
	{HARM_FS_HEALTH_TESTS_SUPPORTED_TEST,                       /*300 (Err=90) Run Health SUPPORTED test.*/ 
								"Starting to run the HDD Health SUPPORTED test",		
								"Finished running the HDD Health SUPPORTED test %s - successfully",
								{19000,	"Running the HDD Health SUPPORTED test FAILED, due to return-code"}},	
	{HARM_FS_HEALTH_TESTS_SHORT_TEST,                           /*301 (Err=91) Run Health SHORT test. */
								"Starting to run the HDD Health SHORT test",		
								"Finished running the HDD Health SHORT test %s - successfully",
								{19100,	"Running the HDD Health SHORT test FAILED, due to return-code"}},	
	{HARM_FS_HEALTH_TESTS_EXTENED_TEST,                         /*302 (Err=92) Run Health EXTENDED test. */
								"Starting to run the HDD Health EXTENDED test",		
								"Finished running the HDD Health EXTENDED test %s - successfully",
								{19200,	"Running the HDD Health EXTENDED test FAILED, due to return-code"}},	
	{HARM_FS_HEALTH_TESTS_SELECTIVE_TEST,                       /*303 (Err=93) Run Health SELECTIVE test. */
								"Starting to run the HDD Health SELECTIVE test",		
								"Finished running the HDD Health SELECTIVE test %s - successfully",
								{19300,	"Running the HDD Health SELECTIVE test FAILED, due to return-code"}},	
	{HARM_FS_HEALTH_TESTS_LOW_LEVEL_FORMAT_TEST,                /*304 (Err=94) Run Health LOW_LEVEL FORMAT test. */
								"Starting to run the HDD Health LOW_LEVEL FORMAT test",		
								"Finished running the HDD Health LOW_LEVEL FORMAT test %s - successfully",
								{19400,	"Running the HDD Health LOW_LEVEL FORMAT test FAILED, due to return-code"}},	
	{HARM_FS_HEALTH_TESTS_SUPPORTED_INFO,                       /*305  (Err=95) Run Health SUPPORTED INFO test.*/
								"Starting to run the HDD Health SUPPORTED INFO test",		
								"Finished running the HDD Health SUPPORTED INFO test %s - successfully",
								{19500,	"Running the HDD Health SUPPORTED INFO test FAILED, due to return-code"}},
	{HARM_FS_HEALTH_TESTS_SMART_ATTRIBUTE_INFO,                 /*306  (Err=96) Run Health SMART ATTRIBUTE test.*/
								"Starting to run the HDD Health SMART ATTRIBUTE test",		
								"Finished running the HDD Health SMART ATTRIBUTE test %s - successfully",
								{19600,	"Running the HDD Health SMART ATTRIBUTE test FAILED, due to return-code"}},
	{HARM_FS_HEALTH_TESTS_TEMPERATURE_INFO,                     /*307 (Err=97) Run Health TEMP INFO test. */
								"Starting to run the HDD Health TEMP INFO test",		
								"Finished running the HDD Health TEMP INFO test %s - successfully",
								{19700,	"Running the HDD Health TEMP INFO test FAILED, due to return-code"}},
	{HARM_FS_HEALTH_TESTS_DISK_ID_INFO,                         /*308 (Err=98) Run Health DISK-ID INFO test. */
								"Starting to run the HDD Health DISK-ID INFO test",		
								"Finished running the HDD Health DISK-ID INFO test %s - successfully",
								{19800,	"Running the HDD Health DISK-ID INFO test FAILED, due to return-code"}},		
	{HARM_FS_HEALTH_TESTS_ABORT,                                /*309 (Err=99) Run Health ABORT test. */
								"Starting to run the HDD Health ABORT test",		
								"Finished running the HDD Health ABORT test %s - successfully",
								{19900,	"Running the HDD Health ABORT test FAILED, due to return-code"}},	
	/* =================================================================================== */
	/* This is the last entry in this ARRAY. NO ENTRY should be inserted after this entry. */
	/*								DO NOT DELETE THIS ENTRY							   */
	/* =================================================================================== */
	{HARM_FS_END_OF_ARRAY,		"Starting - End Of ARRAY",						/*FFFF - Fictitious code for End-Of-Array */
								"Finished - End Of ARRAY",
								{0xFFFF, "ERROR - End Of ARRAY"}}			

};

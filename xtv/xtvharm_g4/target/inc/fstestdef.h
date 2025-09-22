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
*  File Name           : fstestdef.h
*  Author              : Yoram Sabban
*  Originated          : 7/08/05 
*
*  Description         : This h file contains definitions of File-System for the 
*                        Secondary Error messages. It contains the Secondary Error
*						 messages array and the appropriate error codes.
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 2 $$Author: Ysabban $$Date: 9/05/05 3:34p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
 * 
 ******************************************************************************/

/********************************************************************\
\ INCLUDE FILES
\********************************************************************/


/********************************************************************\
\ DEFINITIONS
\********************************************************************/

/* General offsets to get the required Error message. */
#define OFFSET_00_IN_ERROR_BLOCK      0
#define OFFSET_01_IN_ERROR_BLOCK      1
#define OFFSET_02_IN_ERROR_BLOCK      2
#define OFFSET_03_IN_ERROR_BLOCK      3
#define OFFSET_04_IN_ERROR_BLOCK      4
#define OFFSET_05_IN_ERROR_BLOCK      5
#define OFFSET_06_IN_ERROR_BLOCK      6
#define OFFSET_07_IN_ERROR_BLOCK      7
#define OFFSET_08_IN_ERROR_BLOCK      8
#define OFFSET_09_IN_ERROR_BLOCK      9
#define OFFSET_10_IN_ERROR_BLOCK     10
#define OFFSET_11_IN_ERROR_BLOCK     11
#define OFFSET_12_IN_ERROR_BLOCK     12
#define OFFSET_13_IN_ERROR_BLOCK     13
#define OFFSET_14_IN_ERROR_BLOCK     14
#define OFFSET_15_IN_ERROR_BLOCK     15

/*=============================================================================*/
/* Following are all the Indexes and Lengths of the test-codes that 
   have Secondary Errors. 
   NOTE : Pay attention on the following details :
   ----    
       1) Not all the test-codes have such a Secondary-Error.
	   2) If you add/delete any Second Message error, you have to update the
	      appropriate Index&Len constants.
	   3) If you add/delete/change any new Index/Len Sec Block error you have
	      to update the INDX_MAX_SECONDARY_ERROR define constant.
																			   */
/*=============================================================================*/
/* The Index and Length for test-code = 2, Style test. */
#define INDX_01_STYLE_DISK_SEC_ERR      0     /* The Index to the STYLE test error block */
#define LEN_01_STYLE_DISK_SEC_ERR       4     /* The Length of the STYLE test error block */

/* The Index and Length for test-code = 5, Seek-file test. */
#define INDX_02_SEEK_FILE_SEC_ERR  INDX_01_STYLE_DISK_SEC_ERR +  LEN_01_STYLE_DISK_SEC_ERR   /* The Index to the SEEK test error block */
#define LEN_02_SEEK_FILE_SEC_ERR        1					/* The Length of the SEEK test error block */

/* The Index and Length for test-code = 7, Read file test. */
#define INDX_03_READ_FILE_SEC_ERR  INDX_02_SEEK_FILE_SEC_ERR +  LEN_02_SEEK_FILE_SEC_ERR   /* The Index to the READ test error block */
#define LEN_03_READ_FILE_SEC_ERR        2					/* The Length of the READ test error block */

/* The Index and Length for test-code = 8, Close file test. */
#define INDX_04_CLOSE_FILE_SEC_ERR  INDX_03_READ_FILE_SEC_ERR +  LEN_03_READ_FILE_SEC_ERR   /* The Index to the CLOSE test error block */
#define LEN_04_CLOSE_FILE_SEC_ERR       2					/* The Length of the CLOSE test error block */

/* The Index and Length for test-code = 13, Multiple/Cre/Ren/Rem test. */
#define INDX_05_MUL_TEST_SEC_ERR  INDX_04_CLOSE_FILE_SEC_ERR +  LEN_04_CLOSE_FILE_SEC_ERR   /* The Index to the Mul/Cre/Ren/Rem test error block */
#define LEN_05_MUL_TEST_SEC_ERR        11					/* The Length of the Mul/Cre/Ren/Rem test error block */

/* The Index and Length for test-code = 14, Get Directory Structe test. */
#define INDX_06_GET_DIR_STRUCT_SEC_ERR  INDX_05_MUL_TEST_SEC_ERR +  LEN_05_MUL_TEST_SEC_ERR   /* The Index to the Get Dir Structe test error block */
#define LEN_06_GET_DIR_STRUCT_SEC_ERR   3					/* The Length of the Get Dir Structe test error block */

/* The Index and Length for test-code = 15, Fill Disk test. */
#define INDX_07_FILL_DISK_SEC_ERR  INDX_06_GET_DIR_STRUCT_SEC_ERR +  LEN_06_GET_DIR_STRUCT_SEC_ERR   /* The Index to the Fill Disk test error block */
#define LEN_07_FILL_DISK_SEC_ERR        3					/* The Length of the Fill Disk test error block */

/* The Index and Length for test-code = 18, Create Files test. */
#define INDX_08_CREATE_FILES_SEC_ERR  INDX_07_FILL_DISK_SEC_ERR +  LEN_07_FILL_DISK_SEC_ERR   /* The Index to the Create Files test error block */
#define LEN_08_CREATE_FILES_SEC_ERR     2					/* The Length of the Create Files test error block */

/* The Index and Length for test-code = 19, Invalid Handle test. */
#define INDX_09_INV_HANDLE_SEC_ERR  INDX_08_CREATE_FILES_SEC_ERR +  LEN_08_CREATE_FILES_SEC_ERR   /* The Index to the Invalid Handle test error block */
#define LEN_09_INV_HANDLE_SEC_ERR       5					/* The Length of the Invalid Handle test error block */

/* The Index and Length for test-code = 23, Multiple Threads test. */
#define INDX_10_MUL_THREADS_SEC_ERR  INDX_09_INV_HANDLE_SEC_ERR +  LEN_09_INV_HANDLE_SEC_ERR   /* The Index to the Multiple Threads test error block */
#define LEN_10_MUL_THREADS_SEC_ERR      7					/* The Length of the Multiple Threads test error block */

/* The Index and Length for test-code = 28, Allocate Space test. */
#define INDX_11_ALOC_SPACE_SEC_ERR  INDX_10_MUL_THREADS_SEC_ERR +  LEN_10_MUL_THREADS_SEC_ERR   /* The Index to the Allocate Space test error block */
#define LEN_11_ALOC_SPACE_SEC_ERR       6					/* The Length of the Allocate Space test error block */

/* The Index and Length for test-code = 29, Write MPEG stream test. */
#define INDX_12_WRITE_MPEG_SEC_ERR  INDX_11_ALOC_SPACE_SEC_ERR +  LEN_11_ALOC_SPACE_SEC_ERR   /* The Index to the Write MPEG test error block */
#define LEN_12_WRITE_MPEG_SEC_ERR       6					/* The Length of the Write MPEG test error block */

/* The Index and Length for test-code = 30, Read MPEG stream test. */
#define INDX_13_READ_MPEG_SEC_ERR  INDX_12_WRITE_MPEG_SEC_ERR +  LEN_12_WRITE_MPEG_SEC_ERR   /* The Index to the Reead MPEG test error block */
#define LEN_13_READ_MPEG_SEC_ERR        7					/* The Length of the Read MPEG test error block */

/* The Index and Length for test-code = 36, File Divide test. */
#define INDX_14_FILE_DIVIDE_SEC_ERR  INDX_13_READ_MPEG_SEC_ERR +  LEN_13_READ_MPEG_SEC_ERR   /* The Index to the File Divide test error block */
#define LEN_14_FILE_DIVIDE_SEC_ERR      2					/* The Length of the File Divide test error block */

/* The Index and Length for test-code = 37, File-System Automatic tests. */
#define INDX_15_FS_AUTO_TESTS_ERR  INDX_14_FILE_DIVIDE_SEC_ERR +  LEN_14_FILE_DIVIDE_SEC_ERR   /* The Index to the File-System Automatic tests error block */
#define LEN_15_FS_AUTO_TESTS_ERR		11				/* The Length of the File-System Automatic tests error block */

/* The Index and Length for test-code = 205, Run user scripts of set&get Power-State test. */
#define INDX_16_SCRIPT_PWR_STAT_SEC_ERR  INDX_15_FS_AUTO_TESTS_ERR +  LEN_15_FS_AUTO_TESTS_ERR   /* The Index to the Script Power-State test error block */
#define LEN_16_SCRIPT_PWR_STAT_SEC_ERR  2					/* The Length of the Script Power-State test error block */

/* The Index and Length for General errors as OS failures. */
#define INDX_99_GEN_FAIL_SEC_ERR  INDX_16_SCRIPT_PWR_STAT_SEC_ERR +  LEN_16_SCRIPT_PWR_STAT_SEC_ERR   /* The Index to the General failure error block */
#define LEN_99_GEN_FAIL_SEC_ERR         3					/* The Length of the General failure error block */

#define INDX_MAX_SECONDARY_ERROR      INDX_99_GEN_FAIL_SEC_ERR + LEN_99_GEN_FAIL_SEC_ERR  /* Max second errors */

/* =================================================================== */
/* This section should be initialized only by the FSBASTESTS.c module. */
/* =================================================================== */
#ifdef FSBASTESTS_C   

typedef struct
{
	unsigned long error_code;
	char		 *error_msg;
} error_dbg_msg;

/* This is the secondary Error messages array and relative constants for the File-System tests. 
   It contains the error-codes and messages for part of FS tests that should detect messages 
   during the File-System test. Note that not all the FS tests have secondary Error messages.
   The Error-code will be related to the main error-code. That is, if the main error-code
   was "10500", then the second error-code will be "10501", "10502",etc.
   For each second error-messages block there will be 2 defoned constants :
     1) Index - an index to beginning of the error block.
     2) Length - the number of error messages for this error block.
   For example Index and Length for the 18th test-code, create many files :
     1) Index  : INDX_07_CREAT_FILES_SEC_ERR = 26
	 2) Length : LEN_07_CREAT_FILES_SEC_ERR = 3
*/
/*==================================================*/
/* The Secondary Error array messages & error-codes */
/*==================================================*/
error_dbg_msg HARM_FS_SECOND_ERROR_PRINT_MSG [INDX_MAX_SECONDARY_ERROR] =
     {
		 /* Secondary Error Block #1 */
		 {10201, "STYLE DISK - During making directory : "},			/* Err STYLE DISK - Mkdir */
		 {10202, "STYLE DISK - During setting CWD : "},					/* Err STYLE DISK - setCWD */
		 {10203, "STYLE DISK - During opening file : "},				/* Err STYLE DISK - open file */
		 {10204, "STYLE DISK - During closing file : "},				/* Err STYLE DISK - close file */

		 /* Secondary Error Block #2 */
		 {10501, "SEEK FILE - During converting filename to handle."},	/* Err Seek File - Filename to Handle */

		 /* Secondary Error Block #3 */
		 {10701, "READ FILE - During seek file."},						/* Err Read file - seek file */
		 {10702, "READ FILE - Mismatch during compare. "},				/* Err Read file - mis during compare */

		 /* Secondary Error Block #4 */
		 {10801, "CLOSE FILE - During CLOSE. "},						/* Err Close file - During close */
		 {10802, "CLOSE FILE - File is not opened. "},					/* Err Close file - File is not open */

		 /* Secondary Error Block #5 */
		 {11301, "MULTIPLE TEST - During making dir "},					/* Err Multiple test - During MkDir  */
		 {11302, "MULTIPLE TEST - During removing dir "},				/* Err Multiple test - During RmDir  */
		 {11303, "MULTIPLE TEST - During renaming  "},					/* Err Multiple test - During Rename  */
		 {11304, "MULTIPLE TEST - During setting CWD  "},				/* Err Multiple test - During set CWD  */
		 {11305, "MULTIPLE TEST - During creating file  "},				/* Err Multiple test - During creating file  */
		 {11306, "MULTIPLE TEST - During closing file  "},				/* Err Multiple test - During closing file  */
		 {11307, "MULTIPLE TEST - During deleting file  "},				/* Err Multiple test - During deleting file  */
		 {11308, "MULTIPLE TEST - During writing to file  "},			/* Err Multiple test - During writing file  */
		 {11309, "MULTIPLE TEST - During seeking file  "},				/* Err Multiple test - During seeking file  */
		 {11310, "MULTIPLE TEST - During reading file  "},				/* Err Multiple test - During reading file  */
		 {11311, "MULTIPLE TEST - During setting dir  "},				/* Err Multiple test - During setting dir  */

		 /* Secondary Error Block #6 */
		 {11401, "GET DIR STRUCT - During getting first dir  "},			/* Err Get Dir Struct - During GFirst  */
		 {11402, "GET DIR STRUCT - During setting CWD  "},				/* Err Get Dir Struct - During set CWD  */
		 {11403, "GET DIR STRUCT - During Get Dir Struct  "},			/* Err Get Dir Struct - During Get Dir Struct  */

		 /* Secondary Error Block #7 */
		 {11501, "FILL DISK - During writting to file "},				/* Err Fill Disk - During write file  */
		 {11502, "FILL DISK - During deleting file "},					/* Err Fill Disk - During delete file  */
		 {11503, "FILL DISK - During disk free space, drive "},			/* Err Fill Disk - During free space  */

		 /* Secondary Error Block #8 */
		 {11801, "CREATE FILES - During creating file "},				/* Err Create Files - During create file  */
		 {11802, "CREATE FILES - During closing file "},				/* Err Create Files - During close file  */

		 /* Secondary Error Block #9 */
		 {11901, "INVALID HANDLE - During write file "},				/* Err Invalid Handle - During write file  */
		 {11902, "INVALID HANDLE - During read file "},					/* Err Invalid Handle - During read file  */
		 {11903, "INVALID HANDLE - During seek file "},					/* Err Invalid Handle - During seek file  */
		 {11904, "INVALID HANDLE - During close file "},				/* Err Invalid Handle - During close file  */
		 {11905, "INVALID HANDLE - During get free cont block "},		/* Err Invalid Handle - During get freecont blocks  */

		 /* Secondary Error Block #10 */
		 {12301, "MULTIPLE THREADS - During handling semaphore "},		/* Err Multiple Threads - During handling sem  */
		 {12302, "MULTIPLE THREADS - During creating process "},		/* Err Multiple Threads - During creating process  */
		 {12303, "MULTIPLE THREADS - During setting directory "},		/* Err Multiple Threads - During set dir  */
		 {12304, "MULTIPLE THREADS - During removing directory "},		/* Err Multiple Threads - During remove dir  */
		 {12305, "MULTIPLE THREADS - During making directory "},		/* Err Multiple Threads - During make dir  */
		 {12306, "MULTIPLE THREADS - During running one of tasks "},	/* Err Multiple Threads - During run one of tasks  */
		 {12307, "MULTIPLE THREADS - During running  "},				/* Err Multiple Threads - During task # step #  */

		 /* Secondary Error Block #11 */
		 {12801, "ALLOCATE SPACE - During opening file "},				/* Err Allocate Space - During open file  */
		 {12802, "ALLOCATE SPACE - During malloc call "},				/* Err Allocate Space - During malloc proc  */
		 {12803, "ALLOCATE SPACE - During getting free cont blocks "},	/* Err Allocate Space - During get-free-cont  */
		 {12804, "ALLOCATE SPACE - During closing file "},				/* Err Allocate Space - During close file  */
		 {12805, "ALLOCATE SPACE - During getting cont alloc block "},	/* Err Allocate Space - During open file  */
		 {12806, "ALLOCATE SPACE - LBA mismatch. "},					/* Err Allocate Space - LBA mismatch  */

		 /* Secondary Error Block #12 */
		 {12901, "WRITE MPEG - During getting free cont blocks. "},		/* Err Write MPEG - During get cont free blocks  */
		 {12902, "WRITE MPEG - During writting stream. "},				/* Err Write MPEG - During write stream  */
		 {12903, "WRITE MPEG - During converting filename to handle. "},/* Err Write MPEG - During convert filename to handle  */
		 {12904, "WRITE MPEG - During flush. "},						/* Err Write MPEG - During flush  */
		 {12905, "WRITE MPEG - During getting status. "},				/* Err Write MPEG - During get stat  */
		 {12906, "WRITE MPEG - During setting size. "},					/* Err Write MPEG - During set size  */

		 /* Secondary Error Block #13 */
		 {13001, "READ MPEG - During getting cont alloc blocks. "},		/* Err Read MPEG - During get cont alloc blocks  */
		 {13002, "READ MPEG - During reading. "},						/* Err Read MPEG - During read  */
		 {13003, "READ MPEG - Invalid header. "},						/* Err Read MPEG - Invalid header  */
		 {13004, "READ MPEG - Invalid first char. "},					/* Err Read MPEG - Invalid first char  */
		 {13005, "READ MPEG - Invalid second char. "},					/* Err Read MPEG - Invalid second char  */
		 {13006, "READ MPEG - Invalid third char. "},					/* Err Read MPEG - Invalid third char  */
		 {13007, "READ MPEG - Invalid fourth char. "},					/* Err Read MPEG - Invalid fourth char  */

		 /* Secondary Error Block #14 */
		 {13601, "FILE DIVIDE - Wrong file type. "},					/* Err File Divide - Wrong file type  */
		 {13602, "FILE DIVIDE - During converting file to handle in "},	/* Err File Divide - Wrong file type  */

		 /* Secondary Error Block #15 */
		 {13701, "FS AUTO-TEST - During setting directory "},			/* Err FS Automatic test - During setting dir  */
		 {13702, "FS AUTO-TEST - Filename not found - "},				/* Err FS Automatic test - File not fount  */
		 {13703, "FS AUTO-TEST - During seeking file "},				/* Err FS Automatic test - During seeking file  */
		 {13704, "FS AUTO-TEST - During reading file "},				/* Err FS Automatic test - During reading file  */
		 {13705, "FS AUTO-TEST - During closing file "},				/* Err FS Automatic test - During closing file */
		 {13706, "FS AUTO-TEST - In Get First Dir "},					/* Err FS Automatic test - In GFirst function */
		 {13707, "FS AUTO-TEST - In Get Next Dir "},					/* Err FS Automatic test - In GNext function */
		 {13708, "FS AUTO-TEST - Unexpected Dir/File "},				/* Err FS Automatic test - Unexpected dir/file */
		 {13709, "FS AUTO-TEST - During opening file "},				/* Err FS Automatic test - During opening file */
		 {13710, "FS AUTO-TEST - File size isn't valid "},				/* Err FS Automatic test - File size isn't valid*/
		 {13711, "FS AUTO-TEST - Time of read is invalid "},			/* Err FS Automatic test - Invalid read time */

		 /* Secondary Error Block #16 */
		 {17501, "PWR STATE SCRIPTS - During get Power-State. "},		/* (#205/75) - Err Pwr-Stat Script - get power-state */
		 {17502, "PWR STATE SCRIPTS - During set Power-State. "},		/* (#205/75) - Err Pwr-Stat Script - set power-state */

		 /* Secondary Error Block #99 - General Faulires */
		 {19901, "GENERAL ERROR - During handling semaphore "},			/* Err General Errors - During handling sem  */
		 {19902, "GENERAL ERROR - During writting a stream. "},			/* Err General Errors - During write stream  */
		 {19903, "GENERAL ERROR - During reading a stream. "}			/* Err General Errors - During read stream  */
	 };

#endif /* FSBASTEST_C */

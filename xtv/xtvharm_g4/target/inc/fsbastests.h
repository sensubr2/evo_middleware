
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
*  File Name           : fsbastests.h
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : Building blocks for file system testing purposes.
*                        This h file is splited from the "fstests.h" file, in order to
*                        match the splitting of the "fstests.c" file to 3 parts.
*                        The origin file is taken from the version 3.10d in VSS.
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 7 $$Author: Ysabban $$Date: 8/29/05 5:34p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc/fsbastests.h $Author: SWaksman
*$Date: 8/29/05 5:34p $Modtime:
*$Revision: 7 $Workfile:
*$History: fsbastests.h $ 	File history, VSS format
 * 
 * *****************  Version 7  *****************
 * User: Ysabban      Date: 8/29/05    Time: 5:34p
 * Updated in $/XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc
 * 
 * *****************  Version 6  *****************
 * User: Ysabban      Date: 8/11/05    Time: 3:52p
 * Updated in $/XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc
 * 
 * *****************  Version 5  *****************
 * User: Ysabban      Date: 8/11/05    Time: 3:47p
 * Updated in $/XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc
 * 
 * *****************  Version 4  *****************
 * User: Ysabban      Date: 8/11/05    Time: 3:43p
 * Updated in $/XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc
 * 
 * *****************  Version 3  *****************
 * User: Obental      Date: 7/11/05    Time: 3:08p
 * Updated in $/XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc
 * 
 * *****************  Version 2  *****************
 * User: Obental      Date: 7/10/05    Time: 6:06p
 * Updated in $/XTV/XTVHarmonizer/HarmG4/Target/harmonizer/inc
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
#include "xtvfsapi.h"

#ifdef HARM_HDD_HEALTH_SUPPORT
#include "xtvhd.h"        /*  Itzik: this this should be delete after you insert the new FS */
#include "xtvhdtests.h"
#endif


/********************************************************************\
\ DEFINITIONS
\********************************************************************/

typedef short            fileType;

#define DATA			0x0001
#define MPEG			0x0002
#define LOOPING			0x0004

#define PAGESIZE        2048
#define LBA_SIZE		0x200U
#define CHUNK			(32L*LBA_SIZE)	/*(47L*LBA_SIZE)*/	/*47Kb/2 (188 packets compatible) for DMA operation*/
#define BUFFERMAXSIZE	(CHUNK*0x2L)	/*1/2 Mb+(188 packets compatible) max size for cluster*/
#define CLUSTER_SIZE    32768
#define KB              1024
#define MB              KB*KB
#define MODE            XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS
#ifndef HDD_LOW_TEST
#define OPERATION_NUMBER 1
#else
#define OPERATION_NUMBER 167714
#endif
#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
#define TEST_FILE_NAME "B:\\XXX"
#else
#define TEST_FILE_NAME "A:\\XXX"
//static	char FileName1[15] = "A:\\XXX";
#endif
/********************************************************************\
\ FUNCTION PROTOTYPES
\********************************************************************/

/*Section A - Function For Testing Procedures :*/

/*========================================================================*/
XTVFSSTATUS FSTests_CleanDisk(void);
/*
\Description : #1 . Clean disk before creating new pattern
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_Style(int diskstyle);
/*
\Description : #2 . Styling the disk as one of the disk styles.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_Mkdir(char *path);
/*
\Description : #3 . Creating directory
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_CreateFile(char *filename,fileType type, xtvfsFile *handle);
/*
\Description : #4 . Creating file
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_OpenAndSeek(char *filename,XI64* offset,int origin,XI64* result);
/*
\Description : #5 . Seeking in a file
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
long FSTests_OpenAndWrite(char *filename,long unitsize,long unitsnumber,char *whichBuffer);
/*
\Description : #6 . Writing to a file
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
unsigned long FSTests_OpenAndRead(char *filename,int numbytes,int numofreads,int compare,char *whichBuffer);
/*
\Description : #7 . Reading from a file
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_CloseFile(char *filename,xtvfsFile *handle);
/*
\Description : #8 . Closing opened file
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_Rmdir(char *path);
/*
\Description : #9 . Remove directory.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_DelFile(char *filename);
/*
\Description : #10 . Delete file.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_Rename(char *oldfilename,char *newfilename, xtvfsFile *handle);
/*
\Description : #11 . Rename file.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_SetDirectory(char *path);
/*
\Description : #12 . Set the current working directory.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_Flush(char *filename , long user_handle);
/*
\Description : #16 . Read mpeg file through DMA
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_OpenFile(char *filename,xtvfsFile *handle,xtvfsMode mode);
/*
\Description : #17 . Open file already exist
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_GFirst(xtvfsStatusObject *statobj , char *pattern);
/*
\Description : #20 . Get first entry in directory
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_GNext(xtvfsStatusObject *statobj);
/*
\Description : #21 . Get next entry in directory
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_GDone(xtvfsStatusObject *statobj);
/*
\Description : #22 . Free resources of directory status object
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_IsDir(char *path,Nboolean *b_dir);
/*
\Description : #24 . Check if the file is a directory.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_Stat(char *filename,XTVFSFileStatus *info);
/*
\Description : #25 . Get status of the file attribute
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_GetFreeBlocks(char *filename,XI64* numblocks,LBA *lba);
/*
\Description : #26 . Get LBA of free contiguous blocks for DMA 
                     write operation.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_GetAllocatedBlocks(char *filename,XI64* offset,XI64 *numblocks,LBA *lba);
/*
\Description : #27 . Get LBA of allocated blocks for DMA read operation.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_DiskInfo(char* drive , XTVFSSpaceInfo *diskInfo );
/*
\Description : #32 . Returns disk information.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/

/* For the PVOD feature there is more information that should be displayed.
   That is, the total Hidden space and the Release space.                    */
#ifdef PVOD_HIDDEN_FEATURE
/*========================================================================*/
XTVFSSTATUS FSTests_Hidden_DiskInfo(char* drive , XTVFSHiddenSpaceInfo *Hidden_DiskInfo );
/*
\Description : #32 . Returns Hidden disk information for PVOD feature ONLY.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/
#endif

/*========================================================================*/
XTVFSSTATUS FSTests_GetLastError(void);
/*
\Description : #35 . Returns last error.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_FileDivide(char *filename, XULONG size, int fileType, char *newFileName);
/*
\Description : #36 . Chop head of file into a new file (for RB usage).
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/* power state functions */
#ifdef HARM_POWER_STATE_SUPPORT

/*========================================================================*/
XTVFSSTATUS FSTests_AttachPowerObserver(void);
/*
\Description : #200 . Initialize the power state callback.(the callback is fstests internal)
                      ask XTVFS to call callback on every power state change
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_SetPowerState(					
				char			*driveName,		/* "a" */
				XTV_POWER_STATE powerState
				); 
/*
\Description : #201 . Set the power state to one of the available states.
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
XTVFSSTATUS FSTests_GetPowerState(					
				char			*driveName,		/* "a" */
				XTV_POWER_STATE *powerState
				); 	
/*
\Description : #202 . Get the current power state. 
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/
		

/*========================================================================*/
XTVFSSTATUS FSTests_GetAvailablePowerStates(
				char			*driveName,		/* "a" */
				int				*powerStates		/* out, ORed supported power states */
				); 
/*
\Description : #203 . Ask XTVFS which power states are supported
\Returns : XTVFS_SUCCEED if ok, other if error.
\*========================================================================*/


/*========================================================================*/
int FSTests_PowerReady(
				char			*driveName,		/* "a" */
				XTV_POWER_STATE powerState
				);
/*
\Description : #204 . Returns 1 if powerState enables IO operations, 0 otherwise.
\Returns : 1 if powerState enables IO operations, 0 otherwise.
\*========================================================================*/

#endif /* HARM_POWER_STATE_SUPPORT */

#ifdef HARM_HDD_HEALTH_SUPPORT
/*****************************************************************************\
\HDD Health Test - Public definithions
\*****************************************************************************/
#define XHARM_HDD_HEALTH_TEST_MAX_NUM_REGIONS  XHDDTEST_MAX_NUM_REGIONS
    
typedef struct _HDDHealthTest_LBASection
{
	XULONG LbaStart;
	XULONG LbaSize;
} HDDHealthTest_LBASection;

typedef struct _HDDHealthTest_LBARegions
{
	HDDHealthTest_LBASection  LbaSection[XHARM_HDD_HEALTH_TEST_MAX_NUM_REGIONS];
} HDDHealthTest_LBARegions;


/*****************************************************************************\
\HDD Health Test - Public functions
\*****************************************************************************/

/*============================================================================*\
  \Function FSTests_HDDHealthTest_SupportedTest
  \Description: #300 . Get a bit mask of the supported test by the driver
  \Parameters:
	_in_	None
  \Returns: X_OK     - Succeed to run the test.
            X_ERROR  - Failed to run the test
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_SupportedTest();

/*============================================================================*\
  \Function FSTests_HDDHealthTest_ShortTest
  \Description: #301 . Run HDD Health Short test
  \Parameters:
	_in_	synchronize - XTRUE,  the function is synchronize, the function will
	                              return after the test is finished. (and print the result)
						- XFALSE, the function is not synchronize, the function will
						          return immediately. the result will be get in a callback function

  \Returns: X_OK     - Succeed to run the test if synchronize,
                       or Succeed to start runnig the test if not synchronize.
            X_ERROR  - Failed to run the test
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_ShortTest(XBOOL synchronize);

/*============================================================================*\
  \Function FSTests_HDDHealthTest_ExtendedTest
  \Description: #302 . Run HDD Health Extended test
  \Parameters:
	_in_	synchronize - XTRUE,  the function is synchronize, the function will
	                              return after the test is finished. (and print the result)
						- XFALSE, the function is not synchronize, the function will
						          return immediately. the result will be get in a callback function

  \Returns: X_OK     - Succeed to run the test if synchronize,
                       or Succeed to start runnig the test if not synchronize.
            X_ERROR  - Failed to run the test
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_ExtendedTest(XBOOL synchronize);

/*============================================================================*\
  \Function FSTests_HDDHealthTest_SelectiveTest
  \Description: #303 . Run HDD Health Selective test
  \Parameters:
	_in_	synchronize - XTRUE,  the function is synchronize, the function will
	                              return after the test is finished. (and print the result)
						- XFALSE, the function is not synchronize, the function will
						          return immediately. the result will be get in a callback function
			SelectionCount - number of LBA regions in the disk (up to XHDDTEST_MAX_NUM_REGIONS)
			LbaRegions     - contaion the LBA regions to be tested

  \Returns: X_OK     - Succeed to run the test if synchronize,
                       or Succeed to start runnig the test if not synchronize.
            X_ERROR  - Failed to run the test
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_SelectiveTest(XBOOL synchronize,XULONG SelectionCount, HDDHealthTest_LBARegions* LbaRegions);

/*============================================================================*\
  \Function FSTests_HDDHealthTest_LowLevelFormatTest
  \Description: #304 . Run HDD Health Low Level Format test
  \Parameters:
	_in_    None

  \Returns: X_OK     - Succeed to run the test.
            X_ERROR  - Failed to run the test.
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_LowLevelFormatTest();

/*============================================================================*\
  \Function FSTests_HDDHealthTest_GetSupportedInfo
-  \Description: #305 . Run HDD Health Get Supported Info test,
                       Print a bit mask of the supported info
  \Parameters:
	_in_    None

  \Returns: X_OK     - Succeed to run the test.
            X_ERROR  - Failed to run the test.
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_GetSupportedInfo();

/*============================================================================*\
  \Function FSTests_HDDHealthTest_GetSmartAttributes
  \Description: #306 . Run HDD Health Get Smart Attributes test,
                       Print all S.M.A.R.T Atributes
  \Parameters:
	_in_    None

  \Returns: X_OK     - Succeed to run the test.
            X_ERROR  - Failed to run the test.
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_GetSmartAttributes();

/*============================================================================*\
  \Function FSTests_HDDHealthTest_GetTemperature
  \Description: #307 . Run HDD Health Get Temperature test,
                       Print the Temperature of the disk (current nim and max)
  \Parameters:
	_in_    None

  \Returns: X_OK     - Succeed to run the test.
            X_ERROR  - Failed to run the test.
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_GetTemperature();

/*============================================================================*\
  \Function FSTests_HDDHealthTest_GetDiskID
  \Description: #308 . Run HDD Health Disk ID test,
                       Print the Disk ID
  \Parameters:
	_in_    None

  \Returns: X_OK     - Succeed to run the test.
            X_ERROR  - Failed to run the test.
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_GetDiskID();

/*============================================================================*\
  \Function FSTests_HDDHealthTestAbort
  \Description: #309. abort  HDD Healt tests (if running) 
  \Parameters:-

  \Returns X_ERROR      - if *result = XHDDTEST_NO_TEST_RUN or *result =  XHDDTEST_ABORT_ERROR
           X_OK         - if *result = XHDDTEST_ABORTED     or *result =  XHDDTEST_NOT_ABORTED.
\*============================================================================*/
XSTATUS FSTests_HDDHealthTestAbort();

#endif /*HARM_HDD_HEALTH_SUPPORT*/


/* Section B - Internal service functions */

/*========================================================================*/
XTVFSSTATUS Check_Ret_Code(XTVFSSTATUS fs_code);
/*
\Description : Checks the fs_code for possible error and returns (if any)
				a new FS error code
\Parameters: 
	_in_	fs_code	- The current File-System return code.

\Returns : XTVFSSTATUS..
\*========================================================================*/

/*========================================================================*/
void FSSecErrmsgHandler(int error_block_idx, int error_block_offset, const char *str);
/*
  \Function FSSecErrmsgHandler
  \Description: Print the Secondary Error messages for the test-codes.
  \Parameters:
	_in_	error_block_idx		- The pointer to the begining of the Second Error block.
	_in_	error_block_offset	- The offset in the block of the Secondary Error message.
	_in_	str					- The string that should be added to the Error message.
  \Returns: int.
\*========================================================================*/

/*========================================================================*/
 int FileIsOpen(char *filename,xtvfsFile *handle);
/*
  \Function FileIsOpen
  \Description: Returns 1 if the file is open, 0 otherwise.
  \Parameters:
	_in_	filename	- The file name to be checked.
	_out_	handle		- The file identifier.
  \Returns: int.
\*========================================================================*/

/*========================================================================*/
XTVFSSTATUS NameToHandle(char *filename,xtvfsFile *handle,xtvfsMode mode);
/*
  \Function NameToHandle
  \Description: Checks if the file is open. If not open open it.
				Used only by read & write
  \Parameters:
	_in_	filename	- The file name.
	_out_	handle		- The file identifier.
	_in_	mode		- The file mode.
  \Returns: XTVFSSTATUS.
\*========================================================================*/

/*============================================================================*/
void FSTestsPrintVer(void);
/*
  \Function FSTestsPrintVer
  \Description: Prints the version details.
  \Parameters: None
  \Returns: None.
\*============================================================================*/

/*============================================================================*/
XTVFSSTATUS Run_FS_API_Test(char *filename,fileType type);
/*
  \Function Run_FS_API_Test
  \Description: Checks if the file is open. If not open open it.
				Used only by read & write
  \Parameters:
	_in_	filename	- The file name.
	
  \Returns: XTVFSSTATUS.
\*========================================================================*/

XTVFSSTATUS Fill_1000_Folders_InFlash(char *filename);
XTVFSSTATUS Fill_1000_Files(char *filename,xtvfsMode mode);
PUBFUNC XTVFSSTATUS FSTests_API(char *filename,xtvfsMode mode);
PUBFUNC XTVFSSTATUS Fill_5_MB_InFlash(xtvfsMode mode);
PUBFUNC XTVFSSTATUS Read_5_MB_InFlash(xtvfsMode mode);
PUBFUNC XTVFSSTATUS Fill_4_KB();
XTVFSSTATUS Read_4_KB();
PUBFUNC XTVFSSTATUS Fill_4_KB_From_32_MB_FileSize();
XTVFSSTATUS Read_4_KB_From_32_MB_File_Size();
XTVFSSTATUS ReadAndJumpFrom_32_MB_File_Size();
XTVFSSTATUS Read_32_MB_File_Size();
PUBFUNC XTVFSSTATUS fillAndJumpIn_32_MB_File_Size();
void FSTests_PowerStateCB(char	*driveName,	XTV_POWER_STATE powerState);

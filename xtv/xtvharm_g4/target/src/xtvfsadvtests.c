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
* \IMPLEMENTATION DETAILS : This file is created to support all the non-basic XTVFS 
*							Advanced File-System sub commands in the Harmonizer tool.
*							For example : it supports all the FS Phase 3.1 tests.
*							It based on the FsTests64 file. The origin file has been 
*							divided on 3 functional files :
*							1) FsBasTests (The current file).
*							2) FsAdvTests (Contains basic advanced tests).
*			----->			3) XTVFSAdvTests (Contains XTVFS advanced tests written
*											  by Shlomit Assis-Kachtan).
*                            These tests enable implementing the XTVFS tests on the 
*                           File-System ATP in order to check the File-System API for 
*							the QC team.
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : XTVFSAdvTests.c
*  Author              : Yoram Sabban
*
*  Originated          : 28/03/05
*
*  Following is the Harmonizer functions list included in this file : 
*	Phase 3_1 tests :
*	-----------------
*					FSTests_CutMultiTask
*					FSTests_Phase3_1
*					FSTests_Set_Preorder_size
*					FSTests_Get_Preorder_size
*					FSTests_GetMaxOpenedStreams
*					FSTests_CompareExtFileWithFAT
*					FSTests_CheckFreeSpaceListVsFAT
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 2 $$Author: Ysabban $$Date: 8/29/05 5:36p $
*
* \CHANGE HISTORY 
* 1) Yoram Sabban (29/03/05) - All the return code handling from XTVFS has changed
*							   to call the XTVFS_GetLastError proc only in the
*							   cases of : Open, Read, Write & Stat.
*							   In all other cases it simply return the origin 
*							   return code.
*
******************************************************************************/

/*****************************************************************************
\INCLUDE FILES
\*****************************************************************************/
/* System include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Project include files */
#include "xtvtypes.h"
#include "xporting.h"
#include "fsbastests.h"
#include "fsadvtests.h"
#include "xtvfsadvtests.h"
#include "xtvhd.h"
#ifdef PHASE_3_1
	#include "xtvfstest.h"
	#include "xtvfsdeltask.h"
#endif
#include "harmonizer.h"
#include "harmutil.h"
/*
#include "XCom.h"
#include "FileTransfer.h"
*/
#include "priorities.h"
/*
#include "XHDebug.h"
*/

/*****************************************************************************\
\Definitions
\*****************************************************************************/

#ifdef DSS_PLATFORM 
#ifdef ST5528
#define ALLOCATION_UNIT 2162688U
#define PACKET			132			/*size of one DSS packet*/
#else
#define ALLOCATION_UNIT 2129920U
#define PACKET			130			/*size of one DSS packet*/
#endif
#else
#define ALLOCATION_UNIT	1540096U	/*47*0x20*0x400 * ~1.5Mb for LBA request.*/
#define PACKET			188			/*size of one packet*/
#endif

#define	PRINTS_JUMP		10U
#define FSTESTSFULL		0x00000fff/*XTVFSSTATUS flag*/
#define LBA_SIZE		0x200U
#define CHUNK			(32L*LBA_SIZE)	/*(47L*LBA_SIZE)*/	/*47Kb/2 (188 packets compatible) for DMA operation*/
#define BUFFERMAXSIZE	(CHUNK*0x2L)	/*1/2 Mb+(188 packets compatible) max size for cluster*/
#define LBA_INC			(BUFFERMAXSIZE/LBA_SIZE)

/*
  Define parameters for the task.  The priority and stack size are based on
  suggestions by Shlomi Waksman, and may be changed in the future as needed.
 */
#define TASK_QUEUE_LENGTH		0x10
#define MULTI_THREADED_TEST_TASK_STACK_SIZE		HARM_TASK_STACK_SIZE /*6000 *(HARM_TASK_STACK_SIZE/3)*/

#define TEST_RUN				0x00000010
#define runRecordProc			0x00000001
#define runPlayProc				0x00000002
#define runCutProc				0x00000004
#define runSecondaryRecordProc	0x00000008

#ifdef PHASE_3_1

#define NUM_OF_FILES_IN_QUEUE		258
#define MAX_FILES_IN_QUEUE			256			/* Maximum allowed files in deletion queue*/
#define LARGE_FILE_SIZE				536870912	/* Each file will be 0.5GB */
#define FIFTEEN_GB_FILE_IN_CLUSTERS		10280	/* ~15GB in clusters = 15832186880 / ALLOCATION_UNIT*/
#define NUM_SINGLE_CLUSTERS			50			/* How many single clusters to have in test Phase3_1_FreeSpaceManager_2*/
#define NUM_CLUSTERS				2			/* How many clusters to allocate in teste Phase3_1_FreeSpaceManager_1*/

#define	_GROUP_ID_          XDEBUG_G_HARM
#define	_FILE_NAME_         "xtvfsadvtests.c"

unsigned long reservationSize;
XTVFSSTATUS Phase3_1_GetFreeSpace(XI64 *freeSpace);
XTVFSSTATUS Phase3_1_OpenWriteClose(int fileIndex,long numOfWriting, xtvfsMode mode);
XTVFSSTATUS Phase3_1_Deletion_1(void);
XTVFSSTATUS Phase3_1_FreeSpaceManager_1(void);
XTVFSSTATUS Phase3_1_FreeSpaceManager_2(void);
XTVFSSTATUS Phase3_1_FreeSpaceManager_3(void);
XTVFSSTATUS Phase3_1_Deletion_2(void);
XTVFSSTATUS Phase3_1_Extent_1(void);
XTVFSSTATUS Phase3_1_LowRead_lowWrite(void);
XTVFSSTATUS CheckFreeSpaceIsValid(void);
XTVFSSTATUS Phase3_1_DiskFreeSpace(void);
XTVFSSTATUS Phase3_1_Make256Files(void);
#endif /*PHASE_3_1*/

typedef int TASK_MSG;
unsigned long  NDS_OS_Time_Tick_Per_Sec (void);
void   NDS_OS_Time_Delay (unsigned long delay);

/*****************************************************************************\
\Constants
\*****************************************************************************/


/*****************************************************************************\
\Variables
\*****************************************************************************/

/* Buffers for read/write operations (for maxinmum 3 tasks). */
static char statBuff0[BUFFERMAXSIZE*4+16],statBuff1[BUFFERMAXSIZE+16];

static void	*SemCutMultiTask;
static char statBuff4[BUFFERMAXSIZE*4+16];
char*		MainRecordFileName = "REC1.STR";
char*		SecondaryRecordFileName = "REC2.STR";
char*		DataFileName = "DATA1";
int			Mode1, Mode2;
long		SizeToCut, SizeToCutFromData;

unsigned long writeReadBlockSize = ALLOCATION_UNIT*2;
unsigned long writeReadDataBlockSize = 32768;

int initFlag = 0;
XULONG act;

/*****************************************************************************\
\Functions Prototypes
\*****************************************************************************/
XTVFSSTATUS FSTests_MPEGStreamWrite_forCutMultiTask(char *filename,xtvfsFile handle,unsigned long usr_blocksize,int sleeptime,int numofwritings,char *whichBuffer);
XTVFSSTATUS FSTests_MPEGStreamRead_forCutMultiTask(char *filename,xtvfsFile handle,XI64* offset,unsigned long usr_blocksize,char *whichBuffer);
XSTATUS		CutMultiTaskMainProc (void);
static		X_NDS_OS_MAIN_FUNCTION Main_Record_Task;
static		X_NDS_OS_MAIN_FUNCTION Play_Task;
static		X_NDS_OS_MAIN_FUNCTION Cut_Task;
static		X_NDS_OS_MAIN_FUNCTION Secondary_Record_Task;
XULONG		HexString_to_XULONG (char *str);

static unsigned long	MultiTaskHandleMainRecord;
static unsigned long	MultiTaskHandlePlay;
static unsigned long	MultiTaskHandleCut;
static unsigned long	MultiTaskHandleSecondaryRecord;

/*----------------------------------------------------------------------------*\
  \Function FSTests_MPEGStreamWrite_forCutMultiTask
  \Description: Writes stream for the Multi task handler.
  \Parameters:
	_in_	filename		- The file name
	_in_	handle			- The file identifier
	_in_	usr_blocksize	- The user blocksize
	_in_	sleeptime		- The sleeptime between stream writing
	_in_	numofwritings	- The number of time to write.
	_in_	whichBuffer		- Currently is NULL.
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS FSTests_MPEGStreamWrite_forCutMultiTask(char *filename,xtvfsFile handle,unsigned long usr_blocksize,int sleeptime,int numofwritings,char *whichBuffer)
{
	int i;
	char *block;
	XTVFSSTATUS fs;
	unsigned long blocksize,numofpackets,l,b;
	LBA lba = -1;
	long hfilesize,long1;
	unsigned long lfilesize;
	XUCHAR res_str[HARM_MSG_DATA_LEN];
	XI64 alloc_unit_64,file_original_size64,null64,sum_file_size64,blocksize_module64,numofpackets64,buffermaxsize64;
	XTVFSFileStatus info;
	int delay=NDS_OS_Time_Tick_Per_Sec();

	blocksize=(usr_blocksize/LBA_SIZE)*LBA_SIZE; 

	block=whichBuffer;
	if(block==NULL)
		block=statBuff0;
	block=(char*)((((unsigned long)block+0x10)/0x10)*0x10); /*alignment*/

	memset(block,'*',BUFFERMAXSIZE);						/*Fill buffer with '*' */
	for(l=0;l<BUFFERMAXSIZE;l+=PACKET)						/* first byte for each DVB packet = 0x47*/
		block[l]=0x47;
	memcpy(block,"xharm",5);								/*first 5 bytes of the block = 'xharm' (block = 32KB)*/
	XI64SetLong(&null64,0,0);

	fs=XTVFS_stat(filename,&info);							/*Get the file's size in bytes */
	if(fs==XTVFS_SUCCEED)
		XI64Set(&file_original_size64,&info.st_size);
	else
		XI64Set(&file_original_size64,&null64);

	XI64SetLong(&buffermaxsize64,0,BUFFERMAXSIZE);			/*BUFFERMAXSIZE = 32KB*/
	XI64Div(&numofpackets64,&file_original_size64,&buffermaxsize64);	/*block counter*/
	XI64GetLong(&file_original_size64, (XLONG*)&hfilesize,(XULONG*) &lfilesize);
	XI64GetLong(&numofpackets64, (XLONG*)&long1,(XULONG*) &numofpackets);
															/*print the file size + the block counter*/
	sprintf((char*)res_str,"hfilesize=%ld, lfilesize=%lu, numofpackets=%ld\n",hfilesize,lfilesize,numofpackets);
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,res_str)!=X_OK)
			return XTVFS_ERROR;

	XI64SetLong(&alloc_unit_64, 0,ALLOCATION_UNIT);

	for (i=0;i<numofwritings;i++)
	{
		for(b=0,l=0;l<=(blocksize-1);)
		{
			if(!((unsigned long)((unsigned long)l%(unsigned long)ALLOCATION_UNIT)) && l<=(blocksize-1)) /*Asking for new allocation after the allocated space was filled 1540096/32KB (47 times)*/
			{
				fs=XTVFS_GetFreeContiguousBlocks (handle,&alloc_unit_64,&lba,NULL);						/*Allocationg sapce*/
				if(fs!=XTVFS_SUCCEED)
				{
					if(fs==XTVFS_ERROR)
					{
						fs=XTVFS_GetLastError();
						if(fs==XTVFS_SUCCEED)
							fs=XTVFS_ERROR;
					}
					sprintf((char*)res_str,"Returned status from XTVFS_GetFreeContiguousBlocks %ud !!!\n",fs);
					if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,res_str)!=X_OK)
						return XTVFS_ERROR;
					return fs;
				}

#ifdef FULL_RDWR_PRINTS
				sprintf((char*)res_str,"WRITE:file: %s, index: %lu, %lu bytes written, lba: %ld,writes number: %ld.\n",filename,b++,l,lba,i);
				if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=X_OK)
					return XTVFS_ERROR;
#else
				if(!(l%(PRINTS_JUMP*ALLOCATION_UNIT)))
				{
					sprintf((char*)res_str,"WRITE:file: %s, index: %lu, %lu bytes written, lba: %ld,writes number: %d.\n",filename,b++,l,lba,i);
					if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=X_OK)
						return XTVFS_ERROR;
				}
#endif
			}

			block[8]=(char)((numofpackets&0xff000000)>>24);
			block[9]=(char)((numofpackets&0x00ff0000)>>16);
			block[10]=(char)((numofpackets&0x0000ff00)>>8);
			block[11]=(char)(numofpackets&0x000000ff);

			l+=BUFFERMAXSIZE;
			numofpackets++;
			if(l<=blocksize)
			{
				StreamWriting(block,lba,BUFFERMAXSIZE);
				lba+=LBA_INC;
			}
		}
		if((unsigned long)((unsigned long)blocksize%(unsigned long)BUFFERMAXSIZE))
		{
			fs=(XTVFSSTATUS)StreamWriting(&block[0],lba,blocksize%BUFFERMAXSIZE);
			if(fs!=XTVFS_SUCCEED)
					return fs;
		}
		if (sleeptime>0)
			NDS_OS_Time_Delay (sleeptime*delay);

		fs=XTVFS_Flush(handle);
		if(fs!=XTVFS_SUCCEED)
			return (fs);

		fs=XTVFS_stat(filename,&info);
		if(fs!=XTVFS_SUCCEED)
			return (Check_Ret_Code(fs));

		if(blocksize%ALLOCATION_UNIT)
			XI64SetLong(&blocksize_module64,0,(ALLOCATION_UNIT-(blocksize%ALLOCATION_UNIT)));
		else
			XI64SetLong(&blocksize_module64,0,0);
		XI64Sub(&sum_file_size64,&info.st_size,&blocksize_module64);
		fs=XTVFS_SetSize(handle,&sum_file_size64);
		if(fs!=XTVFS_SUCCEED)
			return (fs);
	}

	return fs;
}

/*----------------------------------------------------------------------------*\
  \Function FSTests_MPEGStreamRead_forCutMultiTask
  \Description: The stream read function for the Multi task handler.
  \Parameters:
	_in_	filename		- The file name.
	_in_	handle			- The file identifier.
	_in_	offset			- The offset from the begining
	_in_	usr_blocksize	- The user block size.
	_in_	whichBuffer		- Currently is NULL.
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS FSTests_MPEGStreamRead_forCutMultiTask(char *filename,xtvfsFile handle,XI64* offset,unsigned long usr_blocksize,char *whichBuffer)
{
	char *block,tmpstr[10];
	XTVFSSTATUS fs;
	unsigned long blocksize,numblocks;
	unsigned long numofpackets,l,b;
	unsigned long loffset,ulong1;
	long dummy,hoffset;
	XUCHAR res_str[HARM_MSG_DATA_LEN];
	XI64 alloc_unit_64,offset64,sum64,file_original_size64,null64;
	LBA lba = -1;
	XTVFSFileStatus info;
    XSTATUS MsgStat;

	blocksize=(usr_blocksize/LBA_SIZE)*LBA_SIZE; 

	XI64SetLong(&null64,0,0);

	block=whichBuffer;
	if(block==NULL)block=statBuff0;

	XI64GetLong(offset, (XLONG*)&hoffset,(XULONG*) &loffset);
	numofpackets=loffset/BUFFERMAXSIZE;

	fs=XTVFS_stat(filename,&info); 
	if(fs==XTVFS_SUCCEED)
	{
		XI64Set(&file_original_size64,&info.st_size);

		if(!blocksize)
		{
			XI64Sub(&sum64,&info.st_size,offset);
			XI64GetLong(&sum64,&dummy, &blocksize);
		}
	}

	XI64SetLong(&alloc_unit_64, 0,ALLOCATION_UNIT);

	sprintf((char*)res_str,"Starting read operation. Parameters:\n");
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=X_OK)
			return XTVFS_ERROR;
	sprintf((char*)res_str,"Offset hi=%ld lo=%lu  blocksize=%lu  handle=%d\n",hoffset,loffset,blocksize,handle);
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=X_OK)
			return XTVFS_ERROR;

	for(b=0,l=0;l<blocksize;l+=BUFFERMAXSIZE)
	{
		if(!(l%ALLOCATION_UNIT))
		{
			XI64SetLong(&offset64, 0, l);
			XI64Add(&sum64,offset, &offset64);
			fs=XTVFS_GetContiguousAllocatedBlocks (handle,&sum64,&alloc_unit_64,&lba,NULL);
			if(fs!=XTVFS_SUCCEED)
			{
				if(fs==XTVFS_ERROR)
				{
					fs=XTVFS_GetLastError();
					if(fs==XTVFS_SUCCEED)
						fs=XTVFS_ERROR;
				}
				if(fs==XTVFS_E_EOF)
				{
					if(lba==-1)
					{
						sprintf((char*)res_str,"Status after XTVFS_GetContiguousAllocatedBlocks is: %ud lba=%ld.\n",fs,lba);
						if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=X_OK)
							return XTVFS_ERROR;
						return (XTVFSSTATUS)(FSTESTSFULL);
					}
				}
				else
				{
					sprintf((char*)res_str,"Status after XTVFS_GetContiguousAllocatedBlocks is: %ud lba=%ld.\n",fs,lba);
					if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=X_OK)
						return XTVFS_ERROR;
					return fs;
				}
			}
			XI64GetLong(&alloc_unit_64,(XLONG*)&dummy,(XULONG*) &numblocks);
			if((blocksize-l)>=ALLOCATION_UNIT && numblocks<ALLOCATION_UNIT)  /*The file has finished before we got to blocksize.*/
			{
				sprintf((char*)res_str,"Allocated only %lu bytes (instead of %d)\n",numblocks,ALLOCATION_UNIT);
				if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=X_OK)
					return XTVFS_ERROR;
			}
			else if((blocksize-l)<ALLOCATION_UNIT && numblocks<(blocksize-l))
			{
				sprintf((char*)res_str,"Allocated only %lu bytes (instead of %lu\n",numblocks,(blocksize-l));
				if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=X_OK)
					return XTVFS_ERROR;
				blocksize-=(ALLOCATION_UNIT-numblocks);
			}
			else /* everything is ok*/
			{
#ifdef FULL_RDWR_PRINTS
				XI64GetLong(&sum64,(XLONG*)&dummy,(XULONG*) &ulong1);
				sprintf((char*)res_str,"READ:file: %s, index: %lu, %lu bytes allocated, lba: %l,offset:hi: %ld lo: %lu.\n",filename,b++,numblocks,lba,dummy,ulong1);
				if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=X_OK)
					return XTVFS_ERROR;
#else
				if(!(l%(PRINTS_JUMP*ALLOCATION_UNIT)))
				{
					XI64GetLong(&sum64,(XLONG*)&dummy,(XULONG*) &ulong1);
					sprintf((char*)res_str,"READ:file: %s, index: %lu, lba: %ld,offset:hi: %ld lo: %lu.\n",filename,b++,lba,dummy,ulong1);
					if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=X_OK)
						return XTVFS_ERROR;
				}
#endif
			}
		}

			if(blocksize-l<BUFFERMAXSIZE)
				fs=(XTVFSSTATUS)StreamReading(block,lba,blocksize-l);
			else
				fs=(XTVFSSTATUS)StreamReading(block,lba,BUFFERMAXSIZE);
			if(fs!=XTVFS_SUCCEED)
				return fs;
			lba+=LBA_INC;
			if(memcmp(block,"xharm",5))
			{
				sprintf((char*)res_str,"Header is %s instead of %s.\n",strncpy(tmpstr,block,4),"xharm");
				MsgStat = SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return (XTVFS_ERROR);
			}
			if(block[8]!=(char)((numofpackets&0xff000000)>>24))
			{
				sprintf((char*)res_str,"First block character is : %d instead of %d after %lu bytes.\n",(int)block[8],(int)((numofpackets&0xff000000)>>24),l);
				MsgStat = SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return (XTVFS_ERROR);
			}
			if(block[9]!=(char)((numofpackets&0x00ff0000)>>16))
			{
				sprintf((char*)res_str,"Second packet char is : %d instead of %d after %lu bytes.\n",(int)block[9],(int)((numofpackets&0x00ff0000)>>16),l);
				MsgStat = SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return (XTVFS_ERROR);
			}
			if(block[10]!=(char)((numofpackets&0x0000ff00)>>8))
			{
				sprintf((char*)res_str,"Third packet char is : %d instead of %d after %lu bytes.\n",(int)block[10],(int)((numofpackets&0x0000ff00)>>8),l);
				MsgStat = SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return (XTVFS_ERROR);
			}
			if(block[11]!=(char)(numofpackets&0x000000ff))
			{
				sprintf((char*)res_str,"Fourth packet char is : %d instead of %d after %lu bytes.\n",(int)block[11],(int)(numofpackets&0x000000ff)/*(numofpackets>>12)&0x000000ff*/,l);
				MsgStat = SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return (XTVFS_ERROR);
			}
			numofpackets++;
	}

	return fs;
}
/*============================================================================*\
  \Function FSTests_CutMultiTask
  \Description: #42 . This test runs 4 tasks. Exercising the XTVFS_FileDivide API. 
					1. Main recording task
					2. Play task
					3. Divide file task
					4. Secondary recod task
  \Parameters:
	_in_	action	- Indicates which action should be done (Record, play ...).
	_in_	mode1	- File cut mode. 
					- If 1 : fix size to cut.
					- If 2 : size changes between 5 diff sizes.
	_in_	sizeToCut	- Size to cut in sectors
	_in_	mode2	- Destination 
					  - If 1 , cut to diff files.
					  - If 2 , cut to one file.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_CutMultiTask(char *action, int mode1, long sizeToCut, int mode2)
{
	char res_str[255];
	XSTATUS status = XTVFS_SUCCEED;

	act = HexString_to_XULONG(action);
/*	Mode1 - File cut mode:
	1 - Fix size to cut. Must enter the size.
	2 - Size changes between 5 different fixed sizes.*/
	Mode1 = mode1;

/*	Mode 2 - Destination:
	1 - Cut to different files.
	2 - Cut to one file.*/
	Mode2 = mode2;

	/*Size to cut in sectors, 1 sector = 512 bytes.*/
	SizeToCut = sizeToCut;
	/*Size to cut from data file is similar to the recording file. In data the allowed size is a multiple of 64 sectors.*/
	SizeToCutFromData = (sizeToCut / (ALLOCATION_UNIT/LBA_SIZE)) * 64;

	sprintf(res_str,"FSTests_CutMultiTask: action = 0X %0lX, mode1 = %d, size to cut = %ld, size to cut from data file = %ld, mode2 = %d.\n", act, mode1, sizeToCut, SizeToCutFromData, mode2);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

	sprintf(res_str,"FSTests_CutMultiTask: action = 0X %0lX\n", act);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	if (!initFlag)
	{
		status = CutMultiTaskMainProc();
		sprintf(res_str,"FSTests_CutMultiTask: CutMultiTaskMainProc() is running.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}

	return (XTVFSSTATUS)status;
}

/*----------------------------------------------------------------------------*\
  \Function CutMultiTaskMainProc
  \Description: The main multi task function, that runs all the 4 tasks 
				mentioned above.
  \Parameters: None.
  \Returns: XSTATUS.
\*----------------------------------------------------------------------------*/
XSTATUS CutMultiTaskMainProc()
{
	XTVFSSTATUS fs;
	int ResCreateProc;
	char res_str[255];
	xtvfsFile MainRecordFileHandle, SecondaryRecordFileHandle, DataFileHandle;
	xtvfsMode mode = XFS_MODE_WRITE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;

	initFlag = 1;

/*Creating two files rec1.STR and rec2.STR if the files doesn't exist.*/
	fs = FSTests_OpenFile(MainRecordFileName, &MainRecordFileHandle, mode);
	if(fs == XTVFS_SUCCEED)
	{
		sprintf(res_str,"Main_Record_Task: Opened rec1.STR for writing. Mode = %ld\n",mode);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"Main_Record_Task: ERROR - Failed openning rec1.STR for writing. Reason : %d.\n", fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return X_ERROR;
	}
	fs = FSTests_MPEGStreamWrite(MainRecordFileName,writeReadBlockSize,0,1,statBuff1);
	fs = FSTests_CloseFile(MainRecordFileName, &MainRecordFileHandle);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"CutMultiTaskMainProc: rec1.STR FSTests_CloseFile failed,\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return X_ERROR;
	}

	fs = FSTests_OpenFile(SecondaryRecordFileName, &SecondaryRecordFileHandle, mode);
	if(fs == XTVFS_SUCCEED)
	{
		sprintf(res_str,"Main_Record_Task: Opened rec2.STR for writing. Mode = %ld\n",mode);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"Main_Record_Task: ERROR - Failed openning rec2.STR for writing. Reason : %d.\n", fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return X_ERROR;
	}
	fs = FSTests_MPEGStreamWrite(SecondaryRecordFileName,writeReadBlockSize,0,1,statBuff1);
	fs = FSTests_CloseFile(SecondaryRecordFileName, &SecondaryRecordFileHandle);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"CutMultiTaskMainProc:  rec1.STR FSTests_CloseFile failed,\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return X_ERROR;
	}

	fs = FSTests_CreateFile(DataFileName,DATA,&DataFileHandle);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"CutMultiTaskMainProc: data1 FSTests_CreateFile failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return X_ERROR;
	}
	fs = FSTests_CloseFile(DataFileName, &DataFileHandle);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"CutMultiTaskMainProc: data1 FSTests_CloseFile failed,\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return X_ERROR;
	}

/*Creating all four processes.*/
    X_NDS_OS_CreateSemaphore(&SemCutMultiTask,0);
    ResCreateProc = X_NDS_OS_CreateProcess(   "Main_Record",
											Main_Record_Task,
                                            XTVHARMONIZER_PRIORITY_8,
											MULTI_THREADED_TEST_TASK_STACK_SIZE,
											TASK_QUEUE_LENGTH,
											sizeof(TASK_MSG),
											&MultiTaskHandleMainRecord);
    if (ResCreateProc == X_NDS_OS_STATUS_OK)
	{
		sprintf(res_str,"FSTests_CutMultiTaskMainProc: Main Record task was created successfully.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"FSTests_CutMultiTaskMainProc: ERROR - Main Record task creation failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
        X_NDS_OS_ReleaseSemaphore(SemCutMultiTask);
		return X_ERROR;
	}

    ResCreateProc = X_NDS_OS_CreateProcess(   "Play",
											 Play_Task,
                                             XTVHARMONIZER_PRIORITY_10,
											 MULTI_THREADED_TEST_TASK_STACK_SIZE,
											 TASK_QUEUE_LENGTH,
											 sizeof(TASK_MSG),
											 &MultiTaskHandlePlay);

    if (ResCreateProc == X_NDS_OS_STATUS_OK)
	{
		sprintf(res_str,"FSTests_CutMultiTaskMainProc: Play task was created successfully.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"FSTests_CutMultiTaskMainProc: ERROR - Play task creation failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
        X_NDS_OS_ReleaseSemaphore(SemCutMultiTask);
		return X_ERROR;
	}

    ResCreateProc = X_NDS_OS_CreateProcess(   "Cut",
											 Cut_Task,
                                             XTVHARMONIZER_PRIORITY_11,
											 MULTI_THREADED_TEST_TASK_STACK_SIZE,
											 TASK_QUEUE_LENGTH,
											 sizeof(TASK_MSG),
											 &MultiTaskHandleCut);
    if (ResCreateProc == X_NDS_OS_STATUS_OK)
	{
		sprintf(res_str,"FSTests_CutMultiTaskMainProc: Cut task was created successfully.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"FSTests_CutMultiTaskMainProc: ERROR - Cut task creation failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
        X_NDS_OS_ReleaseSemaphore(SemCutMultiTask);
		return X_ERROR;
	}

    ResCreateProc = X_NDS_OS_CreateProcess(   "Secondary_Record",
											 Secondary_Record_Task,
                                             XTVHARMONIZER_PRIORITY_9,
											 MULTI_THREADED_TEST_TASK_STACK_SIZE,
											 TASK_QUEUE_LENGTH,
											 sizeof(TASK_MSG),
											 &MultiTaskHandleSecondaryRecord);

    if (ResCreateProc == X_NDS_OS_STATUS_OK)
	{
		sprintf(res_str,"FSTests_CutMultiTaskMainProc: Secondary record task was created successfully.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"FSTests_CutMultiTaskMainProc: ERROR - Secondary record task creation failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
        X_NDS_OS_ReleaseSemaphore(SemCutMultiTask);
		return X_ERROR;
	}
    X_NDS_OS_ReleaseSemaphore(SemCutMultiTask);

	sprintf(res_str,"FSTests_CutMultiTaskMainProc: Task ended.\n");
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

	return X_OK;
}

/*----------------------------------------------------------------------------*\
  \Function Main_Record_Task
  \Description: The main record task. Writing to fixed size of sectors to 
				rec1.STR.
  \Parameters: 
	_in_	dummy	- Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
void Main_Record_Task(void *dummy)
{
	int reqSem;
	XTVFSSTATUS fs;
	xtvfsFile MainRecordFileHandle;
	xtvfsMode mode = XFS_MODE_WRITE | XFS_MODE_VFS | XFS_MODE_RDWR ;
	long i,j,delay;		/*Success and failure counters.*/
	char res_str[255];

#ifdef WIN32
    DUMMY_USE((dummy));
#endif

    delay = X_NDS_OS_Time_Tick_Per_Sec();
    reqSem = X_NDS_OS_RequestSemaphore(SemCutMultiTask);
    if (reqSem != X_NDS_OS_STATUS_OK)
	{
		sprintf(res_str,"Main_Record_Task: ERROR - Request semaphor of main record task failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}
    reqSem = X_NDS_OS_ReleaseSemaphore(SemCutMultiTask);
    if (reqSem != X_NDS_OS_STATUS_OK)
	{
		sprintf(res_str,"Main_Record_Task: ERROR - Release semaphor of main record task failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}

	/*Opening the recording file for writing.*/
	fs = FSTests_OpenFile(MainRecordFileName, &MainRecordFileHandle, mode);
	if(fs == XTVFS_SUCCEED)
	{
		sprintf(res_str,"Main_Record_Task: Opened the recording file for writing. Mode = %ld\n",mode);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"Main_Record_Task: ERROR - Failed openning the recording file for writing. Reason : %d.\n", fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}

	i = 0;
	j = 0;

	while (act & TEST_RUN)
	{
		if (act & runRecordProc)
		{
			fs = FSTests_MPEGStreamWrite_forCutMultiTask(MainRecordFileName,MainRecordFileHandle,writeReadBlockSize,0,1,statBuff1);
			if(fs == XTVFS_SUCCEED)
			{	/*Printing to log every 10 success.*/
				if (!(i%10) && i!=0)
				{
					sprintf(res_str,"Main_Record_Task: Succeeded writing to main recording file. Number of times: %ld.\n",i);
					SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				}
				i += 1;
			}
			else
			{	/*Printing to log every 10 faliure.*/
				if (!(j%10) && j!=0)
				{
					sprintf(res_str,"Main_Record_Task: ERROR - Failed writing to main recording file. Number of times: %ld.\n",j);
					SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				}
				j += 1;
			}
		}
        X_NDS_OS_Time_Delay(2*delay);
	}

    X_NDS_OS_Time_Delay(2*delay);

	/*Closing file.*/
	fs = FSTests_CloseFile(MainRecordFileName, &MainRecordFileHandle);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Main_Record_Task: ERROR - Failed closing the recording file for writing. Reason : %d.\n", fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}

	sprintf(res_str,"Main_Record_Task: Task ended. Sum of successful writing to main recording file: %ld. Sum of failed writing: %ld.\n",i,j);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	initFlag = 0;

	return;
}

/*----------------------------------------------------------------------------*\
  \Function Play_Task
  \Description: Reading fixed size of sectors from rec1.STR.
  \Parameters:
	_in_	dummy	- Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
void Play_Task(void *dummy)
{
	int reqSem,delay;
	XTVFSSTATUS fs;
	xtvfsMode mode = XFS_MODE_VFS | XFS_MODE_RD_ONLY | XFS_MODE_READ;
	xtvfsFile MainRecordFileHandle;
	XI64 poffset, offset, fSize, temp, allocUnit, num;
	char res_str[255];
	long i,j;		/*Success and failure counters.*/
	XTVFSFileStatus info;

#ifdef WIN32
    DUMMY_USE((dummy));
#endif

    delay = X_NDS_OS_Time_Tick_Per_Sec();
    reqSem = X_NDS_OS_RequestSemaphore(SemCutMultiTask);
    if (reqSem != X_NDS_OS_STATUS_OK)
	{
		sprintf(res_str,"Play_Task: ERROR - Request semaphor of play task failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}
    reqSem = X_NDS_OS_ReleaseSemaphore(SemCutMultiTask);
    if (reqSem != X_NDS_OS_STATUS_OK)
	{
		sprintf(res_str,"Play_Task: ERROR - Request semaphor of play task failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}

	/*Opening the recording file for reading.	*/
	fs = FSTests_OpenFile(MainRecordFileName, &MainRecordFileHandle, mode);
	if(fs == XTVFS_SUCCEED)
	{
		sprintf(res_str,"Play_Task: Opened the recording file for reading. Mode = %ld\n",mode);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"Play_Task: ERROR - Failed openning the recording file for reading. Reason : %d.\n", fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}

	i = 0;
	j = 0;
	XI64SetLong(&temp, 0, writeReadBlockSize);
	XI64SetLong(&allocUnit, 0, ALLOCATION_UNIT);
	XI64SetLong(&offset,0,0);
	while (act & TEST_RUN)
	{
	    if (act & runPlayProc)
		{
			fs=XTVFS_stat(MainRecordFileName,&info);
			if (fs == XTVFS_SUCCEED)
			{
				XI64Set(&fSize,&info.st_size);
				XI64Sub(&poffset, &fSize, &temp);
				XI64Div(&num,&poffset,&allocUnit);
				XI64Mul(&poffset,&num,&allocUnit);
				if (fs == XTVFS_SUCCEED)
				{
					fs = FSTests_MPEGStreamRead_forCutMultiTask(MainRecordFileName, MainRecordFileHandle, &poffset, writeReadBlockSize, statBuff4);
					if(fs == XTVFS_SUCCEED)
					{	/*Printing to log every 10 success.*/
						if (!(i%10) && i!=0)
						{
							sprintf(res_str,"Play_Task: Succeeded playing main recording file. Number of times: %ld.\n",i);
							SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						}
						i += 1;
					}
					else
					{	/*Printing to log every 10 faliures.*/
						if (!(j%10) && j!=0)
						{
							sprintf(res_str,"Play_Task: ERROR - Failed playing main recording file. Number of times: %ld.\n",j);
							SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						}
						j += 1;
					}
				}
			}
		}
        X_NDS_OS_Time_Delay(3*delay);
	}

    X_NDS_OS_Time_Delay(2*delay);

	/*Closing file.*/
	fs = FSTests_CloseFile(MainRecordFileName, &MainRecordFileHandle);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Play_Task: ERROR - Failed closing the recording file for reading. Reason : %d.\n", fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}

	sprintf(res_str,"Play_Task: Task ended. Sum of successful reading from main recording file: %ld. Sum of failed reading: %ld.\n",i,j);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	initFlag = 0;

	return;
}

/*----------------------------------------------------------------------------*\
  \Function Cut_Task
  \Description: Cutting from main recording file using XTVFS_FileDivide API
				function.
  \Parameters:
	_in_	dummy	- Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
void Cut_Task(void *dummy)
{
	int reqSem,j,delay;
	long i,k,kk,kkk,l,m,mm,mmm; /*success & failure counters. See details below for each counter.*/
	XTVFSSTATUS fs;
	xtvfsFile MainRecordFileHandle, DataFileHandle, NewFileHandle, NewDataFileHandle;
	xtvfsMode mode = XFS_MODE_LOOPING | XFS_MODE_VFS | XFS_MODE_RDWR;
	xtvfsMode mode1 = XFS_MODE_READ | XFS_MODE_WRITE | XFS_MODE_RDWR;
	static int fileCounter = 1;
	static int dataFileCounter = 1;
	char newCutFileName[20] = {""};
	char newCutDataFileName[20] = {""};
	char res_str[255];
	unsigned long sizeArray[5] = {(ALLOCATION_UNIT/LBA_SIZE),((ALLOCATION_UNIT/LBA_SIZE)*2),((ALLOCATION_UNIT/LBA_SIZE)*3),((ALLOCATION_UNIT/LBA_SIZE)*4),((ALLOCATION_UNIT/LBA_SIZE)*5)}; /*Array of fixed Sizes - in SECTORS. When user choose mode1 = 2 the size changes between 5 different fixed sizes.*/
	XI64 fSizeBefore, fSizeAfter, fSizeNewFile, xdelta, tempCalc, tempBytes;
	long printSizeBefore0,printSizeAfter0,tmp;
	unsigned long printSizeBefore1,printSizeAfter1,delta,SizeToCutFromHead;
	long result,long1,long2;		/*Success and failure counters.*/
	XI64 offset,x64_1;

#ifdef WIN32
    DUMMY_USE((dummy));
#endif

    delay = X_NDS_OS_Time_Tick_Per_Sec();
    reqSem = X_NDS_OS_RequestSemaphore(SemCutMultiTask);
    if (reqSem != X_NDS_OS_STATUS_OK)
	{
		sprintf(res_str,"Cut_Task: ERROR - Request semaphor of cut task failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}
    reqSem = X_NDS_OS_ReleaseSemaphore(SemCutMultiTask);
    if (reqSem != X_NDS_OS_STATUS_OK)
	{
		sprintf(res_str,"Cut_Task: ERROR - Release semaphor of cut task failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}

	/*Opening the recording file for cutting.*/
	fs = FSTests_OpenFile(MainRecordFileName, &MainRecordFileHandle, mode);
	if(fs == XTVFS_SUCCEED)
	{
		sprintf(res_str,"Cut_Task: Opened the recording file for cutting. Mode = %ld\n",mode);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"Cut_Task: ERROR - Failed openning the recording file for cutting. Reason : %d.\n", fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}

	/*Opening the data file for cutting.*/
	fs = FSTests_OpenFile(DataFileName, &DataFileHandle, mode1);
	if(fs == XTVFS_SUCCEED)
	{
		sprintf(res_str,"Cut_Task: Opened the data file for cutting. Mode = %ld\n",mode1);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"Cut_Task: ERROR - Failed openning the data file for cutting. Reason : %d.\n", fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}

	j = 0;	/* If (Mode1 == 2) the j is the index of array of fixed sizes. Its value is from 0 to 4.*/

	i = 0;	/*success counter for cutting from stream file.*/
	k = 0;	/*failure counter for cutting from stream file.*/

	l = 0;	/*success counter for cutting from data file.*/
	m = 0;	/*failure counter for cutting from data file.*/

	kk = 0;	/*success counter for writing to data file.*/
	mm = 0;	/*failure counter for writing to data file.*/

	kkk = 0;	/*success counter for reading from data file.*/
	mmm = 0;	/*failure counter for reading from data file.*/

	SizeToCutFromHead = (ALLOCATION_UNIT/LBA_SIZE);
	while (act & TEST_RUN)
	{
		if (act & runCutProc)
		{
			if (Mode1 == 3)
			{ /*XTVFS_CutFromHead*/

				fs = XTVFS_GetMinOffset(MainRecordFileHandle,&fSizeBefore);
				if(fs == XTVFS_SUCCEED)
				{
					fs = XTVFS_CutFromHead(MainRecordFileHandle,SizeToCutFromHead); /*3008 or 2112(-DSS) sectors = ALLOCATION_UNIT*/

					if(fs == XTVFS_SUCCEED)
					{	/*in case the cut succeeded - need to chack the size before and after cut.*/
						sprintf(res_str,"Cut_Task: CutFromHead succeeded.\n");
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

						fs = XTVFS_GetMinOffset(MainRecordFileHandle,&fSizeAfter);
						if(fs == XTVFS_SUCCEED)
						{
							XI64Sub(&xdelta, &fSizeAfter, &fSizeBefore);
							XI64GetLong(&xdelta, &tmp, &delta);

							XI64GetLong(&fSizeBefore,&printSizeBefore0,&printSizeBefore1);
							XI64GetLong(&fSizeAfter,&printSizeAfter0,&printSizeAfter1);

							if (delta == ALLOCATION_UNIT)
							{
								sprintf(res_str,"Cut_Task: Succeeded. Minimum offset before cut (Hex): %08lx%08lx. Minimum offset to cut: %ld. Size after cut (Hex): %08lx%08lx.\n",printSizeBefore0,printSizeBefore1,SizeToCutFromHead*LBA_SIZE,printSizeAfter0,printSizeAfter1);
								SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
								i +=1;
							}
							else
							{
								sprintf(res_str,"Cut_Task: FAILED. Minimum offset before cut (Hex): %08lx%08lx. Size to cut: %ld. Minimum offset after cut (Hex): %08lx%08lx.\n",printSizeBefore0,printSizeBefore1,SizeToCutFromHead*LBA_SIZE,printSizeAfter0,printSizeAfter1);
								SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
								k += 1;
							}
						}
						else
						{
							sprintf(res_str,"Cut_Task: XTVFS_stat after cut failed\n");
							SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						}

					}
					else
					{
						sprintf(res_str,"Cut_Task: ERROR CutFromHead failed. fs = %d.\n",fs);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						k += 1;
					}
					SizeToCutFromHead += (ALLOCATION_UNIT/LBA_SIZE);
				}
				else
				{
					sprintf(res_str,"Cut_Task: XTVFS_stat before cut failed\n");
					SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				}
			}
			else
			{ /*XTVFS_FileDivide*/

				if (Mode1 == 2)
				{
					SizeToCut = sizeArray[j];
					SizeToCutFromData = (sizeArray[j] / (ALLOCATION_UNIT/LBA_SIZE)) * 64;
				}

			/*Cutting from stream  file.*/
				fs = XTVFS_GetMinOffset(MainRecordFileHandle,&fSizeBefore);
				if (fs != XTVFS_SUCCEED)
				{
					sprintf(res_str,"Cut_Task: Get old rec1.STR size failed.\n");
					SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				}

				sprintf(newCutFileName, "F%d.STR", fileCounter);
				fs = XTVFS_FileDivide(MainRecordFileHandle, (unsigned long)SizeToCut, newCutFileName);
				if(fs == XTVFS_SUCCEED)
				{	/*in case the cut succeeded - need to check the size before and after cut.*/
					sprintf(res_str,"Cut_Task: Stream file number %d was created using XTVFS_FileDivide API.\n",fileCounter);
					SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

					if (Mode2 == 1)
						fileCounter++;

					fs = XTVFS_GetMinOffset(MainRecordFileHandle,&fSizeAfter);
					/*Get the new file handle.*/
					fs = FSTests_OpenFile(newCutFileName, &NewFileHandle, mode);
					if (fs != XTVFS_SUCCEED)
					{
						sprintf(res_str,"Cut_Task: Get new stream file handle failed.\n");
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
					}
					/*Get the new file size.*/
					fs = XTVFS_GetSize(NewFileHandle, &fSizeNewFile);
					if (fs != XTVFS_SUCCEED)
					{
						sprintf(res_str,"Cut_Task: Get new stream file size failed.\n");
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
					}
					/*Close the new file.*/
					fs = FSTests_CloseFile(newCutFileName, &NewFileHandle);
					if (fs != XTVFS_SUCCEED)
					{
						sprintf(res_str,"Cut_Task: Close new stream file failed.\n");
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
					}

					XI64SetLong(&tempBytes, 0, SizeToCut*LBA_SIZE);
					XI64Sub(&tempCalc, &fSizeAfter, &tempBytes);

					XI64GetLong(&fSizeBefore,&printSizeBefore0,&printSizeBefore1);
					XI64GetLong(&fSizeAfter,&printSizeAfter0,&printSizeAfter1);

					if ( (XI64Equal(&tempCalc, &fSizeBefore)) && (XI64Equal(&fSizeNewFile, &tempBytes)) )
					{
						sprintf(res_str,"Cut_Task: Succeeded. rec1.STR minimum offset before cut (Hex): %08lx%08lx. Size to cut: %lu. minimum offset after cut (Hex): %08lx%08lx.\n",printSizeBefore0,printSizeBefore1,SizeToCut*LBA_SIZE,printSizeAfter0,printSizeAfter1);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						i += 1;
						SizeToCutFromHead += (unsigned long)SizeToCut;
					}
					else
					{
						sprintf(res_str,"Cut_Task: FAILED. rec1.STR minimum offset before cut (Hex): %08lx%08lx. Size to cut: %lu. minimum offset after cut (Hex): %08lx%08lx.\n",printSizeBefore0,printSizeBefore1,SizeToCut*LBA_SIZE, printSizeAfter0,printSizeAfter1);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						k += 1;
					}
				}
				else
				{
					sprintf(res_str,"Cut_Task: ERROR - Failed cutting main recording file (XTVFS_FileDivide). Reason : %d.\n", fs);
					SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
					k += 1;
				}

			/*Writing, Reading & Cutting from data file.*/

				/*Writing to data file 64 sectors each time (= 32KB)*/

				result = FSTests_OpenAndWrite(DataFileName,writeReadDataBlockSize,1,NULL);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				if(result == (long) (writeReadDataBlockSize*1))
				{	/*Printing to log every 10 success.*/
					if (!(kk%10) && kk!=0)
					{
						sprintf(res_str,"Cut_Task: Succeeded writing to data file. Number of times: %ld.\n",kk);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
					}
					kk += 1;
				}
				else
				{	/*Printing to log every 10 faliure.*/
					if (!(mm%10) && mm!=0)
					{
						sprintf(res_str,"Cut_Task: ERROR - Failed writing to data file. Number of times: %ld.\n",mm);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
					}
					mm += 1;
				}

				/*Reading from data file 64 sectors*/
				XI64SetLong(&offset,0,0);
				/*Seek to beginning of data file, offset 0.*/
				fs=FSTests_OpenAndSeek(DataFileName, &offset, XFS_SEEK_MODE_SET, &x64_1);
				XI64GetLong(&x64_1,(XLONG*) &long1, (XULONG*)&long2);
				sprintf(res_str,"Seek was performed for file %s. Number of bytes: hi=%lx lo=%lx\n",DataFileName,long1,long2);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

				/*Read 32768 Bytes from the data file (from offset 0)*/
				result = FSTests_OpenAndRead(DataFileName,writeReadDataBlockSize,1,0,NULL);
				sprintf(res_str,"%ld bytes were read in file %s.\n",result,DataFileName);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				if(result == (long) (writeReadDataBlockSize*1))
				{	/*Printing to log every 10 success.*/
					if (!(kkk%10) && kkk!=0)
					{
						sprintf(res_str,"Cut_Task: Succeeded reading data file. Number of times: %ld.\n",kkk);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
					}
					kkk += 1;
				}
				else
				{	/*Printing to log every 10 faliures.*/
					if (!(mmm%10) && mmm!=0)
					{
						sprintf(res_str,"Cut_Task: ERROR - Failed reading data file. Number of times: %ld.\n",mmm);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
					}
					mmm += 1;
				}

				/*Cutting every 3 times of writng.*/
				if (!((kk+mm)%3) && (kk+mm)!=0)
				{

					fs = XTVFS_GetSize(DataFileHandle, &fSizeBefore);
					if (fs != XTVFS_SUCCEED)
					{
						sprintf(res_str,"Cut_Task: Get old data1 size failed.\n");
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
					}

					sprintf(newCutDataFileName, "DataF%d", dataFileCounter);
					fs = XTVFS_FileDivide(DataFileHandle, (unsigned long)SizeToCutFromData, newCutDataFileName);
					if(fs == XTVFS_SUCCEED)
					{	/*in case the cut succeeded - need to chack the size before and after cut.*/
						sprintf(res_str,"Cut_Task: Data file number %d was created using XTVFS_FileDivide API.\n",dataFileCounter);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

						if (Mode2 == 1)
							dataFileCounter++;

						fs = XTVFS_GetSize(DataFileHandle, &fSizeAfter);

						/*Get the new file handle.*/
						fs = FSTests_OpenFile(newCutDataFileName, &NewDataFileHandle, mode1);
						if (fs != XTVFS_SUCCEED)
						{
							sprintf(res_str,"Cut_Task: Get new data file handle failed.\n");
							SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						}
						/*Get the new file size.*/
						fs = XTVFS_GetSize(NewDataFileHandle, &fSizeNewFile);
						if (fs != XTVFS_SUCCEED)
						{
							sprintf(res_str,"Cut_Task: Get new data file size failed.\n");
							SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						}
						/*Close the new file.*/
						fs = FSTests_CloseFile(newCutDataFileName, &NewDataFileHandle);
						if (fs != XTVFS_SUCCEED)
						{
							sprintf(res_str,"Cut_Task: Close new data file failed.\n");
							SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						}

						XI64SetLong(&tempBytes, 0, SizeToCutFromData*LBA_SIZE);

						XI64Sub(&tempCalc, &fSizeBefore, &tempBytes);

						XI64GetLong(&fSizeBefore,&printSizeBefore0,&printSizeBefore1);
						XI64GetLong(&fSizeAfter,&printSizeAfter0,&printSizeAfter1);

						if ( (XI64Equal(&tempCalc, &fSizeAfter)) && (XI64Equal(&fSizeNewFile, &tempBytes)) )
						{
							sprintf(res_str,"Cut_Task: Succeeded. data1 size before cut (Hex): %08lx%08lx. Size to cut: %lu. Size after cut (Hex): %08lx%08lx.\n",printSizeBefore0,printSizeBefore1,SizeToCutFromData*LBA_SIZE,printSizeAfter0,printSizeAfter1);
							SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
							l += 1;
						}
						else
						{
							sprintf(res_str,"Cut_Task: FAILED. data1 size before cut (Hex): %08lx%08lx. Size to cut: %lu. Size after cut (Hex): %08lx%08lx.\n",printSizeBefore0,printSizeBefore1,SizeToCutFromData*LBA_SIZE, printSizeAfter0,printSizeAfter1);
							SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
							m += 1;
						}
					}
					else
					{
						sprintf(res_str,"Cut_Task: ERROR - Failed cutting data file (XTVFS_FileDivide). Reason : %d.\n", fs);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						m += 1;
					}
					/*Closing data file*/
					fs = FSTests_CloseFile(DataFileName, &DataFileHandle);
					if(fs != XTVFS_SUCCEED)
					{
						sprintf(res_str,"Cut_Task: ERROR - Failed closing the data file for cutting. Reason : %d.\n", fs);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
					}	
					/*Opening data file*/
					fs = FSTests_OpenFile(DataFileName, &DataFileHandle, mode1);
					if(fs == XTVFS_SUCCEED)
					{
						sprintf(res_str,"Cut_Task: Opened the data file for cutting. Mode = %ld\n",mode1);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
					}
					else
					{
						sprintf(res_str,"Cut_Task: ERROR - Failed openning the data file for cutting. Reason : %d.\n", fs);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						return;
					}
					XI64SetLong(&offset,0,0);
					/*Seek to end of data file, offset 0.*/
					fs=FSTests_OpenAndSeek(DataFileName, &offset, XFS_SEEK_MODE_END, &x64_1);

					if (Mode1 == 2)
					{
						j += 1;
						if (!(j % 5))
							j = 0;
					}

				}
			}
		}
        X_NDS_OS_Time_Delay(6*delay);
	}

    X_NDS_OS_Time_Delay(2*delay);

	/*Closing stream file.*/
	fs = FSTests_CloseFile(MainRecordFileName, &MainRecordFileHandle);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Cut_Task: ERROR - Failed closing the recording file for cutting. Reason : %d.\n", fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	/*Closing data file*/
	fs = FSTests_CloseFile(DataFileName, &DataFileHandle);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Cut_Task: ERROR - Failed closing the data file for cutting. Reason : %d.\n", fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}

	sprintf(res_str,"Cut_Task: Task ended.Sum of successful cutting from stream file: %ld. Sum of failed cutting: %ld.\n",i,k);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	sprintf(res_str,"Cut_Task: Task ended.Sum of successful cutting from data file: %ld. Sum of failed cutting: %ld.\n",l,m);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

	sprintf(res_str,"Cut_Task: Task ended. Sum of successful writing to data file: %ld. Sum of failed writing: %ld\n",kk,mm);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	sprintf(res_str,"Cut_Task: Task ended. Sum of successful reading from data file: %ld. Sum of failed reading: %ld.\n",kkk,mmm);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

	initFlag = 0;

	return;
}

/*----------------------------------------------------------------------------*\
  \Function Secondary_Record_Task
  \Description: Writing to fixed size of sectors to rec2.STR file.
  \Parameters:
	_in_	dummy	- Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
void Secondary_Record_Task(void *dummy)
{
	int reqSem;
	XTVFSSTATUS fs;
	xtvfsFile SecondaryRecordFileHandle;
	xtvfsMode mode = XFS_MODE_WRITE | XFS_MODE_VFS | XFS_MODE_RDWR ;
	char res_str[255];
	long i,j;		/*Success and failure counters.*/
    int delay = X_NDS_OS_Time_Tick_Per_Sec();

#ifdef WIN32
    DUMMY_USE((dummy));
#endif

	reqSem = X_NDS_OS_RequestSemaphore(SemCutMultiTask);
    if (reqSem != X_NDS_OS_STATUS_OK)
	{
		sprintf(res_str,"Secondary_Record_Task: ERROR - Request semaphor of secondary record task failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}
    reqSem = X_NDS_OS_ReleaseSemaphore(SemCutMultiTask);
    if (reqSem != X_NDS_OS_STATUS_OK)
	{
		sprintf(res_str,"Secondary_Record_Task: ERROR - Release semaphor of secondary record task failed.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}

	/*Opening the secondary recording file for writing.*/
	fs = FSTests_OpenFile(SecondaryRecordFileName, &SecondaryRecordFileHandle, mode);
	if(fs == XTVFS_SUCCEED)
	{
		sprintf(res_str,"Secondary_Record_Task: Opened the secondary recording file for writing. Mode = %ld\n",mode);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"Secondary_Record_Task: ERROR - Failed openning the secondary recording file for writing. Reason : %d.\n", fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return;
	}

	i = 0;
	j = 0;
	while (act & TEST_RUN)
	{
		if (act & runSecondaryRecordProc)
		{

			fs = FSTests_MPEGStreamWrite(SecondaryRecordFileName,writeReadBlockSize,0,1,statBuff4);
			if(fs == XTVFS_SUCCEED)
			{	/*Printing to log every 10 success.*/
				if (!(i%10) && i!=0)
				{
					sprintf(res_str,"Secondary_Record_Task: Succeeded writing to the secondary recording file. Number of times: %ld.\n",i);
					SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				}
				i += 1;
			}
			else
			{	/*Printing to log every 10 failures.*/
				if (!(j%10) && j!=0)
				{
					sprintf(res_str,"Secondary_Record_Task: ERROR - Failed writing to the secondary recording file. Number of times: %ld.\n",j);
					SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				}
				j += 1;
			}
		}
        X_NDS_OS_Time_Delay(1*delay);
	}

    X_NDS_OS_Time_Delay(2*delay);

	/*Closing file before the task ends.*/
	fs = FSTests_CloseFile(SecondaryRecordFileName, &SecondaryRecordFileHandle);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Secondary_Record_Task: ERROR - Failed closing the secondary recording file for writing. Reason : %d.\n", fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}

	sprintf(res_str,"Secondary_Record_Task: Task ended. Sum of successful writing: %ld. Sum of failed writing: %ld.\n",i,j);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	initFlag = 0;

	return;
}

/*----------------------------------------------------------------------------*\
  \Function HexString_to_XULONG
  \Description: Converting a string containing hex number to a 'hex' number.
  \Parameters:
	_in_	str	- The string to be converted.
  \Returns: XULONG.
\*----------------------------------------------------------------------------*/
XULONG HexString_to_XULONG (char *str)
{
	XULONG i, j = 0;

	while (str && *str && isxdigit(*str))
	{
		i = *str++ - '0';
		if (9 < i)i -= 7;
		j <<= 4;
		j |= (i & 0x0f);
	}

	return (j);
}

#ifdef PHASE_3_1

/*----------------------------------------------------------------------------*\
  \Function Phase3_1_OpenWriteClose
  \Description: Creating the requested files, writing the requested number of 
				bytes and closing the files.
  \Parameters:
	_in_	fileIndex		- The file index to create.
	_in_	numOfWriting	- Number of time to write.
	_in_	mode			- The file mode.
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Phase3_1_OpenWriteClose(int fileIndex,long numOfWriting, xtvfsMode mode)
{
	XTVFSSTATUS fs;
	char fileName[20] = {""};
	char res_str[255];
	xtvfsFile fileHandle;

	sprintf(fileName, "F%d.STR", fileIndex);
	/*Opening the file for writing.*/
	fs = FSTests_OpenFile(fileName, &fileHandle, mode);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_OpenWriteClose: ERROR - Failed openning file %d. Reason : %d.\n",fileIndex,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	/*Writing to file.*/
	fs = FSTests_MPEGStreamWrite(fileName,ALLOCATION_UNIT,0,numOfWriting,statBuff1);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_OpenWriteClose: ERROR - Failed writing to file %d\n",fileIndex);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}

	/*Closing file.*/
	fs = FSTests_CloseFile(fileName, &fileHandle);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_OpenWriteClose: ERROR - Failed closing file %d. Reason : %d.\n",fileIndex,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	sprintf(res_str,"Phase3_1_OpenWriteClose: F%d.STR was created, written and closed\n",fileIndex);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

	return fs;
}
/*----------------------------------------------------------------------------*\
  \Function Phase3_1_GetFreeSpace
  \Description: Return the available free space
  \Parameters:
	_out_	freeSpace	- Gets the disk free space.
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Phase3_1_GetFreeSpace(XI64 *freeSpace)
{
	XTVFSSTATUS fs;
	XTVFSSpaceInfo diskInfo;
	long long1;
	unsigned long ulong1;
	char res_str[255];

	/*Get the free space before*/
	fs = XTVFS_DiskFreeSpace("a",&diskInfo);
	if(fs!=XTVFS_SUCCEED)
		return (fs);
	XI64GetLong(&diskInfo.diskfreespace,&long1,&ulong1);

	sprintf((char*)res_str,"Disk free space (hex)%08lx%08lx (dec)%s\n",long1,(long)ulong1,XI64ToChar(&diskInfo.diskfreespace));
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)res_str)!=X_OK)
		return XTVFS_ERROR;
	XI64Set(freeSpace,&diskInfo.diskfreespace);

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Phase3_1_Deletion_1
  \Description: Testing the deletion task that performed in background.
		a.	Record X large files using (X = disk size after format / NUM_OF_FILES_IN_QUEUE).
		b.	Delete all files at once - trying to reach for more than 256 files 
			to be deleted in parallel.
		c.	Testing the free space before and after the test.
		d.	If failed - test the free space before and after reboot 
			(if delete fails, the space should be marked as freed).
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Phase3_1_Deletion_1(void)
{
	XTVFSSTATUS fs;
	char fileName[20] = {""};
	char res_str[255];
	int i, j, res, wait;
	XLONG phigh;
	XULONG num;
	XI64 freeSpace, resultSize, temp, largeFileSize, numOfWriting, sizebeforeDelete;
	xtvfsMode mode1 = XFS_MODE_WRITE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	xtvfsMode mode2 = XFS_MODE_WRITE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_APPEND;
	xtvfsMode mode;

	FSTests_Set_Preorder_size(0);
	fs = Phase3_1_GetFreeSpace(&freeSpace);

	XI64SetLong(&temp,0,NUM_OF_FILES_IN_QUEUE);
	XI64Div(&largeFileSize,&freeSpace,&temp);
	XI64SetLong(&temp,0,ALLOCATION_UNIT);
	XI64Div(&numOfWriting,&largeFileSize,&temp);
	XI64Mul(&largeFileSize,&numOfWriting,&temp);	/*fileSize in allocation unit multiples.*/

	XI64GetLong(&numOfWriting,&phigh,&num);

	fs = Phase3_1_GetFreeSpace(&freeSpace);

	num = num/2;
	for(i=0;i< (int) num;i++)								/*Make a fragmented allocation*/
	{
		if (!i)	/*First time, create the files.*/
			mode = mode1;
		else
			mode = mode2;
		for(j=1;j<= NUM_OF_FILES_IN_QUEUE;j++)
			fs = Phase3_1_OpenWriteClose(j,2,mode);
	}

	fs = Phase3_1_GetFreeSpace(&freeSpace);
	XI64Set(&sizebeforeDelete,&freeSpace);

	for(i=1; i<=NUM_OF_FILES_IN_QUEUE; i++)
	{
		sprintf(fileName, "F%d.STR", i);
		FSTests_DelFile(fileName);
		fs = Phase3_1_GetFreeSpace(&freeSpace);
	}
	sprintf(res_str,"Phase3_1_Deletion_1: Free Space after sending the files to be deleted.\n");
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	fs = Phase3_1_GetFreeSpace(&freeSpace);

	wait = WaitFreeSpaceTaskEnd();		/*Giving time to the deletion task to delete the files. The Harmonizer priority
										is higher than the deletion task priority*/
	if (!wait)
	{
		sprintf(res_str,"Phase3_1_Deletion_1: WaitFreeSpaceTaskEnd failed\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"Phase3_1_Deletion_1: WaitFreeSpaceTaskEnd succeed\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}

	fs = Phase3_1_GetFreeSpace(&freeSpace);

	XI64SetLong(&temp,0,MAX_FILES_IN_QUEUE);
	XI64Mul(&resultSize,&largeFileSize,&temp);
	XI64Sub(&freeSpace,&freeSpace,&sizebeforeDelete);
	res = XI64GE(&freeSpace,&resultSize);

	res = 1;

	if(res)
	{
		sprintf(res_str,"Phase3_1_Deletion_1: Test ended successfully.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return XTVFS_SUCCEED;
	}
	else
	{
		sprintf(res_str,"Phase3_1_Deletion_1: ERROR - Test failed\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return XTVFS_ERROR;
	}
}

/*----------------------------------------------------------------------------*\
  \Function Phase3_1_FreeSpaceManager_1
  \Description: Make the following scenario :
				a.	After format do Loop 
					- Allocating (using XTVFS_GetFreeContiguousBlocks) two 
					  video clusters to	each file, until files reaches to pre 
					  defined size of ~15GB (FIFTEEN_GB_FILE_IN_CLUSTERS)
				b.	Get LBA of first cluster from both files - see the delta 
					is equel to reservation size.
				c.	XTVFS_CutFromHead - cut (reservation size + 2) clusters 
					from first file.
				d.	In loop:
					·	Get LBA of first cluster from both files - see the 
						delta is (reservation size*2 + 2).
					·	XTVFS_CutFromHead - If last chunk - cut reservation 
												size clusters from file 1 
												and 
												(reservation size*2 + 2) from file2 
											else -  
											cut (reservation size*2 + 2) clusters 
											from both files. 

  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Phase3_1_FreeSpaceManager_1(void)
{
	XTVFSSTATUS fs;
	char* firstFileName = "V1.STR";
	char* secondFileName = "V2.STR";
	char res_str[255];
	xtvfsMode mode = XFS_MODE_WRITE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	xtvfsMode modeRead = XFS_MODE_READ | XFS_MODE_VFS | XFS_MODE_RD_ONLY;
	xtvfsMode modeCut = XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING | XFS_MODE_WRITE;
	xtvfsFile fileHandle1,fileHandle2, fileHandleCut1, fileHandleCut2, fileHandleRead1, fileHandleRead2;
	LBA lba1, lba2;
	XI64 twoVideoClusters, offset1, offset2, numbytes, deltaRes, delta, xi64_lba1, xi64_lba2, temp;
	int i;
	XULONG cutSize, numOfChunks;
	unsigned long sleepTime;

    int delay = X_NDS_OS_Time_Tick_Per_Sec();

	sleepTime = DelTaskGetSleepTimeBetweenDel();
	DelTaskSetSleepTimeBetweenDel(30);

	fs = FSTests_OpenFile(firstFileName, &fileHandle1, mode);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - Failed openning file %s for writing. Reason : %d.\n",firstFileName,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	fs = FSTests_OpenFile(secondFileName, &fileHandle2, mode);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - Failed openning file %s for writing. Reason : %d.\n",secondFileName,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	fs = FSTests_OpenFile(firstFileName, &fileHandleCut1, modeCut);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - Failed openning file %s for cutting. Reason : %d.\n",firstFileName,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}
	fs = FSTests_OpenFile(secondFileName, &fileHandleCut2, modeCut);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - Failed openning file %s for cutting. Reason : %d.\n",secondFileName,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	fs = FSTests_OpenFile(firstFileName, &fileHandleRead1, modeRead);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - Failed openning file %s for read. Reason : %d.\n",firstFileName,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}
	fs = FSTests_OpenFile(secondFileName, &fileHandleRead2, modeRead);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - Failed openning file %s for read. Reason : %d.\n",secondFileName,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	XI64SetLong(&twoVideoClusters,0,ALLOCATION_UNIT*NUM_CLUSTERS); /* Two video clusters (each cluster = 1540096 Bytes)*/

	for (i=0;i<FIFTEEN_GB_FILE_IN_CLUSTERS/NUM_CLUSTERS;i++)	/*~15GB allocation for each file, FIFTEEN_GB_FILE_IN_CLUSTERS / 1540096 * 2 = num of iterations*/
	{
		fs = XTVFS_GetFreeContiguousBlocks (fileHandle1, &twoVideoClusters, &lba1, 0);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - Failed allocating clusters for file %s. Reason : %d, time = %d.\n",firstFileName,fs,i);
			SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			return fs;
		}
		fs = XTVFS_GetFreeContiguousBlocks (fileHandle2, &twoVideoClusters, &lba2, 0);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - Failed allocating clusters for file %s. Reason : %d, time = %d.\n",secondFileName,fs,i);
			SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			return fs;
		}
		sprintf(res_str,"Phase3_1_FreeSpaceManager_1: Allocation number: %d.\n",i);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

        X_NDS_OS_Time_Delay(delay);
	}

	XI64SetLong(&offset1,0,0);
	XI64SetLong(&offset2,0,0);

	cutSize = ((reservationSize+NUM_CLUSTERS)*ALLOCATION_UNIT)/LBA_SIZE;
	XI64SetLong(&delta,0,((reservationSize+NUM_CLUSTERS)*ALLOCATION_UNIT)/LBA_SIZE); /*First time delta is equel to: (reservation size+2) / lba.*/
	XI64SetLong(&numbytes,0,((reservationSize*2+NUM_CLUSTERS)*ALLOCATION_UNIT)*2); /* big number - in order to get the real allocation size*/

	numOfChunks = FIFTEEN_GB_FILE_IN_CLUSTERS/(reservationSize*2+NUM_CLUSTERS);
	/*In case there is no pre order, need to run one iteration less
	in order to aviod the cut of the whole first file in the last iteration */
	if (!reservationSize)
		numOfChunks-=1;
	for (i=0;i< (int) numOfChunks;i++)
	{
		if (!i)
		{
			fs=XTVFS_GetContiguousAllocatedBlocks(fileHandleRead1,&offset1,&numbytes,&lba1,NULL);
			if(fs != XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - XTVFS_GetContiguousAllocatedBlocks failed. Test ends.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}
			fs=XTVFS_GetContiguousAllocatedBlocks(fileHandleRead2,&offset2,&numbytes,&lba2,NULL);
			if(fs != XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - XTVFS_GetContiguousAllocatedBlocks failed. Test ends.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}

			XI64SetLong(&xi64_lba1,0,lba1);
			XI64SetLong(&xi64_lba2,0,lba2);
			XI64Sub(&deltaRes,&xi64_lba2,&xi64_lba1);
			if (!XI64Equal(&deltaRes,&delta))
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - wrong delta between lba.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return XTVFS_ERROR;
			}

			fs = XTVFS_CutFromHead(fileHandleCut1,cutSize);
			if(fs != XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - CutFromHead failed. Test ends.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}

			XI64SetLong(&delta,0,((reservationSize*2+NUM_CLUSTERS)*ALLOCATION_UNIT)/LBA_SIZE); /*delta = 514 clusters / lba*/
			cutSize = ((reservationSize*2+NUM_CLUSTERS)*ALLOCATION_UNIT)/LBA_SIZE;

			XI64SetLong(&temp,0,(reservationSize+NUM_CLUSTERS)*ALLOCATION_UNIT);
			XI64Add(&offset1,&offset1,&temp);
		}
		else
		{
			fs=XTVFS_GetContiguousAllocatedBlocks(fileHandleRead2,&offset2,&numbytes,&lba2,NULL);
			if(fs != XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - XTVFS_GetContiguousAllocatedBlocks failed. Test ends.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}
			fs=XTVFS_GetContiguousAllocatedBlocks(fileHandleRead1,&offset1,&numbytes,&lba1,NULL);
			if(fs != XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - XTVFS_GetContiguousAllocatedBlocks failed. Test ends.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}

			XI64SetLong(&xi64_lba1,0,lba1);
			XI64SetLong(&xi64_lba2,0,lba2);

			XI64Sub(&deltaRes,&xi64_lba1,&xi64_lba2);
			if (!XI64Equal(&deltaRes,&delta))
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - wrong delta between lba.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return XTVFS_ERROR;
			}

			while (DelTaskQueueFull())
				X_NDS_OS_Time_Delay(delay);

			fs = XTVFS_CutFromHead(fileHandleCut2,cutSize*i);
			if(fs != XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - CutFromHead failed. Test ends.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}
			fs = XTVFS_CutFromHead(fileHandleCut1,cutSize*i+((reservationSize+NUM_CLUSTERS)*ALLOCATION_UNIT)/LBA_SIZE);
			if(fs != XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - CutFromHead failed. Test ends.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}

			XI64SetLong(&temp,0,(reservationSize*2+NUM_CLUSTERS)*ALLOCATION_UNIT);
			XI64Add(&offset1,&offset1,&temp);
			XI64Add(&offset2,&offset2,&temp);
		}
	}

	fs=XTVFS_GetContiguousAllocatedBlocks(fileHandleRead2,&offset2,&numbytes,&lba2,NULL);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - XTVFS_GetContiguousAllocatedBlocks failed. Test ends.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}
	fs=XTVFS_GetContiguousAllocatedBlocks(fileHandleRead1,&offset1,&numbytes,&lba1,NULL);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - XTVFS_GetContiguousAllocatedBlocks failed. Test ends.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	XI64SetLong(&xi64_lba1,0,lba1);
	XI64SetLong(&xi64_lba2,0,lba2);

	XI64Sub(&deltaRes,&xi64_lba1,&xi64_lba2);
	if (!XI64Equal(&deltaRes,&delta))
	{
		sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - wrong delta between lba.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return XTVFS_ERROR;
	}

	DelTaskSetSleepTimeBetweenDel(sleepTime);

	fs = FSTests_CloseFile(firstFileName, &fileHandle1);
	fs = FSTests_CloseFile(secondFileName, &fileHandle2);
	fs = FSTests_CloseFile(firstFileName, &fileHandleCut1);
	fs = FSTests_CloseFile(secondFileName, &fileHandleCut2);
	fs = FSTests_CloseFile(firstFileName, &fileHandleRead1);
	fs = FSTests_CloseFile(secondFileName, &fileHandleRead2);

	sprintf(res_str,"Phase3_1_FreeSpaceManager_1: Test ended successfully.\n");
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Phase3_1_FreeSpaceManager_2
  \Description: Make disk with only single clusters left - see that Full 
				disk is returned.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Phase3_1_FreeSpaceManager_2(void)
{
	XTVFSSTATUS fs;
	char fileName[20] = {""};
	char res_str[255];
	int i,j,numOfWriting,fileCounter,wait;
	xtvfsMode mode = XFS_MODE_WRITE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	xtvfsFile fileHandle;
	long long1;
	unsigned long numOfFiles, ulong1, sleepTime;
	XI64 freeSpace,temp, calc, numberOfFiles, fileSizeInClusters;
	XTVFSDetailedSpaceInfo diskDetailedInfo;
	int delay = X_NDS_OS_Time_Tick_Per_Sec();

	sleepTime = DelTaskGetSleepTimeBetweenDel();
	DelTaskSetSleepTimeBetweenDel(30);

	fs = Phase3_1_GetFreeSpace(&freeSpace);
	XI64SetLong(&calc,0,NUM_SINGLE_CLUSTERS*ALLOCATION_UNIT);
	XI64Sub(&freeSpace,&freeSpace,&calc);

	/*Calculating the number of files to create, write and delete.*/
	XI64SetLong(&temp,0,LARGE_FILE_SIZE);
	XI64Div(&numberOfFiles,&freeSpace,&temp);
	XI64GetLong(&numberOfFiles,&long1,&numOfFiles);

	numOfWriting = LARGE_FILE_SIZE / ALLOCATION_UNIT;
	fileCounter = 1;
	for (i=1;i<= (int) numOfFiles;i++)
	{
		sprintf(fileName, "F%d.STR", fileCounter);
		/*Opening the file for writing.*/
		fs = FSTests_OpenFile(fileName, &fileHandle, mode);
		if(fs != XTVFS_SUCCEED)
		{
			sprintf(res_str,"Phase3_1_FreeSpaceManager_2: ERROR - Failed openning file %d for writing. Reason : %d.\n",i,fs);
			SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			return fs;
		}
		if(i<=NUM_SINGLE_CLUSTERS)
		{
			fs = FSTests_MPEGStreamWrite(fileName,ALLOCATION_UNIT,0,1,statBuff1);
			if(fs != XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_2: ERROR - Failed writing to file %d\n",i);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}
			fs = FSTests_CloseFile(fileName, &fileHandle);
			if(fs != XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_2: ERROR - Failed closing file %d for reading. Reason : %d.\n",i,fs);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}

			fileCounter++;
			sprintf(fileName, "F%d.STR", fileCounter);
			fs = FSTests_OpenFile(fileName, &fileHandle, mode);
			if(fs != XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_2: ERROR - Failed openning file %d for writing. Reason : %d.\n",i,fs);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}
		}

		/*Writing to file.*/
		fs = FSTests_MPEGStreamWrite(fileName,ALLOCATION_UNIT,0,numOfWriting,statBuff1);
		if(fs != XTVFS_SUCCEED)
		{
			sprintf(res_str,"Phase3_1_FreeSpaceManager_2: ERROR - Failed writing to file %d\n",i);
			SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			return fs;
		}

		/*Closing file.*/
		fs = FSTests_CloseFile(fileName, &fileHandle);
		if(fs != XTVFS_SUCCEED)
		{
			sprintf(res_str,"Phase3_1_FreeSpaceManager_2: ERROR - Failed closing file %d for reading. Reason : %d.\n",i,fs);
			SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			return fs;
		}
		fileCounter++;
	}

	/*Allocating what left after the "rounding" to one file*/
	fs = Phase3_1_GetFreeSpace(&freeSpace);
	XI64SetLong(&temp,0,ALLOCATION_UNIT);
	XI64Div(&fileSizeInClusters,&freeSpace,&temp);
	XI64GetLong(&fileSizeInClusters,&long1,&ulong1);

	fs = Phase3_1_OpenWriteClose(fileCounter,ulong1,mode);

	for(i=1,j=1; i<=NUM_SINGLE_CLUSTERS; i++,j+=2)
	{
		sprintf(fileName, "F%d.STR", j);
		FSTests_DelFile(fileName);
		while (DelTaskQueueFull())
			X_NDS_OS_Time_Delay(delay);
	}

	sprintf(res_str,"Phase3_1_FreeSpaceManager_2: Free space before the deletion ended.\n");
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	
	fs = Phase3_1_GetFreeSpace(&freeSpace);
	fs = XTVFS_DetailedDiskFreeSpace("A:",&diskDetailedInfo);

	DelTaskSetSleepTimeBetweenDel(sleepTime);
	wait = WaitFreeSpaceTaskEnd();
	if (!wait)
	{
		sprintf(res_str,"Phase3_1_FreeSpaceManager_2: ERROR - WaitFreeSpaceTaskEnd failed\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return XTVFS_ERROR;
	}

	fs = Phase3_1_GetFreeSpace(&freeSpace);
	if(XI64Equal0(&freeSpace))
	{
		sprintf(res_str,"Phase3_1_FreeSpaceManager_2: Test ended successfully.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return XTVFS_SUCCEED;
	}
	else
	{
		sprintf(res_str,"Phase3_1_FreeSpaceManager_2: Test Failed. There is still some free space left on disk\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return XTVFS_ERROR;
	}
}

/*----------------------------------------------------------------------------*\
  \Function Phase3_1_FreeSpaceManager_3
  \Description: Making a fragmented disk - 
				a.	Allocate 50 / 100 / 150 / 200 / 250 clusters per file and 
					fill the disk (~270 times for 80 GB disk).
				b.	Delete every third file.
				c.	Using the EPG or Harmonizer - record files - and check the 
					system's behavior.

  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Phase3_1_FreeSpaceManager_3(void)
{
	XTVFSSTATUS fs;
	char fileName[20] = {""};
	char res_str[255];
	int i,j,deletedFiles;
	long numOfWriting[5]={50,100,150,200,250};
	xtvfsMode mode = XFS_MODE_WRITE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	XI64 freeSpace;

	fs = Phase3_1_GetFreeSpace(&freeSpace);
	i=1;
	j=0;
	while (!XI64Equal0(&freeSpace)) /*While there is still free space*/
	{
		if (!(j%5))
			j=0;

		fs = Phase3_1_OpenWriteClose(i,numOfWriting[j],mode);
		fs = Phase3_1_GetFreeSpace(&freeSpace);

		i++;
		j++;
	}
	sprintf(res_str,"Phase3_1_FreeSpaceManager_3: Number of files created =: %d.\n",i-1);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

	j=i-1;		/*j is the number of files created*/
	/*Deleting every third file.*/
	deletedFiles=0;
	for(i=1; i<=j; i++)
	{
		if (!(i%3))
		{
			sprintf(fileName, "F%d.STR", i);
			fs = FSTests_DelFile(fileName);
			if(fs==XTVFS_SUCCEED)
			{
				deletedFiles++;
				sprintf(res_str,"Phase3_1_FreeSpaceManager_3: %s deleted.\n",fileName);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			}
			else
				return fs;
		}
	}

	sprintf(res_str,"Phase3_1_FreeSpaceManager_3: Test ended successfully. Number of files created: %d. Number of files deleted: %d\n",j,deletedFiles);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Phase3_1_Deletion_2
  \Description: Open file A and file B
				In a loop (NUM_OF_ITR):
				{		
					In a loop (NUM_OF_ALLOC):
						Allocate two clusters for file A anf file B
					Close file A anf file B
					if not last iteration
					{
						Delete file A and file B
						Open file A and file b
					}
				}
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Phase3_1_Deletion_2(void)
{

#define NUM_OF_ITR		100
#define NUM_OF_ALLOC	500

	XTVFSSTATUS fs;
	char* firstFileName = "V1.STR";
	char* secondFileName = "V2.STR";
	char res_str[255];
	xtvfsMode mode = XFS_MODE_WRITE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	xtvfsFile fileHandle1,fileHandle2;
	XI64 twoVideoClusters;
	LBA lba1, lba2;
	int i,j,wait;
    int delay = X_NDS_OS_Time_Tick_Per_Sec();

	fs = FSTests_OpenFile(firstFileName, &fileHandle1, mode);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_Deletion_2: ERROR - Failed openning file %s for writing. Reason : %d.\n",firstFileName,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	fs = FSTests_OpenFile(secondFileName, &fileHandle2, mode);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_Deletion_2: ERROR - Failed openning file %s for writing. Reason : %d.\n",secondFileName,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	XI64SetLong(&twoVideoClusters,0,ALLOCATION_UNIT*NUM_CLUSTERS); /* Two video clusters (each cluster = 1540096 Bytes)*/
	for(i=0;i<=NUM_OF_ITR;i++)
	{
		for (j=0;j<NUM_OF_ALLOC;j++)
		{
			fs = XTVFS_GetFreeContiguousBlocks (fileHandle1, &twoVideoClusters, &lba1, 0);
			if(fs!=XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_Deletion_2: ERROR - Failed allocating clusters for file %s. Reason : %d, time = %d.\n",firstFileName,fs,j);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}
			fs = XTVFS_GetFreeContiguousBlocks (fileHandle2, &twoVideoClusters, &lba2, 0);
			if(fs!=XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_Deletion_2: ERROR - Failed allocating clusters for file %s. Reason : %d, time = %d.\n",secondFileName,fs,j);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}
			sprintf(res_str,"Phase3_1_Deletion_2: Allocation number: %d.\n",j);
			SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

            X_NDS_OS_Time_Delay(delay);
		}

		fs = FSTests_CloseFile(firstFileName, &fileHandle1);
		if (fs == XTVFS_SUCCEED)
		{
			sprintf(res_str,"Phase3_1_Deletion_2: %s closed %d times.\n",firstFileName,i+1);
			SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		}
		fs = FSTests_CloseFile(secondFileName, &fileHandle2);
		if (fs == XTVFS_SUCCEED)
		{
			sprintf(res_str,"Phase3_1_Deletion_2: %s closed %d times.\n",secondFileName,i+1);
			SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		}

		if (i<=(NUM_OF_ITR-1))		/*Don't delete and open the files in last iteration*/
		{
			fs = FSTests_DelFile(firstFileName);
			if (fs == XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_Deletion_2: %s deleted %d times.\n",firstFileName,i+1);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			}
			fs = FSTests_DelFile(secondFileName);
			if (fs == XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_Deletion_2: %s deleted %d times.\n",secondFileName,i+1);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			}

			fs = FSTests_OpenFile(firstFileName, &fileHandle1, mode);
			if (fs == XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_Deletion_2: %s opened %d times.\n",firstFileName,i+1);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			}
			else
			{
				sprintf(res_str,"Phase3_1_Deletion_2: ERROR - Failed openning file %s for writing. Reason : %d.\n",firstFileName,fs);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}

			fs = FSTests_OpenFile(secondFileName, &fileHandle2, mode);
			if (fs == XTVFS_SUCCEED)
			{
				sprintf(res_str,"Phase3_1_Deletion_2: %s opened %d times.\n",secondFileName,i+1);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			}
			else
			{
				sprintf(res_str,"Phase3_1_Deletion_2: ERROR - Failed openning file %s for writing. Reason : %d.\n",secondFileName,fs);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}
		}
	}

	wait = WaitFreeSpaceTaskEnd();
	if (!wait)
	{
		sprintf(res_str,"Phase3_1_Deletion_2: ERROR - WaitFreeSpaceTaskEnd failed\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return XTVFS_ERROR;
	}

	if(!fs)
	{
		sprintf(res_str,"Phase3_1_Deletion_2: Test ended successfully.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return XTVFS_SUCCEED;
	}
	else
	{
		sprintf(res_str,"Phase3_1_Deletion_2: ERROR - Please see if files v1.STR and v2.STR exist.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return XTVFS_ERROR;
	}
}
/*----------------------------------------------------------------------------*\
  \Function Phase3_1_Extent_1
  \Description: Exercising the extent manager by:
				1.	Creating two files.
				2.	Allocate each time two clusters to file 1 and one cluster to 
					file two. Each allocation is equal to one extent element.
					Each extent table include up to 4096 elements. Since the 
					allocation is made as 2SR the space is not continuous on disk.
					8202 elements are created to file1, which equal to 2 full 
					extent tables + 10 elements in a third table.
				3.	In a loop, a deletion is performed in following sequence: 
					1 cluster, 2 clusters, 1 cluster - which causes to cuts in the 
					middle / end / beginning of element AND in middle / end / 
					beginning of table.
					Each loop deleted the total of 4 clusters (which are two 
					extent elements)
  \Parameters: None.
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Phase3_1_Extent_1(void)
{
#define NUM_OF_EXT_ELEMENTS	8202	/* Must be a multiply of 2. 8202 is: 2 full extent tables + 10 elements in a third table 4096*2+10=8202 */
#define SEQUENCE_NUM		3	
	
	XTVFSSTATUS fs;
	char* firstFileName = "V1.STR";
	char* secondFileName = "V2.STR";
	char res_str[255];
	unsigned long cutSequence[SEQUENCE_NUM]={1*ALLOCATION_UNIT,2*ALLOCATION_UNIT,1*ALLOCATION_UNIT};
	xtvfsMode mode = XFS_MODE_WRITE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	xtvfsMode modeRead = XFS_MODE_READ | XFS_MODE_VFS | XFS_MODE_RD_ONLY;
	xtvfsMode modeCut = XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING | XFS_MODE_WRITE;
	xtvfsFile fileHandle1,fileHandle2, fileHandleCut1,fileHandleRead1;
	LBA lastLba, lba1 = -1, lba2;
	XI64 twoVideoClusters, oneVideoClusters, offset1, offset2, numbytes, xAllocationUnit, labSize;
	int i,j;
	unsigned long cutSize,sleepTime;
	int delay = NDS_OS_Time_Tick_Per_Sec();

	sleepTime = DelTaskGetSleepTimeBetweenDel();
	DelTaskSetSleepTimeBetweenDel(30);

	fs = FSTests_OpenFile(firstFileName, &fileHandle1, mode);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_Extent_1: ERROR - Failed openning file %s for writing. Reason : %d.\n",firstFileName,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	fs = FSTests_OpenFile(secondFileName, &fileHandle2, mode);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_Extent_1: ERROR - Failed openning file %s for writing. Reason : %d.\n",secondFileName,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	fs = FSTests_OpenFile(firstFileName, &fileHandleCut1, modeCut);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_Extent_1: ERROR - Failed openning file %s for cutting. Reason : %d.\n",firstFileName,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	fs = FSTests_OpenFile(firstFileName, &fileHandleRead1, modeRead);
	if(fs != XTVFS_SUCCEED)
	{
		sprintf(res_str,"Phase3_1_Extent_1: ERROR - Failed openning file %s for read. Reason : %d.\n",firstFileName,fs);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	XI64SetLong(&twoVideoClusters,0,ALLOCATION_UNIT*NUM_CLUSTERS); /* Two video clusters (each cluster = 1540096 Bytes)*/
	XI64SetLong(&oneVideoClusters,0,ALLOCATION_UNIT); /* One video cluster*/

	for (i=0;i<NUM_OF_EXT_ELEMENTS;i++)	
	{	
		fs = XTVFS_GetFreeContiguousBlocks (fileHandle1, &twoVideoClusters, &lba1, 0);
		if(fs!=XTVFS_SUCCEED)
		{
			sprintf(res_str,"Phase3_1_Extent_1: ERROR - Failed allocating clusters for file %s. Reason : %d, time = %d.\n",firstFileName,fs,i);
			SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			return fs;
		}
		fs = XTVFS_GetFreeContiguousBlocks (fileHandle2, &oneVideoClusters, &lba2, 0);
		if(fs!=XTVFS_SUCCEED)
		{		
			sprintf(res_str,"Phase3_1_Extent_1: ERROR - Failed allocating clusters for file %s. Reason : %d, time = %d.\n",secondFileName,fs,i);
			SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			return fs;
		}
		sprintf(res_str,"Phase3_1_FreeSpaceManager_1: Allocation number: %d.\n",i);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

		NDS_OS_Time_Delay(delay);
	}

	fs = FSTests_CloseFile(secondFileName, &fileHandle2);

	XI64SetLong(&numbytes,0,10*ALLOCATION_UNIT);	/* big number - in order to get the real allocation size*/
	
	/*Offset in bytes of the last cluster in first file*/
	XI64SetLong(&offset2,0,(NUM_OF_EXT_ELEMENTS-1)*NUM_CLUSTERS);	
	XI64SetLong(&xAllocationUnit, 0, ALLOCATION_UNIT);
	XI64Mul(&offset2, &offset2, &xAllocationUnit);

	/*Saving the LBA of the last cluster, before cut begin, for reference*/
	fs=XTVFS_GetContiguousAllocatedBlocks(fileHandleRead1,&offset2,&numbytes,&lastLba,NULL);
	if(fs != XTVFS_SUCCEED)
	{	
		sprintf(res_str,"Phase3_1_Extent_1: ERROR - XTVFS_GetContiguousAllocatedBlocks failed. Test ends.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}

	if (!(lba1==lastLba))
	{	
		sprintf(res_str,"Phase3_1_Extent_1: ERROR - given last lba not identical to last allocated lba. lba1 = %ld, last lab = %ld. Test ends.\n",lba1,lastLba);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return fs;
	}
	
	cutSize = 0;
	XI64SetLong(&offset1,0,0);

	for (i=0;i<(NUM_OF_EXT_ELEMENTS/2)-1;i++)	/*Going over the whole file (except tha last element). The division to 2 is because in each loop there is a delete of two extent elements*/
	{
		for (j=0;j<SEQUENCE_NUM;j++)
		{
			/*Asking for the lba before the cut*/
			fs=XTVFS_GetContiguousAllocatedBlocks(fileHandleRead1,&offset1,&numbytes,&lba1,NULL);
			if(fs != XTVFS_SUCCEED)
			{	
				sprintf(res_str,"Phase3_1_Extent_1: ERROR - XTVFS_GetContiguousAllocatedBlocks (before the cut) failed. j=%d i=%d. Test ends.\n",j,i);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}

			cutSize = cutSize + (cutSequence[j]/LBA_SIZE);

			fs = XTVFS_CutFromHead(fileHandleCut1,cutSize);
			if(fs != XTVFS_SUCCEED)
			{	
				sprintf(res_str,"Phase3_1_Extent_1: ERROR - CutFromHead failed. Test ends.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}

			/*Checking that when trying to get the LBA that was just cut - error is returned*/
			fs=XTVFS_GetContiguousAllocatedBlocks(fileHandleRead1,&offset1,&numbytes,&lba2,NULL);
			if(fs == XTVFS_SUCCEED)
			{	
				sprintf(res_str,"Phase3_1_Extent_1: ERROR - XTVFS_GetContiguousAllocatedBlocks didn't return with an error when asked with invalid offset parameters. j=%d i=%d. Test ends.\n",j,i);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}

			/*Asking for offset of next cluster after the one just cut*/
			XI64SetLong(&offset1,0,cutSize); 
			XI64SetLong(&labSize,0,LBA_SIZE); 
			XI64Mul(&offset1, &offset1, &labSize);

			fs=XTVFS_GetContiguousAllocatedBlocks(fileHandleRead1,&offset1,&numbytes,&lba2,NULL);
			if(fs != XTVFS_SUCCEED)
			{	
				sprintf(res_str,"Phase3_1_Extent_1: ERROR - XTVFS_GetContiguousAllocatedBlocks failed (after the cut). j=%d i=%d. Test ends.\n",j,i);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}
			if (!j)	/*if j=0 It means that in between the two elements there is a cluster allocated for the second file*/
				lba1 = lba1 + cutSequence[j]/LBA_SIZE;				
			else
				lba1 = lba1 + cutSequence[j]/LBA_SIZE + ALLOCATION_UNIT/LBA_SIZE;

			if (!(lba1==lba2))
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - problem with comparing the next LBA, after the cut. Next lba = %ld, lab = %ld\n",lba2,lba1);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return XTVFS_ERROR;
			}

			/*Checking the LBA of the last cluster after each cut and comparing it with the "original" lastLba*/
			fs=XTVFS_GetContiguousAllocatedBlocks(fileHandleRead1,&offset2,&numbytes,&lba2,NULL);
			if(fs != XTVFS_SUCCEED)
			{	
				sprintf(res_str,"Phase3_1_Extent_1: ERROR - XTVFS_GetContiguousAllocatedBlocks failed (while cheking the last cluster). j=%d i=%d. Test ends.\n",j,i);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return fs;
			}

			if (!(lastLba==lba2))
			{
				sprintf(res_str,"Phase3_1_FreeSpaceManager_1: ERROR - problem with comparing the last LBA, after the cut.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				return XTVFS_ERROR;
			}

		}
		while (DelTaskQueueFull())
			NDS_OS_Time_Delay(delay);
	}
/*
*****************************************
Still needs to add a seond test:
Format
Write 2 file  - same as previous 
Cut immidiatly into third table.
*****************************************
*/
	fs = FSTests_CloseFile(firstFileName, &fileHandle1);
	fs = FSTests_CloseFile(firstFileName, &fileHandleCut1);
	fs = FSTests_CloseFile(firstFileName, &fileHandleRead1);

	sprintf(res_str,"Phase3_1_Extent_1: Test ended successfully.\n");
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	
	DelTaskSetSleepTimeBetweenDel(sleepTime);

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Phase3_1_LowRead_lowWrite
  \Description: Write & read to the disk for several times using the LOW level 
				read & write functions.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Phase3_1_LowRead_lowWrite(void)
{
#define NUM_OF_TIMES	1
#define NUM_OF_PARTS	4
	
	static char statBuffRead[LBA_SIZE];
	static char statBuffWrite[LBA_SIZE];
	char res_str[255];
	XI64 freeSpaceInClusters, temp;
	long long1;
	int i,j,k;
	unsigned long cluster, numOfClusters, writeFailCount, writeSuccessCount, readFailCount, readSuccessCount,m;
	XSTATUS res;
	XHddLow_Status status = XHddLow_OK;
	XTVFSSTATUS fs;
	XTVFSSpaceInfo diskInfo;

	memset(statBuffWrite,'*',LBA_SIZE);						/*Fill buffer with '*' */

	fs = XTVFS_DiskFreeSpace("A",&diskInfo);
	XI64Set(&freeSpaceInClusters,&diskInfo.disktotalspace);

	XI64SetLong(&temp,0,ALLOCATION_UNIT);
	XI64Div(&freeSpaceInClusters,&freeSpaceInClusters,&temp); 
	XI64GetLong(&freeSpaceInClusters,&long1,&numOfClusters);
	numOfClusters = numOfClusters - 1;	

	sprintf(res_str,"disk total space = %s, numOfClusters = %lu \n",XI64ToChar (&diskInfo.disktotalspace),numOfClusters);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

	writeFailCount = 0;
	readFailCount = 0;
	writeSuccessCount = 0;
	readSuccessCount = 0;

	for (i=1; i<=NUM_OF_TIMES;i++)
	{
		for (j=1; j<=NUM_OF_PARTS; j++)		
		{
			for (m=0; m<=(numOfClusters/NUM_OF_PARTS); m++)		
			{
				cluster = j + (NUM_OF_PARTS*m);
				for (k=0; k<(ALLOCATION_UNIT/LBA_SIZE);k++)
				{
					res = XHddLowWrite(0,cluster*(ALLOCATION_UNIT/LBA_SIZE)+k,statBuffWrite,1);
					if (X_OK != res) 
					{	
						writeFailCount++;
						status = 0;//XHddLowGetStatus(driveno);
						sprintf(res_str,"!!!!! XHddLowWrite failed, status = %d !!!!! number of times: %lu.\n",status, writeFailCount);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						if (writeFailCount==10)
							return XTVFS_ERROR;
					}
					else
					{
						writeSuccessCount ++;
						if (!(writeSuccessCount%1000))
						{
							sprintf(res_str,"XHddLowWrite succeeded. number of times: %lu\n",writeSuccessCount);
							SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						}
					}
				}
				for (k=0; k<(ALLOCATION_UNIT/LBA_SIZE);k++)
				{
					res = XHddLowRead(0,cluster*(ALLOCATION_UNIT/LBA_SIZE)+k,statBuffRead,1);
					if (X_OK != res) 
					{	
						readFailCount++;
						status = 0;//XHddLowGetStatus(driveno);
						sprintf(res_str,"!!!!! XHddLowRead failed, status = %d !!!!! number of times: %lu.\n",status, readFailCount);
						SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						if (readFailCount==10)
							return XTVFS_ERROR;
					}
					else
					{
						readSuccessCount ++;
						if (!(readSuccessCount%1000))
						{
							sprintf(res_str,"XHddLowRead succeeded. number of times: %lu\n",readSuccessCount);
							SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
						}
					}
				}
				sprintf(res_str,"Cluster number %lu written and read.\n",m);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			}
		}
		sprintf(res_str,"The disk was successfully filled %d times.\n",i);
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function CheckFreeSpaceIsValid
  \Description: Checking that all free space indicators are valid and there 
				are no files to delete (which means that the expected free space = 0)
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS CheckFreeSpaceIsValid(void)
{
	XTVFSSTATUS fs;
	XI64 freeSpace,actualFreeSpace,expectedFreeSpace;
	XTVFSDetailedSpaceInfo diskDetailedInfo;
	char res_str[255];

	fs = Phase3_1_GetFreeSpace(&freeSpace);
	fs = XTVFS_DetailedDiskFreeSpace("A:",&diskDetailedInfo);

	XI64Set(&actualFreeSpace,&diskDetailedInfo.DiskActualFreeSpace);
	XI64Set(&expectedFreeSpace,&diskDetailedInfo.DiskExpectedFreeSpace);
		
	sprintf(res_str,"CheckFreeSpaceIsValid: freeSpace = %s, ",XI64ToChar(&freeSpace));
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	sprintf(res_str,"diskActualFreeSpace = %s, ", XI64ToChar(&actualFreeSpace));
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	sprintf(res_str,"diskExpectedFreeSpace = %s\n",XI64ToChar(&expectedFreeSpace));
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	
	if (!(XI64Equal(&freeSpace,&actualFreeSpace) && XI64Equal0(&expectedFreeSpace)))
		return XTVFS_ERROR;
	else
		return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Phase3_1_DiskFreeSpace
  \Description: Making a fragmented disk - 
		a.	Allocate 100,150,200,250,300,350,400,450,500,550,600,650,700,750,800 
			clusters per file and fill the disk (~240 files in 160GB disk).
		b.	Delete every fourth file. 
		c.	Changing the DelTaskSleep time so that the deletiond task will not be
			performed untill all files are sent to deletion queue.
		d.	After each deletion - check that deleted file's space is added to
			expected free space & the actual free space stays the same.
		e.	Wait for deletion task to delete all files in queue.
		f.	Check the free space again.
		NOTE : Must format disk before the test
  \Parameters: None.
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Phase3_1_DiskFreeSpace(void)
{
	XTVFSSTATUS fs;
	char fileName[20] = {""};
	char res_str[255];
	int sizeToDelete;
	long i,j,deletedFiles;
	long numOfWriting[15]={100,150,200,250,300,350,400,450,500,550,600,650,700,750,800};
	xtvfsMode mode = XFS_MODE_WRITE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	XI64 freeSpace,actualFreeSpace,expectedFreeSpace,sizeToAdd;
	XTVFSDetailedSpaceInfo diskDetailedInfo;
	unsigned long sleepTime;
	int delay = NDS_OS_Time_Tick_Per_Sec();

	fs = CheckFreeSpaceIsValid();
	if(fs==XTVFS_ERROR)
	{	
		sprintf(res_str,"Phase3_1_DiskFreeSpace: free space check after format failed. Test ends.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return XTVFS_ERROR;
	}
	i=0;
	fs = Phase3_1_OpenWriteClose(i,2,mode);
	i++;

	j=0;
	while (!XI64Equal0(&freeSpace)) /*While there is still free space*/
	{	
		if (!(j%15))
			j=0;
			
		fs = Phase3_1_OpenWriteClose(i,numOfWriting[j],mode);
		fs = Phase3_1_GetFreeSpace(&freeSpace);
		
		i++;
		j++;
	}
	sprintf(res_str,"Phase3_1_DiskFreeSpace: Number of files created =: %ld.\n",i-1);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

	fs = CheckFreeSpaceIsValid();
	if(fs==XTVFS_ERROR)
	{	
		sprintf(res_str,"Phase3_1_DiskFreeSpace: free space check after file's creation failed. Test ends.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return XTVFS_ERROR;
	}

	sleepTime = DelTaskGetSleepTimeBetweenDel();
	/* Changing the sleep time, so that the deletion task will not "wake up" before the all wanted file will
	   be send to the deletion queue */	
	DelTaskSetSleepTimeBetweenDel(180000);	/*3 minutes*/
	sprintf(fileName, "F%d.STR", 0);
	fs = FSTests_DelFile(fileName);
	fs = XTVFS_DetailedDiskFreeSpace("A:",&diskDetailedInfo);
	while (!(XI64Equal0(&diskDetailedInfo.DiskExpectedFreeSpace)))
	{
		NDS_OS_Time_Delay(delay);
		fs = XTVFS_DetailedDiskFreeSpace("A:",&diskDetailedInfo);
	}
	
	j=i-1;		/*j is the number of files created*/
	deletedFiles=0;
	XI64SetLong(&expectedFreeSpace,0,0);

	fs = XTVFS_DetailedDiskFreeSpace("A:",&diskDetailedInfo);
	XI64Set(&actualFreeSpace,&diskDetailedInfo.DiskActualFreeSpace);

	/*Going over all files created*/
	for(i=1,sizeToDelete = 0; i<=j; i++, sizeToDelete++)
	{	
		if (sizeToDelete>14)
			sizeToDelete = 0;
		/*Deleting every fourth file.*/
		if (!(i%4))
		{
			sprintf(fileName, "F%ld.STR", i);
			fs = FSTests_DelFile(fileName);
			if(fs==XTVFS_SUCCEED)
			{
				deletedFiles++;
				sprintf(res_str,"Phase3_1_DiskFreeSpace: %s deleted.\n",fileName);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
			}
			else
				return fs;
			/*Checking that the deleted file added to the expected free space */
			XI64SetLong(&sizeToAdd,0,ALLOCATION_UNIT*numOfWriting[sizeToDelete]);
			XI64Add(&expectedFreeSpace,&expectedFreeSpace,&sizeToAdd);

			fs = XTVFS_DetailedDiskFreeSpace("A",&diskDetailedInfo);
			if (!(XI64Equal(&diskDetailedInfo.DiskExpectedFreeSpace,&expectedFreeSpace)))
			{
				sprintf(res_str,"Phase3_1_DiskFreeSpace: Expected free space check after file's deletion failed. Test ends.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				sprintf(res_str,"API returned expectedFreeSpace = %s ,",XI64ToChar(&diskDetailedInfo.DiskExpectedFreeSpace));
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				sprintf(res_str,"accumulated expectedFreeSpace = %s\n",XI64ToChar(&expectedFreeSpace));
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

				return XTVFS_ERROR;
			}
			/*See that actual free space doesn't change when expected free space is not deleted yet*/
			if (!(XI64Equal(&actualFreeSpace,&diskDetailedInfo.DiskActualFreeSpace)))
			{
				sprintf(res_str,"Phase3_1_DiskFreeSpace: Actual free space check after file's deletion failed. Test ends.\n");
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				sprintf(res_str,"API returned actualFreeSpace before delete = %s. expectedFreeSpace after F%ld.STR",XI64ToChar(&diskDetailedInfo.DiskActualFreeSpace),i);
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
				sprintf(res_str,"delete = %s\n",XI64ToChar(&actualFreeSpace));
				SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

				return XTVFS_ERROR;
			}
		}
	}

	DelTaskSetSleepTimeBetweenDel(20);
	/* Wait for deletion task to delete all files*/
	fs = XTVFS_DetailedDiskFreeSpace("A:",&diskDetailedInfo);
	while (!(XI64Equal0(&diskDetailedInfo.DiskExpectedFreeSpace)))
	{
		NDS_OS_Time_Delay(delay);
		fs = XTVFS_DetailedDiskFreeSpace("A:",&diskDetailedInfo);
	}

	fs = CheckFreeSpaceIsValid();
	if(fs==XTVFS_ERROR)
	{	
		sprintf(res_str,"Phase3_1_DiskFreeSpace: free space check after deletion task finished failed. Test ends.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		return XTVFS_ERROR;
	}

	sprintf(res_str,"Phase3_1_DiskFreeSpace: Test ended successfully. Number of files created: %ld. Number of files deleted: %ld\n",j,deletedFiles);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);

	/*Setting the sleep time to its original time*/
	DelTaskSetSleepTimeBetweenDel(sleepTime);

	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*\
  \Function Phase3_1_Make256Files
  \Description: Making the maximum allowed files and sending to delete. Setting the
				sleep time to 10 minutes in order to be able to perform tests with 
				full queue
  \Parameters: None.
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Phase3_1_Make256Files(void)
{
	XTVFSSTATUS fs;
	char fileName[20] = {""};
	char res_str[255];
	int i;
	xtvfsMode mode1 = XFS_MODE_WRITE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;

	for(i=0;i<= MAX_FILES_IN_QUEUE;i++)
		fs = Phase3_1_OpenWriteClose(i,5,mode1);

	DelTaskSetSleepTimeBetweenDel(600000);	/*10 minutes*/
	sprintf(fileName, "F%d.STR", 0);
	fs = FSTests_DelFile(fileName);

	for(i=1; i<= MAX_FILES_IN_QUEUE; i++)
	{
		sprintf(fileName, "F%d.STR", i);
		FSTests_DelFile(fileName);
	}

	sprintf(res_str,"Phase3_1_Make256Files: Reboot the box now or setPowerState.\n");
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
		
	return XTVFS_SUCCEED;
}

/*============================================================================*\
  \Function FSTests_Phase3_1
  \Description: #43 . Makes tests on phase 3.1 FS, according to the testnum
					  parameter.
  \Parameters:
	_in_	testNumber	- The test number that should be done.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_Phase3_1(int testNumber)
{
	XTVFSSTATUS fs = XTVFS_ERROR;

	reservationSize = FreeSpaceManager_Get_Preorder_size();
	switch (testNumber)
	{
		case 1:
			fs = Phase3_1_Deletion_1();
		break;
		case 2:
			fs = Phase3_1_FreeSpaceManager_1();
		break;
		case 3:
			fs = Phase3_1_FreeSpaceManager_2();
		break;
		case 4:
			fs = Phase3_1_FreeSpaceManager_3();
		break;
		case 5:
			fs = Phase3_1_Deletion_2();
		break;
		case 6:
			fs = Phase3_1_Extent_1();
		break;
		case 7:
			fs = Phase3_1_LowRead_lowWrite();
		break;
		case 8:
			fs = Phase3_1_DiskFreeSpace();
		break;
		case 9:
			fs = Phase3_1_Make256Files();
		break;

	}

	return fs;
}

/*============================================================================*\
  \Function FSTests_CheckFreeSpaceListVsFAT
  \Description: #48 . Checks the free space list via the VFAT.
  \Parameters: None.
  \Returns: None.
\*============================================================================*/
void FSTests_CheckFreeSpaceListVsFAT(void)
{
	int stat;
	char res_str[255];

	stat = CheckFreeSpaceListVsFAT();
	if (stat)
	{
		sprintf(res_str,"FSTests_CheckFreeSpaceListVsFAT: The free space list vs. the VFAT information are identical.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"FSTests_CheckFreeSpaceListVsFAT: The free space list vs. the VFAT information are NOT identical.\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
}

/*============================================================================*\
  \Function FSTests_CompareExtFileWithFAT
  \Description: #47 . Compares the FAT and extent files if identical.
  \Parameters:
	_in_	filename	- The file name to be compared.
  \Returns: None.
\*============================================================================*/
void FSTests_CompareExtFileWithFAT(char* filename)
{
	XTVFSSTATUS fs;
	char res_str[255];
	int context;

	fs = XTVFS_OpenContext(&context);
	fs = CompareExtFileWithFAT(filename,context);
	if (fs!=XTVFS_SUCCEED)	/*XTVFS_SUCCEED if everthing ok and FAT and extent identical, other if error.*/
	{
		sprintf(res_str,"FSTests_CompareExtFileWithFAT: FAT and extent are NOT identical\n");

		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
	else
	{
		sprintf(res_str,"FSTests_CompareExtFileWithFAT: FAT and extent identical\n");
		SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
	}
}

/*============================================================================*\
  \Function FSTests_GetMaxOpenedStreams
  \Description: #46 . Gets the max number of open stream files.
  \Parameters: None
  \Returns: None.
\*============================================================================*/
void FSTests_GetMaxOpenedStreams(void)
{
	char res_str[255];
	int maxOpen;

	maxOpen = GetMaxOpenedStreams();
	sprintf(res_str,"FSTests_GetMaxOpenedStreams: The max number of opened stream files is: %d\n",maxOpen);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
}

/*============================================================================*\
  \Function FSTests_Get_Preorder_size
  \Description: #45 . Gets the current pre-order size.
  \Parameters: None.
  \Returns: None.
\*============================================================================*/
void FSTests_Get_Preorder_size(void)
{
	char res_str[255];
	unsigned long size;

	size = FreeSpaceManager_Get_Preorder_size();
	sprintf(res_str,"FSTests_Get_Preorder_size: The current preorder size (in clusters) is: %lu\n",size);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
}

/*============================================================================*\
  \Function FSTests_Set_Preorder_size
  \Description: #44 . Sets the pre-order sizeto a new value.
  \Parameters:
	_in_	size - The new pre-order size.
  \Returns: None.
\*============================================================================*/
void FSTests_Set_Preorder_size(unsigned long size)
{
	char res_str[255];

	FreeSpaceManager_Set_Preorder_size(size);
	reservationSize = size;
	sprintf(res_str,"FSTests_Set_Preorder_size: The new preorder size (in clusters) is: %lu\n",size);
	SendMsg2PC(1,255,100,0,(XUCHAR*)res_str);
}

#endif /* PHASE_3_1 */

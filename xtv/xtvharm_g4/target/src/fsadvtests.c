/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
* \IMPLEMENTATION DETAILS : This file is created to support all the Basic Advanced File-System 
*							sub commands in the Harmonizer tool. It based on the FsTests64
*							file. The origin file has been divided on 3 functional files :
*							1) FsBasTests (The current file).
*			------>			2) FsAdvTests (Contains basic advanced tests).
*							3) XTVFSAdvTests (Contains XTVFS advanced tests).
*                            These tests enable implementing the basic test on the 
*                           File-System ATP in order to check the File-System API for 
*							the QC team.
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : FsAdvTests.c
*  Author              : Yoram Sababn
*  Originated          : 27/03/05
*  Updated			   : 03/08/05
*
*  Following is the Harmonizer functions list included in this file : 
*	General File-System tests :
*	---------------------------
*					FSTests_MulCreRenaRem
*					FSTests_GetDirStruct
*					FSTests_FillDisk
*					FSTests_CreateFiles
*					FSTests_InvalidHandle
*					FSTests_MultipleThreads
*					FSTests_AllocationTest
*					FSTests_MPEGStreamWrite
*					FSTests_MPEGStreamRead
*	       Power state tests :
*	       -------------------
*					FSTests_PowerStateScriptParser
*	Internal Function List:
*	-----------------------
*					getMultiThreadedFlag
*					orMultiThreadedFlag
*					andMultiThreadedFlag
*					setMultiThreadedFlag
*					StreamWriting
*					StreamReading
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 5 $$Author: Ysabban $$Date: 9/05/05 3:03p $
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

/* Project include files */
#include "xtvtypes.h"
#include "xporting.h"
#include "fsbastests.h"
#include "fsadvtests.h"
#include "xtvhd.h"
#include "harmonizer.h"
#include "harmutil.h"
#include "priorities.h"
#include "xdebug_ng.h"
#include "xhdebug.h"
#include "fstestdef.h"
#include "harmctrl.h"
#include "llt-fs.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
//#ifdef HARMONIZER_PDL
XDEBUG_DEFINE_FILE(__FILE__, HARM)
//#else
//XDEBUG_DEFINE_FILE(__FILE__, LLT);
//#endif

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
#define MB1				0x100000U
#define	MB500			(((0x200U*MB1)/ALLOCATION_UNIT)*ALLOCATION_UNIT)  /* ~500Mb */
#define	GB1				(MB500*2U) /*(((0x400U*MB1)/ALLOCATION_UNIT)*ALLOCATION_UNIT)   ~1Gb */
#define	GB2				(MB500*4U) /*(((0x800U*MB1)/ALLOCATION_UNIT)*ALLOCATION_UNIT)   ~2Gb */
#define FSTESTSFULL		0x00000fff/*XTVFSSTATUS flag*/
#define LBA_SIZE		0x200U
#define CHUNK			(32L*LBA_SIZE)	/*(47L*LBA_SIZE)*/	/*47Kb/2 (188 packets compatible) for DMA operation*/
#define BUFFERMAXSIZE	(CHUNK*0x2L)	/*1/2 Mb+(188 packets compatible) max size for cluster*/
#define ADATASIZE		0x2000U			/*8 Kb cluster size*/
#define LBA_INC			(BUFFERMAXSIZE/LBA_SIZE)

/*
  Define parameters for the task.  The priority and stack size are based on
  suggestions by Shlomi Waksman, and may be changed in the future as needed.
 */
#define TASK_QUEUE_LENGTH		0x10
#define MULTI_THREADED_TEST_TASK_STACK_SIZE		HARM_TASK_STACK_SIZE /*6000 *(HARM_TASK_STACK_SIZE/3)*/

#define	_GROUP_ID_      XDEBUG_G_HARM
#define	_FILE_NAME_     "fsadvtests.c"
//#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY
//static	char FileName1[15] = "B:\\XXX";
//#else
//static	char FileName1[15] = "A:\\XXX";
//#endif
typedef int TASK_MSG;

/*** Play Position reporting data ***/

enum
{
	TASK1READY		=0x1,
	TASK2READY		=0x2,
	TASK3READY		=0x4,

	TASK1FINISHED	=0x10,
	TASK2FINISHED	=0x20,
	TASK3FINISHED	=0x40,

	TASK1ERROR		=0x100,
	TASK2ERROR		=0x200,
	TASK3ERROR		=0x400
};

/*****************************************************************************\
\Variables
\*****************************************************************************/

static char drive='A';

/* Buffers for read/write operations (for maxinmum 3 tasks). */
static char statBuff0[BUFFERMAXSIZE*4+16],statBuff1[BUFFERMAXSIZE+16],statBuff2[BUFFERMAXSIZE+16];
static char statBuff00[BUFFERMAXSIZE*4+16],statBuff11[BUFFERMAXSIZE+16],statBuff22[BUFFERMAXSIZE+16];

static unsigned long				MultiTaskingHandle1;
static unsigned long				MultiTaskingHandle2;
static unsigned long				MultiTaskingHandle3;

static int						    multiThreadedFlag=0;

static void						    *Sem;
static void						    *SemAsCritcal;

/*****************************************************************************\
\Functions Prototypes
\*****************************************************************************/

static X_NDS_OS_MAIN_FUNCTION         Step0Task1;
static X_NDS_OS_MAIN_FUNCTION         Step0Task2;
static X_NDS_OS_MAIN_FUNCTION         Step1Task1;
static X_NDS_OS_MAIN_FUNCTION         Step1Task2;
static X_NDS_OS_MAIN_FUNCTION         Step2Task1;
static X_NDS_OS_MAIN_FUNCTION         Step2Task2;
static X_NDS_OS_MAIN_FUNCTION         Step3Task1;
static X_NDS_OS_MAIN_FUNCTION         Step3Task2;
static X_NDS_OS_MAIN_FUNCTION         Step3Task3;
static X_NDS_OS_MAIN_FUNCTION         Step4Task1;
static X_NDS_OS_MAIN_FUNCTION         Step4Task2;
static X_NDS_OS_MAIN_FUNCTION         Step4Task3;
static X_NDS_OS_MAIN_FUNCTION         Step5Task1;
static X_NDS_OS_MAIN_FUNCTION         Step5Task2;
static X_NDS_OS_MAIN_FUNCTION         Step6Task1;
static X_NDS_OS_MAIN_FUNCTION         Step6Task2;
static X_NDS_OS_MAIN_FUNCTION         Step7Task1;
static X_NDS_OS_MAIN_FUNCTION         Step7Task2;
static X_NDS_OS_MAIN_FUNCTION         Step8Task1;
static X_NDS_OS_MAIN_FUNCTION         Step8Task2;
static X_NDS_OS_MAIN_FUNCTION         Step9Task1;
static X_NDS_OS_MAIN_FUNCTION         Step9Task2;
static X_NDS_OS_MAIN_FUNCTION         Step9Task3;
static X_NDS_OS_MAIN_FUNCTION         Step10Task1;
static X_NDS_OS_MAIN_FUNCTION         Step10Task2;
static X_NDS_OS_MAIN_FUNCTION         Step10Task3;
static X_NDS_OS_MAIN_FUNCTION         Step20Task1;
static X_NDS_OS_MAIN_FUNCTION         Step20Task2;
static X_NDS_OS_MAIN_FUNCTION         Step21Task1;
static X_NDS_OS_MAIN_FUNCTION         Step21Task2;
static X_NDS_OS_MAIN_FUNCTION         Step22Task1;
static X_NDS_OS_MAIN_FUNCTION         Step22Task2;

static X_NDS_OS_MAIN_FUNCTION         Step23Task1;
static X_NDS_OS_MAIN_FUNCTION         Step23Task2;
static X_NDS_OS_MAIN_FUNCTION         Step23Task3;
static X_NDS_OS_MAIN_FUNCTION         Step24Task1;
static X_NDS_OS_MAIN_FUNCTION         Step24Task2;
static X_NDS_OS_MAIN_FUNCTION         Step25Task1;
static X_NDS_OS_MAIN_FUNCTION         Step25Task2;
static X_NDS_OS_MAIN_FUNCTION         MultiTask1;
static X_NDS_OS_MAIN_FUNCTION         MultiTask2;
static X_NDS_OS_MAIN_FUNCTION         MultiTask3;

int getMultiThreadedFlag(void);
int orMultiThreadedFlag(int maskedFlag);
int andMultiThreadedFlag(int maskedFlag);
int setMultiThreadedFlag(int maskedFlag);
XTVFSSTATUS readFromDevice_X_Times(xtvfsFile handleLocal,int times,int delay,int size);
/*---------------------------------------------------------------------------*\
  \Function getMultiThreadedFlag
  \Description: Returns the Multi thread flag for the states of tasks.
  \Parameters: None
  \Returns: Int
\*---------------------------------------------------------------------------*/
int getMultiThreadedFlag(void)
{
	int int_flag;
 
	if(X_NDS_OS_RequestSemaphore(SemAsCritcal) != X_NDS_OS_STATUS_OK)
	{
		FSSecErrmsgHandler(INDX_99_GEN_FAIL_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 19901 - Err handle sem */ 
		return (-1);
	}
	int_flag = multiThreadedFlag;
    if (X_NDS_OS_ReleaseSemaphore(SemAsCritcal) != X_NDS_OS_STATUS_OK)
	{
		FSSecErrmsgHandler(INDX_99_GEN_FAIL_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 19901 - Err handle sem */ 
		return (-1);
	}

	return int_flag;
}

/*---------------------------------------------------------------------------*\
  \Function orMultiThreadedFlag
  \Description: Makes OR of the current thread flag with a new one.
  \Parameters:
	_in_	maskedFlag - The flag to be OR.
  \Returns: Int.
\*---------------------------------------------------------------------------*/
int orMultiThreadedFlag(int maskedFlag)
{
	int int_flag;
 
	if(X_NDS_OS_RequestSemaphore(SemAsCritcal) != X_NDS_OS_STATUS_OK)
	{
		FSSecErrmsgHandler(INDX_99_GEN_FAIL_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 19901 - Err handle sem */ 
		return (-1);
	}
	multiThreadedFlag=multiThreadedFlag | maskedFlag;
	int_flag = multiThreadedFlag;
    if (X_NDS_OS_ReleaseSemaphore(SemAsCritcal) != X_NDS_OS_STATUS_OK)
	{
		FSSecErrmsgHandler(INDX_99_GEN_FAIL_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 19901 - Err handle sem */ 
		return (-1);
	}

	return int_flag;
}

/*---------------------------------------------------------------------------*\
  \Function andMultiThreadedFlag
  \Description: Makes AND of the current thread flag with a new flag.
  \Parameters:
	_in_	maskedFlag - The flag to be AND.
  \Returns: Int.
\*---------------------------------------------------------------------------*/
int andMultiThreadedFlag(int maskedFlag)
{
	int int_flag;
 
	if(X_NDS_OS_RequestSemaphore(SemAsCritcal) != X_NDS_OS_STATUS_OK)
	{
		FSSecErrmsgHandler(INDX_99_GEN_FAIL_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 19901 - Err handle sem */ 
		return (-1);
	}
	multiThreadedFlag=multiThreadedFlag & maskedFlag;
	int_flag = multiThreadedFlag;
    if (X_NDS_OS_ReleaseSemaphore(SemAsCritcal) != X_NDS_OS_STATUS_OK)
	{
		FSSecErrmsgHandler(INDX_99_GEN_FAIL_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 19901 - Err handle sem */ 
		return (-1);
	}

	return int_flag;
}

/*---------------------------------------------------------------------------*\
  \Function setMultiThreadedFlag
  \Description: Sets the thread flag to a new value.
  \Parameters:
	_in_	maskedFlag - The flag to be AND.
  \Returns: Int.
\*---------------------------------------------------------------------------*/
int setMultiThreadedFlag(int maskedFlag)
{
	int int_flag;
 
	if(X_NDS_OS_RequestSemaphore(SemAsCritcal) != X_NDS_OS_STATUS_OK)
	{
		FSSecErrmsgHandler(INDX_99_GEN_FAIL_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 19901 - Err handle sem */ 
		return (-1);
	}
	multiThreadedFlag = maskedFlag;
	int_flag = multiThreadedFlag;
    if (X_NDS_OS_ReleaseSemaphore(SemAsCritcal) != X_NDS_OS_STATUS_OK)
	{
		FSSecErrmsgHandler(INDX_99_GEN_FAIL_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 19901 - Err handle sem */ 
		return (-1);
	}

	return int_flag;
}

/*---------------------------------------------------------------------------*\
  \Function StreamWriting
  \Description: Stub stream writing function
  \Parameters: 
	_in_	buffer	- The buffer to be written on disk.
	_in_	lba		- The Logical Block Address on disk.
	_in_	size	- The size in bytes.
  \Returns: Long.
\*---------------------------------------------------------------------------*/
long StreamWriting(char *buffer,XULONG lba,long size)
{
	XSTATUS xstat;
	char res_str[30];

	xstat=XHddLowWrite((int)0,(XULONG)lba,(void*)buffer, (XUSHORT)(size/LBA_SIZE));
	if (xstat==X_OK)
		return (XTVFS_SUCCEED);

	sprintf(res_str,"The status is %d.",(int)xstat);
	FSSecErrmsgHandler(INDX_99_GEN_FAIL_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, res_str); /* 19902 - Err write stream */ 
	return (XTVFS_ERROR);
}

/*---------------------------------------------------------------------------*\
  \Function StreamReading
  \Description: Stub stream reading function
  \Parameters:
	_out_	buffer	- The buffer to be written on disk.
	_in_	lba		- The Logical Block Address on disk.
	_in_	size	- The size in bytes.
  \Returns: Long.
\*---------------------------------------------------------------------------*/
long StreamReading(char *buffer,XULONG lba,long size)
{
	XSTATUS xstat;
	char res_str[30];

	xstat=XHddLowRead((int)0,(XULONG)lba,(void*)buffer, (XUSHORT)(size/LBA_SIZE));
	if (xstat==X_OK)
		return (XTVFS_SUCCEED);
	else
	{
		sprintf(res_str,"The status is %d.",(int)xstat);
		FSSecErrmsgHandler(INDX_99_GEN_FAIL_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, res_str); /* 19903 - Err read stream */ 
		return (XTVFS_ERROR);
	}
}

/*============================================================================*\
  \Function FSTests_MulCreRenaRem
  \Description: #13 . Handle multiple file creation, renaming and removing.
  \Parameters:
	_in_	type	- The file type {DATA .. MPEG}.
	_in_	step	- The step to be done {1..4}, regarding the file type.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_MulCreRenaRem(file_Type type, int step)
{
	XTVFSSTATUS fs;
	char res_str[255];
	XI64 offset,place64;
	int i,j,I,reswr,resre;
	char oldfile[50]="file1",newfile[50]="file11";
	char path[50],extpath[50];
	xtvfsFile handle;
XDEBUG_DEFINE_FUNC(FSTests_MulCreRenaRem)	
	switch (type)
	{
	case DATA:/*Data file*/
		switch (step)
		{
		case 1:
			for (j=1;j<=5;j++)
			{
				sprintf(path,"%c:\\dir%c",drive,(char)(48+j));
				fs=XTVFS_MkDir(path);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 11301 - Err making dir */ 
					return (fs);
				}

				for (i=1;i<=10;i++)
				{
					if (i<10)
						sprintf(path,"%c:\\dir%c\\subdir%c",drive,(char)(48+j),(char)(48+i));
					else
						sprintf(path,"%c:\\dir%c\\subdir1%c",drive,(char)(48+j),(char)(48+i-10));
					fs=XTVFS_MkDir(path);
					if(fs!=XTVFS_SUCCEED)
					{
						FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 11301 - Err making dir */ 
						return (fs);
					}
				}
				for (i=10;i>0;i=i-1)
				{
					if (i<10)
						sprintf(path,"%c:\\dir%c\\subdir%c",drive,(char)(48+j),(char)(48+i));
					else
						sprintf(path,"%c:\\dir%c\\subdir1%c",drive,(char)(48+j),(char)(48+i-10));
					fs=XTVFS_RmDir(path);
					if(fs!=XTVFS_SUCCEED)
					{
						FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, path); /* 11302 - Err rem dir */ 
						return (fs);
					}
				}
			}
			break;
		case 2:
			for (j=1;j<6;j=j+1)
			{
				sprintf(path,"%c:\\dir%c",drive,(char)(48+j));
				sprintf(extpath,"%c:\\dir1%c",drive,(char)(48+j));
				fs=XTVFS_Rename(path,extpath);
				if(fs!=XTVFS_SUCCEED)
				{
					sprintf(res_str, "%s to new %s.",path, extpath);
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, res_str); /* 11303 - Err ren dir */ 
					return (fs);
				}

				sprintf(extpath,"%c:\\dir1%c\\subdir%c",drive,(char)(48+j),(char)(48+j));
				fs=XTVFS_MkDir(extpath);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, extpath); /* 11301 - Err making dir */ 
					return (fs);
				}
			}
			break;
		case 3:
			I=1;
			for (j=11;j<16;j=j+1)
			{
				sprintf(extpath,"%c:\\dir1%c",drive,(char)(48+j-10));
				fs=XTVFS_setCWD(extpath);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, extpath); /* 11304 - Err set CWD */ 
					return (fs);
				}

				sprintf(oldfile,"file%c",(char)(48+I));
				fs=FSTests_CreateFile(oldfile,DATA,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_04_IN_ERROR_BLOCK, oldfile); /* 11305 - Err create file */ 
					return fs;
				}

				fs=FSTests_CloseFile(oldfile,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, oldfile); /* 11306 - Err close file */ 
					return fs;
				}

				sprintf(extpath,"%c:\\dir1%c\\subdir%c",drive,(char)(48+j-10),(char)(48+j-10));
				fs=XTVFS_setCWD(extpath);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, extpath); /* 11304 - Err set CWD */ 
					return (fs);
				}

				fs=FSTests_CreateFile(oldfile,DATA,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_04_IN_ERROR_BLOCK, oldfile); /* 11305 - Err create file */ 
					return fs;
				}

				fs=FSTests_CloseFile(oldfile,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, oldfile); /* 11306 - Err close file */ 
					return fs;
				}

				sprintf(newfile,"file1%c",(char)(48+I));
				fs=XTVFS_Rename(oldfile,newfile);
				if(fs!=XTVFS_SUCCEED)
				{
					sprintf(res_str, "%s to new %s.",oldfile, newfile);
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, res_str); /* 11303 - Err ren dir */ 
					return (fs);
				}
				I=I+1;
			}
			break;

		case 4:
			I=1;
			for (j=11;j<16;j=j+1)
			{
				sprintf(extpath,"%c:\\dir1%c",drive,(char)(48+j-10));
				fs=XTVFS_setCWD(extpath);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, extpath); /* 11304 - Err set CWD */ 
					return (fs);
				}

				sprintf(oldfile,"file%c",(char)(48+I));
				fs=XTVFS_Delete(oldfile);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, oldfile); /* 11307 - Err delete file */ 
					return (fs);
				}

				sprintf(extpath,"%c:\\dir1%c\\subdir%c",drive,(char)(48+j-10),(char)(48+j-10));
				fs=XTVFS_setCWD(extpath);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, extpath); /* 11304 - Err set CWD */ 
					return (fs);
				}

				sprintf(newfile,"file1%c",(char)(48+I));
				FSTests_OpenFile(newfile,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
				reswr=FSTests_OpenAndWrite(newfile,ADATASIZE,1,NULL);
				if (reswr==-1)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_07_IN_ERROR_BLOCK, newfile); /* 11308 - Err write file */ 
					return XTVFS_ERROR;
				}

				XI64SetLong(&offset, 0, 0);
				fs=FSTests_OpenAndSeek(newfile,&offset,XFS_SEEK_MODE_SET,&place64);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_08_IN_ERROR_BLOCK, newfile); /* 11309 - Err seek file */ 
					return fs;
				}

				resre=FSTests_OpenAndRead(newfile,ADATASIZE,1,1,NULL);
				if (resre==-1 || resre!=reswr || resre!=ADATASIZE)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_09_IN_ERROR_BLOCK, newfile); /* 11310 - Err read file */ 
					return XTVFS_ERROR;
				}

				fs=FSTests_CloseFile(newfile,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, newfile); /* 11306 - Err close file */ 
					return fs;
				}
				I++;
			}
			break;
		default:
		    XDEBUG_HIGH_REPORT_1(0u,"Step %d is invalid.", step);
		}
		break;
	case MPEG:
		switch (step)
		{
		case 1:/*create*/
			for (j=1;j<6;j=j+1)
			{
				sprintf(path,"%c:\\DIR%c",drive,(char)(48+j));
				if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_10_IN_ERROR_BLOCK, path); /* 11311 - Err set dir */ 
					return XTVFS_ERROR;
				}

				sprintf(path,"VF%c.STR",(char)(48+j));
				if(FSTests_CreateFile(path,MPEG,&handle)!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_04_IN_ERROR_BLOCK, path); /* 11305 - Err create file */ 
					return XTVFS_ERROR;
				}

				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, path); /* 11306 - Err close file */ 
					return fs;
				}

				sprintf(path,"DF%c",(char)(48+j));
				if(FSTests_CreateFile(path,DATA,&handle)!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_04_IN_ERROR_BLOCK, path); /* 11305 - Err create file */ 
					return XTVFS_ERROR;
				}

				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, path); /* 11306 - Err close file */ 
					return fs;
				}
			}
			break;
		case 2:/*write*/
			for (j=1;j<6;j=j+1)
			{
				sprintf(path,"%c:\\DIR%c",drive,(char)(48+j));
				if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_10_IN_ERROR_BLOCK, path); /* 11311 - Err set dir */ 
					return XTVFS_ERROR;
				}

				sprintf(path,"VF%c.STR",(char)(48+j));
				FSTests_OpenFile(path,&handle,XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE + XFS_MODE_TRUNCATE + XFS_MODE_VFS);

				if(FSTests_MPEGStreamWrite(path,MB500,0,1,statBuff0)!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_07_IN_ERROR_BLOCK, path); /* 11308 - Err write file */ 
					return XTVFS_ERROR;
				}

				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, path); /* 11306 - Err close file */ 
					return fs;
				}

				sprintf(path,"DF%c",(char)(48+j));
				FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);

				if(FSTests_OpenAndWrite(path,ADATASIZE,1,NULL)<0)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_07_IN_ERROR_BLOCK, path); /* 11308 - Err write file */ 
					return XTVFS_ERROR;
				}

				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, path); /* 11306 - Err close file */ 
					return fs;
				}
			}
			break;
		case 3:/*read*/
			for (j=1;j<6;j=j+1)
			{
				sprintf(path,"%c:\\DIR%c",drive,(char)(48+j));
				if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_10_IN_ERROR_BLOCK, path); /* 11311 - Err set dir */ 
					return XTVFS_ERROR;
				}

				sprintf(path,"VF%c.STR",(char)(48+j));
				FSTests_OpenFile(path,&handle,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY);

				XI64SetLong(&offset, 0, 0);
				if(FSTests_MPEGStreamRead(path,&offset,MB500,statBuff0)!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 11310 - Err read file */ 
					return XTVFS_ERROR;
				}

				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, path); /* 11306 - Err close file */ 
					return fs;
				}

				sprintf(path,"DF%c",(char)(48+j));
				FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);

				XI64SetLong(&offset, 0, 0);
				if(FSTests_OpenAndSeek(path,&offset,0,&place64)!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_08_IN_ERROR_BLOCK, path); /* 11309 - Err seek file */ 
					return XTVFS_ERROR;
				}

				if((long)FSTests_OpenAndRead(path,ADATASIZE,1,0,NULL)<0)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 11310 - Err read file */ 
					return XTVFS_ERROR;
				}

				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, path); /* 11306 - Err close file */ 
					return fs;
				}
			}
			break;
		case 4:/*rename...*/
			for (j=1;j<6;j=j+1)
			{
				sprintf(path,"%c:\\DIR%c",drive,(char)(48+j));
				if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_10_IN_ERROR_BLOCK, path); /* 11311 - Err set dir */ 
					return XTVFS_ERROR;
				}

				sprintf(path,"VF%c.STR",(char)(48+j));
				sprintf(extpath,"VF1%c.STR",(char)(48+j));
				if(FSTests_Rename(path,extpath,&handle)!=XTVFS_SUCCEED)
				{
					sprintf(res_str, "%s to new %s.",path, extpath);
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, res_str); /* 11303 - Err ren dir */ 
					return XTVFS_ERROR;
				}

				sprintf(path,"DF%c",(char)(48+j));
				FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);

				XI64SetLong(&offset, 0, 0);
				if(FSTests_OpenAndSeek(path,&offset,0,&place64)!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_08_IN_ERROR_BLOCK, path); /* 11309 - Err seek file */ 
					return XTVFS_ERROR;
				}

				if((long)FSTests_OpenAndRead(path,ADATASIZE,1,0,NULL)<0)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_09_IN_ERROR_BLOCK, path); /* 11310 - Err read file */ 
					return XTVFS_ERROR;
				}

				sprintf(extpath,"DF1%c",(char)(48+j));
				FSTests_OpenFile(extpath,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);

				if(FSTests_OpenAndWrite(extpath,ADATASIZE,1,NULL)<0)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_07_IN_ERROR_BLOCK, extpath); /* 11308 - Err write file */ 
					return XTVFS_ERROR;
				}

				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, path); /* 11306 - Err close file */ 
					return fs;
				}

				fs=FSTests_CloseFile(extpath,&handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, extpath); /* 11306 - Err close file */ 
					return fs;
				}
			}
			if(FSTests_SetDirectory("A:\\DIR1")!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_10_IN_ERROR_BLOCK, "A:\\DIR1"); /* 11311 - Err set dir */ 
				return XTVFS_ERROR;
			}

			if(FSTests_DelFile("VF11.STR")!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_05_MUL_TEST_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "VF11.STR"); /* 11307 - Err delete file */ 
				return XTVFS_ERROR;
			}
			break;
		}
	}
	return XTVFS_SUCCEED;
}

/*============================================================================*\
  \Function FSTests_GetDirStruct
  \Description: #14 . Get directory structure as tree
  \Parameters:
	_in_	path		- The file name path
	_in_	withdots	- Should print dots ?
	_in_	sub			- With sub-directory ?
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_GetDirStruct(char *path,int withdots,char sub)
{
	int ne=0;
	Nboolean b_dir;
	XTVFSSTATUS fs;
	XULONG result_str[255];
	char *res_str=(char*)result_str;
	static char ancestordir[15]="root";
	char tmpancestordir[15];
	xtvfsStatusObject statobj;
	
	XDEBUG_DEFINE_FUNC(FSTests_GetDirStruct)
	fs=XTVFS_GFirst( &statobj,path);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_06_GET_DIR_STRUCT_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 11401 - Err GFirst */ 
		return fs;
	}
	do
	{
		if (statobj.filename[0]!='.' || withdots)
		{
			ne++;
			sprintf(res_str,"%15s   %s in : %s",statobj.filename,XI64ToChar(&statobj.fsize),ancestordir);
                        XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
		}
		fs=XFS_IsDir(statobj.filename,&b_dir);
		if(b_dir==XTRUE && statobj.filename[0]!='.' && sub)
		{
			fs=XTVFS_setCWD(statobj.filename);
			if(fs!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_06_GET_DIR_STRUCT_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, statobj.filename); /* 11402 - Err set CWD */ 
				return fs;
			}
			strcpy(tmpancestordir,ancestordir);
			strcpy(ancestordir,statobj.filename);
			fs=FSTests_GetDirStruct("*.*",withdots,sub);			/*recursion*/
			if(fs!=XTVFS_SUCCEED && fs!=XTVFS_ERROR)
			{
				FSSecErrmsgHandler(INDX_06_GET_DIR_STRUCT_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, "*.*"); /* 11403 - Err Get Dir Struct */ 
				return fs;
			}
			fs=XTVFS_setCWD("..");
			strcpy(ancestordir,tmpancestordir);
			if(fs!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_06_GET_DIR_STRUCT_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, ".."); /* 11402 - Err set CWD */ 
				return fs;
			}
		}
	} while((fs=XTVFS_GNext( &statobj))==XTVFS_SUCCEED);

	fs=XTVFS_GDone( &statobj);
	sprintf(res_str,"\n%d entries in path %s.",ne,path);
        XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);

	return fs;
}

/*============================================================================*\
\Function FSTests_FillDisk_by_percent
\Description: #63 . Rewriting disk by percentage
\Parameters:
_in_    percent_to_fill - The size of the disk that should be filled in GB.
\Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_FillDisk_by_percent(int percent_to_fill)
{
	char res_str[HARM_MSG_DATA_LEN]; 
	XTVFSSTATUS fs;
	long times;
	XTVFSSpaceInfo diskInfo;
	XLONG lhigh;
	XULONG ulow;
	XI64 X_GB1, X_DISK_GB;
	int size_to_file;
XDEBUG_DEFINE_FUNC(FSTests_FillDisk_by_percent)
	// Get the details of the total disk amount.
	fs=XTVFS_DiskFreeSpace("a",&diskInfo);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_07_FILL_DISK_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, "A:"); /* 11503 - Err disk free space */ 
		return (fs);
	}

	XI64GetLong(&diskInfo.disktotalspace,&lhigh,&ulow);
	sprintf((char*)res_str,"Disk total space in **BYTES** (hex)%08lx%08lx (dec)%s\n", lhigh, (long)ulow, XI64ToChar(&diskInfo.disktotalspace));
	XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);

	// Convert the GB1 to XI64 and use it to compute the percentage of Disk amount using Giga-Byte units.
	lhigh = 0;
	ulow = GB1;
	XI64SetLong(&X_GB1, lhigh, ulow);

	// Convert the Disk amount to size in GB.
	XI64Div(&X_DISK_GB, &diskInfo.disktotalspace, &X_GB1);
	XI64GetLong(&X_DISK_GB, &lhigh, &ulow);

	sprintf((char*)res_str,"Disk total space in **GB** = %08lu \n", (long)ulow);
	XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);

	// Now, compute the real size in GB in the Disk that should be filled, regarding the percent
	// we got from the user.
	if (percent_to_fill > 100)
		percent_to_fill = 100;
	else if (percent_to_fill < 0)
		percent_to_fill = 0;

	size_to_file = (int) (ulow * percent_to_fill) / 100;
	times=1;

	FSTests_FillDisk(times, size_to_file);
	return (fs);
}

/*============================================================================*\
  \Function FSTests_FillDisk
  \Description: #15 . Rewriting disk many times
  \Parameters:
	_in_	howmanytimes - How many time to fill the disk.
	_in_    size_to_fill - The size of the disk that should be filled in GBs.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_FillDisk(long howmanytimes, int size_to_fill)
{
	XTVFSSTATUS fs=XTVFS_SUCCEED;
	char filename[30];
	char res_str[HARM_MSG_DATA_LEN]; 
	xtvfsFile handle;
	LBA lba = -1;
	XTVFSSpaceInfo diskInfo;
	long index1, long1, block_num;
	unsigned long ulong1;
	int notfull, print_cntr;
	XI64 alloc_unit_64, x64_GB1;
	XI64 disk_filled_save, disk_filled, disk_filled_in_GB;
	XLONG l_fill_disk;
	XULONG ul_fill_disk;
XDEBUG_DEFINE_FUNC(FSTests_FillDisk)
	sprintf((char*)res_str,"Hard-Disk should be filled %ld times, and the size to fill is %d GBs.\n",howmanytimes, size_to_fill);
	XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);

	XI64SetLong(&alloc_unit_64, 0, PRINTS_JUMP*ALLOCATION_UNIT);
	XI64SetLong(&x64_GB1, 0, GB1);

	for(index1=0;index1<howmanytimes;index1++)
	{
		notfull=1;
		sprintf(filename,"VF%d.STR",(int)index1);
		FSTests_CreateFile(filename,MPEG,&handle);

		FileIsOpen(filename,&handle);

		XI64SetLong(&disk_filled, 0, 0);
		block_num = 0;
		print_cntr = 0;
		while(notfull)
		{
			fs=XTVFS_GetFreeContiguousBlocks (handle, &alloc_unit_64, &lba, NULL);
			if(fs!=XTVFS_SUCCEED)
			{
				if(fs==XTVFS_ERROR)
				{
					fs=XTVFS_GetLastError();
					if(fs==XTVFS_SUCCEED)
						fs=XTVFS_ERROR;
				}
			if(fs==XTVFS_E_NOSPC)
                                {
                 	                sprintf((char*)res_str,"Fill Disk reach EOF after filling %ld GBs \n",  ul_fill_disk);
                                    	XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
				notfull=0;
                                }
				else
			{
					sprintf(res_str,"Returned status is %ud !!!",fs);
					/*SWaksman 12/20/01*/
					FSSecErrmsgHandler(INDX_12_WRITE_MPEG_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, res_str); /* 12901 - Err get free cont block */ 
				FSSecErrmsgHandler(INDX_07_FILL_DISK_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, filename); /* 11501 - Err write file */ 
				return fs;
			}
		}

			// Add the block size to the counter and display it.
			disk_filled_save = disk_filled;
			XI64Add(&disk_filled, &disk_filled_save, &alloc_unit_64);

			// Don't print every Allocation operation as it cause problems of many displays.
			print_cntr++;
			++block_num;

			if ((notfull == 1) && (print_cntr >= 50))
			{
				print_cntr = 0;
				sprintf((char*)res_str,"Fill_Disk: file: %s, %s bytes written, lba: %ld, writes BLOCK number: %ld.\n",filename, XI64ToChar(&disk_filled), lba, block_num);
		        XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
			}

			// Check that the disk filled doesn't exceed the size that we asked for.
			XI64Div(&disk_filled_in_GB, &disk_filled, &x64_GB1);

			// Convert the XI64 of the disk filles in GBs to "ul_fill_disk" var.
			XI64GetLong(&disk_filled_in_GB, &l_fill_disk, &ul_fill_disk); 

			if (ul_fill_disk >= size_to_fill)
				notfull=0;
		}

		sprintf((char*)res_str,"Disk was filled %ld time, and the size filled is %ld GBs.\n",index1+1, ul_fill_disk);
	        XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);

		/*SWaksman 12/23/01*/
		FSTests_CloseFile(filename,&handle);
		if(index1<howmanytimes-1)
		{
			fs=FSTests_DelFile(filename);
			if(fs!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_07_FILL_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, filename); /* 11502 - Err delete file */ 
				return fs;
			}
		}
		else
		{
			fs=XTVFS_DiskFreeSpace("a",&diskInfo);
			if(fs!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_07_FILL_DISK_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, "A:"); /* 11503 - Err disk free space */ 
				return (fs);
			}

			sprintf((char*)res_str,"Disk information for drive %c:\n",drive);
		        XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);

			XI64GetLong(&diskInfo.diskfreespace,&long1,&ulong1);
			sprintf((char*)res_str,"Disk free space (hex)%08lx%08lx (dec)%s\n",long1,(long)ulong1,XI64ToChar(&diskInfo.diskfreespace));
		        XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);

			XI64GetLong(&diskInfo.disktotalspace,&long1,&ulong1);
			sprintf((char*)res_str,"Disk total space (hex)%08lx%08lx (dec)%s\n",long1,(long)ulong1,XI64ToChar(&diskInfo.disktotalspace));
		        XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
		}
	}
	return (XTVFS_SUCCEED);
}

/*============================================================================*\
  \Function FSTests_CreateFiles
  \Description: #18 . Create overloaded amount of files, for error respond checking
  \Parameters:
	_in_	numberoffiles - The number of files to be created.
	_in_	type		  - File type {DATA, MPEG, LOOPING}.
	_in_	close		  - To close them ?
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_CreateFiles(long numberoffiles,file_Type type,int close)
{
	XTVFSSTATUS fs = XTVFS_ERROR;
	xtvfsFile handle;
	char filename[20];
	int i;

	for(i=0;i<numberoffiles;i+=1)
	{
		switch (type)
		{
		case DATA:
			sprintf(filename,"D%d",i);
			break;
		case MPEG:
			sprintf(filename,"V%d.STR",i);
			break;
		case LOOPING:
			break;
		}
		fs=FSTests_CreateFile(filename,type,&handle);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_08_CREATE_FILES_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, filename); /* 11801 - Err create file */ 
			return fs;
		}
		if(close)
		{
			fs=FSTests_CloseFile(filename,&handle);
			if(fs!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_08_CREATE_FILES_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, filename); /* 11802 - Err close file */ 
				return fs;
			}
		}
	}

	return fs;
}

/*============================================================================*\
  \Function FSTests_InvalidHandle
  \Description: #19 . Invalid handle treating
  \Parameters:
	_in_	actiontype		- What action to do (Read, Write ...).
	_in_	invalid_handle	- The invalid handle.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_InvalidHandle(char actiontype,int invalid_handle)
{
	char tempbuf[50];
	XTVFSSTATUS fs;
	XI64 place64,offset;
	LBA lba;

	switch (actiontype)
	{
	case 'W':
		if(0>=(XTVFS_Write(invalid_handle,tempbuf,50,0)))
		{
			FSSecErrmsgHandler(INDX_09_INV_HANDLE_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 11901 - Err write file */ 
			return (XTVFS_GetLastError());
		}
		break;
	case 'R':
		if(0>=(XTVFS_Read(invalid_handle,tempbuf,50)))
		{
			FSSecErrmsgHandler(INDX_09_INV_HANDLE_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, " "); /* 11902 - Err read file */ 
			return (XTVFS_GetLastError());
		}
		break;
	case 'S':
		XI64SetLong(&offset, 0, 0);
		fs=XTVFS_Seek(invalid_handle,&offset,(XFS_SEEK_MODE)0,&place64);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_09_INV_HANDLE_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, " "); /* 11903 - Err seek file */ 
			return (fs);
		}
		break;
	case 'C':
		fs=XTVFS_Close(invalid_handle);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_09_INV_HANDLE_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, " "); /* 11904 - Err close file */ 
			return (fs);
		}
		break;
	case 'F':
		XI64SetLong(&offset, 0, 50);
		fs=XTVFS_GetFreeContiguousBlocks (invalid_handle,&offset,&lba,NULL);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_09_INV_HANDLE_SEC_ERR, OFFSET_04_IN_ERROR_BLOCK, " "); /* 11905 - Err get free cont blocks */ 
			return (fs);
		}
		break;
	default:
		return XTVFS_ERROR;
	}

	return XTVFS_ERROR;
}

/*============================================================================*\
  \Function FSTests_MultipleThreads
  \Description: #23 . Multiple file managing
  \Parameters:
	_in_	step - A number {0..6} that indicates what scenario of multi-tasking  
		       should be implemented. Each step makes several actions on files
			   like : create/open/... files/directories.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_MultipleThreads(int step)
{
	XTVFSSTATUS fs;
	static int is_initialized=0;
	int I;
	int status=0;
	char path[50];
    int delay=X_NDS_OS_Time_Tick_Per_Sec();
XDEBUG_DEFINE_FUNC(FSTests_MultipleThreads)	
	if(!is_initialized)
	{
        if ((X_NDS_OS_CreateSemaphore(&Sem, 0) != X_NDS_OS_STATUS_OK) ||
            (X_NDS_OS_CreateSemaphore(&SemAsCritcal, 0) != X_NDS_OS_STATUS_OK) ||
            (X_NDS_OS_ReleaseSemaphore(SemAsCritcal) != X_NDS_OS_STATUS_OK))
		{
			FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 12301 - Err handle sem */ 
			return(XTVFS_ERROR);
		}
	}
	else
	{
        if(X_NDS_OS_RequestSemaphore(Sem) != X_NDS_OS_STATUS_OK)
		{
			FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 12301 - Err handle sem */ 
			return(XTVFS_ERROR);
		}
	}

	if(!is_initialized)
	{
		setMultiThreadedFlag(0);
        if (X_NDS_OS_CreateProcess("task1",
							 MultiTask1,
							 XTVHARMONIZER_PRIORITY_5,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle1) != X_NDS_OS_STATUS_OK)
		{
			status--;
		}
        if (X_NDS_OS_CreateProcess("task2",
							 MultiTask2,
							 XTVHARMONIZER_PRIORITY_6,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle2) != X_NDS_OS_STATUS_OK)
		{
			status--;
		}
        if (X_NDS_OS_CreateProcess("task3",
							 MultiTask3,
							 XTVHARMONIZER_PRIORITY_7,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle3) != X_NDS_OS_STATUS_OK)
		{
			status--;
		}
		is_initialized=1;
		if(status<0)
		{
			FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, " "); /* 12302 - Err create process */ 
			return(XTVFS_ERROR);
		}

	}
	while((getMultiThreadedFlag() & (TASK1READY+TASK2READY+TASK3READY)) != (TASK1READY+TASK2READY+TASK3READY))
	{
        X_NDS_OS_Time_Delay (3*delay);
		XDEBUG_HIGH_REPORT_0(0u,"Waiting threads to be ready...");
	}

	switch (step)
	{
	case 0:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,0);
        X_NDS_OS_Send_Message (MultiTaskingHandle2,0);
		break;
	case 1:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,1);
        X_NDS_OS_Send_Message (MultiTaskingHandle2,1);
		break;
	case 2:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,2);
        X_NDS_OS_Send_Message (MultiTaskingHandle2,2);
		break;
	case 3:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,3);
        X_NDS_OS_Send_Message (MultiTaskingHandle2,3);
        X_NDS_OS_Send_Message (MultiTaskingHandle3,3);
		break;
	case 4:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,4);
        X_NDS_OS_Send_Message (MultiTaskingHandle2,4);
        X_NDS_OS_Send_Message (MultiTaskingHandle3,4);
		break;
	case 5:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,5);
        X_NDS_OS_Send_Message (MultiTaskingHandle2,5);
		break;
	case 6:
		sprintf(path,"%c:\\",drive);
		fs = FSTests_SetDirectory(path);
		if(fs != XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, path); /* 12303 - Err set dir */ 
			return (fs);
		}

		for(I=1;I<6;I++)
		{
			sprintf(path,"DIR%c",(char)(48+I));
			fs=XTVFS_RmDir(path);
			if(fs!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, path); /* 12304 - Err remove dir */ 
				return (fs);
			}
		}
		for(I=1;I<6;I++)
		{
			sprintf(path,"DIR5%c",(char)(48+I));
			fs=XTVFS_MkDir(path);
			if(fs!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_04_IN_ERROR_BLOCK, path); /* 12305 - Err make dir */ 
				return (fs);
			}
		}
        X_NDS_OS_Send_Message (MultiTaskingHandle1,6);
        X_NDS_OS_Send_Message (MultiTaskingHandle2,6);
		break;

	case 7:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,7);
        X_NDS_OS_Send_Message (MultiTaskingHandle2,7);
		break;

	case 8:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,8);
        X_NDS_OS_Send_Message (MultiTaskingHandle2,8);
		break;

	case 9:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,9);
        X_NDS_OS_Send_Message (MultiTaskingHandle2,9); 
		X_NDS_OS_Send_Message (MultiTaskingHandle3,9);
		break;

	case 10:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,10);
        X_NDS_OS_Send_Message (MultiTaskingHandle2,10);
        X_NDS_OS_Send_Message (MultiTaskingHandle3,10);
		break;
	case 20:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,20);
		X_NDS_OS_Send_Message (MultiTaskingHandle2,20);
		break;
	case 21:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,21);
		X_NDS_OS_Send_Message (MultiTaskingHandle2,21);
		break;
	case 22:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,22);
		X_NDS_OS_Send_Message (MultiTaskingHandle2,22);
		break;
	case 23:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,23);
		X_NDS_OS_Send_Message (MultiTaskingHandle2,23);
		/*X_NDS_OS_Send_Message (MultiTaskingHandle3,23);*/
		break;
	case 24:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,24);
		X_NDS_OS_Send_Message (MultiTaskingHandle2,24);
		/*X_NDS_OS_Send_Message (MultiTaskingHandle3,23);*/
		break;
	case 25:
        X_NDS_OS_Send_Message (MultiTaskingHandle1,25);
		X_NDS_OS_Send_Message (MultiTaskingHandle2,25);
		/*X_NDS_OS_Send_Message (MultiTaskingHandle3,23);*/
		break;
	default:
		break;

	}/*end of swich step*/

    if (X_NDS_OS_ReleaseSemaphore(Sem) != X_NDS_OS_STATUS_OK)
	{
		FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 12301 - Err handle sem */ 
		return(XTVFS_ERROR);
	}
        XDEBUG_HIGH_REPORT_0(0u,"Finished creating tasks.");

	if(step==3 || step==4 || step==9 || step==10 )
	{
		while((getMultiThreadedFlag() & (TASK1FINISHED+TASK2FINISHED+TASK3FINISHED)) != (TASK1FINISHED+TASK2FINISHED+TASK3FINISHED))
		{
            X_NDS_OS_Time_Delay (5*delay);
		}
	    XDEBUG_HIGH_REPORT_0(0u,"Task 1 ,Task 2 & Task 3 finished.");

		if((getMultiThreadedFlag() & (TASK3ERROR)) == (TASK3ERROR))
		{
		    XDEBUG_HIGH_REPORT_0(0u, "Error in Task 3.");
			status--;
		}
	}
	else
	{
		while((getMultiThreadedFlag() & (TASK1FINISHED+TASK2FINISHED)) != (TASK1FINISHED+TASK2FINISHED))
		{
            X_NDS_OS_Time_Delay (5*delay);
		}
		XDEBUG_HIGH_REPORT_0(0u,"Task 1 & Task 2 finished.");
	}

	if((getMultiThreadedFlag() & (TASK1ERROR)) == (TASK1ERROR))
	{
		XDEBUG_HIGH_REPORT_0(0u, "Error in Task 1.");
		status--;
	}
	if((getMultiThreadedFlag() & (TASK2ERROR)) == (TASK2ERROR))
	{
		XDEBUG_HIGH_REPORT_0(0u, "Error in Task 2.");
		status--;
	}

	andMultiThreadedFlag((0xffffff-TASK1FINISHED-TASK2FINISHED-TASK3FINISHED));

	if(status<0)
	{
		FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, " "); /* 12306 - Err run task */ 
		return(XTVFS_ERROR);
	}

	return (XTVFS_SUCCEED);
}

/*============================================================================*\
  \Function FSTests_AllocationTest
  \Description: #28 . Allocate space for mpeg recording and check the allocation
					  by comparing.
  \Parameters:
	_in_	filename			- The file name.
	_in_	numofallocations	- Number of block alocation.
	_in_	sizeofblock			- The size of the block.
	_out_	allocated			- Indicates if allocation passed succesfully.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_AllocationTest(char *filename,int numofallocations,XI64* sizeofblock,long *allocated)
{
	xtvfsFile handle;
	XTVFSSTATUS fs;
	LBA *lbabuffer;
	int nospace=0;
	long l,stam=0;
	LBA lba;
	XI64 numblocks,sum,long_rep,file_original_size,null64;
	XULONG result_str[HARM_MSG_DATA_LEN];
	char *res_str=(char*)result_str;
	xtvfsStatusObject statobj;
XDEBUG_DEFINE_FUNC(FSTests_AllocationTest)
	XI64SetLong(&null64,0,0);
	fs=XTVFS_GFirst(&statobj,filename);
	if(fs==XTVFS_SUCCEED)
	{
		XI64Set(&file_original_size,&statobj.fsize);
		if(FileIsOpen(filename,&handle))
			FSTests_CloseFile(filename,&handle);
		fs=XFS_Open(filename,XFS_MODE_RDWR+XFS_MODE_WRITE + XFS_MODE_TRUNCATE + XFS_MODE_VFS,&null64,&handle);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_11_ALOC_SPACE_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, filename); /* 12801 - Err open file */ 
			return (Check_Ret_Code(fs));
		}
	}
	else
	{
		XI64Set(&file_original_size,&null64);
		fs=XFS_Open(filename,XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE + XFS_MODE_TRUNCATE + XFS_MODE_VFS,&null64,&handle);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_11_ALOC_SPACE_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, filename); /* 12801 - Err open file */ 
			return (Check_Ret_Code(fs));
		}
	}
	lbabuffer=(LBA*)malloc(numofallocations);
	if(lbabuffer==NULL)
	{
		FSSecErrmsgHandler(INDX_11_ALOC_SPACE_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, filename); /* 12802 - Err malloc */ 
		return XTVFS_ERROR;
	}
	for(l=0;l<numofallocations || nospace;l+=1)
	{
		fs=XTVFS_GetFreeContiguousBlocks (handle,sizeofblock,&lba,NULL);
		if (fs==XTVFS_E_NOSPC)
			nospace=1;
		else if (fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_11_ALOC_SPACE_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, " "); /* 12803 - Err get-free-cont */ 
			return fs;
		}
		else
			lbabuffer[l]=lba;
	}
	fs=XTVFS_Close(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_11_ALOC_SPACE_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, filename); /* 12804 - Err close file */ 
		return (fs);
	}

	*allocated=l;

	fs=XFS_Open(filename,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY,&null64,&handle);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_11_ALOC_SPACE_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, filename); /* 12801 - Err open file */ 
		return (Check_Ret_Code(fs));
	}

	for(l=0;l<*allocated;l+=1)
	{
		XI64Set(&numblocks,sizeofblock);/*        \      */
		XI64SetLong(&long_rep, stam, l);/*          \    */
		XI64Mul(&sum, &long_rep, sizeofblock);/*      Calculating the offset from the start of the file. */
		XI64Add(&sum, &sum,&file_original_size);/*      /    */
		fs=XTVFS_GetContiguousAllocatedBlocks (handle,&sum,&numblocks,&lba,NULL);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_11_ALOC_SPACE_SEC_ERR, OFFSET_04_IN_ERROR_BLOCK, " "); /* 12805 - get cont block */ 
			return fs;
		}
		if(XI64Equal(&numblocks, sizeofblock)==XFALSE)
		{
			sprintf(res_str,"Numblocks at allocation :%ld is just %s.\n",l,XI64ToChar(&numblocks));
                        XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
		}
		else
		{
			sprintf(res_str,"LBA at allocation :%ld is %ld.\n",l,lba);
                        XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
		}
		if(lba!=lbabuffer[l])
		{
			sprintf(res_str,"LBA at allocation :%ld is %ld instead of %ld.",l,lba,lbabuffer[l]);
			FSSecErrmsgHandler(INDX_11_ALOC_SPACE_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, res_str); /* 12802 - Err open file */ 
			return(XTVFS_ERROR);
		}
	} /* for */

	free(lbabuffer);
	fs=XTVFS_Close(handle);

	return (fs);
}

/*============================================================================*\
  \Function FSTests_MPEGStreamWrite
  \Description: #29 . Simulate MPEG stream writing.
  \Parameters:
	_in_	filename		- The file name
	_in_	usr_blocksize	- The user block size
	_in_	sleeptime		- The sleep time between block writting.
	_in_	numofwritings	- The number of times to write.
	_in_	whichBuffer		- Currently is NULL.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_MPEGStreamWrite(char *filename,unsigned long usr_blocksize,int sleeptime,int numofwritings,char *whichBuffer)
{
	xtvfsFile handle;
	int i;
	char *block;
	XTVFSSTATUS fs;
	unsigned long blocksize,numofpackets,l,b;
	LBA lba = -1;
	long hfilesize,long1;
	unsigned long lfilesize;
	char res_str[HARM_MSG_DATA_LEN];
	XI64 alloc_unit_64,file_original_size64,null64,sum_file_size64,blocksize_module64,numofpackets64,buffermaxsize64;
	XTVFSFileStatus info;

XDEBUG_DEFINE_FUNC(FSTests_MPEGStreamWrite)
    int delay=X_NDS_OS_Time_Tick_Per_Sec();

	blocksize=(usr_blocksize/LBA_SIZE)*LBA_SIZE; /*set blocksize to 512 multiple.*/

	block=whichBuffer;
	if(block==NULL)block=statBuff0;
	block=(char*)((((unsigned long)block+0x10)/0x10)*0x10);

	memset(block,'*',BUFFERMAXSIZE);
	for(l=0;l<BUFFERMAXSIZE;l+=PACKET)
		block[l]=0x47;
	memcpy(block,"xharm",5);
	XI64SetLong(&null64,0,0);

	FileIsOpen(filename,&handle);

	fs=XTVFS_stat(filename,&info);   
	if(fs==XTVFS_SUCCEED)
		XI64Set(&file_original_size64,&info.st_size);
	else
		XI64Set(&file_original_size64,&null64);
	/*SWaksman 12/23/01*/
	XI64SetLong(&buffermaxsize64,0,BUFFERMAXSIZE);
	XI64Div(&numofpackets64,&file_original_size64,&buffermaxsize64);
	XI64GetLong(&file_original_size64, (XLONG*)&hfilesize,(XULONG*) &lfilesize);
	XI64GetLong(&numofpackets64, (XLONG*)&long1,(XULONG*) &numofpackets);

	sprintf((char*)res_str,"hfilesize=%ld, lfilesize=%lu, numofpackets=%ld\n",hfilesize,lfilesize,numofpackets);
    XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);

	XI64SetLong(&alloc_unit_64, 0,ALLOCATION_UNIT);

	for (i=0;i<numofwritings;i++)
	{
		for(b=0,l=0;l<=(blocksize-1);)
		{
			if(!((unsigned long)((unsigned long)l%(unsigned long)ALLOCATION_UNIT)) && l<=(blocksize-1))
			{
				fs=XTVFS_GetFreeContiguousBlocks (handle,&alloc_unit_64,&lba,NULL);
				if(fs!=XTVFS_SUCCEED)
				{
					if(fs==XTVFS_ERROR)
					{
						fs=XTVFS_GetLastError();
						if(fs==XTVFS_SUCCEED)
							fs=XTVFS_ERROR;
					}
					sprintf(res_str,"Returned status is %ud !!!",fs);
					/*SWaksman 12/20/01*/
					FSSecErrmsgHandler(INDX_12_WRITE_MPEG_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, res_str); /* 12901 - Err get free cont block */ 
					return fs;
				}
#ifdef FULL_RDWR_PRINTS
				sprintf((char*)res_str,"WRITE:file: %s, index: %lu, %lu bytes written, lba: %ld,writes number: %ld.\n",filename,b++,l,lba,i);
			    XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, res_str);
#else
				if(!(l%(PRINTS_JUMP*ALLOCATION_UNIT)))
				{
					sprintf((char*)res_str,"WRITE:file: %s, index: %lu, %lu bytes written, lba: %ld,writes number: %d.\n",filename,b++,l,lba,i);
			        XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
				}
#endif
			}
			block[8]=(char)((numofpackets&0xff000000)>>24);
			block[9]=(char)((numofpackets&0x00ff0000)>>16);
			block[10]=(char)((numofpackets&0x0000ff00)>>8);
			block[11]=(char)(numofpackets&0x000000ff);
			l+=BUFFERMAXSIZE;/*CHUNK;*/ /*PACKET;*/
			numofpackets++;
			if(l<=blocksize)/*full chunk*/
			{
				StreamWriting(block,lba,BUFFERMAXSIZE);
				lba+=LBA_INC;
			}

			/* When running this func from the Automation, it can be canceled */
			/* by the user.                                                  */
			if (get_FS_Auto_STOP_flag() == XTRUE) 
			{
                                XDEBUG_HIGH_REPORT_0(0u, "*** Stopped via CANCEL from the user !!! ***");
				return fs;
			}

		}/*end of one blocksize*/
		if((unsigned long)((unsigned long)blocksize%(unsigned long)BUFFERMAXSIZE)/*CHUNK*/ )/*partly full chunk*/
		{
			fs=(XTVFSSTATUS)StreamWriting(&block[0],lba,blocksize%BUFFERMAXSIZE);
			if(fs!=XTVFS_SUCCEED)
			{
				FSSecErrmsgHandler(INDX_12_WRITE_MPEG_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, " "); /* 12902 - Err write stream */ 
				return fs;
			}
		}/*end of one blocksize*/
		if (sleeptime>0)
            X_NDS_OS_Time_Delay (sleeptime*delay);
		if(i==0)
		{
			fs=NameToHandle(filename,&handle,XFS_MODE_RDWR+XFS_MODE_WRITE + XFS_MODE_APPEND + XFS_MODE_VFS);
			if (fs!=XTVFS_SUCCEED)
			{
				sprintf(res_str,"Filename is %s",filename);
				FSSecErrmsgHandler(INDX_12_WRITE_MPEG_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, res_str); /* 12903 - Err convert to handle */ 
				return fs;
			}
		}
		fs=XTVFS_Flush(handle);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_12_WRITE_MPEG_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, " "); /* 12904 - Err flush */ 
			return (fs);
		}
		fs=XTVFS_stat(filename,&info);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_12_WRITE_MPEG_SEC_ERR, OFFSET_04_IN_ERROR_BLOCK, " "); /* 12905 - Err get stat */ 
			return (Check_Ret_Code(fs));
		}
		if(blocksize%ALLOCATION_UNIT)
			XI64SetLong(&blocksize_module64,0,(ALLOCATION_UNIT-(blocksize%ALLOCATION_UNIT)));
		else
			XI64SetLong(&blocksize_module64,0,0);
		XI64Sub(&sum_file_size64,&info.st_size,&blocksize_module64);
		fs=XTVFS_SetSize(handle,&sum_file_size64);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_12_WRITE_MPEG_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, " "); /* 12906 - Err set size */ 
			return (fs);
		}
	}/* end of num of writings*/

	return fs;
}

/*============================================================================*\
  \Function FSTests_MPEGStreamRead
  \Description: #30 . Check the simulating of the MPEG stream recording by 
					 simulating of playing it.
  \Parameters:
	_in_	filename		- The file name
	_in_	offset			- The offset 
	_in_	usr_blocksize	- The user block size.
	_in_	whichBuffer		- Currently is NULL.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_MPEGStreamRead(char *filename,XI64* offset,unsigned long usr_blocksize,char *whichBuffer)
{
	xtvfsFile handle;
	char *block,tmpstr[10];
	XTVFSSTATUS fs;
	unsigned long blocksize,numblocks;
	unsigned long numofpackets,l,b;
	unsigned long loffset,ulong1;
	long dummy,hoffset;
	char res_str[HARM_MSG_DATA_LEN];
	XI64 alloc_unit_64,offset64,sum64,file_original_size64,null64;
	LBA lba = -1;
	XTVFSFileStatus info;
XDEBUG_DEFINE_FUNC(FSTests_MPEGStreamRead)
	blocksize=(usr_blocksize/LBA_SIZE)*LBA_SIZE; /*set blocksize to 512 multiple.*/

	XI64SetLong(&null64,0,0);

	block=whichBuffer;
	if(block==NULL)block=statBuff0;

	XI64GetLong(offset, (XLONG*)&hoffset,(XULONG*) &loffset);
	numofpackets=loffset/BUFFERMAXSIZE;	/*PACKET;*/

	FileIsOpen(filename,&handle);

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
	XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
	sprintf((char*)res_str,"Offset hi=%ld lo=%lu  blocksize=%lu  handle=%d\n",hoffset,loffset,blocksize,handle);
	XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);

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
					        XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
						return (XTVFSSTATUS)(FSTESTSFULL);
					}
				}
				else
				{
					sprintf(res_str,"Returned status is: %ud lba=%ld.",fs,lba);
					FSSecErrmsgHandler(INDX_13_READ_MPEG_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, res_str); /* 13001 - Err get cont alloc blocks */ 
					return fs;
				}
			}
			XI64GetLong(&alloc_unit_64,(XLONG*)&dummy,(XULONG*) &numblocks);
			if((blocksize-l)>=ALLOCATION_UNIT && numblocks<ALLOCATION_UNIT)  /*The file has finished before we got to blocksize.*/
			{
				sprintf((char*)res_str,"Allocated only %lu bytes (instead of %d)\n",numblocks,ALLOCATION_UNIT);
	                        XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
			}
			else if((blocksize-l)<ALLOCATION_UNIT && numblocks<(blocksize-l))
			{
				sprintf((char*)res_str,"Allocated only %lu bytes (instead of %lu\n",numblocks,(blocksize-l));
		                XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
				blocksize-=(ALLOCATION_UNIT-numblocks);
			}
			else /* everything is ok*/
			{
#ifdef FULL_RDWR_PRINTS
				XI64GetLong(&sum64,(XLONG*)&dummy,(XULONG*) &ulong1);
				sprintf((char*)res_str,"READ:file: %s, index: %lu, %lu bytes allocated, lba: %l,offset:hi: %ld lo: %lu.\n",filename,b++,numblocks,lba,dummy,ulong1);
		                XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
#else
				if(!(l%(PRINTS_JUMP*ALLOCATION_UNIT)))
				{
					XI64GetLong(&sum64,(XLONG*)&dummy,(XULONG*) &ulong1);
					sprintf((char*)res_str,"READ:file: %s, index: %lu, lba: %ld,offset:hi: %ld lo: %lu.\n",filename,b++,lba,dummy,ulong1);
			                XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);
				}
#endif
			}
		} /* if ... */
		if(blocksize-l<BUFFERMAXSIZE)
			fs=(XTVFSSTATUS)StreamReading(block,lba,blocksize-l /*CHUNK*/);
		else
			fs=(XTVFSSTATUS)StreamReading(block,lba,BUFFERMAXSIZE /*CHUNK*/);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_13_READ_MPEG_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, " "); /* 13002 - Err read */ 
			return fs;
		}
		lba+=LBA_INC;	/*CHUNK/LBA_SIZE;*/
		if(memcmp(block,"xharm",5))
		{
			sprintf(res_str,"Header is %s instead of %s.",strncpy(tmpstr,block,4),"xharm");
			FSSecErrmsgHandler(INDX_13_READ_MPEG_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, res_str); /* 13003 - Err inv header */ 
			return (XTVFS_ERROR);
		}
		if(block[8]!=(char)((numofpackets&0xff000000)>>24))
		{
			sprintf(res_str,"First block character is : %d instead of %d after %lu bytes.",(int)block[8],(int)((numofpackets&0xff000000)>>24),l);
			FSSecErrmsgHandler(INDX_13_READ_MPEG_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, res_str); /* 13004 - Err inv first char */ 
			return (XTVFS_ERROR);
		}
		if(block[9]!=(char)((numofpackets&0x00ff0000)>>16))
		{
			sprintf(res_str,"Second packet char is : %d instead of %d after %lu bytes.\n",(int)block[9],(int)((numofpackets&0x00ff0000)>>16),l);
			FSSecErrmsgHandler(INDX_13_READ_MPEG_SEC_ERR, OFFSET_04_IN_ERROR_BLOCK, res_str); /* 13005 - Err inv second char */ 
			return (XTVFS_ERROR);
		}
		if(block[10]!=(char)((numofpackets&0x0000ff00)>>8))
		{
			sprintf(res_str,"Third packet char is : %d instead of %d after %lu bytes.\n",(int)block[10],(int)((numofpackets&0x0000ff00)>>8),l);
			FSSecErrmsgHandler(INDX_13_READ_MPEG_SEC_ERR, OFFSET_05_IN_ERROR_BLOCK, res_str); /* 13006 - Err inv third char */ 
			return (XTVFS_ERROR);
		}
		if(block[11]!=(char)(numofpackets&0x000000ff))
		{
			sprintf(res_str,"Fourth packet char is : %d instead of %d after %lu bytes.\n",(int)block[11],(int)(numofpackets&0x000000ff)/*(numofpackets>>12)&0x000000ff*/,l);
			FSSecErrmsgHandler(INDX_13_READ_MPEG_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, res_str); /* 13007 - Err inv fourth char */ 
			return (XTVFS_ERROR);
		}
		numofpackets++;

		/* When running this function from the Automation, it can be canceled */
		/* by the user.                                                  */
		if (get_FS_Auto_STOP_flag() == XTRUE) 
		{
		    XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
			return fs;
		}
	} /* for ... */

	return fs;
}

/******************************************************************************/
/*							power state functions							  */
/******************************************************************************/

#ifdef HARM_POWER_STATE_SUPPORT

/*============================================================================*\
  \Function FSTests_PowerStateScriptParser
  \Description: #205 . Runs a user script of set & get power states.
  \Parameters:
	_in_	script				- The script to be run on the power stae operations.
	_in_	driveName			- The drive name
	_in_	delayed_millisecs	- The time (ms) between each operation.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_PowerStateScriptParser(char	*script,char *driveName,long delayed_millisecs)
{
	int index1=0;
	long lstate;
	char curr_position_word[3],res_str[100];
	XTVFSSTATUS fs;
    int delay=X_NDS_OS_Time_Tick_Per_Sec();
XDEBUG_DEFINE_FUNC(FSTests_PowerStateScriptParser)
	curr_position_word[2]='\0';
        XDEBUG_HIGH_REPORT_3(0u, "FSTests_PowerStateScriptParser: Start script %s, driveName=%s, delayed_millisecs=%d\n",script,driveName,delayed_millisecs);

	while(script[index1]!='z' || index1>200)
	{
		memcpy(curr_position_word,&script[index1],2);
		sscanf(curr_position_word,"%lx",&lstate);
		if(lstate == 0xff)/*getstate*/
		{
			fs=FSTests_GetPowerState(driveName,(XTV_POWER_STATE*)&lstate);
			if(fs!=XTVFS_SUCCEED)
			{
				sprintf(res_str,"Failed in word %s, pos %d to get state 0x%08lx",curr_position_word,index1,lstate);
				FSSecErrmsgHandler(INDX_16_SCRIPT_PWR_STAT_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, res_str); /* 17501 - Err get pwr-state */ 
			}
			else
                XDEBUG_HIGH_REPORT_2(0u, "FSTests_PowerStateScriptParser: Power state script get state got 0x%08lx state in position %d\n",lstate,index1);
		}
		else
		{
			fs=FSTests_SetPowerState(driveName,(XTV_POWER_STATE)lstate);
			if(fs!=XTVFS_SUCCEED)
			{
				sprintf(res_str,"Failed in word %s, pos %d to state 0x%08lx",curr_position_word,index1,lstate);
				FSSecErrmsgHandler(INDX_16_SCRIPT_PWR_STAT_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, res_str); /* 17502 - Err set pwr-state */ 
			}
			else
                XDEBUG_HIGH_REPORT_2(0u, "FSTests_PowerStateScriptParser: Power state script set state set 0x%08lx state in position %d\n",lstate,index1);
		}

		if (delayed_millisecs>0)
            X_NDS_OS_Time_Delay (((delayed_millisecs*delay)/1000));
		index1+=2;
	}
                XDEBUG_HIGH_REPORT_3(0u, "FSTests_PowerStateScriptParser: Finished script %s, driveName=%s, delayed_millisecs=%d\n",script,driveName,delayed_millisecs);

	return XTVFS_SUCCEED;
}

#endif /* HARM_POWER_STATE_SUPPORT */

/*-------------------------------------------------------------------------------------
 **************************************************************************************
 **************************  Multi Tasking Procedures  ********************************
 **************************************************************************************
 -------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
  \Function MultiTask1
  \Description: One of the multi-tasks that are running simultunuosly and 
				are making several File-System operations (mkdir, createfile ...)
  \Parameters:
	_in_	dummy	- Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void MultiTask1(void				   *dummy)
{
	unsigned long message;
	XBOOL  xTrue = XTRUE;

	while(xTrue)
	{
		orMultiThreadedFlag(TASK1READY);
        if(!(X_NDS_OS_Get_Message  (MultiTaskingHandle1,&message)==X_NDS_OS_STATUS_OK))
			orMultiThreadedFlag(TASK1ERROR);
		andMultiThreadedFlag((0xffffff-TASK1READY-TASK1FINISHED-TASK1ERROR));
		switch(message)
		{
		case 0:
			Step0Task1(dummy);
			break;
		case 1:
			Step1Task1(dummy);
			break;
		case 2:
			Step2Task1(dummy);
			break;
		case 3:
			Step3Task1(dummy);
			break;
		case 4:
			Step4Task1(dummy);
			break;
		case 5:
			Step5Task1(dummy);
			break;
		case 6:
			Step6Task1(dummy);
			break;
		case 7:
			Step7Task1(dummy);
			break;
		case 8:
			Step8Task1(dummy);
			break;
		case 9:
			Step9Task1(dummy);
			break;
		case 10:
			Step10Task1(dummy);
			break;
		case 20:
			Step20Task1(dummy);
			break;
		case 21:
			Step21Task1(dummy);
			break;	
		case 22:
			Step22Task1(dummy);
			break;	
		case 23:
			Step23Task1(dummy);
			break;	
		case 24:
			Step24Task1(dummy);
			break;	
		case 25:
			Step25Task1(dummy);
			break;	

		default:
			orMultiThreadedFlag(TASK1ERROR);
			break;
		}
	}
}

/*----------------------------------------------------------------------------*\
  \Function MultiTask2
  \Description: One of the multi-tasks that are running simultunuosly that 
				make several File-System operations (mkdir, createfile ...)
  \Parameters:
	_in_	dummy	- Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void MultiTask2(void				   *dummy)
{
	unsigned long message;
	XBOOL  xTrue = XTRUE;

	while(xTrue)
	{

		orMultiThreadedFlag(TASK2READY);
        if(!(X_NDS_OS_Get_Message  (MultiTaskingHandle2,&message)==X_NDS_OS_STATUS_OK))
			orMultiThreadedFlag(TASK2ERROR);
		andMultiThreadedFlag((0xffffff-TASK2READY-TASK2FINISHED-TASK2ERROR));
		switch(message)
		{
		case 0:
			Step0Task2(dummy);
			break;
		case 1:
			Step1Task2(dummy);
			break;
		case 2:
			Step2Task2(dummy);
			break;
		case 3:
			Step3Task2(dummy);
			break;
		case 4:
			Step4Task2(dummy);
			break;
		case 5:
			Step5Task2(dummy);
			break;
		case 6:
			Step6Task2(dummy);
			break;
		case 7:
			Step7Task2(dummy);
			break;
		case 8:
			Step8Task2(dummy);
			break;
		case 9:
			Step9Task2(dummy);
			break;
		case 10:
			Step10Task2(dummy);
			break;
		case 20:
			Step20Task2(dummy);
			break;
		case 21:
			Step21Task2(dummy);
			break;
		case 22:
			Step22Task2(dummy);
			break;	
		case 23:
			Step23Task2(dummy);
			break;	
		case 24:
			Step24Task2(dummy);
			break;	
		case 25:
			Step25Task2(dummy);
			break;	

		default:
			orMultiThreadedFlag(TASK2ERROR);
			break;
		}
	}
}

/*----------------------------------------------------------------------------*\
  \Function MultiTask3
  \Description: One of the multi-tasks that are running simultunuosly that 
				make several File-System operations (mkdir, createfile ...)
  \Parameters:
	_in_	dummy	- Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void MultiTask3(void				   *dummy)
{
	unsigned long message;
	XBOOL  xTrue = XTRUE;

	while(xTrue)
	{
		orMultiThreadedFlag(TASK3READY);
        if(!(X_NDS_OS_Get_Message  (MultiTaskingHandle3,&message)==X_NDS_OS_STATUS_OK))
			orMultiThreadedFlag(TASK3ERROR);
		andMultiThreadedFlag((0xffffff-TASK3READY-TASK3FINISHED-TASK3ERROR));
		switch(message)
		{
		case 3:
			Step3Task3(dummy);
			break	;
		case 4:
			Step4Task3(dummy);
			break;
		case 9:
			Step9Task3(dummy);
			break;
		case 10:
			Step10Task3(dummy);
			break;
		case 23:
			Step23Task3(dummy);
			break;
		default:
			orMultiThreadedFlag(TASK3ERROR);
			break;
		}
	}
}

/*----------------------------------------------------------------------------*\
  \Function Step0Task1
  \Description: The first step of task #1, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step0Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
        char fileName[ ] = "VF1.STR";

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

	if(FSTests_SetDirectory("A:\\DIR1")!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CreateFile(fileName,MPEG,&handle)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_MPEGStreamWrite(fileName,GB1,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK1FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #0"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step0Task2
  \Description: The first step of task #2, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step0Task2(void				   *dummy)
{
	char res_str[100];
	int creationComplete;
	xtvfsFile handle;
	int i;
    char fileName[ ] = "DF1";
    int delay=X_NDS_OS_Time_Tick_Per_Sec();

	XDEBUG_DEFINE_FUNC(Step0Task2)
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
    X_NDS_OS_Time_Delay (10*delay);
	if(FSTests_SetDirectory("A:\\DIR2")!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CreateFile(fileName,DATA,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<100;i++)
	{
        X_NDS_OS_Time_Delay (2*delay);
        if(FSTests_OpenAndWrite(fileName,ADATASIZE,1,statBuff1)<0)
			goto returnError;
		sprintf(res_str,"%d bytes were written into file a:\\dir2\\df1 index=%d.\n",ADATASIZE,i);
         XDEBUG_HIGH_REPORT_1(0u,"%s",res_str);

		/* Check the FS Auto STOP flag. Return back if canceled by the user. */
		if (get_FS_Auto_STOP_flag() == XTRUE) 
		{
		    XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
			break;
		}

	}
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK2FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #0"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step1Task1
  \Description: The second step of task #1, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
 \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step1Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
         char fileName[ ] = "VF2.STR";

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("A:\\DIR1")!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CreateFile(fileName,MPEG,&handle)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_MPEGStreamWrite(fileName,GB1,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK1FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #1"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step1Task2
  \Description: The second step of task #2, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step1Task2(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
    char fileName[ ] = "VF3.STR";
    int delay=X_NDS_OS_Time_Tick_Per_Sec();
 
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
    X_NDS_OS_Time_Delay (10*delay);
	if(FSTests_SetDirectory("A:\\DIR1")!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CreateFile(fileName,MPEG,&handle)!=XTVFS_SUCCEED)
		goto returnError;
    X_NDS_OS_Time_Delay (5*delay);
    if(FSTests_MPEGStreamWrite(fileName,GB1,0,1,statBuff1)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK2FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #1"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step2Task1
  \Description: The third step of task #1, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
 \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step2Task1(void				   *dummy)
{
	int i;
	xtvfsFile handle;
	int creationComplete;
        char fileName[ ] = "DF2";
	int i_rec = 0;
XDEBUG_DEFINE_FUNC(Step2Task1)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("A:\\DIR2")!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CreateFile(fileName,DATA,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<10000;i++)
	{
        if(FSTests_OpenAndWrite(fileName,ADATASIZE,1,statBuff0)<0)
			goto returnError;
		if (++i_rec >= 500)
		{
			XDEBUG_HIGH_REPORT_0(0u,"*** Writing to DATA file DF2 ***");
			i_rec = 0;

		}
		/* Check the FS Auto STOP flag. Return back if canceled by the user. */
		if (get_FS_Auto_STOP_flag() == XTRUE) 
		{
		        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
			break;
		}
	}
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK1FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #2"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step2Task2
  \Description: The third step of task #2, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step2Task2(void				   *dummy)
{
	int i;
	int creationComplete;
	xtvfsFile handle;
    char fileName[ ] = "DF3";
    int delay=X_NDS_OS_Time_Tick_Per_Sec();
	int i_rec = 0;
XDEBUG_DEFINE_FUNC(Step2Task2)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
    X_NDS_OS_Time_Delay (5*delay);
	if(FSTests_SetDirectory("A:\\DIR2")!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CreateFile(fileName,DATA,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<10000;i++)
	{
        if(FSTests_OpenAndWrite(fileName,ADATASIZE,1,statBuff1)<0)
			goto returnError;
		if (++i_rec >= 500)
		{
			XDEBUG_HIGH_REPORT_0(0u,"*** Writing to DATA file DF3 ***");
			i_rec = 0;

		}

		/* Check the FS Auto STOP flag. Return back if canceled by the user. */
		if (get_FS_Auto_STOP_flag() == XTRUE) 
		{
		        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
			break;
		}
	}
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK2FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #2"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step3Task1
  \Description: The fourth step of task #1, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step3Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
    char fileName[ ] = "VF4.STR";

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CreateFile(fileName,MPEG,&handle)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_MPEGStreamWrite(fileName,GB1,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK1FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #3"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step3Task2
  \Description: The fourth step of task #2, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step3Task2(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
    char fileName[ ] = "VF5.STR";
    int delay=X_NDS_OS_Time_Tick_Per_Sec();

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
    X_NDS_OS_Time_Delay (5*delay);
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CreateFile(fileName,MPEG,&handle)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_MPEGStreamWrite(fileName,GB1,0,1,statBuff1)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK2FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #3"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step3Task3
  \Description: The fourth step of task #3, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step3Task3(void				   *dummy)
{
	int i;
	int creationComplete;
	xtvfsFile handle;
    char fileName[ ] = "DF2";
    char fileName2[ ] = "DF3";
	XI64 offset,place64;
    int delay=X_NDS_OS_Time_Tick_Per_Sec();
	int i_rec = 0;
XDEBUG_DEFINE_FUNC(Step3Task3)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
    X_NDS_OS_Time_Delay (10*delay);
	if(FSTests_SetDirectory("A:\\DIR2")!=XTVFS_SUCCEED)
		goto returnError;
    FSTests_OpenFile(fileName,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
	XI64SetLong(&offset, 0, 0);
    if(FSTests_OpenAndSeek(fileName,&offset,0,&place64)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<100;i++)
	{
        if((long)FSTests_OpenAndRead(fileName,ADATASIZE,1,0,statBuff2)<0)
			goto returnError;
		if (++i_rec >= 20)
		{
			XDEBUG_HIGH_REPORT_0(0u,"*** Reading the DATA file DF2 ***");
			i_rec = 0;
		}

		/* Check the FS Auto STOP flag. Return back if canceled by the user. */
		if (get_FS_Auto_STOP_flag() == XTRUE) 
		{
		        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
			break;
		}
	}

    X_NDS_OS_Time_Delay (delay);
	XI64SetLong(&offset, 0, 0);
    FSTests_OpenFile(fileName2,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
    if(FSTests_OpenAndSeek(fileName2,&offset,0,&place64)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<10000;i++)
	{
        if((long)FSTests_OpenAndRead(fileName2,ADATASIZE,1,0,statBuff2)<0)
			goto returnError;
		if (++i_rec >= 200)
		{
			XDEBUG_HIGH_REPORT_0(0u,"*** Reading the DATA file DF3 ***");
			i_rec = 0;
		}
		/* Check the FS Auto STOP flag. Return back if canceled by the user. */
		if (get_FS_Auto_STOP_flag() == XTRUE) 
		{
		        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
			break;
		}
	}
    X_NDS_OS_Time_Delay (delay);
	XI64SetLong(&offset, 0, 0);
    if(FSTests_OpenAndSeek(fileName,&offset,0,&place64)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<100;i++)
	{
        if((long)FSTests_OpenAndRead(fileName,ADATASIZE,1,0,statBuff2)<0)
			goto returnError;
		if (++i_rec >= 20)
		{
			XDEBUG_HIGH_REPORT_0(0u,"*** Reading the DATA file DF2 ***");
			i_rec = 0;
		}

		/* Check the FS Auto STOP flag. Return back if canceled by the user. */
		if (get_FS_Auto_STOP_flag() == XTRUE) 
		{
		        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
			break;
		}
	}
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CloseFile(fileName2,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK3FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #3 step #3"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK3ERROR + TASK3FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step4Task1
  \Description: The fifth step of task #1, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step4Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
    char fileName[ ] = "VF6.STR";

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CreateFile(fileName,MPEG,&handle)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_MPEGStreamWrite(fileName,GB1,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK1FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #4"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step4Task2
  \Description: The fifth step of task #2, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
 \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step4Task2(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
    char fileName[ ] = "VF7.STR";

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CreateFile(fileName,MPEG,&handle)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_MPEGStreamWrite(fileName,GB1 /*1073741824*/,0,1,statBuff1)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK2FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #4"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step4Task3
  \Description: The fifth step of task #3, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step4Task3(void				   *dummy)
{
	XI64 offset;
	int creationComplete;
	xtvfsFile handle;
    char fileName[ ] = "VF4.STR";

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_OpenFile(fileName,&handle,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY))
		goto returnError;
	XI64SetLong(&offset, 0, 0);
    if(FSTests_MPEGStreamRead(fileName,&offset,GB1,statBuff2)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK3FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #3 step #4"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK3ERROR + TASK3FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step5Task1
  \Description: The sixth step of task #1, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step5Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
    char fileName[ ] = "VF2K.STR";
 
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_Mkdir("A:\\DIR2000")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_SetDirectory("A:\\DIR2000")!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CreateFile(fileName,MPEG,&handle)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_MPEGStreamWrite(fileName,GB2,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK1FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #5"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step5Task2
  \Description: The sixth step of task #2, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step5Task2(void				   *dummy)
{
	int i;
	xtvfsFile handle;
	int creationComplete;
	XI64 offset,place64;
	int j,save_idx = 0;
    char fileName[ ] = "VF11.STR";
	char path[50],newpath[50];
	char res_str[80],save_operation[8];
    int delay=X_NDS_OS_Time_Tick_Per_Sec();
XDEBUG_DEFINE_FUNC(Step5Task2)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	/*create*/
	for (j=1;j<6;j=j+1)
	{
		/* Save data for error-handling */ 
		save_idx = j;
		strcpy(save_operation, "create");

		sprintf(path,"%c:\\DIR%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"VF%c.STR",(char)(48+j));
		if(FSTests_CreateFile(path,MPEG,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"DF%c",(char)(48+j));
		if(FSTests_CreateFile(path,DATA,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}

	/* Check the FS Auto STOP flag. Return back if canceled by the user. */
	if (get_FS_Auto_STOP_flag() == XTRUE) 
	{
	        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
		orMultiThreadedFlag(TASK2FINISHED);
		return;
	}

	/*write*/
    X_NDS_OS_Time_Delay (delay);
	for (j=1;j<6;j=j+1)
	{
		/* Save data for error-handling */ 
		save_idx = j;
		strcpy(save_operation, "write");

		sprintf(path,"%c:\\DIR%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"VF%c.STR",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE + XFS_MODE_TRUNCATE + XFS_MODE_VFS);
		if(FSTests_MPEGStreamWrite(path,ALLOCATION_UNIT /*MB1*/,0,1,statBuff1)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"DF%c",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
		for(i=0;i<100;i++)
		{
			if(FSTests_OpenAndWrite(path,ADATASIZE,1,statBuff1)<0)
				goto returnError;
			/* Check the FS Auto STOP flag. Return back if canceled by the user. */
			if (get_FS_Auto_STOP_flag() == XTRUE) 
			{
				break;
			}

		}
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}

	/* Check the FS Auto STOP flag. Return back if canceled by the user. */
	if (get_FS_Auto_STOP_flag() == XTRUE) 
	{
	        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
		orMultiThreadedFlag(TASK2FINISHED);
		return;
	}

	/*read*/
    X_NDS_OS_Time_Delay (delay);
	for (j=1;j<6;j=j+1)
	{
		/* Save data for error-handling */ 
		save_idx = j;
		strcpy(save_operation, "read");

		sprintf(path,"%c:\\DIR%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"VF%c.STR",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY);
		XI64SetLong(&offset, 0, 0);
		if(FSTests_MPEGStreamRead(path,&offset,ALLOCATION_UNIT /*MB1*/,statBuff1)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
        X_NDS_OS_Time_Delay (delay/2);
		sprintf(path,"DF%c",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
		XI64SetLong(&offset, 0, 0);
		if(FSTests_OpenAndSeek(path,&offset,0,&place64)!=XTVFS_SUCCEED)
			goto returnError;
		for(i=0;i<100;i++)
		{
			if((long)FSTests_OpenAndRead(path,ADATASIZE,1,0,statBuff1)<0)
				goto returnError;

			/* Check the FS Auto STOP flag. Return back if canceled by the user. */
			if (get_FS_Auto_STOP_flag() == XTRUE) 
			{
				break;
			}
		}
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}

	/* Check the FS Auto STOP flag. Return back if canceled by the user. */
	if (get_FS_Auto_STOP_flag() == XTRUE) 
	{
	        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
		orMultiThreadedFlag(TASK2FINISHED);
		return;
	}

	/*rename...*/
    X_NDS_OS_Time_Delay (delay);
	for (j=1;j<6;j=j+1)
	{
		/* Save data for error-handling */ 
		save_idx = j;
		strcpy(save_operation, "rename");

		sprintf(path,"%c:\\DIR%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"VF%c.STR",(char)(48+j));
		sprintf(newpath,"VF1%c.STR",(char)(48+j));
		if(FSTests_Rename(path,newpath,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"DF%c",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
		XI64SetLong(&offset, 0, 0);
		if(FSTests_OpenAndSeek(path,&offset,0,&place64)!=XTVFS_SUCCEED)
			goto returnError;
		for(i=0;i<100;i++)
		{
			if((long)FSTests_OpenAndRead(path,ADATASIZE,1,0,statBuff1)<0)
				goto returnError;

			/* Check the FS Auto STOP flag. Return back if canceled by the user. */
			if (get_FS_Auto_STOP_flag() == XTRUE) 
			{
				break;
			}
		}
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(newpath,"DF1%c",(char)(48+j));
		if(FSTests_CreateFile(newpath,DATA,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		for(i=0;i<100;i++)
		{
			if(FSTests_OpenAndWrite(newpath,ADATASIZE,1,statBuff1)<0)
				goto returnError;

			/* Check the FS Auto STOP flag. Return back if canceled by the user. */
			if (get_FS_Auto_STOP_flag() == XTRUE) 
			{
				XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
				FSTests_CloseFile(newpath,&handle);
				orMultiThreadedFlag(TASK2FINISHED);
				return;
			}
		}
		if(FSTests_CloseFile(newpath,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}
	if(FSTests_SetDirectory("A:\\DIR1")!=XTVFS_SUCCEED)
	{
		/* Save data for error-handling */ 
		save_idx = 0;
		strcpy(save_operation, "SetDir");
		goto returnError;
	}
	if(FSTests_DelFile(fileName)!=XTVFS_SUCCEED)
	{
		/* Save data for error-handling */ 
		save_idx = 0;
		strcpy(save_operation, "DelFil");
		goto returnError;
	}
	if(FSTests_SetDirectory("A:\\")!=XTVFS_SUCCEED)
	{
		/* Save data for error-handling */ 
		save_idx = 1;
		strcpy(save_operation, "SetDir");
		goto returnError;
	}
	orMultiThreadedFlag(TASK2FINISHED);
	return;

returnError:
	sprintf(res_str,"task #2 step #5. In %s operation and after %d times.", save_operation, save_idx);
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, res_str); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step6Task1
  \Description: The seventh step of task #1, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step6Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
    char fileName[ ] = "VF2K.STR";
	XI64 offset;

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("A:\\DIR2000")!=XTVFS_SUCCEED)
		goto returnError;
    FSTests_OpenFile(fileName,&handle,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY);
	XI64SetLong(&offset, 0, 0);
    if(FSTests_MPEGStreamRead(fileName,&offset,GB2,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
    if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	orMultiThreadedFlag(TASK1FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #6"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step6Task2
  \Description: The seventh step of task #2, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step6Task2(void				   *dummy)
{
	int i;
	int creationComplete;
	xtvfsFile handle;
	XI64 offset,place64;
    char fileName[ ] = "VF61.STR";
	char res_str[80],save_operation[8];
	int j,save_idx = 0;
	char path[50],newpath[50];
    int delay=X_NDS_OS_Time_Tick_Per_Sec();
XDEBUG_DEFINE_FUNC(Step6Task2)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	/*create*/
	for (j=1;j<6;j=j+1)
	{
		/* Save data for error-handling */ 
		save_idx = j;
		strcpy(save_operation, "create");

		sprintf(path,"%c:\\DIR5%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"VF5%c.STR",(char)(48+j));
		if(FSTests_CreateFile(path,MPEG,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"DF5%c",(char)(48+j));
		if(FSTests_CreateFile(path,DATA,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}

	/* Check the FS Auto STOP flag. Return back if canceled by the user. */
	if (get_FS_Auto_STOP_flag() == XTRUE) 
	{
	        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
		orMultiThreadedFlag(TASK2FINISHED);
		return;
	}

	/*write*/
    X_NDS_OS_Time_Delay (delay);
	for (j=1;j<6;j=j+1)
	{
		/* Save data for error-handling */ 
		save_idx = j;
		strcpy(save_operation, "write");

		sprintf(path,"%c:\\DIR5%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"VF5%c.STR",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE + XFS_MODE_TRUNCATE + XFS_MODE_VFS);
		if(FSTests_MPEGStreamWrite(path,ALLOCATION_UNIT /*MB1*/,0,1,statBuff1)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"DF5%c",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
		for(i=0;i<100;i++)
		{
			if(FSTests_OpenAndWrite(path,ADATASIZE,1,statBuff1)<0)
				goto returnError;

			/* Check the FS Auto STOP flag. Return back if canceled by the user. */
			if (get_FS_Auto_STOP_flag() == XTRUE) 
			{
				break;
			}
		}
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}

	/* Check the FS Auto STOP flag. Return back if canceled by the user. */
	if (get_FS_Auto_STOP_flag() == XTRUE) 
	{
	        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
		orMultiThreadedFlag(TASK2FINISHED);
		return;
	}

	/*read*/
    X_NDS_OS_Time_Delay (delay);
	for (j=1;j<6;j=j+1)
	{
		/* Save data for error-handling */ 
		save_idx = j;
		strcpy(save_operation, "read");

		sprintf(path,"%c:\\DIR5%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"VF5%c.STR",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY);
		XI64SetLong(&offset, 0, 0);
		if(FSTests_MPEGStreamRead(path,&offset,ALLOCATION_UNIT /*MB1*/,statBuff1)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
        X_NDS_OS_Time_Delay (delay/2);
		sprintf(path,"DF5%c",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
		XI64SetLong(&offset, 0, 0);
		if(FSTests_OpenAndSeek(path,&offset,0,&place64)!=XTVFS_SUCCEED)
			goto returnError;
		for(i=0;i<100;i++)
		{
			if((long)FSTests_OpenAndRead(path,ADATASIZE,1,0,statBuff1)<0)
				goto returnError;

			/* Check the FS Auto STOP flag. Return back if canceled by the user. */
			if (get_FS_Auto_STOP_flag() == XTRUE) 
			{
				break;
			}
		}
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}

	/* Check the FS Auto STOP flag. Return back if canceled by the user. */
	if (get_FS_Auto_STOP_flag() == XTRUE) 
	{
	        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
		orMultiThreadedFlag(TASK2FINISHED);
		return;
	}

	/*rename...*/
    X_NDS_OS_Time_Delay (delay);
	for (j=1;j<6;j=j+1)
	{
		/* Save data for error-handling */ 
		save_idx = j;
		strcpy(save_operation, "rename");

		sprintf(path,"%c:\\DIR5%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"VF5%c.STR",(char)(48+j));
		sprintf(newpath,"VF6%c.STR",(char)(48+j));
		if(FSTests_Rename(path,newpath,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"DF5%c",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
		XI64SetLong(&offset, 0, 0);
		if(FSTests_OpenAndSeek(path,&offset,0,&place64)!=XTVFS_SUCCEED)
			goto returnError;
		for(i=0;i<100;i++)
		{
			if((long)FSTests_OpenAndRead(path,ADATASIZE,1,0,statBuff1)<0)
				goto returnError;

			/* Check the FS Auto STOP flag. Return back if canceled by the user. */
			if (get_FS_Auto_STOP_flag() == XTRUE) 
			{
				break;
			}
		}
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(newpath,"DF6%c",(char)(48+j));
		if(FSTests_CreateFile(newpath,DATA,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		for(i=0;i<100;i++)
		{
			if(FSTests_OpenAndWrite(newpath,ADATASIZE,1,statBuff1)<0)
				goto returnError;

			/* Check the FS Auto STOP flag. Return back if canceled by the user. */
			if (get_FS_Auto_STOP_flag() == XTRUE) 
			{
				break;
			}
		}
		if(FSTests_CloseFile(newpath,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}

	/* Check the FS Auto STOP flag. Return back if canceled by the user. */
	if (get_FS_Auto_STOP_flag() == XTRUE) 
	{
	        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
		orMultiThreadedFlag(TASK2FINISHED);
		return;
	}

	if(FSTests_SetDirectory("A:\\DIR51")!=XTVFS_SUCCEED)
	{
		/* Save data for error-handling */ 
		save_idx = 0;
		strcpy(save_operation, "SetDir");
		goto returnError;
	}
    if(FSTests_DelFile(fileName)!=XTVFS_SUCCEED)
	{
		/* Save data for error-handling */ 
		save_idx = 0;
		strcpy(save_operation, "DelFil");
		goto returnError;
	}
	orMultiThreadedFlag(TASK2FINISHED);
	return;

returnError:
	sprintf(res_str,"task #2 step #6. In %s operation and after %d times.", save_operation, save_idx);
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, res_str); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step7Task1
  \Description: The eight step of task #1, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step7Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle1;
	xtvfsFile handle2;

         char fileName1[ ] = "VF2.STR";
		 char fileName2[ ] = "VF3.STR";
XDEBUG_DEFINE_FUNC(Step7Task1)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

/* set dir DIR1 and create file VF2.str */
	if(FSTests_SetDirectory("A:\\DIR1")!=XTVFS_SUCCEED)
		goto returnError;
        XDEBUG_HIGH_REPORT_0(0u, "111FSTests_SetDirectory success");
	if(FSTests_CreateFile(fileName1,MPEG, &handle1)!=XTVFS_SUCCEED)
		goto returnError;

/* set dir DIR1 and create file VF3.str */
	if(FSTests_SetDirectory("A:\\DIR1")!=XTVFS_SUCCEED)
		goto returnError;
        XDEBUG_HIGH_REPORT_0(0u, "111FSTests_SetDirectory success");
	if(FSTests_CreateFile(fileName2,MPEG, &handle2)!=XTVFS_SUCCEED)
		goto returnError;

        XDEBUG_HIGH_REPORT_0(0u, "111FSTests_CreateFile success");

/* write to file VF2.str 1 GB */
	if(FSTests_MPEGStreamWrite(fileName1,GB1,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;

/* write to file VF3.str 1 GB */
	if(FSTests_MPEGStreamWrite(fileName2,GB1,0,1,statBuff00)!=XTVFS_SUCCEED)
		goto returnError;

        XDEBUG_HIGH_REPORT_0(0u, "111FSTests_MPEGStreamWrite success");

/* close file VF2.str */
	if(FSTests_CloseFile(fileName1,&handle1)!=XTVFS_SUCCEED)
		goto returnError;


/* close file VF3.str */
	if(FSTests_CloseFile(fileName2,&handle2)!=XTVFS_SUCCEED)
		goto returnError;

	orMultiThreadedFlag(TASK1FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #7"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}


/*----------------------------------------------------------------------------*\
  \Function Step7Task2
  \Description: The eight step of task #2, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step7Task2(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle1;
	xtvfsFile handle2;
    char fileName1[ ] = "VF4.STR";
    char fileName2[ ] = "VF5.STR";
    int delay=X_NDS_OS_Time_Tick_Per_Sec();

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

    X_NDS_OS_Time_Delay (10*delay);

/* set dir DIR1 and create file VF4.str */
	if(FSTests_SetDirectory("A:\\DIR1")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName1, MPEG, &handle1)!=XTVFS_SUCCEED)
		goto returnError;

/* set dir DIR1 and create file VF5.str */
	if(FSTests_SetDirectory("A:\\DIR1")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName2,MPEG, &handle2)!=XTVFS_SUCCEED)
		goto returnError;


    X_NDS_OS_Time_Delay (5*delay);

/* write to file VF4.str 1 GB */
	if(FSTests_MPEGStreamWrite(fileName1,GB1,0,1,statBuff1)!=XTVFS_SUCCEED)
		goto returnError;

/* write to file VF5.str 1 GB */
	if(FSTests_MPEGStreamWrite(fileName2,GB1,0,1,statBuff11)!=XTVFS_SUCCEED)
		goto returnError;

/* close file VF4.str */
	if(FSTests_CloseFile(fileName1,&handle1)!=XTVFS_SUCCEED)
		goto returnError;

/* close file VF5.str */
	if(FSTests_CloseFile(fileName2,&handle2)!=XTVFS_SUCCEED)
		goto returnError;

	orMultiThreadedFlag(TASK2FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #7"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step8Task1
  \Description: The nineth step of task #1, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step8Task1(void				   *dummy)
{
	int i;
	xtvfsFile handle1;
	xtvfsFile handle2;
	int creationComplete;
    char fileName1[ ] = "DF2";
	char fileName2[ ] = "DF3";
XDEBUG_DEFINE_FUNC(Step8Task1)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

/* set dir DIR2 and create file DF2 */
	if(FSTests_SetDirectory("A:\\DIR2")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName1, DATA, &handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* set dir DIR2 and create file DF3 */
	if(FSTests_SetDirectory("A:\\DIR2")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName2, DATA, &handle2)!=XTVFS_SUCCEED)
		goto returnError;

/* Open and write 8KBx10000 (8kB is a cluster size) a DF2 & DF3 */
	for(i=0;i<10000;i++)
	{
		if(FSTests_OpenAndWrite(fileName1,ADATASIZE,1,statBuff0)<0)
			goto returnError;
		if(FSTests_OpenAndWrite(fileName2,ADATASIZE,1,statBuff00)<0)
			goto returnError;

		/* Check the FS Auto STOP flag. Return back if canceled by the user. */
		if (get_FS_Auto_STOP_flag() == XTRUE) 
		{
		        XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
			break;
		}
	}
/* Close file DF2 */
		if(FSTests_CloseFile(fileName1,&handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* Close file DF3 */
		if(FSTests_CloseFile(fileName2,&handle2)!=XTVFS_SUCCEED)
		goto returnError;

	orMultiThreadedFlag(TASK1FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #8"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step8Task2
  \Description: The nineth step of task #2, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step8Task2(void				   *dummy)
{
	int i;
	int creationComplete;
	xtvfsFile handle1;
	xtvfsFile handle2;
    char fileName1[ ] = "DF4";
	char fileName2[ ] = "DF5";
    int delay=X_NDS_OS_Time_Tick_Per_Sec();
XDEBUG_DEFINE_FUNC(Step8Task2)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

    X_NDS_OS_Time_Delay (5*delay);

/* set dir DIR2 and create file DF4 */
	if(FSTests_SetDirectory("A:\\DIR2")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName1, DATA, &handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* set dir DIR2 and create file DF5 */
	if(FSTests_SetDirectory("A:\\DIR2")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName2, DATA, &handle2)!=XTVFS_SUCCEED)
		goto returnError;

/* Open and write 8KBx10000 (8kB is a cluster size) a DF4 & DF5 */
	for(i=0;i<10000;i++)
	{
		if(FSTests_OpenAndWrite(fileName1,ADATASIZE,1,statBuff1)<0)
			goto returnError;
		if(FSTests_OpenAndWrite(fileName2,ADATASIZE,1,statBuff11)<0)
			goto returnError;

		/* Check the FS Auto STOP flag. Return back if canceled by the user. */
		if (get_FS_Auto_STOP_flag() == XTRUE) 
		{
		    XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
			break;
		}
	}

/* Close file DF4 */
	if(FSTests_CloseFile(fileName1,&handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* Close file DF5 */
	if(FSTests_CloseFile(fileName2,&handle2)!=XTVFS_SUCCEED)
		goto returnError;


	orMultiThreadedFlag(TASK2FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #8"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step9Task1
  \Description: The 10th step of task #1, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step9Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle1;
	xtvfsFile handle2;
    char fileName1[ ] = "VF4.STR";
	char fileName2[ ] = "VF5.STR";

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

/* set dir DIR3 and create file VF4.str */
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName1, MPEG, &handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* set dir DIR3 and create file VF5.str */
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName2, MPEG, &handle2)!=XTVFS_SUCCEED)
		goto returnError;

/* write to file VF4.str 1 GB */
	if(FSTests_MPEGStreamWrite(fileName1,GB1,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
/* write to file VF5.str 1 GB */
	if(FSTests_MPEGStreamWrite(fileName2,GB1,0,1,statBuff00)!=XTVFS_SUCCEED)
		goto returnError;

/* Close file VF4.str */
	if(FSTests_CloseFile(fileName1,&handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* Close file VF5.str */
	if(FSTests_CloseFile(fileName2,&handle2)!=XTVFS_SUCCEED)
		goto returnError;

	orMultiThreadedFlag(TASK1FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #9"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step9Task2
  \Description: The 10th step of task #2, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step9Task2(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle1;
	xtvfsFile handle2;
    char fileName1[ ] = "VF44.STR";
	char fileName2[ ] = "VF55.STR";
    int delay=X_NDS_OS_Time_Tick_Per_Sec();

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

    X_NDS_OS_Time_Delay (5*delay);

/* set dir DIR3 and create file VF44.str */
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName1, MPEG, &handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* set dir DIR3 and create file VF55.str */
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName2, MPEG, &handle2)!=XTVFS_SUCCEED)
		goto returnError;

/* write to file VF44.str 1 GB */	
	if(FSTests_MPEGStreamWrite(fileName1,GB1,0,1,statBuff1)!=XTVFS_SUCCEED)
		goto returnError;
/* write to file VF55.str 1 GB */
	if(FSTests_MPEGStreamWrite(fileName2,GB1,0,1,statBuff11)!=XTVFS_SUCCEED)
		goto returnError;

/* Close file VF44.str */
	if(FSTests_CloseFile(fileName1,&handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* Close file VF55.str */
	if(FSTests_CloseFile(fileName2,&handle2)!=XTVFS_SUCCEED)
		goto returnError;

	orMultiThreadedFlag(TASK2FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #9"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step9Task3
  \Description: The 10th step of task #3, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step9Task3(void				   *dummy)
{
	int i;
	int creationComplete;
	xtvfsFile handle;
        char fileName[ ] = "DF2";
        char fileName2[ ] = "DF3";
	XI64 offset,place64;
    int delay=X_NDS_OS_Time_Tick_Per_Sec();
XDEBUG_DEFINE_FUNC(Step9Task3)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
    X_NDS_OS_Time_Delay (10*delay);
	if(FSTests_SetDirectory("A:\\DIR2")!=XTVFS_SUCCEED)
		goto returnError;
	FSTests_OpenFile(fileName,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
	XI64SetLong(&offset, 0, 0);
	if(FSTests_OpenAndSeek(fileName,&offset,0,&place64)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<100;i++)
	{
		if((long)FSTests_OpenAndRead(fileName,ADATASIZE,1,0,statBuff2)<0)
			goto returnError;

		/* Check the FS Auto STOP flag. Return back if canceled by the user. */
		if (get_FS_Auto_STOP_flag() == XTRUE) 
		{
		    XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
			break;
		}
	}
    X_NDS_OS_Time_Delay (delay);
	XI64SetLong(&offset, 0, 0);
	FSTests_OpenFile(fileName2,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
	if(FSTests_OpenAndSeek(fileName2,&offset,0,&place64)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<10000;i++)
	{
		if((long)FSTests_OpenAndRead(fileName2,ADATASIZE,1,0,statBuff2)<0)
			goto returnError;

		/* Check the FS Auto STOP flag. Return back if canceled by the user. */
		if (get_FS_Auto_STOP_flag() == XTRUE) 
		{
		    XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
			break;
		}
	}
    X_NDS_OS_Time_Delay (delay);
	XI64SetLong(&offset, 0, 0);
	if(FSTests_OpenAndSeek(fileName,&offset,0,&place64)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<100;i++)
	{
		if((long)FSTests_OpenAndRead(fileName,ADATASIZE,1,0,statBuff2)<0)
			goto returnError;

		/* Check the FS Auto STOP flag. Return back if canceled by the user. */
		if (get_FS_Auto_STOP_flag() == XTRUE) 
		{
		    XDEBUG_HIGH_REPORT_0(0u,"*** Stopped via CANCEL from the user !!! ***");
			break;
		}
	}
	if(FSTests_CloseFile(fileName,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CloseFile(fileName2,&handle)!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK3FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #3 step #9"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK3ERROR + TASK3FINISHED);
}
static void Step23Task3(void				   *dummy)
{
		int creationComplete;
	XTVFSSTATUS fs;
	xtvfsMode mode;
	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

	

	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;
	//fs=Read_32_MB_File_Start_ID_Check();
	//fs=Read_32_MB_File_Size_Buffers_IDs();
	
	//fs=FSTests_Write_With_Buffer_IDs();
	//fs=FSTests_Write_HDD_LOW_WRITE_IDs();
#ifndef HARMONIZER_CONFIG_LLT_ON
	//LoadScript0();
#endif
	if(fs!=XTVFS_SUCCEED)
	goto returnError;
	
	orMultiThreadedFlag(TASK3FINISHED);
	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #3 step #23"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK3ERROR + TASK3FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step10Task1
  \Description: The 11th step of task #1, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step10Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle1;
	xtvfsFile handle2;
    char fileName1[ ] = "VF6.STR";
	char fileName2[ ] = "VF7.STR";

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

/* set dir DIR3 and create file VF6.str */
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName1, MPEG, &handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* set dir DIR3 and create file VF7.str */
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName2, MPEG, &handle2)!=XTVFS_SUCCEED)
		goto returnError;

/* write to file VF6.str 1 GB */	
	if(FSTests_MPEGStreamWrite(fileName1,GB1,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
/* write to file VF7.str 1 GB */	
	if(FSTests_MPEGStreamWrite(fileName2,GB1,0,1,statBuff00)!=XTVFS_SUCCEED)
		goto returnError;

/* Close file VF6.str */
	if(FSTests_CloseFile(fileName1,&handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* Close file VF7.str */
	if(FSTests_CloseFile(fileName2,&handle2)!=XTVFS_SUCCEED)
		goto returnError;

	orMultiThreadedFlag(TASK1FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #10"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}
/*----------------------------------------------------------------------------*\
  \Function Step20Task1
  \Description: The 20th step of task #1, that makes several FS API on FLASH.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step20Task1(void				   *dummy)
{
	int creationComplete;
	XTVFSSTATUS fs;
	xtvfsMode mode;
	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;
	//fs=FSTests_API(fileName1,mode);	
	if(fs!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK1FINISHED);
	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #20"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step21Task1
  \Description: The 21th step of task #1, that  fill data file on flash device with 5MB size
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step21Task1(void				   *dummy)
{
	int creationComplete;
	XTVFSSTATUS fs;
	xtvfsMode mode;
	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

	

	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;
#ifndef HARMONIZER_CONFIG_LLT_ON
	fs=Fill_5_MB_InFlash(mode);
	//LoadScript0();
#endif	
	if(fs!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK1FINISHED);
	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #21"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}
/*----------------------------------------------------------------------------*\
  \Function Step22Task1
  \Description: The 22th step of task #1, that  fill data file on internal disk with 5MB size
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step22Task1(void				   *dummy)
{
	char result_str[HARM_MSG_DATA_LEN];
	int creationComplete;
	XTVFSSTATUS fs;
	xtvfsMode mode;

	XDEBUG_DEFINE_FUNC(Step22Task1)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

	
	sprintf(result_str,"Step22Task1  ");
	XDEBUG_HIGH_REPORT_0(0u, "Step22Task1  ");
	//XDEBUG_HIGH_REPORT_0(0u, result_str);

	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;
#ifndef HARMONIZER_CONFIG_LLT_ON
	fs=Fill_5_MB_InFlash(mode);
	//fs=Fill_4_KB();
	//fs=Fill_4_KB_From_32_MB_FileSize();
	//fs=fillAndJumpIn_32_MB_File_Size();
	//fs=Read_32_MB_File_Size_Buffers_IDs(1);
	//fs=Read_Hdd_Read_Buffers_IDs();
	//runScript0();
#else
	fs=writeToDevice_X_Times(TEST_FILE_NAME/*char *filenameTemp*/,2048/*int times*/,0/*int delay*/,2048/*int size*/);
	/*LLT_FS_Fill_5_MB();*/
#endif
	XDEBUG_HIGH_REPORT_1(0u, " fs=%d",fs);
	if(fs!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK1FINISHED);
	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #21"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}
static void Step23Task1(void				   *dummy)
{
	int creationComplete;
	XTVFSSTATUS fs;
	xtvfsMode mode;
	int size;
	int times;
	XDEBUG_DEFINE_FUNC(Step23Task1)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif
	size=PAGESIZE;//2kb	
	times=(MB*5-(5*CLUSTER_SIZE))/size;	

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

	

	XDEBUG_HIGH_REPORT_0(0u, "Step23Task1 start ");

	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;
	fs=writeToDevice_X_Times(TEST_FILE_NAME,times,0/*int delay*/,size);
	
	if(fs!=XTVFS_SUCCEED)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Step23Task1 writeToDevice_X_Times Failed fs=%d",fs);
		goto returnError;
	}
	XDEBUG_HIGH_REPORT_1(0u, "Step23Task1 writeToDevice_X_Times Succeeded fs=%d",fs);
	orMultiThreadedFlag(TASK1FINISHED);
	
	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #21"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}

static void         Step24Task1(void				   *dummy)
{
	int creationComplete;
	XTVFSSTATUS fs;
	xtvfsMode mode;
	int size;
	int times;
	XDEBUG_DEFINE_FUNC(Step24Task1)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

	size=PAGESIZE/4;//half kb		
	times=(MB*5-(5*CLUSTER_SIZE))/size;			
	
	XDEBUG_HIGH_REPORT_0(0u,"Step24Task1 started  ");

	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;

	fs=writeToDevice_X_Times(TEST_FILE_NAME,times,0, size);


	if(fs!=XTVFS_SUCCEED)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Step24Task1 writeToDevice_X_Times Failed fs=%d",fs);
		goto returnError;
	}

	XDEBUG_HIGH_REPORT_1(0u, "Step24Task1 writeToDevice_X_Times Succeeded fs=%d",fs);
	orMultiThreadedFlag(TASK1FINISHED);

	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #24"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}
static void         Step25Task1(void				   *dummy)
{
	int creationComplete;
	XTVFSSTATUS fs;
	xtvfsMode mode;
	int size;
	int times;
	XDEBUG_DEFINE_FUNC(Step25Task1)	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif
	size=PAGESIZE*2;//4kb		
	times=(MB*5-(5*CLUSTER_SIZE))/size;	

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

		
	
	XDEBUG_HIGH_REPORT_0(0u,"Step25Task1 started  ");

	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;

	fs=writeToDevice_X_Times(TEST_FILE_NAME,times,0, size);


	if(fs!=XTVFS_SUCCEED)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Step25Task1 writeToDevice_X_Times Failed fs=%d",fs);
		goto returnError;
	}
	XDEBUG_HIGH_REPORT_1(0u, "Step25Task1 writeToDevice_X_Times Succeeded fs=%d",fs);
	orMultiThreadedFlag(TASK1FINISHED);
	
	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #1 step #24"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK1ERROR + TASK1FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step10Task2
  \Description: The 11th step of task #2, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step10Task2(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle1;
	xtvfsFile handle2;
    char fileName1[ ] = "VF66.STR";
	char fileName2[ ] = "VF77.STR";

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

/* set dir DIR3 and create file VF66.str */
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName1, MPEG, &handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* set dir DIR3 and create file VF77.str */
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile(fileName2, MPEG, &handle2)!=XTVFS_SUCCEED)
		goto returnError;

/* write to file VF66.str 1 GB */
	if(FSTests_MPEGStreamWrite(fileName1,GB1 /*1073741824*/,0,1,statBuff1)!=XTVFS_SUCCEED)
		goto returnError;
/* write to file VF77.str 1 GB */
	if(FSTests_MPEGStreamWrite(fileName2,GB1 /*1073741824*/,0,1,statBuff11)!=XTVFS_SUCCEED)
		goto returnError;

/* Close file VF66.str */
	if(FSTests_CloseFile(fileName1,&handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* Close file VF77.str */
	if(FSTests_CloseFile(fileName2,&handle2)!=XTVFS_SUCCEED)
		goto returnError;

	orMultiThreadedFlag(TASK2FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #10"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}
/*----------------------------------------------------------------------------*\
  \Function Step20Task2
  \Description: The 20th step of task #2, that makes API FS operations on internal disk.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step20Task2(void				   *dummy)
{
	int creationComplete;
	XTVFSSTATUS fs;	
	xtvfsMode mode;
	
	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;



	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;
	//fs=FSTests_API(fileName1,mode);	
	if(fs!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK2FINISHED);
	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #20"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}
/*----------------------------------------------------------------------------*\
  \Function Step21Task2
  \Description: The 21th step of task #2, that read the data the writing to FLASH with delay of 1/3 second
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step21Task2(void				   *dummy)
{
	int creationComplete;
	XTVFSSTATUS fs;
	xtvfsMode mode;
	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

	

	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;
#ifndef HARMONIZER_CONFIG_LLT_ON
	fs=Read_5_MB_InFlash(/*fileName1,*/mode);
#endif
	if(fs!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK2FINISHED);
	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #21"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}
/*----------------------------------------------------------------------------*\
  \Function Step22Task2
  \Description: The 22th step of task #2, that read the data the writing to internal disk with delay of 1/3 second
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step22Task2(void				   *dummy)
{
	char result_str[HARM_MSG_DATA_LEN];
	int creationComplete;
	XTVFSSTATUS fs;
	xtvfsFile handle;
	xtvfsMode mode;
	XI64 null64;
	int size;
	int times;

	XDEBUG_DEFINE_FUNC(Step22Task2)
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif
	size=PAGESIZE;//2kb	
	times=PAGESIZE;	
    
	creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

	sprintf(result_str,"Step22Task2  = readFromDevice_X_Times");
	XDEBUG_HIGH_REPORT_0(0u, "Step22Task2  = readFromDevice_X_Times");
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;
#ifndef HARMONIZER_CONFIG_LLT_ON
	fs=Read_5_MB_InFlash(mode);
	//fs=Read_4_KB();
	//Read_4_KB_From_32_MB_File_Size();
	//fs=ReadAndJumpFrom_32_MB_File_Size();
	//fs=Read_32_MB_File_Size();
	//fs=Read_32_MB_File_Size_Buffers_IDs(0);
	//fs=Read_Hdd_Read_Buffers_IDs();
	//fs=Read_Hdd_Read_Buffers_IDs();
	runScript1();
#else
	XFS_Open(TEST_FILE_NAME,mode,&null64,&handle);	
	fs=readFromDevice_X_Times(handle,times,0,size);	
#endif
	XDEBUG_HIGH_REPORT_0(0u, "fs=%d");
	if(fs!=XTVFS_SUCCEED)
		goto returnError;
	orMultiThreadedFlag(TASK2FINISHED);
	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #22"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}
static void Step23Task2(void				   *dummy)
{
	char result_str[HARM_MSG_DATA_LEN];
	int creationComplete;
	XTVFSSTATUS fs;
	xtvfsFile handle;
	xtvfsMode mode;
	XI64 null64;
	int size;
	int times;

	XDEBUG_DEFINE_FUNC(Step23Task2)
	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif
	size=PAGESIZE;//2kb	
	times=(MB*5-(5*CLUSTER_SIZE))/size;	

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
	{
		XDEBUG_HIGH_REPORT_1(0u, "creationComplete failed =%d",creationComplete);
		goto returnError;
	}

	sprintf(result_str,"Step23Task2  = readFromDevice_X_Times");
	XDEBUG_HIGH_REPORT_0(0u, "Step23Task2  = readFromDevice_X_Times");
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;

	XFS_Open(TEST_FILE_NAME,mode,&null64,&handle);
	fs=readFromDevice_X_Times(handle,times,0,size);
	
	XDEBUG_HIGH_REPORT_0(0u, "fs=%d");

	if(fs!=XTVFS_SUCCEED)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Step23Task2 readFromDevice_X_Times failed =%d",fs);
		goto returnError;
	}
	XDEBUG_HIGH_REPORT_1(0u, "Step23Task2 readFromDevice_X_Times Succeeded =%d",fs);
	orMultiThreadedFlag(TASK2FINISHED);
	
	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #23"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}
static void         Step24Task2(void				   *dummy)
{
	char result_str[HARM_MSG_DATA_LEN];
	int creationComplete;
	XTVFSSTATUS fs;
	xtvfsFile handle;
	xtvfsMode mode;
	XI64 null64;
	int size;
	int times;

	XDEBUG_DEFINE_FUNC(Step24Task2)
	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif
	size=PAGESIZE/4;//half kb		
	times=(MB*5-(5*CLUSTER_SIZE))/size;	

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

	sprintf(result_str,"Step24Task2  = readFromDevice_X_Times");
	XDEBUG_HIGH_REPORT_0(0u, "Step24Task2  = readFromDevice_X_Times");
	//XDEBUG_HIGH_REPORT_0(0u, &result_str);
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;

	XFS_Open(TEST_FILE_NAME,mode,&null64,&handle);
	fs=readFromDevice_X_Times(handle,times,0,size);
	XTVFS_Close(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		XDEBUG_HIGH_REPORT_0(0u, "Step24Task2 readFromDevice_X_Times failed fs=%d");
		goto returnError;
	}
	XDEBUG_HIGH_REPORT_1(0u, "Step24Task2 readFromDevice_X_Times Succeeded =%d",fs);
	orMultiThreadedFlag(TASK2FINISHED);
	
	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #24"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}
static void         Step25Task2(void				   *dummy)
{
	char result_str[HARM_MSG_DATA_LEN];
	int creationComplete;
	XTVFSSTATUS fs;
	xtvfsFile handle;
	xtvfsMode mode;
	XI64 null64;
	int size;
	int times;

	XDEBUG_DEFINE_FUNC(Step25Task2)
	
#ifdef WIN32 
    DUMMY_USE((dummy));
#endif
	size=PAGESIZE*2;//4kb		
	times=(MB*5-(5*CLUSTER_SIZE))/size;	

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

	sprintf(result_str,"Step25Task2  readFromDevice_X_Times");
	XDEBUG_HIGH_REPORT_0(0u,"Step25Task2  readFromDevice_X_Times");
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;

	XFS_Open(TEST_FILE_NAME,mode,&null64,&handle);
	fs=readFromDevice_X_Times(handle,times,0,size);

	

	if(fs!=XTVFS_SUCCEED)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Step25Task2  readFromDevice_X_Times failed fs=%d",fs);
		goto returnError;
	}
	XDEBUG_HIGH_REPORT_1(0u, "Step25Task2  readFromDevice_X_Times Succeeded fs=%d",fs);
	orMultiThreadedFlag(TASK2FINISHED);
	
	return ;

	returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #2 step #25"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK2ERROR + TASK2FINISHED);
}

/*----------------------------------------------------------------------------*\
  \Function Step10Task3
  \Description: The 11th step of task #3, that makes several FS operations.
  \Parameters:
	_in_	dummy - Dummy param.
  \Returns: None.
\*----------------------------------------------------------------------------*/
static void Step10Task3(void				   *dummy)
{
	XI64 offset1;
	XI64 offset2;
	int creationComplete;
	xtvfsFile handle1;
	xtvfsFile handle2;
    char fileName1[ ] = "VF4.STR";
	char fileName2[ ] = "VF5.STR";

#ifdef WIN32 
    DUMMY_USE((dummy));
#endif

    creationComplete = (X_NDS_OS_RequestSemaphore(Sem) == X_NDS_OS_STATUS_OK) &&
                       (X_NDS_OS_ReleaseSemaphore(Sem) == X_NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

/* set dir DIR3 and open for read file VF4.str */	
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_OpenFile(fileName1,&handle1,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY))
		goto returnError;
/* set dir DIR3 and open for read file VF5.str */	
	if(FSTests_SetDirectory("A:\\DIR3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_OpenFile(fileName2,&handle2,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY))
		goto returnError;


/* read from file VF4.str 1 GB */
	XI64SetLong(&offset1, 0, 0);
	if(FSTests_MPEGStreamRead(fileName1,&offset1,GB1,statBuff2)!=XTVFS_SUCCEED)
		goto returnError;
/* read from file VF5.str 1 GB */
	XI64SetLong(&offset2, 0, 0);
	if(FSTests_MPEGStreamRead(fileName2,&offset2,GB1,statBuff22)!=XTVFS_SUCCEED)
		goto returnError;

/* Close file VF4.str */
	if(FSTests_CloseFile(fileName1,&handle1)!=XTVFS_SUCCEED)
		goto returnError;
/* Close file VF5.str */
	if(FSTests_CloseFile(fileName2,&handle2)!=XTVFS_SUCCEED)
		goto returnError;

	orMultiThreadedFlag(TASK3FINISHED);
	return;

returnError:
	FSSecErrmsgHandler(INDX_10_MUL_THREADS_SEC_ERR, OFFSET_06_IN_ERROR_BLOCK, "task #3 step #10"); /* 12307 - Err run task# step# */ 
	orMultiThreadedFlag(TASK3ERROR + TASK3FINISHED);
}

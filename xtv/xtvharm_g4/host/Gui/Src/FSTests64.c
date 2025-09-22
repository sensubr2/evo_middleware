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
*  File Name           : FSTests.c
*  Author              : Shlomo Waksman
*  Originated          : 02/08/00
*
*  Description         : This file was creadted as a tool, that have to provide an answer
*						 the functionality needs of the XTVFS test ATP plan (written by Tzvi Gerstel).
*						 The functions wrote to provide an automated API for the QC engineers
*						 who will test XTV file system through these functions.
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 10:34p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/Gui/Src/FSTests64.c $ $Author: Obental $
*$Date: 7/20/05 10:34p $ $Modtime: 2/08/05 11:21a $
*$Revision: 1 $ $Workfile: FSTests64.c $
*$History: FSTests64.c $ 	File history, VSS format
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 10:34p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/Gui/Src
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 1  *****************
 * User: Shrosenb     Date: 6/16/04    Time: 12:28p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/Src
 * 
 * *****************  Version 27  *****************
 * User: Swaksman     Date: 10/16/02   Time: 11:55a
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * Add file divide api support.
 * 
 * *****************  Version 26  *****************
 * User: Swaksman     Date: 10/15/02   Time: 1:39p
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * setCWD .. X2 instead of ..\\..
 * 
 * *****************  Version 25  *****************
 * User: Swaksman     Date: 10/13/02   Time: 12:48p
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * Add priorities.h with project define priorities.
 * 
 * *****************  Version 24  *****************
 * User: Swaksman     Date: 9/12/02    Time: 2:18p
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * Correct the English.
 * 
 * *****************  Version 23  *****************
 * User: Swaksman     Date: 8/16/02    Time: 8:15a
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * Add GetLastError api.
 * 
 * *****************  Version 22  *****************
 * User: Shrosenb     Date: 15/08/02   Time: 15:55
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 *
 * *****************  Version 21  *****************
 * User: Swaksman     Date: 8/15/02    Time: 10:30a
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * MulCreRenaRem-DATA-4 add seek(0), multitask no# 6 redesign.
 * Merge with S. Rosenberg.
 *
 * *****************  Version 20  *****************
 * User: Swaksman     Date: 7/15/02    Time: 7:26p
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * Merge Shlomi's changes & change if(ERROR) to if(!SUCCEED).
 *
 * *****************  Version 19  *****************
 * User: Shrosenb     Date: 25/06/02   Time: 10:05
 * Updated in $/XTV/XTVHarmonizer/Modules/H_FS/Common/SRC
 * XHARMDBG macro bug, and version ordering
 *
 * *****************  Version 18  *****************
 * User: Swaksman     Date: 6/12/02    Time: 9:48a
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 * Add revision  number print.
 * What.com
 *
 * *****************  Version 17  *****************
 * User: Swaksman     Date: 6/02/02    Time: 2:50p
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 * Define ST_ENV
 *
 * *****************  Version 16  *****************
 * User: Swaksman     Date: 3/14/02    Time: 8:51p
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 *
 * *****************  Version 15  *****************
 * User: Swaksman     Date: 3/03/02    Time: 2:31p
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 *
 * *****************  Version 14  *****************
 * User: Swaksman     Date: 12/23/01   Time: 4:11p
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 *
 * *****************  Version 13  *****************
 * User: Swaksman     Date: 12/23/01   Time: 4:07p
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 *
 * *****************  Version 12  *****************
 * User: Swaksman     Date: 12/23/01   Time: 1:30p
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 * FillDisk close file before delete it.
 *
 * *****************  Version 11  *****************
 * User: Swaksman     Date: 12/23/01   Time: 9:15a
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 * MPEG write error status.
 *
 * *****************  Version 10  *****************
 * User: Swaksman     Date: 12/20/01   Time: 5:18p
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 *
 * *****************  Version 8  *****************
 * User: Swaksman     Date: 12/20/01   Time: 12:25p
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 * Send invalid Handle a handle from the GUI.
 *
 * *****************  Version 7  *****************
 * User: Swaksman     Date: 12/20/01   Time: 10:01a
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 * Correct write mpeg when disk has no space.
 *
 * *****************  Version 6  *****************
 * User: Swaksman     Date: 12/16/01   Time: 12:29p
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 * FSTests_MPEGStreamWrite correction for full disk
 *
 * *****************  Version 5  *****************
 * User: Swaksman     Date: 12/12/01   Time: 2:35p
 * Updated in $/XTV/XTVHarmonizer/Modules/FS/Common/SRC
 * Windows warnings resolution of the simulator.
*/



/*---------------------------------------------------------------------------------------
---Api Function List:
					FSTests_CleanDisk
					FSTests_Style
					FSTests_Mkdir
					FSTests_CreateFile
					FSTests_OpenAndSeek
					FSTests_OpenAndWrite
					FSTests_OpenAndRead
					FSTests_CloseFile
					FSTests_Rmdir
					FSTests_DelFile
					FSTests_Rename
					FSTests_SetDirectory
					FSTests_MulCreRenaRem
					FSTests_GetDirStruct
					FSTests_FillDisk
					FSTests_OpenFile
					FSTests_CreateFiles
					FSTests_InvalidHandle
					FSTests_GFirst
					FSTests_GNext
					FSTests_GDone
					FSTests_MultipleThreads
					FSTests_IsDir
					FSTests_Stat
					FSTests_GetFreeBlocks
					FSTests_GetAllocatedBlocks
					FSTests_AllocationTest
					FSTests_MPEGStreamWrite
					FSTests_MPEGStreamRead
---Internal Function List:
					FormDisk1
					FormDisk2
					CloseFile
					FileIsExist
					FileIsOpen
					NameToHandle
-----------------------------------------------------------------------------------------
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "FSTests.h"
#include "XtvHD.h"
#include "XTVFSAPI.h"
#include "FSTestsPCWrapper.h"
//#include "Hdefines.h"
#include "porting.h"
#include "priorities.h"

/******************** TYPE DEFINITIONS ****************************************/
/*SWaksman 6/11/02*/
/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: FSTests64.c $"
#define FILE_VERSION		"$Revision: 1 $"

static const char *helloString		= "@(#)	"FILE_NAME" "FILE_VERSION;


#define MODULE_NAME		"FileSystem.c"

/*SWaksman 6/2/02*/
#ifdef NEC_ENV
	#undef NEC_ENV
#endif

#ifdef NEC_ENV
#define LBA_SIZE		0x200U
/*#define KB64			0x10000U*/

#define ALLOCATION_UNIT	1540096U   /*47*0x20*0x400 * ~1.5Mb for LBA request.*/

#define MB1				0x100000U
#define	MB500			(((0x200U*MB1)/ALLOCATION_UNIT)*ALLOCATION_UNIT)  /* ~500Mb */
#define	GB1				(MB500*2U) /*(((0x400U*MB1)/ALLOCATION_UNIT)*ALLOCATION_UNIT)   ~1Gb */
#define	GB2				(MB500*4U) /*(((0x800U*MB1)/ALLOCATION_UNIT)*ALLOCATION_UNIT)   ~2Gb */
#define FSTESTSFULL		0x00000fff/*XTVFSSTATUS flag*/
#define MAXOPENFILES	1000
#define PACKET			188		/*size of one packet*/
#define CHUNK			(47L*LBA_SIZE)	/*47Kb/2 (188 packets compatible) for DMA operation*/
#define BUFFERMAXSIZE	(CHUNK*0x2L)	/*1/2 Mb+(188 packets compatible) max size for cluster*/
#define ADATASIZE		0x2000U	/*8 Kb cluster size*/
#define BDATASIZE		8203	/*8 Kb cluster size + 11 bytes*/


#define LBA_INC			(BUFFERMAXSIZE/LBA_SIZE)
#endif /* NEC_ENV */

/*SWaksman 6/2/02*/
#ifndef ST_ENV
	#define ST_ENV
#endif


#ifdef ST_ENV
#define LBA_SIZE		0x200U
/*#define KB64			0x10000U*/

#define ALLOCATION_UNIT	/*524288U*/ 1540096U   /*47*0x20*0x400 * ~1.5Mb for LBA request.*/

#define MB1				0x100000U
#define	MB500			(((0x200U*MB1)/ALLOCATION_UNIT)*ALLOCATION_UNIT)  /* ~500Mb */
#define	GB1				(MB500*2U) /*(((0x400U*MB1)/ALLOCATION_UNIT)*ALLOCATION_UNIT)   ~1Gb */
#define	GB2				(MB500*4U) /*(((0x800U*MB1)/ALLOCATION_UNIT)*ALLOCATION_UNIT)   ~2Gb */
#define FSTESTSFULL		0x00000fff/*XTVFSSTATUS flag*/
#define MAXOPENFILES	1000
#define PACKET			/*512*/ 188		/*size of one packet*/
#define CHUNK			(32L*LBA_SIZE)	/*(47L*LBA_SIZE)*/	/*47Kb/2 (188 packets compatible) for DMA operation*/
#define BUFFERMAXSIZE	(CHUNK*0x2L)	/*1/2 Mb+(188 packets compatible) max size for cluster*/
#define ADATASIZE		0x2000U	/*8 Kb cluster size*/
#define BDATASIZE		8203	/*8 Kb cluster size + 11 bytes*/


#define LBA_INC			(BUFFERMAXSIZE/LBA_SIZE)
#endif /* ST_ENV */

/*
  Define parameters for the task.  The priority and stack size are based on
  suggestions by Shlomi Waksman, and may be changed in the future as needed.
 */
/*#define TASK_PRIORITY			NDS_OS_PRIORITY_6*/
/*#define TASK_STACK_SIZE			8000*/
#define TASK_QUEUE_LENGTH						0x10
#define MULTI_THREADED_TEST_TASK_STACK_SIZE		0x1800 /*6000 *(TASK_STACK_SIZE/3)*/

char drive='a';

/* Buffers for read/write operations (for maxinmum 3 tasks). */
static char statBuff0[BUFFERMAXSIZE*4+16],statBuff1[BUFFERMAXSIZE+16],statBuff2[BUFFERMAXSIZE+16];



typedef int TASK_MSG;



typedef struct _filename_handle {
	char filename[FILENAMESIZE];
	xtvfsFile handle;
} filename_handle;
filename_handle fname_handle[MAXOPENFILES];
int filescounter=0;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

XTVFSSTATUS FormDisk1(void);
XTVFSSTATUS FormDisk2(void);
void CloseFile(char *filename);/* out of order right now (useful just for protection)*/
/*char *FormFile(char *fileformat,int *size);*/
int FileIsExist(char *filename);
int FileIsOpen(char *filename,xtvfsFile *handle);
XTVFSSTATUS NameToHandle(char *filename,xtvfsFile *handle,xtvfsMode mode);

/******************** MODULE-LEVEL DATA ***************************************/

/******************** GLOBAL FUNCTIONS ****************************************/


static NDS_OS_MAIN_FUNCTION			Step0Task1;
static NDS_OS_MAIN_FUNCTION			Step0Task2;
static NDS_OS_MAIN_FUNCTION			Step1Task1;
static NDS_OS_MAIN_FUNCTION			Step1Task2;
static NDS_OS_MAIN_FUNCTION			Step2Task1;
static NDS_OS_MAIN_FUNCTION			Step2Task2;
static NDS_OS_MAIN_FUNCTION			Step3Task1;
static NDS_OS_MAIN_FUNCTION			Step3Task2;
static NDS_OS_MAIN_FUNCTION			Step3Task3;
static NDS_OS_MAIN_FUNCTION			Step4Task1;
static NDS_OS_MAIN_FUNCTION			Step4Task2;
static NDS_OS_MAIN_FUNCTION			Step4Task3;
static NDS_OS_MAIN_FUNCTION			Step5Task1;
static NDS_OS_MAIN_FUNCTION			Step5Task2;
static NDS_OS_MAIN_FUNCTION			Step6Task1;
static NDS_OS_MAIN_FUNCTION			Step6Task2;

static unsigned long				MultiTaskingHandle1;
static unsigned long				MultiTaskingHandle2;
static unsigned long				MultiTaskingHandle3;

/******************** Play Position reporting data ***********
 */
static void						   *Sem;

/*stub stream writing function*/
long StreamWriting(char *buffer,XULONG lba,long size)
{
	XSTATUS xstat;
	xstat=XHddLowWrite((int)0,(XULONG)lba,(void*)buffer, (XUSHORT)(size/LBA_SIZE));
	if (xstat==X_OK)
		return (XTVFS_SUCCEED);
	else
		return (XTVFS_ERROR);
}

/*stub stream reading function*/
long StreamReading(char *buffer,XULONG lba,long size)
{
	XSTATUS xstat;
	xstat=XHddLowRead((int)0,(XULONG)lba,(void*)buffer, (XUSHORT)(size/LBA_SIZE));
	if (xstat==X_OK)
		return (XTVFS_SUCCEED);
	else
		return (XTVFS_ERROR);
}

/*----------------------------------------------------------------------------*/
/* 1 . Clean disk before creating new pattern*/
XTVFSSTATUS FSTests_CleanDisk(void)
{
	char path[5];
	XTVFSSTATUS fs;
	sprintf(path,"%c:",drive);
	fs=XTVFS_Format(path);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/* 2 . Styling the disk as one of the disk styles.*/
XTVFSSTATUS FSTests_Style(int diskstyle)
{
	XTVFSSTATUS fs;
	switch (diskstyle)
	{
	case 1:
		fs=FormDisk1();
		break;
	case 2:
		fs=FormDisk2();
		break;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/* 3 . Creating directory*/
XTVFSSTATUS FSTests_Mkdir(char *path)
{
	XTVFSSTATUS fs;
	fs=XTVFS_MkDir(path);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/* 4 . Creating file*/
XTVFSSTATUS FSTests_CreateFile(char *filename,fileType type)
{
	xtvfsFile handle;
	XTVFSSTATUS fs;
	xtvfsMode mode;
	/*XULONG result_str[255];*/
	char res_str[255];
	/*Closing existing file before reset
					  This was a protection that removed to check the fs integrity.
	if (FileIsOpen(filename,&handle)
		FSTests_CloseFile(filename,&handle);
		*/

	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;
	switch (type)
	{
	case DATA:
		mode |=/* XFS_MODE_DFS | */XFS_MODE_READ;
		break;
	case MPEG:
		mode |= XFS_MODE_VFS | XFS_MODE_TRUNCATE;
		break;
	case LOOPING:
		mode |= XFS_MODE_LOOPING;
		break;
	}

	fs=FSTests_OpenFile(filename,&handle,mode);
	if(fs!=XTVFS_SUCCEED)
		return XTVFS_ERROR;
	sprintf(res_str,"%s was successfully created with handle %d\n",filename,handle);
	if(SendMsg2PC(1/*FSTesting*/,255,100/*print data*/,0/*test status*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
		return XTVFS_ERROR;
	return fs;
}

/*----------------------------------------------------------------------------*/
/* 5 . Seeking in a file*/
XTVFSSTATUS FSTests_OpenAndSeek(char *filename,XI64* offset,int origin,XI64* result)
{
	XTVFSSTATUS fs;
	xtvfsFile handle;
	/*Look for the file.
		This was a protection that removed to check the fs integrity.
	if(!FileIsExist(filename))
		return -1;
		*/
	if (!(NameToHandle(filename,&handle,XFS_MODE_READ+XFS_MODE_RD_ONLY)==XTVFS_SUCCEED))
		return XTVFS_ERROR;
	fs=XTVFS_Seek(handle,offset,origin,result);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/* 6 . Writing to a file*/
long FSTests_OpenAndWrite(char *filename,long unitsize,long unitsnumber,char *whichBuffer)
{
	long writtennumbytes;
	xtvfsFile handle;
	/*XI64 place64,offset;*/
	long i,j;
	/*long dummy;
	unsigned long place;*/
	char *tempbuf;
	/*XTVFSSTATUS fs;*/
	/*Look for the file.
		This was a protection that removed to check the fs integrity.
	if(!FileIsExist(filename))
		return -1;
		*/
	FileIsOpen(filename,&handle);
	/*if (!(NameToHandle(filename,&handle,XFS_MODE_RDWR|XFS_MODE_CREATE|XFS_MODE_APPEND)==XTVFS_SUCCEED))
		return -1;*/
	/*XI64SetLong(&offset, 0, 0);
	fs=XTVFS_Seek(handle,&offset,1,&place64);
	XI64GetLong(&place64, &dummy, (XULONG*)&place);
	if(fs!=XTVFS_SUCCEED)
			return -1;*/
	tempbuf=whichBuffer;
	if(tempbuf==NULL)tempbuf=statBuff0;
	/*tempbuf=malloc(size);*/
	tempbuf[0]=(char)47;
	for (i=1;i<unitsize;i++)
		tempbuf[i]=(i&0x3f)+48;
	for(j=0;j<unitsnumber;j++)
	{
		writtennumbytes=XTVFS_Write(handle,tempbuf,(int)unitsize,0);
		if(writtennumbytes<unitsize)
		{
			if(writtennumbytes==-1)
				return writtennumbytes;
			else
				return (j*unitsize)+writtennumbytes;
		}
	}
	return unitsnumber*unitsize;
}

/*----------------------------------------------------------------------------*/
/* 7 . Reading from a file*/
unsigned long FSTests_OpenAndRead(char *filename,int numbytes,int numofreads,int compare,char *whichBuffer)
{
	char *file;
	char res_str[255];
	XTVFSSTATUS fs;
	int readnumbytes,i,j;
	unsigned long place;
	xtvfsFile handle;
	XI64 place64,offset;
	long dummy;
	unsigned long sum_of_reads=0;
	/*Look for the file.
		This was a protection that removed to check the fs integrity.
	if(!FileIsExist(filename))
		return -1;
		*/
	/*if (!(NameToHandle(filename,&handle,XFS_MODE_READ+XFS_MODE_RD_ONLY)==XTVFS_SUCCEED))
		return -1;*/
	FileIsOpen(filename,&handle);
	if(compare)
	{
		XI64SetLong(&offset, 0, 0);
		fs=XTVFS_Seek(handle,&offset,1,&place64);
		XI64GetLong(&place64, &dummy, (XULONG*)&place);
		if(fs!=XTVFS_SUCCEED)
			return -1;
	}
	file=whichBuffer;
	if(file==NULL)file=statBuff0;
	/*file=(char*)malloc(numbytes);*/

	for(/*place=0,*/j=0;j<numofreads;j++)
	{
		readnumbytes=XTVFS_Read(handle,file,numbytes);
		sum_of_reads+=readnumbytes;
		/* Comparing:*/
		if(compare)
			for (i=0;i<(readnumbytes);i++)
			{
				place++;
				if((unsigned)file[i]!=(place&0x3f)+48)
				{
					if(file[i]==(char)47)
						place=0;
					else
					{
						sprintf(res_str,"After %d bytes, read : %c instead of : %c.\n",i,(char)file[i],(char)((place&0x3f)+48));
						if(SendMsg2PC(1/*FSTesting*/,255,100/*print data*/,0/*test status*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
							return XTVFS_ERROR;
						return -1;
					}
				}
			}
	}

	return sum_of_reads;
}

/*----------------------------------------------------------------------------*/
/* 8 . Closing opened file*/
XTVFSSTATUS FSTests_CloseFile(char *filename,xtvfsFile *handle)
{
	XTVFSSTATUS fs;
	int flag=0;
	int in;
	for(in=0;in<filescounter;in=in+1)
	{
		if (!flag)
		{
			if(!strcmp(fname_handle[in].filename,filename))
			{
				fs=XTVFS_Close(fname_handle[in].handle);
				if(fs!=XTVFS_SUCCEED)
				{
					if(fs==XTVFS_ERROR)
					{
						fs=XTVFS_GetLastError();
						if(fs!=XTVFS_SUCCEED)
							return fs;
						else
							return XTVFS_ERROR;
					}
					else
						return fs;
				}
				*handle=fname_handle[in].handle;
				flag=1;
			}
		}
		else
		{
			strcpy(fname_handle[in-1].filename,fname_handle[in].filename);
			fname_handle[in-1].handle=fname_handle[in].handle;
		}
	}
	if (flag)
	{
		filescounter-=1;
		return fs;
	}
	return XTVFS_ERROR;
}

/*----------------------------------------------------------------------------*/
/* 9 . Remove directory.*/
XTVFSSTATUS FSTests_Rmdir(char *path)
{
	XTVFSSTATUS fs;
	fs=XTVFS_RmDir(path);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/*10 . Delete file.*/
XTVFSSTATUS FSTests_DelFile(char *filename)
{
	XTVFSSTATUS fs;
	/*xtvfsFile handle;*/
	/*	This was a protection that removed to check the fs integrity.
	if(!FileIsExist(filename))
		return XTVFS_ERROR;*/
	/*  This was a protection that removed to check the fs integrity.
	if (FileIsOpen(filename,&handle))
		FSTests_CloseFile(filename,&handle);*/
	fs=XTVFS_Delete(filename);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/*11 . Rename file.*/
XTVFSSTATUS FSTests_Rename(char *oldfilename,char *newfilename)
{
	XTVFSSTATUS fs;
	/*	This was a protection that removed to check the fs integrity.
	xtvfsFile handle;
	if(!FileIsExist(oldfilename))
		return XTVFS_ERROR;
	if(FileIsExist(newfilename))
		return XTVFS_ERROR;
	if (FileIsOpen(oldfilename,&handle))
		FSTests_CloseFile(oldfilename,&handle);*/
	fs=XTVFS_Rename(oldfilename,newfilename);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/*12 . Set the current working directory*/
XTVFSSTATUS FSTests_SetDirectory(char *path)
{
	XTVFSSTATUS fs;
	fs=XTVFS_setCWD(path);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/*13 . Handle multiple file creation, renaming and removing.
 data file or mpeg file, step 1-4*/
XTVFSSTATUS FSTests_MulCreRenaRem(fileType type, int step)
{
	XTVFSSTATUS fs;
	char res_str[255];
	XI64 offset,place64;
	int i,j,I,reswr,resre;
	char oldfile[50]="file1",newfile[50]="file11";
	char path[50],extpath[50];
	xtvfsFile handle;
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
					if(fs==XTVFS_ERROR)
					{
						fs=XTVFS_GetLastError();
						if(fs!=XTVFS_SUCCEED)
							return fs;
						else
							return XTVFS_ERROR;
					}
					else
						return fs;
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
						if(fs==XTVFS_ERROR)
						{
							fs=XTVFS_GetLastError();
							if(fs!=XTVFS_SUCCEED)
								return fs;
							else
								return XTVFS_ERROR;
						}
						else
							return fs;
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
						if(fs==XTVFS_ERROR)
						{
							fs=XTVFS_GetLastError();
							if(fs!=XTVFS_SUCCEED)
								return fs;
							else
								return XTVFS_ERROR;
						}
						else
							return fs;
					}
				}
			}
			break;
		case 2:
			for (j=1;j<6;j=j+1)
			{
				/*sprintf(path,"%c:\\dir%c",drive,(char)(48+j));
				sprintf(extpath,"%c:\\dir1%c",drive,(char)(48+j));*/
				sprintf(path,"dir%c",(char)(48+j));
				sprintf(extpath,"dir1%c",(char)(48+j));
				fs=XTVFS_Rename(path,extpath);
				if(fs!=XTVFS_SUCCEED)
				{
					if(fs==XTVFS_ERROR)
					{
						fs=XTVFS_GetLastError();
						if(fs!=XTVFS_SUCCEED)
							return fs;
						else
							return XTVFS_ERROR;
					}
					else
						return fs;
				}
				sprintf(extpath,"%c:\\dir1%c\\subdir%c",drive,(char)(48+j),(char)(48+j));
				fs=XTVFS_MkDir(extpath);
				if(fs!=XTVFS_SUCCEED)
				{
					if(fs==XTVFS_ERROR)
					{
						fs=XTVFS_GetLastError();
						if(fs!=XTVFS_SUCCEED)
							return fs;
						else
							return XTVFS_ERROR;
					}
					else
						return fs;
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
					if(fs==XTVFS_ERROR)
					{
						fs=XTVFS_GetLastError();
						if(fs!=XTVFS_SUCCEED)
							return fs;
						else
							return XTVFS_ERROR;
					}
					else
						return fs;
				}
				sprintf(oldfile,"file%c",(char)(48+I));
				fs=FSTests_CreateFile(oldfile,DATA);
				if(fs!=XTVFS_SUCCEED)
					return fs;
				fs=FSTests_CloseFile(oldfile,&handle);
				if(fs!=XTVFS_SUCCEED)
					return fs;
				sprintf(extpath,"%c:\\dir1%c\\subdir%c",drive,(char)(48+j-10),(char)(48+j-10));
				fs=XTVFS_setCWD(extpath);
				if(fs!=XTVFS_SUCCEED)
				{
					if(fs==XTVFS_ERROR)
					{
						fs=XTVFS_GetLastError();
						if(fs!=XTVFS_SUCCEED)
							return fs;
						else
							return XTVFS_ERROR;
					}
					else
						return fs;
				}
				fs=FSTests_CreateFile(oldfile,DATA);
				if(fs!=XTVFS_SUCCEED)
					return fs;
				fs=FSTests_CloseFile(oldfile,&handle);
				if(fs!=XTVFS_SUCCEED)
					return fs;
				sprintf(newfile,"file1%c",(char)(48+I));
				fs=XTVFS_Rename(oldfile,newfile);
				if(fs!=XTVFS_SUCCEED)
				{
					if(fs==XTVFS_ERROR)
					{
						fs=XTVFS_GetLastError();
						if(fs!=XTVFS_SUCCEED)
							return fs;
						else
							return XTVFS_ERROR;
					}
					else
						return fs;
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
					if(fs==XTVFS_ERROR)
					{
						fs=XTVFS_GetLastError();
						if(fs!=XTVFS_SUCCEED)
							return fs;
						else
							return XTVFS_ERROR;
					}
					else
						return fs;
				}
				sprintf(oldfile,"file%c",(char)(48+I));
				fs=XTVFS_Delete(oldfile);
				if(fs!=XTVFS_SUCCEED)
				{
					if(fs==XTVFS_ERROR)
					{
						fs=XTVFS_GetLastError();
						if(fs!=XTVFS_SUCCEED)
							return fs;
						else
							return XTVFS_ERROR;
					}
					else
						return fs;
				}
				sprintf(extpath,"%c:\\dir1%c\\subdir%c",drive,(char)(48+j-10),(char)(48+j-10));
				fs=XTVFS_setCWD(extpath);
				if(fs!=XTVFS_SUCCEED)
				{
					if(fs==XTVFS_ERROR)
					{
						fs=XTVFS_GetLastError();
						if(fs!=XTVFS_SUCCEED)
							return fs;
						else
							return XTVFS_ERROR;
					}
					else
						return fs;
				}
				sprintf(newfile,"file1%c",(char)(48+I));
				FSTests_OpenFile(newfile,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
				reswr=FSTests_OpenAndWrite(newfile,ADATASIZE,1,NULL);
				if (reswr==-1)
					return XTVFS_ERROR;

				XI64SetLong(&offset, 0, 0);
				fs=FSTests_OpenAndSeek(newfile,&offset,XFS_SEEK_MODE_SET,&place64);
				if(fs!=XTVFS_SUCCEED)
						return fs;

				resre=FSTests_OpenAndRead(newfile,ADATASIZE,1,1,NULL);
				if (resre==-1 || resre!=reswr || resre!=ADATASIZE)
					return XTVFS_ERROR;
				fs=FSTests_CloseFile(newfile,&handle);
				if(fs!=XTVFS_SUCCEED)
					return fs;
				I++;
			}
			break;
		default:
			sprintf(res_str,"Step %d is invalid.\n",step);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*print data*/,0/*test status*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
				return XTVFS_ERROR;
		}
		break;
	case MPEG:
		switch (step)
		{
		case 1:/*create*/
			for (j=1;j<6;j=j+1)
			{
				sprintf(path,"%c:\\dir%c",drive,(char)(48+j));
				if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
					return XTVFS_ERROR;
				sprintf(path,"vf%c.str",(char)(48+j));
				if(FSTests_CreateFile(path,MPEG)!=XTVFS_SUCCEED)
					return XTVFS_ERROR;
				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
					return fs;
				sprintf(path,"df%c",(char)(48+j));
				if(FSTests_CreateFile(path,DATA)!=XTVFS_SUCCEED)
					return XTVFS_ERROR;
				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
					return fs;
			}
			break;
		case 2:/*write*/
			for (j=1;j<6;j=j+1)
			{
				sprintf(path,"%c:\\dir%c",drive,(char)(48+j));
				if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
					return XTVFS_ERROR;
				sprintf(path,"vf%c.str",(char)(48+j));
				FSTests_OpenFile(path,&handle,XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE + XFS_MODE_TRUNCATE + XFS_MODE_VFS);
				if(FSTests_MPEGStreamWrite(path,MB500,0,1,statBuff0)!=XTVFS_SUCCEED)
					return XTVFS_ERROR;
				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
					return fs;
				sprintf(path,"df%c",(char)(48+j));
				FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
				if(FSTests_OpenAndWrite(path,ADATASIZE,1,NULL)<0)
					return XTVFS_ERROR;
				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
					return fs;
			}
			break;
		case 3:/*read*/
			for (j=1;j<6;j=j+1)
			{
				sprintf(path,"%c:\\dir%c",drive,(char)(48+j));
				if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
					return XTVFS_ERROR;
				sprintf(path,"vf%c.str",(char)(48+j));
				FSTests_OpenFile(path,&handle,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY);
				XI64SetLong(&offset, 0, 0);
				if(FSTests_MPEGStreamRead(path,&offset,MB500,statBuff0)!=XTVFS_SUCCEED)
					return XTVFS_ERROR;
				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
					return fs;
				sprintf(path,"df%c",(char)(48+j));
				FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
				XI64SetLong(&offset, 0, 0);
				if(FSTests_OpenAndSeek(path,&offset,0,&place64)!=XTVFS_SUCCEED)
					return XTVFS_ERROR;
				if((long)FSTests_OpenAndRead(path,ADATASIZE,1,0,NULL)<0)
					return XTVFS_ERROR;
				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
					return fs;
			}
			break;
		case 4:/*rename...*/
			for (j=1;j<6;j=j+1)
			{
				sprintf(path,"%c:\\dir%c",drive,(char)(48+j));
				if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
					return XTVFS_ERROR;
				sprintf(path,"vf%c.str",(char)(48+j));
				sprintf(extpath,"vf1%c.str",(char)(48+j));
				if(FSTests_Rename(path,extpath)!=XTVFS_SUCCEED)
					return XTVFS_ERROR;
				sprintf(path,"df%c",(char)(48+j));
				FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
				XI64SetLong(&offset, 0, 0);
				if(FSTests_OpenAndSeek(path,&offset,0,&place64)!=XTVFS_SUCCEED)
					return XTVFS_ERROR;
				if((long)FSTests_OpenAndRead(path,ADATASIZE,1,0,NULL)<0)
					return XTVFS_ERROR;
				sprintf(extpath,"df1%c",(char)(48+j));
				/*if(FSTests_CreateFile(extpath,DATA)!=XTVFS_SUCCEED)
					return XTVFS_ERROR;*/
				FSTests_OpenFile(extpath,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
				if(FSTests_OpenAndWrite(extpath,ADATASIZE,1,NULL)<0)
					return XTVFS_ERROR;
				fs=FSTests_CloseFile(path,&handle);
				if(fs!=XTVFS_SUCCEED)
					return fs;
				fs=FSTests_CloseFile(extpath,&handle);
				if(fs!=XTVFS_SUCCEED)
					return fs;
			}
			if(FSTests_SetDirectory("a:\\dir1")!=XTVFS_SUCCEED)
				return XTVFS_ERROR;
			if(FSTests_DelFile("vf11.str")!=XTVFS_SUCCEED)
				return XTVFS_ERROR;
			break;
		}
	}
	return XTVFS_SUCCEED;
}

/*----------------------------------------------------------------------------*/
/*14 . Get directory structure as tree*/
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
	fs=XTVFS_GFirst( &statobj,path);
	if(fs!=XTVFS_SUCCEED)
		return fs;
	do
	{
		if (statobj.filename[0]!='.' || withdots)
		{
			ne++;
			sprintf(res_str,"%15s   %s in : %s\n",statobj.filename,XI64ToChar(&statobj.fsize),ancestordir);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return XTVFS_ERROR;
		}
		fs=XFS_IsDir(statobj.filename,&b_dir);
		if(b_dir==XTRUE && statobj.filename[0]!='.' && sub)
		{
			fs=XTVFS_setCWD(statobj.filename);
			if(fs!=XTVFS_SUCCEED)
				return fs;
			strcpy(tmpancestordir,ancestordir);
			strcpy(ancestordir,statobj.filename);
			fs=FSTests_GetDirStruct("*.*",withdots,sub);			/*recursion*/
			if(fs!=XTVFS_SUCCEED && fs!=XTVFS_ERROR)
				return fs;
			fs=XTVFS_setCWD("..");
			strcpy(ancestordir,tmpancestordir);
			if(fs!=XTVFS_SUCCEED)
				return fs;
		}
	} while((fs=XTVFS_GNext( &statobj))==XTVFS_SUCCEED);
	fs=XTVFS_GDone( &statobj);
	sprintf(res_str,"\n%d entries in path %s.\n",ne,path);
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
		return XTVFS_ERROR;
	return fs;
}

/*----------------------------------------------------------------------------*/
/*15 . Rewriting disk many times*/
XTVFSSTATUS FSTests_FillDisk(long howmanytimes)
{
	XTVFSSTATUS fs=XTVFS_SUCCEED;
	char filename[30];
	XUCHAR res_str[MSG_LEN];
	xtvfsFile handle;
	XTVFSSpaceInfo diskInfo;
	long index,long1;
	unsigned long ulong1;
	int notfull;
	for(index=0;index<howmanytimes;index++)
	{
		notfull=1;
		sprintf(filename,"vf%d.str",(int)index);
		FSTests_CreateFile(filename,MPEG);
		while(notfull)
		{
			fs=FSTests_MPEGStreamWrite(filename,ALLOCATION_UNIT,0,1,statBuff0);
			if(fs==XTVFS_E_NOSPC)
				notfull=0;
			else if(fs!=XTVFS_SUCCEED)
				return fs;
		}
		sprintf((char*)res_str,"Disk was filled %ld time/s.\n",index);
		if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,res_str)!=XTVCOM_SUCCESS)
			return XTVFS_ERROR;
		/*SWaksman 12/23/01*/
		FSTests_CloseFile(filename,&handle);
		if(index<howmanytimes-1)
		{
			fs=FSTests_DelFile(filename);
			if(fs!=XTVFS_SUCCEED)
					return fs;
		}
		else
		{
			fs=XTVFS_DiskFreeSpace("a",&diskInfo);
			if(fs!=XTVFS_SUCCEED)
			{
				if(fs==XTVFS_ERROR)
				{
					fs=XTVFS_GetLastError();
					if(fs!=XTVFS_SUCCEED)
						return fs;
					else
						return XTVFS_ERROR;
				}
				else
					return fs;
			}
			sprintf((char*)res_str,"Disk information for drive %c:\n",drive);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
				return XTVFS_ERROR;
			XI64GetLong(&diskInfo.diskfreespace,&long1,&ulong1);
			sprintf((char*)res_str,"Disk free space (hex)%08lx%08lx (dec)%s\n",long1,(long)ulong1,XI64ToChar(&diskInfo.diskfreespace));
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
				return XTVFS_ERROR;
			XI64GetLong(&diskInfo.disktotalspace,&long1,&ulong1);
			sprintf((char*)res_str,"Disk total space (hex)%08lx%08lx (dec)%s\n",long1,(long)ulong1,XI64ToChar(&diskInfo.disktotalspace));
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
				return XTVFS_ERROR;
		}
	}
	return (XTVFS_SUCCEED);
}

/*----------------------------------------------------------------------------*/
/*16 . Read mpeg file through DMA (to pc)*/
XTVFSSTATUS FSTests_Flush(char *filename , long user_handle)
{
	XTVFSSTATUS fs;
	xtvfsFile handle;
	if(user_handle==10000)
		FileIsOpen(filename,&handle);
	else if(user_handle==20000)
		handle=-1;
	else
		handle=user_handle;
	fs=XTVFS_Flush(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/*17 . Open file already exist*/
XTVFSSTATUS FSTests_OpenFile(char *filename,xtvfsFile *handle,xtvfsMode mode)
{
	XTVFSSTATUS fs;
	XI64 null64;
	if (filescounter==MAXOPENFILES)
		return XTVFS_ERROR;
	XI64SetLong(&null64,0,0);
	fs=XFS_Open(filename,mode,&null64,handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	strcpy(fname_handle[filescounter].filename,filename);
	fname_handle[filescounter].handle=*handle;

	filescounter=filescounter+1;
	return fs;
}

/*----------------------------------------------------------------------------*/
/*18 . Create overloaded amount of files, for error respond checking*/
XTVFSSTATUS FSTests_CreateFiles(long numberoffiles,fileType type,int close)
{
	XTVFSSTATUS fs;
	xtvfsFile handle;
	char filename[20];
	int i;
	for(i=0;i<numberoffiles;i+=1)
	{
		switch (type)
		{
		case DATA:
			sprintf(filename,"d%d",i);
			break;
		case MPEG:
			sprintf(filename,"v%d.str",i);
			break;
		case LOOPING:
			break;
		}
		fs=FSTests_CreateFile(filename,type);
		if(fs!=XTVFS_SUCCEED)
			return fs;
		if(close)
		{
			fs=FSTests_CloseFile(filename,&handle);
			if(fs!=XTVFS_SUCCEED)
				return fs;
		}
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/*19 . Invalid handle treating*/
XTVFSSTATUS FSTests_InvalidHandle(char actiontype,int invalid_handle)
{
	/*int invalid_handle=65000;*/
	char tempbuf[50];
	XTVFSSTATUS fs;
	XI64 place64,offset;
	LBA lba;
	/*XTVFSSTATUS fs;*/
	switch (actiontype)
	{
	case 'w':
		if(0>=(XTVFS_Write(invalid_handle,tempbuf,50,0)))
			return (XTVFS_GetLastError());
		break;
	case 'r':
		if(0>=(XTVFS_Read(invalid_handle,tempbuf,50)))
			return (XTVFS_GetLastError());
		break;
	case 's':
		XI64SetLong(&offset, 0, 0);
		fs=XTVFS_Seek(invalid_handle,&offset,0,&place64);
		if(fs!=XTVFS_SUCCEED)
		{
			if(fs==XTVFS_ERROR)
			{
				fs=XTVFS_GetLastError();
				if(fs!=XTVFS_SUCCEED)
					return fs;
				else
					return XTVFS_ERROR;
			}
			else
				return fs;
		}
		break;
	case 'c':
		fs=XTVFS_Close(invalid_handle);
		if(fs!=XTVFS_SUCCEED)
		{
			if(fs==XTVFS_ERROR)
			{
				fs=XTVFS_GetLastError();
				if(fs!=XTVFS_SUCCEED)
					return fs;
				else
					return XTVFS_ERROR;
			}
			else
				return fs;
		}
		break;
	case 'f':
		XI64SetLong(&offset, 0, 50);
		fs=XTVFS_GetFreeContiguousBlocks (invalid_handle,&offset,&lba,NULL);
		if(fs!=XTVFS_SUCCEED)
		{
			if(fs==XTVFS_ERROR)
			{
				fs=XTVFS_GetLastError();
				if(fs!=XTVFS_SUCCEED)
					return fs;
				else
					return XTVFS_ERROR;
			}
			else
				return fs;
		}
		/*
		fs=XTVFS_GetFreeContiguousBlocks (invalid_handle,50,&lba,NULL);
		return fs;*/
		break;
	default:
		return XTVFS_ERROR;
	}
	return XTVFS_ERROR;
}

/*----------------------------------------------------------------------------*/
/*20 . Get first entry in directory*/
XTVFSSTATUS FSTests_GFirst(xtvfsStatusObject *statobj , char *pattern)
{
	XTVFSSTATUS fs;
	fs=XTVFS_GFirst(statobj,pattern);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/*21 . Get next entry in directory*/
XTVFSSTATUS FSTests_GNext(xtvfsStatusObject *statobj)
{
	XTVFSSTATUS fs;
	fs=XTVFS_GNext(statobj);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/*22 . Free resources of directory status object*/
XTVFSSTATUS FSTests_GDone(xtvfsStatusObject *statobj)
{
	XTVFSSTATUS fs;
	fs=XTVFS_GDone(statobj);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/*23 . Multiple file managing*/
XTVFSSTATUS FSTests_MultipleThreads(int step)
{
	XTVFSSTATUS fs;
	int I;
	int status=0,resfromtask;
	char path[50];
	unsigned long message;
	XULONG result_str[255];
	char *res_str=(char*)result_str;
	if (NDS_OS_CreateSemaphore(&Sem, 0) != NDS_OS_STATUS_OK)
		return(XTVFS_ERROR);
	switch (step)
	{
	case 0:
		if (NDS_OS_CreateProcess("task1",
							 Step0Task1,
							 XTVHARMONIZER_PRIORITY_3,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle1) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		if ((resfromtask=NDS_OS_CreateProcess("task2",
							 Step0Task2,
							 XTVHARMONIZER_PRIORITY_4,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle2)) != NDS_OS_STATUS_OK)
		{

			sprintf(res_str,"task2 status = %d.",resfromtask);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return XTVFS_ERROR;
			status--;
		}
		break;
	case 1:
		if (NDS_OS_CreateProcess("task1",
							 Step1Task1,
							 XTVHARMONIZER_PRIORITY_3,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle1) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		if (NDS_OS_CreateProcess("task2",
							 Step1Task2,
							 XTVHARMONIZER_PRIORITY_4,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle2) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		break;
	case 2:
		if (NDS_OS_CreateProcess("task1",
							 Step2Task1,
							 XTVHARMONIZER_PRIORITY_3,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle1) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		if (NDS_OS_CreateProcess("task2",
							 Step2Task2,
							 XTVHARMONIZER_PRIORITY_4,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle2) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		break;
	case 3:
		if (NDS_OS_CreateProcess("task1",
							 Step3Task1,
							 XTVHARMONIZER_PRIORITY_3,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle1) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		if (NDS_OS_CreateProcess("task2",
							 Step3Task2,
							 XTVHARMONIZER_PRIORITY_4,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle2) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		if (NDS_OS_CreateProcess("task3",
							 Step3Task3,
							 XTVHARMONIZER_PRIORITY_5,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle3) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		break;
	case 4:
		if (NDS_OS_CreateProcess("task1",
							 Step4Task1,
							 XTVHARMONIZER_PRIORITY_3,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle1) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		if (NDS_OS_CreateProcess("task2",
							 Step4Task2,
							 XTVHARMONIZER_PRIORITY_4,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle2) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		if (NDS_OS_CreateProcess("task3",
							 Step4Task3,
							 XTVHARMONIZER_PRIORITY_5,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle3) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		break;
	case 5:
		if (NDS_OS_CreateProcess("task1",
							 Step5Task1,
							 XTVHARMONIZER_PRIORITY_3,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle1) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		if (NDS_OS_CreateProcess("task2",
							 Step5Task2,
							 XTVHARMONIZER_PRIORITY_4,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle2) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		break;
	case 6:
		for(I=1;I<6;I++)
		{
			sprintf(path,"dir%c",(char)(48+I));
			fs=XTVFS_RmDir(path);
			if(fs!=XTVFS_SUCCEED)
			{
				if(fs==XTVFS_ERROR)
				{
					fs=XTVFS_GetLastError();
					if(fs!=XTVFS_SUCCEED)
						return fs;
					else
						return XTVFS_ERROR;
				}
				else
					return fs;
			}
		}
		for(I=1;I<6;I++)
		{
			sprintf(path,"dir5%c",(char)(48+I));
			fs=XTVFS_MkDir(path);
			if(fs!=XTVFS_SUCCEED)
			{
				if(fs==XTVFS_ERROR)
				{
					fs=XTVFS_GetLastError();
					if(fs!=XTVFS_SUCCEED)
						return fs;
					else
						return XTVFS_ERROR;
				}
				else
					return fs;
			}
		}
		if (NDS_OS_CreateProcess("task1",
							 Step6Task1,
							 XTVHARMONIZER_PRIORITY_3,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle1) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		if (NDS_OS_CreateProcess("task2",
							 Step6Task2,
							 XTVHARMONIZER_PRIORITY_4,
							 MULTI_THREADED_TEST_TASK_STACK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(TASK_MSG),
                             &MultiTaskingHandle2) != NDS_OS_STATUS_OK)
		{
			status--;
		}
		break;
	}

	if (NDS_OS_ReleaseSemaphore(Sem) != NDS_OS_STATUS_OK)
	{
		return(XTVFS_ERROR);
	}
	sprintf(res_str,"Finished creating tasks.\n");
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
		return XTVFS_ERROR;
	if(!(NDS_OS_Get_Message  (MultiTaskingHandle1,&message)==NDS_OS_STATUS_OK))
		status--;
	if(!message)
		return(XTVFS_ERROR);
	sprintf(res_str,"Message received from task1.\n");
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
		return XTVFS_ERROR;
	if(!(NDS_OS_Get_Message  (MultiTaskingHandle2,&message)==NDS_OS_STATUS_OK))
		status--;
	if(!message)
		return(XTVFS_ERROR);
	sprintf(res_str,"Message received from task2.\n");
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
		return XTVFS_ERROR;
	if(step==3 || step==4)
	{
		if(!(NDS_OS_Get_Message  (MultiTaskingHandle3,&message)==NDS_OS_STATUS_OK))
			status--;
		if(!message)
			return(XTVFS_ERROR);
	}
	if(status<0)
		return(XTVFS_ERROR);
	return (XTVFS_SUCCEED);
}

/*----------------------------------------------------------------------------*/
/*24 . Check if the file is a directory.*/
XTVFSSTATUS FSTests_IsDir(char *path,Nboolean *b_dir)
{
	XTVFSSTATUS fs;
	fs=XFS_IsDir(path,b_dir);
	return fs;
}

/*----------------------------------------------------------------------------*/
/*25 . Get status of the file attribute*/
XTVFSSTATUS FSTests_Stat(char *filename,XTVFSFileStatus *info)
{
	XTVFSSTATUS fs;
	fs=XTVFS_stat(filename,info);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/*26 . Get LBA of free contiguous blocks for DMA write operation.*/
XTVFSSTATUS FSTests_GetFreeBlocks(char *filename,XI64* numblocks,LBA *lba)
{
	LBA tmplba;
	xtvfsFile handle;
	XTVFSSTATUS fs;
	fs=NameToHandle(filename,&handle,XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE + XFS_MODE_APPEND + XFS_MODE_VFS);
	if (fs!=XTVFS_SUCCEED)
		return fs;
	fs=XTVFS_GetFreeContiguousBlocks (handle,numblocks,&tmplba,NULL);
	*lba=tmplba;
	return fs;
}

/*----------------------------------------------------------------------------*/
/*27 . Get LBA of allocated blocks for DMA read operation.*/
XTVFSSTATUS FSTests_GetAllocatedBlocks(char *filename,XI64* offset,XI64 *numblocks,LBA *lba)
{
	xtvfsFile handle;
	XTVFSSTATUS fs;
	fs=NameToHandle(filename,&handle,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY);
	if (fs!=XTVFS_SUCCEED)
		return fs;
	fs=XTVFS_GetContiguousAllocatedBlocks(handle,offset,numblocks,lba,NULL);
	return fs;
}

/*----------------------------------------------------------------------------*/
/*28 . Allocate space for mpeg recording and check the allocation by comparing.*/
XTVFSSTATUS FSTests_AllocationTest(char *filename,int numofallocations,XI64* sizeofblock,long *allocated)
{
	xtvfsFile handle;
	XTVFSSTATUS fs;
	LBA *lbabuffer;
	int nospace=0;
	long l,stam=0;
	LBA lba;
	XI64 numblocks,sum,long_rep,file_original_size,null64;
	XULONG result_str[MSG_LEN];
	char *res_str=(char*)result_str;
	xtvfsStatusObject statobj;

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
			if(fs==XTVFS_ERROR)
			{
				fs=XTVFS_GetLastError();
				if(fs!=XTVFS_SUCCEED)
					return fs;
				else
					return XTVFS_ERROR;
			}
			else
				return fs;
		}
	}
	else
	{
		XI64Set(&file_original_size,&null64);
		fs=XFS_Open(filename,XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE + XFS_MODE_TRUNCATE + XFS_MODE_VFS,&null64,&handle);
		if(fs!=XTVFS_SUCCEED)
		{
			if(fs==XTVFS_ERROR)
			{
				fs=XTVFS_GetLastError();
				if(fs!=XTVFS_SUCCEED)
					return fs;
				else
					return XTVFS_ERROR;
			}
			else
				return fs;
		}
	}
	lbabuffer=(LBA*)malloc(numofallocations);
	if(lbabuffer==NULL)
		return XTVFS_ERROR;
	for(l=0;l<numofallocations || nospace;l+=1)
	{
		fs=XTVFS_GetFreeContiguousBlocks (handle,sizeofblock,&lba,NULL);
		if (fs==XTVFS_E_NOSPC)
			nospace=1;
		else if (fs!=XTVFS_SUCCEED)
			return fs;
		else
			lbabuffer[l]=lba;
	}
	fs=XTVFS_Close(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}

	*allocated=l;

	fs=XFS_Open(filename,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY,&null64,&handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}

	for(l=0;l<*allocated;l+=1)
	{
		XI64Set(&numblocks,sizeofblock);/*        \      */
		XI64SetLong(&long_rep, stam, l);/*          \    */
		XI64Mul(&sum, &long_rep, sizeofblock);/*      Calculating the offset from the start of the file. */
		XI64Add(&sum, &sum,&file_original_size);/*      /    */
		fs=XTVFS_GetContiguousAllocatedBlocks (handle,&sum,&numblocks,&lba,NULL);
		if(fs!=XTVFS_SUCCEED)
			return fs;
		if(XI64Equal(&numblocks, sizeofblock)==XFALSE)
		{
			sprintf(res_str,"Numblocks at allocation :%ld is just %s.\n",l,XI64ToChar(&numblocks));
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return XTVFS_ERROR;
		}
		else
		{
			sprintf(res_str,"LBA at allocation :%ld is %ld.\n",l,lba);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return XTVFS_ERROR;
		}
		if(lba!=lbabuffer[l])
		{
			sprintf(res_str,"LBA at allocation :%ld is %ld instead of %ld.\n",l,lba,lbabuffer[l]);
			if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
				return XTVFS_ERROR;
			return(XTVFS_ERROR);
		}
	}


	free(lbabuffer);
	fs=XTVFS_Close(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}

	return fs;
}

/*static XUCHAR res_str[MSG_LEN];*/

/*----------------------------------------------------------------------------*/
/*29 . Simulate MPEG stream writing.*/
XTVFSSTATUS FSTests_MPEGStreamWrite(char *filename,unsigned long usr_blocksize,int sleeptime,int numofwritings,char *whichBuffer)
{
	xtvfsFile handle;
	int i;
	char *block;
	XTVFSSTATUS fs;
	unsigned long blocksize;
	unsigned long numofpackets;
	unsigned long l,b,pindex;
	LBA lba;
	long hfilesize,long1;
	unsigned long lfilesize;/*,ulong1;*/
	XUCHAR res_str[MSG_LEN];

	XI64 alloc_unit_64,file_original_size64,null64/*,blocksize64,numofwritings64*/,sum_file_size64,blocksize_module64,numofpackets64,buffermaxsize64;
	/*xtvfsStatusObject statobj;*/
	XTVFSFileStatus info;
	/*XTVFSSpaceInfo diskInfo;*/
	int delay=NDS_OS_Time_Tick_Per_Sec();

	blocksize=(usr_blocksize/LBA_SIZE)*LBA_SIZE; /*set blocksize to 512 multiple.*/

	block=whichBuffer;
	if(block==NULL)block=statBuff0;
	block=(char*)((((unsigned long)block+0x10)/0x10)*0x10);

	/*block=malloc(BUFFERMAXSIZE);*/

	memset(block,'*',BUFFERMAXSIZE);
	for(l=0;l<BUFFERMAXSIZE;l+=188)
		block[l]=0x47;
	memcpy(block,"xharm",5);
	XI64SetLong(&null64,0,0);

	fs=XTVFS_stat(filename,&info);   /* XTVFS_GFirst(&statobj,filename);*/
	if(fs==XTVFS_SUCCEED)
	{
		XI64Set(&file_original_size64,&info.st_size);
	FileIsOpen(filename,&handle);
	/*		FSTests_CloseFile(filename,&handle);
		fs=XFS_Open(filename,XFS_MODE_RDWR+XFS_MODE_WRITE + XFS_MODE_APPEND + XFS_MODE_VFS,&null64,&handle);
		if(fs==XTVFS_ERROR)
			return (XTVFS_GetLastError());*/
	}
	else
	{
		XI64Set(&file_original_size64,&null64);
		/*fs=XFS_Open(filename,XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE + XFS_MODE_APPEND + XFS_MODE_VFS,&null64,&handle);
		if(fs==XTVFS_ERROR)
			return (XTVFS_GetLastError());*/
	}
	/*SWaksman 12/23/01*/
	XI64SetLong(&buffermaxsize64,0,BUFFERMAXSIZE);
	XI64Div(&numofpackets64,&file_original_size64,&buffermaxsize64);
	XI64GetLong(&file_original_size64, (XLONG*)&hfilesize,(XULONG*) &lfilesize);
	XI64GetLong(&numofpackets64, (XLONG*)&long1,(XULONG*) &numofpackets);

	/*numofpackets=lfilesize/BUFFERMAXSIZE;*/  /*PACKET;*/
	sprintf((char*)res_str,"hfilesize=%ld, lfilesize=%lu, numofpackets=%ld\n",hfilesize,lfilesize,numofpackets);
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,res_str)!=XTVCOM_SUCCESS)
			return XTVFS_ERROR;
	pindex=lfilesize%CHUNK;
/*	fs=NameToHandle(filename,&handle,0);
	if (fs!=XTVFS_SUCCEED)
		return fs;*/

	XI64SetLong(&alloc_unit_64, 0,ALLOCATION_UNIT);


	/*sprintf((char*)res_str,"Start write operation, parameters:\n");
	if(SendMsg2PC(1,255,100,0,res_str)!=XTVCOM_SUCCESS)
			return XTVFS_ERROR;
	sprintf((char*)res_str,"blocksize=%ld, sleep time=%d, numofwrites=%d.\n",blocksize,sleeptime,numofwritings);
	if(SendMsg2PC(1,255,100,0,res_str)!=XTVCOM_SUCCESS)
			return XTVFS_ERROR;
	*/



	for (i=0;i<numofwritings;i++)
	{
		/*numofpackets=0;*/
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
					sprintf((char*)res_str,"Returned status from XTVFS_GetFreeContiguousBlocks %ud !!!\n",fs);
					if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,res_str)!=XTVCOM_SUCCESS)
						return XTVFS_ERROR;
					/*SWaksman 12/20/01*/
					return fs;
					/*if(XTVFS_DiskFreeSpace("a",&diskInfo)==XTVFS_SUCCEED)
					{
						XI64GetLong(&diskInfo.diskfreespace,&long1,&ulong1);
						if(long1==0 && ulong1<ALLOCATION_UNIT)		*no space*
						{
							sprintf((char*)res_str,"Free bytes in disk just %ld , disk full!!!\n",ulong1);
							if(SendMsg2PC(1,255,100,0,res_str)!=XTVCOM_SUCCESS)
								return XTVFS_ERROR;
							return (FSTESTSFULL);
						}
						else
						{
							sprintf((char*)res_str,"Free bytes in disk hi=%ld lo=%ld !!!\n",long1,ulong1);
							if(SendMsg2PC(1,255,100,0,res_str)!=XTVCOM_SUCCESS)
								return XTVFS_ERROR;
						}
					}
					else
						return fs;
						*/
				}
			/*	sprintf((char*)res_str,"WRITE:file: %s lba: %ld, start byte number: %ld of %d writes.\n",filename,lba,l,i);
				if(SendMsg2PC(1,255,100,0,res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;*/
			}
			/*if(b>=BUFFERMAXSIZE)
				b=0;*/
			block[/*b+*/8]=(char)((numofpackets&0xff000000)>>24);
			block[/*b+*/9]=(char)((numofpackets&0x00ff0000)>>16);
			block[/*b+*/10]=(char)((numofpackets&0x0000ff00)>>8);
			block[/*b+*/11]=(char)(numofpackets&0x000000ff);
			/*b+=CHUNK;*/ /*PACKET;*/
			l+=BUFFERMAXSIZE;/*CHUNK;*/ /*PACKET;*/
			numofpackets++;
			if(/* !(l%CHUNK) && */l<=blocksize)/*full chunk*/
			{
				StreamWriting(block,lba,BUFFERMAXSIZE);
				lba+=LBA_INC;
				/*fs=StreamWriting(&block[b-(CHUNK-pindex)],lba,(CHUNK-pindex));
				if(fs!=XTVFS_SUCCEED)
					return fs;
				lba+=(CHUNK-pindex)/LBA_SIZE;
				pindex=0;*/
			}
		}/*end of one blocksize*/
		if((unsigned long)((unsigned long)blocksize%(unsigned long)BUFFERMAXSIZE)/*CHUNK*/ )/*partly full chunk*/
		{
	/*		XI64SetLong(&alloc_unit_64, 0,((blocksize%CHUNK)-pindex));
			fs=XTVFS_GetFreeContiguousBlocks (handle,&alloc_unit_64,&lba,NULL);
			if(fs!=XTVFS_SUCCEED)
				return fs;
			if(lba==0)				*no space*
				return (FSTESTSFULL);*/
			fs=(unsigned short)StreamWriting(&block[0/*b-((blocksize%CHUNK)-pindex)*/],lba,blocksize%BUFFERMAXSIZE/*((blocksize%CHUNK)-pindex)*/);
			if(fs!=XTVFS_SUCCEED)
					return fs;
		}/*end of one blocksize*/
		if (sleeptime>0)
			NDS_OS_Time_Delay (sleeptime*delay);
		if(i==0)
		{
			fs=NameToHandle(filename,&handle,XFS_MODE_RDWR+XFS_MODE_WRITE + XFS_MODE_APPEND + XFS_MODE_VFS);
			if (fs!=XTVFS_SUCCEED)
				return fs;
		}
		fs=XTVFS_Flush(handle);
		if(fs!=XTVFS_SUCCEED)
		{
			if(fs==XTVFS_ERROR)
			{
				fs=XTVFS_GetLastError();
				if(fs!=XTVFS_SUCCEED)
					return fs;
				else
					return XTVFS_ERROR;
			}
			else
				return fs;
		}
		fs=XTVFS_stat(filename,&info);
		if(fs!=XTVFS_SUCCEED)
		{
			if(fs==XTVFS_ERROR)
			{
				fs=XTVFS_GetLastError();
				if(fs!=XTVFS_SUCCEED)
					return fs;
				else
					return XTVFS_ERROR;
			}
			else
				return fs;
		}
		if(blocksize%ALLOCATION_UNIT)
			XI64SetLong(&blocksize_module64,0,(ALLOCATION_UNIT-(blocksize%ALLOCATION_UNIT)));
		else
			XI64SetLong(&blocksize_module64,0,0);
		XI64Sub(&sum_file_size64,&info.st_size,&blocksize_module64);
		fs=XTVFS_SetSize(handle,&sum_file_size64);
		if(fs!=XTVFS_SUCCEED)
		{
			if(fs==XTVFS_ERROR)
			{
				fs=XTVFS_GetLastError();
				if(fs!=XTVFS_SUCCEED)
					return fs;
				else
					return XTVFS_ERROR;
			}
			else
				return fs;
		}
	}/* end of num of writings*/




	/*XI64SetLong(&blocksize64,0,blocksize);
	XI64SetLong(&numofwritings64,0,numofwritings);
	XI64Mul(&sum_file_size64,&numofwritings64,&blocksize64);
	XI64Add(&sum_file_size64,&sum_file_size64,&file_original_size64);
	XTVFS_SetSize(handle,&sum_file_size64);
	fs=XTVFS_Close(handle);
	*/
	return fs;
}

/*----------------------------------------------------------------------------*/
/*30 . Check the simulating of the MPEG stream recording by simulating of playing it.*/
XTVFSSTATUS FSTests_MPEGStreamRead(char *filename,XI64* offset,unsigned long usr_blocksize,char *whichBuffer)
{
	xtvfsFile handle;
	char *block,tmpstr[10];
	XTVFSSTATUS fs;
	unsigned long blocksize;
	unsigned long numofpackets;
	unsigned long l,b,pindex;
	unsigned long numblocks;
	unsigned long loffset,ulong1;
	long dummy,hoffset;
	XUCHAR res_str[MSG_LEN];
	XI64 alloc_unit_64,offset64/*,numblocks64*/,sum64,file_original_size64,null64;
	/*XULONG result_str[255];
	char *res_str=(char*)result_str;*/
	LBA lba;
	/*xtvfsStatusObject statobj;*/
	XTVFSFileStatus info;
	/*fs=NameToHandle(filename,&handle,0);
	block=malloc(BUFFERMAXSIZE);
	if (fs!=XTVFS_SUCCEED)
		return fs;*/
	blocksize=(usr_blocksize/LBA_SIZE)*LBA_SIZE; /*set blocksize to 512 multiple.*/

	XI64SetLong(&null64,0,0);

	block=whichBuffer;
	if(block==NULL)block=statBuff0;

	XI64GetLong(offset, (XLONG*)&hoffset,(XULONG*) &loffset);
	numofpackets=loffset/BUFFERMAXSIZE;	/*PACKET;*/
	pindex=loffset%PACKET;

	fs=XTVFS_stat(filename,&info);   /*fs=XTVFS_GFirst(&statobj,filename);*/
	if(fs==XTVFS_SUCCEED)
	{
		XI64Set(&file_original_size64,&info.st_size);
		FileIsOpen(filename,&handle);
			/*FSTests_CloseFile(filename,&handle);
		fs=XFS_Open(filename,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY,&null64,&handle);
		if(fs==XTVFS_ERROR)
			return (XTVFS_GetLastError());*/
		if(!blocksize)
		{
			XI64Sub(&sum64,&info.st_size,offset);
			XI64GetLong(&sum64,&dummy, &blocksize);
		}
	}
	/*else
	{
		XI64Set(&file_original_size64,&null64);
		fs=XFS_Open(filename,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY,&null64,&handle);
		if(fs==XTVFS_ERROR)
			return (XTVFS_GetLastError());
	}*/

	XI64SetLong(&alloc_unit_64, 0,ALLOCATION_UNIT);


	sprintf((char*)res_str,"Starting read operation. Parameters:\n");
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
			return XTVFS_ERROR;
	sprintf((char*)res_str,"Offset hi=%ld lo=%ld  blocksize=%ld  handle=%d\n",hoffset,loffset,blocksize,handle);
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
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
						if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
							return XTVFS_ERROR;
						return (FSTESTSFULL);
					}
				}
				else
				{
					sprintf((char*)res_str,"Status after XTVFS_GetContiguousAllocatedBlocks is: %ud lba=%ld.\n",fs,lba);
					if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
						return XTVFS_ERROR;
					return fs;
				}
			}
			XI64GetLong(&alloc_unit_64,(XLONG*)&dummy,(XULONG*) &numblocks);
			if((blocksize-l)>=ALLOCATION_UNIT && numblocks<ALLOCATION_UNIT)  /*The file has finished before we got to blocksize.*/
			{
				sprintf((char*)res_str,"Allocated only %ld bytes (instead of %d)\n",numblocks,ALLOCATION_UNIT);
				if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				/*blocksize-=(ALLOCATION_UNIT-numblocks); ????? */
			}
			else if((blocksize-l)<ALLOCATION_UNIT && numblocks<(blocksize-l))
			{
				sprintf((char*)res_str,"Allocated only %ld bytes (instead of %d)\n",numblocks,(blocksize-l));
				if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				blocksize-=(ALLOCATION_UNIT-numblocks);
			}
			else /* everything is ok*/
			{
				XI64GetLong(&sum64,(XLONG*)&dummy,(XULONG*) &ulong1);
				sprintf((char*)res_str,"READ:file: %s, index: %ld, %ld bytes allocated, lba: %ld,offset:hi: %ld lo: %ld.\n",filename,b++,numblocks,lba,dummy,ulong1);
				if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
			}
		}
	/*	if(!(l%CHUNK))      *full chunk*
		{
		*	numblocks=CHUNK;
			XI64SetLong(&numblocks64, 0, numblocks);


			XI64GetLong(&numblocks64,(XLONG*)&dummy,(XULONG*) &numblocks);
			if(numblocks!=CHUNK)
			{

			}*
			if(b==BUFFERMAXSIZE)
				b=0;*/
			if(blocksize-l<BUFFERMAXSIZE)
				fs=(unsigned short)StreamReading(block,lba,blocksize-l /*CHUNK*/);
			else
				fs=(unsigned short)StreamReading(block,lba,BUFFERMAXSIZE /*CHUNK*/);
			if(fs!=XTVFS_SUCCEED)
				return fs;
			lba+=LBA_INC;	/*CHUNK/LBA_SIZE;*/
			if(memcmp(block,"xharm",5))
			{
				sprintf((char*)res_str,"Header is %s instead of %s.\n",strncpy(tmpstr,block,4),"xharm");
				if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				return (XTVFS_ERROR);
			}
			if(block[8]!=(char)((numofpackets&0xff000000)>>24))
			{
				sprintf((char*)res_str,"First block character is : %d instead of %d after %ld bytes.\n",(int)block[8],(int)((numofpackets&0xff000000)>>24),l);
				if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				return (XTVFS_ERROR);
			}
			if(block[9]!=(char)((numofpackets&0x00ff0000)>>16))
			{
				sprintf((char*)res_str,"Second packet char is : %d instead of %d after %ld bytes.\n",(int)block[9],(int)((numofpackets&0x00ff0000)>>16),l);
				if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				return (XTVFS_ERROR);
			}
			if(block[10]!=(char)((numofpackets&0x0000ff00)>>8))
			{
				sprintf((char*)res_str,"Third packet char is : %d instead of %d after %ld bytes.\n",(int)block[10],(int)((numofpackets&0x0000ff00)>>8),l);
				if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				return (XTVFS_ERROR);
			}
			if(block[11]!=(char)(numofpackets&0x000000ff))
			{
				sprintf((char*)res_str,"Fourth packet char is : %d instead of %d after %ld bytes.\n",(int)block[11],(int)(numofpackets&0x000000ff)/*(numofpackets>>12)&0x000000ff*/,l);
				if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				return (XTVFS_ERROR);
			}
			numofpackets++;


	/*	}
		switch (pindex)
		{
		case 0:
			if(block[b]!=0x47)
			{
				sprintf((char*)res_str,"Header is : %c instead of %c.\n",block[b],0x47);
				if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				return (XTVFS_ERROR);
			}
			break;
		case 8:
			if(block[b]!=(char)(numofpackets&0x000000ff))
			{
				sprintf((char*)res_str,"First packet char is : %c instead of %c.\n",block[b],(char)numofpackets&0x000000ff);
				if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				return (XTVFS_ERROR);
			}
			break;
		case 9:
			if(block[b]!=(char)((numofpackets&0x0000ff00)>>8))
			{
				sprintf((char*)res_str,"Second packet char is : %c instead of %c.\n",block[b],(char)(numofpackets>>4)&0x000000ff);
				if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				return (XTVFS_ERROR);
			}
			break;
		case 10:
			if(block[b]!=(char)((numofpackets&0x00ff0000)>>16))
			{
				sprintf((char*)res_str,"Third packet char is : %c instead of %c.\n",block[b],(char)(numofpackets>>8)&0x000000ff);
				if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				return (XTVFS_ERROR);
			}
			break;
		case 11:
			if(block[b]!=(char)((numofpackets&0xff000000)>>24))
			{
				sprintf((char*)res_str,"Fourth packet char is : %c instead of %c.\n",block[b],(char)(numofpackets>>12)&0x000000ff);
				if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				return (XTVFS_ERROR);
			}
			break;
		default:
			if(block[b]!='*')
			{
				sprintf((char*)res_str,"Default char is : %c instead of '*'.\n",block[b]);
				if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
					return XTVFS_ERROR;
				return (XTVFS_ERROR);
			}
			break;
		}
		pindex+=1;
		if(pindex==PACKET)
		{
			numofpackets+=1;
		}
		b+=1;*/
	}
	return fs;
}


/*----------------------------------------------------------------------------*/
/*32 . Returns disk information.*/
XTVFSSTATUS FSTests_DiskInfo(char* drive , XTVFSSpaceInfo *diskInfo )
{
	XTVFSSTATUS fs;
	fs=XTVFS_DiskFreeSpace(drive,diskInfo);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
/*35 . Returns last error.*/
XTVFSSTATUS FSTests_GetLastError(void)
{
	XTVFSSTATUS fs;
	char result_str[MSG_LEN];
	fs=XTVFS_GetLastError();
	sprintf(result_str,"GetLastError returned status: %d.",fs);
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,1/*synchronize*/,(XUCHAR*)result_str)!=XTVCOM_SUCCESS)
		return X_ERROR;
	return X_OK;
}


/*----------------------------------------------------------------------------*/
/*36 . Chop head of file into a new file (for RB usage).*/
XTVFSSTATUS FSTests_FileDivide(char *filename, XULONG size, char *newFileName)
{	
#ifdef RB_FS
	xtvfsFile handle;
	XTVFSSTATUS fs;
	fs=NameToHandle(filename,&handle,XFS_MODE_LOOPING + XFS_MODE_VFS + XFS_MODE_RDWR);
	if (fs!=XTVFS_SUCCEED)
		return fs;
	fs = XTVFS_FileDivide(					/* cut head of the file and save it to the new file */
				handle,			/* in. handle of file to be devided */ 
				size,			/* in, size of head of the file to be written to new file */
				newFileName		/* in, the name of the new file, where to write the head of the file */	
				);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
#else
	XUCHAR res_str[255];
	strcpy((char*)res_str,"File divide is not supported in this FSTests library no definition of RB_FS.");
	if(SendMsg2PC(1/*FSTesting*/,255,100/*log*/,0/*synchronize*/,res_str)!=XTVCOM_SUCCESS)
			return XTVFS_ERROR;
	return XTVFS_ERROR;
#endif /* RB_FS */

}



/*---------------------------------------------------------------------------------------
								Internal Functions
  ---------------------------------------------------------------------------------------*/

XTVFSSTATUS FormDisk1(void)
{
	xtvfsFile handle;
	/*char path[5];*/
	XI64 null64;
	XTVFSSTATUS fs;
	xtvfsMode mode=XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS;
	/*sprintf(path,"%c:",drive);
	fs=XTVFS_Format(path);
	if(fs==XTVFS_ERROR)	return (XTVFS_GetLastError());*/
	fs=XTVFS_MkDir("L1_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("L1_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_MkDir("L2_a_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("L2_a_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_MkDir("L3_a_a_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_MkDir("L3_a_a_b");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("..\\");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("..\\");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	/*fs=XTVFS_setCWD("..");
	if(fs==XTVFS_ERROR)	return (XTVFS_GetLastError());*/
	fs=XTVFS_MkDir("L1_b");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("L1_b");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_MkDir("L2_b_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("L2_b_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_MkDir("L3_b_a_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("..\\");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_MkDir("L2_b_b");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("L2_b_b");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_MkDir("L3_b_b_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_MkDir("L3_b_b_b");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("..\\L2_b_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	/*fs=XTVFS_setCWD("L2_b_a");
	if(fs==XTVFS_ERROR)	return (XTVFS_GetLastError());*/
	XI64SetLong(&null64,0,0);
	fs=XFS_Open("File1",mode,&null64,&handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_Close(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("L3_b_a_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	XI64SetLong(&null64,0,0);
	fs=XFS_Open("File2",mode,&null64,&handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_Close(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("..\\..\\L2_b_b\\L3_b_b_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	/*fs=XTVFS_setCWD("..");
	if(fs==XTVFS_ERROR)	return (XTVFS_GetLastError());
	fs=XTVFS_setCWD("L2_b_b");
	if(fs==XTVFS_ERROR)	return (XTVFS_GetLastError());
	fs=XTVFS_setCWD("L3_b_b_a");
	if(fs==XTVFS_ERROR)	return (XTVFS_GetLastError());*/
	XI64SetLong(&null64,0,0);
	fs=XFS_Open("File3",mode,&null64,&handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_Close(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("..\\..\\..\\L1_a\\L2_a_a");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	/*fs=XTVFS_setCWD("..");
	if(fs==XTVFS_ERROR)	return (XTVFS_GetLastError());
	fs=XTVFS_setCWD("..");
	if(fs==XTVFS_ERROR)	return (XTVFS_GetLastError());
	fs=XTVFS_setCWD("L1_a");
	if(fs==XTVFS_ERROR)	return (XTVFS_GetLastError());
	fs=XTVFS_setCWD("L2_a_a");
	if(fs==XTVFS_ERROR)	return (XTVFS_GetLastError());*/
	XI64SetLong(&null64,0,0);
	fs=XFS_Open("File4",mode,&null64,&handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_Close(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	fs=XTVFS_setCWD("a:\\");
	if(fs!=XTVFS_SUCCEED)
	{
		if(fs==XTVFS_ERROR)
		{
			fs=XTVFS_GetLastError();
			if(fs!=XTVFS_SUCCEED)
				return fs;
			else
				return XTVFS_ERROR;
		}
		else
			return fs;
	}
	return fs;
}

/*----------------------------------------------------------------------------*/
XTVFSSTATUS FormDisk2(void)
{
	XTVFSSTATUS fs;
	int i;
	char path[15];
	/*sprintf(path,"%c:",drive);
	fs=XTVFS_Format(path);
	if(fs==XTVFS_ERROR)	return (XTVFS_GetLastError());*/
	for (i=1;i<6;i=i+1)
	{
		sprintf(path,"dir%c",(char)(48+i));
		fs=XTVFS_MkDir(path);
		if(fs!=XTVFS_SUCCEED)
		{
			if(fs==XTVFS_ERROR)
			{
				fs=XTVFS_GetLastError();
				if(fs!=XTVFS_SUCCEED)
					return fs;
				else
					return XTVFS_ERROR;
			}
			else
				return fs;
		}
	}
	return fs;
}

/*void FormFile(char *fileformat,int *size,char *tempbuf)
{
	int i;
	char *formatPtr=&fileformat[5];
	int numberofunits=atoi(formatPtr);
	switch (fileformat[1])
	{
	case 'D':
		switch (fileformat[0])
		{
		case 'A':
			*size=numberofunits*ADATASIZE;
			* tempbuf=malloc(*size); *
			for (i=0;i<*size;i=i+1)
				tempbuf[i]=(char)(i%74+48);
			break;
		case 'B':
			*size=numberofunits*BDATASIZE;
			* tempbuf=malloc(*size); *
			for (i=0;i<*size;i=i+1)
				tempbuf[i]=(char)(i%74+48);
			break;
		}
		break;
	case 'M':						* To be implemented *
		switch (fileformat[0])
		{
		}
		break;
	}
	return tempbuf;
}*/



/*----------------------------------------------------------------------------*/
/*Used only by read & write*/
XTVFSSTATUS NameToHandle(char *filename,xtvfsFile *handle,xtvfsMode mode)
{
	XTVFSFileStatus info;
	/*xtvfsMode mode;*/
	XTVFSSTATUS fs;
	/*Checks if  the file is already open.*/
	if (FileIsOpen(filename,handle))
	{
		fs=XTVFS_stat(filename,&info);
		if(fs!=XTVFS_SUCCEED)
		{
			if(fs==XTVFS_ERROR)
			{
				fs=XTVFS_GetLastError();
				if(fs!=XTVFS_SUCCEED)
					return fs;
				else
					return XTVFS_ERROR;
			}
			else
				return fs;
		}
	/*	if(!(info.st_mode&XFS_MODE_RDWR) || !(info.st_mode&XFS_MODE_WRITE))
			FSTests_CloseFile(filename,&handle);		Need to close for reopening at r/w mode.
		else*/
		return XTVFS_SUCCEED;
	}
	/*mode=XFS_MODE_RDWR+XFS_MODE_WRITE;*/
	fs=FSTests_OpenFile(filename,handle,mode);
	return fs;

}

/*----------------------------------------------------------------------------*/
int FileIsOpen(char *filename,xtvfsFile *handle)
{
	int in;
	for(in=0;in<filescounter;in=in+1)
		if(!strcmp(fname_handle[in].filename,filename))
		{
			*handle=fname_handle[in].handle;
			return 1;
		}
	return 0;
}

/*----------------------------------------------------------------------------*/
int FileIsExist(char *filename)
{
	xtvfsStatusObject statobj;
	char pattern[3]=".";

	if (!(XTVFS_GFirst(&statobj,pattern)==XTVFS_SUCCEED))
		return 0;
	do
	{
		if(!strcmp(statobj.filename,filename))
			return 1;
	}
	while(XTVFS_GNext(&statobj)==XTVFS_SUCCEED);
	XTVFS_GDone(&statobj);
	return 0;
}

void PrintFSTestsVer(void)
{
	XHARMDBG(("XHARMONIZER-"MODULE_NAME":>> %s\n",helloString));
}


/*-------------------------------------------------------------------------------------
 **************************************************************************************
 **************************  Multi Tasking Procedures  ********************************
 **************************************************************************************
 -------------------------------------------------------------------------------------*/


static void Step0Task1(void				   *dummy)
{
	/*char res_str[100];*/
	int creationComplete;
/*	int delay=NDS_OS_Time_Tick_Per_Sec();*/
	xtvfsFile handle;
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;

	if(FSTests_SetDirectory("a:\\dir1")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile("vf1.str",MPEG)!=XTVFS_SUCCEED)
		goto returnError;
	/*sprintf(res_str,"Start record MPEG.\n");
	if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
		goto returnError;*/
	/*NDS_OS_Time_Delay (30*delay);*/
	if(FSTests_MPEGStreamWrite("vf1.str",GB1,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CloseFile("vf1.str",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	/*sprintf(res_str,"Finish writing MPEG file.\n");
	if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
		goto returnError;*/
	NDS_OS_Send_Message (MultiTaskingHandle1,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle1,0);
}

static void Step0Task2(void				   *dummy)
{
	char res_str[100];
	int creationComplete;
	xtvfsFile handle;
	int i;
	int delay=NDS_OS_Time_Tick_Per_Sec();
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	NDS_OS_Time_Delay (10*delay);
	if(FSTests_SetDirectory("a:\\dir2")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile("df1",DATA)!=XTVFS_SUCCEED)
		goto returnError;
	/*sprintf(res_str,"I've just created the data file for you.\n");
	if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
		goto returnError;*/

	/*sprintf(res_str,"Start writing to disk.\n");
	if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
		goto returnError;*/
	for(i=0;i<100;i++)
	{
		NDS_OS_Time_Delay (5*delay);
		if(FSTests_OpenAndWrite("df1",ADATASIZE,1,statBuff1)<0)
			goto returnError;
		sprintf(res_str,"%d bytes were written into file a:\\dir2\\df1 index=%d.\n",ADATASIZE,i);
		if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
			goto returnError;
	}
	if(FSTests_CloseFile("df1",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	/*sprintf(res_str,"Writing has finished.\n");
	if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
		goto returnError;*/
	NDS_OS_Send_Message (MultiTaskingHandle2,1);
	/*sprintf(res_str,"Task is over.\n");
	if(SendMsg2PC(1,255,100,0,(XUCHAR*)res_str)!=XTVCOM_SUCCESS)
		goto returnError;*/
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle2,0);
}

static void Step1Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("a:\\dir1")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile("vf2.str",MPEG)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_MPEGStreamWrite("vf2.str",GB1,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CloseFile("vf2.str",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle1,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle1,0);
}

static void Step1Task2(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
	int delay=NDS_OS_Time_Tick_Per_Sec();
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	NDS_OS_Time_Delay (10*delay);
	if(FSTests_SetDirectory("a:\\dir1")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile("vf3.str",MPEG)!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Time_Delay (5*delay);
	if(FSTests_MPEGStreamWrite("vf3.str",GB1,0,1,statBuff1)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CloseFile("vf3.str",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle2,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle2,0);
}

static void Step2Task1(void				   *dummy)
{
	int i;
	xtvfsFile handle;
	int creationComplete;
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("a:\\dir2")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile("df2",DATA)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<10000;i++)
		if(FSTests_OpenAndWrite("df2",ADATASIZE,1,statBuff0)<0)
			goto returnError;
	if(FSTests_CloseFile("df2",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle1,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle1,0);
}

static void Step2Task2(void				   *dummy)
{
	int i;
	int creationComplete;
	xtvfsFile handle;
	int delay=NDS_OS_Time_Tick_Per_Sec();
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	NDS_OS_Time_Delay (5*delay);
	if(FSTests_SetDirectory("a:\\dir2")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile("df3",DATA)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<10000;i++)
		if(FSTests_OpenAndWrite("df3",ADATASIZE,1,statBuff1)<0)
			goto returnError;
	if(FSTests_CloseFile("df3",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle2,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle2,0);
}

static void Step3Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("a:\\dir3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile("vf4.str",MPEG)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_MPEGStreamWrite("vf4.str",GB1,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CloseFile("vf4.str",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle1,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle1,0);
}

static void Step3Task2(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
	int delay=NDS_OS_Time_Tick_Per_Sec();
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	NDS_OS_Time_Delay (5*delay);
	if(FSTests_SetDirectory("a:\\dir3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile("vf5.str",MPEG)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_MPEGStreamWrite("vf5.str",GB1,0,1,statBuff1)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CloseFile("vf5.str",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle2,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle2,0);
}

static void Step3Task3(void				   *dummy)
{
	int i;
	int creationComplete;
	xtvfsFile handle;
	XI64 offset,place64;
	int delay=NDS_OS_Time_Tick_Per_Sec();
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	NDS_OS_Time_Delay (10*delay);
	if(FSTests_SetDirectory("a:\\dir2")!=XTVFS_SUCCEED)
		goto returnError;
	FSTests_OpenFile("df2",&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
	XI64SetLong(&offset, 0, 0);
	if(FSTests_OpenAndSeek("df2",&offset,0,&place64)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<100;i++)
		if((long)FSTests_OpenAndRead("df2",ADATASIZE,1,0,statBuff2)<0)
			goto returnError;
	NDS_OS_Time_Delay (delay);
	XI64SetLong(&offset, 0, 0);
	FSTests_OpenFile("df3",&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
	if(FSTests_OpenAndSeek("df3",&offset,0,&place64)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<10000;i++)
		if((long)FSTests_OpenAndRead("df3",ADATASIZE,1,0,statBuff2)<0)
			goto returnError;
	NDS_OS_Time_Delay (delay);
	XI64SetLong(&offset, 0, 0);
	if(FSTests_OpenAndSeek("df2",&offset,0,&place64)!=XTVFS_SUCCEED)
		goto returnError;
	for(i=0;i<100;i++)
		if((long)FSTests_OpenAndRead("df2",ADATASIZE,1,0,statBuff2)<0)
			goto returnError;
	if(FSTests_CloseFile("df2",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CloseFile("df3",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle3,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle3,0);
}

static void Step4Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("a:\\dir3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile("vf6.str",MPEG)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_MPEGStreamWrite("vf6.str",GB1,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CloseFile("vf6.str",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle1,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle1,0);
}

static void Step4Task2(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("a:\\dir3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile("vf7.str",MPEG)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_MPEGStreamWrite("vf7.str",GB1 /*1073741824*/,0,1,statBuff1)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CloseFile("vf7.str",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle2,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle2,0);
}

static void Step4Task3(void				   *dummy)
{
	XI64 offset;
	int creationComplete;
	xtvfsFile handle;
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("a:\\dir3")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_OpenFile("vf4.str",&handle,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY))
		goto returnError;
	XI64SetLong(&offset, 0, 0);
	if(FSTests_MPEGStreamRead("vf4.str",&offset,GB1,statBuff2)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CloseFile("vf4.str",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle3,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle3,0);
}

static void Step5Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	/*if(FSTests_SetDirectory("a:\\")!=XTVFS_SUCCEED)
		goto returnError;*/
	if(FSTests_Mkdir("a:\\dir2000")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_SetDirectory("a:\\dir2000")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CreateFile("vf2k.str",MPEG)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_MPEGStreamWrite("vf2k.str",GB2,0,1,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CloseFile("vf2k.str",&handle)!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle1,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle1,0);
}

static void Step5Task2(void				   *dummy)
{
	int i;
	xtvfsFile handle;
	int creationComplete;
	XI64 offset,place64;
	int j;
	char path[50],newpath[50];
	int delay=NDS_OS_Time_Tick_Per_Sec();
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	/*create*/
	for (j=1;j<6;j=j+1)
	{
		sprintf(path,"%c:\\dir%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"vf%c.str",(char)(48+j));
		if(FSTests_CreateFile(path,MPEG)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"df%c",(char)(48+j));
		if(FSTests_CreateFile(path,DATA)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}
	/*write*/
	NDS_OS_Time_Delay (delay);
	for (j=1;j<6;j=j+1)
	{
		sprintf(path,"%c:\\dir%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"vf%c.str",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE + XFS_MODE_TRUNCATE + XFS_MODE_VFS);
		if(FSTests_MPEGStreamWrite(path,ALLOCATION_UNIT /*MB1*/,0,1,statBuff1)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"df%c",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
		for(i=0;i<100;i++)
			if(FSTests_OpenAndWrite(path,ADATASIZE,1,statBuff1)<0)
				goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}
	/*read*/
	NDS_OS_Time_Delay (delay);
	for (j=1;j<6;j=j+1)
	{
		sprintf(path,"%c:\\dir%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"vf%c.str",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY);
		XI64SetLong(&offset, 0, 0);
		if(FSTests_MPEGStreamRead(path,&offset,ALLOCATION_UNIT /*MB1*/,statBuff1)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		NDS_OS_Time_Delay (delay/2);
		sprintf(path,"df%c",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
		XI64SetLong(&offset, 0, 0);
		if(FSTests_OpenAndSeek(path,&offset,0,&place64)!=XTVFS_SUCCEED)
			goto returnError;
		for(i=0;i<100;i++)
			if((long)FSTests_OpenAndRead(path,ADATASIZE,1,0,statBuff1)<0)
				goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}
	/*rename...*/
	NDS_OS_Time_Delay (delay);
	for (j=1;j<6;j=j+1)
	{
		sprintf(path,"%c:\\dir%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"vf%c.str",(char)(48+j));
		sprintf(newpath,"vf1%c.str",(char)(48+j));
		if(FSTests_Rename(path,newpath)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"df%c",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
		XI64SetLong(&offset, 0, 0);
		if(FSTests_OpenAndSeek(path,&offset,0,&place64)!=XTVFS_SUCCEED)
			goto returnError;
		for(i=0;i<100;i++)
			if((long)FSTests_OpenAndRead(path,ADATASIZE,1,0,statBuff1)<0)
				goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(newpath,"df1%c",(char)(48+j));
		if(FSTests_CreateFile(newpath,DATA)!=XTVFS_SUCCEED)
			goto returnError;
		for(i=0;i<100;i++)
			if(FSTests_OpenAndWrite(newpath,ADATASIZE,1,statBuff1)<0)
				goto returnError;
		if(FSTests_CloseFile(newpath,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}
	if(FSTests_SetDirectory("a:\\dir1")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_DelFile("vf11.str")!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle2,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle2,0);
}

static void Step6Task1(void				   *dummy)
{
	int creationComplete;
	xtvfsFile handle;
	XI64 offset;
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	if(FSTests_SetDirectory("a:\\dir2000")!=XTVFS_SUCCEED)
		goto returnError;
	FSTests_OpenFile("vf2k.str",&handle,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY);
	XI64SetLong(&offset, 0, 0);
	if(FSTests_MPEGStreamRead("vf2k.str",&offset,GB2,statBuff0)!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_CloseFile("vf2k.str",&handle)!=XTVFS_SUCCEED)
			goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle1,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle1,0);
}

static void Step6Task2(void				   *dummy)
{
	int i;
	int creationComplete;
	xtvfsFile handle;
	XI64 offset,place64;
	int j;
	char path[50],newpath[50];
	int delay=NDS_OS_Time_Tick_Per_Sec();
	creationComplete = (NDS_OS_RequestSemaphore(Sem) == NDS_OS_STATUS_OK) &&
					   (NDS_OS_ReleaseSemaphore(Sem) == NDS_OS_STATUS_OK);
	if(!creationComplete)
		goto returnError;
	/*create*/
	for (j=1;j<6;j=j+1)
	{
		sprintf(path,"%c:\\dir5%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"vf5%c.str",(char)(48+j));
		if(FSTests_CreateFile(path,MPEG)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"df5%c",(char)(48+j));
		if(FSTests_CreateFile(path,DATA)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}
	/*write*/
	NDS_OS_Time_Delay (delay);
	for (j=1;j<6;j=j+1)
	{
		sprintf(path,"%c:\\dir5%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"vf5%c.str",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE + XFS_MODE_TRUNCATE + XFS_MODE_VFS);
		if(FSTests_MPEGStreamWrite(path,ALLOCATION_UNIT /*MB1*/,0,1,statBuff1)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"df5%c",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
		for(i=0;i<100;i++)
			if(FSTests_OpenAndWrite(path,ADATASIZE,1,statBuff1)<0)
				goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}
	/*read*/
	NDS_OS_Time_Delay (delay);
	for (j=1;j<6;j=j+1)
	{
		sprintf(path,"%c:\\dir5%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"vf5%c.str",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY);
		XI64SetLong(&offset, 0, 0);
		if(FSTests_MPEGStreamRead(path,&offset,ALLOCATION_UNIT /*MB1*/,statBuff1)!=XTVFS_SUCCEED)
			goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		NDS_OS_Time_Delay (delay/2);
		sprintf(path,"df5%c",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
		XI64SetLong(&offset, 0, 0);
		if(FSTests_OpenAndSeek(path,&offset,0,&place64)!=XTVFS_SUCCEED)
			goto returnError;
		for(i=0;i<100;i++)
			if((long)FSTests_OpenAndRead(path,ADATASIZE,1,0,statBuff1)<0)
				goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}
	/*rename...*/
	NDS_OS_Time_Delay (delay);
	for (j=1;j<6;j=j+1)
	{
		sprintf(path,"%c:\\dir5%c",drive,(char)(48+j));
		if(FSTests_SetDirectory(path)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"vf5%c.str",(char)(48+j));
		sprintf(newpath,"vf6%c.str",(char)(48+j));
		if(FSTests_Rename(path,newpath)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(path,"df5%c",(char)(48+j));
		FSTests_OpenFile(path,&handle,XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_READ | XFS_MODE_WRITE);
		XI64SetLong(&offset, 0, 0);
		if(FSTests_OpenAndSeek(path,&offset,0,&place64)!=XTVFS_SUCCEED)
			goto returnError;
		for(i=0;i<100;i++)
			if((long)FSTests_OpenAndRead(path,ADATASIZE,1,0,statBuff1)<0)
				goto returnError;
		if(FSTests_CloseFile(path,&handle)!=XTVFS_SUCCEED)
			goto returnError;
		sprintf(newpath,"df6%c",(char)(48+j));
		if(FSTests_CreateFile(newpath,DATA)!=XTVFS_SUCCEED)
			goto returnError;
		for(i=0;i<100;i++)
			if(FSTests_OpenAndWrite(newpath,ADATASIZE,1,statBuff1)<0)
				goto returnError;
		if(FSTests_CloseFile(newpath,&handle)!=XTVFS_SUCCEED)
			goto returnError;
	}
	if(FSTests_SetDirectory("a:\\dir51")!=XTVFS_SUCCEED)
		goto returnError;
	if(FSTests_DelFile("vf61.str")!=XTVFS_SUCCEED)
		goto returnError;
	NDS_OS_Send_Message (MultiTaskingHandle2,1);
	return;
returnError:
	NDS_OS_Send_Message (MultiTaskingHandle2,0);
}






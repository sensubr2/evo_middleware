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
* \IMPLEMENTATION DETAILS : This file is created to support all the BASIC File-System 
*							sub commands in the Harmonizer tool. It based on the FsTests64
*							file. The origin file has been divided on 3 functional files :
*				----->		1) FsBasTests (The current file).
*							2) FsAdvTests (Contains basic advanced tests).
*							3) XTVFSAdvTests (Contains XTVFS advanced tests).
*                            These tests enable implementing the basic test on the 
*                           File-System ATP in order to check the File-System API for 
*							the QC team.
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : fsbastests.c
*  Author              : Yoram Sababn
*  Originated          : 24/03/05
*
*  Following is the Harmonizer functions list included in this file : 
*	General File-System tests :
*	---------------------------
*					FSTests_CleanDisk  
*					FSTests_Style
*					FSTests_Mkdir					   
*					FSTests_CreateFile				   
*					FSTests_OpenAndSeek				   
*					FSTests_OpenAndWrite
*					FSTests_OpenAndRead
*					FSTests_CloseFile
*					FSTests_Rmdir
*					FSTests_DelFile
*					FSTests_Rename
*					FSTests_SetDirectory
*					FSTests_Flush
*					FSTests_OpenFile
*					FSTests_GFirst
*					FSTests_GNext
*					FSTests_GDone
*					FSTests_IsDir
*					FSTests_Stat
*					FSTests_GetFreeBlocks
*					FSTests_GetAllocatedBlocks
*					FSTests_DiskInfo
*					FSTests_Hidden_DiskInfo (for PVOD ONLY !!!)
*					FSTests_GetLastError
*					FSTests_FileDivide
*	Power state tests :
*	-------------------
*					FSTests_AttachPowerObserver
*					FSTests_SetPowerState
*					FSTests_GetPowerState
*					FSTests_GetAvailablePowerStates
*					FSTests_PowerReady
*   HDD Health tests :
*   -----------------
*                                       FSTests_HDDHealthTestRun
*                                       FSTests_HDDHealthTestAbort
*		                        FSTests_HDDHealthTestGetInfo

*	Internal Function List:
*	-----------------------
*					FormDisk1
*					FormDisk2
*					Check_Ret_Code
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 4 $$Author: Ysabban $$Date: 9/05/05 3:03p $
*
* \CHANGE HISTORY 
* 1) Yoram Sabban (24/03/05) - All the return code handling from XTVFS has changed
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
#define FSBASTESTS_C  /* For compiling correctly the fstestdef.h file. */

#include "xtvtypes.h"
#include "fsbastests.h"
#include "harmonizer.h"
#include "harmutil.h"
#include "xhdebug.h"
#include "fstestdef.h"

#ifdef HARM_HDD_HEALTH_SUPPORT
#include "xtvhd.h"
#include "xtvhdtests.h"
#endif

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: fsbastests.c $"
#define FILE_REVISION  		"$Revision: 4 $"
#define FILE_DATE			"$Date: 9/05/05 3:03p $"

#define MAXOPENFILES	1000
#define LBA_SIZE		0x200U
#define CHUNK			(32L*LBA_SIZE)	/*(47L*LBA_SIZE)*/	/*47Kb/2 (188 packets compatible) for DMA operation*/
#define BUFFERMAXSIZE	(CHUNK*0x2L)	/*1/2 Mb+(188 packets compatible) max size for cluster*/


#define	_GROUP_ID_	    XDEBUG_G_HARM
#define	_FILE_NAME_     "fsbastests.c"

/*
  Define parameters for the task.  The priority and stack size are based on
  suggestions by Shlomi Waksman, and may be changed in the future as needed.
 */

typedef struct _filename_handle {
	char filename[FILENAMESIZE];
	xtvfsFile handle;
} filename_handle;


/*****************************************************************************\
\Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;

/*****************************************************************************\
\Variables
\*****************************************************************************/

static char drive='A';

/* Buffers for read/write operations (for maxinmum 3 tasks). */
static char statBuff0[BUFFERMAXSIZE*4+16];

filename_handle fname_handle[MAXOPENFILES];
int filescounter=0;

/*****************************************************************************\
\Private Functions Prototypes
\*****************************************************************************/

XTVFSSTATUS	FormDisk1(void);
XTVFSSTATUS	FormDisk2(void);

#ifdef HARM_HDD_HEALTH_SUPPORT
/* Check Test Result function for HDD Heath Test*/
XSTATUS CheckTestResult_ShortTest    (XHddTest_ShortTestResult     *ShortTestResult);
XSTATUS CheckTestResult_ExtendedTest (XHddTest_ExtendedTestResult  *ExTestResult);
XSTATUS CheckTestResult_SelectiveTest(XHddTest_SelectiveTestResult *SelTestResult);

/* Callback function for HDD Heath Test*/
void ShortTestCallback     (char* drive_id, int test_id, void *outParams);
void ExtendedTestCallback  (char* drive_id, int test_id, void *outParams);
void SelectiveTestCallback (char* drive_id, int test_id, void *outParams);

/* Analize Test Result function for HDD Heath Test*/
int AnalizeTestCode(XHddTest_TestResultCode	TestResultCode);
int AnalizeTestInterpretation(XHddTest_TestResultInterpretation	TestResultInterpretation);
#endif /* HARM_HDD_HEALTH_SUPPORT */


/*============================================================================*\
  \Function FSTests_CleanDisk
  \Description: #1 . Clean disk before creating new pattern
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_CleanDisk(void)
{
	char path[5];
	XTVFSSTATUS fs;

	sprintf(path,"%c:",drive);
	fs=XTVFS_Format(path);
	return (fs);
}

/*============================================================================*\
  \Function FSTests_Style
  \Description: #2 . Styling the disk as one of the disk styles
  \Parameters:
	_in_	diskstyle - The disk style.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_Style(int diskstyle)
{
	XTVFSSTATUS fs = XTVFS_ERROR;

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

/*============================================================================*\
  \Function FSTests_Mkdir
  \Description: #3. Creating directory
  \Parameters:
	_in_	path - Pointer to the directory path.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_Mkdir(char *path)
{
	XTVFSSTATUS fs;

	fs=XTVFS_MkDir(path);
	return (fs);
}

/*============================================================================*\
  \Function FSTests_CreateFile
  \Description: #4. Creating file
  \Parameters:
	_in_	filename  - The file name to be created.
	_in_	type	  - The file mode. 
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_CreateFile(char *filename,fileType type, xtvfsFile *handle)
{
	XTVFSSTATUS fs;
	xtvfsMode mode;

	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE;
	switch (type)
	{
	case DATA:
		mode |= XFS_MODE_READ;
		fs=FSTests_OpenFile(filename,handle,mode);
		break;
	case MPEG:
		mode |= XFS_MODE_VFS | XFS_MODE_TRUNCATE;
		fs=FSTests_OpenFile(filename,handle,mode);
		break;
	case LOOPING:
		mode |= XFS_MODE_LOOPING;
		fs=FSTests_OpenFile(filename,handle,mode);
		break;
	default:
#ifndef HARMONIZER_CONFIG_LLT_ON
		fs=Run_FS_API_Test(filename,type);
#endif 
		break;
        }
	
	if(fs!=XTVFS_SUCCEED)
		return XTVFS_ERROR;

	return fs;
}

/*============================================================================*\
  \Function FSTests_OpenAndSeek
  \Description: #5 . Seeking in a file
  \Parameters:
	_in_	filename - The file name to be seeking.
	_in_	offset	 - The offset from the origin address.
	_in_	origin	 - The origin address.
	_out_	result	 - The new offset relative to the start of file.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_OpenAndSeek(char *filename,XI64* offset,int origin,XI64* result)
{
	XTVFSSTATUS fs;
	xtvfsFile handle;

	if (!(NameToHandle(filename,&handle,XFS_MODE_READ+XFS_MODE_RD_ONLY)==XTVFS_SUCCEED))
	{
		FSSecErrmsgHandler(INDX_02_SEEK_FILE_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 10501 - Err File to Handle */ 
		return XTVFS_ERROR;
	}

	fs=XTVFS_Seek(handle,offset,(XFS_SEEK_MODE)origin,result);
	return (fs);
}

/*============================================================================*\
  \Function FSTests_OpenAndWrite
  \Description: #6 . Writing to a file
  \Parameters:
	_in_	filename	- The file name to be written.
	_in_	unitsize	- Number of bytes to be written.
	_in_	unitsnumber	- Number of units to be written.
	_in_	whichBuffer	- Pointer to NULL.
  \Returns: Long.
\*============================================================================*/
long FSTests_OpenAndWrite(char *filename,long unitsize,long unitsnumber,char *whichBuffer)
{
	long writtennumbytes;
	xtvfsFile handle;
	long i,j;
	char *tempbuf;

	FileIsOpen(filename,&handle);
	tempbuf=whichBuffer;

	if(tempbuf == NULL)
        tempbuf = statBuff0;

	tempbuf[0]=(char)47;

	for (i=1;i<unitsize;i++)
		tempbuf[i]=(char) ((i&0x3f)+48);
	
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

/*============================================================================*\
  \Function FSTests_OpenAndRead
  \Description: #7 . Reading from a file
  \Parameters:
	_in_	filename	- The file name to be read.
	_in_	numbytes	- The number of bytes to be read.
	_in_	numofreads	- The number of units to be read.
	_in_	compare		- Checks the context that been read.
	_in_	whichBuffer	- Currently is a NULL.
  \Returns: Long.
\*============================================================================*/
unsigned long FSTests_OpenAndRead(char *filename,int numbytes,int numofreads,int compare,char *whichBuffer)
{
	char *file;
	char res_str[255];
	XTVFSSTATUS fs;
	int readnumbytes,i,j;
	unsigned long place = 0;
	xtvfsFile handle;
	XI64 place64,offset;
	long dummy;
	unsigned long sum_of_reads=0;

	FileIsOpen(filename,&handle);
	if(compare)
	{
		XI64SetLong(&offset, 0, 0);
		fs=XTVFS_Seek(handle,&offset,(XFS_SEEK_MODE)1,&place64);
		XI64GetLong(&place64, &dummy, (XULONG*)&place);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_03_READ_FILE_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 10701 - Err seek file */ 
			return 0xffffffff;/*failure*/
		}
	}
	file=whichBuffer;
	if(file==NULL)
		file=statBuff0;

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
						FSSecErrmsgHandler(INDX_03_READ_FILE_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, res_str); /* 10702 - Err during compare */ 
						return 0xffffffff;/*failure*/
					}
				}
			}
	}

	return sum_of_reads;
}

/*============================================================================*\
  \Function FSTests_CloseFile
  \Description: #8 . Closing opened file
  \Parameters:
	_in_	filename	- The file name to be closed.
	_out_	handle		- The file identifier.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_CloseFile(char *filename,xtvfsFile *handle)
{
	XTVFSSTATUS fs = XTVFS_ERROR;
	char res_str[HARM_MSG_DATA_LEN];
	int in,flag=0;

	for(in=0;in<filescounter;in=in+1)
	{
		if (!flag)
		{
			if(!strcmp(fname_handle[in].filename,filename))
			{
				fs=XTVFS_Close(fname_handle[in].handle);
				if(fs!=XTVFS_SUCCEED)
				{
					FSSecErrmsgHandler(INDX_04_CLOSE_FILE_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, " "); /* 10801 - Err close file */ 
					return (fs);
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
	else /* File is not opened */
	{
		sprintf(res_str,"Filename is %s.",filename);
		FSSecErrmsgHandler(INDX_04_CLOSE_FILE_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, res_str); /* 10802 - Err file not opened */ 
	}

	return XTVFS_ERROR;
}

/*============================================================================*\
  \Function FSTests_Rmdir
  \Description: #9 . Remove directory.
  \Parameters:
	_in_	path - The directory path to be removed.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_Rmdir(char *path)
{
	XTVFSSTATUS fs;

	fs=XTVFS_RmDir(path);
	return (fs);
}

/*============================================================================*\
  \Function FSTests_DelFile
  \Description: #10 . Delete file.
  \Parameters:
	_in_	filename - The file name to be deleted.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_DelFile(char *filename)
{
	XTVFSSTATUS fs;

	fs=XTVFS_Delete(filename);
	return (fs);
}

/*============================================================================*\
  \Function FSTests_Rename
  \Description: #11 . Rename file.
  \Parameters:
	_in_	oldfilename  - The old file name to be changed.
	_in_	newfilename  - The new file name.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_Rename(char *oldfilename,char *newfilename, xtvfsFile *handle)
{
	XTVFSSTATUS fs;
	int in;

	fs=XTVFS_Rename(oldfilename,newfilename);
	if(fs!=XTVFS_SUCCEED)
		return (Check_Ret_Code(fs));
	else /*we need to change the name-handle table.*/
	{
		for(in=0;in<filescounter;in=in+1)
		{
			if(!strcmp(fname_handle[in].filename,oldfilename))
			{
				strcpy(fname_handle[in].filename,newfilename);
				*handle = fname_handle[in].handle;
				return fs;
			}
		} /* for */
	} /* else */
	return fs;
}

/*============================================================================*\
  \Function FSTests_SetDirectory
  \Description: #12 . Set the current working directory
  \Parameters:
	_in_	path - The new path of the current working directory.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_SetDirectory(char *path)
{
	XTVFSSTATUS fs;

	fs=XTVFS_setCWD(path);
	return (fs);
}

/*============================================================================*\
  \Function FSTests_Flush
  \Description: #16 . Read mpeg file through DMA (to pc)
  \Parameters:
	_in_	filename	- The file name on disk to be written on.
	_in_	user_handle	- The user/file handle.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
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
	return (fs);
}

/*============================================================================*\
  \Function FSTests_OpenFile
  \Description: #17 . Open file already exist
  \Parameters:
	_in_	filename	- The file name to be open. 
	_out_	handle		- The file handle.
	_in_	mode		- The file mode (Read, Write...).
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_OpenFile(char *filename,xtvfsFile *handle,xtvfsMode mode)
{
	XTVFSSTATUS fs;
	XI64 null64;

	if (filescounter==MAXOPENFILES)
		return XTVFS_ERROR;
	XI64SetLong(&null64,0,0);
	fs=XFS_Open(filename,mode,&null64,handle);
	if(fs!=XTVFS_SUCCEED)
		return (Check_Ret_Code(fs));
	strcpy(fname_handle[filescounter].filename,filename);
	fname_handle[filescounter].handle=*handle;

	filescounter=filescounter+1;
	return fs;
}

/*============================================================================*\
  \Function FSTests_GFirst
  \Description: #20 . Get first entry in directory
  \Parameters:
	_out_	statobj	  - The status object
	_in_	pattern	  - The path specifier and search pattern.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_GFirst(xtvfsStatusObject *statobj , char *pattern)
{
	XTVFSSTATUS fs;

	fs=XTVFS_GFirst(statobj,pattern);
	return (fs);
}

/*============================================================================*\
  \Function FSTests_GNext
  \Description: #21 . Get next entry in directory
  \Parameters:
	_in_	statobj	  - The status object of current file.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_GNext(xtvfsStatusObject *statobj)
{
	XTVFSSTATUS fs;

	fs=XTVFS_GNext(statobj);
	return (fs);
}

/*============================================================================*\
  \Function FSTests_GDone
  \Description: #22 . Free resources of directory status object
  \Parameters:
	_in_	statobj	  - The status object.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_GDone(xtvfsStatusObject *statobj)
{
	XTVFSSTATUS fs;

	fs=XTVFS_GDone(statobj);
	return (fs);
}

/*============================================================================*\
  \Function FSTests_IsDir
  \Description: #24 . Check if the file is a directory.
  \Parameters:
	_in_	path	- The file/directory path.
	_out_	b_dir	- Returns TRUE if it is a directory; otherwise FALSE
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_IsDir(char *path,Nboolean *b_dir)
{
	XTVFSSTATUS fs;

	fs=XFS_IsDir(path,b_dir);
	return fs;
}

/*============================================================================*\
  \Function FSTests_Stat
  \Description: #25 . Get status of the file attribute
  \Parameters:
	_in_	filename - The file name to be checked.
	_out_	info	 - The file attribute info.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_Stat(char *filename,XTVFSFileStatus *info)
{
	XTVFSSTATUS fs;

	fs=XTVFS_stat(filename,info);
	return (Check_Ret_Code(fs));
}

/*============================================================================*\
  \Function FSTests_GetFreeBlocks
  \Description: #26 . Get LBA of free contiguous blocks for DMA write operation.
  \Parameters:
	_in_	filename	- The file name.
	_in_	numblocks	- Number of contiguous blocks that required.
	_out_	lba			- The LBA of allocated region.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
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

/*============================================================================*\
  \Function FSTests_GetAllocatedBlocks
  \Description: #27 . Get LBA of allocated blocks for DMA read operation.
  \Parameters:
	_in_	filename	- The file name
	_in_	offset		- The region offset from the begining of the file.
	_in_	numblocks	- The number of required/available bytes
	_out_	lba			- The LBA of requested region
  \Returns: XTVFSSTATUS.
\*============================================================================*/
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

/*============================================================================*\
  \Function FSTests_DiskInfo
  \Description: #32 . Returns the amount of disk free space.
  \Parameters:
	_in_	drive		- The drive to be checked.
	_out_	diskinfo	- The disk information.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_DiskInfo(char* driveToBeChecked , XTVFSSpaceInfo *diskInfo )
{
	XTVFSSTATUS fs;

	fs=XTVFS_DiskFreeSpace(driveToBeChecked,diskInfo);
	return (fs);
}

#ifdef PVOD_HIDDEN_FEATURE
/*============================================================================*\
  \Function FSTests_Hidden_DiskInfo
  \Description: #32 . Returns the amount of HIDDEN disk details. The total 
				HIDDEN space and the released space for PVOD feature ONLY !!!
  \Parameters:
	_in_	drive			- The drive to be checked.
	_out_	Hidden_diskInfo	- The HIDDEN disk information.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_Hidden_DiskInfo(char* drive , XTVFSHiddenSpaceInfo *Hidden_DiskInfo )
{
	XTVFSSTATUS fs;

	fs = XTVFS_GetTotalReleasedDiskSpace (drive, Hidden_DiskInfo);
	return (fs);
}
#endif /* PVOD_HIDDEN_FEATURE */

/*============================================================================*\
  \Function FSTests_GetLastError
  \Description: #35 . Returns last error.
  \Parameters: None.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_GetLastError(void)
{
	XTVFSSTATUS fs;
	char result_str[HARM_MSG_DATA_LEN];

	fs=XTVFS_GetLastError();
	sprintf(result_str,"GetLastError returned status: %d.",fs);
    XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, result_str);

	return (XTVFSSTATUS)X_OK;
}

/*============================================================================*\
  \Function FSTests_FileDivide
  \Description: #36 . Chop head of file into a new file (for RB usage).
  \Parameters:
	_in_	filename	- The origin file name.
	_in_	size		- The size of head of the file to be written to new file
	_in_	TypeOfFile	- The file type (Stream || Data)
	_in_	newFileName	- The new file name to write into.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_FileDivide(char *filename, XULONG size, int TypeOfFile, char *newFileName)
{
	xtvfsFile handle;
	XTVFSSTATUS fs;
	char res_str[255];

	switch (TypeOfFile)
	{
		case 0:	{	/*Stream type*/
					fs=NameToHandle(filename,&handle,XFS_MODE_LOOPING + XFS_MODE_VFS + XFS_MODE_RDWR);
					sprintf(res_str,"STREAM file type");
				}
		break;
		case 1:	{	/*Data type*/
					fs=NameToHandle(filename,&handle,XFS_MODE_RDWR);
					sprintf(res_str,"DATA file type");
				}
		break;
		default:	{	sprintf(res_str,"Enter 0 for stream file OR 1 for data file.");
						FSSecErrmsgHandler(INDX_14_FILE_DIVIDE_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, res_str); /* 13601 - Err file type */ 
						return XTVFS_ERROR;
					}
	}

	if (fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_14_FILE_DIVIDE_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, res_str); /* 13602 - Err convert file to handle */ 
		return fs;
	}
	fs = XTVFS_FileDivide(		/* cut head of the file and save it to the new file */
				handle,			/* in. handle of file to be devided */
				size,			/* in, size of head of the file to be written to new file */
				newFileName		/* in, the name of the new file, where to write the head of the file */
				);
	return fs;
}
/******************************************************************************/
/*							power state functions							  */
/******************************************************************************/

#ifdef HARM_POWER_STATE_SUPPORT

/*============================================================================*\
  \Function FSTests_PowerStateCB
  \Description: The Power State Callback function that inform about power 
			    state change.
  \Parameters:
	_in_	driveName	- The drive name that power state changed on it ("a").
	_in_	powerState	- The new Power State.
  \Returns: None.
\*============================================================================*/
void FSTests_PowerStateCB(char	*driveName,	XTV_POWER_STATE powerState)
{
	char res_str[HARM_MSG_DATA_LEN];

	sprintf(res_str,"CALLBACK: Drive %s is now in state 0x%08lx.\n",driveName,(long)powerState);
        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%s\n",res_str);
}

/*============================================================================*\
  \Function FSTests_AttachPowerObserver
  \Description: #200 . Initialize the power state callback.(the callback is fstests internal)
					   Ask XTVFS to call callback on every power state change
  \Parameters: None.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_AttachPowerObserver(void)
{
	return XTVFS_AttachPowerObserver(FSTests_PowerStateCB);
}

/*============================================================================*\
  \Function FSTests_SetPowerState
  \Description: #201 . Set the power state to one of the available states.
  \Parameters:
	_in_	driveName	- The drive name to be set ("a").
	_in_	powerState	- The state to be changed to.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_SetPowerState(char	*driveName,	XTV_POWER_STATE powerState)
{
	return XTVFS_SetPowerState(driveName,powerState);
}

/*============================================================================*\
  \Function FSTests_GetPowerState
  \Description: #202 . Get the current power state.
  \Parameters:
	_in_	driveName	- The drive name ("a").
	_out_	powerState	- The current state of the drive.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_GetPowerState(char	*driveName,	XTV_POWER_STATE *powerState)
{
	return XTVFS_GetPowerState(driveName,powerState);
}

/*============================================================================*\
  \Function FSTests_GetAvailablePowerStates
  \Description: #203 . Gets from XTVFS which power states are supported
  \Parameters:
	_in_	driveName	- The drive name ("a").
	_out_	powerStates	- The current (ORed) supported states of the drive.
  \Returns: XTVFSSTATUS.
\*============================================================================*/
XTVFSSTATUS FSTests_GetAvailablePowerStates(char	*driveName,	int	*powerStates)
{
	return XTVFS_GetAvailablePowerStates(driveName,powerStates);
}

/*============================================================================*\
  \Function FSTests_PowerReady
  \Description: #204 . Returns 1 if powerState enables IO operations, 0 otherwise
  \Parameters:
	_in_	driveName	- The drive name ("a").
	_in_	powerState	- The power state
  \Returns: int.
\*============================================================================*/
int FSTests_PowerReady(char	*driveName,	XTV_POWER_STATE powerState)
{
	return XTVFS_PowerReady(driveName,powerState);
}

#endif /* HARM_POWER_STATE_SUPPORT */



#ifdef HARM_HDD_HEALTH_SUPPORT

/*****************************************************************************\
\HDD Health Test
\*****************************************************************************/

/*****************************************************************************\
\Private Functions Prototypes
\*****************************************************************************/

/*

#define XHARM_HDD_HEALTH_TEST_MAX_NUM_REGIONS  XHDDTEST_MAX_NUM_REGIONS

typedef struct _HDDHealthTest_LBASection
{
	XULONG LbaStart;
	XULONG LbaSize;
}HDDHealthTest_LBASection;

typedef struct _HDDHealthTest_LBARegions
{
	HDDHealthTest_LBASection  LbaSection[XHARM_HDD_HEALTH_TEST_MAX_NUM_REGIONS];
}HDDHealthTest_LBARegions;
*/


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
XSTATUS FSTests_HDDHealthTest_SupportedTest()
{
	XSTATUS   test_result;
	int       test_type  = 0;
	void*     inParams   = 0;
	void*     outParams  = 0;
	XTVFS_TestCallback callback = 0;

	XULONG supported_test = 0;
	
	/**************************/
	/* Check input parameters */
	/**************************/
	
	/* none */

	/*************************/
	/* setup test parameters */
	/*************************/

	/* Test type */
	test_type = XHDDTEST_TESTS_SUPPORTED;

	/* callback */
	callback = 0;

	/* in parameters */
	inParams   = 0;

	/* out parameters */
	outParams  = (void*)&supported_test;

	/************************/
	/* Run the test         */
	/************************/
	test_result =  XTVFS_TestExecuteOnDisk ("A:",test_type,inParams,outParams,callback);

	if (test_result == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: the test failed to run\n");
		return X_ERROR;
	}

	/***********************/
	/* Examine test result */
	/***********************/

	/* print supported test */
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: supported test bitmask 0x%X",supported_test);

	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test was finish successfully to run\n");
	
	return X_OK;
}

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
XSTATUS FSTests_HDDHealthTest_ShortTest(XBOOL synchronize)
{
	XSTATUS   test_result;
	int       test_type  = 0;
	void*     inParams   = 0;
	void*     outParams  = 0;
	XTVFS_TestCallback callback = 0;

	XHddTest_ShortTestResult ShortTestResult;
	
	/**************************/
	/* Check input parameters */
	/**************************/
	
	/* none */

	/*************************/
	/* setup test parameters */
	/*************************/

	/* Test type */
	test_type = XHDDTEST_SHORT_TEST;

	/* callback */
	callback = synchronize?0:ShortTestCallback;

	/* in parameters */
	inParams   = 0;

	/* out parameters */
	ShortTestResult.Size = sizeof(XHddTest_ShortTestResult);
	outParams  = (void*)&ShortTestResult;

	/************************/
	/* Run the test         */
	/************************/
	test_result =  XTVFS_TestExecuteOnDisk ("A:",test_type,inParams,outParams,callback);
	if (test_result == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: the test failed to run\n");
		return X_ERROR;
	}

	/* check if it is synchronize or not (callback or not) */
	if (synchronize == 0)
	{
		/* return immediately - result get the in the callback */
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test is running wait for result (callback)\n");
		return X_OK;
	}

	/***********************/
	/* Examine test result */
	/***********************/	
	if (CheckTestResult_ShortTest(&ShortTestResult) == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: the test failed to run\n");
		return X_ERROR;
	}


	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test was finish successfully to run\n");

	return X_OK;
}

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
XSTATUS FSTests_HDDHealthTest_ExtendedTest(XBOOL synchronize)
{
	XSTATUS   test_result;
	int       test_type  = 0;
	void*     inParams   = 0;
	void*     outParams  = 0;
	XTVFS_TestCallback callback = 0;

	XHddTest_ExtendedTestResult ExTestResult;
	
	/**************************/
	/* Check input parameters */
	/**************************/
	
	/* none */

	/*************************/
	/* setup test parameters */
	/*************************/
	/* Test type */
	test_type = XHDDTEST_EXTENDED_TEST;

	/* callback */
	callback = synchronize?0:ExtendedTestCallback;

	/* in parameters */
	inParams   = 0;
	
	/* out parameters */
	ExTestResult.Size = sizeof(XHddTest_ExtendedTestResult);
	outParams  = (void*)&ExTestResult;


	/************************/
	/* Run the test         */
	/************************/
	test_result =  XTVFS_TestExecuteOnDisk ("A:",test_type,inParams,outParams,callback);
	if (test_result == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: the test failed to run\n");
		return X_ERROR;
	}

	/************************/
	/* Examine test result  */
	/************************/

	/* check if it is synchronize or not (callback or not) */
	if (synchronize == 0)
	{
		/* return immediately - result get the in the callback */
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test is running wait for result (callback)\n");
		return X_OK;
	}

	if (CheckTestResult_ExtendedTest(&ExTestResult) == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: the test failed to run\n");
		return X_ERROR;
	}

	/* check if the result is legal */
	if (ExTestResult.Size > sizeof(XHddTest_ExtendedTestResult))
	{
		/* if we got here, so we have a problem with the driver versions,
		   probobly that that the driver use newer version that we support */
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: test result contain newer version, can't parse the result\n");
		return X_ERROR;
	}

	
	/* analyze the test return code */
	AnalizeTestCode(ExTestResult.ResultCode);

	/* analyze the test Interpretation code */
	AnalizeTestInterpretation(ExTestResult.Interpretation);

	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test was finish successfully to run\n");

	return X_OK;
}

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
XSTATUS FSTests_HDDHealthTest_SelectiveTest(XBOOL synchronize,XULONG SelectionCount, HDDHealthTest_LBARegions* LbaRegions)
{
	XSTATUS   test_result;
	int       test_type  = 0;
	void*     inParams   = 0;
	void*     outParams  = 0;
	XTVFS_TestCallback callback = 0;

	int i = 0;

    XHddTest_SelectiveTestPar	    SelTestPar;
	XHddTest_SelectiveTestResult	SelTestResult;

	/**************************/
	/* Check input parameters */
	/**************************/
	if (SelectionCount > XHDDTEST_MAX_NUM_REGIONS)
	{
		XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: input parameter is invalid %ul, nust be less than %d",SelectionCount,XHDDTEST_MAX_NUM_REGIONS);
		return X_ERROR;
	}
	
	/**************************/
	/* setup test parameters  */
	/**************************/
	/* Test type */
	test_type = XHDDTEST_SELECTIVE_TEST;

	/* callback */
	callback = synchronize?0:SelectiveTestCallback;

	/* in parameters */
	SelTestPar.Size = sizeof(XHddTest_SelectiveTestPar);
	SelTestPar.SelectionCount = SelectionCount;
	for (i=0;i<SelectionCount;i++)
	{
		SelTestPar.Selection[i].Start = (*LbaRegions).LbaSection[i].LbaStart;
		SelTestPar.Selection[i].Size  = (*LbaRegions).LbaSection[i].LbaSize;
	}
	inParams   = (void*)&SelTestPar;
	
	/* out parameters */
	SelTestResult.Size = sizeof(XHddTest_SelectiveTestResult);
	outParams  = (void*)&SelTestResult;

	/**************************/
	/* Run the test           */
	/**************************/
	test_result =  XTVFS_TestExecuteOnDisk ("A:",test_type,inParams,outParams,callback);
	if (test_result == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: the test failed to run\n");
		return X_ERROR;
	}


	/**************************/
	/* Examine test result    */
	/**************************/
	
	/* check if it is synchronize or not (callback or not) */
	if (synchronize == 0)
	{
		/* return immediately - result get the in the callback */
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test is running wait for result (callback)\n");
		return X_OK;
	}

	if (CheckTestResult_SelectiveTest(&SelTestResult) == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: the test failed to run\n");
		return X_ERROR;
	}

	/* check if the result is legal */
	if (SelTestResult.Size > sizeof(XHddTest_SelectiveTestResult))
	{
		/* if we got here, so we have a problem with the driver versions,
		   probobly that that the driver use newer version that we support */
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: test result contain newer version, can't parse the result\n");
		return X_ERROR;
	}

	/* analyze the test return code */
	AnalizeTestCode(SelTestResult.ResultCode);

	/* analyze the test Interpretation code */
	AnalizeTestInterpretation(SelTestResult.Interpretation);


	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test was finish successfully to run\n");
	return X_OK;
}

/*============================================================================*\
  \Function FSTests_HDDHealthTest_LowLevelFormatTest
  \Description: #304 . Run HDD Health Low Level Format test
  \Parameters:
	_in_    None

  \Returns: X_OK     - Succeed to run the test.
            X_ERROR  - Failed to run the test.
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_LowLevelFormatTest()
{
	XSTATUS   test_result;
	int       test_type  = 0;
	void*     inParams   = 0;
	void*     outParams  = 0;
	XTVFS_TestCallback callback = 0;

	
	/**************************/
	/* Check input parameters */
	/**************************/
	
	/* None */
	
	/**************************/
	/* setup test parameters  */
	/**************************/
	/* Test type */
	test_type = XHDDTEST_LOW_LEVEL_FORMAT;

	/* callback */
	callback = 0;

	/* in parameters */
	inParams = 0;
	
	/* out parameters */;
	outParams  = 0;

	/**************************/
	/* Run the test           */
	/**************************/
	test_result =  XTVFS_TestExecuteOnDisk ("A:",test_type,inParams,outParams,callback);
	if (test_result == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: the test failed to run\n");
		return X_ERROR;
	}

	/**************************/
	/* Examine test result    */
	/**************************/

	/* None */

	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test was finish successfully to run\n");
	return X_OK;
}

/****************************************************************************/
/*  HDD Health Tests  -  GET Info Tests                                     */
/****************************************************************************/


/*============================================================================*\
  \Function FSTests_HDDHealthTest_GetSupportedInfo
  \Description: #305 . Run HDD Health Get Supported Info test,
                       Print a bit mask of the supported info
  \Parameters:
	_in_    None

  \Returns: X_OK     - Succeed to run the test.
            X_ERROR  - Failed to run the test.
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_GetSupportedInfo()
{
	XSTATUS   test_result;
	int		  infoType   = 0;
	void*     inParams   = 0;
	void*     outParams  = 0;

	XULONG SupportedInfo = 0;

	/**************************/
	/* Check input parameters */
	/**************************/
	
	/* None */
	
	/**************************/
	/* setup test parameters  */
	/**************************/
	/* Test type */
	infoType = XHDDTEST_TYPES_INFO_SUPPORTED;

	/* in parameters */
	inParams = 0;
	
	/* out parameters */;
	outParams  = &SupportedInfo;

	/**************************/
	/* Run the test           */
	/**************************/
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo - type: %d",infoType);

	test_result = XTVFS_TestGetInfo ("A:",infoType, inParams, outParams);

	if (test_result == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo failed:\n");
		return X_ERROR;
	}

	/**************************/
	/* Examine test result    */
	/**************************/

	/* print supported Info */
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: supported info bitmask 0x%X",SupportedInfo);


	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test was finish successfully to run\n");
	return X_OK;
}

/*============================================================================*\
  \Function FSTests_HDDHealthTest_GetSmartAttributes
  \Description: #306 . Run HDD Health Get Smart Attributes test,
                       Print all S.M.A.R.T Atributes
  \Parameters:
	_in_    None

  \Returns: X_OK     - Succeed to run the test.
            X_ERROR  - Failed to run the test.
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_GetSmartAttributes()
{
#if 0 /* Tomer -- fix this ASAP */
	XSTATUS   test_result;
	int		  infoType   = 0;
	void*     inParams   = 0;
	void*     outParams  = 0;

	XHddTestAttributesResult TestAttributesResult;
	int       i;
	char      str[150];

	/**************************/
	/* Check input parameters */
	/**************************/
	
	/* None */
	
	/**************************/
	/* setup test parameters  */
	/**************************/
	/* Test type */
	infoType = XHDDTEST_SMART_ATTRIBUTES;

	/* in parameters */
	inParams = 0;
	
	/* out parameters */;
	TestAttributesResult.Size = sizeof(XHddTestAttributesResult);
	TestAttributesResult.AttributesCount = XHDDTEST_ATTRIBUTES_NUMBER;
	outParams  = (void*)&TestAttributesResult;

	/**************************/
	/* Run the test           */
	/**************************/
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo - type: %d",infoType);

	test_result = XTVFS_TestGetInfo ("A:",infoType, inParams, outParams);

	if (test_result == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo failed:\n");
		return X_ERROR;
	}



	/**************************/
	/* Examine test result    */
	/**************************/


	/* check if the result is legal */
	if (TestAttributesResult.Size > sizeof(TestAttributesResult))
	{
		/* if we got here, so we have a problem with the driver versions,
		   probobly that that the driver use newer version that we support */
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: test result contain newer version, can't parse the result\n");
		return X_ERROR;
	}

	/* Print the interpretation result */
	switch (TestAttributesResult.SmartInterp)
	{
	case XHDDTEST_SMART_INTERP_EXCELLENT:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: Get Info Test Result - Excellent\n");
		break;
	case XHDDTEST_SMART_INTERP_GOOD:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, DBG_WARN,"HealthTests: Get Info Test Result - Good\n");
		break;
	case XHDDTEST_SMART_INTERP_ACCEPTABLE:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, DBG_WARN,"HealthTests: Get Info Test Result - Acceptable\n");
		break;
	case XHDDTEST_SMART_INTERP_POOR:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, DBG_WARN,"HealthTests: Get Info Test Result - Poor\n");
		break;
	case XHDDTEST_SMART_INTERP_ERROR:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Get Info Test Result - Error\n");
		break;
	case XHDDTEST_SMART_INTERP_NOT_SUPPORTED:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Get Info Test Result - Not supported\n");
		break;
//	case XHDDTEST_SMART_INTERP_TEST_NOT_SUPPORTED:
//		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Get Info Test Result - Test is not supported\n");
		break;
	default:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Get Info Test Result - default:unknown result\n");
		break;
	}

	if (TestAttributesResult.AttributesCount>XHDDTEST_ATTRIBUTES_NUMBER)
	{
		/* We got too many attributes types, probably the target version is newer */ 
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Get Info Test Result - AttributesCount is too big: %ul",TestAttributesResult.AttributesCount);
		return X_ERROR;
	}


	/* Print the Attributes Result output table */

   
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"index | High Value | low Value   | Current    | Threshold  | Min Value  |\n");
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"-------------------------------------------------------------------------\n");

	for (i=0;i<TestAttributesResult.AttributesCount;i++)
	{
		sprintf(str," %0.2d   | 0x%0.8X |  0x%0.8X | 0x%0.8X | 0x%0.8X | 0x%0.8X |\n",
			i,
			(TestAttributesResult.Values[i]).RawValueHigh,
			(TestAttributesResult.Values[i]).RawValueLow,
			(TestAttributesResult.Values[i]).CurrentValue,
			(TestAttributesResult.Values[i]).ValueThreshold,
			(TestAttributesResult.Values[i]).MinValue);
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,str);
	}

	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"-------------------------------------------------------------------------\n");
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test was finish successfully to run\n");
#endif
	return X_OK;
}

/*============================================================================*\
  \Function FSTests_HDDHealthTest_GetTemperature
  \Description: #307 . Run HDD Health Get Temperature test,
                       Print the Temperature of the disk (current nim and max)
  \Parameters:
	_in_    None

  \Returns: X_OK     - Succeed to run the test.
            X_ERROR  - Failed to run the test.
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_GetTemperature()
{
#if 0 /* Tomer ! */
	XSTATUS   test_result;
	int		  infoType   = 0;
	void*     inParams   = 0;
	void*     outParams  = 0;

	XHddTestTemperature TestTemperature;

	/**************************/
	/* Check input parameters */
	/**************************/
	
	/* None */
	
	/**************************/
	/* setup test parameters  */
	/**************************/
	/* Test type */
	infoType = XHDDTEST_TEMPERATURE;

	/* in parameters */
	inParams = 0;
	
	/* out parameters */;
	TestTemperature.Size = sizeof(XHddTestTemperature);
	outParams  = (void*)&TestTemperature;

	/**************************/
	/* Run the test           */
	/**************************/
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo - type: %d\n",infoType);

	test_result = XTVFS_TestGetInfo ("A:",infoType, inParams, outParams);

	if (test_result == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo failed.\n");
		return X_ERROR;
	}

	/**************************/
	/* Examine test result    */
	/**************************/

	/* check if the result is legal */
	if (TestTemperature.Size > sizeof(XHddTestTemperature))
	{
		/* if we got here, so we have a problem with the driver versions,
		   probobly that that the driver use newer version that we support */
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: test result contain newer version, can't parse the result\n");
		return X_ERROR;
	}


	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo - temperature: Current: %d, Min: %d, Max: %d\n",infoType);

	
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test was finish successfully to run\n");
#endif
	return X_OK;
}

/*============================================================================*\
  \Function FSTests_HDDHealthTest_GetDiskID
  \Description: #308 . Run HDD Health Disk ID test,
                       Print the Disk ID
  \Parameters:
	_in_    None

  \Returns: X_OK     - Succeed to run the test.
            X_ERROR  - Failed to run the test.
\*============================================================================*/
XSTATUS FSTests_HDDHealthTest_GetDiskID()
{
#if 0 /*Tomer */
	XSTATUS   test_result;
	int		  infoType   = 0;
	void*     inParams   = 0;
	void*     outParams  = 0;

	XHddTestDiskId TestDiskID;
	
	/**************************/
	/* Check input parameters */
	/**************************/
	
	/* None */
	
	/**************************/
	/* setup test parameters  */
	/**************************/
	/* Test type */
	infoType = XHDDTEST_DISK_ID;

	/* in parameters */
	inParams = 0;
	
	/* out parameters */;
	TestDiskID.Size = sizeof(XHddTestDiskId);
	outParams  = (void*)&TestDiskID;

	/**************************/
	/* Run the test           */
	/**************************/
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo - type: %d\n",infoType);

	test_result = XTVFS_TestGetInfo ("A:", infoType, inParams, outParams);

	if (test_result == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo failed.\n");
		return X_ERROR;
	}



	/**************************/
	/* Examine test result    */
	/**************************/

	/* check if the result is legal */
	if (TestDiskID.Size > sizeof(XHddTestDiskId))
	{
		/* if we got here, so we have a problem with the driver versions,
		   probobly that that the driver use newer version that we support */
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: test result contain newer version, can't parse the result\n");
		return X_ERROR;
	}

	/* Print the Temparature result */
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo - DiskId: Is supported: %d\n",TestDiskID.IsKnown);
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo - DiskId: Disk Name: %s\n"   ,TestDiskID.DiskName);
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo - DiskId: SerialNumber: %s\n",TestDiskID.SerialNumber);
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: GetInfo - DiskId: Revision: %s\n"    ,TestDiskID.Revision);
		
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test was finish successfully to run\n");
#endif
	return X_OK;
}

/*============================================================================*\
  \Function FSTests_HDDHealthTestAbort
  \Description: #309. abort  HDD Healt tests (if running) 
  \Parameters:-

  \Returns X_ERROR      - if *result = XHDDTEST_NO_TEST_RUN or *result =  XHDDTEST_ABORT_ERROR
           X_OK         - if *result = XHDDTEST_ABORTED     or *result =  XHDDTEST_NOT_ABORTED.
\*============================================================================*/
XSTATUS FSTests_HDDHealthTestAbort()
{
	XSTATUS stat;

	int result = 0;

	/**************************/
	/* Check input parameters */
	/**************************/
	
	/* None */
	
	/**************************/
	/* setup test parameters  */
	/**************************/

	/* None */
	
	/**************************/
	/* Run the test           */
	/**************************/
	stat = XTVFS_TestAbort("A:",&result);
	

	/**************************/
	/* Examine test result    */
	/**************************/

	switch (result)
	{
		case XHDDTEST_ABORTED:
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: Test was ABORTED\n");
			break;
		case XHDDTEST_NOT_ABORTED:
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG,"HealthTests: Can't Abort the test\n");
			break;
		case XHDDTEST_NO_TEST_RUN:
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG,"HealthTests: No test is running\n");
			break;
		case XHDDTEST_ABORT_ERROR:
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Failed to Abort test\n");
			break;
		default:
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: unknown result\n");
			break;
	}


	if (stat == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Abort failed:\n");
		return X_ERROR;
	}

	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: the test was finish successfully to run\n");
	return X_OK;
}
	
/*============================================================================*\
  \Function CheckTestResult_ShortTest
  \Description: Chect SHORT test results functions.
  \Parameters: ShortTestResult
  \Returns: XSTATUS.
\*============================================================================*/
XSTATUS CheckTestResult_ShortTest(XHddTest_ShortTestResult* ShortTestResult)
{

	/* check if the result is legal */
	if (ShortTestResult->Size > sizeof(XHddTest_ShortTestResult))
	{
		/* if we got here, so we have a problem with the driver versions,
		   probobly that that the driver use newer version that we support */
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: test result contain newer version, can't parse the result\n");
		return X_ERROR;
	}

	/* analyze the test return code */
	AnalizeTestCode(ShortTestResult->ResultCode);

	/* analyze the test Interpretation code */
	AnalizeTestInterpretation(ShortTestResult->Interpretation);

	return X_OK;
}


/*============================================================================*\
  \Function CheckTestResult_ExtendedTest
  \Description: Checks the EXTENDED test.
  \Parameters: ExTestResult
  \Returns: XSTATUS.
\*============================================================================*/
XSTATUS CheckTestResult_ExtendedTest(XHddTest_ExtendedTestResult* ExTestResult)
{

	/* check if the result is legal */
	if (ExTestResult->Size > sizeof(XHddTest_ExtendedTestResult))
	{
		/* if we got here, so we have a problem with the driver versions,
		   probobly that that the driver use newer version that we support */
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: test result contain newer version, can't parse the result\n");
		return X_ERROR;
	}

	/* analyze the test return code */
	AnalizeTestCode(ExTestResult->ResultCode);

	/* analyze the test Interpretation code */
	AnalizeTestInterpretation(ExTestResult->Interpretation);

	return X_OK;
}

/*============================================================================*\
  \Function CheckTestResult_SelectiveTest
  \Description: Checks the SELECTIVE test.
  \Parameters: SelTestResult
  \Returns: XSTATUS.
\*============================================================================*/
XSTATUS CheckTestResult_SelectiveTest(XHddTest_SelectiveTestResult* SelTestResult)
{

	/* check if the result is legal */
	if (SelTestResult->Size > sizeof(XHddTest_SelectiveTestResult))
	{
		/* if we got here, so we have a problem with the driver versions,
		   probobly that that the driver use newer version that we support */
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: test result contain newer version, can't parse the result\n");
		return X_ERROR;
	}

	/* analyze the test return code */
	AnalizeTestCode(SelTestResult->ResultCode);

	/* analyze the test Interpretation code */
	AnalizeTestInterpretation(SelTestResult->Interpretation);

	return X_OK;
}

/********************************/
/* CallBack functions           */
/********************************/

/*  pointer received from XTVFS_TestExecuteOnDisk, filled with results */
/*============================================================================*\
  \Function ShortTestCallback
  \Description: The SHORT test CALLBACK function.
  \Parameters: drive_id, test_id, outParams.
  \Returns: None.
\*============================================================================*/
void ShortTestCallback (char* drive_id, int test_id, void *outParams)
{
	/* Examine test result */	
	if (CheckTestResult_ShortTest((XHddTest_ShortTestResult*)outParams) == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: CALLBACK-> the test failed to run\n");
		return;
	}

	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests:  CALLBACK->  the test was finish successfully to run\n");

	/* DOTO send message to pc */
	return;
}

/*  pointer received from XTVFS_TestExecuteOnDisk, filled with results */
/*============================================================================*\
  \Function ExtendedTestCallback
  \Description: The EXTENDED CALLBACK function.
  \Parameters: drive_id, test_id, outParams
  \Returns: None.
\*============================================================================*/
void ExtendedTestCallback(char* drive_id, int test_id, void *outParams)
{
	
	/* Examine test result */	
	if (CheckTestResult_ExtendedTest((XHddTest_ExtendedTestResult*)outParams) == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: CALLBACK-> the test failed to run\n");
		return;
	}

	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests:  CALLBACK->  the test was finish successfully to run\n");

	/* DOTO send message to pc */
	return;
}



/*  pointer received from XTVFS_TestExecuteOnDisk, filled with results */
/*============================================================================*\
  \Function SelectiveTestCallback
  \Description: The SELECTIVE CALLBACK function.
  \Parameters: drive_id, test_id, outParams
  \Returns: None.
\*============================================================================*/
void SelectiveTestCallback(char* drive_id, int test_id, void *outParams)
{
	/* Examine test result */	
	if (CheckTestResult_SelectiveTest((XHddTest_SelectiveTestResult*)outParams) == X_ERROR)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: CALLBACK-> the test failed to run\n");
		return;
	}

	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests:  CALLBACK->  the test was finish successfully to run\n");

	/* DOTO send message to pc */
	return;
}

/********************************/
/* Analize results functions    */
/********************************/
/*============================================================================*\
  \Function AnalizeTestCode
  \Description: Analize test code.
  \Parameters: TestResultCode
  \Returns: int.
\*============================================================================*/
int AnalizeTestCode(XHddTest_TestResultCode	TestResultCode)
{
	switch(TestResultCode)
	{
	case XHDDTEST_TEST_NO_ERROR:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - no errors on the disk\n");
		break;
	case XHDDTEST_TEST_ELECTR_ERROR:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - Test of Electrical elements failed\n");
		break;
	case XHDDTEST_TEST_SS_ERROR:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - Test of Servo and/or seek failed\n");
		break;
	case XHDDTEST_TEST_READ_ERROR:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - Test of Read failed\n");
		break;
	case XHDDTEST_TEST_WRITE_ERROR:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - Test of Write failed\n");
		break;
	case XHDDTEST_TEST_FAILED_RUN:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - Unknown Test failed\n");
		break;
	case XHDDTEST_TEST_FATAL_ERROR:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - Fatal or unknown error prevent test to finish\n");
		break;
	case XHDDTEST_TEST_HANDLING_ERROR:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - Test failed, but seams to be handled by disk\n");
		break;
	case XHDDTEST_TEST_NOT_SUPPORTED:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - Test is not supported\n");
		break;
	case XHDDTEST_TEST_ABORTED:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - Test is aborted\n");
		break;
	case XHDDTEST_TEST_IS_RUNNING:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - Other Test was called before and did not finished yet\n");
		break;
	default:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - default, unable to analyze test result\n");
		break;
	}

	return 1;
}

/*============================================================================*\
  \Function AnalizeTestInterpretation
  \Description: Analize Test Interpretation.
  \Parameters: TestResultInterpretation
  \Returns: int.
\*============================================================================*/
int AnalizeTestInterpretation(XHddTest_TestResultInterpretation	TestResultInterpretation)
{
	switch (TestResultInterpretation)
	{
	case XHDDTEST_INTERP_NO_ERROR:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Result interpretation - No errors on the disk\n");
		break;
	case XHDDTEST_INTERP_MINOR_ERRORS:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Result interpretation - Minor errors were found\n");
		break;
	case XHDDTEST_INTERP_MAJOR_ERRORS:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Result interpretation - Major errors were found\n");
		break;
	case XHDDTEST_INTERP_FATAL_ERRORS:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Result interpretation - Disk could not be used\n");
		break;
	case XHDDTEST_INTERP_FAILED_RUN:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Result interpretation - Failed to run the test\n");
		break;
	case XHDDTEST_INTERP_NOT_SUPPORTED:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Result interpretation - Test result's interpretation is not supported\n");
		break;
	case XHDDTEST_INTERP_TEST_NOT_SUPPORTED:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Result interpretation - Test is not supported\n");
		break;
	default:
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG,"HealthTests: Test Result - default, unable to interpret result\n");
		break;
	}
	return 1;
}

#endif /*  HARM_HDD_HEALTH_SUPPORT */

/*============================================================================*\
  \Function FSTestsPrintVer
  \Description: Prints the version details.
  \Parameters: None
  \Returns: None.
\*============================================================================*/
void FSTestsPrintVer(void)
{
   XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_FS,XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%s.",HelloString);
}

/****************************************************************************************
								Internal Functions
  ***************************************************************************************/

/*----------------------------------------------------------------------------*\
  \Function FormDisk1
  \Description: Creates several directories & files.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS FormDisk1(void)
{
	xtvfsFile handle;
	XI64 null64;
	XTVFSSTATUS fs;
	xtvfsMode mode=XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS;

	fs=XTVFS_MkDir("L1_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, "L1_A"); /* 10201 - Err mkdir */ 
		return (fs);
	}

	fs=XTVFS_setCWD("L1_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, "L1_A"); /* 10202 - Err set CWD */
		return (fs);
	}

	fs=XTVFS_MkDir("L2_A_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, "L2_A_A"); /* 10201 - Err mkdir */
		return (fs);
	}

	fs=XTVFS_setCWD("L2_A_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, "L2_A_A"); /* 10202 - Err set CWD */
		return (fs);
	}

	fs=XTVFS_MkDir("L3_A_A_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, "L3_A_A_A"); /* 10201 - Err mkdir */
		return (fs);
	}

	fs=XTVFS_MkDir("L3_A_A_B");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, "L3_A_A_B"); /* 10201 - Err mkdir */
		return (fs);
	}

	fs=XTVFS_setCWD("..\\");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, "..\\"); /* 10202 - Err set CWD */
		return (fs);
	}

	fs=XTVFS_setCWD("..\\");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, "..\\"); /* 10202 - Err set CWD */
		return (fs);
	}

	fs=XTVFS_MkDir("L1_B");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, "L1_B"); /* 10201 - Err mkdir */
		return (fs);
	}

	fs=XTVFS_setCWD("L1_B");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, "L1_B"); /* 10202 - Err set CWD */
		return (fs);
	}

	fs=XTVFS_MkDir("L2_B_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, "L2_B_A"); /* 10201 - Err mkdir */
		return (fs);
	}

	fs=XTVFS_setCWD("L2_B_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, "L2_B_A"); /* 10202 - Err set CWD */
		return (fs);
	}

	fs=XTVFS_MkDir("L3_B_A_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, "L3_B_A_A"); /* 10201 - Err mkdir */
		return (fs);
	}

	fs=XTVFS_setCWD("..\\");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, "..\\"); /* 10202 - Err set CWD */
		return (fs);
	}

	fs=XTVFS_MkDir("L2_B_B");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, "L2_B_B"); /* 10201 - Err mkdir */
		return (fs);
	}

	fs=XTVFS_setCWD("L2_B_B");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, "L2_B_B"); /* 10202 - Err set CWD */
		return (fs);
	}

	fs=XTVFS_MkDir("L3_B_B_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, "L3_B_B_A"); /* 10201 - Err mkdir */
		return (fs);
	}

	fs=XTVFS_MkDir("L3_B_B_B");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, "L3_B_B_B"); /* 10201 - Err mkdir */
		return (fs);
	}

	fs=XTVFS_setCWD("..\\L2_B_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, "..\\L2_B_A"); /* 10202 - Err set CWD */
		return (fs);
	}

	XI64SetLong(&null64,0,0);
	fs=XFS_Open("FILE1",mode,&null64,&handle);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, "FILE1"); /* 10203 - Err open file */
		return (Check_Ret_Code(fs));
	}

	fs=XTVFS_Close(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, "FILE1"); /* 10204 - Err close file */
		return (fs);
	}

	fs=XTVFS_setCWD("L3_B_A_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, "L3_B_A_A"); /* 10202 - Err set CWD */
		return (fs);
	}

	XI64SetLong(&null64,0,0);
	fs=XFS_Open("FILE2",mode,&null64,&handle);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, "FILE2"); /* 10203 - Err open file */
		return (Check_Ret_Code(fs));
	}

	fs=XTVFS_Close(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, "FILE2"); /* 10204 - Err close file */
		return (fs);
	}

	fs=XTVFS_setCWD("..\\..\\L2_B_B\\L3_B_B_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, "..\\..\\L2_B_B\\L3_B_B_A"); /* 10202 - Err set CWD */
		return (fs);
	}

	XI64SetLong(&null64,0,0);
	fs=XFS_Open("FILE3",mode,&null64,&handle);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, "FILE3"); /* 10203 - Err open file */
		return (Check_Ret_Code(fs));
	}

	fs=XTVFS_Close(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, "FILE3"); /* 10204 - Err close file */
		return (fs);
	}

	fs=XTVFS_setCWD("..\\..\\..\\L1_A\\L2_A_A");
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_01_IN_ERROR_BLOCK, "..\\..\\..\\L1_A\\L2_A_A"); /* 10202 - Err set CWD */
		return (fs);
	}

	XI64SetLong(&null64,0,0);
	fs=XFS_Open("FILE4",mode,&null64,&handle);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_02_IN_ERROR_BLOCK, "FILE4"); /* 10203 - Err open file */
		return (Check_Ret_Code(fs));
	}

	fs=XTVFS_Close(handle);
	if(fs!=XTVFS_SUCCEED)
	{
		FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_03_IN_ERROR_BLOCK, "FILE4"); /* 10204 - Err close file */
		return (fs);
	}

	fs=XTVFS_setCWD("A:\\");
	return (fs);
}

/*----------------------------------------------------------------------------*\
  \Function FormDisk2
  \Description: Creates several directories.
  \Parameters: None
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS FormDisk2(void)
{
	XTVFSSTATUS fs = XTVFS_ERROR;
	int i;
	char path[15];

	for (i=1;i<6;i=i+1)
	{
		sprintf(path,"%c:\\DIR%c",drive,(char)(48+i));
		fs=XTVFS_MkDir(path);
		if(fs!=XTVFS_SUCCEED)
		{
			FSSecErrmsgHandler(INDX_01_STYLE_DISK_SEC_ERR, OFFSET_00_IN_ERROR_BLOCK, path); /* 10201 - Err mkdir */ 
			return (fs);
		}
	}
	return fs;
}

/*----------------------------------------------------------------------------*\
  \Function Check_Ret_Code
  \Description: Checks the fs_code for possible error and returns (if any)
				a new FS error code.
  \Parameters: 
	_in_	fs_code	- The current File-System return code.
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS Check_Ret_Code(XTVFSSTATUS fs_code)
{
	XTVFSSTATUS fs;

	fs = fs_code;
	if(fs==XTVFS_ERROR)
	{
		fs=XTVFS_GetLastError();
		if(fs == XTVFS_SUCCEED)
			return XTVFS_ERROR;
	}
	return fs;
}

/*----------------------------------------------------------------------------*\
  \Function NameToHandle
  \Description: Checks if the file is open. If not open open it.
				Used only by read & write
  \Parameters:
	_in_	filename	- The file name.
	_out_	handle		- The file identifier.
	_in_	mode		- The file mode.
  \Returns: XTVFSSTATUS.
\*----------------------------------------------------------------------------*/
XTVFSSTATUS NameToHandle(char *filename,xtvfsFile *handle,xtvfsMode mode)
{
	XTVFSFileStatus info;
	XTVFSSTATUS fs;

	if (FileIsOpen(filename,handle))
	{
		fs=XTVFS_stat(filename,&info);
		if(fs!=XTVFS_SUCCEED)
			return (Check_Ret_Code(fs));
		return XTVFS_SUCCEED;
	}
	fs=FSTests_OpenFile(filename,handle,mode);

	return fs;
}

/*----------------------------------------------------------------------------*\
  \Function FileIsOpen
  \Description: Returns 1 if the file is open, 0 otherwise.
  \Parameters:
	_in_	filename	- The file name to be checked.
	_out_	handle		- The file identifier.
  \Returns: int.
\*----------------------------------------------------------------------------*/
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

/*----------------------------------------------------------------------------*\
  \Function FSSecErrmsgHandler
  \Description: Print the Secondary Error messages for the test-codes.
  \Parameters:
	_in_	error_block_idx		- The pointer to the begining of the Second Error block.
	_in_	error_block_offset	- The offset in the block of the Secondary Error message.
	_in_	str					- The string that should be added to the Error message.
  \Returns: int.
\*----------------------------------------------------------------------------*/
void FSSecErrmsgHandler(int error_block_idx, int error_block_offset, const char *str)
{
	int indx_msg;
	char err_msg_str[HARM_MSG_DATA_LEN];

	indx_msg = error_block_idx + error_block_offset;

	/* Is the error index in the regular Secondary error message range ? */
	if ((indx_msg < 0) || (indx_msg > INDX_MAX_SECONDARY_ERROR - 1))
	{
                XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "The SECONDARY Error index exceeded the valid range !");
		return;
	}

		sprintf ((char*)err_msg_str, "ERROR %ld - %s %s", HARM_FS_SECOND_ERROR_PRINT_MSG[indx_msg].error_code,  
	  										   HARM_FS_SECOND_ERROR_PRINT_MSG[indx_msg].error_msg, str);
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_FS, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, err_msg_str);

}
